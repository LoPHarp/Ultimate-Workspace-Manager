#include "Calculator.h"
#include "CodeCombiner.h"
#include "I18n.h"
#include "Inspector.h"
#include "TextCleaner.h"
#include "TradeParser.h"

#include <QtTest>

class TestText : public QObject
{
    Q_OBJECT

private slots:
    void cleanup() { I18n::instance().setLang("ru"); }
    void calculator_data()
    {
        QTest::addColumn<QString>("in");
        QTest::addColumn<QString>("out");
        const auto row = [](const char *in, const char *out) { QTest::newRow(in) << QString::fromUtf8(in) << QString::fromUtf8(out); };
        row("1920*1080", "2073600");
        row("1920×1080 =", "2073600");
        row("2+2*2", "6");
        row("(1+2)*3^2", "27");
        row("2^3^2", "512");
        row("-2^2", "-4");
        row("7/2", "3.5");
        row("0.1+0.2", "0.3");
        row("17 % 5", "2");
        row("5!", "120");
        row("sqrt(2)", "1.41421356");
        row("max(3, 8, 5)", "8");
        row("1 234,56 + 1", "1235.56");
        row("1,234.56 * 2", "2469.12");
        row("1.234,56 * 2", "2469.12");
        row("3,5 * 2", "7");
        row("10k * 12", "120000");
        row("0xFF + 1", "256");
        row("0xF0 & 0x3C", "48");
        row("1 << 20", "1048576");
        row("15% от 2400", "360");
        row("2400 + 15%", "2760");
        row("200 - 10%", "180");
        row("255 in hex", "0xFF");
        row("0xff в dec", "255");
        row("10 to bin", "0b1010");
        row("150 usd in uah", "6769.50 UAH");
        row("150$ в гривнах", "6769.50 UAH");
        row("$1,500 to eur", "1401.55 EUR");
        row("100 евро в злотых", "443.12 PLN");
        row("1000 грн в доллары", "22.16 USD");
        row("5 km in mi", "3.1069 mi");
        row("5 ft 11 in to cm", "180.34 cm");
        row("180 см в дюймы", "70.8661 in");
        row("120 km/h in m/s", "33.3333 m/s");
        row("700 MB to MiB", "667.57 MiB");
        row("2h 30m in min", "150 min");
        row("3 часа в минуты", "180 min");
        row("36.6 C to F", "97.88 °F");
        row("25.12.2026 + 90 дней", "25.03.2027");
        row("01.01.2027 - 24.12.2026", "8 дней");
        row("дней до 01.01.2027", "8");
    }
    void calculator()
    {
        QFETCH(QString, in);
        QFETCH(QString, out);
        Calculator c;
        c.setRates({{"USD", 45.13}, {"EUR", 48.30}, {"PLN", 10.90}}, QDate(2026, 12, 23), "НБУ");
        const CalcResult r = c.eval(in, QDate(2026, 12, 24));
        QVERIFY2(r.ok, qPrintable(in + ": " + r.error));
        QCOMPARE(r.text, out);
    }
    void calculatorRefuses()
    {
        Calculator c;
        for (const char *bad : {"", "привет", "5/0", "(2+3", "2+", "150 usd in uah", "rm -rf /", "5 kg in km"}) {
            const CalcResult r = c.eval(QString::fromUtf8(bad));
            QVERIFY2(!r.ok, bad);
            QVERIFY2(!r.error.isEmpty(), bad);
        }
    }

