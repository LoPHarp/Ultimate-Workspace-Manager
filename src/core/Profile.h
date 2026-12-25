#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

struct LaunchItem
{
    QString type = "app";  // app | script | server | folder | url | mount
    QString title;
    QString target;  // command, path, address; for mount: what to mount
    QString cwd;     // for mount: where to
    int delay = 0;   // seconds before the start
    bool enabled = true;

    QJsonObject toJson() const;
    static LaunchItem fromJson(const QJsonObject &o);
};

struct Profile
{
    QString id;
    QString name;
    QString icon = "code";
    QString color = "#7d7bff";
    int shape = 0;           // form of the core on the home screen
    bool kill = false;       // Smart Kill on switch
    QStringList keep;        // white list
    QList<LaunchItem> launch;
    QString sink;            // sound output, empty = leave as is
    QString micPreset;       // empty = leave as is
    QString discordDetails;  // empty = no activity
    QString discordState;

    QJsonObject toJson() const;
    static Profile fromJson(const QJsonObject &o);
};

// One JSON file per profile, so they can be edited by hand and carried to another computer.
class ProfileStore
{
public:
    explicit ProfileStore(const QString &dir) : m_dir(dir) {}

    QList<Profile> load();
    bool save(const Profile &p, QString *error = nullptr) const;
    bool remove(const QString &id) const;
    static QList<Profile> defaults();
    static QString makeId(const QString &name);
    QString dir() const { return m_dir; }

private:
    QString m_dir;
};
