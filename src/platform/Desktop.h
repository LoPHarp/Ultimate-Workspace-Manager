#pragma once

#include <QImage>
#include <QObject>
#include <QTimer>
#include <functional>

// The parts of the desktop a program cannot touch the same way everywhere:
// the clipboard in the background, the selected text, key presses, screenshots.
class Desktop : public QObject
{
    Q_OBJECT

public:
    explicit Desktop(QObject *parent = nullptr);

    static bool wayland();

    // klipper | qt
    QString clipboardBackend() const { return m_klipper ? QStringLiteral("klipper") : QStringLiteral("qt"); }
    QString clipboard() const;
    void setClipboard(const QString &text);

    // Text selected in any program. Tries the primary selection, then Ctrl+C.
    void selectedText(std::function<void(QString)> done);

    // xtest | ydotool | sendinput | none
    static QString keysBackend();
    static bool sendKeys(const QString &combo);  // "ctrl+v", "ctrl+c"

    // Picture of the whole screen; empty when the system refused.
    void screenshot(std::function<void(QImage)> done);

signals:
    void clipboardChanged(const QString &text);

private slots:
    void onKlipper();

private:
    void announce(const QString &text);
    bool m_klipper = false;
    QString m_last;
};
