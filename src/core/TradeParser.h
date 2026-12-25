#pragma once

#include <QList>
#include <QString>

// Trade chat ("WTS [Primed Continuity] 40p") and log lines after OCR.
namespace trade {

struct Offer
{
    QString time, nick, action, item, note;
    int price = 0;  // 0 = not given
    int count = 1;
};

struct LogLine
{
    QString time, level, text;
};

struct ItemStat
{
    QString item;
    int sells = 0, buys = 0;
    int minSell = 0, maxBuy = 0, median = 0;
};

// chat | log | text
QString guessKind(const QString &text);
QList<Offer> parseChat(const QString &text);
QList<LogLine> parseLog(const QString &text);
QList<ItemStat> stats(const QList<Offer> &offers);
// One line per offer, for the notepad
QString toNote(const QList<Offer> &offers);
QString toCsv(const QList<Offer> &offers);

}
