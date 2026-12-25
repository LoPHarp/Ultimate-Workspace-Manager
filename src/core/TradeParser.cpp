#include "TradeParser.h"

#include "I18n.h"

#include <QHash>
#include <QMap>
#include <QRegularExpression>

namespace trade {

using Re = QRegularExpression;

namespace {

const Re &timeRe()
{
    static const Re re(R"(^\s*[\[(]?(\d{1,2}[:.]\d{2}(?:[:.]\d{2})?)[\])]?\s*)");
    return re;
}

// Tesseract mixes up look-alikes inside prices: "4Op", "l5p", "5S p".
int price(QString raw)
{
    raw.replace(QChar('O'), '0').replace('o', '0').replace('l', '1').replace('I', '1').replace('S', '5').remove(' ').remove('.').remove(',');
    bool ok = false;
    const int v = raw.toInt(&ok);
    return ok ? v : 0;
}

}

QString guessKind(const QString &text)
{
    int offers = 0, logs = 0, lines = 0;
    static const Re deal(R"(\b(?:W[T7][SB5T8]|H\s*>|selling|buying|продам|куплю|обмен)\b)", Re::CaseInsensitiveOption);
    static const Re level(R"(\b(?:ERROR|WARN(?:ING)?|INFO|DEBUG|FATAL|TRACE|CRITICAL|Err|Dbg)\b)");
    for (const QString &l : text.split('\n', Qt::SkipEmptyParts)) {
        ++lines;
        offers += deal.match(l).hasMatch();
        logs += level.match(l).hasMatch();
    }
    if (offers && offers >= logs)
        return "chat";
    return logs && logs * 3 >= lines ? "log" : "text";
}

QList<Offer> parseChat(const QString &text)
{
    // A message that did not fit goes on in the next screen line without time and nick.
    QStringList messages;
    static const Re nickRe(R"(^([\w.\-]{3,24})\s*[:;]\s*)");
    for (const QString &raw : text.split('\n', Qt::SkipEmptyParts)) {
        const QString l = raw.trimmed();
        if (l.isEmpty())
            continue;
        const bool fresh = timeRe().match(l).hasMatch() || nickRe.match(l).hasMatch();
        if (fresh || messages.isEmpty())
            messages.append(l);
        else
            messages.last() += " " + l;
    }

    QList<Offer> out;
    static const Re deal(R"((?<![\w])(W[T7][SB5T8]|selling|buying|продам|куплю|обмен)(?![\w]))", Re::CaseInsensitiveOption);
    static const Re itemRe(R"((?:(\d+)\s*[xх]\s*)?[\[({]\s*([^\])}]{2,60}?)\s*[\])}1](?:\s*[xх]\s*(\d+))?([^\[({]*))");
    static const Re priceRe(R"((?:^|[^\w])([\dOolIS][\dOolIS.,]*)\s*(?:p|pl|plat|platinum|п|пл|:platinum:)(?![\w]))", Re::CaseInsensitiveOption);
    static const Re rankRe(R"(\b(?:r|rank\s*)(\d{1,2})\b|(maxed))", Re::CaseInsensitiveOption);
    for (const QString &message : std::as_const(messages)) {
        QString rest = message;
        Offer base;
        if (const auto m = timeRe().match(rest); m.hasMatch()) {
            base.time = m.captured(1).replace('.', ':');
            rest = rest.mid(m.capturedEnd());
        }
        // Names have no spaces: where Tesseract sees one, there was an underscore.
        static const Re looseRe(R"(^(?!W[T7][SBT]\b)([\w.\-]+(?: [\w.\-]+){0,2})\s*[:;]\s*)");
        if (const auto m = (base.time.isEmpty() ? nickRe : looseRe).match(rest); m.hasMatch() && m.capturedLength(1) <= 24) {
            static const Re gap("_? _?");
            base.nick = m.captured(1).replace(gap, "_");
            rest = rest.mid(m.capturedEnd());
        }
        QList<std::pair<QString, QString>> parts;
        auto it = deal.globalMatch(rest);
        qsizetype from = -1;
        QString act;
        while (it.hasNext()) {
            const auto m = it.next();
            if (from >= 0)
                parts.append({act, rest.mid(from, m.capturedStart() - from)});
            const QString w = m.captured(1).toUpper();
            act = w.startsWith("SELL") || w == "ПРОДАМ" || w.endsWith('S') || w.endsWith('5') ? "WTS"
                : w.startsWith("BUY") || w == "КУПЛЮ" || w.endsWith('B') || w.endsWith('8')   ? "WTB"
                                                                                              : "WTT";
            from = m.capturedEnd();
        }
        if (from >= 0)
            parts.append({act, rest.mid(from)});
        for (const auto &[action, body] : std::as_const(parts)) {
            Offer o = base;
            o.action = action;
            auto items = itemRe.globalMatch(body);
            bool any = false;
            while (items.hasNext()) {
                const auto m = items.next();
                any = true;
                o.item = m.captured(2).simplified();
                o.count = std::max(1, (m.captured(1).isEmpty() ? m.captured(3) : m.captured(1)).toInt());
                o.price = 0;
                o.note.clear();
                if (const auto p = priceRe.match(m.captured(4)); p.hasMatch())
                    o.price = price(p.captured(1));
                if (const auto r = rankRe.match(m.captured(4)); r.hasMatch())
                    o.note = r.captured(1).isEmpty() ? "max" : "r" + r.captured(1);
                out.append(o);
            }
            if (!any) {
                // No brackets: "WTB primed flow 60p"
                QString item = body;
                if (const auto p = priceRe.match(body); p.hasMatch()) {
                    o.price = price(p.captured(1));
                    item = body.left(p.capturedStart());
                }
                o.item = item.simplified();
                if (o.item.size() >= 3 && o.item.size() < 60)
                    out.append(o);
            }
        }
    }
    return out;
}

QList<LogLine> parseLog(const QString &text)
{
    QList<LogLine> out;
    static const Re re(R"(^\s*\[?((?:\d{4}-\d{2}-\d{2}[ T])?\d{1,2}:\d{2}(?::\d{2})?(?:[.,]\d+)?|\d+\.\d{3})?\]?\s*(?:.{0,24}?)\b(ERROR|WARN(?:ING)?|INFO|DEBUG|FATAL|TRACE|CRITICAL|Error|Warning|Info)\b\]?:?\s*(.*)$)");
    for (const QString &raw : text.split('\n', Qt::SkipEmptyParts)) {
        if (const auto m = re.match(raw); m.hasMatch()) {
            QString level = m.captured(2).toUpper();
            if (level == "WARNING")
                level = "WARN";
            if (level == "FATAL" || level == "CRITICAL")
                level = "ERROR";
            out.append({m.captured(1), level, m.captured(3).trimmed()});
        } else if (!out.isEmpty()) {
            out.last().text += "\n" + raw.trimmed();
        }
    }
    return out;
}

QList<ItemStat> stats(const QList<Offer> &offers)
{
    QMap<QString, ItemStat> map;
    QHash<QString, QList<int>> prices;
    for (const Offer &o : offers) {
        const QString key = o.item.toLower();
        ItemStat &s = map[key];
        if (s.item.isEmpty())
            s.item = o.item;
        if (o.action == "WTS") {
            ++s.sells;
            if (o.price && (!s.minSell || o.price < s.minSell))
                s.minSell = o.price;
        } else if (o.action == "WTB") {
            ++s.buys;
            s.maxBuy = std::max(s.maxBuy, o.price);
        }
        if (o.price)
            prices[key].append(o.price);
    }
    QList<ItemStat> out;
    for (auto it = map.begin(); it != map.end(); ++it) {
        QList<int> p = prices.value(it.key());
        std::sort(p.begin(), p.end());
        if (!p.isEmpty())
            it->median = p.size() % 2 ? p[p.size() / 2] : (p[p.size() / 2 - 1] + p[p.size() / 2]) / 2;
        out.append(*it);
    }
    std::stable_sort(out.begin(), out.end(), [](const ItemStat &a, const ItemStat &b) { return a.sells + a.buys > b.sells + b.buys; });
    return out;
}

QString toNote(const QList<Offer> &offers)
{
    QString out;
    for (const Offer &o : offers) {
        out += o.action + "  " + o.item;
        if (o.price > 0)
            out += "  " + QString::number(o.price) + "p";
        const QString who = QStringList{o.nick, o.time}.filter(QRegularExpression(".")).join(", ");
        out += (who.isEmpty() ? QString() : "  (" + who + ")") + "\n";
    }
    return out.trimmed();
}

QString toCsv(const QList<Offer> &offers)
{
    const auto q = [](QString v) { return "\"" + v.replace('"', "\"\"") + "\""; };
    QString s = "time,nick,action,item,count,price,note\n";
    for (const Offer &o : offers)
        s += QStringList{q(o.time), q(o.nick), o.action, q(o.item), QString::number(o.count), o.price ? QString::number(o.price) : QString(), q(o.note)}.join(',') + "\n";
    return s;
}

}
