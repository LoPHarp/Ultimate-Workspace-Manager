#pragma once

#include <QString>
#include <QStringList>

// Programs that go by different names on different systems.
namespace shell {

struct Command
{
    QString program;
    QStringList arguments;
};

// A line the way a person types it in the terminal.
Command line(const QString &text);

// Empty when it is not installed.
QString python();
QString tesseract();

}
