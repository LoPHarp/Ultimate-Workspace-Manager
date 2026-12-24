#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QLocalSocket>
#include <QObject>
#include <QTimer>

struct DiscordActivity
{
    QString name;     // overrides the name of the application, "Playing <name>"
    QString details;  // first line
    QString state;    // second line
    int type = 0;     // 0 playing, 2 listening, 3 watching, 5 competing
    QString largeImage, largeText, smallImage, smallText;
    QString button1, url1, button2, url2;
    qint64 start = 0;  // unix seconds, 0 = no timer
    int partySize = 0, partyMax = 0;
};

// Discord Rich Presence over the local socket of the running client.
class DiscordRpc : public QObject
{
    Q_OBJECT

public:
    enum class State { Off, Connecting, Ready, NoClient, Refused };

    explicit DiscordRpc(QObject *parent = nullptr);

    void setClientId(const QString &id);
    void show(const DiscordActivity &activity);
    void hide();
    State state() const { return m_state; }
    QString user() const { return m_user; }
    QString error() const { return m_error; }

    static QByteArray frame(quint32 opcode, const QJsonObject &body);
    static QJsonObject activityJson(const DiscordActivity &a, qint64 pid);
    static QStringList socketPaths();

signals:
    void stateChanged();

private:
    void connectNext();
    void read();
    void send();
    void setState(State s, const QString &error = {});

    QLocalSocket m_socket;
    QTimer m_retry;
    QByteArray m_buffer;
    QString m_clientId, m_user, m_error;
    QJsonObject m_pending;
    QStringList m_candidates;
    State m_state = State::Off;
    bool m_wanted = false;
    int m_nonce = 0;
};
