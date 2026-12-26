#pragma once

#include "Calculator.h"
#include "Desktop.h"
#include "Inspector.h"
#include "Module.h"
#include "TradeParser.h"

#include <QImage>
#include <QNetworkAccessManager>

// Plan item 4
class ClipboardModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(bool watching READ watching WRITE setWatching NOTIFY stateChanged)
    Q_PROPERTY(bool autoClean READ autoClean WRITE setAutoClean NOTIFY stateChanged)
    Q_PROPERTY(bool keep READ keep WRITE setKeep NOTIFY stateChanged)
    Q_PROPERTY(QString backend READ backend CONSTANT)

public:
    ClipboardModule(Desktop *desktop, QObject *parent);

    QString lamp() const override { return watching() ? "on" : "off"; }
    QString line() const override;
    QVariantList items() const { return m_items; }
    bool watching() const { return setting("clipboard.watch", true).toBool(); }
    void setWatching(bool on);
    bool autoClean() const { return setting("clipboard.autoClean", false).toBool(); }
    void setAutoClean(bool on);
    bool keep() const { return setting("clipboard.keep", false).toBool(); }
    void setKeep(bool on);
    QString backend() const { return m_desktop->clipboardBackend(); }

    Q_INVOKABLE QString fullText(int id) const;
    Q_INVOKABLE QString now() const { return m_desktop->clipboard(); }
    Q_INVOKABLE void copy(int id);
    Q_INVOKABLE void copyText(const QString &text);
    Q_INVOKABLE QString preview(const QString &text, const QVariantMap &options) const;
    Q_INVOKABLE QString guess(const QString &text) const;
    Q_INVOKABLE QVariantMap presetOptions(const QString &name) const;
    Q_INVOKABLE QString mergeText(const QVariantList &ids, const QString &separator) const;
    Q_INVOKABLE void remove(int id);
    Q_INVOKABLE void pin(int id);
    Q_INVOKABLE void clear();
    // Hotkeys: clean what is in the clipboard, merge the last n
    Q_INVOKABLE void cleanNow();
    Q_INVOKABLE void mergeLast(int n);

signals:
    void itemsChanged();

private:
    void onCopied(const QString &text);
    void store();
    int indexOf(int id) const;

    Desktop *m_desktop;
    QVariantList m_items;  // {id, text, at, kind, pinned, cleaned}
    int m_nextId = 1;
};

// Plan item 5
class ScratchModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(QVariantList notes READ notes NOTIFY notesChanged)
    Q_PROPERTY(QString currentId READ currentId WRITE setCurrentId NOTIFY currentChanged)
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(double glass READ glass WRITE setGlass NOTIFY lookChanged)
    Q_PROPERTY(int fontSize READ fontSize WRITE setFontSize NOTIFY lookChanged)

public:
    explicit ScratchModule(QObject *parent);

    QString lamp() const override { return "on"; }
    QString line() const override;
    QVariantList notes() const;
    QString currentId() const { return m_id; }
    void setCurrentId(const QString &id);
    QString text() const { return m_text; }
    void setText(const QString &text);
    double glass() const { return setting("scratch.glass", 0.86).toDouble(); }
    void setGlass(double v);
    int fontSize() const { return setting("scratch.font", 15).toInt(); }
    void setFontSize(int v);

    Q_INVOKABLE QString create(const QString &text = {});
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE void append(const QString &text, const QString &title = {});
    Q_INVOKABLE void flush();

signals:
    void notesChanged();
    void currentChanged();
    void textChanged();
    void lookChanged();
    void toggleRequested();

private:
    QString file(const QString &id) const;
    QString m_dir, m_id, m_text;
    QTimer m_save;
};

// Plan item 9
class CalcModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
    Q_PROPERTY(QVariantMap rates READ rates NOTIFY stateChanged)
    Q_PROPERTY(QString keys READ keys CONSTANT)

public:
    CalcModule(Desktop *desktop, QNetworkAccessManager *net, QObject *parent);

    QString lamp() const override { return m_calc.hasRates() ? "on" : "warn"; }
    QString line() const override;
    QVariantList history() const { return m_history; }
    QVariantMap rates() const { return m_shown; }
    QString keys() const { return Desktop::keysBackend(); }

    Q_INVOKABLE QVariantMap evaluate(const QString &text) const;
    Q_INVOKABLE void put(const QString &expression, const QString &result);
    // The shortcut: selected text -> result in its place
    Q_INVOKABLE void replaceSelection();
    Q_INVOKABLE void updateRates();

