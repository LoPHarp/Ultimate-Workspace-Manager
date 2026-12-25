#include "AutoGit.h"
#include "Downloads.h"
#include "Pocket.h"

#include <QtTest>

class TestFiles : public QObject
{
    Q_OBJECT

    static void put(const QString &path, const QByteArray &data)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(data);
    }
    static QByteArray read(const QString &path)
    {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<none>");
    }
    static QString git(const QString &dir, const QStringList &args)
    {
        QProcess p;
        p.setWorkingDirectory(dir);
        p.start("git", QStringList{"-c", "user.name=T", "-c", "user.email=t@t"} + args);
        p.waitForFinished();
        return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    }

private slots:
    void downloads()
    {
        QTemporaryDir tmp;
        const QString d = tmp.filePath("Downloads"), j = tmp.filePath("journal.json");
        for (const char *n : {"lecture.pdf", "setup.exe", "photo.JPG", "backup.tar.gz", "movie.mkv", "movie.mkv.part", "half.zip.crdownload", "strange.qqq"})
            put(d + "/" + n, n);
        put(d + "/Материалы/lecture.pdf", "lecture.pdf");  // same bytes already sorted
        DownloadsSorter s;
        s.setRules(DownloadsSorter::defaultRules());
        s.setSource(d);
        s.setMinAge(20);
        QCOMPARE(s.plan().size(), 0);  // too fresh
        const auto plan = s.plan(QDateTime::currentDateTime().addSecs(60));
        QCOMPARE(plan.size(), 4);
        const auto find = [&plan](const QString &name) {
            for (const auto &m : plan)
                if (m.from.endsWith("/" + name))
                    return m;
            return DownloadMove();
        };
        QCOMPARE(find("lecture.pdf").to, d + "/Материалы/lecture (2).pdf");
        QVERIFY(find("lecture.pdf").duplicate);
        QCOMPARE(find("photo.JPG").to, d + "/Картинки/photo.JPG");
        QCOMPARE(find("backup.tar.gz").to, d + "/Архивы/backup.tar.gz");
        QVERIFY(find("movie.mkv").from.isEmpty());  // still downloading
        QCOMPARE(s.apply(plan, j).size(), 4);
        QCOMPARE(read(d + "/Установщики/setup.exe"), "setup.exe");
        QVERIFY(!QFile::exists(d + "/setup.exe"));
        QString error;
        QCOMPARE(DownloadsSorter::undoLast(j, &error), 4);
        QCOMPARE(read(d + "/setup.exe"), "setup.exe");
        QCOMPARE(read(d + "/Материалы/lecture.pdf"), "lecture.pdf");
        QCOMPARE(DownloadsSorter::undoLast(j, &error), 0);
        QVERIFY(!error.isEmpty());
    }

    void pocket()
    {
        QTemporaryDir tmp;
        put(tmp.filePath("a.txt"), "one");
        put(tmp.filePath("dir/in.txt"), "two");
        Pocket p(tmp.filePath("pocket"));
        QCOMPARE(p.add({tmp.filePath("a.txt"), tmp.filePath("a.txt"), tmp.filePath("dir")}), QStringList({"a.txt", "a (2).txt", "dir"}));
        QCOMPARE(read(tmp.filePath("a.txt")), "one");
        QCOMPARE(p.items().size(), 3);
        QVERIFY(p.add({p.dir() + "/a.txt"}).isEmpty());
        QCOMPARE(p.addText("Адрес: Лимассол, 12\nвторая"), "Адрес Лимассол 12.txt");
        QVERIFY(!p.remove("../a.txt"));
        QVERIFY(p.remove("dir"));
        QCOMPARE(p.dropOlderThan(24, QDateTime::currentDateTime().addDays(2)), 3);
        QVERIFY(p.items().isEmpty());
        QCOMPARE(read(tmp.filePath("a.txt")), "one");
    }

    void autoGit()
    {
        QTemporaryDir tmp;
        const QString d = tmp.path();
        AutoGit g(d);
        QVERIFY(!g.status().repo);
        git(d, {"init", "-q", "-b", "main"});
        put(d + "/main.cpp", "int main() {}\n");
        put(d + "/.gitignore", "build/\n");
        QVERIFY(AutoGit::due(g.status(), 240));  // no commit at all yet
        QVERIFY(g.snapshot().made);              // works before the first commit too
        git(d, {"add", "."});
        git(d, {"commit", "-qm", "first"});
        const QString head = git(d, {"rev-parse", "HEAD"});

        QCOMPARE(g.snapshot().made, false);  // clean tree
        put(d + "/main.cpp", "int main() { return 1; }\n");
        put(d + "/новый файл.txt", "данные\n");
        put(d + "/build/x.o", "junk");
        git(d, {"add", "main.cpp"});
        const QString staged = git(d, {"diff", "--cached", "--name-only"}), before = git(d, {"status", "--porcelain"});

        auto s = g.status();
        QCOMPARE(s.changed, 2);
        QVERIFY(!AutoGit::due(s, 240));
        QVERIFY(AutoGit::due(s, 240, QDateTime::currentDateTime().addSecs(5 * 3600)));
        const auto one = g.snapshot();
        QVERIFY2(one.made, qPrintable(one.why));
        QVERIFY(!g.snapshot().made);  // nothing new

        // The user's side is untouched.
        QCOMPARE(git(d, {"rev-parse", "HEAD"}), head);
        QCOMPARE(git(d, {"diff", "--cached", "--name-only"}), staged);
        QCOMPARE(git(d, {"status", "--porcelain"}), before);
        QCOMPARE(git(d, {"branch"}), "* main");
        QCOMPARE(git(d, {"ls-tree", "--name-only", one.hash, "build"}), "");

        put(d + "/main.cpp", "int main() { return 2; }\n");
        const auto two = g.snapshot();
        QVERIFY(two.made);
        const auto list = g.list();
        QVERIFY(list.size() >= 2);
        QCOMPARE(list[0].hash, two.hash);
        QCOMPARE(list[0].files, 1);
        QVERIFY(g.diff(two.hash).contains("+int main() { return 2; }"));
        QCOMPARE(g.files(two.hash), QStringList{"main.cpp"});

        // Everything lost: get it back.
        QFile::remove(d + "/новый файл.txt");
        QString error;
        QVERIFY(g.restoreFile(one.hash, "новый файл.txt", d + "/back.txt", &error));
        QCOMPARE(read(d + "/back.txt"), "данные\n");
        const QString branch = g.restoreToBranch(one.hash, &error);
        QVERIFY2(!branch.isEmpty(), qPrintable(error));
        QVERIFY(git(d, {"branch", "--list", branch}).contains("restored/"));
        QCOMPARE(g.list().size(), list.size());  // a copy pulled out stays in the list
        QVERIFY(g.diff("HEAD; rm").isEmpty());
        QVERIFY(g.forget());
        QCOMPARE(g.list().size(), 0);
    }
};

QTEST_GUILESS_MAIN(TestFiles)
#include "tst_files.moc"
