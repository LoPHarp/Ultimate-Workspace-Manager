#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

// CipherSort engine: sorting exactly as in the original program, its old RC4/XOR files,
// and a strong format for new ones.
namespace ciphersort {

enum class Method { Prefix, WholeLine, Alphabetical, PrefixAlphabetical };
enum class Duplicates { KeepAll, Deduplicate, MoveToEnd };

struct Config
{
    Method method = Method::PrefixAlphabetical;
    Duplicates duplicates = Duplicates::KeepAll;
    int prefix = 5;
    bool keepFormatting = false;
};

struct Group
{
    QString key;
    QStringList lines;
    bool duplicates = false;
};

QList<Group> sort(const QStringList &lines, const Config &config);
QString render(const QList<Group> &groups, bool headers);
QStringList links(const QString &line);

enum class Cipher { None, Xor, Rc4, Strong };
// None when the bytes are not an encrypted file or the password is wrong.
Cipher detect(const QByteArray &data, const QString &password);
QByteArray legacy(const QByteArray &data, const QString &password, Cipher method);
QByteArray encrypt(const QByteArray &data, const QString &password, Cipher method);
QByteArray decrypt(const QByteArray &data, const QString &password, Cipher *was, bool *ok);
bool isStrong(const QByteArray &data);

}