signals:
    void historyChanged();
    // Small window near the cursor
    void flash(const QString &expression, const QString &result, bool ok);

private:
    bool applyRates(const QByteArray &json);

    Desktop *m_desktop;
    QNetworkAccessManager *m_net;
    Calculator m_calc;
    QVariantList m_history;
    QVariantMap m_shown;
};

// Plan item 6
class HudModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(QVariantList cards READ cards NOTIFY cardsChanged)
    Q_PROPERTY(QString source READ source NOTIFY cardsChanged)
    Q_PROPERTY(bool online READ online WRITE setOnline NOTIFY stateChanged)
    Q_PROPERTY(QString script READ script WRITE setScript NOTIFY stateChanged)
    Q_PROPERTY(int referenceSize READ referenceSize CONSTANT)

public:
    HudModule(Desktop *desktop, QObject *parent);

    QString lamp() const override { return "on"; }
    QString line() const override;
    QVariantList cards() const { return m_cards; }
    QString source() const { return m_source; }
    bool online() const { return setting("hud.online", false).toBool(); }
    void setOnline(bool on);
    QString script() const;
    void setScript(const QString &path);
    int referenceSize() const { return m_inspector.referenceSize(); }

    Q_INVOKABLE void inspect(const QString &text);
    Q_INVOKABLE void trigger();

signals:
    void cardsChanged();
    void showRequested();

private:
    void askScript(const QString &text);

    Desktop *m_desktop;
    Inspector m_inspector;
    QVariantList m_cards;
    QString m_source;
    int m_run = 0;
};

// Plan item 8
class OcrModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY stateChanged)
    Q_PROPERTY(QStringList languages READ languages NOTIFY stateChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY stateChanged)
    Q_PROPERTY(QString kind READ kind NOTIFY resultChanged)
    Q_PROPERTY(QString text READ text NOTIFY resultChanged)
    Q_PROPERTY(QVariantList offers READ offers NOTIFY resultChanged)
    Q_PROPERTY(QVariantList stats READ stats NOTIFY resultChanged)
    Q_PROPERTY(QVariantList logLines READ logLines NOTIFY resultChanged)
    Q_PROPERTY(QString shot READ shot NOTIFY resultChanged)
    Q_PROPERTY(bool toScratch READ toScratch WRITE setToScratch NOTIFY stateChanged)

public:
    OcrModule(Desktop *desktop, ScratchModule *scratch, QObject *parent);

    QString lamp() const override { return available() ? "on" : "bad"; }
    QString line() const override;
    bool available() const { return !m_languages.isEmpty(); }
    QStringList languages() const { return m_languages; }
    QString language() const { return setting("ocr.lang", m_languages.contains("rus") ? "eng+rus" : "eng").toString(); }
    void setLanguage(const QString &l);
    QString kind() const { return m_kind; }
    QString text() const { return m_text; }
    QVariantList offers() const;
    QVariantList stats() const;
    QVariantList logLines() const;
    QString shot() const { return m_shot; }
    bool toScratch() const { return setting("ocr.toScratch", true).toBool(); }
    void setToScratch(bool on);

    // Freezes the screen and lets the person choose a part of it.
    Q_INVOKABLE void trigger();
    Q_INVOKABLE void crop(double x, double y, double w, double h);
    Q_INVOKABLE void openImage(const QString &path);
    Q_INVOKABLE void parse(const QString &text);
    Q_INVOKABLE void saveToScratch();
    Q_INVOKABLE QString csv() const;

    // Makes small light-on-dark game text readable for Tesseract.
    static QImage prepare(const QImage &image);

signals:
    void resultChanged();
    void selectRequested(const QString &imageUrl);

private:
    void recognize(const QImage &image);

    ScratchModule *m_scratch;
    Desktop *m_desktop;
    QStringList m_languages;
    QImage m_screen;
    QString m_kind = "text", m_text, m_shot;
    QList<trade::Offer> m_offers;
    int m_count = 0;
};
