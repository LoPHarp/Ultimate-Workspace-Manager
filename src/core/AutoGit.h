#pragma once

#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

// Safety copies of a working tree. They live in refs/uwm/wip/<branch>, so "git branch",
// the index, HEAD and the files of the project never notice them.
class AutoGit
{
public:
    struct Status
    {
        bool repo = false;
        QString branch;
        int changed = 0;
        QDateTime lastCommit;
        QString lastMessage;
        QDateTime lastSnapshot;
        int snapshots = 0;
    };
    struct Snapshot
    {
        QString hash;
        QDateTime at;
        QString message;
        int files = 0, plus = 0, minus = 0;
    };
    struct Outcome
    {
        bool made = false;
        QString hash;
        QString why;  // set when made == false
    };

    explicit AutoGit(const QString &dir) : m_dir(dir) {}

    Status status() const;
    // Is it time? Dirty tree and no manual commit for that many minutes.
    static bool due(const Status &s, int minutes, const QDateTime &now = QDateTime::currentDateTime());
    Outcome snapshot(const QString &message = "auto-backup: WIP");
    QList<Snapshot> list(int limit = 60) const;
    QString diff(const QString &hash) const;
    QStringList files(const QString &hash) const;
    // Puts the snapshot into a normal branch next to the current one, the working tree stays.
    QString restoreToBranch(const QString &hash, QString *error = nullptr);
    bool restoreFile(const QString &hash, const QString &path, const QString &to, QString *error = nullptr);
    bool forget(QString *error = nullptr);

    QString dir() const { return m_dir; }

private:
    struct Run
    {
        int code = -1;
        QByteArray out;
        QString err;
    };
    Run git(const QStringList &args, const QStringList &env = {}) const;
    QString ref() const;
    QString m_dir;
};
