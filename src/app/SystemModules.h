#pragma once

#include "DiscordRpc.h"
#include "Module.h"
#include "Profile.h"
#include "Updates.h"

#include <QDateTime>
#include <QProcess>

// Plan item 14
class DiscordModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(bool follow READ followProfile WRITE setFollow NOTIFY changed)
    Q_PROPERTY(QString clientId READ clientId WRITE setClientId NOTIFY changed)
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(QString user READ user NOTIFY changed)
    Q_PROPERTY(QVariantMap activity READ activity NOTIFY changed)
    Q_PROPERTY(QVariantList library READ library NOTIFY libraryChanged)
    Q_PROPERTY(double startedAt READ startedAt NOTIFY changed)

public:
    explicit DiscordModule(QObject *parent);

    QString lamp() const override;
    QString line() const override;
    bool enabled() const { return setting("discord.on", false).toBool(); }
    void setEnabled(bool on);
    bool followProfile() const { return setting("discord.follow", true).toBool(); }
    void setFollow(bool on);
    QString clientId() const { return setting("discord.id").toString(); }
    void setClientId(const QString &id);
    QString state() const;
    QString user() const { return m_rpc.user(); }
    QVariantMap activity() const { return setting("discord.activity").toMap(); }
    QVariantList library() const;
    double startedAt() const { return double(m_start); }

    void applyProfile(const Profile &p);

    Q_INVOKABLE void set(const QString &key, const QVariant &value);
    Q_INVOKABLE void use(int row);
    Q_INVOKABLE void keep();             // current activity -> library
    Q_INVOKABLE void forget(int row);
    Q_INVOKABLE void restartTimer(int minutesAgo);

signals:
    void changed();
    void libraryChanged();

private:
    void push();
    DiscordRpc m_rpc;
    QTimer m_later;
    qint64 m_start = 0;
};

// Plan item 15
class UpdatesModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(QVariantList managers READ managers NOTIFY changed)
    Q_PROPERTY(QVariantList packages READ packages NOTIFY changed)
    Q_PROPERTY(QString log READ log NOTIFY logChanged)
    Q_PROPERTY(QString running READ running NOTIFY changed)
    Q_PROPERTY(QString checkedAt READ checkedAt NOTIFY changed)
    Q_PROPERTY(bool daily READ daily WRITE setDaily NOTIFY changed)

public:
    explicit UpdatesModule(QObject *parent);

    QString lamp() const override;
    QString line() const override;
    QVariantList managers() const;
    QVariantList packages() const;
    QString log() const { return m_log; }
    QString running() const { return m_running; }
    QString checkedAt() const { return m_packages.isEmpty() ? QString() : setting("updates.at").toString(); }
    bool daily() const { return setting("updates.daily", true).toBool(); }
    void setDaily(bool on);

    Q_INVOKABLE void check();
    Q_INVOKABLE void upgrade(const QString &managerId);  // empty = everything
    Q_INVOKABLE void cancel();
    Q_INVOKABLE QString command(const QString &managerId) const;

signals:
    void changed();
    void logChanged();

private:
    void checkNext();
    void upgradeNext();
    void store() const;
    void restore();
    void write(const QString &text);
    const updates::Manager *find(const QString &id) const;

    QList<updates::Manager> m_found;
    QHash<QString, QList<updates::Package>> m_packages;
    QHash<QString, QString> m_errors;
    QStringList m_queue;
    QProcess m_process;
    QString m_log, m_running;
    QByteArray m_output;
    bool m_checking = false, m_cancelled = false;
    QTimer m_timer;
};

// State of the machine. Works as advertised, and one line of it is not what it seems.
class DiagModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap system READ system CONSTANT)
    Q_PROPERTY(QVariantMap now READ now NOTIFY tick)
    Q_PROPERTY(QVariantList cpu READ cpu NOTIFY tick)
    Q_PROPERTY(QVariantList memory READ memory NOTIFY tick)
    Q_PROPERTY(QVariantList down READ down NOTIFY tick)
    Q_PROPERTY(QVariantList up READ up NOTIFY tick)
    Q_PROPERTY(QVariantList cores READ cores NOTIFY tick)
    Q_PROPERTY(QVariantList disks READ disks NOTIFY disksChanged)
    Q_PROPERTY(QVariantList libraries READ libraries NOTIFY librariesChanged)

public:
    explicit DiagModule(QObject *parent);

    QString lamp() const override;
    QString line() const override;
    QVariantMap system() const;
    QVariantMap now() const { return m_now; }
    QVariantList cpu() const { return m_cpu; }
    QVariantList memory() const { return m_memory; }
    QVariantList down() const { return m_down; }
    QVariantList up() const { return m_up; }
    QVariantList cores() const { return m_cores; }
    QVariantList disks() const { return m_disks; }
    QVariantList libraries() const { return m_libraries; }

    Q_INVOKABLE void setWatching(bool page);
    Q_INVOKABLE QString report() const;

signals:
    void tick();
    void disksChanged();
    void librariesChanged();

private:
    void sample();
    void readDisks();
    void readLibraries();
    static void push(QVariantList &list, double v);

    struct Ticks
    {
        qulonglong busy = 0, all = 0;
    };
    QTimer m_timer;
    QVariantMap m_now;
    QVariantList m_cpu, m_memory, m_down, m_up, m_cores, m_disks, m_libraries;
    QList<Ticks> m_ticks;
    qulonglong m_rx = 0, m_tx = 0;
    qint64 m_at = 0;
};
