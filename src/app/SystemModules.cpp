#include "SystemModules.h"

#include "Paths.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QSysInfo>
#include <QThread>

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <ws2ipdef.h>
#include <qt_windows.h>
#include <iphlpapi.h>
#include <netioapi.h>
#include <psapi.h>
#include <winternl.h>
#include <QSettings>
#endif

// ---------------------------------------------------------------- discord

DiscordModule::DiscordModule(QObject *parent) : Module("discord", parent)
{
    m_start = QDateTime::currentSecsSinceEpoch();
    // Discord takes at most 5 updates in 20 seconds, typing must not hit that wall.
    m_later.setSingleShot(true);
    m_later.setInterval(1500);
    connect(&m_later, &QTimer::timeout, this, &DiscordModule::push);
    connect(&m_rpc, &DiscordRpc::stateChanged, this, [this] {
        if (m_rpc.state() == DiscordRpc::State::Ready)
            say(Journal::Good, tr_("Discord показывает активность: %1", activity().value("name").toString()));
        emit changed();
        emit stateChanged();
    });
    if (activity().isEmpty())
        remember("discord.activity", library().value(0).toMap());
    m_rpc.setClientId(clientId());
    if (enabled())
        push();
}

QVariantList DiscordModule::library() const
{
    const QVariant saved = setting("discord.library");
    if (saved.isValid())
        return saved.toList();
    const auto item = [](const QString &name, int type, const QString &details, const QString &state) {
        return QVariantMap{{"name", name}, {"type", type}, {"details", details}, {"state", state}, {"timer", true}};
    };
    return {
        item("Warframe", 0, tr_("Фарм реликвий"), tr_("Цетус, ночь")),
        item("Factorio", 0, tr_("Завод должен расти"), tr_("Один")),
        item("The Witcher 3", 0, tr_("Партия в гвинт"), "Novigrad"),
        item("Half-Life 3", 0, tr_("Глава 1"), tr_("Ранний доступ")),
        item("Ultimate Workspace Manager", 0, "C++ / Qt Quick", tr_("Пишу код")),
        item(tr_("тишину"), 2, tr_("Режим фокуса"), tr_("Не беспокоить")),
    };
}

QString DiscordModule::state() const
{
    if (!enabled())
        return "off";
    if (clientId().isEmpty())
        return "noid";
    switch (m_rpc.state()) {
    case DiscordRpc::State::Ready: return "ready";
    case DiscordRpc::State::Connecting: return "connecting";
    case DiscordRpc::State::Refused: return "refused";
    case DiscordRpc::State::NoClient: return "noclient";
    case DiscordRpc::State::Off: break;
    }
    return "off";
}

QString DiscordModule::lamp() const
{
    const QString s = state();
    return s == "ready" ? "on" : s == "off" ? "off" : s == "refused" ? "bad" : "warn";
}

QString DiscordModule::line() const
{
    const QString s = state();
    if (s == "ready")
        return tr_("Видно всем: %1", activity().value("name").toString());
    if (s == "noid")
        return tr_("Нужен ID приложения");
    if (s == "noclient" || s == "connecting")
        return tr_("Жду запуска Discord");
    if (s == "refused")
        return m_rpc.error();
    return tr_("Выключен");
}

void DiscordModule::setEnabled(bool on)
{
    remember("discord.on", on);
    if (on) {
        m_start = QDateTime::currentSecsSinceEpoch();
        push();
    } else {
        m_rpc.hide();
    }
    emit changed();
    emit stateChanged();
}

void DiscordModule::setFollow(bool on)
{
    remember("discord.follow", on);
    emit changed();
}

void DiscordModule::setClientId(const QString &id)
{
    remember("discord.id", id.trimmed());
    m_rpc.setClientId(id.trimmed());
    if (enabled())
        m_later.start();
    emit changed();
    emit stateChanged();
}

void DiscordModule::set(const QString &key, const QVariant &value)
{
    QVariantMap a = activity();
    if (a.value(key) == value)
        return;
    a[key] = value;
    remember("discord.activity", a);
    if (enabled())
        m_later.start();
    emit changed();
}

void DiscordModule::use(int row)
{
    const QVariantMap a = library().value(row).toMap();
    if (a.isEmpty())
        return;
    remember("discord.activity", a);
    m_start = QDateTime::currentSecsSinceEpoch();
    if (enabled())
        m_later.start(200);
    emit changed();
    emit stateChanged();
}

