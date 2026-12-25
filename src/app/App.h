#pragma once

#include "Desktop.h"
#include "FileModules.h"
#include "Hotkeys.h"
#include "NeuralModule.h"
#include "ProfilesModule.h"
#include "ProjectModules.h"
#include "SystemModules.h"
#include "TextModules.h"
#include "AudioModule.h"

#include <QLocalServer>
#include <QMenu>
#include <QNetworkAccessManager>
#include <QPoint>
#include <QRect>
#include <QSystemTrayIcon>

class QQuickWindow;

// Root object of the interface: the modules, the catalogue, shortcuts, tray, settings.
class App : public QObject
{
    Q_OBJECT
    Q_PROPERTY(AudioModule *audio MEMBER m_audio CONSTANT)
    Q_PROPERTY(ProfilesModule *profiles MEMBER m_profiles CONSTANT)
    Q_PROPERTY(CombinerModule *combiner MEMBER m_combiner CONSTANT)
    Q_PROPERTY(ClipboardModule *clipboard MEMBER m_clipboard CONSTANT)
    Q_PROPERTY(ScratchModule *scratch MEMBER m_scratch CONSTANT)
    Q_PROPERTY(HudModule *hud MEMBER m_hud CONSTANT)
    Q_PROPERTY(DownloadsModule *downloads MEMBER m_downloads CONSTANT)
    Q_PROPERTY(OcrModule *ocr MEMBER m_ocr CONSTANT)
    Q_PROPERTY(CalcModule *calc MEMBER m_calc CONSTANT)
    Q_PROPERTY(GitModule *git MEMBER m_git CONSTANT)
    Q_PROPERTY(PocketModule *pocket MEMBER m_pocket CONSTANT)
    Q_PROPERTY(DiagModule *diag MEMBER m_diag CONSTANT)
    Q_PROPERTY(SortModule *sort MEMBER m_sort CONSTANT)
    Q_PROPERTY(DiscordModule *discord MEMBER m_discord CONSTANT)
    Q_PROPERTY(UpdatesModule *updates MEMBER m_updates CONSTANT)
    Q_PROPERTY(NeuralModule *neural MEMBER m_neural CONSTANT)

    Q_PROPERTY(QVariantList modules READ modules NOTIFY catalogueChanged)
    Q_PROPERTY(QVariantList actions READ actions NOTIFY catalogueChanged)
    Q_PROPERTY(QVariantList hotkeys READ hotkeys NOTIFY hotkeysChanged)
    Q_PROPERTY(QString hotkeyBackend READ hotkeyBackend CONSTANT)
    Q_PROPERTY(QString lang READ lang WRITE setLang NOTIFY langChanged)
    Q_PROPERTY(bool autostart READ autostart WRITE setAutostart NOTIFY optionsChanged)
    Q_PROPERTY(bool motion READ motion WRITE setMotion NOTIFY optionsChanged)
    Q_PROPERTY(bool toTray READ toTray WRITE setToTray NOTIFY optionsChanged)
    Q_PROPERTY(bool sidebarOpen READ sidebarOpen WRITE setSidebarOpen NOTIFY optionsChanged)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString nick READ nick CONSTANT)
    Q_PROPERTY(QString dataFolder READ dataFolder CONSTANT)

public:
    explicit App(QObject *parent = nullptr);
    ~App() override;

    // Sends the command to the running copy. False: we are the first one.
    static bool forward(const QString &command);
    void listen();
    void start();  // after the windows are there

    QVariantList modules() const;
    QVariantList actions() const;
    QVariantList hotkeys() const;
    QString hotkeyBackend() const { return m_keys.backend(); }
    QString lang() const { return I18n::instance().lang(); }
    void setLang(const QString &l);
    bool autostart() const;
    void setAutostart(bool on);
    bool motion() const { return setting("ui.motion", true).toBool(); }
    void setMotion(bool on);
    bool toTray() const { return setting("ui.tray", true).toBool() && QSystemTrayIcon::isSystemTrayAvailable(); }
    void setToTray(bool on);
    bool sidebarOpen() const { return setting("ui.sidebar", true).toBool(); }
    void setSidebarOpen(bool on);
    QString version() const;
    QString nick() const { return "LoPHarp"; }
    QString dataFolder() const;

    Q_INVOKABLE QString glyph(const QString &name) const { return m_glyphs.value(name, QStringLiteral("?")); }
    Q_INVOKABLE void setHotkey(const QString &id, const QString &keys);
    Q_INVOKABLE void resetHotkeys();
    Q_INVOKABLE QString keyName(int key, int modifiers) const;
    Q_INVOKABLE void run(const QString &action);
    Q_INVOKABLE void openPath(const QString &path) const;
    Q_INVOKABLE void copy(const QString &text);
    Q_INVOKABLE QString ago(const QString &iso) const;
    Q_INVOKABLE QString clock(const QString &iso) const;
    Q_INVOKABLE QString left(int seconds) const;
    // A window that types must get the keyboard even when another program has it.
    Q_INVOKABLE void activate(QQuickWindow *w) const;
    Q_INVOKABLE QPoint cursor() const;
    Q_INVOKABLE QRect screenAtCursor() const;
    Q_INVOKABLE QVariant option(const QString &key, const QVariant &fallback) const { return setting("ui." + key, fallback); }
    Q_INVOKABLE void setOption(const QString &key, const QVariant &value) { remember("ui." + key, value); }
    Q_INVOKABLE void quit();

signals:
    void catalogueChanged();
    void hotkeysChanged();
    void langChanged();
    void optionsChanged();
    void toast(const QString &text, int level);
    void openPage(const QString &page);
    void toggleWindow();
    void showWindow();
    void toggleScratch();
    void showScratch();
    void togglePocket();

private:
    struct Action
    {
        QString id, title, icon, keys;
    };
    QList<Action> actionList() const;
    void registerKeys();
    void makeTray();

    Desktop m_desktop;
    QNetworkAccessManager m_net;
    Hotkeys m_keys;
    AudioModule *m_audio;
    DiscordModule *m_discord;
    ProfilesModule *m_profiles;
    CombinerModule *m_combiner;
    ClipboardModule *m_clipboard;
    ScratchModule *m_scratch;
    HudModule *m_hud;
    DownloadsModule *m_downloads;
    OcrModule *m_ocr;
    CalcModule *m_calc;
    GitModule *m_git;
    PocketModule *m_pocket;
    DiagModule *m_diag;
    SortModule *m_sort;
    UpdatesModule *m_updates;
    NeuralModule *m_neural;

    QHash<QString, QString> m_glyphs, m_keyErrors;
    QLocalServer m_server;
    QSystemTrayIcon *m_tray = nullptr;
    QMenu *m_menu = nullptr;
};
