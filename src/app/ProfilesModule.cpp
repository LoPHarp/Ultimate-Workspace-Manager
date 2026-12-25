#include "ProfilesModule.h"

#include "AudioModule.h"
#include "Paths.h"
#include "Shell.h"
#include "SystemModules.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QStandardPaths>
#include <QUrl>

#ifdef Q_OS_UNIX
#include <csignal>
#include <unistd.h>
#endif
#ifdef Q_OS_LINUX
#include <sys/prctl.h>
#endif

static uint myUid()
{
#ifdef Q_OS_UNIX
    return getuid();
#else
    return 0;
#endif
}

ProfilesModule::ProfilesModule(AudioModule *audio, DiscordModule *discord, QObject *parent)
    : Module("profiles", parent), m_audio(audio), m_discord(discord), m_store(paths::config() + "/profiles")
{
    m_profiles = m_store.load();
    m_scanner.setDesktopApps(ProcessScanner::readDesktopApps());
    m_current = setting("profiles.current").toString();
    if (!find(m_current))
        m_current = m_profiles.value(0).id;
    scan();
}

ProfilesModule::~ProfilesModule()
{
    for (const Server &s : std::as_const(m_servers)) {
        s.process->disconnect(this);
        stopServer(int(s.process->processId()));
        if (!s.process->waitForFinished(1500))
            s.process->kill();
    }
}

const Profile *ProfilesModule::find(const QString &id) const
{
    for (const Profile &p : m_profiles)
        if (p.id == id)
            return &p;
    return nullptr;
}

QString ProfilesModule::line() const
{
    const Profile *p = find(m_current);
    return p ? tr_("Сейчас: %1", tr_(p->name.toUtf8())) : tr_("Профиль не выбран");
}

QVariantList ProfilesModule::profiles() const
{
    QVariantList l;
    for (const Profile &p : m_profiles)
        l.append(p.toJson().toVariantMap());
    return l;
}

QVariantMap ProfilesModule::get(const QString &id) const
{
    const Profile *p = find(id);
    return p ? p->toJson().toVariantMap() : QVariantMap();
}

void ProfilesModule::save(const QVariantMap &map)
{
    const Profile p = Profile::fromJson(QJsonObject::fromVariantMap(map));
    QString error;
    if (!m_store.save(p, &error)) {
        emit toast(error, 3);
        return;
    }
    for (Profile &x : m_profiles)
        if (x.id == p.id)
            x = p;
    emit profilesChanged();
    if (p.id == m_current)
        emit currentChanged();
    emit stateChanged();
}

QString ProfilesModule::create(const QString &name)
{
    Profile p;
    p.id = ProfileStore::makeId(name);
    p.name = name.trimmed().isEmpty() ? tr_("Новый профиль") : name.trimmed();
    static const char *colors[] = {"#35d6c0", "#c06bff", "#ff7a45", "#5aa9ff", "#a8d94a"};
    p.color = colors[m_profiles.size() % 5];
    p.icon = "rocket-launch";
    p.shape = int(m_profiles.size() % 3);
    m_profiles.append(p);
    m_store.save(p);
    emit profilesChanged();
    return p.id;
}

void ProfilesModule::remove(const QString &id)
{
    if (m_profiles.size() <= 1) {
        emit toast(tr_("Последний профиль удалить нельзя"), 2);
        return;
    }
    m_store.remove(id);
    m_profiles.removeIf([&id](const Profile &p) { return p.id == id; });
    if (m_current == id) {
        m_current = m_profiles[0].id;
        remember("profiles.current", m_current);
        emit currentChanged();
    }
    emit profilesChanged();
}

static QVariantMap appMap(const RunningApp &a)
{
    return {{"id", a.id}, {"name", a.name}, {"icon", a.icon}, {"exec", a.exec}, {"count", a.pids.size()}, {"memory", paths::humanSize(a.rss)}, {"bytes", a.rss}, {"protected", a.isProtected}};
}

void ProfilesModule::scan()
{
    m_running = m_scanner.group(ProcessScanner::scan(), myUid(), QCoreApplication::applicationPid());
    emit runningChanged();
}

