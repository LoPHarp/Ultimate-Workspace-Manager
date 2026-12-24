#include "CipherSort.h"

#include "I18n.h"
#include "crypto/container.h"
#include "crypto/legacy.h"

#include <QBuffer>
#include <QDateTime>
#include <QMap>
#include <QRegularExpression>

namespace ciphersort {

namespace {

bool lessNoCase(const QString &a, const QString &b)
{
    return QString::compare(a, b, Qt::CaseInsensitive) < 0;
}

bool lessTrimmed(const QString &a, const QString &b)
{
    return QString::compare(a.trimmed(), b.trimmed(), Qt::CaseInsensitive) < 0;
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

static QString explain(cs::CryptoError e)
{
    using E = cs::CryptoError;
    switch (e) {
    case E::None: return {};
    case E::EmptyPassword: return tr_("Введите пароль");
    case E::WrongPassword: return tr_("Пароль не подошёл");
    case E::NeedsKeyFile: return tr_("Файл закрыт ещё и ключевым файлом. Откройте его в самом CipherSort.");
    case E::NotEncrypted: return tr_("Это не файл CipherSort");
    case E::NewerVersion: return tr_("Файл сделан более новой версией CipherSort");
    case E::UnsafeParameters:
    case E::Damaged:
    case E::Truncated: return tr_("Файл повреждён");
    case E::OutOfMemory: return tr_("Не хватило памяти");
    default: return tr_("Файл не прочитался");
    }
}

bool looksEncrypted(const QByteArray &data, const QString &fileName)
{
    return cs::looksEncrypted(data.left(cs::ContainerHeader::Size)) || cs::looksArmored(data) || cs::maybeLegacy(data.left(4096), fileName);
}

Opened open(const QByteArray &data, const QString &password)
{
    Opened r;
    if (password.isEmpty()) {
        r.error = explain(cs::CryptoError::EmptyPassword);
        return r;
    }
    if (!cs::initCrypto()) {
        r.error = tr_("Библиотека шифрования не запустилась");
        return r;
    }
    QByteArray bytes = cs::looksArmored(data) ? cs::fromArmor(data) : data;
    if (cs::looksEncrypted(bytes)) {
        QBuffer in(&bytes), out(&r.plain);
        in.open(QIODevice::ReadOnly);
        out.open(QIODevice::WriteOnly);
        cs::Metadata meta;
        const cs::CryptoError e = cs::unseal(in, out, password, {}, &meta);
        r.ok = e == cs::CryptoError::None;
        r.error = explain(e);
        r.format = "CipherSort 3";
        r.name = meta.name;
        if (!r.ok)
            r.plain.clear();
        return r;
    }
    const cs::LegacyResult old = cs::openLegacy(bytes, password);
    if (old.kind == cs::LegacyKind::None) {
        r.error = tr_("Пароль не подошёл, или это не файл CipherSort");
        return r;
    }
    r.ok = true;
    r.plain = old.plain;
    r.format = old.kind == cs::LegacyKind::V1Xor ? "CipherSort 1" : old.kind == cs::LegacyKind::V2Xor ? "CipherSort 2 (XOR)" : "CipherSort 2 (RC4)";
    r.leaked = cs::leakedPasswordBytes(old.kind);
    return r;
}

QByteArray encrypt(const QByteArray &data, const QString &password, const QString &fileName, bool armor, QString *error)
{
    cs::FileKey key;
    cs::CryptoError e = cs::initCrypto() ? cs::FileKey::create(password, {}, cs::KdfParams::strong(), &key) : cs::CryptoError::OutOfMemory;
    QByteArray result;
    if (e == cs::CryptoError::None) {
        QByteArray bytes = data;
        QBuffer in(&bytes), out(&result);
        in.open(QIODevice::ReadOnly);
        out.open(QIODevice::WriteOnly);
        cs::Metadata meta;
        meta.name = fileName;
        meta.size = data.size();
        meta.modifiedMs = QDateTime::currentMSecsSinceEpoch();
        meta.isText = true;
        meta.encoding = "UTF-8";
        meta.lineEnd = "LF";
        e = cs::seal(in, out, key, meta);
    }
    if (e != cs::CryptoError::None) {
        if (error)
            *error = explain(e);
        return {};
    }
    return armor ? cs::toArmor(result) : result;
}

}
