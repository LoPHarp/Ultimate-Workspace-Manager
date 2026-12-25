#include "AutoGit.h"

#include "I18n.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>

AutoGit::Run AutoGit::git(const QStringList &args, const QStringList &env) const
{
    Run r;
    QProcess p;
    QProcessEnvironment e = QProcessEnvironment::systemEnvironment();
    e.insert("LC_ALL", "C");
    e.insert("GIT_OPTIONAL_LOCKS", "0");
    e.insert("GIT_TERMINAL_PROMPT", "0");
    for (const QString &pair : env)
        e.insert(pair.section('=', 0, 0), pair.section('=', 1));
    p.setProcessEnvironment(e);
    p.setWorkingDirectory(m_dir);
    p.start("git", QStringList{"-c", "core.quotepath=off"} + args);
    if (!p.waitForStarted(5000)) {
        r.err = tr_("git не найден");
        return r;
    }
    if (!p.waitForFinished(120000)) {
        p.kill();
        p.waitForFinished();
        r.err = tr_("git не ответил за две минуты");
        return r;
    }
    r.code = p.exitCode();
    r.out = p.readAllStandardOutput();
    r.err = QString::fromUtf8(p.readAllStandardError()).trimmed();
    return r;
}

QString AutoGit::ref() const
{
    const Run head = git({"symbolic-ref", "--short", "-q", "HEAD"});
    const QString branch = QString::fromUtf8(head.out).trimmed();
    return "refs/uwm/wip/" + (branch.isEmpty() ? QStringLiteral("detached") : branch);
}

AutoGit::Status AutoGit::status() const
{
    Status s;
    if (!QDir(m_dir).exists())
        return s;
    if (git({"rev-parse", "--is-inside-work-tree"}).out.trimmed() != "true")
        return s;
    s.repo = true;
    s.branch = QString::fromUtf8(git({"symbolic-ref", "--short", "-q", "HEAD"}).out).trimmed();
    if (s.branch.isEmpty())
        s.branch = "HEAD";
    s.changed = int(git({"status", "--porcelain", "-uall"}).out.count('\n'));
    const QString last = QString::fromUtf8(git({"log", "-1", "--format=%ct%x09%s"}).out).trimmed();
    if (!last.isEmpty()) {
        s.lastCommit = QDateTime::fromSecsSinceEpoch(last.section('\t', 0, 0).toLongLong());
        s.lastMessage = last.section('\t', 1);
    }
    const QString r = ref();
    const QString snap = QString::fromUtf8(git({"log", "-1", "--format=%ct", r}).out).trimmed();
    if (!snap.isEmpty()) {
        s.lastSnapshot = QDateTime::fromSecsSinceEpoch(snap.toLongLong());
        s.snapshots = git({"rev-list", "--count", r, "--not", "--exclude=restored/*", "--branches", "--tags"}).out.trimmed().toInt();
    }
    return s;
}

bool AutoGit::due(const Status &s, int minutes, const QDateTime &now)
{
    if (!s.repo || s.changed == 0)
        return false;
    QDateTime last = s.lastCommit;
    if (s.lastSnapshot.isValid() && (!last.isValid() || s.lastSnapshot > last))
        last = s.lastSnapshot;
    return !last.isValid() || last.secsTo(now) >= qint64(minutes) * 60;
}

