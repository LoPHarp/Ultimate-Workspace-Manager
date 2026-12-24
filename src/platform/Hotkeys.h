#pragma once

#include <QHash>
#include <QKeySequence>
#include <QObject>
#include <memory>

// Global shortcuts. Order: KDE (works on Wayland too), plain X11, RegisterHotKey on Windows.
class Hotkeys : public QObject
{
    Q_OBJECT

public:
    explicit Hotkeys(QObject *parent = nullptr);
    ~Hotkeys() override;

    // kde | x11 | windows | none
    QString backend() const;
    bool set(const QString &id, const QString &title, const QKeySequence &keys, QString *error = nullptr);
    void removeAll();

signals:
    void pressed(const QString &id);

public:
    class Impl
    {
    public:
        virtual ~Impl() = default;
        virtual QString name() const = 0;
        virtual bool set(const QString &id, const QString &title, const QKeySequence &keys, QString *error) = 0;
        virtual void removeAll() = 0;
    };

private slots:
    void onKde(const QString &component, const QString &action, qlonglong time);

private:
    friend class KdeHotkeys;
    std::unique_ptr<Impl> m_impl;
};
