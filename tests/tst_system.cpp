#include "DiscordRpc.h"
#include "I18n.h"
#include "Processes.h"
#include "Profile.h"
#include "Updates.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalServer>
#include <QtEndian>
#include <QtTest>

class TestSystem : public QObject
{
    Q_OBJECT

private slots:
    void smartKill()
    {
        ProcessScanner s;
        s.setDesktopApps({{"steam", "Steam", "steam", "/usr/bin/steam", "steam"},
                          {"org.kde.konsole", "Konsole", "konsole", "konsole", "k"},
                          {"firefox", "Firefox", "firefox", "firefox", "f"},
                          {"org.kde.kwin", "KWin", "kwin_x11", "kwin_x11", "w"}});
        const auto proc = [](qint64 pid, qint64 parent, const char *name, const char *cgroup = "", uint uid = 1000) {
            ProcessInfo p;
            p.pid = pid;
            p.parent = parent;
            p.uid = uid;
            p.name = name;
            p.exe = QString("/usr/bin/") + name;
            p.cgroup = cgroup;
            p.rss = pid;
            return p;
        };
        const QList<ProcessInfo> all{proc(10, 1, "systemd"), proc(100, 10, "steam"), proc(101, 100, "steamwebhelper"), proc(102, 101, "gameoverlay"),
                                     proc(200, 10, "konsole"), proc(201, 200, "uwm"), proc(300, 10, "bwrap", "0::/user.slice/app.slice/app-firefox-300.scope"),
                                     proc(400, 10, "kwin_x11"), proc(500, 1, "steam", "", 0), proc(600, 10, "mystery")};
        const auto running = s.group(all, 1000, 201);
        QCOMPARE(running.size(), 4);
        const auto victims = smartkill::victims(running, {"firefox"});
        QCOMPARE(victims.size(), 1);  // konsole is our parent, kwin is the desktop, mystery is not a known program
        QCOMPARE(victims[0].name, "Steam");
        QCOMPARE(victims[0].pids, QList<qint64>({100, 101, 102}));
        QVERIFY(smartkill::victims(running, {"STEAM", "firefox"}).isEmpty());
    }

    void realProcess()
    {
        QProcess p;
#ifdef Q_OS_WIN
        const QString name = "ping";
        p.start(name, {"-n", "60", "127.0.0.1"});
#else
        const QString name = "sleep";
        p.start(name, {"60"});
#endif
        QVERIFY(p.waitForStarted());
        bool seen = false;
        for (const auto &i : ProcessScanner::scan())
            seen |= i.pid == p.processId() && i.name.compare(name, Qt::CaseInsensitive) == 0 && i.parent == QCoreApplication::applicationPid();
        QVERIFY(seen);
        QCOMPARE(smartkill::alive({p.processId()}).size(), 1);
        const qint64 pid = p.processId();
#ifdef Q_OS_WIN
        smartkill::force({pid});  // a program without a window has nothing to get WM_CLOSE with
#else
        smartkill::close({pid});
#endif
        QVERIFY(p.waitForFinished(3000));
        QVERIFY(smartkill::alive({pid}).isEmpty());
    }

