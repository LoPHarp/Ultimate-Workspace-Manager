#include "App.h"
#include "Items.h"
#include "Paths.h"

#include <QApplication>
#include <QFontDatabase>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSurfaceFormat>

int main(int argc, char **argv)
{
    // Wayland gives a program no say in where its windows stand, and half of this one lives
    // on top of others. XWayland does, KWin draws both the same.
    const QString platform = qEnvironmentVariable("UWM_PLATFORM");
    if (!platform.isEmpty())
        qputenv("QT_QPA_PLATFORM", platform.toUtf8());
    else if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM") && qEnvironmentVariableIsSet("WAYLAND_DISPLAY") && qEnvironmentVariableIsSet("DISPLAY"))
        qputenv("QT_QPA_PLATFORM", "xcb");

    // Subpixel smoothing leaves coloured fringes on icons and on translucent windows.
    if (qEnvironmentVariableIsEmpty("QSG_DISTANCEFIELD_ANTIALIASING"))
        qputenv("QSG_DISTANCEFIELD_ANTIALIASING", "gray");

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
