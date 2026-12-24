#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// Every package manager of the machine behind one list. Commands and parsers only,
// the process is started by the caller.
namespace updates {

struct Package
{
    QString name, from, to, source;
};

struct Manager
{
    QString id, title, binary;
    QStringList check;    // full command line
    QStringList refresh;  // may be empty; needs root
    QStringList upgrade;
    bool root = false;
    QList<int> okCodes{0};
};

QList<Manager> all();
QList<Package> parse(const QString &managerId, const QString &output);

}
