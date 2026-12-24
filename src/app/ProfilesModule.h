#pragma once

#include "Module.h"
#include "Processes.h"
#include "Profile.h"

#include <QProcess>

class AudioModule;
class DiscordModule;

// Plan item 2: JSON profiles, Smart Kill, launching the working set.
class ProfilesModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(QVariantList profiles READ profiles NOTIFY profilesChanged)
    Q_PROPERTY(QString current READ current NOTIFY currentChanged)
    Q_PROPERTY(QVariantMap active READ active NOTIFY currentChanged)
    Q_PROPERTY(QVariantList steps READ steps NOTIFY stepsChanged)
    Q_PROPERTY(bool switching READ switching NOTIFY stepsChanged)
    Q_PROPERTY(QVariantList running READ running NOTIFY runningChanged)
    Q_PROPERTY(QVariantList servers READ servers NOTIFY serversChanged)
    Q_PROPERTY(QString folder READ folder CONSTANT)

public:
    ProfilesModule(AudioModule *audio, DiscordModule *discord, QObject *parent);
    ~ProfilesModule() override;

    QString lamp() const override { return m_current.isEmpty() ? "off" : "on"; }
    QString line() const override;

    QVariantList profiles() const;
    QString current() const { return m_current; }
    QVariantMap active() const { return get(m_current); }
    QVariantList steps() const { return m_steps; }
    bool switching() const { return m_switching; }
    QVariantList running() const;
    QVariantList servers() const;
    QString folder() const { return m_store.dir(); }

    Q_INVOKABLE QVariantMap get(const QString &id) const;
    Q_INVOKABLE void save(const QVariantMap &profile);
    Q_INVOKABLE QString create(const QString &name);
    Q_INVOKABLE void remove(const QString &id);
    // What switching would do, nothing is touched.
    Q_INVOKABLE QVariantMap plan(const QString &id);
    Q_INVOKABLE void switchTo(const QString &id);
    Q_INVOKABLE void scan();
    Q_INVOKABLE void closeApp(const QString &id);
    Q_INVOKABLE void stopServer(int pid);
    Q_INVOKABLE void runItem(const QVariantMap &item);
    Q_INVOKABLE QVariantList installedApps(const QString &filter) const;

signals:
    void profilesChanged();
    void currentChanged();
    void stepsChanged();
    void runningChanged();
    void serversChanged();
    void switched(const QVariantMap &profile);

private:
    const Profile *find(const QString &id) const;
    int addStep(const QString &icon, const QString &text);
    void setStep(int row, const QString &state, const QString &text = {});
    void closeVictims(const QList<RunningApp> &victims, std::function<void()> then);
    void launch(const Profile &p);
    bool start(const LaunchItem &item, QString *error);
    void finish();

    struct Server
    {
        QProcess *process;
        QString title, command, log;
    };

    AudioModule *m_audio;
    DiscordModule *m_discord;
    ProfileStore m_store;
    QList<Profile> m_profiles;
    ProcessScanner m_scanner;
    QList<RunningApp> m_running;
    QVariantList m_steps;
    QList<Server> m_servers;
    QString m_current;
    bool m_switching = false;
    int m_pending = 0;
};
