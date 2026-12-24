#pragma once

#include <QDateTime>
#include <QObject>
#include <QVariantList>

// Everything the modules did, newest first. The home screen turns new lines into pulses.
class Journal : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList entries READ entries NOTIFY changed)

public:
    static Journal &instance();

    enum Level { Info, Good, Warn, Bad };
    void add(const QString &module, Level level, const QString &text);
    QVariantList entries() const { return m_entries; }
    Q_INVOKABLE void clear();
    Q_INVOKABLE int countToday(const QString &module) const;

    void load(const QString &path);

signals:
    void changed();
    void event(const QString &module, int level, const QString &text);

private:
    void write(const QVariantMap &entry);
    QVariantList m_entries;
    QString m_path;
};

inline void journal(const QString &module, Journal::Level level, const QString &text)
{
    Journal::instance().add(module, level, text);
}
