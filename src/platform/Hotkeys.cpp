#include "Hotkeys.h"

#include "I18n.h"

#include <QAbstractNativeEventFilter>
#include <QCoreApplication>
#include <QGuiApplication>

#ifdef Q_OS_UNIX
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMetaType>
#include <QDBusReply>
#endif

#ifdef UWM_X11
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <xcb/xcb.h>
#undef KeyPress
#undef None
#undef Bool
#undef Unsorted
#endif

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

#ifdef Q_OS_UNIX
// One shortcut of KGlobalAccel is a struct with an array of exactly four ints.
struct KdeKeys
{
    QList<int> keys;
};
Q_DECLARE_METATYPE(KdeKeys)

QDBusArgument &operator<<(QDBusArgument &a, const KdeKeys &k)
{
    a.beginStructure();
    a << k.keys;
    a.endStructure();
    return a;
}

const QDBusArgument &operator>>(const QDBusArgument &a, KdeKeys &k)
{
    a.beginStructure();
    a >> k.keys;
    a.endStructure();
    return a;
}

class KdeHotkeys final : public Hotkeys::Impl
{
public:
    explicit KdeHotkeys(Hotkeys *owner) : m_owner(owner)
    {
        qDBusRegisterMetaType<KdeKeys>();
        qDBusRegisterMetaType<QList<KdeKeys>>();
    }
    static bool present()
    {
        auto *bus = QDBusConnection::sessionBus().interface();
        return bus && (bus->isServiceRegistered("org.kde.kglobalaccel") || bus->startService("org.kde.kglobalaccel").isValid());
    }
    QString name() const override { return "kde"; }

    bool set(const QString &id, const QString &title, const QKeySequence &keys, QString *error) override
    {
        QDBusInterface kga("org.kde.kglobalaccel", "/kglobalaccel", "org.kde.KGlobalAccel");
        // component id, action id, component title, action title
        const QStringList action{"uwm", id, "Ultimate Workspace Manager", title};
        kga.call("doRegister", action);
        const int code = keys.isEmpty() ? 0 : keys[0].toCombined();
        constexpr uint kSetPresent = 2, kNoAutoloading = 4;
        QList<int> got;
        const QDBusMessage reply = kga.call("setShortcutKeys", action, QVariant::fromValue(QList<KdeKeys>{{{code, 0, 0, 0}}}), kSetPresent | kNoAutoloading);
        if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty()) {
            for (const KdeKeys &k : qdbus_cast<QList<KdeKeys>>(reply.arguments().first()))
                got += k.keys.value(0);
        } else {
            const QDBusReply<QList<int>> old = kga.call("setShortcut", action, QVariant::fromValue(QList<int>{code}), kSetPresent | kNoAutoloading);
            if (old.isValid())
                got = old.value();
        }
        if (!m_connected) {
            const QDBusReply<QDBusObjectPath> path = kga.call("getComponent", "uwm");
            if (path.isValid())
                m_connected = QDBusConnection::sessionBus().connect("org.kde.kglobalaccel", path.value().path(), "org.kde.kglobalaccel.Component", "globalShortcutPressed",
                                                                    m_owner, SLOT(onKde(QString, QString, qlonglong)));
        }
        m_actions.append(action);
        if (code && !got.contains(code)) {
            if (error)
                *error = tr_("Сочетание %1 уже занято другой программой", keys.toString(QKeySequence::NativeText));
            return false;
        }
        return m_connected;
    }
    void removeAll() override
    {
        QDBusInterface kga("org.kde.kglobalaccel", "/kglobalaccel", "org.kde.KGlobalAccel");
        for (const QStringList &a : std::as_const(m_actions))
            kga.call(QDBus::NoBlock, "setInactive", a);
        m_actions.clear();
    }

private:
    Hotkeys *m_owner;
    QList<QStringList> m_actions;
    bool m_connected = false;
};
#endif

