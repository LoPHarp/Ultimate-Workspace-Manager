#include "Updates.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace updates {

using Re = QRegularExpression;

QList<Manager> all()
{
    return {
        {"apt", "APT", "apt", {"apt", "list", "--upgradable"}, {"apt-get", "update"}, {"apt-get", "-y", "upgrade"}, true, {0}},
        {"dnf", "DNF", "dnf", {"dnf", "-q", "check-update"}, {}, {"dnf", "-y", "upgrade"}, true, {0, 100}},
        {"pacman", "Pacman", "pacman", {"pacman", "-Qu"}, {}, {"pacman", "-Syu", "--noconfirm"}, true, {0, 1}},
        {"zypper", "Zypper", "zypper", {"zypper", "-q", "list-updates"}, {}, {"zypper", "-n", "update"}, true, {0}},
        {"flatpak", "Flatpak", "flatpak", {"flatpak", "remote-ls", "--updates", "--columns=application,version,origin"}, {}, {"flatpak", "update", "-y"}, false, {0}},
        {"snap", "Snap", "snap", {"snap", "refresh", "--list"}, {}, {"snap", "refresh"}, true, {0}},
        {"npm", "npm -g", "npm", {"npm", "outdated", "-g", "--json"}, {}, {"npm", "update", "-g"}, false, {0, 1}},
        {"pipx", "pipx", "pipx", {"pipx", "list", "--short"}, {}, {"pipx", "upgrade-all"}, false, {0}},
        {"winget", "winget", "winget", {"winget", "upgrade", "--include-unknown"}, {}, {"winget", "upgrade", "--all", "--accept-source-agreements", "--accept-package-agreements"}, false, {0}},
    };
}

QList<Package> parse(const QString &id, const QString &output)
{
    QList<Package> out;
    const QStringList lines = output.split('\n', Qt::SkipEmptyParts);
    if (id == "apt") {
        static const Re re(R"(^([^/\s]+)/(\S+)\s+(\S+)\s+\S+\s+\[[^:\]]*:\s*([^\]]+)\])");
        for (const QString &l : lines)
            if (const auto m = re.match(l); m.hasMatch())
                out.append({m.captured(1), m.captured(4), m.captured(3), m.captured(2).section(',', 0, 0)});
    } else if (id == "dnf") {
        static const Re re(R"(^(\S+)\.(\w+)\s+(\S+)\s+(\S+)\s*$)");
        for (const QString &l : lines) {
            if (l.startsWith("Obsoleting"))
                break;
            if (const auto m = re.match(l); m.hasMatch())
                out.append({m.captured(1), {}, m.captured(3), m.captured(4)});
        }
    } else if (id == "pacman") {
        static const Re re(R"(^(\S+)\s+(\S+)\s+->\s+(\S+))");
        for (const QString &l : lines)
            if (const auto m = re.match(l); m.hasMatch())
                out.append({m.captured(1), m.captured(2), m.captured(3), "pacman"});
    } else if (id == "zypper") {
        for (const QString &l : lines) {
            const QStringList c = l.split('|');
            if (c.size() >= 6 && c[0].trimmed() == "v")
                out.append({c[2].trimmed(), c[3].trimmed(), c[4].trimmed(), c[1].trimmed()});
        }
    } else if (id == "flatpak") {
        for (const QString &l : lines) {
            const QStringList c = l.split('\t');
            if (!c[0].trimmed().isEmpty() && c[0].contains('.'))
                out.append({c[0].trimmed(), {}, c.value(1).trimmed(), c.value(2).trimmed()});
        }
    } else if (id == "snap") {
        for (qsizetype i = 1; i < lines.size(); ++i) {
            const QStringList c = lines[i].split(Re("\\s+"), Qt::SkipEmptyParts);
            if (c.size() >= 4)
                out.append({c[0], {}, c[1], c[3]});
        }
    } else if (id == "npm") {
        const QJsonObject root = QJsonDocument::fromJson(output.toUtf8()).object();
        for (auto it = root.begin(); it != root.end(); ++it) {
            const QJsonObject o = it.value().toObject();
            out.append({it.key(), o["current"].toString(), o["latest"].toString(), "npm"});
        }
    } else if (id == "winget") {
        // Fixed-width table: column starts come from the header, whatever the language.
        qsizetype rule = -1;
        for (qsizetype i = 0; i < lines.size() && rule < 0; ++i)
            if (lines[i].startsWith("-----"))
                rule = i;
        if (rule > 0) {
            QList<qsizetype> starts;
            const QString &head = lines[rule - 1];
            for (qsizetype i = 0; i < head.size(); ++i)
                if (!head[i].isSpace() && (i == 0 || (head[i - 1].isSpace())))
                    starts.append(i);
            for (qsizetype i = rule + 1; i < lines.size() && starts.size() >= 4; ++i) {
                const QString &l = lines[i];
                const auto col = [&](int n) { return l.mid(starts[n], n + 1 < starts.size() ? starts[n + 1] - starts[n] : -1).trimmed(); };
                if (l.size() > starts[3] && !col(3).isEmpty() && !col(1).contains(' '))
                    out.append({col(0), col(2), col(3), starts.size() > 4 ? col(4) : "winget"});
            }
        }
    }
    return out;
}

}
