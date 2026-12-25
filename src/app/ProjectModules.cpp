#include "ProjectModules.h"

#include "Paths.h"
#include "Shell.h"

#include <QDir>
#include <QDirIterator>
#include <QFutureWatcher>
#include <QJsonArray>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QUrl>
#include <QtConcurrent>

template <typename T>
static void later(QObject *owner, QFuture<T> future, std::function<void(T)> done)
{
    auto *w = new QFutureWatcher<T>(owner);
    QObject::connect(w, &QFutureWatcherBase::finished, owner, [w, done] {
        done(w->result());
        w->deleteLater();
    });
    w->setFuture(future);
}

static QString local(const QString &path)
{
    return path.startsWith("file:") ? QUrl(path).toLocalFile() : paths::expand(path);
}

// ---------------------------------------------------------------- tree

CheckTree::CheckTree(QObject *parent) : QFileSystemModel(parent)
{
    setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
    setOption(QFileSystemModel::DontUseCustomDirectoryIcons);
}

QHash<int, QByteArray> CheckTree::roleNames() const
{
    auto r = QFileSystemModel::roleNames();
    r[CheckRole] = "check";
    r[SizeRole] = "sizeText";
    return r;
}

void CheckTree::setRoot(const QString &path)
{
    m_root = path;
    m_checked.clear();
    m_under.clear();
    m_all.clear();
    setRootPath(path);
    emit checksChanged();
    later<QStringList>(this, QtConcurrent::run([path] { return combiner::listFiles(path); }), [this, path](const QStringList &all) {
        if (path != m_root)
            return;
        m_all = all;
        m_under.clear();
        refresh(index(m_root));
    });
}

const QStringList &CheckTree::under(const QString &dir) const
{
    auto it = m_under.constFind(dir);
    if (it == m_under.constEnd()) {
        QStringList l;
        for (const QString &f : m_all)
            if (f.startsWith(dir + '/'))
                l.append(f);
        it = m_under.insert(dir, l);
    }
    return *it;
}

int CheckTree::state(const QString &path, bool dir) const
{
    if (!dir)
        return m_checked.contains(path) ? 2 : 0;
    if (m_checked.isEmpty())
        return 0;
    const QStringList &files = under(path);
    qsizetype n = 0;
    for (const QString &f : files)
        n += m_checked.contains(f);
    return n == 0 ? 0 : n == files.size() ? 2 : 1;
}

QVariant CheckTree::data(const QModelIndex &index, int role) const
{
    if (role == CheckRole)
        return state(filePath(index), isDir(index));
    if (role == SizeRole)
        return isDir(index) ? QString() : paths::humanSize(size(index));
    return QFileSystemModel::data(index, role);
}

void CheckTree::toggle(const QModelIndex &index)
{
    const QString path = filePath(index);
    const bool dir = isDir(index);
    const bool on = state(path, dir) != 2;
    check(dir ? under(path) : QStringList{path}, on);
}

void CheckTree::check(const QStringList &files, bool on)
{
    for (const QString &f : files) {
        if (on)
            m_checked.insert(f);
        else
            m_checked.remove(f);
    }
    refresh(index(m_root));
    emit checksChanged();
}

void CheckTree::refresh(const QModelIndex &parent)
{
    const int n = rowCount(parent);
    if (!n)
        return;
    emit dataChanged(index(0, 0, parent), index(n - 1, 0, parent), {CheckRole});
    for (int i = 0; i < n; ++i)
        refresh(index(i, 0, parent));
}

// ---------------------------------------------------------------- combiner

CombinerModule::CombinerModule(Desktop *desktop, QObject *parent) : Module("combiner", parent), m_desktop(desktop), m_tree(this)
{
    m_later.setSingleShot(true);
    m_later.setInterval(120);
    connect(&m_later, &QTimer::timeout, this, &CombinerModule::build);
    connect(&m_tree, &CheckTree::checksChanged, this, [this] { m_later.start(); });
    const QString last = setting("combiner.root").toString();
    if (!last.isEmpty() && QDir(last).exists())
        setRoot(last);
}

QString CombinerModule::line() const
{
    if (m_root.isEmpty())
        return tr_("Выберите папку проекта");
    const int n = m_info.value("files").toInt();
    return n ? tr_("%1, около %2 токенов", plural(n, "%1 файл", "%1 файла", "%1 файлов"), m_info.value("tokens").toString()) : QDir(m_root).dirName();
}

