#include "App.h"
#include "Items.h"
#include "Paths.h"

#include <QApplication>
#include <QDir>
#include <QFontDatabase>
#include <QIcon>
#include <QMap>
#include <QLibraryInfo>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSurfaceFormat>

#ifdef Q_OS_UNIX
#include <QSocketNotifier>
#include <csignal>
#include <unistd.h>

// Logging out and "kill" must end like the Quit button: servers stopped, clean microphone taken away.
static int stopPipe[2] = {-1, -1};
static void quitOnSignals()
{
    if (::pipe(stopPipe) != 0)
        return;
    auto *n = new QSocketNotifier(stopPipe[0], QSocketNotifier::Read, qApp);
    QObject::connect(n, &QSocketNotifier::activated, qApp, &QCoreApplication::quit);
    for (int s : {SIGTERM, SIGINT, SIGHUP})
        std::signal(s, [](int) { [[maybe_unused]] const ssize_t n = ::write(stopPipe[1], "x", 1); });
}
#else
static void quitOnSignals() {}
#endif

int main(int argc, char **argv)
{
    // Wayland gives a program no say in where its windows stand, and half of this one lives
    // on top of others. XWayland does, KWin draws both the same.
    // These variables are meant only for this program: Qt reads them while it starts, then they
    // go back, so that programs opened by a profile do not get them.
    QMap<QByteArray, QByteArray> before;
    const auto only = [&before](const char *name, const QByteArray &value) {
        before[name] = qgetenv(name);
        qputenv(name, value);
    };
    const QString platform = qEnvironmentVariable("UWM_PLATFORM");
    if (!platform.isEmpty())
        only("QT_QPA_PLATFORM", platform.toUtf8());
    else if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM") && qEnvironmentVariableIsSet("WAYLAND_DISPLAY") && qEnvironmentVariableIsSet("DISPLAY"))
        only("QT_QPA_PLATFORM", "xcb");

    // Subpixel smoothing leaves coloured fringes on icons and on translucent windows.
    if (qEnvironmentVariableIsEmpty("QSG_DISTANCEFIELD_ANTIALIASING"))
        qputenv("QSG_DISTANCEFIELD_ANTIALIASING", "gray");

    // With its own copy of Qt the program does not find the theme of Plasma. The portal gives
    // it the same file dialogs as everywhere else on the desktop.
    const QByteArray theme = qgetenv("QT_QPA_PLATFORMTHEME");
    if ((theme.isEmpty() || theme == "kde") && qEnvironmentVariableIsSet("XDG_CURRENT_DESKTOP")) {
        const QDir themes(QLibraryInfo::path(QLibraryInfo::PluginsPath) + "/platformthemes");
        if (themes.exists("libqxdgdesktopportal.so") && !themes.exists("KDEPlasmaPlatformTheme6.so"))
            only("QT_QPA_PLATFORMTHEME", "xdgdesktopportal");
    }
    // start.sh of the portable folder may add its own libraries, see tools/pack-linux.sh.
    if (qEnvironmentVariableIsSet("UWM_LD_BEFORE"))
        before["LD_LIBRARY_PATH"] = qgetenv("UWM_LD_BEFORE");

    QCoreApplication::setOrganizationName("LoPHarp");
    QCoreApplication::setApplicationName("uwm");
    QCoreApplication::setApplicationVersion(UWM_VERSION);
    QGuiApplication::setDesktopFileName("uwm");
    QQuickStyle::setStyle("Basic");
    QSurfaceFormat format;
    format.setAlphaBufferSize(8);
    QSurfaceFormat::setDefaultFormat(format);
    QQuickWindow::setDefaultAlphaBuffer(true);

    QApplication app(argc, argv);
    for (auto it = before.cbegin(); it != before.cend(); ++it) {
        if (it.value().isEmpty())
            qunsetenv(it.key().constData());
        else
            qputenv(it.key().constData(), it.value());
    }
    QApplication::setQuitOnLastWindowClosed(false);
    QApplication::setWindowIcon(QIcon(":/images/icon.png"));

    // uwm --scratchpad, uwm --profile gaming, uwm --page audio, uwm --hidden
    QString command = "show";
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        const QString a = args[i];
        if (a == "--scratchpad")
            command = "scratch";
        else if ((a == "--profile" || a == "--page") && i + 1 < args.size())
            command = a.mid(2) + ":" + args[++i];
        else if (a.startsWith("--"))
            command = a.mid(2);
    }
    if (App::forward(command == "hidden" ? QStringLiteral("show") : command))
        return 0;

    Settings::instance().load(paths::configFile("settings.json"));
    I18n::instance().load(":/data/i18n.json");
    const QString system = QLocale::system().name().left(2);
    I18n::instance().setLang(setting("ui.lang", system == "uk" || system == "ru" ? system : QStringLiteral("en")).toString());
    Journal::instance().load(paths::dataFile("journal.jsonl"));

    for (const char *f : {"RussoOne-400", "Onest-400", "Onest-600", "JetBrainsMono-400", "JetBrainsMono-600", "Phosphor", "Phosphor-Fill"})
        if (QFontDatabase::addApplicationFont(QString(":/fonts/%1.ttf").arg(f)) < 0)
            qWarning("font %s is missing", f);
    QFont font("Onest");
    font.setPixelSize(14);
    QApplication::setFont(font);

    QIcon::setFallbackThemeName("hicolor");
    quitOnSignals();
    App root;
    root.listen();

    QQmlApplicationEngine engine;
    engine.addImageProvider("app", new AppIcons);
    qmlRegisterSingletonInstance("Uwm.Core", 1, 0, "App", &root);
    qmlRegisterSingletonInstance("Uwm.Core", 1, 0, "Lang", &I18n::instance());
    qmlRegisterSingletonInstance("Uwm.Core", 1, 0, "Journal", &Journal::instance());
    engine.setInitialProperties({{"startHidden", command == "hidden"}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Uwm", "Main");
    root.start();
    if (command != "show" && command != "hidden")
        QTimer::singleShot(400, &root, [&root, command] { root.run(command); });
    return app.exec();
}
