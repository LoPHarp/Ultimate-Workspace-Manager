#include "Calculator.h"

#include "I18n.h"

#include <QRegularExpression>
#include <cmath>
#include <numbers>
#include <optional>

namespace {

using Re = QRegularExpression;
constexpr auto kNoCase = QRegularExpression::CaseInsensitiveOption;

struct ParseError
{
    QString what;
};

// Recursive descent. Precedence, low to high: | xor & shift, + -, * / %, unary, ^, !
class Parser
{
public:
    explicit Parser(const QString &text, std::optional<double> x = {}) : s(text), m_x(x) {}

    double run()
    {
        const double v = bitOr();
        skip();
        if (i < s.size())
            throw ParseError{tr_("Не понимаю «%1»", s.mid(i, 12))};
        return v;
    }

    int operations() const { return ops; }

private:
    void skip()
    {
        while (i < s.size() && s[i].isSpace())
            ++i;
    }
    bool eat(const char *token)
    {
        skip();
        const QLatin1StringView t(token);
        if (QStringView(s).mid(i, t.size()).compare(t, Qt::CaseInsensitive) != 0)
            return false;
        i += t.size();
        ++ops;
        return true;
    }
    static qint64 whole(double v)
    {
        if (v != std::floor(v) || std::abs(v) > 9e15)
            throw ParseError{tr_("Побитовые операции работают только с целыми числами")};
        return qint64(v);
    }
    double bitOr()
    {
        double v = bitXor();
        while (eat("|"))
            v = double(whole(v) | whole(bitXor()));
        return v;
    }
    double bitXor()
    {
        double v = bitAnd();
        while (eat("xor"))
            v = double(whole(v) ^ whole(bitAnd()));
        return v;
    }
    double bitAnd()
    {
        double v = shift();
        while (eat("&"))
            v = double(whole(v) & whole(shift()));
        return v;
    }
    double shift()
    {
        double v = sum();
        for (;;) {
            if (eat("<<"))
                v = v * std::pow(2.0, sum());
            else if (eat(">>"))
                v = std::floor(v / std::pow(2.0, sum()));
            else
                return v;
        }
    }
    double sum()
    {
        double v = product();
        for (;;) {
            if (eat("+"))
                v += product();
            else if (eat("-") || eatMinus())
                v -= product();
            else
                return v;
        }
    }
    bool eatMinus()
    {
        skip();
        if (i < s.size() && (s[i] == QChar(0x2212) || s[i] == QChar(0x2013))) {
            ++i;
            ++ops;
            return true;
        }
        return false;
    }
    double product()
    {
        double v = unary();
        for (;;) {
            skip();
            if (i < s.size() && (s[i] == QChar(0xD7) || s[i] == QChar(0xB7))) {
                ++i;
                ++ops;
                v *= unary();
            } else if (QStringView(s).mid(i, 2) != u"**" && eat("*")) {
                v *= unary();
            } else if (eat("/") || (i < s.size() && s[i] == QChar(0xF7) && ++i && ++ops)) {
                const double d = unary();
                if (d == 0)
                    throw ParseError{tr_("На ноль делить нельзя")};
                v /= d;
            } else if (eat("%")) {
                const double d = unary();
                if (d == 0)
                    throw ParseError{tr_("На ноль делить нельзя")};
                v = std::fmod(v, d);
            } else {
                return v;
            }
        }
    }
    double unary()
    {
        skip();
        if (i < s.size() && s[i] == '-') {
            ++i;
            return -unary();
        }
        if (i < s.size() && s[i] == '+') {
            ++i;
            return unary();
        }
        if (i < s.size() && s[i] == '~') {
            ++i;
            ++ops;
            return double(~whole(unary()));
        }
        return power();
    }
    double power()
    {
        const double base = postfix();
        if (eat("^") || eat("**"))
            return std::pow(base, unary());
        return base;
    }
    double postfix()
    {
        double v = atom();
        while (eat("!")) {
            if (v < 0 || v != std::floor(v) || v > 170)
                throw ParseError{tr_("Факториал считается для целых от 0 до 170")};
            v = std::round(std::tgamma(v + 1));
        }
        return v;
    }
    double atom()
    {
        skip();
        if (i >= s.size())
            throw ParseError{tr_("Выражение обрывается")};
        if (eat("(")) {
            const double v = bitOr();
            if (!eat(")"))
                throw ParseError{tr_("Не закрыта скобка")};
            return v;
        }
        if (s[i].isDigit() || s[i] == '.')
            return number();
        if (s[i].isLetter() || s[i] == QChar(0x221A))
            return word();
        throw ParseError{tr_("Не понимаю «%1»", s.mid(i, 12))};
    }
    double number()
    {
        if (s[i] == '0' && i + 1 < s.size()) {
            const QChar k = s[i + 1].toLower();
            const int base = k == 'x' ? 16 : k == 'b' ? 2 : k == 'o' ? 8 : 0;
            if (base) {
                qsizetype j = i + 2;
                while (j < s.size() && (s[j].isLetterOrNumber() || s[j] == '_' || s[j] == '\''))
                    ++j;
                bool ok = false;
                QString digits = s.mid(i + 2, j - i - 2);
                digits.remove('_').remove('\'');
                const qulonglong v = digits.toULongLong(&ok, base);
                if (!ok)
                    throw ParseError{tr_("Не понимаю «%1»", s.mid(i, j - i))};
                i = j;
                ++ops;
                return double(v);
            }
        }
        static const Re re(R"(\G\d+(?:\.\d+)?(?:[eE][+-]?\d+)?|\G\.\d+)");
        const auto m = re.match(s, i);
        if (!m.hasMatch())
            throw ParseError{tr_("Не понимаю «%1»", s.mid(i, 12))};
        i = m.capturedEnd();
        double v = m.captured().toDouble();
        // 10k, 2.5M: only when the letter stands alone
        if (i < s.size() && (i + 1 == s.size() || !s[i + 1].isLetterOrNumber())) {
            if (s[i] == 'k' || s[i] == QChar(0x043A)) {
                v *= 1e3;
                ++i;
                ++ops;
            } else if (s[i] == 'M' || s[i] == QChar(0x041C)) {
                v *= 1e6;
                ++i;
                ++ops;
            }
        }
        return v;
    }
    double word()
    {
        if (s[i] == QChar(0x221A)) {
            ++i;
            ++ops;
            return std::sqrt(postfix());
        }
        qsizetype j = i;
        while (j < s.size() && s[j].isLetterOrNumber())
            ++j;
        const QString name = s.mid(i, j - i).toLower();
        const qsizetype at = i;
        i = j;
        ++ops;
        if (name == "pi" || name == "пи")
            return std::numbers::pi;
        if (name == "e")
            return std::numbers::e;
        if (m_x && (name == "x" || name == "х"))
            return *m_x;
        if (!eat("("))
            throw ParseError{tr_("Не понимаю «%1»", s.mid(at, 16))};
        QList<double> a{bitOr()};
        while (eat(","))
            a.append(bitOr());
        if (!eat(")"))
            throw ParseError{tr_("Не закрыта скобка")};
        if (name == "sqrt") return std::sqrt(a[0]);
        if (name == "cbrt") return std::cbrt(a[0]);
        if (name == "sin") return std::sin(a[0]);
        if (name == "cos") return std::cos(a[0]);
        if (name == "tan") return std::tan(a[0]);
        if (name == "asin") return std::asin(a[0]);
        if (name == "acos") return std::acos(a[0]);
        if (name == "atan") return std::atan(a[0]);
        if (name == "ln") return std::log(a[0]);
        if (name == "log" || name == "log10") return std::log10(a[0]);
        if (name == "log2") return std::log2(a[0]);
        if (name == "exp") return std::exp(a[0]);
        if (name == "abs") return std::abs(a[0]);
        if (name == "round") return std::round(a[0]);
        if (name == "floor") return std::floor(a[0]);
        if (name == "ceil") return std::ceil(a[0]);
        if (name == "rad") return a[0] * std::numbers::pi / 180;
        if (name == "deg") return a[0] * 180 / std::numbers::pi;
        if (name == "min") return *std::min_element(a.begin(), a.end());
        if (name == "max") return *std::max_element(a.begin(), a.end());
        throw ParseError{tr_("Нет функции «%1»", name)};
    }

