#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

struct DownloadRule
{
    QString name;
    QString icon;
    QStringList exts;
    QString folder;  // relative to the target root or absolute
    bool enabled = true;

    QJsonObject toJson() const;
    static DownloadRule fromJson(const QJsonObject &o);
};

struct DownloadMove
{
    QString from;
    QString to;
    QString rule;
    qint64 size = 0;
    bool duplicate = false;  // the same bytes are already there
};

class DownloadsSorter
{
public:
    static QList<DownloadRule> defaultRules();

    void setRules(const QList<DownloadRule> &rules) { m_rules = rules; }
    void setSource(const QString &dir) { m_source = dir; }
    void setTarget(const QString &dir) { m_target = dir; }
    void setMinAge(int seconds) { m_minAge = seconds; }

    // Nothing is touched: the list of what apply() would do.
    QList<DownloadMove> plan(const QDateTime &now = QDateTime::currentDateTime()) const;
    // Returns what was really moved. Every batch goes to the journal and can be undone.
    QList<DownloadMove> apply(const QList<DownloadMove> &moves, const QString &journalPath) const;
    static int undoLast(const QString &journalPath, QString *error = nullptr);

    static bool unfinished(const QString &fileName);

private:
    const DownloadRule *match(const QString &fileName) const;

    QList<DownloadRule> m_rules;
    QString m_source;
    QString m_target;
    int m_minAge = 20;
};
