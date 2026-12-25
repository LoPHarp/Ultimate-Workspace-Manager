#include "Journal.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

Journal &Journal::instance()
{
    static Journal self;
    return self;
}

void Journal::load(const QString &path)
{
    m_path = path;
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
        QList<QByteArray> lines = f.readAll().split('\n');
        lines.removeAll(QByteArray());
        for (qsizetype i = std::max<qsizetype>(0, lines.size() - 300); i < lines.size(); ++i)
            m_entries.prepend(QJsonDocument::fromJson(lines[i]).object().toVariantMap());
        f.close();
        if (lines.size() > 3000 && f.open(QIODevice::WriteOnly))
            f.write(lines.mid(lines.size() - 1000).join('\n') + "\n");
    }
    emit changed();
}

void Journal::add(const QString &module, Level level, const QString &text)
{
    const QVariantMap e{{"at", QDateTime::currentDateTime().toString(Qt::ISODate)}, {"module", module}, {"level", int(level)}, {"text", text}};
    // The same news twice in a row is one line with a fresh time.
    const QVariantMap last = m_entries.isEmpty() ? QVariantMap() : m_entries.first().toMap();
    if (last["module"] == module && last["text"] == text)
        m_entries.removeFirst();
    m_entries.prepend(e);
    while (m_entries.size() > 300)
        m_entries.removeLast();
    write(e);
    emit changed();
    emit event(module, int(level), text);
}

void Journal::write(const QVariantMap &entry)
{
    QFile f(m_path);
    if (!m_path.isEmpty() && f.open(QIODevice::Append))
        f.write(QJsonDocument(QJsonObject::fromVariantMap(entry)).toJson(QJsonDocument::Compact) + "\n");
}

void Journal::clear()
{
    m_entries.clear();
    if (!m_path.isEmpty())
        QFile::remove(m_path);
    emit changed();
}

int Journal::countToday(const QString &module) const
{
    const QString today = QDate::currentDate().toString(Qt::ISODate);
    int n = 0;
    for (const QVariant &v : m_entries) {
        const QVariantMap e = v.toMap();
        if (e["module"] == module && e["at"].toString().startsWith(today))
            ++n;
    }
    return n;
}
