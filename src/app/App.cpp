#include "App.h"

#include "Paths.h"

#include <QApplication>
#include <QClipboard>
#include <QCryptographicHash>
#include <QCursor>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QJsonObject>
#include <QKeySequence>
#include <QLocalSocket>
#include <QPainter>
#include <QQuickWindow>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>

#ifdef UWM_X11
#include <QGuiApplication>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#undef Bool
#undef None
#undef Status
#endif

static QString serverName()
{
    // A portable copy with its own data folder is a separate program.
    return "uwm-" + QString::fromLatin1(QCryptographicHash::hash(paths::data().toUtf8(), QCryptographicHash::Sha1).toHex().left(12));
}

App::App(QObject *parent) : QObject(parent)
{
    QFile icons(":/data/icons.json");
    if (icons.open(QIODevice::ReadOnly)) {
        const QJsonObject o = QJsonDocument::fromJson(icons.readAll()).object();
        for (auto it = o.begin(); it != o.end(); ++it)
            m_glyphs[it.key()] = QString(QChar(ushort(it->toInt())));
    }

    m_audio = new AudioModule(this);
    m_discord = new DiscordModule(this);
    m_profiles = new ProfilesModule(m_audio, m_discord, this);
    m_combiner = new CombinerModule(&m_desktop, this);
    m_clipboard = new ClipboardModule(&m_desktop, this);
    m_scratch = new ScratchModule(this);
    m_hud = new HudModule(&m_desktop, this);
    m_downloads = new DownloadsModule(this);
    m_ocr = new OcrModule(&m_desktop, m_scratch, this);
    m_calc = new CalcModule(&m_desktop, &m_net, this);
    m_git = new GitModule(this);
    m_pocket = new PocketModule(this);
    m_diag = new DiagModule(this);
    m_sort = new SortModule(this);
    m_updates = new UpdatesModule(this);
    m_neural = new NeuralModule(&m_net, this);

    for (Module *m : findChildren<Module *>())
        connect(m, &Module::toast, this, &App::toast);
    connect(&m_keys, &Hotkeys::pressed, this, &App::run);
    connect(m_scratch, &ScratchModule::toggleRequested, this, &App::toggleScratch);
    connect(m_pocket, &PocketModule::toggleRequested, this, &App::togglePocket);
    connect(m_profiles, &ProfilesModule::profilesChanged, this, [this] {
        registerKeys();
        emit catalogueChanged();
    });
}

App::~App()
{
    m_scratch->flush();
    Settings::instance().flush();
}

bool App::forward(const QString &command)
{
    QLocalSocket s;
    s.connectToServer(serverName());
    if (!s.waitForConnected(300))
        return false;
    s.write(command.toUtf8() + "\n");
    s.waitForBytesWritten(500);
    s.disconnectFromServer();
    return true;
}

void App::listen()
{
    QLocalServer::removeServer(serverName());
    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    connect(&m_server, &QLocalServer::newConnection, this, [this] {
        QLocalSocket *s = m_server.nextPendingConnection();
        connect(s, &QLocalSocket::disconnected, s, &QObject::deleteLater);
        connect(s, &QLocalSocket::readyRead, this, [this, s] {
            while (s->canReadLine())
                run(QString::fromUtf8(s->readLine()).trimmed());
        });
    });
    m_server.listen(serverName());
}

void App::start()
{
    registerKeys();
    makeTray();
}

// ---------------------------------------------------------------- catalogue