#ifdef UWM_X11
class X11Hotkeys final : public Hotkeys::Impl, public QAbstractNativeEventFilter
{
public:
    explicit X11Hotkeys(Hotkeys *owner, Display *d) : m_owner(owner), m_display(d) { QCoreApplication::instance()->installNativeEventFilter(this); }
    ~X11Hotkeys() override { removeAll(); }
    QString name() const override { return "x11"; }

    bool set(const QString &id, const QString &, const QKeySequence &keys, QString *error) override
    {
        for (auto it = m_grabs.begin(); it != m_grabs.end();) {
            if (it->id == id) {
                grab(*it, false);
                it = m_grabs.erase(it);
            } else {
                ++it;
            }
        }
        if (keys.isEmpty())
            return true;
        const auto mods = keys[0].keyboardModifiers();
        const int key = keys[0].key();
        KeySym sym = NoSymbol;
        if (key == Qt::Key_Space)
            sym = XK_space;
        else if (key >= Qt::Key_F1 && key <= Qt::Key_F24)
            sym = XK_F1 + KeySym(key - Qt::Key_F1);
        else if (key >= Qt::Key_A && key <= Qt::Key_Z)
            sym = XK_a + KeySym(key - Qt::Key_A);
        else if (key > 0x20 && key < 0x7f)
            sym = KeySym(key);
        else if (key == Qt::Key_Print)
            sym = XK_Print;
        const Grab g{id, sym == NoSymbol ? KeyCode(0) : XKeysymToKeycode(m_display, sym),
                     (mods & Qt::ControlModifier ? ControlMask : 0u) | (mods & Qt::AltModifier ? Mod1Mask : 0u) | (mods & Qt::ShiftModifier ? ShiftMask : 0u)
                         | (mods & Qt::MetaModifier ? Mod4Mask : 0u)};
        s_failed = false;
        auto *old = XSetErrorHandler([](Display *, XErrorEvent *) { return s_failed = true, 0; });
        if (g.code)
            grab(g, true);
        XSync(m_display, False);
        XSetErrorHandler(old);
        if (!g.code || s_failed) {
            if (error)
                *error = tr_("Сочетание %1 уже занято другой программой", keys.toString(QKeySequence::NativeText));
            return false;
        }
        m_grabs.append(g);
        return true;
    }
    void removeAll() override
    {
        for (const Grab &g : std::as_const(m_grabs))
            grab(g, false);
        m_grabs.clear();
    }
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *) override
    {
        if (type != "xcb_generic_event_t")
            return false;
        const auto *e = static_cast<const xcb_generic_event_t *>(message);
        if ((e->response_type & ~0x80) != XCB_KEY_PRESS)
            return false;
        const auto *k = reinterpret_cast<const xcb_key_press_event_t *>(e);
        for (const Grab &g : std::as_const(m_grabs))
            if (g.code == k->detail && g.mods == (k->state & (ControlMask | Mod1Mask | ShiftMask | Mod4Mask))) {
                emit m_owner->pressed(g.id);
                return true;
            }
        return false;
    }

private:
    struct Grab
    {
        QString id;
        KeyCode code;
        unsigned mods;
    };
    void grab(const Grab &g, bool on)
    {
        // Caps Lock and Num Lock are modifiers as well.
        for (unsigned lock : {0u, unsigned(LockMask), unsigned(Mod2Mask), unsigned(LockMask | Mod2Mask)}) {
            if (on)
                XGrabKey(m_display, g.code, g.mods | lock, DefaultRootWindow(m_display), True, GrabModeAsync, GrabModeAsync);
            else
                XUngrabKey(m_display, g.code, g.mods | lock, DefaultRootWindow(m_display));
        }
    }
    static inline bool s_failed = false;
    Hotkeys *m_owner;
    Display *m_display;
    QList<Grab> m_grabs;
};
#endif

#ifdef Q_OS_WIN
class WinHotkeys final : public Hotkeys::Impl, public QAbstractNativeEventFilter
{
public:
    explicit WinHotkeys(Hotkeys *owner) : m_owner(owner) { qApp->installNativeEventFilter(this); }
    ~WinHotkeys() override { qApp->removeNativeEventFilter(this); }
    QString name() const override { return "windows"; }

