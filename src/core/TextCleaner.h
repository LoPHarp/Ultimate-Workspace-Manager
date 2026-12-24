#pragma once

#include <QString>
#include <QStringList>

namespace textcleaner {

struct Options
{
    bool joinLines = false;    // glue lines broken by a PDF, keep real paragraphs
    bool spaces = true;        // double spaces, trailing spaces, more than one empty line
    bool invisible = true;     // zero-width, soft hyphen, non-breaking space
    bool plainQuotes = false;  // “ ” « » ‘ ’ — into " ' -
    bool dropPrompts = false;  // "$ ", ">>> ", "12 | " at the start of a line
    bool oneLine = false;      // everything into a single line
};

// auto | pdf | terminal | light
Options preset(const QString &name);

// Guesses which preset the text needs: broken PDF paragraphs, shell session, plain text.
QString guess(const QString &text);

QString clean(const QString &text, const Options &options);
QString merge(const QStringList &items, const QString &separator);

}