void CombinerModule::setRoot(const QString &pathIn)
{
    const QString path = QDir(local(pathIn)).absolutePath();
    if (!QDir(path).exists() || path == m_root)
        return;
    m_root = path;
    m_tree.setRoot(path);
    remember("combiner.root", path);
    QStringList r = recent();
    r.removeAll(path);
    r.prepend(path);
    remember("combiner.recent", QStringList(r.mid(0, 6)));
    emit rootChanged();
    emit stateChanged();
}

QVariantMap CombinerModule::options() const
{
    return {{"tree", setting("combiner.tree", true)}, {"fences", setting("combiner.fences", true)}, {"lineNumbers", setting("combiner.lineNumbers", false)}, {"dropBlank", setting("combiner.dropBlank", false)}};
}

void CombinerModule::setOption(const QString &key, bool on)
{
    remember("combiner." + key, on);
    emit optionsChanged();
    build();
}

void CombinerModule::setScript(const QString &path)
{
    remember("combiner.script", local(path));
    emit optionsChanged();
    build();
}

void CombinerModule::selectByMask(const QString &mask)
{
    QList<QRegularExpression> res;
    for (const QString &m : mask.split(QRegularExpression("[\\s,;]+"), Qt::SkipEmptyParts))
        res.append(QRegularExpression::fromWildcard(m, Qt::CaseInsensitive));
    QStringList hit;
    for (const QString &f : m_tree.files())
        for (const auto &re : std::as_const(res))
            if (re.match(QFileInfo(f).fileName()).hasMatch()) {
                hit.append(f);
                break;
            }
    if (hit.isEmpty())
        emit toast(tr_("Под маску «%1» ничего не подошло", mask), 2);
    else
        m_tree.check(hit, true);
}

void CombinerModule::selectNone()
{
    m_tree.check(m_tree.checked(), false);
}

void CombinerModule::selectChanged()
{
    QProcess p;
    p.setWorkingDirectory(m_root);
    p.start("git", {"-c", "core.quotepath=off", "status", "--porcelain", "-uall"});
    p.waitForFinished(5000);
    QStringList files;
    const QString top = m_root;
    for (const QString &l : QString::fromUtf8(p.readAllStandardOutput()).split('\n', Qt::SkipEmptyParts)) {
        const QString f = top + "/" + l.mid(3).section(" -> ", -1);
        if (QFileInfo(f).isFile())
            files.append(f);
    }
    if (files.isEmpty())
        emit toast(tr_("В git нет незакоммиченных файлов"), 2);
    else
        m_tree.check(files, true);
}

void CombinerModule::build()
{
    m_later.stop();
    const QStringList files = m_tree.checked();
    if (!script().isEmpty() && !files.isEmpty()) {
        runScript(files);
        return;
    }
    combiner::Options o;
    o.tree = setting("combiner.tree", true).toBool();
    o.fences = setting("combiner.fences", true).toBool();
    o.lineNumbers = setting("combiner.lineNumbers", false).toBool();
    o.dropBlank = setting("combiner.dropBlank", false).toBool();
    const int run = ++m_run;
    setBusy(true);
    later<combiner::Result>(this, QtConcurrent::run([root = m_root, files, o] { return combiner::combine(root, files, o); }), [this, run](const combiner::Result &r) {
        if (run != m_run)
            return;
        setBusy(false);
        take(r);
    });
}

void CombinerModule::take(const combiner::Result &r)
{
    m_output = r.text;
    QVariantList skipped, secrets;
    for (const auto &s : r.skipped)
        skipped.append(QVariantMap{{"path", s.path}, {"why", s.why}});
    for (const auto &s : r.secrets)
        secrets.append(QVariantMap{{"path", s.path}, {"line", s.line}, {"what", s.what}});
    m_info = {{"files", r.files}, {"lines", r.lines}, {"chars", r.chars}, {"tokens", r.tokens}, {"skipped", skipped}, {"secrets", secrets}};
    emit outputChanged();
    emit stateChanged();
}

