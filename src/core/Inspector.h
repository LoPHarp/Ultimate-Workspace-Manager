#pragma once

#include <QDateTime>
#include <QJsonArray>
#include <QString>
#include <QVariantList>

// "What is this?" for a selected piece of text. Everything here works offline.
class Inspector
{
public:
    bool loadReference(const QString &path);

    // Cards for the HUD, best guess first:
    // {title, kind, icon, body, code, link, rows: [{k, v}]}
    QVariantList inspect(const QString &text, const QDateTime &now = QDateTime::currentDateTimeUtc()) const;

    int referenceSize() const { return int(m_reference.size()); }

private:
    QVariantList reference(const QString &text) const;
    QJsonArray m_reference;
};
