#include "Profile.h"

#include "I18n.h"
#include "Paths.h"

#include <QDir>
#include <QJsonArray>
#include <QUuid>

QJsonObject LaunchItem::toJson() const
{
    return {{"type", type}, {"title", title}, {"target", target}, {"cwd", cwd}, {"delay", delay}, {"enabled", enabled}};
}

LaunchItem LaunchItem::fromJson(const QJsonObject &o)
{
    return {o["type"].toString("app"), o["title"].toString(), o["target"].toString(), o["cwd"].toString(), o["delay"].toInt(), o["enabled"].toBool(true)};
}

QJsonObject Profile::toJson() const
{
    QJsonArray items;
    for (const LaunchItem &i : launch)
        items.append(i.toJson());
    return {{"id", id}, {"name", name}, {"icon", icon}, {"color", color}, {"shape", shape}, {"smartKill", kill}, {"keep", QJsonArray::fromStringList(keep)},
            {"launch", items}, {"audio", QJsonObject{{"output", sink}, {"micPreset", micPreset}}},
            {"discord", QJsonObject{{"details", discordDetails}, {"state", discordState}}}};
}

Profile Profile::fromJson(const QJsonObject &o)
{
    Profile p;
    p.id = o["id"].toString();
    p.name = o["name"].toString();
    p.icon = o["icon"].toString(p.icon);
    p.color = o["color"].toString(p.color);
    p.shape = o["shape"].toInt();
    p.kill = o["smartKill"].toBool(true);
    for (const auto &k : o["keep"].toArray())
        p.keep.append(k.toString());
    for (const auto &i : o["launch"].toArray())
        p.launch.append(LaunchItem::fromJson(i.toObject()));
    p.sink = o["audio"].toObject()["output"].toString();
    p.micPreset = o["audio"].toObject()["micPreset"].toString();
    p.discordDetails = o["discord"].toObject()["details"].toString();
    p.discordState = o["discord"].toObject()["state"].toString();
    return p;
}

QString ProfileStore::makeId(const QString &)
{
    return QUuid::createUuid().toString(QUuid::Id128).left(10);
}

QList<Profile> ProfileStore::defaults()
{
    const auto make = [](const char *id, const char *name, const char *icon, const char *color, int shape) {
        Profile p;
        p.id = id;
        p.name = name;
        p.icon = icon;
        p.color = color;
        p.shape = shape;
        return p;
    };
    Profile code = make("coding", "Кодинг", "code", "#7d7bff", 0);
    code.keep = {"firefox", "chrome", "brave", "code", "qtcreator", "clion", "pycharm", "konsole", "dolphin", "org.telegram.desktop", "telegram-desktop", "discord"};
    code.micPreset = "discord";
    code.discordDetails = "Пишет код";
    Profile study = make("study", "Учёба", "graduation-cap", "#ffb84a", 1);
    study.keep = {"firefox", "chrome", "brave", "okular", "libreoffice", "dolphin", "konsole", "obsidian"};
    study.micPreset = "clean";
    Profile game = make("gaming", "Гейминг", "game-controller", "#ff4d8f", 2);
    game.keep = {"steam", "heroic", "lutris", "discord"};
    game.micPreset = "discord";
    return {code, study, game};
}

QList<Profile> ProfileStore::load()
{
    QList<Profile> out;
    for (const QString &f : QDir(m_dir).entryList({"*.json"}, QDir::Files, QDir::Name)) {
        Profile p = Profile::fromJson(paths::readJson(m_dir + "/" + f).object());
        if (p.id.isEmpty() || p.name.isEmpty())
            continue;  // broken by hand: the file stays, the program skips it
        out.append(p);
    }
    if (out.isEmpty()) {
        out = defaults();
        for (const Profile &p : std::as_const(out))
            save(p);
    }
    const QStringList order{"coding", "study", "gaming"};
    std::stable_sort(out.begin(), out.end(), [&order](const Profile &a, const Profile &b) {
        const auto at = [&order](const Profile &p) { const auto i = order.indexOf(p.id); return i < 0 ? order.size() : i; };
        return at(a) < at(b);
    });
    return out;
}

bool ProfileStore::save(const Profile &p, QString *error) const
{
    if (p.id.isEmpty() || p.id.contains('/')) {
        if (error)
            *error = tr_("У профиля нет имени файла");
        return false;
    }
    const bool ok = paths::writeJson(m_dir + "/" + p.id + ".json", QJsonDocument(p.toJson()));
    if (!ok && error)
        *error = tr_("Файл профиля не записался: %1", m_dir);
    return ok;
}

bool ProfileStore::remove(const QString &id) const
{
    return !id.isEmpty() && !id.contains('/') && QFile::remove(m_dir + "/" + id + ".json");
}
