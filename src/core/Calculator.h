#pragma once

#include <QDate>
#include <QHash>
#include <QString>

struct CalcResult
{
    bool ok = false;
    QString text;    // what replaces the selection
    QString detail;  // "курс НБУ 45.13 на 23.12.2026"
    QString kind;    // number | money | unit | date | base
    QString error;
};

// Works on the text a person selects: "1920*1080", "150 usd in uah",
// "15% от 2400", "0xff в dec", "25.12.2026 + 90 дней".
class Calculator
{
public:
    // How many hryvnias one unit of the currency costs.
    void setRates(const QHash<QString, double> &uahPerUnit, const QDate &date, const QString &source);
    bool hasRates() const { return !m_rates.isEmpty(); }

    CalcResult eval(const QString &input, const QDate &today = QDate::currentDate()) const;

    // y for n values of x between from and to; nan where the function has no value.
    static QList<double> curve(const QString &expression, double from, double to, int n, QString *error = nullptr);

    static QString currencyCode(const QString &word);
    static QString formatNumber(double value);

private:
    bool money(const QString &in, CalcResult &r) const;
    static bool units(const QString &in, CalcResult &r);
    static bool bases(const QString &in, CalcResult &r);
    static bool dates(const QString &in, const QDate &today, CalcResult &r);
    static bool percents(const QString &in, CalcResult &r);

    QHash<QString, double> m_rates;
    QDate m_date;
    QString m_source;
};
