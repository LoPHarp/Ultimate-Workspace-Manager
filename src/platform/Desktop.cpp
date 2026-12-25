#include "Desktop.h"

#include <QCursor>
#include <QClipboard>
#include <QFile>
#include <QGuiApplication>
#include <QMimeData>
#include <QPainter>
#include <QPixmap>
#include <QProcess>
#include <QScreen>
#include <QStandardPaths>
#include <QTemporaryDir>

#ifdef Q_OS_UNIX
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#endif

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

#ifdef UWM_X11
#include <X11/Xlib.h>
#include <X11/extensions/XTest.h>
#include <X11/keysym.h>
#undef None
#undef Bool
#endif

namespace {
#ifdef Q_OS_UNIX
constexpr const char *kKlipper = "org.kde.klipper";
QDBusInterface klipper()
{
    return QDBusInterface(kKlipper, "/klipper", "org.kde.klipper.klipper");
}
#endif

QString tool(const char *name)
{
    return QStandardPaths::findExecutable(QString::fromLatin1(name));
}
}

bool Desktop::wayland()
{
    return qEnvironmentVariableIsSet("WAYLAND_DISPLAY");
}

Desktop::Desktop(QObject *parent) : QObject(parent)
{
#ifdef Q_OS_UNIX
    // Under Wayland a window without focus cannot read the clipboard. Klipper, the KDE
    // clipboard service, can, and it tells about every change.
    auto bus = QDBusConnection::sessionBus();
    if (bus.interface() && bus.interface()->isServiceRegistered(kKlipper))
        m_klipper = bus.connect(kKlipper, "/klipper", "org.kde.klipper.klipper", "clipboardHistoryUpdated", this, SLOT(onKlipper()));
#endif
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, [this] {
        const QMimeData *m = QGuiApplication::clipboard()->mimeData();
        // Password managers mark secrets this way, they must not get into the history.
        if (!m || !m->hasText() || m->data("x-kde-passwordManagerHint") == "secret")
            return;
        announce(m->text());
    });
    m_last = clipboard();
}

void Desktop::onKlipper()
{
    announce(clipboard());
}

void Desktop::announce(const QString &text)
{
    if (text.isEmpty() || text == m_last)
        return;
    m_last = text;
    emit clipboardChanged(text);
}

QString Desktop::clipboard() const
{
#ifdef Q_OS_UNIX
    if (m_klipper) {
        const QDBusReply<QString> r = klipper().call("getClipboardContents");
        if (r.isValid())
            return r.value();
    }
#endif
    return QGuiApplication::clipboard()->text();
}

void Desktop::setClipboard(const QString &text)
{
    m_last = text;
#ifdef Q_OS_UNIX
    if (m_klipper)
        klipper().call(QDBus::NoBlock, "setClipboardContents", text);
#endif
    QGuiApplication::clipboard()->setText(text);
}

void Desktop::selectedText(std::function<void(QString)> done)
{
    if (wayland() && !tool("wl-paste").isEmpty()) {
        QProcess p;
        p.start("wl-paste", {"--primary", "--no-newline"});
        if (p.waitForFinished(600) && p.exitCode() == 0)
            if (const QString t = QString::fromUtf8(p.readAllStandardOutput()); !t.isEmpty()) {
                done(t);
                return;
            }
    } else if (QGuiApplication::clipboard()->supportsSelection()) {
        if (const QString t = QGuiApplication::clipboard()->text(QClipboard::Selection); !t.isEmpty()) {
            done(t);
            return;
        }
    }
    const QString before = clipboard();
    if (!sendKeys("ctrl+c")) {
        done(before);  // the best left: what the person copied last
        return;
    }
    QTimer::singleShot(180, this, [this, done] { done(clipboard()); });
}

QString Desktop::keysBackend()
{
#ifdef Q_OS_WIN
    return "sendinput";
#endif
#ifdef UWM_X11
    if (auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>()) {
        int a, b, c, d;
        if (x11->display() && XTestQueryExtension(x11->display(), &a, &b, &c, &d))
            return "xtest";
    }
#endif
    return tool("ydotool").isEmpty() ? "none" : "ydotool";
}