void DiscordModule::keep()
{
    QVariantList l = library();
    const QString name = activity().value("name").toString();
    l.removeIf([&name](const QVariant &v) { return v.toMap().value("name").toString() == name; });
    l.prepend(activity());
    remember("discord.library", l);
    emit libraryChanged();
}

void DiscordModule::forget(int row)
{
    QVariantList l = library();
    if (row < 0 || row >= l.size())
        return;
    l.removeAt(row);
    remember("discord.library", l);
    emit libraryChanged();
}

void DiscordModule::restartTimer(int minutesAgo)
{
    m_start = QDateTime::currentSecsSinceEpoch() - minutesAgo * 60;
    if (enabled())
        m_later.start();
    emit changed();
}

void DiscordModule::applyProfile(const Profile &p)
{
    if (p.discordDetails.isEmpty())
        return;
    QVariantMap a = activity();
    a["details"] = tr_(p.discordDetails.toUtf8());
    a["state"] = p.discordState;
    remember("discord.activity", a);
    m_start = QDateTime::currentSecsSinceEpoch();
    if (enabled())
        push();
    emit changed();
}

void DiscordModule::push()
{
    if (clientId().isEmpty())
        return;
    const QVariantMap m = activity();
    DiscordActivity a;
    a.name = m.value("name").toString();
    a.details = m.value("details").toString();
    a.state = m.value("state").toString();
    a.type = m.value("type").toInt();
    a.largeImage = m.value("image").toString();
    a.button1 = m.value("button").toString();
    a.url1 = m.value("url").toString();
    a.start = m.value("timer", true).toBool() ? m_start : 0;
    a.partySize = m.value("party").toInt();
    a.partyMax = m.value("partyMax").toInt();
    m_rpc.show(a);
}

// ---------------------------------------------------------------- updates

UpdatesModule::UpdatesModule(QObject *parent) : Module("updates", parent)
{
    for (const updates::Manager &m : updates::all())
        if (!QStandardPaths::findExecutable(m.binary).isEmpty())
            m_found.append(m);
    restore();
    m_process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&m_process, &QProcess::readyRead, this, [this] {
        const QByteArray part = m_process.readAll();
        m_output += part;
        if (!m_checking)
            write(QString::fromUtf8(part));
    });
    connect(&m_process, &QProcess::finished, this, [this](int code) {
        if (m_checking) {
            const updates::Manager *m = find(m_running);
            m_packages[m_running] = updates::parse(m_running, QString::fromUtf8(m_output));
            if (m && !m->okCodes.contains(code))
                m_errors[m_running] = QString::fromUtf8(m_output).trimmed().section('\n', -1).left(160);
            else
                m_errors.remove(m_running);
            checkNext();
            return;
        }
        const bool ok = code == 0;
        write("\n" + (ok ? tr_("%1: готово", find(m_running)->title) : tr_("%1: код ошибки %2", find(m_running)->title, code)) + "\n\n");
        // 126 and 127 mean the person closed the password window
        say(ok ? Journal::Good : Journal::Warn, ok ? tr_("%1: обновления установлены", find(m_running)->title) : (code == 126 || code == 127) ? tr_("%1: пароль не введён, ничего не менял", find(m_running)->title) : tr_("%1: обновление не прошло", find(m_running)->title));
        upgradeNext();
    });
    m_timer.setInterval(3600000);
    const auto daily = [this] {
        const QDateTime at = QDateTime::fromString(checkedAt(), Qt::ISODate);
        if (this->daily() && (!at.isValid() || m_packages.size() < m_found.size() || at.secsTo(QDateTime::currentDateTime()) > 86400))
            check();
    };
    connect(&m_timer, &QTimer::timeout, this, daily);
    m_timer.start();
    QTimer::singleShot(8000, this, daily);
}

// The list survives a restart, or "nothing to update" would be a lie until the next check.
void UpdatesModule::store() const
{
    QJsonObject all;
    for (const updates::Manager &m : m_found) {
        QJsonArray list;
        for (const updates::Package &p : m_packages.value(m.id))
            list.append(QJsonArray{p.name, p.from, p.to, p.source});
        if (m_packages.contains(m.id))
            all[m.id] = list;
    }
    paths::writeJson(paths::cache() + "/updates.json", QJsonDocument(all));
}

