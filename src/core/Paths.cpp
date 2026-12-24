#include "Paths.h"

#include "I18n.h"

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStandardPaths>

namespace paths {

namespace {

QString make(QStandardPaths::StandardLocation where, const char *portable)
{
    const QString home = qEnvironmentVariable("UWM_HOME");
    const QString dir = home.isEmpty() ? QStandardPaths::writableLocation(where) + "/uwm"
                                       : home + "/" + portable;
    QDir().mkpath(dir);
    return dir;
}

}

QString config() { return make(QStandardPaths::GenericConfigLocation, "config"); }
QString data() { return make(QStandardPaths::GenericDataLocation, "data"); }
QString cache() { return make(QStandardPaths::GenericCacheLocation, "cache"); }
QString configFile(const QString &name) { return config() + "/" + name; }
QString dataFile(const QString &name) { return data() + "/" + name; }

QJsonDocument readJson(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll());
}

bool writeJson(const QString &path, const QJsonDocument &doc)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(doc.toJson(QJsonDocument::Indented));
    return file.commit();
}

QString pretty(const QString &path)
{
    const QString home = QDir::homePath();
    if (path == home)
        return "~";
    return path.startsWith(home + "/") ? "~" + path.mid(home.size()) : path;
}

QString expand(QString path)
{
    if (path == "~" || path.startsWith("~/"))
        path.replace(0, 1, QDir::homePath());
    return path;
}

QString humanSize(qint64 bytes)
{
    static const char *units[] = {"Б", "КБ", "МБ", "ГБ", "ТБ"};
    double value = double(bytes);
    int unit = 0;
    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }
    const QString number = unit == 0 || value >= 100 ? QString::number(qRound64(value))
                                                     : QString::number(value, 'f', 1);
    return number + " " + tr_(units[unit]);
}

}