QVariantList App::modules() const
{
    const auto m = [](const char *id, const char *icon, const QString &group, const QString &title, const QString &hint, QObject *module) {
        return QVariantMap{{"id", id}, {"icon", icon}, {"group", group}, {"title", title}, {"hint", hint}, {"module", QVariant::fromValue(module)}};
    };
    const QString work = tr_("Рабочее место"), text = tr_("Текст и код"), files = tr_("Файлы и проекты"), more = tr_("Система");
    return {
        m("profiles", "user-switch", work, tr_("Профили"), tr_("Закрыть лишнее, запустить нужное одной кнопкой"), m_profiles),
        m("audio", "headphones", work, tr_("Звук и микрофон"), tr_("Выходы, чистый микрофон, громкость программ"), m_audio),
        m("discord", "discord-logo", work, tr_("Discord-статус"), tr_("Любая игра или занятие в вашем профиле"), m_discord),
        m("scratch", "note-pencil", work, tr_("Блокнот поверх окон"), tr_("Записать мысль, не выходя из программы"), m_scratch),

        m("combiner", "stack", text, tr_("Сборщик кода"), tr_("Много файлов проекта одним текстом"), m_combiner),
        m("clipboard", "clipboard-text", text, tr_("Буфер обмена"), tr_("История, чистка и склейка скопированного"), m_clipboard),
        m("hud", "code", text, tr_("Подсказка по коду"), tr_("Выделите код и узнайте, что это"), m_hud),
        m("calc", "calculator", text, tr_("Мгновенный расчёт"), tr_("Валюты, единицы и формулы прямо в тексте"), m_calc),

        m("git", "git-branch", files, tr_("Страховка проектов"), tr_("Копии незакоммиченного кода по таймеру"), m_git),
        m("downloads", "download-simple", files, tr_("Загрузки"), tr_("Скачанное само ложится по папкам"), m_downloads),
        m("pocket", "tray-arrow-down", files, tr_("Карман для файлов"), tr_("Полка у края экрана"), m_pocket),
        m("sort", "sort-ascending", files, "CipherSort", tr_("Сортировка и шифрование списков"), m_sort),

        m("ocr", "scan", more, tr_("Текст с экрана"), tr_("Чат игры или лог станут таблицей"), m_ocr),
        m("updates", "arrows-clockwise", more, tr_("Обновления"), tr_("Все программы одной кнопкой"), m_updates),
        m("neural", "brain", more, tr_("Нейролаборатория"), tr_("Сеть учится у вас на глазах"), m_neural),
        m("diag", "cpu", more, tr_("Диагностика"), tr_("Железо, диски, сеть, библиотеки"), m_diag),
    };
}

QList<App::Action> App::actionList() const
{
    QList<Action> l{
        {"scratch", tr_("Блокнот поверх окон"), "note-pencil", "Ctrl+Alt+Space"},
        {"calc", tr_("Посчитать выделенное"), "calculator", "Ctrl+Alt+E"},
        {"hud", tr_("Объяснить выделенный код"), "code", "Ctrl+Alt+D"},
        {"ocr", tr_("Прочитать текст с экрана"), "scan", "Ctrl+Alt+S"},
        {"clean", tr_("Почистить буфер"), "broom", "Ctrl+Alt+V"},
        {"merge", tr_("Склеить три последних"), "stack-plus", "Ctrl+Alt+M"},
        {"pocket", tr_("Открыть карман"), "tray-arrow-down", "Ctrl+Alt+P"},
        {"output", tr_("Следующий выход звука"), "headphones", "Ctrl+Alt+O"},
        {"window", tr_("Показать или скрыть окно"), "browser", "Ctrl+Alt+U"},
    };
    int n = 0;
    for (const QVariant &p : m_profiles->profiles()) {
        const QVariantMap m = p.toMap();
        ++n;
        l.append({"profile:" + m["id"].toString(), tr_("Профиль «%1»", tr_(m["name"].toString().toUtf8())), m["icon"].toString(), n <= 9 ? QString("Ctrl+Alt+%1").arg(n) : QString()});
    }
    return l;
}

QVariantList App::actions() const
{
    QVariantList l;
    for (const Action &a : actionList())
        l.append(QVariantMap{{"id", a.id}, {"title", a.title}, {"icon", a.icon}, {"keys", setting("keys." + a.id, a.keys)}});
    l.append(QVariantMap{{"id", "gitall"}, {"title", tr_("Страховочная копия всех проектов")}, {"icon", "git-commit"}, {"keys", ""}});
    l.append(QVariantMap{{"id", "sortdownloads"}, {"title", tr_("Разложить загрузки")}, {"icon", "download-simple"}, {"keys", ""}});
    l.append(QVariantMap{{"id", "updatescheck"}, {"title", tr_("Проверить обновления")}, {"icon", "arrows-clockwise"}, {"keys", ""}});
    return l;
}

void App::run(const QString &action)
{
    if (action == "scratch")
        emit toggleScratch();
    else if (action == "note")
        emit showScratch();
    else if (action == "calc")
        m_calc->replaceSelection();
    else if (action == "hud")
        m_hud->trigger();
    else if (action == "ocr")
        m_ocr->trigger();
    else if (action == "clean")
        m_clipboard->cleanNow();
    else if (action == "merge")
        m_clipboard->mergeLast(3);
    else if (action == "pocket")
        emit togglePocket();
    else if (action == "output")
        m_audio->nextOutput();
    else if (action == "window")
        emit toggleWindow();
    else if (action == "show" || action.isEmpty())
        emit showWindow();
    else if (action == "gitall") {
        for (const QVariant &p : m_git->projects())
            m_git->snapshotNow(p.toMap()["path"].toString());
    } else if (action == "sortdownloads")
        m_downloads->sortNow();
    else if (action == "updatescheck")
        m_updates->check();
    else if (action.startsWith("profile:"))
        m_profiles->switchTo(action.mid(8));
    else if (action.startsWith("page:")) {
        emit showWindow();
        emit openPage(action.mid(5));
    } else if (action == "quit")
        quit();
}