QVariantList ProfilesModule::running() const
{
    QVariantList l;
    for (const RunningApp &a : m_running)
        l.append(appMap(a));
    return l;
}

QVariantMap ProfilesModule::plan(const QString &id)
{
    const Profile *p = find(id);
    if (!p)
        return {};
    scan();
    QVariantList close, keep, run;
    qint64 freed = 0;
    // Listed even while Smart Kill is off, so that the list can be checked before it is armed.
    for (const RunningApp &a : smartkill::victims(m_running, p->keep)) {
        close.append(appMap(a));
        freed += a.rss;
    }
    for (const RunningApp &a : std::as_const(m_running))
        if (!a.isProtected && std::none_of(close.begin(), close.end(), [&a](const QVariant &v) { return v.toMap()["id"] == a.id; }))
            keep.append(appMap(a));
    for (const LaunchItem &i : p->launch)
        if (i.enabled)
            run.append(i.toJson().toVariantMap());
    return {{"close", close}, {"keep", keep}, {"launch", run}, {"freed", paths::humanSize(freed)}, {"output", p->sink}, {"micPreset", p->micPreset}, {"discord", p->discordDetails}};
}

int ProfilesModule::addStep(const QString &icon, const QString &text)
{
    m_steps.append(QVariantMap{{"icon", icon}, {"text", text}, {"state", "run"}});
    emit stepsChanged();
    return int(m_steps.size()) - 1;
}

void ProfilesModule::setStep(int row, const QString &state, const QString &text)
{
    if (row >= m_steps.size())
        return;
    QVariantMap m = m_steps[row].toMap();
    m["state"] = state;
    if (!text.isEmpty())
        m["text"] = text;
    m_steps[row] = m;
    emit stepsChanged();
}

void ProfilesModule::closeVictims(const QList<RunningApp> &victims, std::function<void()> then)
{
    if (victims.isEmpty()) {
        then();
        return;
    }
    QList<qint64> all;
    QStringList names;
    qint64 rss = 0;
    for (const RunningApp &a : victims) {
        all += a.pids;
        names += a.name;
        rss += a.rss;
    }
    const int row = addStep("x-circle", tr_("Закрываю: %1", names.join(", ")));
    smartkill::close(all);
    // Four seconds to save and leave, then the hard way.
    auto *timer = new QTimer(this);
    timer->setInterval(200);
    connect(timer, &QTimer::timeout, this, [=, this, tries = 0]() mutable {
        const QList<qint64> left = smartkill::alive(all);
        if (!left.isEmpty() && ++tries < 20)
            return;
        if (!left.isEmpty())
            smartkill::force(left);
        timer->stop();
        timer->deleteLater();
        const QString what = tr_("Закрыто: %1. Освободилось %2", names.join(", "), paths::humanSize(rss));
        setStep(row, "ok", what);
        say(Journal::Good, what);
        then();
    });
    timer->start();
}

void ProfilesModule::switchTo(const QString &id)
{
    const Profile *found = find(id);
    if (!found || m_switching)
        return;
    const Profile p = *found;
    m_switching = true;
    m_steps.clear();
    m_current = id;
    remember("profiles.current", id);
    emit currentChanged();
    emit stateChanged();
    emit stepsChanged();
    scan();
    closeVictims(p.kill ? smartkill::victims(m_running, p.keep) : QList<RunningApp>(), [this, p] {
        if (!p.sink.isEmpty()) {
            const int row = addStep("speaker-high", tr_("Звук: %1", p.sink));
            const bool ok = m_audio->applyOutput(p.sink);
            setStep(row, ok ? "ok" : "bad", ok ? QString() : tr_("Нет устройства «%1»", p.sink));
        }
        if (!p.micPreset.isEmpty()) {
            m_audio->usePreset(p.micPreset);
            setStep(addStep("microphone", tr_("Пресет микрофона: %1", tr_(m_audio->mic()["name"].toString().toUtf8()))), "ok");
        }
        if (m_discord->followProfile()) {
            m_discord->applyProfile(p);
            if (!p.discordDetails.isEmpty())
                setStep(addStep("discord-logo", tr_("Discord: %1", tr_(p.discordDetails.toUtf8()))), "ok");
        }
        // Servers of the profile that is being left go down, unless the new one needs them too.
        for (const Server &s : std::as_const(m_servers))
            if (std::none_of(p.launch.begin(), p.launch.end(), [&s](const LaunchItem &i) { return i.enabled && i.type == "server" && paths::expand(i.target) == s.command; })) {
                setStep(addStep("plugs", tr_("Останавливаю сервер: %1", s.title)), "ok");
                stopServer(int(s.process->processId()));
            }
        launch(p);
    });
}