void UpdatesModule::restore()
{
    const QJsonObject all = paths::readJson(paths::cache() + "/updates.json").object();
    for (const updates::Manager &m : std::as_const(m_found)) {
        if (!all.contains(m.id))
            continue;
        QList<updates::Package> &list = m_packages[m.id];
        for (const QJsonValue &v : all[m.id].toArray())
            list.append({v[0].toString(), v[1].toString(), v[2].toString(), v[3].toString()});
    }
}

const updates::Manager *UpdatesModule::find(const QString &id) const
{
    for (const updates::Manager &m : m_found)
        if (m.id == id)
            return &m;
    return nullptr;
}

QString UpdatesModule::lamp() const
{
    if (m_found.isEmpty())
        return "bad";
    return packages().isEmpty() ? "on" : "warn";
}

QString UpdatesModule::line() const
{
    if (m_found.isEmpty())
        return tr_("Менеджеры пакетов не найдены");
    if (m_checking)
        return tr_("Проверяю %1", find(m_running) ? find(m_running)->title : QString());
    if (busy())
        return tr_("Обновляю %1", find(m_running) ? find(m_running)->title : QString());
    if (checkedAt().isEmpty())
        return tr_("Ещё не проверял");
    const auto n = packages().size();
    return n ? plural(n, "Есть %1 обновление", "Есть %1 обновления", "Есть %1 обновлений") : tr_("Всё свежее");
}

QVariantList UpdatesModule::managers() const
{
    QVariantList l;
    for (const updates::Manager &m : m_found)
        l.append(QVariantMap{{"id", m.id}, {"title", m.title}, {"count", m_packages.value(m.id).size()}, {"checked", m_packages.contains(m.id)}, {"root", m.root}, {"error", m_errors.value(m.id)}, {"command", command(m.id)}, {"running", m_running == m.id}});
    return l;
}

QVariantList UpdatesModule::packages() const
{
    QVariantList l;
    for (const updates::Manager &m : m_found)
        for (const updates::Package &p : m_packages.value(m.id))
            l.append(QVariantMap{{"name", p.name}, {"from", p.from}, {"to", p.to}, {"source", p.source}, {"manager", m.title}});
    return l;
}

QString UpdatesModule::command(const QString &id) const
{
    const updates::Manager *m = find(id);
    return m ? (m->root ? "pkexec " : "") + m->upgrade.join(' ') : QString();
}

void UpdatesModule::setDaily(bool on)
{
    remember("updates.daily", on);
    emit changed();
}

void UpdatesModule::write(const QString &text)
{
    for (const QChar c : text) {
        if (c == '\r') {  // progress bars redraw one line
            const auto nl = m_log.lastIndexOf('\n');
            m_log.truncate(nl + 1);
        } else if (c != QChar(0x1b)) {
            m_log.append(c);
        }
    }
    m_log = m_log.right(60000);
    emit logChanged();
}

void UpdatesModule::check()
{
    if (busy() || m_found.isEmpty())
        return;
    m_queue.clear();
    for (const updates::Manager &m : std::as_const(m_found))
        m_queue.append(m.id);
    m_checking = true;
    setBusy(true);
    checkNext();
}

void UpdatesModule::checkNext()
{
    if (m_queue.isEmpty()) {
        m_checking = false;
        m_running.clear();
        remember("updates.at", QDateTime::currentDateTime().toString(Qt::ISODate));
        store();
        const auto n = packages().size();
        say(n ? Journal::Warn : Journal::Good, n ? plural(n, "Есть %1 обновление", "Есть %1 обновления", "Есть %1 обновлений") : tr_("Всё свежее"));
        setBusy(false);
        emit changed();
        emit stateChanged();
        return;
    }
    m_running = m_queue.takeFirst();
    m_output.clear();
    QStringList cmd = find(m_running)->check;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL", "C.UTF-8");
    m_process.setProcessEnvironment(env);
    const QString program = cmd.takeFirst();
    m_process.start(program, cmd);
    emit changed();
    emit stateChanged();
}

