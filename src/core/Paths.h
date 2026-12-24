#pragma once

#include <QJsonDocument>
#include <QString>

namespace paths {

// UWM_HOME moves everything the program writes into one folder (tests, portable copy).
QString config();
QString data();
QString cache();
QString configFile(const QString &name);
QString dataFile(const QString &name);

QJsonDocument readJson(const QString &path);
bool writeJson(const QString &path, const QJsonDocument &doc);

// "/home/me/x" -> "~/x"
QString pretty(const QString &path);
QString expand(QString path);

QString humanSize(qint64 bytes);

}
