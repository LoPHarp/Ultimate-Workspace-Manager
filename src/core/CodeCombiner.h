#pragma once

#include <QString>
#include <QStringList>

namespace combiner {

struct Options
{
    bool tree = true;            // file tree on top
    bool fences = true;          // markdown ``` blocks, plain "=====" headers otherwise
    bool lineNumbers = false;
    bool dropBlank = false;      // remove empty lines
    qint64 maxFileBytes = 400 * 1024;
};

struct Skipped
{
    QString path;
    QString why;
};

struct Secret
{
    QString path;
    int line = 0;
    QString what;
};

struct Result
{
    QString text;
    int files = 0;
    int lines = 0;
    qint64 chars = 0;
    qint64 tokens = 0;  // rough: a language model sees about this many
    QList<Skipped> skipped;
    QList<Secret> secrets;
};

// Folders nobody wants in the result: .git, node_modules, build...
bool ignoredDir(const QString &name);
bool looksBinary(const QByteArray &head);
QString language(const QString &fileName);
QStringList listFiles(const QString &root);
QList<Secret> findSecrets(const QString &path, const QString &text);

Result combine(const QString &root, QStringList files, const Options &options);

}