    void desktopFiles()
    {
#ifdef Q_OS_WIN
        QSKIP("Windows has shortcuts instead");
#endif
        QTemporaryDir tmp;
        QFile f(tmp.filePath("com.valve.Steam.desktop"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("[Desktop Entry]\nName=Steam\nExec=env GDK=1 /usr/bin/steam-runtime %U\nIcon=steam\n[Desktop Action Store]\nName=Store\nExec=x\n");
        f.close();
        const auto apps = ProcessScanner::readDesktopApps({tmp.path()});
        QCOMPARE(apps.size(), 1);
        QCOMPARE(apps[0].name, "Steam");
        QCOMPARE(apps[0].exec, "steam-runtime");
        QCOMPARE(apps[0].command, "env GDK=1 /usr/bin/steam-runtime");
    }

    void profiles()
    {
        QTemporaryDir tmp;
        ProfileStore store(tmp.path());
        auto list = store.load();
        QCOMPARE(list.size(), 3);
        list[0].launch = {{"server", "База", "docker compose up", "~/shop", 2, true}};
        list[0].sink = "Наушники";
        QVERIFY(store.save(list[0]));
        QFile bad(tmp.filePath("broken.json"));
        QVERIFY(bad.open(QIODevice::WriteOnly));
        bad.write("{oops");
        bad.close();
        const auto again = ProfileStore(tmp.path()).load();
        QCOMPARE(again.size(), 3);
        QCOMPARE(again[0].launch[0].cwd, "~/shop");
        QCOMPARE(again[0].sink, "Наушники");
        Profile evil = list[0];
        evil.id = "../x";
        QVERIFY(!store.save(evil));
    }

    void updates_data()
    {
        QTest::addColumn<QString>("id");
        QTest::addColumn<QString>("out");
        QTest::addColumn<int>("count");
        QTest::addColumn<QString>("first");
        QTest::newRow("apt") << "apt" << "Listing...\nlibc6/noble-updates,noble-security 2.39-0ubuntu8.14 amd64 [upgradable from: 2.39-0ubuntu8.13]\n" << 1 << "libc6 2.39-0ubuntu8.13 2.39-0ubuntu8.14";
        QTest::newRow("dnf") << "dnf" << "\nfirefox.x86_64   146.0-1.fc43   updates\nkernel.x86_64  6.18.2-200.fc43  updates\nObsoleting Packages\nold.noarch 1 x\n" << 2 << "firefox  146.0-1.fc43";
        QTest::newRow("pacman") << "pacman" << "qt6-base 6.12.0-1 -> 6.12.1-1\n" << 1 << "qt6-base 6.12.0-1 6.12.1-1";
        QTest::newRow("zypper") << "zypper" << "S | Repository | Name | Current Version | Available Version | Arch\n--+--\nv | Main | git | 2.51 | 2.52 | x86_64\n" << 1 << "git 2.51 2.52";
        QTest::newRow("flatpak") << "flatpak" << "com.discordapp.Discord\t0.0.120\tflathub\n" << 1 << "com.discordapp.Discord  0.0.120";
        QTest::newRow("npm") << "npm" << "{\"typescript\":{\"current\":\"5.8.2\",\"wanted\":\"5.9.3\",\"latest\":\"5.9.3\"}}" << 1 << "typescript 5.8.2 5.9.3";
        QTest::newRow("winget") << "winget"
                                << "Name               Id                 Version   Available Source\n----------------------------------------------------------------\n"
                                   "Git                Git.Git            2.50.0    2.52.0    winget\nVLC media player   VideoLAN.VLC       3.0.20    3.0.21    winget\n2 upgrades available.\n"
                                << 2 << "Git 2.50.0 2.52.0";
    }
    void updates()
    {
        QFETCH(QString, id);
        QFETCH(QString, out);
        QFETCH(int, count);
        QFETCH(QString, first);
        const auto list = updates::parse(id, out);
        QCOMPARE(list.size(), count);
        QCOMPARE(list[0].name + " " + list[0].from + " " + list[0].to, first);
    }

    void discord()
    {
        QTemporaryDir tmp;
        qputenv("XDG_RUNTIME_DIR", tmp.path().toUtf8());
        QLocalServer server;
#ifdef Q_OS_WIN
        QVERIFY(server.listen("discord-ipc-0"));
#else
        QVERIFY(server.listen(tmp.filePath("discord-ipc-0")));
#endif
        QList<QJsonObject> got;
        connect(&server, &QLocalServer::newConnection, this, [&] {
            QLocalSocket *c = server.nextPendingConnection();
            connect(c, &QLocalSocket::readyRead, c, [&got, c] {
                while (c->bytesAvailable() >= 8) {
                    const QByteArray head = c->read(8);
                    const QJsonObject o = QJsonDocument::fromJson(c->read(qFromLittleEndian<quint32>(head.constData() + 4))).object();
                    got.append(o);
                    if (qFromLittleEndian<quint32>(head.constData()) == 0)
                        c->write(DiscordRpc::frame(1, {{"evt", "READY"}, {"data", QJsonObject{{"user", QJsonObject{{"username", "lopharp"}}}}}}));
                    else
                        c->write(DiscordRpc::frame(1, {{"cmd", "SET_ACTIVITY"}, {"evt", QJsonValue::Null}}));
                }
            });
        });
        DiscordRpc rpc;
        rpc.setClientId("123456789012345678");
        DiscordActivity a;
        a.name = "Half-Life 3";
        a.details = "Глава 1";
        a.state = "x";  // too short for Discord, must be left out
        a.button1 = "Портфолио";
        a.url1 = "https://lopharp.github.io/my-site/";
        a.start = 1766600000;
        rpc.show(a);
        QTRY_COMPARE(got.size(), 2);
        QCOMPARE(got[0]["client_id"].toString(), "123456789012345678");
        QCOMPARE(got[1]["cmd"].toString(), "SET_ACTIVITY");
        const QJsonObject act = got[1]["args"].toObject()["activity"].toObject();
        QCOMPARE(act["name"].toString(), "Half-Life 3");
        QVERIFY(!act.contains("state"));
        QCOMPARE(act["buttons"].toArray().size(), 1);
        QCOMPARE(rpc.user(), "lopharp");
        rpc.hide();
        QTRY_COMPARE(got.size(), 3);
        QVERIFY(got[2]["args"].toObject()["activity"].isNull());
        server.close();
        rpc.show(a);
        QTRY_COMPARE(rpc.state(), DiscordRpc::State::NoClient);
    }
};

QTEST_GUILESS_MAIN(TestSystem)
#include "tst_system.moc"
