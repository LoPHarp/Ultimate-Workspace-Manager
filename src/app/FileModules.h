#pragma once

#include "CipherSort.h"
#include "Desktop.h"
#include "Downloads.h"
#include "Module.h"
#include "Pocket.h"

#include <QFileSystemWatcher>

// Plan item 7
class DownloadsModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(QString folder READ folder WRITE setFolder NOTIFY changed)
    Q_PROPERTY(QString target READ target WRITE setTarget NOTIFY changed)
    Q_PROPERTY(bool automatic READ automatic WRITE setAutomatic NOTIFY changed)
    Q_PROPERTY(QVariantList rules READ rules NOTIFY changed)
    Q_PROPERTY(QVariantList plan READ plan NOTIFY planChanged)
    Q_PROPERTY(QVariantList history READ history NOTIFY planChanged)
    Q_PROPERTY(int sortedToday READ sortedToday NOTIFY planChanged)

public:
    explicit DownloadsModule(QObject *parent);

    QString lamp() const override { return automatic() ? "on" : "off"; }
    QString line() const override;
    QString folder() const;
    void setFolder(const QString &path);
    QString target() const;
    void setTarget(const QString &path);
    bool automatic() const { return setting("downloads.auto", false).toBool(); }
    void setAutomatic(bool on);
    QVariantList rules() const;
    QVariantList plan() const;
    QVariantList history() const;
    int sortedToday() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void sortNow();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void setRule(int row, const QVariantMap &rule);
    Q_INVOKABLE void addRule();
    Q_INVOKABLE void removeRule(int row);
    Q_INVOKABLE void moveRule(int from, int to);

signals:
    void changed();
    void planChanged();

private:
    void configure();
    int run(bool byTimer);
    QString journalPath() const;

    DownloadsSorter m_sorter;
    QList<DownloadRule> m_rules;
    QList<DownloadMove> m_plan;
    QFileSystemWatcher m_watcher;
    QTimer m_settle;
};

// Plan item 11
class PocketModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(QString folder READ folder CONSTANT)
    Q_PROPERTY(bool edge READ edge WRITE setEdge NOTIFY optionsChanged)
    Q_PROPERTY(QString side READ side WRITE setSide NOTIFY optionsChanged)
    Q_PROPERTY(int hours READ hours WRITE setHours NOTIFY optionsChanged)

public:
    explicit PocketModule(QObject *parent);

    QString lamp() const override { return edge() ? "on" : "off"; }
    QString line() const override;
    QVariantList items() const;
    QString folder() const { return m_pocket.dir(); }
    bool edge() const { return setting("pocket.edge", true).toBool(); }
    void setEdge(bool on);
    QString side() const { return setting("pocket.side", "right").toString(); }
    void setSide(const QString &s);
    int hours() const { return setting("pocket.hours", 24).toInt(); }
    void setHours(int h);

    Q_INVOKABLE void add(const QList<QUrl> &urls);
    Q_INVOKABLE void addText(const QString &text);
    Q_INVOKABLE void remove(const QString &name);
    Q_INVOKABLE void clear();
    Q_INVOKABLE void open(const QString &name);
    // For a drag: the file, and for a short text the text itself
    Q_INVOKABLE QVariantMap mime(const QString &name) const;
    Q_INVOKABLE void saveAll(const QString &folder);

signals:
    void itemsChanged();
    void optionsChanged();
    void toggleRequested();

private:
    Pocket m_pocket;
    QFileSystemWatcher m_watcher;
    QTimer m_clean;
};

// Plan item 13
class SortModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(QString file READ file NOTIFY changed)
    Q_PROPERTY(QStringList lines READ lines NOTIFY changed)
    Q_PROPERTY(QVariantList groups READ groups NOTIFY changed)
    Q_PROPERTY(QVariantMap config READ config NOTIFY changed)
    Q_PROPERTY(QString format READ format NOTIFY changed)
    Q_PROPERTY(bool needsPassword READ needsPassword NOTIFY changed)
    Q_PROPERTY(bool modified READ modified NOTIFY changed)
    Q_PROPERTY(int duplicates READ duplicates NOTIFY changed)

public:
    explicit SortModule(QObject *parent) : Module("sort", parent) {}

    QString lamp() const override { return m_lines.isEmpty() ? "off" : "on"; }
    QString line() const override;
    QString file() const { return m_file; }
    QStringList lines() const { return m_lines; }
    QVariantList groups() const;
    QVariantMap config() const;
    QString format() const { return m_format; }
    bool needsPassword() const { return !m_sealed.isEmpty(); }
    bool modified() const { return m_modified; }
    int duplicates() const;

    Q_INVOKABLE void open(const QString &path);
    Q_INVOKABLE void setText(const QString &text);
    Q_INVOKABLE void unlock(const QString &password);
    Q_INVOKABLE void setConfig(const QString &key, const QVariant &value);
    Q_INVOKABLE void setLine(int row, const QString &text);
    Q_INVOKABLE void removeLine(int row);
    Q_INVOKABLE void applySort();
    Q_INVOKABLE void revert();
    Q_INVOKABLE void save(const QString &path);
    Q_INVOKABLE void encryptTo(const QString &path, const QString &password, bool armor);
    Q_INVOKABLE int openLinks(const QVariantList &rows);

signals:
    void changed();

private:
    void take(const QByteArray &bytes, const QString &format);
    QString m_file, m_format;
    QStringList m_lines, m_original;
    QByteArray m_sealed;
    ciphersort::Config m_config;
    bool m_headers = false, m_modified = false;
};