void ProfilesModule::launch(const Profile &p)
{
    m_pending = 1;
    for (const LaunchItem &item : p.launch) {
        if (!item.enabled || item.target.isEmpty())
            continue;
        static const QHash<QString, QString> icons{{"app", "app-window"}, {"script", "terminal"}, {"server", "plugs-connected"}, {"folder", "folder"}, {"url", "link"}, {"mount", "hard-drives"}};
        const QString title = item.title.isEmpty() ? item.target.section('/', -1) : item.title;
        const int row = addStep(icons.value(item.type, "play"), item.delay ? tr_("%1, через %2 с", title, item.delay) : title);
        ++m_pending;
        QTimer::singleShot(item.delay * 1000 + 60, this, [this, item, row, title] {
            QString error;
            const QString program = QProcess::splitCommand(item.target).value(0).section('/', -1);
            const bool already = item.type == "app" && std::any_of(m_running.begin(), m_running.end(), [&program](const RunningApp &a) { return a.exec.compare(program, Qt::CaseInsensitive) == 0; });
            const bool ok = already || start(item, &error);
            setStep(row, ok ? "ok" : "bad", already ? tr_("%1: уже работает", title) : ok ? title : title + ": " + error);
            if (!ok)
                say(Journal::Bad, title + ": " + error);
            finish();
        });
    }
    finish();
}

void ProfilesModule::finish()
{
    if (--m_pending > 0)
        return;
    m_switching = false;
    const Profile *p = find(m_current);
    say(Journal::Good, tr_("Профиль «%1» включён", tr_(p->name.toUtf8())));
    emit stepsChanged();
    emit switched(active());
    QTimer::singleShot(700, this, &ProfilesModule::scan);
}

