#include "Inspector.h"

#include "Calculator.h"
#include "I18n.h"

#include <QColor>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTimeZone>
#include <QUrl>
#include <QUrlQuery>
#include <QUuid>
#include <cmath>

using Re = QRegularExpression;

namespace {

QVariantMap row(const QString &k, const QString &v)
{
    return {{"k", k}, {"v", v}};
}

QVariantMap card(const QString &kind, const QString &icon, const QString &title, const QString &body, const QVariantList &rows = {},
                 const QString &code = {}, const QString &link = {})
{
    return {{"kind", kind}, {"icon", icon}, {"title", title}, {"body", body}, {"rows", rows}, {"code", code}, {"link", link}};
}

QByteArray fromBase64(QString s)
{
    s.replace('-', '+').replace('_', '/');
    while (s.size() % 4)
        s += '=';
    const auto r = QByteArray::fromBase64Encoding(s.toLatin1(), QByteArray::AbortOnBase64DecodingErrors);
    return r ? *r : QByteArray();
}

bool printable(const QByteArray &bytes)
{
    if (bytes.isEmpty())
        return false;
    const QString s = QString::fromUtf8(bytes);
    for (const QChar c : s)
        if (c == QChar(0xFFFD) || (c.unicode() < 32 && c != '\n' && c != '\t' && c != '\r'))
            return false;
    return true;
}

QString ago(const QDateTime &t, const QDateTime &now)
{
    const qint64 s = t.secsTo(now), a = qAbs(s);
    const QString span = a < 3600 ? plural(a / 60, "%1 минута", "%1 минуты", "%1 минут")
        : a < 172800              ? plural(a / 3600, "%1 час", "%1 часа", "%1 часов")
                                  : plural(a / 86400, "%1 день", "%1 дня", "%1 дней");
    return s >= 0 ? tr_("%1 назад", span) : tr_("через %1", span);
}

QString rwx(int octal)
{
    QString s;
    for (int shift : {6, 3, 0}) {
        const int d = (octal >> shift) & 7;
        s += d & 4 ? 'r' : '-';
        s += d & 2 ? 'w' : '-';
        s += d & 1 ? 'x' : '-';
    }
    return s;
}

const QHash<int, const char *> &httpCodes()
{
    static const QHash<int, const char *> h{
        {200, "OK: запрос выполнен"}, {201, "Created: создано"}, {204, "No Content: выполнено, тела ответа нет"},
        {301, "Moved Permanently: адрес сменился навсегда"}, {302, "Found: временный переход на другой адрес"},
        {304, "Not Modified: берите из кэша"}, {400, "Bad Request: сервер не понял запрос"},
        {401, "Unauthorized: нужен вход"}, {403, "Forbidden: вход есть, прав нет"}, {404, "Not Found: по адресу ничего нет"},
        {405, "Method Not Allowed: этот метод здесь запрещён"}, {409, "Conflict: данные изменились раньше вас"},
        {413, "Payload Too Large: слишком большой запрос"}, {418, "I'm a teapot: шутка из RFC 2324"},
        {422, "Unprocessable Entity: формат верный, данные нет"}, {429, "Too Many Requests: слишком часто, подождите"},
        {500, "Internal Server Error: ошибка внутри сервера"}, {502, "Bad Gateway: прокси получил плохой ответ"},
        {503, "Service Unavailable: сервер перегружен или на обслуживании"}, {504, "Gateway Timeout: прокси не дождался ответа"}};
    return h;
}

const QHash<int, const char *> &signalNames()
{
    static const QHash<int, const char *> h{{1, "SIGHUP: терминал закрыт"}, {2, "SIGINT: Ctrl+C"}, {3, "SIGQUIT: Ctrl+\\ с дампом"},
                                            {4, "SIGILL: неверная инструкция"}, {6, "SIGABRT: программа сама вызвала abort"},
                                            {7, "SIGBUS: ошибка шины памяти"}, {8, "SIGFPE: деление на ноль или похожее"},
                                            {9, "SIGKILL: убита принудительно, часто из-за нехватки памяти"},
                                            {11, "SIGSEGV: обращение к чужой памяти"}, {13, "SIGPIPE: читатель канала закрылся"},
                                            {15, "SIGTERM: вежливая просьба закрыться"}};
    return h;
}

QString cronField(const QString &f, const char *every, const char *at)
{
    if (f == "*")
        return {};
    if (f.startsWith("*/"))
        return tr_(every, f.mid(2));
    return tr_(at, f);
}

}

bool Inspector::loadReference(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    m_reference = QJsonDocument::fromJson(file.readAll()).array();
    return !m_reference.isEmpty();
}