    QString s;
    std::optional<double> m_x;
    qsizetype i = 0;
    int ops = 0;
};

// "1 234,56", "1,234.56", "1.234,56" -> 1234.56. A lone comma is decimal unless it splits thousands.
QString normalizeNumbers(QString t)
{
    t.replace(QChar(0x00A0), ' ').replace(QChar(0x202F), ' ').replace(QChar(0x2009), ' ');
    static const Re spaces(R"((?<![\d.,])(\d{1,3})((?: \d{3})+)(?!\d))");
    for (auto m = spaces.match(t); m.hasMatch(); m = spaces.match(t))
        t.replace(m.capturedStart(), m.capturedLength(), m.captured().remove(' '));
    static const Re both1(R"((\d{1,3}(?:,\d{3})+)\.(\d+))");
    for (auto m = both1.match(t); m.hasMatch(); m = both1.match(t))
        t.replace(m.capturedStart(), m.capturedLength(), m.captured(1).remove(',') + "." + m.captured(2));
    static const Re both2(R"((\d{1,3}(?:\.\d{3})+),(\d+))");
    for (auto m = both2.match(t); m.hasMatch(); m = both2.match(t))
        t.replace(m.capturedStart(), m.capturedLength(), m.captured(1).remove('.') + "." + m.captured(2));
    static const Re many(R"((?<![\d.])(\d{1,3}(?:,\d{3}){2,})(?!\d))");
    for (auto m = many.match(t); m.hasMatch(); m = many.match(t))
        t.replace(m.capturedStart(), m.capturedLength(), m.captured().remove(','));
    static const Re decimal(R"((\d),(\d))");
    static const Re call(R"([a-z]+\([^)]*,)", kNoCase);
    if (!call.match(t).hasMatch())
        t.replace(decimal, "\\1.\\2");
    return t;
}

std::optional<double> tryNumber(const QString &text)
{
    try {
        return Parser(normalizeNumbers(text)).run();
    } catch (const ParseError &) {
        return std::nullopt;
    }
}

struct Unit
{
    const char *group;
    const char *symbol;
    double factor;  // to the base unit of the group
    const char *names;
};

const Unit kUnits[] = {
    {"len", "mm", 0.001, "mm мм millimeter millimeters миллиметр миллиметров"},
    {"len", "cm", 0.01, "cm см centimeter centimeters сантиметр сантиметров сантиметрів"},
    {"len", "m", 1, "m м meter meters метр метра метров метры метри метрів"},
    {"len", "km", 1000, "km км kilometer kilometers километр километров километры кілометр кілометрів кілометри"},
    {"len", "in", 0.0254, "in inch inches дюйм дюйма дюймов дюймы \""},
    {"len", "ft", 0.3048, "ft foot feet фут фута футов футы фути футів"},
    {"len", "yd", 0.9144, "yd yard yards ярд ярдов"},
    {"len", "mi", 1609.344, "mi mile miles миля мили миль милі"},
    {"mass", "g", 0.001, "g г gram grams грамм грамма граммов грам грамів грами"},
    {"mass", "kg", 1, "kg кг kilogram kilograms килограмм килограмма килограммов кілограм кілограмів кілограми"},
    {"mass", "t", 1000, "t т ton tons tonne tonnes тонна тонны тонн"},
    {"mass", "lb", 0.45359237, "lb lbs pound pounds фунт фунта фунтов фунты фунти фунтів"},
    {"mass", "oz", 0.028349523125, "oz ounce ounces унция унции унций"},
    {"vol", "ml", 0.001, "ml мл milliliter milliliters"},
    {"vol", "l", 1, "l л liter liters litre litres литр литра литров литры літр літра літрів літри"},
    {"vol", "gal", 3.785411784, "gal gallon gallons галлон галлона галлонов"},
    {"area", "m²", 1, "m2 м2 m² м² sqm"},
    {"area", "km²", 1e6, "km2 км2 km² км²"},
    {"area", "ft²", 0.09290304, "ft2 ft² sqft"},
    {"area", "ha", 1e4, "ha га hectare hectares гектар гектара гектаров"},
    {"area", "ac", 4046.8564224, "acre acres акр акра акров"},
    {"speed", "km/h", 1 / 3.6, "km/h kmh kph км/ч"},
    {"speed", "m/s", 1, "m/s м/с"},
    {"speed", "mph", 0.44704, "mph миль/ч"},
    {"speed", "kn", 0.514444, "kn knot knots узел узлов"},
    {"data", "bit", 0.125, "bit bits бит бита"},
    {"data", "B", 1, "b byte bytes байт байта б"},
    {"data", "KB", 1e3, "kb кб"},
    {"data", "MB", 1e6, "mb мб"},
    {"data", "GB", 1e9, "gb гб"},
    {"data", "TB", 1e12, "tb тб"},
    {"data", "KiB", 1024, "kib киб"},
    {"data", "MiB", 1048576, "mib миб"},
    {"data", "GiB", 1073741824, "gib гиб"},
    {"data", "TiB", 1099511627776, "tib тиб"},
    {"time", "ms", 0.001, "ms мс"},
    {"time", "s", 1, "s sec second seconds с сек секунда секунды секунд секунди"},
    {"time", "min", 60, "min minute minutes мин минута минуты минут хв хвилина хвилини хвилин"},
    {"time", "h", 3600, "h hr hour hours ч час часа часов часы год година години годин"},
    {"time", "d", 86400, "d day days д день дня дней дни дні днів"},
    {"time", "wk", 604800, "week weeks неделя недели недель тиждень тижні тижнів"},
    {"energy", "J", 1, "j дж"},
    {"energy", "kWh", 3.6e6, "kwh квтч квт·ч"},
    {"energy", "kcal", 4184, "kcal ккал"},
    {"power", "W", 1, "w вт watt watts ватт"},
    {"power", "kW", 1000, "kw квт"},
    {"power", "hp", 735.49875, "hp лс л.с."},
    {"press", "Pa", 1, "pa па"},
    {"press", "bar", 1e5, "bar бар"},
    {"press", "psi", 6894.757293168, "psi"},
    {"press", "atm", 101325, "atm атм"},
    {"angle", "°", 1, "deg degree degrees градус градуса градусов °"},
    {"angle", "rad", 57.29577951308232, "rad radian radians радиан радиана"},
};

const Unit *findUnit(const QString &word)
{
    const QString w = word.trimmed().toLower();
    for (const Unit &u : kUnits)
        if (QString::fromUtf8(u.names).split(' ').contains(w))
            return &u;
    return nullptr;
}

const char *kInto = R"((?:\s+(?:in|to|into|в|во|на|у|до)\s+|\s*(?:->|=>|→|=)\s*))";

}

