#include "TextCleaner.h"

#include <QRegularExpression>

namespace textcleaner {

using Re = QRegularExpression;

Options preset(const QString &name)
{
    Options o;
    if (name == "pdf")
        o.joinLines = true;
    else if (name == "terminal")
        o.plainQuotes = o.dropPrompts = true;
    return o;
}

static bool isListItem(const QString &line)
{
    static const Re re(R"(^\s*(?:[-*•–]|\d+[.)])\s+)");
    return re.match(line).hasMatch();
}

static bool endsSentence(const QString &line)
{
    static const Re re(R"([.!?:;…]["»”)]*$)");
    return re.match(line.trimmed()).hasMatch();
}

QString guess(const QString &text)
{
    const QStringList lines = text.split('\n');
    static const Re prompt(R"(^\s*(?:\$|>>>|#|PS [^>]*>|\w+@[\w-]+:[^$#]*[$#])\s+\S)");
    static const Re code(R"([{};]\s*$|^\s*(?:def|class|if|for|return|import|#include)\b)");
    int prompts = 0, codeLines = 0, broken = 0, filled = 0;
    for (int i = 0; i < lines.size(); ++i) {
        const QString &line = lines[i];
        if (line.trimmed().isEmpty())
            continue;
        ++filled;
        prompts += prompt.match(line).hasMatch();
        codeLines += code.match(line).hasMatch();
        if (i + 1 < lines.size() && line.trimmed().size() > 20 && !endsSentence(line) && !lines[i + 1].trimmed().isEmpty()
            && !isListItem(lines[i + 1]))
            ++broken;
    }
    if (prompts && prompts * 2 >= filled)
        return "terminal";
    if (codeLines * 3 >= filled)
        return "light";
    return broken >= 2 || (filled <= 3 && broken == 1) ? "pdf" : "light";
}

QString clean(const QString &text, const Options &o)
{
    QString t = text;
    t.replace("\r\n", "\n").replace('\r', '\n').replace(QChar(0x2028), '\n').replace(QChar(0x2029), '\n');
    if (o.invisible) {
        static const Re zero(QStringLiteral("[\u200B\u200C\u200E\u200F\u2060\uFEFF]"));
        t.remove(zero);
        // A soft hyphen at a line break is a PDF hyphenation, elsewhere it is noise.
        t.replace(QStringLiteral("\u00AD\n"), "").remove(QChar(0x00AD));
        static const Re wide(QStringLiteral("[\u00A0\u2000-\u200A\u202F\u3000]"));
        t.replace(wide, " ");
    }
    if (o.plainQuotes) {
        static const Re dq(QStringLiteral("[“”„«»]")), sq(QStringLiteral("[‘’‚]"));
        t.replace(dq, "\"").replace(sq, "'");
        // A dash glued to a word is an option that a word processor "improved".
        static const Re opt(QStringLiteral("(^|\\s)[—–](?=[A-Za-z])"));
        t.replace(opt, "\\1--");
        static const Re dash(QStringLiteral("[—–]"));
        t.replace(dash, "-");
    }
    if (o.dropPrompts) {
        static const Re prompt(R"(^[ \t]*(?:\$|>>>|\.\.\.|PS [^>\n]*>|\w+@[\w-]+:[^$#\n]*[$#])[ \t]+)", Re::MultilineOption);
        t.remove(prompt);
        static const Re numbers(R"(^[ \t]*\d+[ \t]*[|│:][ \t]?)", Re::MultilineOption);
        t.remove(numbers);
    }
    if (o.joinLines) {
        static const Re hyphen(R"((\p{Ll})[-‐]\n[ \t]*(\p{Ll}))");
        t.replace(hyphen, "\\1\\2");
        QStringList out;
        bool glue = false;
        for (const QString &raw : t.split('\n')) {
            const QString line = raw.trimmed();
            if (line.isEmpty()) {
                out.append(QString());
                glue = false;
            } else if (glue && !isListItem(line)) {
                out.last() += " " + line;
            } else {
                out.append(line);
                glue = true;
            }
        }
        t = out.join('\n');
    }
    if (o.oneLine) {
        static const Re any(R"(\s*\n\s*)");
        t = t.trimmed().replace(any, " ");
    }
    if (o.spaces) {
        static const Re trailing(R"([ \t]+$)", Re::MultilineOption);
        t.remove(trailing);
        // Indentation is code: only runs inside a line are collapsed.
        static const Re runs(R"((?<=\S)[ \t]{2,}(?=\S))");
        t.replace(runs, " ");
        static const Re empty(R"(\n{3,})");
        t.replace(empty, "\n\n");
        while (t.startsWith('\n'))
            t.remove(0, 1);
        while (t.endsWith('\n') || t.endsWith(' '))
            t.chop(1);
    }
    return t;
}

QString merge(const QStringList &items, const QString &separator)
{
    return items.join(separator);
}

}
