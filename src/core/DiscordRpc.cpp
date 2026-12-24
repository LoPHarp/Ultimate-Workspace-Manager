#include "DiscordRpc.h"

#include "I18n.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QtEndian>

DiscordRpc::DiscordRpc(QObject *parent) : QObject(parent)
{
    m_retry.setInterval(15000);
    connect(&m_retry, &QTimer::timeout, this, [this] {
        if (m_wanted && m_state == State::NoClient) {
            m_candidates = socketPaths();
            connectNext();
        }
    });
    connect(&m_socket, &QLocalSocket::connected, this, [this] {
        m_buffer.clear();
        m_socket.write(frame(0, {{"v", 1}, {"client_id", m_clientId}}));
    });
    connect(&m_socket, &QLocalSocket::readyRead, this, &DiscordRpc::read);
    connect(&m_socket, &QLocalSocket::errorOccurred, this, [this] {
        if (m_state == State::Connecting)
            connectNext();
    });
    connect(&m_socket, &QLocalSocket::disconnected, this, [this] {
        if (m_wanted && m_state == State::Ready)
            setState(State::NoClient, tr_("Discord закрылся. Подключусь снова, когда он запустится."));
    });
}

QStringList DiscordRpc::socketPaths()
{
    QStringList out;
#ifdef Q_OS_WIN
    for (int i = 0; i < 10; ++i)
        out << QString("discord-ipc-%1").arg(i);
#else
    QStringList roots;
    for (const char *v : {"XDG_RUNTIME_DIR", "TMPDIR", "TMP", "TEMP"})
        if (const QString d = qEnvironmentVariable(v); !d.isEmpty() && !roots.contains(d))
            roots << d;
    roots << "/tmp";
    for (const QString &root : std::as_const(roots))
        for (const char *sub : {"", "/app/com.discordapp.Discord", "/app/dev.vencord.Vesktop", "/snap.discord"})
            for (int i = 0; i < 10; ++i)
                if (const QString p = QString("%1%2/discord-ipc-%3").arg(root, sub).arg(i); QFileInfo::exists(p) && !out.contains(p))
                    out << p;
#endif
    return out;
}

QByteArray DiscordRpc::frame(quint32 opcode, const QJsonObject &body)
{
    const QByteArray json = QJsonDocument(body).toJson(QJsonDocument::Compact);
    QByteArray out(8, Qt::Uninitialized);
    qToLittleEndian<quint32>(opcode, out.data());
    qToLittleEndian<quint32>(quint32(json.size()), out.data() + 4);
    return out + json;
}

QJsonObject DiscordRpc::activityJson(const DiscordActivity &a, qint64 pid)
{
    // Discord rejects the whole update when a line is shorter than 2 or longer than 128.
    const auto line = [](const QString &s) { return s.trimmed().size() < 2 ? QString() : s.trimmed().left(128); };
    QJsonObject o{{"type", a.type}, {"instance", true}};
    if (const QString v = line(a.name); !v.isEmpty())
        o["name"] = v;
    if (const QString v = line(a.details); !v.isEmpty())
        o["details"] = v;
    if (const QString v = line(a.state); !v.isEmpty())
        o["state"] = v;
    if (a.start > 0)
        o["timestamps"] = QJsonObject{{"start", a.start}};
    QJsonObject assets;
    const auto put = [&assets](const char *k, const QString &v) {
        if (!v.trimmed().isEmpty())
            assets[k] = v.trimmed();
    };
    put("large_image", a.largeImage);
    put("large_text", line(a.largeText));
    put("small_image", a.smallImage);
    put("small_text", line(a.smallText));
    if (!assets.isEmpty())
        o["assets"] = assets;
    QJsonArray buttons;
    for (const auto &[label, url] : {std::pair{a.button1, a.url1}, std::pair{a.button2, a.url2}})
        if (!label.trimmed().isEmpty() && (url.startsWith("https://") || url.startsWith("http://")))
            buttons.append(QJsonObject{{"label", label.trimmed().left(32)}, {"url", url}});
    if (!buttons.isEmpty())
        o["buttons"] = buttons;
    if (a.partyMax > 0 && a.partySize > 0)
        o["party"] = QJsonObject{{"id", "uwm"}, {"size", QJsonArray{a.partySize, qMax(a.partySize, a.partyMax)}}};
    return {{"pid", pid}, {"activity", o}};
}

void DiscordRpc::setClientId(const QString &id)
{
    if (id == m_clientId)
        return;
    m_clientId = id;
    if (m_state != State::Off) {
        m_socket.abort();
        m_state = State::Off;
    }
}

void DiscordRpc::show(const DiscordActivity &activity)
{
    m_pending = activityJson(activity, QCoreApplication::applicationPid());
    m_wanted = true;
    if (m_clientId.isEmpty()) {
        setState(State::Refused, tr_("Нужен ID приложения Discord, это 17–20 цифр"));
        return;
    }
    if (m_state == State::Ready) {
        send();
        return;
    }
    if (m_state == State::Connecting)
        return;
    m_retry.start();
    m_candidates = socketPaths();
    connectNext();
}

void DiscordRpc::hide()
{
    m_wanted = false;
    m_retry.stop();
    if (m_state == State::Ready) {
        m_pending = {{"pid", QCoreApplication::applicationPid()}, {"activity", QJsonValue::Null}};
        send();
        m_socket.flush();
        m_socket.disconnectFromServer();
    } else {
        m_socket.abort();
    }
    setState(State::Off);
}

void DiscordRpc::connectNext()
{
    m_socket.abort();
    if (m_candidates.isEmpty()) {
        setState(State::NoClient, tr_("Discord не запущен. Статус появится сам, когда он запустится."));
        return;
    }
    setState(State::Connecting);
    const QString path = m_candidates.takeFirst();
    // From the event loop: an error signal may arrive inside connectToServer().
    QTimer::singleShot(0, this, [this, path] { m_socket.connectToServer(path); });
}

void DiscordRpc::send()
{
    m_socket.write(frame(1, {{"cmd", "SET_ACTIVITY"}, {"args", m_pending}, {"nonce", QString::number(++m_nonce)}}));
}

void DiscordRpc::read()
{
    m_buffer += m_socket.readAll();
    while (m_buffer.size() >= 8) {
        const quint32 op = qFromLittleEndian<quint32>(m_buffer.constData()), len = qFromLittleEndian<quint32>(m_buffer.constData() + 4);
        if (len > 4u << 20) {
            m_socket.abort();
            setState(State::Refused, tr_("Непонятный ответ Discord"));
            return;
        }
        if (m_buffer.size() < 8 + qsizetype(len))
            return;
        const QJsonObject body = QJsonDocument::fromJson(m_buffer.mid(8, len)).object();
        m_buffer.remove(0, 8 + len);
        if (op == 3) {
            m_socket.write(frame(4, body));
        } else if (op == 2) {
            m_socket.abort();
            setState(State::Refused, tr_("Discord отказал: %1", body["message"].toString()));
            return;
        } else if (body["evt"] == "READY") {
            m_user = body["data"].toObject()["user"].toObject()["username"].toString();
            setState(State::Ready);
            send();
        } else if (body["evt"] == "ERROR") {
            m_error = tr_("Discord отказал: %1", body["data"].toObject()["message"].toString());
            emit stateChanged();
        } else if (!m_error.isEmpty()) {
            m_error.clear();
            emit stateChanged();
        }
    }
}

void DiscordRpc::setState(State s, const QString &error)
{
    m_state = s;
    m_error = error;
    emit stateChanged();
}
