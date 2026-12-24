#pragma once

#include <QHash>
#include <QObject>
#include <QStringList>

// Russian text is the key. en/uk come from assets/data/i18n.json.
class I18n : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString lang READ lang WRITE setLang NOTIFY langChanged)

public:
    static I18n &instance();

    QString lang() const { return m_lang; }
    void setLang(const QString &lang);
    bool load(const QString &path);

    Q_INVOKABLE QString text(const QString &ru, const QStringList &args = {}) const;

    // Keys asked for but absent in the dictionary: the tests keep this empty.
    QStringList missing() const { return m_missing; }

signals:
    void langChanged();

private:
    I18n() = default;
    QString m_lang = "ru";
    QHash<QString, QHash<QString, QString>> m_dict;
    mutable QStringList m_missing;
};

// 1 файл, 2 файла, 5 файлов. English gets "1 file / 2 files".
QString plural(qint64 n, const char *one, const char *few, const char *many);

template <typename... Args>
QString tr_(const char *ru, const Args &...args)
{
    QStringList list;
    if constexpr (sizeof...(args) > 0)
        (list.append(QStringLiteral("%1").arg(args)), ...);
    return I18n::instance().text(QString::fromUtf8(ru), list);
}
