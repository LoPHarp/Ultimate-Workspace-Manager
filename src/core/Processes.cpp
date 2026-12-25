#include "Processes.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>

#ifdef Q_OS_UNIX
#include <csignal>
#include <unistd.h>
#endif
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#endif

ProcessScanner::ProcessScanner() = default;

void ProcessScanner::setDesktopApps(const QList<DesktopApp> &apps)
{
    m_apps = apps;
    m_byExec.clear();
    m_byId.clear();
    for (int i = 0; i < m_apps.size(); ++i) {
        if (!m_byExec.contains(m_apps[i].exec))
            m_byExec[m_apps[i].exec] = i;
        m_byId[m_apps[i].id.toLower()] = i;
    }
}

static QString binaryOf(const QString &command)
{
    static const QSet<QString> wrappers{"env", "sh", "bash", "python", "python3", "flatpak", "gamemoderun", "prime-run", "snap"};
    for (QString part : command.split(' ', Qt::SkipEmptyParts)) {
        part.remove('"');
        if (part.contains('=') && !part.startsWith('/'))
            continue;
        const QString base = part.section('/', -1);
        if (part.startsWith('-') || wrappers.contains(base) || base == "run")
            continue;
        return base;
    }
    return {};
}

QList<DesktopApp> ProcessScanner::readDesktopApps(const QStringList &dirsIn)
{
    QStringList dirs = dirsIn;
    if (dirs.isEmpty()) {
        dirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
        dirs << "/var/lib/flatpak/exports/share/applications" << QDir::homePath() + "/.local/share/flatpak/exports/share/applications"
             << "/var/lib/snapd/desktop/applications";
    }
    QList<DesktopApp> out;
    QSet<QString> seen;
#ifdef Q_OS_WIN
    // Shortcuts of the start menu that lead to a program. The rest are manuals and uninstallers.
    static const QRegularExpression service("uninst|setup|readme|help|manual|\\x{0443}\\x{0434}\\x{0430}\\x{043b}", QRegularExpression::CaseInsensitiveOption);
    for (const QString &dir : std::as_const(dirs)) {
        QDirIterator it(dir, {"*.lnk"}, QDir::Files | QDir::System, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            it.next();
            const QString target = it.fileInfo().symLinkTarget(), name = it.fileInfo().completeBaseName();
            if (!target.endsWith(".exe", Qt::CaseInsensitive) || seen.contains(name) || service.match(name).hasMatch())
                continue;
            seen.insert(name);
            out.append({name, name, QFileInfo(target).completeBaseName(), QDir::toNativeSeparators(target), target});
        }
    }
    return out;
#endif
    static const QRegularExpression codes(R"(\s*%[a-zA-Z])");
    for (const QString &dir : std::as_const(dirs)) {
        for (const QFileInfo &info : QDir(dir).entryInfoList({"*.desktop"}, QDir::Files)) {
            const QString id = info.completeBaseName();
            if (seen.contains(id))
                continue;
            QFile f(info.absoluteFilePath());
            if (!f.open(QIODevice::ReadOnly))
                continue;
            DesktopApp a;
            a.id = id;
            bool main = false, hidden = false;
            for (const QByteArray &line : f.readAll().split('\n')) {
                if (line.startsWith('['))
                    main = line.trimmed() == "[Desktop Entry]";
                if (!main)
                    continue;
                const auto value = [&line](const char *key) -> QString {
                    const QByteArray k = QByteArray(key) + "=";
                    return line.startsWith(k) ? QString::fromUtf8(line.mid(k.size())).trimmed() : QString();
                };
                if (const QString v = value("Name"); !v.isEmpty())
                    a.name = v;
                if (const QString v = value("Exec"); !v.isEmpty())
                    a.command = QString(v).remove(codes);
                if (const QString v = value("Icon"); !v.isEmpty())
                    a.icon = v;
                if (value("NoDisplay") == "true" || value("Terminal") == "true")
                    hidden = true;
            }
            a.exec = binaryOf(a.command);
            seen.insert(id);
            if (!hidden && !a.exec.isEmpty() && !a.name.isEmpty())
                out.append(a);
        }
    }
    return out;
}