void UpdatesModule::upgrade(const QString &id)
{
    if (busy())
        return;
    m_queue.clear();
    for (const updates::Manager &m : std::as_const(m_found))
        if ((id.isEmpty() && !m_packages.value(m.id).isEmpty()) || m.id == id)
            m_queue.append(m.id);
    if (m_queue.isEmpty()) {
        emit toast(tr_("Обновлять нечего"), 2);
        return;
    }
    m_log.clear();
    m_cancelled = false;
    setBusy(true);
    upgradeNext();
}

void UpdatesModule::upgradeNext()
{
    if (m_queue.isEmpty() || m_cancelled) {
        m_running.clear();
        setBusy(false);
        emit changed();
        if (!m_cancelled)
            check();
        return;
    }
    m_running = m_queue.takeFirst();
    m_output.clear();
    const updates::Manager *m = find(m_running);
    QStringList cmd = m->upgrade;
    if (m->root)
        cmd.prepend("pkexec");  // the system asks for the password in its own window
    write("$ " + cmd.join(' ') + "\n");
    const QString program = cmd.takeFirst();
    m_process.start(program, cmd);
    if (!m_process.waitForStarted(3000)) {
        write(m_process.errorString() + "\n");
        QTimer::singleShot(0, this, &UpdatesModule::upgradeNext);
    }
    emit changed();
    emit stateChanged();
}

void UpdatesModule::cancel()
{
    m_cancelled = true;
    m_queue.clear();
    m_process.terminate();
}

// ---------------------------------------------------------------- diagnostics