// ---------------------------------------------------------------- shortcuts

void App::registerKeys()
{
    m_keyErrors.clear();
    m_keys.removeAll();
    for (const Action &a : actionList()) {
        const QString keys = setting("keys." + a.id, a.keys).toString();
        if (keys.isEmpty())
            continue;
        QString error;
        if (!m_keys.set(a.id, a.title, QKeySequence(keys), &error))
            m_keyErrors[a.id] = error;
    }
    emit hotkeysChanged();
}

QVariantList App::hotkeys() const
{
    QVariantList l;
    for (const Action &a : actionList()) {
        const QString keys = setting("keys." + a.id, a.keys).toString();
        l.append(QVariantMap{{"id", a.id}, {"title", a.title}, {"icon", a.icon}, {"keys", keys}, {"error", m_keyErrors.value(a.id)}, {"standard", keys == a.keys}});
    }
    return l;
}

void App::setHotkey(const QString &id, const QString &keys)
{
    for (const Action &a : actionList())
        if (a.id != id && !keys.isEmpty() && setting("keys." + a.id, a.keys).toString() == keys) {
            emit toast(tr_("Это сочетание уже занято: %1", a.title), 2);
            return;
        }
    remember("keys." + id, keys);
    registerKeys();
    emit catalogueChanged();
}

void App::resetHotkeys()
{
    for (const Action &a : actionList())
        remember("keys." + a.id, a.keys);
    registerKeys();
    emit catalogueChanged();
}

QString App::keyName(int key, int modifiers) const
{
    if (key == Qt::Key_Control || key == Qt::Key_Shift || key == Qt::Key_Alt || key == Qt::Key_Meta || key == Qt::Key_AltGr || !key)
        return {};
    return QKeySequence(QKeyCombination(Qt::KeyboardModifiers(modifiers) & ~Qt::KeypadModifier, Qt::Key(key))).toString();
}

// ---------------------------------------------------------------- tray and options

static QIcon trayIcon(const QColor &accent)
{
    QPixmap base(":/images/tray.png");
    QPainter p(&base);
    p.setCompositionMode(QPainter::CompositionMode_SourceIn);
    p.fillRect(base.rect(), accent.lighter(125));
    p.end();
    return QIcon(base);
}

void App::makeTray()
{
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return;
    m_tray = new QSystemTrayIcon(this);
    m_menu = new QMenu;
    const auto fill = [this] {
        m_tray->setIcon(trayIcon(QColor(m_profiles->active().value("color").toString())));
        m_tray->setToolTip("Ultimate Workspace Manager\n" + m_profiles->line());
        m_menu->clear();
        m_menu->addAction(tr_("Открыть окно"), this, &App::showWindow);
        m_menu->addSeparator();
        for (const QVariant &p : m_profiles->profiles()) {
            const QVariantMap m = p.toMap();
            QAction *a = m_menu->addAction(tr_(m["name"].toString().toUtf8()), this, [this, id = m["id"].toString()] { m_profiles->switchTo(id); });
            a->setCheckable(true);
            a->setChecked(m["id"] == m_profiles->current());
        }
        m_menu->addSeparator();
        m_menu->addAction(tr_("Блокнот поверх окон"), this, &App::toggleScratch);
        m_menu->addAction(tr_("Открыть карман"), this, &App::togglePocket);
        m_menu->addAction(tr_("Прочитать текст с экрана"), m_ocr, &OcrModule::trigger);
        m_menu->addSeparator();
        m_menu->addAction(tr_("Выйти"), this, &App::quit);
    };
    fill();
    connect(m_profiles, &ProfilesModule::currentChanged, this, fill);
    connect(this, &App::catalogueChanged, this, fill);
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::Trigger)
            emit toggleWindow();
    });
    m_tray->setContextMenu(m_menu);
    m_tray->show();
    emit optionsChanged();
}

void App::setLang(const QString &l)
{
    if (l == lang())
        return;
    I18n::instance().setLang(l);
    remember("ui.lang", l);
    emit langChanged();
    emit catalogueChanged();
    emit hotkeysChanged();
    for (Module *m : findChildren<Module *>())
        emit m->stateChanged();
}

