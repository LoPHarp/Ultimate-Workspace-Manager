#include "Module.h"

#include "Paths.h"

#include <QJsonObject>

Settings &Settings::instance()
{
    static Settings self;
    return self;
}

Settings::Settings()
{
    m_later.setSingleShot(true);
    m_later.setInterval(400);
    QObject::connect(&m_later, &QTimer::timeout, [this] { flush(); });
}

void Settings::load(const QString &path)
{
    m_path = path;
    m_map = paths::readJson(path).object().toVariantMap();
}

void Settings::set(const QString &key, const QVariant &value)
{
    if (m_map.value(key) == value)
        return;
    m_map[key] = value;
    m_later.start();
}

void Settings::flush()
{
    m_later.stop();
    if (!m_path.isEmpty())
        paths::writeJson(m_path, QJsonDocument(QJsonObject::fromVariantMap(m_map)));
}