QString Calculator::formatNumber(double value)
{
    if (std::isnan(value) || std::isinf(value))
        return {};
    if (value == 0)
        return "0";
    if (std::abs(value) >= 1e15 || std::abs(value) < 1e-6)
        return QString::number(value, 'g', 10);
    if (value == std::floor(value))
        return QString::number(value, 'f', 0);
    const int digits = std::abs(value) >= 1000 ? 4 : 8;
    QString s = QString::number(value, 'f', digits);
    while (s.endsWith('0'))
        s.chop(1);
    if (s.endsWith('.'))
        s.chop(1);
    return s;
}

void Calculator::setRates(const QHash<QString, double> &uahPerUnit, const QDate &date, const QString &source)
{
    m_rates = uahPerUnit;
    if (!m_rates.isEmpty())
        m_rates["UAH"] = 1.0;
    m_date = date;
    m_source = source;
}

QList<double> Calculator::curve(const QString &expression, double from, double to, int n, QString *error)
{
    static const Re left(R"(^\s*(?:y|f\s*\(\s*x\s*\))\s*=)", kNoCase);
    const QString text = normalizeNumbers(QString(expression).remove(left));
    QList<double> out;
    out.reserve(n);
    QString problem;
    bool any = false;
    for (int i = 0; i < n; ++i) {
        double y = std::nan("");
        try {
            y = Parser(text, from + (to - from) * i / (n - 1)).run();
            any = true;
        } catch (const ParseError &e) {
            problem = e.what;  // a division by zero in one point is a gap, not a mistake
            if (i == 8 && !any)
                break;
        }
        out.append(std::isfinite(y) ? y : std::nan(""));
    }
    if (error)
        *error = any ? QString() : problem;
    return any ? out : QList<double>();
}

