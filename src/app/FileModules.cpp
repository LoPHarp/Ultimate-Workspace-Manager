#include "FileModules.h"

#include "Paths.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QJsonArray>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>
#include <QtConcurrent>

static QString local(const QString &path)
{
    return path.startsWith("file:") ? QUrl(path).toLocalFile() : paths::expand(path);
}

// ---------------------------------------------------------------- downloads

DownloadsModule::DownloadsModule(QObject *parent) : Module("downloads", parent)
{
    for (const QVariant &v : setting("downloads.rules").toList())
        m_rules.append(DownloadRule::fromJson(QJsonObject::fromVariantMap(v.toMap())));
    if (m_rules.isEmpty())
        m_rules = DownloadsSorter::defaultRules();
    m_settle.setSingleShot(true);
    connect(&m_settle, &QTimer::timeout, this, [this] {
        refresh();
        if (automatic())
            run(true);
    });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] {
        refresh();
        m_settle.start(3500);  // files younger than that may still be written
    });
    configure();
}

QString DownloadsModule::journalPath() const
{
    return paths::dataFile("downloads-journal.json");
}

QString DownloadsModule::folder() const
{
    return setting("downloads.folder", QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)).toString();
}

QString DownloadsModule::target() const
{
    const QString t = setting("downloads.target").toString();
    return t.isEmpty() ? folder() : t;
}

void DownloadsModule::setFolder(const QString &path)
{
    remember("downloads.folder", local(path));
    configure();
}

void DownloadsModule::setTarget(const QString &path)
{
    remember("downloads.target", local(path));
    configure();
}

void DownloadsModule::configure()
{
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    if (QDir(folder()).exists())
        m_watcher.addPath(folder());
    m_sorter.setRules(m_rules);
    m_sorter.setSource(folder());
    m_sorter.setTarget(target());
    m_sorter.setMinAge(3);
    QVariantList saved;
    for (const DownloadRule &r : std::as_const(m_rules))
        saved.append(r.toJson().toVariantMap());
    remember("downloads.rules", saved);
    refresh();
    emit changed();
    emit stateChanged();
}

QString DownloadsModule::line() const
{
    if (!QDir(folder()).exists())
        return tr_("Нет папки %1", paths::pretty(folder()));
    if (!m_plan.isEmpty())
        return plural(m_plan.size(), "%1 файл ждёт", "%1 файла ждут", "%1 файлов ждут");
    const int n = sortedToday();
    return n ? tr_("Сегодня разложено: %1", n) : tr_("В папке порядок");
}

void DownloadsModule::setAutomatic(bool on)
{
    remember("downloads.auto", on);
    if (on)
        run(true);
    emit changed();
    emit stateChanged();
}

QVariantList DownloadsModule::rules() const
{
    QVariantList l;
    for (const DownloadRule &r : m_rules) {
        QVariantMap m = r.toJson().toVariantMap();
        m["extText"] = r.exts.join(' ');
        l.append(m);
    }
    return l;
}

QVariantList DownloadsModule::plan() const
{
    QVariantList l;
    for (const DownloadMove &m : m_plan)
        l.append(QVariantMap{{"name", QFileInfo(m.from).fileName()}, {"rule", m.rule}, {"to", QFileInfo(m.to).absolutePath().section('/', -1)}, {"size", paths::humanSize(m.size)}, {"duplicate", m.duplicate},
                             {"renamed", QFileInfo(m.from).fileName() != QFileInfo(m.to).fileName()}});
    return l;
}

QVariantList DownloadsModule::history() const
{
    QVariantList l;
    const QJsonArray all = paths::readJson(journalPath()).array();
    for (qsizetype i = all.size() - 1; i >= 0 && l.size() < 30; --i) {
        const QJsonObject b = all[i].toObject();
        QStringList names;
        for (const auto &m : b["moves"].toArray())
            names.append(QFileInfo(m.toObject()["to"].toString()).fileName());
        l.append(QVariantMap{{"at", b["at"].toString()}, {"count", names.size()}, {"names", names.join(", ")}});
    }
    return l;
}

int DownloadsModule::sortedToday() const
{
    int n = 0;
    const QString today = QDate::currentDate().toString(Qt::ISODate);
    for (const auto &b : paths::readJson(journalPath()).array())
        if (b.toObject()["at"].toString().startsWith(today))
            n += int(b.toObject()["moves"].toArray().size());
    return n;
}

void DownloadsModule::refresh()
{
    m_plan = m_sorter.plan(QDateTime::currentDateTime().addSecs(10));  // the page shows new files at once
    emit planChanged();
    emit stateChanged();
}