// Contract of an own script: the project folder as argument, file paths on stdin, the text on stdout.
void CombinerModule::runScript(const QStringList &files)
{
    const int run = ++m_run;
    setBusy(true);
    auto *p = new QProcess(this);
    p->setWorkingDirectory(m_root);
    connect(p, &QProcess::finished, this, [this, p, run, n = files.size()](int code) {
        p->deleteLater();
        if (run != m_run)
            return;
        setBusy(false);
        combiner::Result r;
        r.text = QString::fromUtf8(p->readAllStandardOutput());
        r.files = int(n);
        r.lines = int(r.text.count('\n')) + 1;
        r.chars = r.text.size();
        r.tokens = qRound64(double(r.text.toUtf8().size()) / 3.6);
        if (code != 0)
            emit toast(tr_("Скрипт вернул ошибку: %1", QString::fromUtf8(p->readAllStandardError()).trimmed().right(200)), 3);
        take(r);
    });
    connect(p, &QProcess::errorOccurred, this, [this, p](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            setBusy(false);
            emit toast(tr_("Скрипт не запустился: %1", p->errorString()), 3);
            p->deleteLater();
        }
    });
    p->start(shell::python(), {script(), m_root});
    p->write(files.join('\n').toUtf8() + "\n");
    p->closeWriteChannel();
}

void CombinerModule::copy()
{
    if (m_output.isEmpty())
        return;
    m_desktop->setClipboard(m_output);
    say(Journal::Good, tr_("Собран код: %1", plural(m_info.value("files").toInt(), "%1 файл", "%1 файла", "%1 файлов")));
    emit toast(tr_("Код в буфере"), 1);
}

void CombinerModule::saveAs(const QString &path)
{
    QFile f(local(path));
    const bool ok = f.open(QIODevice::WriteOnly) && f.write(m_output.toUtf8()) >= 0;
    emit toast(ok ? tr_("Сохранено: %1", paths::pretty(f.fileName())) : tr_("Файл не записался"), ok ? 1 : 3);
}

// ---------------------------------------------------------------- auto git

GitModule::GitModule(QObject *parent) : Module("git", parent)
{
    m_timer.setInterval(5 * 60 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &GitModule::refresh);
    m_timer.start();
    m_settle.setSingleShot(true);
    m_settle.setInterval(1500);
    connect(&m_settle, &QTimer::timeout, this, &GitModule::refresh);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &dir) {
        for (const QString &p : std::as_const(m_paths))
            if (dir == p || dir.startsWith(p + "/")) {
                auto &e = m_edits[p];
                if (e.size() != 24)
                    e = QList<int>(24, 0);
                ++e[QTime::currentTime().hour()];
            }
        m_settle.start();
    });
    m_paths = setting("git.projects").toStringList();
    for (const QString &p : std::as_const(m_paths))
        watch(p);
    m_selected = m_paths.value(0);
    QTimer::singleShot(200, this, &GitModule::refresh);
}

QString GitModule::lamp() const
{
    return m_paths.isEmpty() || !enabled() ? "off" : "on";
}

QString GitModule::line() const
{
    if (m_paths.isEmpty())
        return tr_("Добавьте папку проекта");
    int dirty = 0;
    for (const auto &s : m_status)
        dirty += s.changed > 0;
    return dirty ? tr_("Проектов: %1, с незакоммиченным: %2", m_paths.size(), dirty) : tr_("Проектов: %1, всё закоммичено", m_paths.size());
}

void GitModule::watch(const QString &path)
{
    // inotify is per folder, so every folder that matters gets its own watch.
    QStringList dirs{path};
    QList<QString> queue{path};
    while (!queue.isEmpty() && dirs.size() < 1500) {
        const QString d = queue.takeFirst();
        for (const QFileInfo &i : QDir(d).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks))
            if (!combiner::ignoredDir(i.fileName())) {
                dirs.append(i.absoluteFilePath());
                queue.append(i.absoluteFilePath());
            }
    }
    m_watcher.addPaths(dirs);
}

QVariantList GitModule::projects() const
{
    QVariantList l;
    for (const QString &p : m_paths) {
        const AutoGit::Status s = m_status.value(p);
        QVariantList edits;
        for (int v : m_edits.value(p, QList<int>(24, 0)))
            edits.append(v);
        qint64 left = -1;
        if (s.changed && enabled()) {
            const QDateTime last = std::max(s.lastCommit, s.lastSnapshot);
            left = std::max<qint64>(0, minutes() * 60 - last.secsTo(QDateTime::currentDateTime()));
        }
        l.append(QVariantMap{{"path", p}, {"name", QDir(p).dirName()}, {"pretty", paths::pretty(p)}, {"repo", s.repo}, {"branch", s.branch}, {"changed", s.changed}, {"message", s.lastMessage},
                             {"commitAt", s.lastCommit.toString(Qt::ISODate)}, {"snapshotAt", s.lastSnapshot.toString(Qt::ISODate)}, {"snapshots", s.snapshots}, {"left", left}, {"edits", edits}, {"working", m_working.contains(p)}});
    }
    return l;
}

