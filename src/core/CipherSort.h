#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

// CipherSort engine: sorting exactly as in the original program plus its file formats.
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

// Files of CipherSort 3 (.csort) and of the old versions 1.0 and 2.0. New files are always
// written in the new format, the old ciphers leak the password.
struct Opened
{
    bool ok = false;
    QByteArray plain;
    QString format;   // "CipherSort 3", "CipherSort 2 (RC4)"...
    QString name;     // original file name, when the format keeps it
    int leaked = 0;   // first characters of the password readable from an old file
    QString error;
};

bool looksEncrypted(const QByteArray &data, const QString &fileName);
Opened open(const QByteArray &data, const QString &password);
QByteArray encrypt(const QByteArray &data, const QString &password, const QString &fileName, bool armor, QString *error);

}