int DownloadsModule::run(bool byTimer)
{
    const auto plan = m_sorter.plan(byTimer ? QDateTime::currentDateTime() : QDateTime::currentDateTime().addSecs(10));
    const auto done = m_sorter.apply(plan, journalPath());
    if (!done.isEmpty()) {
        QStringList names;
        for (const DownloadMove &m : done)
            names.append(QFileInfo(m.to).fileName());
        say(Journal::Good, done.size() == 1 ? tr_("%1: в папку «%2»", names[0], QFileInfo(done[0].to).dir().dirName()) : tr_("Разложено файлов: %1", done.size()));
    }
    refresh();
    return int(done.size());
}

void DownloadsModule::sortNow()
{
    const int n = run(false);
    emit toast(n ? tr_("Разложено файлов: %1", n) : tr_("Раскладывать нечего"), n ? 1 : 2);
}

void DownloadsModule::undo()
{
    if (automatic())
        setAutomatic(false);  // otherwise the files would go straight back
    QString error;
    const int n = DownloadsSorter::undoLast(journalPath(), &error);
    if (n)
        say(Journal::Info, tr_("Вернул на место файлов: %1", n));
    emit toast(error.isEmpty() ? tr_("Вернул на место файлов: %1", n) : error, error.isEmpty() ? 1 : 2);
    refresh();
}

void DownloadsModule::setRule(int row, const QVariantMap &map)
{
    if (row < 0 || row >= m_rules.size())
        return;
    DownloadRule &r = m_rules[row];
    r.name = map.value("name", r.name).toString();
    r.folder = map.value("folder", r.folder).toString().trimmed();
    r.enabled = map.value("enabled", r.enabled).toBool();
    if (map.contains("extText")) {
        r.exts.clear();
        for (QString e : map["extText"].toString().toLower().split(QRegularExpression("[\\s,;]+"), Qt::SkipEmptyParts))
            r.exts.append(e.startsWith('.') ? e.mid(1) : e);
    }
    if (r.folder.isEmpty())
        r.folder = r.name;
    configure();
}

void DownloadsModule::addRule()
{
    m_rules.append({tr_("Новое правило"), "folder", {}, tr_("Разное"), true});
    configure();
}

void DownloadsModule::removeRule(int row)
{
    if (row >= 0 && row < m_rules.size()) {
        m_rules.removeAt(row);
        configure();
    }
}

void DownloadsModule::moveRule(int from, int to)
{
    if (from >= 0 && from < m_rules.size() && to >= 0 && to < m_rules.size()) {
        m_rules.move(from, to);
        configure();
    }
}

// ---------------------------------------------------------------- pocket

PocketModule::PocketModule(QObject *parent) : Module("pocket", parent), m_pocket(paths::data() + "/pocket")
{
    m_watcher.addPath(m_pocket.dir());
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] {
        emit itemsChanged();
        emit stateChanged();
    });
    const auto clean = [this] {
        if (const int n = m_pocket.dropOlderThan(hours()))
            say(Journal::Info, tr_("Карман сам убрал старое: %1", n));
    };
    clean();
    m_clean.setInterval(600000);
    connect(&m_clean, &QTimer::timeout, this, clean);
    m_clean.start();
}

QString PocketModule::line() const
{
    const auto n = m_pocket.items().size();
    return n ? plural(n, "%1 файл внутри", "%1 файла внутри", "%1 файлов внутри") : tr_("Пусто. Подведите файл к краю экрана");
}

QVariantList PocketModule::items() const
{
    QVariantList l;
    for (const Pocket::Item &i : m_pocket.items()) {
        const QString ext = QFileInfo(i.name).suffix().toLower();
        const bool image = QStringList{"png", "jpg", "jpeg", "webp", "gif", "bmp", "svg"}.contains(ext);
        l.append(QVariantMap{{"name", i.name}, {"url", QUrl::fromLocalFile(i.path)}, {"size", paths::humanSize(i.size)}, {"dir", i.dir}, {"image", image}, {"ext", ext}, {"at", i.added.toString(Qt::ISODate)}});
    }
    return l;
}

void PocketModule::add(const QList<QUrl> &urls)
{
    QStringList files;
    for (const QUrl &u : urls) {
        if (u.isLocalFile())
            files.append(u.toLocalFile());
        else if (!u.isEmpty())
            m_pocket.addText(u.toString());
    }
    QString error;
    const auto added = m_pocket.add(files, &error);
    if (!added.isEmpty())
        say(Journal::Good, added.size() == 1 ? tr_("В кармане: %1", added[0]) : tr_("В карман положено: %1", added.size()));
    if (!error.isEmpty())
        emit toast(error, 3);
    emit itemsChanged();
    emit stateChanged();
}