bool ProfilesModule::start(const LaunchItem &item, QString *error)
{
    const QString target = paths::expand(item.target), cwd = item.cwd.isEmpty() ? QDir::homePath() : paths::expand(item.cwd);
    if (item.type == "url")
        return QDesktopServices::openUrl(QUrl::fromUserInput(target)) || (*error = tr_("ссылка не открылась"), false);
    if (item.type == "folder") {
        if (!QFileInfo(target).isDir()) {
            *error = tr_("такой папки нет");
            return false;
        }
        return QDesktopServices::openUrl(QUrl::fromLocalFile(target)) || (*error = tr_("папка не открылась"), false);
    }
    if (item.type == "mount") {
        // "user@host:/dir" goes through sshfs, a device through udisks, anything else through fstab.
        QDir().mkpath(cwd);
        QProcess p;
        if (target.contains(':'))
            p.start("sshfs", {target, cwd, "-o", "reconnect"});
        else if (target.startsWith("/dev/"))
            p.start("udisksctl", {"mount", "-b", target});
        else
            p.start("mount", {target});
        const bool ok = p.waitForFinished(10000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
        const QString said = QString::fromUtf8(p.readAllStandardError()).trimmed();
        if (!ok && !said.contains("already mounted", Qt::CaseInsensitive)) {
            *error = said.isEmpty() ? tr_("не подключилось") : said;
            return false;
        }
        return true;
    }
    if (!QDir(cwd).exists()) {
        *error = tr_("нет папки %1", item.cwd);
        return false;
    }
    if (item.type == "server") {
        for (const Server &s : std::as_const(m_servers))
            if (s.command == target && s.process->state() != QProcess::NotRunning)
                return true;  // already up
        auto *p = new QProcess(this);
        p->setWorkingDirectory(cwd);
        p->setProcessChannelMode(QProcess::MergedChannels);
#ifdef Q_OS_UNIX
        p->setChildProcessModifier([] {
            ::setsid();
#ifdef Q_OS_LINUX
            ::prctl(PR_SET_PDEATHSIG, SIGTERM);  // not to outlive this program, however it ends
#endif
        });
#endif
        m_servers.append({p, item.title.isEmpty() ? target : item.title, target, {}});
        connect(p, &QProcess::readyRead, this, [this, p] {
            for (Server &s : m_servers)
                if (s.process == p)
                    s.log = (s.log + QString::fromUtf8(p->readAll())).right(4000);
            emit serversChanged();
        });
        connect(p, &QProcess::finished, this, [this, p](int code) {
            for (qsizetype i = 0; i < m_servers.size(); ++i)
                if (m_servers[i].process == p) {
                    const bool asked = p->property("asked").toBool();
                    say(code && !asked ? Journal::Bad : Journal::Info, asked ? tr_("Сервер «%1» остановлен", m_servers[i].title) : tr_("Сервер «%1» остановился, код %2", m_servers[i].title, code));
                    m_servers.removeAt(i);
                    break;
                }
            p->deleteLater();
            emit serversChanged();
        });
#ifdef Q_OS_UNIX
        const auto [program, arguments] = shell::line("exec " + target);
#else
        const auto [program, arguments] = shell::line(target);
#endif
        p->start(program, arguments);
        const bool ok = p->waitForStarted(2000);
        emit serversChanged();
        return ok || (*error = p->errorString(), false);
    }
    if (item.type == "script") {
        const auto [program, arguments] = shell::line(target);
        return QProcess::startDetached(program, arguments, cwd) || (*error = tr_("не запустился"), false);
    }
    QStringList parts = QProcess::splitCommand(target);
    if (parts.isEmpty())
        return false;
    const QString program = parts.takeFirst();
    if (!QFileInfo(program).isAbsolute() && QStandardPaths::findExecutable(program).isEmpty()) {
        *error = tr_("программа не найдена");
        return false;
    }
    return QProcess::startDetached(program, parts, cwd) || (*error = tr_("не запустился"), false);
}

void ProfilesModule::runItem(const QVariantMap &item)
{
    QString error;
    const LaunchItem i = LaunchItem::fromJson(QJsonObject::fromVariantMap(item));
    if (start(i, &error))
        emit toast(tr_("Запущено: %1", i.title.isEmpty() ? i.target : i.title), 1);
    else
        emit toast(error, 3);
}

void ProfilesModule::closeApp(const QString &id)
{
    for (const RunningApp &a : std::as_const(m_running))
        if (a.id == id && !a.isProtected) {
            closeVictims({a}, [this] { scan(); });
            return;
        }
}

QVariantList ProfilesModule::servers() const
{
    QVariantList l;
    for (const Server &s : m_servers)
        l.append(QVariantMap{{"pid", s.process->processId()}, {"title", s.title}, {"command", s.command}, {"log", s.log}});
    return l;
}

void ProfilesModule::stopServer(int pid)
{
#ifdef Q_OS_UNIX
    for (const Server &s : std::as_const(m_servers))
        if (pid > 0 && s.process->processId() == pid) {
            s.process->setProperty("asked", true);
            ::kill(-pid_t(pid), SIGTERM);  // the whole group: a shell script may have children
        }
#else
    for (const Server &s : std::as_const(m_servers))
        if (pid > 0 && s.process->processId() == pid) {
            s.process->setProperty("asked", true);
            QProcess::startDetached("taskkill", {"/PID", QString::number(pid), "/T", "/F"});
        }
#endif
}

QVariantList ProfilesModule::installedApps(const QString &filter) const
{
    QVariantList l;
    for (const DesktopApp &a : m_scanner.desktopApps())
        if (filter.isEmpty() || a.name.contains(filter, Qt::CaseInsensitive) || a.exec.contains(filter, Qt::CaseInsensitive)) {
            l.append(QVariantMap{{"id", a.id}, {"name", a.name}, {"icon", a.icon}, {"exec", a.exec}, {"command", a.command}});
            if (l.size() >= 40)
                break;
        }
    return l;
}