static QByteArray slurp(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

DiagModule::DiagModule(QObject *parent) : Module("diag", parent)
{
    m_timer.setInterval(5000);
    connect(&m_timer, &QTimer::timeout, this, &DiagModule::sample);
    m_timer.start();
    sample();
}

void DiagModule::setWatching(bool page)
{
    m_timer.setInterval(page ? 1000 : 5000);
    if (page) {
        readDisks();
        readLibraries();
        sample();
    }
}

QString DiagModule::lamp() const
{
    return m_now.value("cpu").toDouble() > 92 || m_now.value("memory").toDouble() > 92 ? "warn" : "on";
}

QString DiagModule::line() const
{
    return tr_("Процессор %1%, память %2%", qRound(m_now.value("cpu").toDouble()), qRound(m_now.value("memory").toDouble()));
}

void DiagModule::push(QVariantList &list, double v)
{
    if (list.isEmpty())
        for (int i = 0; i < 90; ++i)
            list.append(0.0);
    list.append(v);
    while (list.size() > 90)
        list.removeFirst();
}

#ifdef Q_OS_WIN
// Busy and all ticks: the whole processor first, then every core.
static QList<std::pair<qulonglong, qulonglong>> windowsTicks()
{
    static const auto query = reinterpret_cast<NTSTATUS(NTAPI *)(SYSTEM_INFORMATION_CLASS, PVOID, ULONG, PULONG)>(
        reinterpret_cast<void *>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation")));
    QList<std::pair<qulonglong, qulonglong>> out{{0, 0}};
    std::vector<SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION> cores(256);
    ULONG got = 0;
    if (!query || query(SystemProcessorPerformanceInformation, cores.data(), ULONG(cores.size() * sizeof(cores[0])), &got) != 0)
        return out;
    for (size_t i = 0; i < got / sizeof(cores[0]); ++i) {
        // KernelTime has the idle time inside
        const qulonglong all = qulonglong(cores[i].KernelTime.QuadPart + cores[i].UserTime.QuadPart), busy = all - qulonglong(cores[i].IdleTime.QuadPart);
        out.append({busy, all});
        out[0].first += busy;
        out[0].second += all;
    }
    return out;
}
#endif

void DiagModule::sample()
{
    // cpu: share of busy ticks since the last sample
    QList<Ticks> ticks;
    qulonglong rx = 0, tx = 0;
    qint64 up = 0;
#ifdef Q_OS_LINUX
    for (const QByteArray &l : slurp("/proc/stat").split('\n')) {
        if (!l.startsWith("cpu"))
            break;
        const auto f = l.simplified().split(' ');
        Ticks t;
        for (int i = 1; i < f.size() && i <= 8; ++i) {
            const qulonglong v = f[i].toULongLong();
            t.all += v;
            if (i != 4 && i != 5)
                t.busy += v;
        }
        ticks.append(t);
    }
#endif
#ifdef Q_OS_WIN
    for (const auto &[busy, all] : windowsTicks()) {
        Ticks t;
        t.busy = busy;
        t.all = all;
        ticks.append(t);
    }
#endif
    QVariantList cores;
    for (qsizetype i = 0; i < ticks.size(); ++i) {
        double v = 0;
        if (i < m_ticks.size() && ticks[i].all > m_ticks[i].all)
            v = 100.0 * double(ticks[i].busy - m_ticks[i].busy) / double(ticks[i].all - m_ticks[i].all);
        if (i == 0)
            m_now["cpu"] = v;
        else
            cores.append(v);
    }
    m_ticks = ticks;
    m_cores = cores;

#ifdef Q_OS_LINUX
    QHash<QByteArray, qint64> mem;
    for (const QByteArray &l : slurp("/proc/meminfo").split('\n'))
        if (const auto c = l.indexOf(':'); c > 0)
            mem[l.left(c)] = l.mid(c + 1).simplified().split(' ')[0].toLongLong() * 1024;
    const double total = double(std::max<qint64>(1, mem["MemTotal"]));
    m_now["memory"] = 100.0 * (total - double(mem["MemAvailable"])) / total;
    m_now["memoryText"] = paths::humanSize(qint64(total) - mem["MemAvailable"]) + " / " + paths::humanSize(qint64(total));
    m_now["swapText"] = mem["SwapTotal"] ? paths::humanSize(mem["SwapTotal"] - mem["SwapFree"]) + " / " + paths::humanSize(mem["SwapTotal"]) : QString();

    for (const QByteArray &l : slurp("/proc/net/dev").split('\n')) {
        const auto c = l.indexOf(':');
        const QByteArray name = l.left(std::max<qsizetype>(0, c)).trimmed();
        if (c < 0 || name == "lo" || name.startsWith("docker") || name.startsWith("veth") || name.startsWith("br-"))
            continue;
        const auto f = l.mid(c + 1).simplified().split(' ');
        rx += f.value(0).toULongLong();
        tx += f.value(8).toULongLong();
    }
    double hottest = 0;
    for (const QFileInfo &z : QDir("/sys/class/thermal").entryInfoList({"thermal_zone*"}, QDir::AllEntries))
        hottest = std::max(hottest, slurp(z.filePath() + "/temp").trimmed().toDouble() / 1000);
    m_now["temperature"] = hottest;
    m_now["load"] = QString::fromUtf8(slurp("/proc/loadavg").split(' ').value(0));
    up = qint64(slurp("/proc/uptime").split(' ').value(0).toDouble());
#endif
#ifdef Q_OS_WIN
    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) {
        m_now["memory"] = double(mem.dwMemoryLoad);
        m_now["memoryText"] = paths::humanSize(qint64(mem.ullTotalPhys - mem.ullAvailPhys)) + " / " + paths::humanSize(qint64(mem.ullTotalPhys));
    }
    MIB_IF_TABLE2 *table = nullptr;
    if (GetIfTable2(&table) == NO_ERROR) {
        for (ULONG i = 0; i < table->NumEntries; ++i) {
            const MIB_IF_ROW2 &r = table->Table[i];
            // Filters and virtual switches repeat the numbers of the real card.
            if (r.InterfaceAndOperStatusFlags.HardwareInterface && !r.InterfaceAndOperStatusFlags.FilterInterface) {
                rx += r.InOctets;
                tx += r.OutOctets;
            }
        }
        FreeMibTable(table);
    }
    up = qint64(GetTickCount64() / 1000);
#endif
    const qint64 at = QDateTime::currentMSecsSinceEpoch();
    if (m_at && at > m_at) {
        const double s = double(at - m_at) / 1000;
        m_now["down"] = rx >= m_rx ? double(rx - m_rx) / s : 0.0;
        m_now["up"] = tx >= m_tx ? double(tx - m_tx) / s : 0.0;
    }
    m_now["downText"] = tr_("%1/с", paths::humanSize(qint64(m_now["down"].toDouble())));
    m_now["upText"] = tr_("%1/с", paths::humanSize(qint64(m_now["up"].toDouble())));
    m_rx = rx;
    m_tx = tx;
    m_at = at;

    m_now["uptime"] = up >= 86400 ? tr_("%1 д %2 ч", up / 86400, up % 86400 / 3600) : up < 3600 ? tr_("%1 мин", up / 60) : tr_("%1 ч %2 мин", up / 3600, up % 3600 / 60);
    push(m_cpu, m_now["cpu"].toDouble());
    push(m_memory, m_now["memory"].toDouble());
    push(m_down, m_now["down"].toDouble());
    push(m_up, m_now["up"].toDouble());
    emit tick();
    emit stateChanged();
}

QVariantMap DiagModule::system() const
{
    QString cpu;
    for (const QByteArray &l : slurp("/proc/cpuinfo").split('\n'))
        if (l.startsWith("model name")) {
            cpu = QString::fromUtf8(l.mid(l.indexOf(':') + 1)).simplified();
            break;
        }
#ifdef Q_OS_WIN
    cpu = QSettings("HKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", QSettings::NativeFormat).value("ProcessorNameString").toString().simplified();
    const QString desktop = "Windows";
#else
    const QString desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP", "?") + (qEnvironmentVariableIsSet("WAYLAND_DISPLAY") ? ", Wayland" : ", X11");
#endif
    cpu.remove("(R)").remove("(TM)").remove(" CPU");
    return {{"os", QSysInfo::prettyProductName()},
            {"kernel", QSysInfo::kernelVersion()},
            {"cpu", cpu.isEmpty() ? QSysInfo::currentCpuArchitecture() : cpu},
            {"threads", QThread::idealThreadCount()},
            {"desktop", desktop},
            {"qt", QString::fromLatin1(qVersion())}};
}

void DiagModule::readDisks()
{
    m_disks.clear();
    QStringList seen;
    for (const QStorageInfo &s : QStorageInfo::mountedVolumes()) {
        const QString dev = QString::fromUtf8(s.device());
        if (!s.isValid() || !s.isReady() || s.bytesTotal() < (1LL << 30) || seen.contains(dev) || s.rootPath().startsWith("/snap") || s.rootPath().startsWith("/boot") || s.fileSystemType() == "overlay" || s.fileSystemType() == "squashfs")
            continue;
        seen.append(dev);
        m_disks.append(QVariantMap{{"path", s.rootPath()}, {"device", dev}, {"type", QString::fromUtf8(s.fileSystemType())}, {"free", paths::humanSize(s.bytesAvailable())}, {"total", paths::humanSize(s.bytesTotal())}, {"used", 100.0 * double(s.bytesTotal() - s.bytesAvailable()) / double(s.bytesTotal())}});
    }
    emit disksChanged();
}

void DiagModule::readLibraries()
{
    QMap<QString, qint64> libs;
    for (const QByteArray &l : slurp("/proc/self/maps").split('\n')) {
        const auto slash = l.indexOf('/');
        if (slash < 0 || !l.contains(".so"))
            continue;
        const QFileInfo f(QString::fromUtf8(l.mid(slash)));
        libs[f.fileName()] = f.size();
    }
#ifdef Q_OS_WIN
    std::vector<HMODULE> modules(1024);
    DWORD bytes = 0;
    if (EnumProcessModules(GetCurrentProcess(), modules.data(), DWORD(modules.size() * sizeof(HMODULE)), &bytes))
        for (size_t i = 0; i < std::min<size_t>(modules.size(), bytes / sizeof(HMODULE)); ++i) {
            wchar_t path[1024];
            if (const DWORD n = GetModuleFileNameW(modules[i], path, 1024)) {
                const QFileInfo f(QString::fromWCharArray(path, int(n)));
                libs[f.fileName()] = f.size();
            }
        }
#endif
    m_libraries.clear();
    for (auto it = libs.cbegin(); it != libs.cend(); ++it)
        m_libraries.append(QVariantMap{{"name", it.key()}, {"size", paths::humanSize(it.value())}});
    emit librariesChanged();
}

QString DiagModule::report() const
{
    const QVariantMap s = system();
    QString out;
    for (const char *k : {"os", "kernel", "cpu", "threads", "desktop", "qt"})
        out += QString("%1: %2\n").arg(k, s.value(k).toString());
    out += QString("cpu load: %1%\nmemory: %2\nuptime: %3\n").arg(qRound(m_now.value("cpu").toDouble())).arg(m_now.value("memoryText").toString(), m_now.value("uptime").toString());
    for (const QVariant &d : m_disks)
        out += QString("disk %1: %2 free of %3\n").arg(d.toMap()["path"].toString(), d.toMap()["free"].toString(), d.toMap()["total"].toString());
    return out;
}