void PocketModule::addText(const QString &text)
{
    if (!text.trimmed().isEmpty() && !m_pocket.addText(text).isEmpty())
        say(Journal::Good, tr_("Текст лёг в карман"));
    emit itemsChanged();
}

void PocketModule::remove(const QString &name)
{
    m_pocket.remove(name);
    emit itemsChanged();
    emit stateChanged();
}

void PocketModule::clear()
{
    m_pocket.clear();
    emit itemsChanged();
    emit stateChanged();
}

QVariantMap PocketModule::mime(const QString &name) const
{
    const QString path = m_pocket.dir() + "/" + name;
    QVariantMap m{{"text/uri-list", QString::fromUtf8(QUrl::fromLocalFile(path).toEncoded()) + "\r\n"}};
    QFile f(path);
    if (name.endsWith(".txt") && f.size() < 65536 && f.open(QIODevice::ReadOnly))
        m["text/plain"] = QString::fromUtf8(f.readAll());
    return m;
}

void PocketModule::open(const QString &name)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_pocket.dir() + "/" + name));
}

void PocketModule::saveAll(const QString &folder)
{
    const QString to = local(folder);
    int n = 0;
    for (const Pocket::Item &i : m_pocket.items())
        n += !i.dir && QFile::copy(i.path, to + "/" + i.name);
    emit toast(tr_("Сохранено файлов: %1", n), n ? 1 : 2);
}

void PocketModule::setEdge(bool on)
{
    remember("pocket.edge", on);
    emit optionsChanged();
    emit stateChanged();
}

void PocketModule::setSide(const QString &s)
{
    remember("pocket.side", s == "left" ? "left" : "right");
    emit optionsChanged();
}

void PocketModule::setHours(int h)
{
    remember("pocket.hours", h);
    emit optionsChanged();
}

// ---------------------------------------------------------------- ciphersort

QString SortModule::line() const
{
    if (needsPassword())
        return tr_("Нужен пароль");
    return m_lines.isEmpty() ? tr_("Откройте список или файл .csort") : (m_file.isEmpty() ? tr_("Список") : QFileInfo(m_file).fileName()) + ", " + plural(m_lines.size(), "%1 строка", "%1 строки", "%1 строк");
}

void SortModule::open(const QString &pathIn)
{
    const QString path = local(pathIn);
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        emit toast(tr_("Файл не открылся: %1", f.errorString()), 3);
        return;
    }
    if (f.size() > 20 * 1024 * 1024) {
        emit toast(tr_("Файл больше 20 МБ, для таких есть сам CipherSort"), 2);
        return;
    }
    const QByteArray bytes = f.readAll();
    m_file = path;
    m_sealed.clear();
    if (ciphersort::looksEncrypted(bytes, QFileInfo(path).fileName())) {
        m_sealed = bytes;
        m_lines.clear();
        m_original.clear();
        m_format.clear();
        emit changed();
        emit stateChanged();
        return;
    }
    take(bytes, tr_("обычный текст"));
}

void SortModule::take(const QByteArray &bytes, const QString &format)
{
    QString text = QString::fromUtf8(bytes);
    text.replace("\r\n", "\n");
    while (text.endsWith('\n'))
        text.chop(1);
    m_lines = m_original = text.split('\n');
    m_format = format;
    m_modified = false;
    emit changed();
    emit stateChanged();
}

void SortModule::setText(const QString &text)
{
    m_file.clear();
    m_sealed.clear();
    take(text.toUtf8(), tr_("из буфера"));
}

void SortModule::unlock(const QString &password)
{
    if (m_sealed.isEmpty() || busy())
        return;
    setBusy(true);
    auto *w = new QFutureWatcher<ciphersort::Opened>(this);
    connect(w, &QFutureWatcherBase::finished, this, [this, w] {
        const ciphersort::Opened r = w->result();
        w->deleteLater();
        setBusy(false);
        if (!r.ok) {
            emit toast(r.error, 3);
            return;
        }
        m_sealed.clear();
        take(r.plain, r.format);
        say(Journal::Good, tr_("Открыт файл %1", QFileInfo(m_file).fileName()));
        if (r.leaked)
            emit toast(tr_("Старый формат выдаёт первые %1 символов пароля. Сохраните файл заново, уже в новом.", r.leaked), 2);
    });
    w->setFuture(QtConcurrent::run([bytes = m_sealed, password] { return ciphersort::open(bytes, password); }));
}

QVariantMap SortModule::config() const
{
    return {{"method", int(m_config.method)}, {"duplicates", int(m_config.duplicates)}, {"prefix", m_config.prefix}, {"keepFormatting", m_config.keepFormatting}, {"headers", m_headers}};
}