QVariantList Inspector::reference(const QString &text) const
{
    // Longest match wins: "std::unordered_map" must not turn into "map".
    QList<std::pair<int, QVariantMap>> found;
    const QString hay = text.toLower();
    for (const auto &value : m_reference) {
        const QJsonObject o = value.toObject();
        int score = 0;
        for (const auto &nameValue : o["names"].toArray()) {
            const QString name = nameValue.toString().toLower();
            qsizetype at = -1;
            while ((at = hay.indexOf(name, at + 1)) >= 0) {
                const bool left = at == 0 || !(hay[at - 1].isLetterOrNumber() || hay[at - 1] == '_') || !name[0].isLetterOrNumber();
                const qsizetype end = at + name.size();
                const bool right = end >= hay.size() || !(hay[end].isLetterOrNumber() || hay[end] == '_') || !name.back().isLetterOrNumber();
                if (left && right)
                    score = std::max(score, int(name.size()) * 10 - int(std::min<qsizetype>(at, 9)));
            }
        }
        if (!score)
            continue;
        const QString lang = I18n::instance().lang();
        const auto said = [&](const char *key) { return o[key].isObject() ? o[key][lang].toString() : o[key].toString(); };
        QVariantList rows;
        for (const auto &r : {std::pair{"header", "Подключить"}, std::pair{"cost", "Сложность"}, std::pair{"since", "Появилось"}})
            if (const QString v = said(r.first); !v.isEmpty())
                rows.append(row(tr_(r.second), v));
        found.append({score, card("reference", "book-open", o["title"].toString(), o[lang].toString(), rows, said("code"),
                                  o["link"].toString())});
    }
    std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
    QVariantList out;
    for (const auto &f : std::as_const(found))
        if (out.size() < 4)
            out.append(f.second);
    return out;
}

