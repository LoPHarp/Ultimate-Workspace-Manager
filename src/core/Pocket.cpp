#include "Pocket.h"

#include "I18n.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

static bool copyTree(const QString &from, const QString &to)
{
    const QFileInfo info(from);
    if (info.isDir()) {
        if (!QDir().mkpath(to))
            return false;
        const QDir dir(from);
        for (const QString &name : dir.entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot | QDir::NoSymLinks))
            if (!copyTree(dir.filePath(name), to + "/" + name))
                return false;
        return true;
    }
    return QFile::copy(from, to);
}

Pocket::Pocket(const QString &dir) : m_dir(dir)
{
    QDir().mkpath(dir);
}

QString Pocket::freeName(const QString &name) const
{
    const QFileInfo info(name);
    QString candidate = name;
    for (int n = 2; QFileInfo::exists(m_dir + "/" + candidate); ++n)
        candidate = info.suffix().isEmpty() ? QString("%1 (%2)").arg(name).arg(n)
                                            : QString("%1 (%2).%3").arg(info.completeBaseName()).arg(n).arg(info.suffix());
    return candidate;
}

QStringList Pocket::add(const QStringList &files, QString *error)
{
    QStringList added;
    for (const QString &f : files) {
        const QFileInfo info(f);
        // Dragging out of the pocket and back must not make copies.
        if (info.absolutePath() == QFileInfo(m_dir).absoluteFilePath())
            continue;
        if (!info.exists()) {
            if (error)
                *error = tr_("Файла больше нет: %1", info.fileName());
            continue;
        }
        const QString name = freeName(info.fileName());
        const QString to = m_dir + "/" + name;
        if (!copyTree(info.absoluteFilePath(), to)) {
            if (error)
                *error = tr_("Не скопировался: %1", info.fileName());
            continue;
        }
        QFile stamp(to);
        if (!info.isDir() && stamp.open(QIODevice::ReadWrite))
            stamp.setFileTime(QDateTime::currentDateTime(), QFileDevice::FileModificationTime);
        added.append(name);
    }
    return added;
}

QString Pocket::addText(const QString &text)
{
    static const QRegularExpression bad(R"([^\p{L}\p{N} _-]+)");
    QString title = text.trimmed().section('\n', 0, 0).left(32);
    if (title.size() == 32 && title.contains(' '))
        title = title.section(' ', 0, -2);  // up to a whole word
    title = title.remove(bad).trimmed();
    const QString name = freeName((title.isEmpty() ? tr_("Текст") : title) + ".txt");
    QFile f(m_dir + "/" + name);
    if (!f.open(QIODevice::WriteOnly))
        return {};
    f.write(text.toUtf8());
    return name;
}

bool Pocket::remove(const QString &name)
{
    if (name.isEmpty() || name.contains('/') || name == "." || name == "..")
        return false;
    const QString path = m_dir + "/" + name;
    return QFileInfo(path).isDir() ? QDir(path).removeRecursively() : QFile::remove(path);
}

void Pocket::clear()
{
    for (const Item &i : items())
        remove(i.name);
}

int Pocket::dropOlderThan(int hours, const QDateTime &now)
{
    int n = 0;
    if (hours > 0)
        for (const Item &i : items())
            if (i.added.secsTo(now) > hours * 3600 && remove(i.name))
                ++n;
    return n;
}

QList<Pocket::Item> Pocket::items() const
{
    QList<Item> out;
    for (const QFileInfo &f : QDir(m_dir).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::Time)) {
        qint64 size = f.size();
        if (f.isDir()) {
            size = 0;
            for (QDirIterator it(f.absoluteFilePath(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext();)
                size += it.nextFileInfo().size();
        }
        out.append({f.absoluteFilePath(), f.fileName(), size, f.isDir(), f.lastModified()});
    }
    return out;
}