AutoGit::Outcome AutoGit::snapshot(const QString &message)
{
    Outcome o;
    QTemporaryDir tmp;
    const QStringList env{"GIT_INDEX_FILE=" + tmp.filePath("index")};
    const bool hasHead = git({"rev-parse", "-q", "--verify", "HEAD"}).code == 0;
    if (hasHead) {
        if (const Run r = git({"read-tree", "HEAD"}, env); r.code != 0) {
            o.why = r.err;
            return o;
        }
    }
    if (const Run r = git({"add", "-A", "--ignore-errors", "."}, env); r.code != 0 && r.code != 1) {
        o.why = r.err;
        return o;
    }
    const QByteArray tree = git({"write-tree"}, env).out.trimmed();
    if (tree.isEmpty()) {
        o.why = tr_("git не смог записать снимок");
        return o;
    }
    const QString r = ref();
    const QByteArray prev = git({"rev-parse", "-q", "--verify", r + "^{commit}"}).out.trimmed();
    const QByteArray head = git({"rev-parse", "-q", "--verify", "HEAD^{commit}"}).out.trimmed();
    if (!prev.isEmpty() && git({"rev-parse", QString::fromLatin1(prev) + "^{tree}"}).out.trimmed() == tree) {
        o.why = tr_("С прошлой копии ничего не изменилось");
        return o;
    }
    if (hasHead && git({"rev-parse", "HEAD^{tree}"}).out.trimmed() == tree) {
        o.why = tr_("Всё уже в ваших коммитах");
        return o;
    }
    QStringList args{"commit-tree", QString::fromLatin1(tree), "-m", message};
    if (!prev.isEmpty())
        args << "-p" << QString::fromLatin1(prev);
    // After a manual commit the chain is tied to it, so diffs stay small.
    const bool known = !prev.isEmpty() && !head.isEmpty() && git({"merge-base", "--is-ancestor", QString::fromLatin1(head), QString::fromLatin1(prev)}).code == 0;
    if (!head.isEmpty() && !known)
        args << "-p" << QString::fromLatin1(head);
    const Run c = git(args, {"GIT_AUTHOR_NAME=UWM auto-backup", "GIT_AUTHOR_EMAIL=uwm@localhost", "GIT_COMMITTER_NAME=UWM auto-backup",
                             "GIT_COMMITTER_EMAIL=uwm@localhost"});
    if (c.code != 0) {
        o.why = c.err;
        return o;
    }
    o.hash = QString::fromLatin1(c.out.trimmed());
    const Run u = git({"update-ref", "-m", "uwm snapshot", "--create-reflog", r, o.hash});
    o.made = u.code == 0;
    if (!o.made)
        o.why = u.err;
    return o;
}

QList<AutoGit::Snapshot> AutoGit::list(int limit) const
{
    QList<Snapshot> out;
    const QString raw = QString::fromUtf8(
        git({"log", "--first-parent", "-m", "--shortstat", "--format=%x01%H%x09%ct%x09%s", "-n", QString::number(limit), ref(), "--not", "--exclude=restored/*", "--branches", "--tags"}).out);
    for (const QString &chunk : raw.split(QChar(1), Qt::SkipEmptyParts)) {
        Snapshot s;
        const QString head = chunk.section('\n', 0, 0);
        s.hash = head.section('\t', 0, 0);
        s.at = QDateTime::fromSecsSinceEpoch(head.section('\t', 1, 1).toLongLong());
        s.message = head.section('\t', 2);
        for (const QString &part : chunk.section('\n', 1).split(',')) {
            const int n = part.trimmed().section(' ', 0, 0).toInt();
            if (part.contains("file"))
                s.files = n;
            else if (part.contains("insertion"))
                s.plus = n;
            else if (part.contains("deletion"))
                s.minus = n;
        }
        if (s.hash.size() >= 40)
            out.append(s);
    }
    return out;
}

static bool hashOk(const QString &hash)
{
    for (const QChar c : hash)
        if (!(c.isDigit() || (c >= 'a' && c <= 'f')))
            return false;
    return hash.size() >= 7;
}

QString AutoGit::diff(const QString &hash) const
{
    if (!hashOk(hash))
        return {};
    const Run r = git({"show", "--first-parent", "-m", "--format=", "--no-color", "--stat=100", "--patch", hash});
    return QString::fromUtf8(r.out.left(400000)).trimmed();
}

QStringList AutoGit::files(const QString &hash) const
{
    if (!hashOk(hash))
        return {};
    return QString::fromUtf8(git({"show", "--first-parent", "-m", "--format=", "--name-only", hash}).out).split('\n', Qt::SkipEmptyParts);
}

QString AutoGit::restoreToBranch(const QString &hash, QString *error)
{
    if (!hashOk(hash))
        return {};
    const QString at = QString::fromUtf8(git({"log", "-1", "--format=%cd", "--date=format:%Y-%m-%d-%H%M", hash}).out).trimmed();
    QString name = "restored/" + at;
    for (int n = 2; git({"rev-parse", "-q", "--verify", "refs/heads/" + name}).code == 0; ++n)
        name = QString("restored/%1-%2").arg(at).arg(n);
    const Run r = git({"branch", name, hash});
    if (r.code != 0) {
        if (error)
            *error = r.err;
        return {};
    }
    return name;
}

bool AutoGit::restoreFile(const QString &hash, const QString &path, const QString &to, QString *error)
{
    if (!hashOk(hash))
        return false;
    const Run r = git({"show", hash + ":" + path});
    QFile f(to);
    if (r.code != 0 || !f.open(QIODevice::WriteOnly)) {
        if (error)
            *error = r.code != 0 ? r.err : f.errorString();
        return false;
    }
    f.write(r.out);
    return true;
}

bool AutoGit::forget(QString *error)
{
    const Run r = git({"update-ref", "-d", ref()});
    if (r.code != 0 && error)
        *error = r.err;
    return r.code == 0;
}
