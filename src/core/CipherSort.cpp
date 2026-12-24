#include "CipherSort.h"

#include <QMap>
#include <QRegularExpression>
#include <sodium.h>

namespace ciphersort {

namespace {

const QByteArray kOld = "CPSORT";
const QByteArray kNew = "CPSORT2\n";

bool lessNoCase(const QString &a, const QString &b)
{
    return QString::compare(a, b, Qt::CaseInsensitive) < 0;
}

bool lessTrimmed(const QString &a, const QString &b)
{
    return QString::compare(a.trimmed(), b.trimmed(), Qt::CaseInsensitive) < 0;
}

QByteArray xorStream(QByteArray data, const QByteArray &key)
{
    for (qsizetype i = 0; i < data.size(); ++i)
        data[i] = char(data[i] ^ key[i % key.size()]);
    return data;
}

QByteArray rc4(QByteArray data, const QByteArray &key)
{
    unsigned char s[256];
    for (int i = 0; i < 256; ++i)
        s[i] = uchar(i);
    unsigned j = 0;
    for (int i = 0; i < 256; ++i) {
        j = (j + s[i] + uchar(key[i % key.size()])) % 256;
        std::swap(s[i], s[j]);
    }
    unsigned i = 0;
    j = 0;
    for (char &c : data) {
        i = (i + 1) % 256;
        j = (j + s[i]) % 256;
        std::swap(s[i], s[j]);
        c = char(c ^ s[(s[i] + s[j]) % 256]);
    }
    return data;
}

const unsigned char *u8(const QByteArray &b) { return reinterpret_cast<const unsigned char *>(b.constData()); }
unsigned char *u8(QByteArray &b) { return reinterpret_cast<unsigned char *>(b.data()); }

QByteArray derive(const QString &password, const QByteArray &salt)
{
    const QByteArray pw = password.toUtf8();
    QByteArray key(32, Qt::Uninitialized);
    return crypto_pwhash(u8(key), 32, pw.constData(), size_t(pw.size()), u8(salt), crypto_pwhash_OPSLIMIT_INTERACTIVE, crypto_pwhash_MEMLIMIT_INTERACTIVE,
                         crypto_pwhash_ALG_ARGON2ID13) == 0 ? key : QByteArray();
}

}

QList<Group> sort(const QStringList &input, const Config &config)
{
    QMap<QString, int> counts;  // ordered, like std::map in the original
    for (const QString &raw : input)
        if (!raw.trimmed().isEmpty())
            ++counts[config.keepFormatting ? raw : raw.trimmed()];

    QStringList pool, dups;
    for (auto it = counts.cbegin(); it != counts.cend(); ++it) {
        const int n = config.duplicates == Duplicates::KeepAll ? it.value() : 1;
        for (int i = 0; i < n; ++i)
            pool.append(it.key());
        if (config.duplicates == Duplicates::MoveToEnd)
            for (int i = 1; i < it.value(); ++i)
                dups.append(it.key());
    }
    if (pool.isEmpty())
        return {};

    QList<Group> out;
    if (config.method == Method::Alphabetical) {
        std::stable_sort(pool.begin(), pool.end(), lessTrimmed);
        out.append({{}, pool, false});
    } else {
        QMap<QString, QStringList> groups;
        for (const QString &line : std::as_const(pool))
            groups[config.method == Method::WholeLine ? line : line.trimmed().left(qMax(1, config.prefix))].append(line);
        for (auto it = groups.cbegin(); it != groups.cend(); ++it)
            out.append({it.key(), it.value(), false});
        if (config.method == Method::PrefixAlphabetical)
            for (Group &g : out)
                std::stable_sort(g.lines.begin(), g.lines.end(), lessTrimmed);
        std::stable_sort(out.begin(), out.end(), [](const Group &a, const Group &b) { return lessNoCase(a.key, b.key); });
    }
    if (!dups.isEmpty())
        out.append({"DUPLICATES", dups, true});
    return out;
}

QString render(const QList<Group> &groups, bool headers)
{
    QString s;
    for (qsizetype i = 0; i < groups.size(); ++i) {
        const Group &g = groups[i];
        if (headers && (g.duplicates || !g.key.isEmpty()))
            s += g.duplicates ? QStringLiteral("======= [ ДУБЛИКАТЫ ] =======\n") : "======= [\"" + g.key + "\"] =======\n";
        s += g.lines.join('\n') + "\n";
        if (headers && i + 1 < groups.size())
            s += "\n";
    }
    return s;
}

QStringList links(const QString &line)
{
    static const QRegularExpression re(R"((?:https?://|www\.)[^\s"'<>]+)", QRegularExpression::CaseInsensitiveOption);
    QStringList out;
    for (auto it = re.globalMatch(line); it.hasNext();) {
        QString u = it.next().captured();
        while (!u.isEmpty() && QString(".,;:!?)]").contains(u.back()))
            u.chop(1);
        out.append(u.startsWith("www.", Qt::CaseInsensitive) ? "https://" + u : u);
    }
    return out;
}

bool isStrong(const QByteArray &data)
{
    return data.startsWith(kNew);
}

Cipher detect(const QByteArray &data, const QString &password)
{
    if (isStrong(data))
        return Cipher::Strong;
    const QByteArray key = password.toUtf8();
    if (key.isEmpty() || data.size() < 7)
        return Cipher::None;
    const QByteArray head = xorStream(data.left(7), key);
    if (!head.startsWith(kOld))
        return Cipher::None;
    return head[6] == 'X' ? Cipher::Xor : head[6] == 'R' ? Cipher::Rc4 : Cipher::None;
}

QByteArray legacy(const QByteArray &data, const QString &password, Cipher method)
{
    const QByteArray key = password.toUtf8();
    return method == Cipher::Xor ? xorStream(data, key) : rc4(data, key);
}

QByteArray encrypt(const QByteArray &data, const QString &password, Cipher method)
{
    if (password.isEmpty())
        return {};
    if (method == Cipher::Xor || method == Cipher::Rc4)
        return xorStream(kOld + (method == Cipher::Xor ? 'X' : 'R'), password.toUtf8()) + legacy(data, password, method);
    if (sodium_init() < 0)
        return {};
    // CPSORT2\n | salt 16 | nonce 24 | XChaCha20-Poly1305(Argon2id(password, salt))
    QByteArray head = kNew;
    QByteArray rnd(crypto_pwhash_SALTBYTES + crypto_aead_xchacha20poly1305_ietf_NPUBBYTES, Qt::Uninitialized);
    randombytes_buf(rnd.data(), size_t(rnd.size()));
    head += rnd;
    const QByteArray key = derive(password, rnd.left(crypto_pwhash_SALTBYTES)), nonce = rnd.mid(crypto_pwhash_SALTBYTES);
    if (key.isEmpty())
        return {};
    QByteArray body(data.size() + crypto_aead_xchacha20poly1305_ietf_ABYTES, Qt::Uninitialized);
    crypto_aead_xchacha20poly1305_ietf_encrypt(u8(body), nullptr, u8(data), size_t(data.size()), u8(kNew), size_t(kNew.size()), nullptr, u8(nonce), u8(key));
    return head + body;
}

QByteArray decrypt(const QByteArray &data, const QString &password, Cipher *was, bool *ok)
{
    *ok = false;
    const Cipher c = detect(data, password);
    if (was)
        *was = c;
    if (c == Cipher::Xor || c == Cipher::Rc4) {
        *ok = true;
        return legacy(data.mid(7), password, c);
    }
    constexpr int head = 8 + crypto_pwhash_SALTBYTES + crypto_aead_xchacha20poly1305_ietf_NPUBBYTES;
    if (c != Cipher::Strong || sodium_init() < 0 || data.size() < head + int(crypto_aead_xchacha20poly1305_ietf_ABYTES))
        return {};
    const QByteArray key = derive(password, data.mid(8, crypto_pwhash_SALTBYTES)), nonce = data.mid(8 + crypto_pwhash_SALTBYTES, crypto_aead_xchacha20poly1305_ietf_NPUBBYTES);
    const QByteArray body = data.mid(head);
    QByteArray plain(body.size() - crypto_aead_xchacha20poly1305_ietf_ABYTES, Qt::Uninitialized);
    if (key.isEmpty() || crypto_aead_xchacha20poly1305_ietf_decrypt(u8(plain), nullptr, nullptr, u8(body), size_t(body.size()), u8(kNew), size_t(kNew.size()), u8(nonce), u8(key)) != 0)
        return {};
    *ok = true;
    return plain;
}

}
