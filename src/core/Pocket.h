#pragma once

#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

// Buffer folder behind the screen-edge drop zone. Files are copied in, originals stay.
class Pocket
{
public:
    struct Item
    {
        QString path;
        QString name;
        qint64 size = 0;
        bool dir = false;
        QDateTime added;
    };

    explicit Pocket(const QString &dir);

    QString dir() const { return m_dir; }
    QStringList add(const QStringList &files, QString *error = nullptr);
    QString addText(const QString &text);
    bool remove(const QString &name);
    void clear();
    int dropOlderThan(int hours, const QDateTime &now = QDateTime::currentDateTime());
    QList<Item> items() const;

private:
    QString freeName(const QString &name) const;
    QString m_dir;
};