bool ProcessScanner::isProtected(const QString &binary)
{
    static const QSet<QString> exact{
        "init", "systemd", "dbus-daemon", "dbus-broker", "dbus-launch", "Xorg", "Xvfb", "Xwayland", "login", "sudo", "su", "bash", "zsh", "fish", "sh",
        "plasmashell", "ksmserver", "klipper", "krunner", "kded5", "kded6", "kglobalaccel5", "kglobalacceld", "polkit-kde-authentication-agent-1",
        "gnome-shell", "gnome-session-binary", "mutter", "sddm", "gdm", "lightdm", "pipewire", "pipewire-pulse", "wireplumber", "pulseaudio", "ssh-agent",
        "gpg-agent", "NetworkManager", "nm-applet", "bluetoothd", "at-spi-bus-launcher", "at-spi2-registryd", "startplasma-x11", "startplasma-wayland",
        "ibus-daemon", "fcitx5", "powerdevil", "org_kde_powerdevil", "uwm",
        // Windows
        "System", "Registry", "smss", "csrss", "wininit", "winlogon", "services", "lsass", "svchost", "dwm", "explorer", "sihost", "taskhostw", "fontdrvhost",
        "RuntimeBroker", "ShellExperienceHost", "StartMenuExperienceHost", "SearchHost", "SearchApp", "TextInputHost", "ctfmon", "conhost", "audiodg", "spoolsv",
        "SecurityHealthSystray", "SecurityHealthService", "MsMpEng", "ApplicationFrameHost", "SystemSettings", "Taskmgr", "cmd", "powershell", "pwsh", "WindowsTerminal"};
    return exact.contains(binary) || binary.startsWith("kwin") || binary.startsWith("xdg-desktop-portal") || binary.startsWith("gvfs")
        || binary.startsWith("kio") || binary.startsWith("kaccess") || binary.startsWith("systemd");
}

QList<ProcessInfo> ProcessScanner::scan(const QString &proc)
{
    QList<ProcessInfo> out;
#ifdef Q_OS_LINUX
    static const long page = sysconf(_SC_PAGESIZE);
    for (const QString &pid : QDir(proc).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        bool ok = false;
        ProcessInfo p;
        p.pid = pid.toLongLong(&ok);
        if (!ok)
            continue;
        const QString base = proc + "/" + pid;
        const auto read = [&base](const char *file) {
            QFile f(base + "/" + file);
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        };
        const QByteArray stat = read("stat");
        // The name in parentheses may hold spaces and ")".
        const qsizetype open = stat.indexOf('('), close = stat.lastIndexOf(')');
        if (open < 0 || close < 0)
            continue;
        p.name = QString::fromUtf8(stat.mid(open + 1, close - open - 1));
        const QList<QByteArray> f = stat.mid(close + 2).split(' ');
        if (f.size() < 22 || f[0] == "Z")
            continue;
        p.parent = f[1].toLongLong();
        p.cpuTicks = f[11].toULongLong() + f[12].toULongLong();
        p.rss = f[21].toLongLong() * page;
        p.uid = QFileInfo(base).ownerId();
        p.exe = QFile::symLinkTarget(base + "/exe");
        p.cmd = QString::fromUtf8(read("cmdline").replace('\0', ' ')).trimmed();
        p.cgroup = QString::fromUtf8(read("cgroup")).trimmed();
        out.append(p);
    }
#elif defined(Q_OS_WIN)
    Q_UNUSED(proc)
    DWORD session = 0;
    ProcessIdToSessionId(GetCurrentProcessId(), &session);
    const HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    for (BOOL more = all != INVALID_HANDLE_VALUE && Process32FirstW(all, &entry); more; more = Process32NextW(all, &entry)) {
        ProcessInfo p;
        p.pid = entry.th32ProcessID;
        p.parent = entry.th32ParentProcessID;
        p.name = QString::fromWCharArray(entry.szExeFile);
        if (p.name.endsWith(".exe", Qt::CaseInsensitive))
            p.name.chop(4);
        // Services live in another session: they are not ours to close.
        DWORD theirs = 0;
        p.uid = ProcessIdToSessionId(entry.th32ProcessID, &theirs) && theirs == session ? 0 : 1;
        if (const HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID)) {
            wchar_t path[1024];
            DWORD size = 1024;
            if (QueryFullProcessImageNameW(h, 0, path, &size))
                p.exe = QDir::fromNativeSeparators(QString::fromWCharArray(path, int(size)));
            PROCESS_MEMORY_COUNTERS memory{};
            if (GetProcessMemoryInfo(h, &memory, sizeof(memory)))
                p.rss = qint64(memory.WorkingSetSize);
            CloseHandle(h);
        }
        out.append(p);
    }
    if (all != INVALID_HANDLE_VALUE)
        CloseHandle(all);
#else
    Q_UNUSED(proc)
#endif
    return out;
}

const DesktopApp *ProcessScanner::find(const ProcessInfo &p) const
{
    // KDE and GNOME start every program in its own scope: app-org.kde.dolphin-1234.scope
    static const QRegularExpression scope(R"(app-(?:[a-z]+-)?(.+?)(?:-\d+\.scope|@[^/]*\.service|-[0-9a-f]{8,}\.scope)$)");
    if (const auto m = scope.match(p.cgroup); m.hasMatch()) {
        QString id = m.captured(1).toLower();
        id.replace("\\x2d", "-");
        if (const auto it = m_byId.constFind(id); it != m_byId.constEnd())
            return &m_apps[*it];
    }
    for (const QString &bin : {p.exe.section('/', -1), binaryOf(p.cmd), p.name})
        if (!bin.isEmpty())
            if (const auto it = m_byExec.constFind(bin); it != m_byExec.constEnd())
                return &m_apps[*it];
    return nullptr;
}