QString Calculator::currencyCode(const QString &word)
{
    static const QHash<QString, QString> names = [] {
        QHash<QString, QString> h;
        const auto put = [&h](const char *code, const char *words) {
            for (const QString &w : QString::fromUtf8(words).split(' '))
                h[w] = code;
        };
        put("USD", "usd $ доллар доллара долларов доллары доллару долар долара доларів долари бакс баксов бакса dollar dollars");
        put("EUR", "eur € евро євро euro euros");
        put("UAH", "uah ₴ грн гривна гривны гривен гривнах гривни гривень гривня гривні hryvnia");
        put("PLN", "pln zł злотый злотых злотые злотий злотих zloty");
        put("GBP", "gbp £ фунтов-стерлингов pounds-sterling");
        put("CZK", "czk kč крон крона кроны");
        put("CHF", "chf франк франка франков");
        put("JPY", "jpy ¥ иена иены иен йена");
        put("CNY", "cny юань юаня юаней");
        put("TRY", "try ₺ лира лиры лир");
        put("CAD", "cad");
        put("SEK", "sek");
        put("RON", "ron лей леев");
        put("GEL", "gel ₾ лари");
        put("KZT", "kzt ₸ тенге");
        put("BTC", "btc биткоин биткоина биткоинов");
        return h;
    }();
    return names.value(word.trimmed().toLower());
}

