#pragma once

#include "AutoGit.h"
#include "CodeCombiner.h"
#include "Desktop.h"
#include "Module.h"

#include <QAbstractProxyModel>
#include <QFileSystemModel>
#include <QFileSystemWatcher>
#include <QSet>

// File tree with check boxes. A folder shows a partial check when only some files are chosen.
class CheckTree : public QFileSystemModel
{
    Q_OBJECT

public:
    enum { CheckRole = Qt::UserRole + 50, SizeRole };
    explicit CheckTree(QObject *parent);

    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int columnCount(const QModelIndex &) const override { return 1; }

    void setRoot(const QString &path);
    void toggle(const QModelIndex &index);
    void check(const QStringList &files, bool on);
    const QStringList &files() const { return m_all; }
    QStringList checked() const { return QStringList(m_checked.begin(), m_checked.end()); }

signals:
    void checksChanged();

private:
    int state(const QString &path, bool dir) const;
    const QStringList &under(const QString &dir) const;
    void refresh(const QModelIndex &parent);
    QString m_root;
    QSet<QString> m_checked;
    QStringList m_all;  // every file of the project, listed in the background
    mutable QHash<QString, QStringList> m_under;
};

// Plan item 3
class CombinerModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *tree READ tree CONSTANT)
    Q_PROPERTY(QModelIndex rootIndex READ rootIndex NOTIFY rootChanged)
    Q_PROPERTY(QString root READ root WRITE setRoot NOTIFY rootChanged)
    Q_PROPERTY(QStringList recent READ recent NOTIFY rootChanged)
    Q_PROPERTY(QString output READ output NOTIFY outputChanged)
    Q_PROPERTY(QVariantMap info READ info NOTIFY outputChanged)
    Q_PROPERTY(QVariantMap options READ options NOTIFY optionsChanged)
    Q_PROPERTY(QString script READ script WRITE setScript NOTIFY optionsChanged)

public:
    CombinerModule(Desktop *desktop, QObject *parent);

    QString lamp() const override { return m_root.isEmpty() ? "off" : "on"; }
    QString line() const override;
    QAbstractItemModel *tree() { return &m_tree; }
    QModelIndex rootIndex() const { return m_tree.index(m_root); }
    QString root() const { return m_root; }
    void setRoot(const QString &path);
    QStringList recent() const { return setting("combiner.recent").toStringList(); }
    QString output() const { return m_output; }
    QVariantMap info() const { return m_info; }
    QVariantMap options() const;
    QString script() const { return setting("combiner.script").toString(); }
    void setScript(const QString &path);

    Q_INVOKABLE void toggle(const QModelIndex &index) { m_tree.toggle(index); }
    Q_INVOKABLE void selectByMask(const QString &mask);
    Q_INVOKABLE void selectNone();
    Q_INVOKABLE void selectChanged();
    Q_INVOKABLE void setOption(const QString &key, bool on);
    Q_INVOKABLE void build();
    Q_INVOKABLE void copy();
    Q_INVOKABLE void saveAs(const QString &path);

signals:
    void rootChanged();
    void outputChanged();
    void optionsChanged();

private:
    void take(const combiner::Result &r);
    void runScript(const QStringList &files);

    Desktop *m_desktop;
    CheckTree m_tree;
    QString m_root, m_output;
    QVariantMap m_info;
    QTimer m_later;
    int m_run = 0;
};

// Plan item 10
class GitModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(QVariantList projects READ projects NOTIFY projectsChanged)
    Q_PROPERTY(QString selected READ selected WRITE setSelected NOTIFY selectedChanged)
    Q_PROPERTY(QVariantList snapshots READ snapshots NOTIFY snapshotsChanged)
    Q_PROPERTY(QString diff READ diff NOTIFY diffChanged)
    Q_PROPERTY(QString diffOf READ diffOf NOTIFY diffChanged)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY optionsChanged)
    Q_PROPERTY(int minutes READ minutes WRITE setMinutes NOTIFY optionsChanged)

public:
    explicit GitModule(QObject *parent);

    QString lamp() const override;
    QString line() const override;
    QVariantList projects() const;
    QString selected() const { return m_selected; }
    void setSelected(const QString &path);
    QVariantList snapshots() const { return m_snapshots; }
    QString diff() const { return m_diff; }
    QString diffOf() const { return m_diffOf; }
    bool enabled() const { return setting("git.enabled", true).toBool(); }
    void setEnabled(bool on);
    int minutes() const { return setting("git.minutes", 240).toInt(); }
    void setMinutes(int m);

    Q_INVOKABLE void addProject(const QString &path);
    Q_INVOKABLE void removeProject(const QString &path);
    Q_INVOKABLE void snapshotNow(const QString &path);
    Q_INVOKABLE void showDiff(const QString &hash);
    Q_INVOKABLE void restore(const QString &hash);
    Q_INVOKABLE void refresh();

signals:
    void projectsChanged();
    void selectedChanged();
    void snapshotsChanged();
    void diffChanged();
    void optionsChanged();

private:
    void check(const QString &path, bool force);
    void loadSnapshots();
    void watch(const QString &path);

    QStringList m_paths;
    QHash<QString, AutoGit::Status> m_status;
    QHash<QString, QList<int>> m_edits;  // edits per hour of the last day
    QSet<QString> m_working;
    QFileSystemWatcher m_watcher;
    QHash<QString, qint64> m_touched;
    QTimer m_timer, m_settle;
    QVariantList m_snapshots;
    QString m_selected, m_diff, m_diffOf;
};