QList<RunningApp> ProcessScanner::group(const QList<ProcessInfo> &processes, uint uid, qint64 self) const
{
    QHash<qint64, const ProcessInfo *> byPid;
    for (const ProcessInfo &p : processes)
        byPid[p.pid] = &p;
    // Our own parents (terminal, IDE) must survive as well.
    QSet<qint64> family;
    for (qint64 at = self; at > 1 && byPid.contains(at) && !family.contains(at); at = byPid[at]->parent)
        family.insert(at);

    QHash<QString, RunningApp> apps;
    QHash<QString, bool> untouchable;
    for (const ProcessInfo &p : processes) {
        if (p.uid != uid)
            continue;
        // A helper without its own launcher belongs to the program that started it.
        const DesktopApp *app = nullptr;
        const ProcessInfo *at = &p;
        for (int depth = 0; at && depth < 12 && !app; ++depth) {
            app = find(*at);
            const ProcessInfo *up = byPid.value(at->parent);
            at = up && up->pid > 1 && !isProtected(up->name) ? up : nullptr;
        }
        if (!app)
            continue;
        RunningApp &r = apps[app->id];
        r.id = app->id;
        r.name = app->name;
        r.icon = app->icon;
        r.exec = app->exec;
        r.pids.append(p.pid);
        r.rss += p.rss;
        r.isProtected = r.isProtected || isProtected(app->exec) || family.contains(p.pid);
    }
    QList<RunningApp> out = apps.values();
    std::sort(out.begin(), out.end(), [](const RunningApp &a, const RunningApp &b) { return a.rss != b.rss ? a.rss > b.rss : a.name < b.name; });
    return out;
}

namespace smartkill {

bool matches(const RunningApp &app, const QString &name)
{
    const QString n = name.trimmed();
    return !n.isEmpty() && (app.exec.compare(n, Qt::CaseInsensitive) == 0 || app.id.compare(n, Qt::CaseInsensitive) == 0 || app.name.compare(n, Qt::CaseInsensitive) == 0);
}

QList<RunningApp> victims(const QList<RunningApp> &running, const QStringList &keep)
{
    QList<RunningApp> out;
    for (const RunningApp &a : running) {
        const bool kept = a.isProtected || std::any_of(keep.begin(), keep.end(), [&a](const QString &k) { return matches(a, k); });
        if (!kept)
            out.append(a);
    }
    return out;
}

void close(const QList<qint64> &pids)
{
#ifdef Q_OS_UNIX
    for (const qint64 p : pids)
        if (p > 1)
            ::kill(pid_t(p), SIGTERM);
#elif defined(Q_OS_WIN)
    // The same as a click on the cross: the program may ask about unsaved work.
    EnumWindows(
        [](HWND window, LPARAM list) -> BOOL {
            DWORD pid = 0;
            GetWindowThreadProcessId(window, &pid);
            if (IsWindowVisible(window) && !GetWindow(window, GW_OWNER) && reinterpret_cast<const QList<qint64> *>(list)->contains(qint64(pid)))
                PostMessageW(window, WM_CLOSE, 0, 0);
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&pids));
#else
    Q_UNUSED(pids)
#endif
}

QList<qint64> alive(const QList<qint64> &pids)
{
    QList<qint64> out;
#ifdef Q_OS_UNIX
    for (const qint64 p : pids) {
        QFile f(QString("/proc/%1/stat").arg(p));
        if (!f.open(QIODevice::ReadOnly))
            continue;
        const QByteArray s = f.readAll();
        if (s.mid(s.lastIndexOf(')') + 2, 1) != "Z")
            out.append(p);
    }
#elif defined(Q_OS_WIN)
    for (const qint64 p : pids)
        if (const HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, DWORD(p))) {
            if (WaitForSingleObject(h, 0) == WAIT_TIMEOUT)
                out.append(p);
            CloseHandle(h);
        }
#else
    Q_UNUSED(pids)
#endif
    return out;
}

void force(const QList<qint64> &pids)
{
#ifdef Q_OS_UNIX
    for (const qint64 p : pids)
        if (p > 1)
            ::kill(pid_t(p), SIGKILL);
#elif defined(Q_OS_WIN)
    for (const qint64 p : pids)
        if (const HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, DWORD(p))) {
            TerminateProcess(h, 1);
            CloseHandle(h);
        }
#else
    Q_UNUSED(pids)
#endif
}

}