bool Desktop::sendKeys(const QString &combo)
{
    const QString backend = keysBackend();
    const QStringList parts = combo.toLower().split('+');
#ifdef Q_OS_WIN
    QList<INPUT> events;
    const auto add = [&events](WORD key, bool down) {
        INPUT i{};
        i.type = INPUT_KEYBOARD;
        i.ki.wVk = key;
        i.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
        events.append(i);
    };
    // The person may still hold the keys of the shortcut: release them first.
    for (const WORD held : {VK_LCONTROL, VK_RCONTROL, VK_LMENU, VK_RMENU, VK_LSHIFT, VK_RSHIFT, VK_LWIN, VK_RWIN})
        if (GetAsyncKeyState(held) & 0x8000)
            add(held, false);
    QList<WORD> codes;
    for (const QString &p : parts)
        codes.append(p == "ctrl" ? WORD(VK_CONTROL) : p == "shift" ? WORD(VK_SHIFT) : p == "alt" ? WORD(VK_MENU) : WORD(p[0].toUpper().unicode()));
    for (const WORD c : std::as_const(codes))
        add(c, true);
    for (auto it = codes.crbegin(); it != codes.crend(); ++it)
        add(*it, false);
    return SendInput(UINT(events.size()), events.data(), sizeof(INPUT)) == UINT(events.size());
#endif
#ifdef UWM_X11
    if (backend == "xtest") {
        Display *d = qGuiApp->nativeInterface<QNativeInterface::QX11Application>()->display();
        // The person may still hold the keys of the shortcut: release them first.
        for (KeySym s : {XK_Control_L, XK_Control_R, XK_Alt_L, XK_Alt_R, XK_Shift_L, XK_Shift_R, XK_Super_L, XK_Super_R})
            XTestFakeKeyEvent(d, XKeysymToKeycode(d, s), False, CurrentTime);
        QList<KeyCode> codes;
        for (const QString &p : parts)
            codes.append(XKeysymToKeycode(d, p == "ctrl" ? XK_Control_L : p == "shift" ? XK_Shift_L : p == "alt" ? XK_Alt_L : XStringToKeysym(p.toLatin1())));
        for (const KeyCode c : std::as_const(codes))
            XTestFakeKeyEvent(d, c, True, CurrentTime);
        for (auto it = codes.crbegin(); it != codes.crend(); ++it)
            XTestFakeKeyEvent(d, *it, False, CurrentTime);
        XFlush(d);
        return true;
    }
#endif
    if (backend == "ydotool") {
        static const QHash<QString, int> evdev{{"ctrl", 29}, {"shift", 42}, {"alt", 56}, {"c", 46}, {"v", 47}, {"a", 30}, {"x", 45}};
        QStringList args{"key"};
        for (const QString &p : parts)
            args << QString("%1:1").arg(evdev.value(p));
        for (auto it = parts.crbegin(); it != parts.crend(); ++it)
            args << QString("%1:0").arg(evdev.value(*it));
        return QProcess::execute("ydotool", args) == 0;
    }
    return false;
}

void Desktop::screenshot(std::function<void(QImage)> done)
{
    // Wayland hides the screen from programs; Spectacle of KDE is allowed to look.
    if (wayland() && !tool("spectacle").isEmpty()) {
        auto *dir = new QTemporaryDir;
        auto *p = new QProcess(this);
        const QString file = dir->filePath("shot.png");
        connect(p, &QProcess::finished, this, [p, dir, file, done] {
            const QImage image(file);
            p->deleteLater();
            delete dir;
            done(image);
        });
        p->start("spectacle", {"--fullscreen", "--background", "--nonotify", "--output", file});
        return;
    }
    if (wayland()) {
        done({});
        return;
    }
    QScreen *s = QGuiApplication::screenAt(QCursor::pos());
    if (!s)
        s = QGuiApplication::primaryScreen();
    done(s ? s->grabWindow(0).toImage() : QImage());
}