void SortModule::setConfig(const QString &key, const QVariant &v)
{
    if (key == "method")
        m_config.method = ciphersort::Method(qBound(0, v.toInt(), 3));
    else if (key == "duplicates")
        m_config.duplicates = ciphersort::Duplicates(qBound(0, v.toInt(), 2));
    else if (key == "prefix")
        m_config.prefix = qBound(1, v.toInt(), 40);
    else if (key == "keepFormatting")
        m_config.keepFormatting = v.toBool();
    else if (key == "headers")
        m_headers = v.toBool();
    emit changed();
}

QVariantList SortModule::groups() const
{
    QVariantList l;
    for (const auto &g : ciphersort::sort(m_lines, m_config))
        l.append(QVariantMap{{"key", g.duplicates ? tr_("Повторы") : g.key}, {"lines", g.lines}, {"duplicates", g.duplicates}});
    return l;
}

int SortModule::duplicates() const
{
    QHash<QString, int> seen;
    int n = 0;
    for (const QString &l : m_lines)
        if (!l.trimmed().isEmpty() && seen[l.trimmed()]++)
            ++n;
    return n;
}

void SortModule::setLine(int row, const QString &text)
{
    if (row < 0 || row >= m_lines.size() || m_lines[row] == text)
        return;
    m_lines[row] = text;
    m_modified = true;
    emit changed();
}

void SortModule::removeLine(int row)
{
    if (row < 0 || row >= m_lines.size())
        return;
    m_lines.removeAt(row);
    m_modified = true;
    emit changed();
}

void SortModule::applySort()
{
    const QString text = ciphersort::render(ciphersort::sort(m_lines, m_config), m_headers);
    const auto before = m_lines.size();
    m_lines = text.trimmed().split('\n');
    m_modified = true;
    say(Journal::Good, tr_("Список отсортирован: %1 → %2", before, m_lines.size()));
    emit changed();
    emit stateChanged();
}

void SortModule::revert()
{
    m_lines = m_original;
    m_modified = false;
    emit changed();
    emit stateChanged();
}

void SortModule::save(const QString &pathIn)
{
    const QString path = pathIn.isEmpty() ? m_file : local(pathIn);
    QSaveFile f(path);
    if (path.isEmpty() || !f.open(QIODevice::WriteOnly) || f.write((m_lines.join('\n') + "\n").toUtf8()) < 0 || !f.commit()) {
        emit toast(tr_("Файл не записался"), 3);
        return;
    }
    m_file = path;
    m_original = m_lines;
    m_modified = false;
    emit toast(tr_("Сохранено: %1", paths::pretty(path)), 1);
    emit changed();
}

void SortModule::encryptTo(const QString &pathIn, const QString &password, bool armor)
{
    const QString path = local(pathIn);
    if (busy())
        return;
    if (password.isEmpty()) {
        emit toast(tr_("Введите пароль"), 2);
        return;
    }
    setBusy(true);
    auto *w = new QFutureWatcher<QString>(this);
    connect(w, &QFutureWatcherBase::finished, this, [this, w, path] {
        const QString error = w->result();
        w->deleteLater();
        setBusy(false);
        emit toast(error.isEmpty() ? tr_("Зашифровано: %1", paths::pretty(path)) : error, error.isEmpty() ? 1 : 3);
        if (error.isEmpty())
            say(Journal::Good, tr_("Зашифрован файл %1", QFileInfo(path).fileName()));
    });
    const QString name = m_file.isEmpty() ? QStringLiteral("list.txt") : QFileInfo(m_file).completeBaseName() + ".txt";
    w->setFuture(QtConcurrent::run([bytes = (m_lines.join('\n') + "\n").toUtf8(), password, path, armor, name]() -> QString {
        QString error;
        const QByteArray sealed = ciphersort::encrypt(bytes, password, name, armor, &error);
        if (sealed.isEmpty())
            return error;
        QSaveFile f(path);
        return f.open(QIODevice::WriteOnly) && f.write(sealed) == sealed.size() && f.commit() ? QString() : tr_("Файл не записался");
    }));
}

int SortModule::openLinks(const QVariantList &rows)
{
    QStringList all;
    for (const QVariant &r : rows)
        all += ciphersort::links(m_lines.value(r.toInt()));
    all.removeDuplicates();
    // One by one with a pause, or the browser chokes.
    for (qsizetype i = 0; i < std::min<qsizetype>(all.size(), 30); ++i)
        QTimer::singleShot(int(i) * 350, this, [u = all[i]] { QDesktopServices::openUrl(QUrl(u)); });
    if (all.isEmpty())
        emit toast(tr_("В выбранных строках нет ссылок"), 2);
    return int(all.size());
}