void GitModule::addProject(const QString &pathIn)
{
    const QString path = QDir(local(pathIn)).absolutePath();
    if (!QDir(path).exists() || m_paths.contains(path))
        return;
    if (!AutoGit(path).status().repo) {
        emit toast(tr_("В этой папке нет git. Выполните в ней git init."), 2);
        return;
    }
    m_paths.append(path);
    remember("git.projects", m_paths);
    watch(path);
    setSelected(path);
    check(path, false);
    emit projectsChanged();
    emit stateChanged();
}

void GitModule::removeProject(const QString &path)
{
    m_paths.removeAll(path);
    m_status.remove(path);
    remember("git.projects", m_paths);
    if (m_selected == path)
        setSelected(m_paths.value(0));
    emit projectsChanged();
    emit stateChanged();
}

void GitModule::setEnabled(bool on)
{
    remember("git.enabled", on);
    emit optionsChanged();
    emit stateChanged();
    refresh();
}

void GitModule::setMinutes(int m)
{
    remember("git.minutes", qBound(5, m, 24 * 60));
    emit optionsChanged();
    refresh();
}

void GitModule::refresh()
{
    for (const QString &p : std::as_const(m_paths))
        check(p, false);
}

void GitModule::check(const QString &path, bool force)
{
    if (m_working.contains(path))
        return;
    m_working.insert(path);
    struct Result
    {
        AutoGit::Status status;
        AutoGit::Outcome outcome;
        bool tried = false;
    };
    const bool allowed = enabled();
    const int limit = minutes();
    later<Result>(this, QtConcurrent::run([=] {
        AutoGit g(path);
        Result r;
        r.status = g.status();
        if (force || (allowed && AutoGit::due(r.status, limit))) {
            r.tried = true;
            r.outcome = g.snapshot();
            if (r.outcome.made)
                r.status = g.status();
        }
        return r;
    }), [=, this](const Result &r) {
        m_working.remove(path);
        m_status[path] = r.status;
        if (r.outcome.made) {
            say(Journal::Good, tr_("Страховочная копия: %1, файлов изменено %2", QDir(path).dirName(), r.status.changed));
            if (path == m_selected)
                loadSnapshots();
        }
        if (force && r.tried)
            emit toast(r.outcome.made ? tr_("Копия сделана") : r.outcome.why, r.outcome.made ? 1 : 2);
        emit projectsChanged();
        emit stateChanged();
    });
}

void GitModule::snapshotNow(const QString &path)
{
    check(path, true);
}

void GitModule::setSelected(const QString &path)
{
    if (path == m_selected && !m_snapshots.isEmpty())
        return;
    m_selected = path;
    m_diff.clear();
    m_diffOf.clear();
    emit selectedChanged();
    emit diffChanged();
    loadSnapshots();
}

void GitModule::loadSnapshots()
{
    const QString path = m_selected;
    later<QList<AutoGit::Snapshot>>(this, QtConcurrent::run([path] { return path.isEmpty() ? QList<AutoGit::Snapshot>() : AutoGit(path).list(); }), [=, this](const QList<AutoGit::Snapshot> &list) {
        if (path != m_selected)
            return;
        m_snapshots.clear();
        for (const auto &s : list)
            m_snapshots.append(QVariantMap{{"hash", s.hash}, {"at", s.at.toString(Qt::ISODate)}, {"files", s.files}, {"plus", s.plus}, {"minus", s.minus}, {"message", s.message}});
        emit snapshotsChanged();
        if (m_diffOf.isEmpty() && !list.isEmpty())
            showDiff(list[0].hash);
    });
}

void GitModule::showDiff(const QString &hash)
{
    m_diffOf = hash;
    emit diffChanged();
    later<QString>(this, QtConcurrent::run([path = m_selected, hash] { return AutoGit(path).diff(hash); }), [=, this](const QString &d) {
        if (hash != m_diffOf)
            return;
        m_diff = d;
        emit diffChanged();
    });
}

void GitModule::restore(const QString &hash)
{
    QString error;
    const QString branch = AutoGit(m_selected).restoreToBranch(hash, &error);
    if (branch.isEmpty()) {
        emit toast(error, 3);
        return;
    }
    say(Journal::Good, tr_("Копия лежит в ветке %1", branch));
    emit toast(tr_("Копия лежит в ветке %1. Ваши файлы не тронуты.", branch), 1);
    loadSnapshots();
}
