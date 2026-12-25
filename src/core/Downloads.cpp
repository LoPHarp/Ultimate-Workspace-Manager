#include "Downloads.h"

#include "I18n.h"
#include "Paths.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QSet>

QJsonObject DownloadRule::toJson() const
{
    return {{"name", name}, {"icon", icon}, {"exts", QJsonArray::fromStringList(exts)}, {"folder", folder}, {"enabled", enabled}};
}

DownloadRule DownloadRule::fromJson(const QJsonObject &o)
{
    DownloadRule r;
    r.name = o["name"].toString();
    r.icon = o["icon"].toString("file");
    for (const auto &e : o["exts"].toArray())
        r.exts.append(e.toString().toLower());
    r.folder = o["folder"].toString();
    r.enabled = o["enabled"].toBool(true);
    return r;
}

QList<DownloadRule> DownloadsSorter::defaultRules()
{
    const auto split = [](const char *s) { return QString::fromLatin1(s).split(' '); };
    return {
        {"Материалы", "file-pdf", split("pdf djvu epub fb2 doc docx odt ppt pptx xls xlsx ods csv txt md rtf"), tr_("Материалы")},
        {"Установщики", "package", split("exe msi deb rpm appimage flatpakref apk dmg iso run"), tr_("Установщики")},
        {"Архивы", "file-zip", split("zip rar 7z tar gz xz zst bz2 tgz"), tr_("Архивы")},
        {"Картинки", "image", split("png jpg jpeg webp gif svg avif heic bmp psd"), tr_("Картинки")},
        {"Видео", "film-strip", split("mp4 mkv webm mov avi m4v"), tr_("Видео")},
        {"Музыка", "music-notes", split("mp3 flac ogg wav m4a opus"), tr_("Музыка")},
        {"Код и данные", "file-code", split("json xml yaml yml sql py js ts cpp h hpp c java ino bin hex"), tr_("Код")},
    };
}

bool DownloadsSorter::unfinished(const QString &fileName)
{
    static const QStringList tails{".part", ".crdownload", ".download", ".tmp", ".opdownload", ".aria2", ".!qb"};
    for (const QString &t : tails)
        if (fileName.endsWith(t, Qt::CaseInsensitive))
            return true;
    return fileName.startsWith('.') || fileName.startsWith("~$");
}

const DownloadRule *DownloadsSorter::match(const QString &fileName) const
{
    const QString lower = fileName.toLower();
    for (const DownloadRule &r : m_rules)
        if (r.enabled)
            for (const QString &e : r.exts)
                if (lower.endsWith("." + e))
                    return &r;
    return nullptr;
}

static QByteArray fileHash(const QString &path)
{
    QFile f(path);
    QCryptographicHash h(QCryptographicHash::Sha256);
    if (!f.open(QIODevice::ReadOnly) || !h.addData(&f))
        return {};
    return h.result();
}

QList<DownloadMove> DownloadsSorter::plan(const QDateTime &now) const
{
    QList<DownloadMove> out;
    QSet<QString> taken;
    const QDir source(m_source);
    if (m_source.isEmpty() || !source.exists())
        return out;
    const QFileInfoList files = source.entryInfoList(QDir::Files | QDir::NoSymLinks, QDir::Name);
    QSet<QString> names;
    for (const QFileInfo &f : files)
        names.insert(f.fileName());
    for (const QFileInfo &f : files) {
        if (unfinished(f.fileName()) || f.lastModified().secsTo(now) < m_minAge)
            continue;
        // "film.mkv.part" next to "film.mkv" means the browser is still writing.
        if (names.contains(f.fileName() + ".part") || names.contains(f.fileName() + ".crdownload"))
            continue;
        const DownloadRule *rule = match(f.fileName());
        if (!rule)
            continue;
        const QString folder = paths::expand(rule->folder);
        const QString dir = QDir::isAbsolutePath(folder) ? folder : QDir(m_target.isEmpty() ? m_source : m_target).filePath(folder);

        DownloadMove move{f.absoluteFilePath(), {}, rule->name, f.size(), false};
        const QString suffix = f.completeSuffix().startsWith("tar.") ? f.completeSuffix() : f.suffix();
        const QString base = f.fileName().chopped(suffix.size() + 1);
        QString to = QDir(dir).filePath(f.fileName());
        for (int n = 2; QFileInfo::exists(to) || taken.contains(to); ++n) {
            if (n == 2 && QFileInfo(to).size() == f.size() && fileHash(to) == fileHash(f.absoluteFilePath()))
                move.duplicate = true;
            to = QDir(dir).filePath(QString("%1 (%2).%3").arg(base).arg(n).arg(suffix));
        }
        taken.insert(to);
        move.to = to;
        out.append(move);
    }
    return out;
}

QList<DownloadMove> DownloadsSorter::apply(const QList<DownloadMove> &moves, const QString &journalPath) const
{
    QList<DownloadMove> done;
    QJsonArray batch;
    for (const DownloadMove &m : moves) {
        QDir().mkpath(QFileInfo(m.to).absolutePath());
        // rename() never overwrites and falls back to copy + delete between disks
        if (!QFile::rename(m.from, m.to))
            continue;
        done.append(m);
        batch.append(QJsonObject{{"from", m.from}, {"to", m.to}});
    }
    if (!batch.isEmpty() && !journalPath.isEmpty()) {
        QJsonArray all = paths::readJson(journalPath).array();
        all.append(QJsonObject{{"at", QDateTime::currentDateTime().toString(Qt::ISODate)}, {"moves", batch}});
        while (all.size() > 200)
            all.removeFirst();
        paths::writeJson(journalPath, QJsonDocument(all));
    }
    return done;
}

int DownloadsSorter::undoLast(const QString &journalPath, QString *error)
{
    QJsonArray all = paths::readJson(journalPath).array();
    if (all.isEmpty()) {
        if (error)
            *error = tr_("Отменять нечего");
        return 0;
    }
    int back = 0;
    QJsonArray stuck;
    const QJsonObject batch = all.last().toObject();
    for (const auto &v : batch["moves"].toArray()) {
        const QJsonObject m = v.toObject();
        if (!QFileInfo::exists(m["from"].toString()) && QFile::rename(m["to"].toString(), m["from"].toString()))
            ++back;
        else
            stuck.append(m);
    }
    all.removeLast();
    paths::writeJson(journalPath, QJsonDocument(all));
    if (!stuck.isEmpty() && error)
        *error = tr_("Не вернулись: %1. Их уже нет на новом месте или на старом появился такой же файл.", stuck.size());
    return back;
}
