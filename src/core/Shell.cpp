#include "Shell.h"

#include <QFile>
#include <QStandardPaths>

namespace shell {

Command line(const QString &text)
{
#ifdef Q_OS_WIN
    return {"cmd.exe", {"/c", text}};
#else
    return {"/bin/sh", {"-c", text}};
#endif
}

QString python()
{
#ifdef Q_OS_WIN
    // "python3.exe" of a clean Windows only opens the shop, so it goes last.
    for (const char *name : {"python", "py", "python3"})
#else
    for (const char *name : {"python3", "python"})
#endif
        if (const QString p = QStandardPaths::findExecutable(name); !p.isEmpty())
            return p;
    return {};
}

QString tesseract()
{
    const QString p = QStandardPaths::findExecutable("tesseract");
#ifdef Q_OS_WIN
    // The installer does not add itself to PATH.
    for (const QString &root : {qEnvironmentVariable("ProgramFiles"), qEnvironmentVariable("LOCALAPPDATA") + "/Programs"})
        if (const QString path = root + "/Tesseract-OCR/tesseract.exe"; p.isEmpty() && QFile::exists(path))
            return path;
#endif
    return p;
}

}