QVariantList Inspector::inspect(const QString &text, const QDateTime &now) const
{
    QVariantList out;
    const QString t = text.trimmed();
    if (t.isEmpty())
        return out;

    // JWT
    static const Re jwt(R"(^eyJ[\w-]+\.[\w-]+\.[\w-]*$)");
    if (jwt.match(t).hasMatch()) {
        const QStringList parts = t.split('.');
        const auto head = QJsonDocument::fromJson(fromBase64(parts[0])).object();
        const auto body = QJsonDocument::fromJson(fromBase64(parts[1]));
        QVariantList rows{row(tr_("Подпись"), head["alg"].toString())};
        if (const auto exp = body.object()["exp"]; exp.isDouble()) {
            const QDateTime d = QDateTime::fromSecsSinceEpoch(qint64(exp.toDouble()), QTimeZone::UTC);
            rows.append(row(d < now ? tr_("Истёк") : tr_("Действует до"), d.toLocalTime().toString("dd.MM.yyyy HH:mm") + ", " + ago(d, now)));
        }
        out.append(card("jwt", "key", tr_("JWT-токен"), tr_("Содержимое видно всем, подпись не проверялась."), rows,
                        QString::fromUtf8(body.toJson()).trimmed()));
        return out;
    }

    // JSON
    if ((t.startsWith('{') || t.startsWith('[')) && t.size() > 2) {
        QJsonParseError err;
        const auto doc = QJsonDocument::fromJson(t.toUtf8(), &err);
        if (err.error == QJsonParseError::NoError) {
            const qsizetype n = doc.isArray() ? doc.array().size() : doc.object().size();
            out.append(card("json", "brackets-curly", tr_("JSON без ошибок"),
                            doc.isArray() ? plural(n, "%1 элемент", "%1 элемента", "%1 элементов") : plural(n, "%1 поле", "%1 поля", "%1 полей"), {},
                            QString::fromUtf8(doc.toJson()).trimmed()));
            return out;
        }
        if (t.contains('"') && t.contains(':')) {
            const QString before = QString::fromUtf8(t.toUtf8().left(err.offset));
            out.append(card("json", "warning", tr_("В JSON ошибка"),
                            tr_("Строка %1, символ %2: %3", before.count('\n') + 1, before.size() - before.lastIndexOf('\n'), err.errorString())));
        }
    }

    // Color
    static const Re hex(R"(^#?([0-9a-fA-F]{3}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$)");
    if (const auto m = hex.match(t); m.hasMatch() && (t.startsWith('#') || (m.captured(1).size() == 6 && t.contains(Re("[a-fA-F]"))))) {
        const QColor c("#" + m.captured(1));
        QVariantMap v = card("color", "drop", "#" + m.captured(1).toUpper(), tr_("Цвет"),
                             {row("RGB", QString("%1, %2, %3").arg(c.red()).arg(c.green()).arg(c.blue())),
                              row("HSL", QString("%1°, %2%, %3%").arg(std::max(0, c.hslHue())).arg(qRound(c.hslSaturationF() * 100)).arg(qRound(c.lightnessF() * 100)))});
        v["color"] = c.name();
        out.append(v);
    }

    // Unix time
    static const Re digits(R"(^\d{10}(\d{3})?$)");
    if (digits.match(t).hasMatch()) {
        const qint64 n = t.toLongLong();
        const QDateTime d = QDateTime::fromMSecsSinceEpoch(t.size() == 13 ? n : n * 1000, QTimeZone::UTC);
        out.append(card("time", "clock", d.toLocalTime().toString("dd.MM.yyyy HH:mm:ss"), tr_("Время Unix, %1", ago(d, now)),
                        {row("UTC", d.toString("yyyy-MM-dd HH:mm:ss")), row("ISO 8601", d.toString(Qt::ISODate))}));
    }

    // Hashes, UUID
    static const Re uuid(R"(^\{?[0-9a-f]{8}-[0-9a-f]{4}-([0-9a-f])[0-9a-f]{3}-[0-9a-f]{4}-[0-9a-f]{12}\}?$)", Re::CaseInsensitiveOption);
    if (const auto m = uuid.match(t); m.hasMatch()) {
        QVariantList rows{row(tr_("Версия"), m.captured(1))};
        if (m.captured(1) == "7") {
            const qint64 ms = t.mid(t.startsWith('{') ? 1 : 0, 13).remove('-').toLongLong(nullptr, 16);
            rows.append(row(tr_("Создан"), QDateTime::fromMSecsSinceEpoch(ms).toString("dd.MM.yyyy HH:mm:ss")));
        }
        out.append(card("uuid", "hash", "UUID", tr_("Уникальный идентификатор"), rows));
    }
    static const Re onlyHex(R"(^[0-9a-f]+$)", Re::CaseInsensitiveOption);
    if (onlyHex.match(t).hasMatch()) {
        const char *guess = t.size() == 32 ? "MD5" : t.size() == 40 ? "SHA-1 / git commit" : t.size() == 64 ? "SHA-256" : t.size() == 128 ? "SHA-512" : nullptr;
        if (guess)
            out.append(card("hash", "hash", guess, tr_("Похоже на хэш по длине: %1 бит", t.size() * 4)));
    }

    // Numbers in other bases
    static const Re based(R"(^(0x[0-9a-f]+|0b[01]+|0o[0-7]+|\d{1,9})$)", Re::CaseInsensitiveOption);
    if (based.match(t).hasMatch()) {
        bool ok = false;
        const qulonglong n = t.startsWith("0x", Qt::CaseInsensitive) ? t.mid(2).toULongLong(&ok, 16)
            : t.startsWith("0b", Qt::CaseInsensitive)                ? t.mid(2).toULongLong(&ok, 2)
            : t.startsWith("0o", Qt::CaseInsensitive)                ? t.mid(2).toULongLong(&ok, 8)
                                                                     : t.toULongLong(&ok);
        if (ok) {
            if (httpCodes().contains(int(n)) && t.size() == 3)
                out.append(card("http", "globe", QString("HTTP %1").arg(n), tr_(httpCodes()[int(n)])));
            if (t.size() == 3 && !t.contains('8') && !t.contains('9'))
                out.append(card("chmod", "lock-key", "chmod " + t + "  " + rwx(t.toInt(nullptr, 8)), tr_("Права: владелец, группа, остальные")));
            if (n > 128 && n < 160 && signalNames().contains(int(n - 128)))
                out.append(card("exit", "warning", tr_("Код выхода %1", n), tr_(signalNames()[int(n - 128)])));
            out.append(card("number", "calculator", QString::number(n), tr_("Число в других системах"),
                            {row("HEX", "0x" + QString::number(n, 16).toUpper()), row("BIN", "0b" + QString::number(n, 2)), row("OCT", "0o" + QString::number(n, 8))}));
        }
    }

    // cron
    static const Re cron(R"(^([\d*/,\-]+)\s+([\d*/,\-]+)\s+([\d*/,\-]+)\s+([\d*/,\-]+)\s+([\d*/,\-]+)(\s+\S.*)?$)");
    if (const auto m = cron.match(t); m.hasMatch() && t.contains('*')) {
        QStringList parts;
        const QString mi = m.captured(1), h = m.captured(2);
        static const Re num("^\\d+$");
        if (num.match(mi).hasMatch() && num.match(h).hasMatch())
            parts << tr_("в %1", h.rightJustified(2, '0') + ":" + mi.rightJustified(2, '0'));
        else
            parts << cronField(mi, "каждые %1 мин", "в %1-ю минуту") << cronField(h, "каждые %1 ч", "в часы: %1");
        parts << cronField(m.captured(3), "каждые %1 дн.", "числа: %1") << cronField(m.captured(4), "каждые %1 мес.", "месяцы: %1")
              << cronField(m.captured(5), "каждый %1-й день недели", "дни недели: %1 (1 = понедельник)");
        parts.removeAll(QString());
        out.append(card("cron", "clock", tr_("Расписание cron"), parts.isEmpty() ? tr_("каждую минуту") : parts.join(", ")));
    }

    // URL
    static const Re url(R"(^[a-z][a-z0-9+.-]*://\S+$)", Re::CaseInsensitiveOption);
    if (url.match(t).hasMatch()) {
        const QUrl u(t);
        QVariantList rows{row(tr_("Сервер"), u.host())};
        if (u.port() > 0)
            rows.append(row(tr_("Порт"), QString::number(u.port())));
        if (u.path().size() > 1)
            rows.append(row(tr_("Путь"), u.path()));
        QString clean = t;
        QUrlQuery q(u), keep;
        bool tracked = false;
        for (const auto &[k, v] : q.queryItems(QUrl::FullyDecoded)) {
            if (k.startsWith("utm_") || k == "fbclid" || k == "gclid" || k == "si" || k == "igshid") {
                tracked = true;
                continue;
            }
            keep.addQueryItem(k, v);
            rows.append(row(k, v));
        }
        if (tracked) {
            QUrl c = u;
            c.setQuery(keep.isEmpty() ? QString() : keep.query());
            clean = c.toString();
        }
        out.append(card("url", "link", tr_("Ссылка"), tracked ? tr_("Метки слежения убраны, чистый адрес ниже") : u.scheme().toUpper(), rows, tracked ? clean : QString()));
    } else if (static const Re pct("%[0-9A-Fa-f]{2}"); pct.match(t).hasMatch() && !t.contains(' ')) {
        out.append(card("url", "link", tr_("Закодированный текст (URL)"), {}, {}, QUrl::fromPercentEncoding(t.toUtf8())));
    }

    // Base64
    static const Re b64(R"(^[A-Za-z0-9+/_-]{8,}={0,2}$)");
    if (b64.match(t).hasMatch() && t.size() % 4 == 0 && !onlyHex.match(t).hasMatch()) {
        const QByteArray raw = fromBase64(t);
        if (printable(raw))
            out.append(card("base64", "lock-key-open", tr_("Текст в Base64"), {}, {}, QString::fromUtf8(raw)));
    }

    // CIDR
    static const Re cidr(R"(^(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})(?:/(\d{1,2}))?$)");
    if (const auto m = cidr.match(t); m.hasMatch()) {
        quint32 ip = 0;
        bool ok = true;
        for (int i = 1; i <= 4; ++i) {
            ok = ok && m.captured(i).toInt() < 256;
            ip = ip << 8 | quint32(m.captured(i).toInt());
        }
        const int bits = m.captured(5).isEmpty() ? 32 : m.captured(5).toInt();
        if (ok && bits <= 32) {
            const quint32 mask = bits ? ~quint32(0) << (32 - bits) : 0;
            const auto dot = [](quint32 a) { return QString("%1.%2.%3.%4").arg(a >> 24).arg(a >> 16 & 255).arg(a >> 8 & 255).arg(a & 255); };
            const bool local = (ip >> 24) == 10 || (ip >> 20) == 0xAC1 || (ip >> 16) == 0xC0A8 || (ip >> 24) == 127;
            QVariantList rows;
            if (bits < 32)
                rows = {row(tr_("Сеть"), dot(ip & mask)), row(tr_("Последний адрес"), dot((ip & mask) | ~mask)), row(tr_("Маска"), dot(mask)),
                        row(tr_("Адресов"), QString::number(qint64(1) << (32 - bits)))};
            out.append(card("ip", "network", t, local ? tr_("Адрес внутри локальной сети") : tr_("Публичный адрес"), rows));
        }
    }

    // One strange character
    if (t.toUcs4().size() == 1) {
        const uint u = t.toUcs4().first();
        out.append(card("char", "text-aa", t, tr_("Символ Юникода"),
                        {row("Unicode", "U+" + QString::number(u, 16).toUpper().rightJustified(4, '0')), row("UTF-8", QString::fromLatin1(t.toUtf8().toHex(' ')).toUpper()),
                         row("HTML", "&#" + QString::number(u) + ";")}));
    }

    out += reference(t);

    if (out.isEmpty()) {
        const qsizetype words = t.split(Re("\\s+"), Qt::SkipEmptyParts).size();
        out.append(card("text", "text-aa", plural(words, "%1 слово", "%1 слова", "%1 слов"),
                        tr_("В справочнике такого нет. Можно спросить скрипт или локальную модель."),
                        {row(tr_("Символов"), QString::number(t.size())), row(tr_("Строк"), QString::number(t.count('\n') + 1))}));
    }
    return out;
}