static QString autostartFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/autostart/uwm.desktop";
}

#ifdef Q_OS_WIN
static QSettings autostartKey()
{
    return QSettings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
}
#endif

bool App::autostart() const
{
#ifdef Q_OS_WIN
    return autostartKey().contains("uwm");
#endif
    return QFile::exists(autostartFile());
}

void App::setAutostart(bool on)
{
#ifdef Q_OS_WIN
    if (on)
        autostartKey().setValue("uwm", "\"" + QDir::toNativeSeparators(QCoreApplication::applicationFilePath()) + "\" --hidden");
    else
        autostartKey().remove("uwm");
    emit optionsChanged();
    return;
#endif
    if (on) {
        QDir().mkpath(QFileInfo(autostartFile()).path());
        QFile f(autostartFile());
        // run.sh of the portable build sets the library path, so it goes first
        const QString exe = qEnvironmentVariable("UWM_LAUNCHER", QCoreApplication::applicationFilePath());
        if (f.open(QIODevice::WriteOnly))
            f.write(QString("[Desktop Entry]\nType=Application\nName=Ultimate Workspace Manager\nExec=\"%1\" --hidden\nIcon=uwm\nX-GNOME-Autostart-enabled=true\n").arg(exe).toUtf8());
    } else {
        QFile::remove(autostartFile());
    }
    emit optionsChanged();
}

void App::setMotion(bool on)
{
    remember("ui.motion", on);
    emit optionsChanged();
}

void App::setToTray(bool on)
{
    remember("ui.tray", on);
    emit optionsChanged();
}

void App::setSidebarOpen(bool on)
{
    remember("ui.sidebar", on);
    emit optionsChanged();
}

QString App::version() const
{
    return QCoreApplication::applicationVersion();
}

QString App::dataFolder() const
{
    return paths::pretty(paths::data());
}

void App::openPath(const QString &path) const
{
    QDesktopServices::openUrl(path.contains("://") ? QUrl(path) : QUrl::fromLocalFile(paths::expand(path)));
}

void App::copy(const QString &text)
{
    m_desktop.setClipboard(text);
    emit toast(tr_("Скопировано"), 1);
}

QString App::ago(const QString &iso) const
{
    const QDateTime t = QDateTime::fromString(iso, Qt::ISODate);
    if (!t.isValid())
        return tr_("никогда");
    const qint64 s = t.secsTo(QDateTime::currentDateTime());
    if (s < 60)
        return tr_("только что");
    if (s < 3600)
        return tr_("%1 мин назад", s / 60);
    if (s < 86400)
        return tr_("%1 ч назад", s / 3600);
    return tr_("%1 д назад", s / 86400);
}

QString App::clock(const QString &iso) const
{
    const QDateTime t = QDateTime::fromString(iso, Qt::ISODate);
    return t.date() == QDate::currentDate() ? t.toString("HH:mm") : t.toString("dd.MM HH:mm");
}

QString App::left(int s) const
{
    return s < 60 ? tr_("меньше минуты") : s < 3600 ? tr_("%1 мин", s / 60) : s % 3600 < 60 ? tr_("%1 ч", s / 3600) : tr_("%1 ч %2 мин", s / 3600, s % 3600 / 60);
}

void App::activate(QQuickWindow *w) const
{
    if (!w)
        return;
    w->raise();
    w->requestActivate();
#ifdef UWM_X11
    // Source 2 means "a pager asked": the window manager gives the focus without a fight.
    if (auto *x = qGuiApp->nativeInterface<QNativeInterface::QX11Application>()) {
        ::Display *d = x->display();
        XEvent e{};
        e.xclient.type = ClientMessage;
        e.xclient.window = w->winId();
        e.xclient.message_type = XInternAtom(d, "_NET_ACTIVE_WINDOW", 0);
        e.xclient.format = 32;
        e.xclient.data.l[0] = 2;
        XSendEvent(d, DefaultRootWindow(d), 0, SubstructureRedirectMask | SubstructureNotifyMask, &e);
        XFlush(d);
    }
#endif
}

QPoint App::cursor() const
{
    return QCursor::pos();
}

QRect App::screenAtCursor() const
{
    const QScreen *s = QGuiApplication::screenAt(QCursor::pos());
    return (s ? s : QGuiApplication::primaryScreen())->geometry();
}

void App::quit()
{
    QCoreApplication::quit();
}