    bool set(const QString &id, const QString &, const QKeySequence &keys, QString *error) override
    {
        for (auto it = m_ids.begin(); it != m_ids.end();) {
            if (it.value() == id) {
                UnregisterHotKey(nullptr, it.key());
                it = m_ids.erase(it);
            } else {
                ++it;
            }
        }
        if (keys.isEmpty())
            return true;
        const auto mods = keys[0].keyboardModifiers();
        const int key = keys[0].key();
        UINT vk = 0;
        if (key == Qt::Key_Space)
            vk = VK_SPACE;
        else if (key >= Qt::Key_F1 && key <= Qt::Key_F24)
            vk = VK_F1 + UINT(key - Qt::Key_F1);
        else if ((key >= Qt::Key_A && key <= Qt::Key_Z) || (key >= Qt::Key_0 && key <= Qt::Key_9))
            vk = UINT(key);  // the codes are the same
        else if (key == Qt::Key_Print)
            vk = VK_SNAPSHOT;
        else if (key > 0x20 && key < 0x7f)
            vk = UINT(VkKeyScanW(wchar_t(key)) & 0xff);
        const UINT flags = (mods & Qt::ControlModifier ? MOD_CONTROL : 0u) | (mods & Qt::AltModifier ? MOD_ALT : 0u) | (mods & Qt::ShiftModifier ? MOD_SHIFT : 0u)
            | (mods & Qt::MetaModifier ? MOD_WIN : 0u) | MOD_NOREPEAT;
        const int number = ++m_last;
        if (!vk || !RegisterHotKey(nullptr, number, flags, vk)) {
            if (error)
                *error = tr_("Сочетание %1 уже занято другой программой", keys.toString(QKeySequence::NativeText));
            return false;
        }
        m_ids[number] = id;
        return true;
    }
    void removeAll() override
    {
        for (auto it = m_ids.cbegin(); it != m_ids.cend(); ++it)
            UnregisterHotKey(nullptr, it.key());
        m_ids.clear();
    }
    bool nativeEventFilter(const QByteArray &, void *message, qintptr *) override
    {
        const auto *m = static_cast<const MSG *>(message);
        if (m->message != WM_HOTKEY || !m_ids.contains(int(m->wParam)))
            return false;
        emit m_owner->pressed(m_ids[int(m->wParam)]);
        return true;
    }

private:
    Hotkeys *m_owner;
    QHash<int, QString> m_ids;
    int m_last = 0;
};
#endif

Hotkeys::Hotkeys(QObject *parent) : QObject(parent)
{
#ifdef Q_OS_UNIX
    if (KdeHotkeys::present()) {
        m_impl = std::make_unique<KdeHotkeys>(this);
        return;
    }
#endif
#ifdef UWM_X11
    if (auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>(); x11 && x11->display())
        m_impl = std::make_unique<X11Hotkeys>(this, x11->display());
#endif
#ifdef Q_OS_WIN
    m_impl = std::make_unique<WinHotkeys>(this);
#endif
}

Hotkeys::~Hotkeys()
{
    if (m_impl)
        m_impl->removeAll();
}

QString Hotkeys::backend() const
{
    return m_impl ? m_impl->name() : QStringLiteral("none");
}

bool Hotkeys::set(const QString &id, const QString &title, const QKeySequence &keys, QString *error)
{
    if (!m_impl) {
        if (error)
            *error = tr_("Эта система не даёт программам свои горячие клавиши. Назначьте в её настройках команду «uwm --%1».", id);
        return false;
    }
    return m_impl->set(id, title, keys, error);
}

void Hotkeys::removeAll()
{
    if (m_impl)
        m_impl->removeAll();
}

void Hotkeys::onKde(const QString &component, const QString &action, qlonglong)
{
    if (component == "uwm")
        emit pressed(action);
}
