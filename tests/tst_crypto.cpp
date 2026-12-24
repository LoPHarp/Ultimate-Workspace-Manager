#include "CipherSort.h"

#include <QtTest>

class TestCrypto : public QObject
{
    Q_OBJECT

    static QByteArray read(const QString &path)
    {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }

private slots:
    void cipherSortFiles()
    {
        const QString d = TEST_DATA;
        const QByteArray plain = read(d + "/plain.txt");
        const auto fresh = ciphersort::open(read(d + "/sample.csort"), "demo-password");
        QVERIFY2(fresh.ok, qPrintable(fresh.error));
        QCOMPARE(fresh.plain, plain);
        QCOMPARE(fresh.name, "plain.txt");
        for (const char *old : {"/v2-rc4.bin", "/v2-xor.bin"}) {
            const auto r = ciphersort::open(read(d + old), "demo-password");
            QVERIFY(r.ok);
            QCOMPARE(r.plain, plain);
            QCOMPARE(r.leaked, 7);
        }
        QVERIFY(!ciphersort::open(read(d + "/sample.csort"), "wrong").ok);
        QString error;
        const QByteArray sealed = ciphersort::encrypt(plain, "п@роль", "list.txt", true, &error);
        QVERIFY(sealed.startsWith("-----BEGIN CIPHERSORT-----"));
        const auto back = ciphersort::open(sealed, "п@роль");
        QCOMPARE(back.plain, plain);
        QCOMPARE(back.name, "list.txt");
    }

    void cipherSortOrder()
    {
        using namespace ciphersort;
        const QStringList in{"banana 2", " apple 1", "banana 1", "", "Apple 3", "banana 1"};
        const auto g = sort(in, {Method::PrefixAlphabetical, Duplicates::MoveToEnd, 5, false});
        QCOMPARE(g.size(), 4);
        QCOMPARE(g[2].key, "banan");
        QCOMPARE(g[2].lines, QStringList({"banana 1", "banana 2"}));
        QVERIFY(g[3].duplicates);
        QCOMPARE(render(g, true).count("======="), 8);
        QCOMPARE(sort(in, {Method::Alphabetical, Duplicates::Deduplicate, 5, false})[0].lines.size(), 4);
        QCOMPARE(links("см. https://a.com/x?y=1, и www.b.ua."), QStringList({"https://a.com/x?y=1", "https://www.b.ua"}));
    }
};

QTEST_GUILESS_MAIN(TestCrypto)
#include "tst_crypto.moc"