bool Calculator::money(const QString &in, CalcResult &r) const
{
    static const Re re(QStringLiteral(R"(^(?:([$€£₴¥])\s*)?(.+?)\s*([$€£₴¥]|[\p{L}]{2,}|zł)?%1([\p{L}$€£₴¥]+)$)").arg(kInto), kNoCase);
    const auto m = re.match(in);
    if (!m.hasMatch())
        return false;
    const QString from = currencyCode(m.captured(1).isEmpty() ? m.captured(3) : m.captured(1));
    const QString to = currencyCode(m.captured(4));
    if (from.isEmpty() || to.isEmpty())
        return false;
    QString digits = m.captured(2);
    // "$1,500" is American writing, there the comma always splits thousands.
    static const Re thousands(R"(,(?=\d{3}(?!\d)))");
    if (!m.captured(1).isEmpty())
        digits.remove(thousands);
    const auto amount = tryNumber(digits);
    if (!amount)
        return false;
    r.kind = "money";
    if (m_rates.isEmpty()) {
        r.error = tr_("Курсов валют ещё нет. Они скачиваются раз в день, когда есть интернет.");
        return true;
    }
    if (!m_rates.contains(from) || !m_rates.contains(to)) {
        r.error = tr_("Нет курса для %1", m_rates.contains(from) ? to : from);
        return true;
    }
    const double value = *amount * m_rates[from] / m_rates[to];
    r.ok = true;
    r.text = QString::number(value, 'f', to == "BTC" ? 6 : 2) + " " + to;
    r.detail = tr_("1 %1 = %2 %3, %4, %5", from, formatNumber(std::round(m_rates[from] / m_rates[to] * 1e4) / 1e4), to, m_source,
                   m_date.toString("dd.MM.yyyy"));
    return true;
}

