#include "I18n.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

I18n &I18n::instance()
{
    static I18n self;
    return self;
}

void I18n::setLang(const QString &lang)
{
    if (lang == m_lang || !QStringList{"ru", "en", "uk"}.contains(lang))
        return;
    m_lang = lang;
    emit langChanged();
}

bool I18n::load(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    for (auto it = root.begin(); it != root.end(); ++it) {
        const QJsonArray pair = it.value().toArray();
        m_dict[it.key()] = {{"en", pair.at(0).toString()}, {"uk", pair.at(1).toString()}};
    }
    emit langChanged();
    return !m_dict.isEmpty();
}

QString I18n::text(const QString &ru, const QStringList &args) const
{
    QString out = ru;
    if (m_lang != "ru") {
        const QString found = m_dict.value(ru).value(m_lang);
        if (!found.isEmpty())
            out = found;
        else if (!ru.isEmpty() && !m_missing.contains(ru))
            m_missing.append(ru);
    }
    // One pass, so an argument that itself contains "%1" is left alone.
    if (args.isEmpty())
        return out;
    QString done;
    done.reserve(out.size() + 32);
    for (int i = 0; i < out.size(); ++i) {
        if (out[i] == '%' && i + 1 < out.size() && out[i + 1].isDigit()) {
            const int index = out[i + 1].digitValue() - 1;
            if (index >= 0 && index < args.size()) {
                done += args[index];
                ++i;
                continue;
            }
        }
        done += out[i];
    }
    return done;
}

QString plural(qint64 n, const char *one, const char *few, const char *many)
{
    const qint64 a = qAbs(n);
    const char *form = many;
    if (I18n::instance().lang() == "en")
        form = a == 1 ? one : many;
    else if (a % 10 == 1 && a % 100 != 11)
        form = one;
    else if (a % 10 >= 2 && a % 10 <= 4 && (a % 100 < 12 || a % 100 > 14))
        form = few;
    return tr_(form, n);
}
