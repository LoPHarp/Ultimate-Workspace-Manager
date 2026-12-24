#pragma once

#include "I18n.h"
#include "Journal.h"

#include <QHash>
#include <QObject>
#include <QTimer>
#include <QVariant>

// settings.json, keys like "downloads.auto"
class Settings
{
public:
    static Settings &instance();
    QVariant get(const QString &key, const QVariant &fallback = {}) const { return m_map.value(key, fallback); }
    void set(const QString &key, const QVariant &value);
    void load(const QString &path);
    void flush();

private:
    Settings();
    QVariantMap m_map;
    QString m_path;
    QTimer m_later;
};

inline QVariant setting(const QString &key, const QVariant &fallback = {}) { return Settings::instance().get(key, fallback); }
inline void remember(const QString &key, const QVariant &value) { Settings::instance().set(key, value); }

// One tile of the home screen, one page of the program.
class Module : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString lamp READ lamp NOTIFY stateChanged)  // on | off | warn | bad
    Q_PROPERTY(QString line READ line NOTIFY stateChanged)  // one line about what is going on
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    Module(const QString &id, QObject *parent) : QObject(parent), m_id(id) {}

    QString id() const { return m_id; }
    virtual QString lamp() const = 0;
    virtual QString line() const = 0;
    bool busy() const { return m_busy; }

    void say(Journal::Level level, const QString &text) { journal(m_id, level, text); }

signals:
    void stateChanged();
    void busyChanged();
    // Message at the bottom of the window: 1 good, 2 warning, 3 error
    void toast(const QString &text, int level);

protected:
    void setBusy(bool b)
    {
        if (m_busy != b) {
            m_busy = b;
            emit busyChanged();
            emit stateChanged();
        }
    }

private:
    QString m_id;
    bool m_busy = false;
};