bool Calculator::units(const QString &in, CalcResult &r)
{
    static const Re temp(QStringLiteral(R"(^(-?[\d.,]+)\s*°?\s*([cfkсф])%1°?\s*([cfkсф])$)").arg(kInto), kNoCase);
    if (const auto t = temp.match(in); t.hasMatch()) {
        const auto code = [](const QString &s) {
            const QChar c = s.toLower()[0];
            return c == QChar(0x0441) ? 'c' : c == QChar(0x0444) ? 'f' : c.toLatin1();
        };
        const auto v = tryNumber(t.captured(1));
        if (v) {
            const char a = code(t.captured(2)), b = code(t.captured(3));
            const double c = a == 'c' ? *v : a == 'f' ? (*v - 32) * 5 / 9 : *v - 273.15;
            const double out = b == 'c' ? c : b == 'f' ? c * 9 / 5 + 32 : c + 273.15;
            r.ok = true;
            r.kind = "unit";
            r.text = formatNumber(std::round(out * 100) / 100) + (b == 'k' ? " K" : b == 'c' ? " °C" : " °F");
            return true;
        }
    }
    static const Re split(QStringLiteral(R"(^(.+?)%1(\S+)$)").arg(kInto), kNoCase);
    const auto m = split.match(in);
    if (!m.hasMatch())
        return false;
    const Unit *to = findUnit(m.captured(2));
    if (!to)
        return false;
    // "3h 25m", "5 ft 11 in", "120 km/h"
    static const Re part(R"(\G\s*([\d.,]+(?:\s*[*/+]\s*[\d.]+)*)\s*([^\s\d.,*+]+))");
    const QString left = m.captured(1).trimmed();
    qsizetype pos = 0;
    double total = 0;
    while (pos < left.size()) {
        const auto p = part.match(left, pos);
        if (!p.hasMatch())
            return false;
        const Unit *u = findUnit(p.captured(2));
        if (u && qstrcmp(to->group, "time") == 0 && p.captured(2).toLower() == "m")
            u = findUnit("min");
        const auto v = tryNumber(p.captured(1));
        if (!u || !v || qstrcmp(u->group, to->group) != 0)
            return false;
        total += *v * u->factor;
        pos = p.capturedEnd();
    }
    const double out = total / to->factor;
    r.ok = true;
    r.kind = "unit";
    r.text = formatNumber(std::abs(out) >= 100 ? std::round(out * 100) / 100 : std::round(out * 1e4) / 1e4) + " " + QString::fromUtf8(to->symbol);
    return true;
}

bool Calculator::bases(const QString &in, CalcResult &r)
{
    static const Re re(QStringLiteral(R"(^(.+?)%1(hex|dec|bin|oct|шестнадцатеричную|десятичную|двоичную)$)").arg(kInto), kNoCase);
    const auto m = re.match(in);
    if (!m.hasMatch())
        return false;
    const auto v = tryNumber(m.captured(1));
    if (!v || *v < 0 || *v != std::floor(*v))
        return false;
    const QString to = m.captured(2).toLower();
    const auto n = qulonglong(*v);
    r.ok = true;
    r.kind = "base";
    if (to == "hex" || to.startsWith("шест"))
        r.text = "0x" + QString::number(n, 16).toUpper();
    else if (to == "bin" || to.startsWith("дво"))
        r.text = "0b" + QString::number(n, 2);
    else if (to == "oct")
        r.text = "0o" + QString::number(n, 8);
    else
        r.text = QString::number(n);
    return true;
}

