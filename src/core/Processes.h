#pragma once

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

struct DesktopApp
{
    QString id;      // org.kde.dolphin
    QString name;    // Dolphin
    QString exec;    // file name of the binary
    QString command; // full Exec without %u
    QString icon;
};

struct ProcessInfo
{
    qint64 pid = 0;
    qint64 parent = 0;
    uint uid = 0;
    QString name;
    QString exe;
    QString cmd;
    QString cgroup;
    qint64 rss = 0;
    qulonglong cpuTicks = 0;
};

struct RunningApp
{
    QString id, name, icon, exec;
    QList<qint64> pids;
    qint64 rss = 0;
    bool isProtected = false;
};

// Groups raw processes into programs a person knows by name.
class ProcessScanner
{
public:
    ProcessScanner();

    void setDesktopApps(const QList<DesktopApp> &apps);
    static QList<DesktopApp> readDesktopApps(const QStringList &dirs = {});
    const QList<DesktopApp> &desktopApps() const { return m_apps; }

    static QList<ProcessInfo> scan(const QString &proc = "/proc");
    QList<RunningApp> group(const QList<ProcessInfo> &processes, uint uid, qint64 self) const;

    // The desktop, sound, session: never offered for closing.
    static bool isProtected(const QString &binary);

private:
    const DesktopApp *find(const ProcessInfo &p) const;
    QList<DesktopApp> m_apps;
    QHash<QString, int> m_byExec;
    QHash<QString, int> m_byId;
};

namespace smartkill {

// Programs outside of the white list. Names match by binary, id or title, any case.
QList<RunningApp> victims(const QList<RunningApp> &running, const QStringList &keep);
bool matches(const RunningApp &app, const QString &name);

// Asks politely (SIGTERM, WM_CLOSE). alive() tells who is still there, force() does not ask.
void close(const QList<qint64> &pids);
QList<qint64> alive(const QList<qint64> &pids);
void force(const QList<qint64> &pids);

}