    void calculatorExamples_data()
    {
        QTest::addColumn<QString>("lang");
        for (const char *l : {"ru", "en", "uk"})
            QTest::newRow(l) << l;
    }
    void calculatorExamples()  // the ones shown on the page must work in each language
    {
        QFETCH(QString, lang);
        auto &i18n = I18n::instance();
        QVERIFY(i18n.load(QString(ASSETS) + "/data/i18n.json"));
        i18n.setLang(lang);
        Calculator c;
        const QMap<QString, QString> want{{tr_("15% от 2400"), "360"}, {tr_("5 миль в км"), "8.0467 km"}, {tr_("90 мин в ч"), "1.5 h"}, {tr_("255 в hex"), "0xff"}};
        for (auto it = want.begin(); it != want.end(); ++it) {
            const CalcResult r = c.eval(it.key());
            QVERIFY2(r.ok, qPrintable(it.key() + ": " + r.error));
            QCOMPARE(r.text.toLower(), it.value());
        }
    }
    void graph()
    {
        QString error;
        const QList<double> y = Calculator::curve("x^2 - 4", -2, 2, 5, &error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QCOMPARE(y, (QList<double>{0, -3, -4, -3, 0}));
        const QList<double> hole = Calculator::curve("1 / x", -1, 1, 3, &error);
        QVERIFY(!std::isfinite(hole[1]));
        QCOMPARE(hole[2], 1.0);
        Calculator::curve("x +", 0, 1, 2, &error);
        QVERIFY(!error.isEmpty());
    }

    void cleanerPdf()
    {
        const QString pdf = "Сетевые  протоколы опре-\nделяют правила обмена\nданными между узлами.   \n\nВторой абзац\u00A0начинается\nздесь.\n\n\n\n- пункт один\n- пункт два\n";
        QCOMPARE(textcleaner::guess(pdf), "pdf");
        QCOMPARE(textcleaner::clean(pdf, textcleaner::preset("pdf")),
                 "Сетевые протоколы определяют правила обмена данными между узлами.\n\nВторой абзац начинается здесь.\n\n- пункт один\n- пункт два");
    }
    void cleanerTerminal()
    {
        const QString shell = "$ git commit —amend\nuser@pc:~/x$ echo “привет”\n";
        QCOMPARE(textcleaner::guess(shell), "terminal");
        QCOMPARE(textcleaner::clean(shell, textcleaner::preset("terminal")), "git commit --amend\necho \"привет\"");
    }
    void cleanerKeepsCode()
    {
        const QString code = "def f(x):\n    if x:\n        return  1\n    return 0";
        QCOMPARE(textcleaner::guess(code), "light");
        QCOMPARE(textcleaner::clean(code, textcleaner::preset("light")), "def f(x):\n    if x:\n        return 1\n    return 0");
        textcleaner::Options one;
        one.oneLine = true;
        QCOMPARE(textcleaner::clean("a \n  b\n\nc ", one), "a b c");
    }

    void inspector_data()
    {
        QTest::addColumn<QString>("in");
        QTest::addColumn<QString>("kind");
        QTest::addColumn<QString>("title");
        const auto row = [](const char *in, const char *kind, const char *title) { QTest::newRow(in) << QString::fromUtf8(in) << kind << QString::fromUtf8(title); };
        row("#7d7bff", "color", "#7D7BFF");
        row("404", "http", "HTTP 404");
        row("755", "chmod", "chmod 755  rwxr-xr-x");
        row("139", "exit", "Код выхода 139");
        row("*/15 * * * *", "cron", "Расписание cron");
        row("192.168.1.0/24", "ip", "192.168.1.0/24");
        row("{\"a\": 1}", "json", "JSON без ошибок");
        row("{\"a\": 1,}", "json", "В JSON ошибка");
        row("0KDQsNCx0L7RgtCw0LXRgg==", "base64", "Текст в Base64");
        row("d41d8cd98f00b204e9800998ecf8427e", "hash", "MD5");
        row("std::unordered_map<int, int> m;", "reference", "std::unordered_map");
        row("что-то непонятное", "text", "2 слова");
    }
    void inspector()
    {
        QFETCH(QString, in);
        QFETCH(QString, kind);
        QFETCH(QString, title);
        Inspector i;
        QVERIFY(i.loadReference(ASSETS "/data/reference.json"));
        const QVariantList cards = i.inspect(in, QDateTime(QDate(2026, 12, 24), QTime(12, 0), QTimeZone::UTC));
        QVERIFY(!cards.isEmpty());
        QCOMPARE(cards[0].toMap()["kind"].toString(), kind);
        QCOMPARE(cards[0].toMap()["title"].toString(), title);
    }
    void inspectorDetails()
    {
        Inspector i;
        QCOMPARE(i.inspect("0KDQsNCx0L7RgtCw0LXRgg==")[0].toMap()["code"].toString(), "Работает");
        QCOMPARE(i.inspect("https://shop.ua/p?id=7&utm_source=tg&fbclid=x")[0].toMap()["code"].toString(), "https://shop.ua/p?id=7");
        QCOMPARE(i.inspect("30 4 * * *")[0].toMap()["body"].toString(), "в 04:30");
        const QVariantMap jwt = i.inspect("eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiJkZW1vIiwiZXhwIjoxNzAwMDAwMDAwfQ.x")[0].toMap();
        QCOMPARE(jwt["kind"].toString(), "jwt");
        QVERIFY(jwt["code"].toString().contains("demo"));
    }

    void combiner()
    {
        QTemporaryDir tmp;
        const auto put = [&tmp](const QString &name, const QByteArray &data) {
            QDir().mkpath(QFileInfo(tmp.filePath(name)).absolutePath());
            QFile f(tmp.filePath(name));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(data);
        };
        put("src/main.cpp", "int main() {}\n");
        put("src/a/util.h", "#pragma once\n\nint x;\n");
        put("README.md", "```sh\nmake\n```\n");
        put("logo.png", QByteArray("\x89PNG\0\0", 6));
        put("node_modules/x/index.js", "1");
        put(".env", "API_KEY = \"abcdef123456\"\n");
        const QStringList files = combiner::listFiles(tmp.path());
        QCOMPARE(files.size(), 5);
        const auto r = combiner::combine(tmp.path(), files, {});
        QCOMPARE(r.files, 4);
        QCOMPARE(r.skipped.size(), 1);
        QCOMPARE(r.secrets.size(), 1);
        QVERIFY(r.text.contains("### src/a/util.h\n```cpp\n#pragma once\n\nint x;\n```"));
        QVERIFY(r.text.contains("### README.md\n````markdown\n```sh\nmake\n```\n````"));
        QVERIFY(r.text.contains("├── src/\n│   ├── a/\n│   │   └── util.h\n│   └── main.cpp"));
        QVERIFY(!r.text.contains("node_modules"));
        combiner::Options o;
        o.fences = o.tree = false;
        o.lineNumbers = o.dropBlank = true;
        QCOMPARE(combiner::combine(tmp.path(), {tmp.filePath("src/a/util.h")}, o).text, "===== src/a/util.h =====\n1 | #pragma once\n2 | int x;");
    }

    void tradeChat()
    {
        const QString chat = "[19:42] VoidRunner: WTS [Primed Continuity] 40p, [Arcane Energize] 55p r5\n"
                             "[19:42] Kestrel_7: WTB [Primed Flow] 4Op\n"
                             "[19:43] Mira.Prime: WT5 2x [Forma Blueprint] 15 plat WTB [Primed\nContinuity] 30p\n"
                             "[19:44] Bolt: hello everyone\n";
        QCOMPARE(trade::guessKind(chat), "chat");
        const auto o = trade::parseChat(chat);
        QCOMPARE(o.size(), 5);
        QCOMPARE(o[0].nick, "VoidRunner");
        QCOMPARE(o[0].item, "Primed Continuity");
        QCOMPARE(o[0].price, 40);
        QCOMPARE(o[1].note, "r5");
        QCOMPARE(o[2].price, 40);
        QCOMPARE(o[2].action, "WTB");
        QCOMPARE(o[3].action, "WTS");
        QCOMPARE(o[3].count, 2);
        QCOMPARE(o[3].price, 15);
        QCOMPARE(o[4].item, "Primed Continuity");
        QCOMPARE(trade::parseChat("[19:45] Kestrel 7: WTS [Condition Overload] 20p").value(0).nick, "Kestrel_7");
        QCOMPARE(trade::parseChat("[19:45] Kestrel_ 7: WTS [Condition Overload] 20p").value(0).nick, "Kestrel_7");
        QCOMPARE(trade::parseChat("[19:45] WTS: [Condition Overload] 20p").value(0).nick, "");
        const auto s = trade::stats(o);
        QCOMPARE(s[0].item, "Primed Continuity");
        QCOMPARE(s[0].minSell, 40);
        QCOMPARE(s[0].maxBuy, 30);
        QCOMPARE(s[0].median, 35);
        const QStringList note = trade::toNote(o).trimmed().split('\n');
        QCOMPARE(note.size(), 5);
        QVERIFY(note[0].contains("VoidRunner") && note[0].contains("Primed Continuity") && note[0].contains("40"));
    }
    void tradeLog()
    {
        const QString log = "2026-12-24 19:40:01 INFO server started\n2026-12-24 19:41:12 ERROR cannot open socket\n  at net.cpp:42\n19:41:13 WARNING retry\n";
        QCOMPARE(trade::guessKind(log), "log");
        const auto l = trade::parseLog(log);
        QCOMPARE(l.size(), 3);
        QCOMPARE(l[1].level, "ERROR");
        QVERIFY(l[1].text.contains("net.cpp:42"));
        QCOMPARE(l[2].level, "WARN");
    }
};

QTEST_GUILESS_MAIN(TestText)
#include "tst_text.moc"