bool Calculator::dates(const QString &in, const QDate &today, CalcResult &r)
{
    const auto parse = [&today](const QString &s) -> QDate {
        const QString t = s.trimmed().toLower();
        if (t == "today" || t == "сегодня" || t == "сьогодні")
            return today;
        if (t == "tomorrow" || t == "завтра")
            return today.addDays(1);
        for (const char *f : {"dd.MM.yyyy", "d.M.yyyy", "yyyy-MM-dd", "dd/MM/yyyy"})
            if (const QDate d = QDate::fromString(t, f); d.isValid())
                return d;
        return {};
    };
    static const Re until(R"(^(?:days (?:until|to)|дней до|днів до|сколько дней до)\s+(.+)$)", kNoCase);
    if (const auto m = until.match(in); m.hasMatch()) {
        const QDate d = parse(m.captured(1));
        if (!d.isValid())
            return false;
        r.ok = true;
        r.kind = "date";
        r.text = QString::number(today.daysTo(d));
        r.detail = tr_("от %1 до %2", today.toString("dd.MM.yyyy"), d.toString("dd.MM.yyyy"));
        return true;
    }
    static const Re shift(R"(^(\S+)\s*([+\-−])\s*(\d+)\s*(\p{L}+)$)", kNoCase);
    if (const auto m = shift.match(in); m.hasMatch()) {
        const QDate d = parse(m.captured(1));
        if (!d.isValid())
            return false;
        const int n = m.captured(3).toInt() * (m.captured(2) == "+" ? 1 : -1);
        const QString u = m.captured(4).toLower();
        QDate out;
        if (u.startsWith("d") || u.startsWith("д"))
            out = d.addDays(n);
        else if (u.startsWith("w") || u.startsWith("нед") || u.startsWith("тиж"))
            out = d.addDays(7 * n);
        else if (u.startsWith("mo") || u.startsWith("мес") || u.startsWith("міс"))
            out = d.addMonths(n);
        else if (u.startsWith("y") || u.startsWith("г") || u.startsWith("л") || u.startsWith("р"))
            out = d.addYears(n);
        if (!out.isValid())
            return false;
        r.ok = true;
        r.kind = "date";
        r.text = out.toString("dd.MM.yyyy");
        return true;
    }
    static const Re diff(R"(^(\d\S+|\p{L}+)\s*[-−–]\s*(\d\S+|\p{L}+)$)");
    if (const auto m = diff.match(in); m.hasMatch()) {
        const QDate a = parse(m.captured(1)), b = parse(m.captured(2));
        if (!a.isValid() || !b.isValid())
            return false;
        r.ok = true;
        r.kind = "date";
        r.text = plural(qAbs(b.daysTo(a)), "%1 день", "%1 дня", "%1 дней");
        return true;
    }
    return false;
}

bool Calculator::percents(const QString &in, CalcResult &r)
{
    static const Re of(R"(^(.+?)\s*%\s*(?:of|от|від|з)\s+(.+)$)", kNoCase);
    if (const auto m = of.match(in); m.hasMatch()) {
        const auto p = tryNumber(m.captured(1)), v = tryNumber(m.captured(2));
        if (!p || !v)
            return false;
        r.ok = true;
        r.text = formatNumber(*v * *p / 100);
        return true;
    }
    static const Re change(R"(^(.+?)\s*([+\-−])\s*([\d.,]+)\s*%$)");
    if (const auto m = change.match(in); m.hasMatch()) {
        const auto v = tryNumber(m.captured(1)), p = tryNumber(m.captured(3));
        if (!p || !v)
            return false;
        r.ok = true;
        r.text = formatNumber(m.captured(2) == "+" ? *v * (1 + *p / 100) : *v * (1 - *p / 100));
        return true;
    }
    return false;
}

CalcResult Calculator::eval(const QString &input, const QDate &today) const
{
    CalcResult r;
    QString in = input.trimmed();
    while (in.endsWith('=') || in.endsWith('?'))
        in = in.left(in.size() - 1).trimmed();
    if (in.isEmpty() || in.size() > 400) {
        r.error = in.isEmpty() ? tr_("Пусто: сначала выделите выражение") : tr_("Слишком длинный текст для расчёта");
        return r;
    }
    if (bases(in, r) || dates(in, today, r) || percents(in, r) || money(in, r) || units(in, r)) {
        if (r.kind.isEmpty())
            r.kind = "number";
        return r;
    }
    try {
        const double v = Parser(normalizeNumbers(in)).run();
        r.text = formatNumber(v);
        r.ok = !r.text.isEmpty();
        r.kind = "number";
        if (!r.ok)
            r.error = tr_("Результат не определён");
    } catch (const ParseError &e) {
        r.error = e.what;
    }
    return r;
}
