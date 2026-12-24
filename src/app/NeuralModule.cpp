#include "NeuralModule.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <cmath>
#include <random>

static constexpr int kField = 72;

NeuralModule::NeuralModule(QNetworkAccessManager *net, QObject *parent) : Module("neural", parent), m_http(net)
{
    m_timer.setInterval(16);
    connect(&m_timer, &QTimer::timeout, this, &NeuralModule::step);
    QFile f(":/data/digits.nn");
    if (f.open(QIODevice::ReadOnly))
        m_digits = Neural::load(f.readAll());
    m_field = QImage(kField, kField, QImage::Format_RGB32);
    reset();
}

QString NeuralModule::line() const
{
    if (m_running)
        return tr_("Учится, точность %1%", qRound(m_accuracy * 100));
    if (!m_models.isEmpty())
        return tr_("Локальная модель: %1", model());
    return digitsReady() ? tr_("Распознаёт цифры, учится на глазах") : tr_("Готова к обучению");
}

QVariantList NeuralModule::hidden() const
{
    QVariantList l;
    for (int n : m_hidden)
        l.append(n);
    return l;
}

void NeuralModule::setHidden(const QVariantList &sizes)
{
    m_hidden.clear();
    for (const QVariant &v : sizes)
        if (m_hidden.size() < 5)
            m_hidden.push_back(std::clamp(v.toInt(), 1, 16));
    rebuild();
}

void NeuralModule::setData(const QString &kind)
{
    m_kind = kind;
    reset();
}

void NeuralModule::setNoise(double v)
{
    m_noise = std::clamp(v, 0.0, 0.5);
    reset();
}

void NeuralModule::setAct(int a)
{
    m_act = std::clamp(a, 0, 2);
    rebuild();
}

void NeuralModule::setRate(double r)
{
    m_rate = r;
    emit setupChanged();
}

void NeuralModule::reset()
{
    m_points = dataset::make(m_kind, 420, float(m_noise), quint32(std::random_device{}()));
    rebuild();
}

void NeuralModule::rebuild()
{
    std::vector<int> layers{2};
    layers.insert(layers.end(), m_hidden.begin(), m_hidden.end());
    layers.push_back(1);
    m_net = Neural(layers, Neural::Act(m_act), Neural::Loss::Binary, quint32(std::random_device{}()));
    m_steps = 0;
    m_curve.clear();
    measure();
    emit setupChanged();
    emit learned();
}

void NeuralModule::setRunning(bool on)
{
    if (m_running == on)
        return;
    m_running = on;
    if (on) {
        m_timer.start();
    } else {
        m_timer.stop();
        say(Journal::Info, tr_("Сеть обучена до %1% за %2 шагов", qRound(m_accuracy * 100), m_steps));
    }
    emit runningChanged();
    emit stateChanged();
}

void NeuralModule::step()
{
    static std::mt19937 rng(7);
    constexpr int kBatch = 32;
    float xs[kBatch * 2];
    int labels[kBatch];
    // Eight small batches per frame: fast enough to watch, light for the processor.
    for (int k = 0; k < 8; ++k) {
        for (int i = 0; i < kBatch; ++i) {
            const auto &p = m_points[rng() % m_points.size()];
            xs[i * 2] = p.x;
            xs[i * 2 + 1] = p.y;
            labels[i] = p.label;
        }
        m_net.train(xs, labels, kBatch, float(m_rate));
        ++m_steps;
    }
    measure();
    emit learned();
    if (m_steps % 400 == 0)
        emit stateChanged();
}

void NeuralModule::measure()
{
    double loss = 0;
    int right = 0;
    for (const auto &p : m_points) {
        const float x[2] = {p.x, p.y};
        const float y = std::clamp(m_net.forward(x)[0], 1e-6f, 1 - 1e-6f);
        loss -= p.label ? std::log(y) : std::log(1 - y);
        right += (y > 0.5f) == (p.label == 1);
    }
    m_loss = loss / double(m_points.size());
    m_accuracy = double(right) / double(m_points.size());
    m_curve.append(m_loss);
    if (m_curve.size() > 400) {  // keep the whole story, thin it out
        QVariantList half;
        for (qsizetype i = 0; i < m_curve.size(); i += 2)
            half.append(m_curve[i]);
        m_curve = half;
    }
    // Decision map: magenta for one class, cyan for the other, dark in between.
    for (int j = 0; j < kField; ++j) {
        auto *line = reinterpret_cast<QRgb *>(m_field.scanLine(j));
        for (int i = 0; i < kField; ++i) {
            const float x[2] = {(float(i) + 0.5f) / kField * 2.4f - 1.2f, 1.2f - (float(j) + 0.5f) / kField * 2.4f};
            const float v = m_net.forward(x)[0] * 2 - 1;
            const float k = std::pow(std::fabs(v), 0.8f) * 0.62f;
            const float r = v > 0 ? 255 : 38, g = v > 0 ? 77 : 214, b = v > 0 ? 143 : 224;
            line[i] = qRgb(int(15 + (r - 15) * k), int(17 + (g - 17) * k), int(31 + (b - 31) * k));
        }
    }
}

// ---------------------------------------------------------------- digits

void NeuralModule::readDigit(const QImage &image)
{
    if (!digitsReady())
        return;
    const QImage g = image.convertToFormat(QImage::Format_Grayscale8);
    std::vector<float> ink(size_t(g.width()) * size_t(g.height()));
    float sum = 0;
    for (int y = 0; y < g.height(); ++y)
        for (int x = 0; x < g.width(); ++x)
            sum += ink[size_t(y) * size_t(g.width()) + size_t(x)] = float(g.constScanLine(y)[x]) / 255;
    m_chances.clear();
    m_digit = -1;
    if (sum > 3) {
        const auto x = centreDigit(ink, g.width(), g.height());
        const auto &p = m_digits.forward(x.data());
        float best = 0;
        for (int i = 0; i < 10; ++i) {
            m_chances.append(double(p[size_t(i)]));
            if (p[size_t(i)] > best) {
                best = p[size_t(i)];
                m_digit = i;
            }
        }
    }
    emit digitChanged();
}

// ---------------------------------------------------------------- chat

void NeuralModule::setServer(const QString &url)
{
    remember("neural.server", url.trimmed());
    m_models.clear();
    emit chatChanged();
    findModels();
}

void NeuralModule::setModel(const QString &m)
{
    remember("neural.model", m);
    emit chatChanged();
    emit stateChanged();
}

void NeuralModule::findModels()
{
    QNetworkRequest req(QUrl(server() + "/v1/models"));
    req.setTransferTimeout(4000);
    QNetworkReply *r = m_http->get(req);
    connect(r, &QNetworkReply::finished, this, [this, r] {
        r->deleteLater();
        m_models.clear();
        for (const auto &m : QJsonDocument::fromJson(r->readAll()).object()["data"].toArray())
            m_models.append(m.toObject()["id"].toString());
        m_error = r->error() != QNetworkReply::NoError ? tr_("На %1 никто не отвечает. Запустите Ollama, LM Studio или llama.cpp.", server())
                  : m_models.isEmpty()                 ? tr_("Сервер отвечает, но моделей нет. Скачайте любую: ollama pull qwen3:4b")
                                                       : QString();
        if (!m_models.isEmpty() && !m_models.contains(model()))
            remember("neural.model", m_models[0]);
        emit chatChanged();
        emit stateChanged();
    });
}

void NeuralModule::ask(const QString &text)
{
    if (text.trimmed().isEmpty() || answering())
        return;
    m_messages.append(QVariantMap{{"role", "user"}, {"content", text.trimmed()}});
    QJsonArray history;
    for (const QVariant &m : std::as_const(m_messages))
        history.append(QJsonObject{{"role", m.toMap()["role"].toString()}, {"content", m.toMap()["content"].toString()}});
    m_messages.append(QVariantMap{{"role", "assistant"}, {"content", ""}});

    QNetworkRequest req(QUrl(server() + "/v1/chat/completions"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    m_stream.clear();
    m_reply = m_http->post(req, QJsonDocument(QJsonObject{{"model", model()}, {"messages", history}, {"stream", true}}).toJson());
    QNetworkReply *r = m_reply;
    connect(r, &QNetworkReply::readyRead, this, [this, r] {
        m_stream += r->readAll();
        qsizetype nl;
        QString added;
        while ((nl = m_stream.indexOf('\n')) >= 0) {
            const QByteArray line = m_stream.left(nl).trimmed();
            m_stream.remove(0, nl + 1);
            if (line.startsWith("data:"))
                added += QJsonDocument::fromJson(line.mid(5).trimmed()).object()["choices"].toArray().at(0).toObject()["delta"].toObject()["content"].toString();
        }
        if (added.isEmpty() || m_messages.isEmpty())
            return;
        QVariantMap last = m_messages.last().toMap();
        last["content"] = last["content"].toString() + added;
        m_messages.last() = last;
        emit messagesChanged();
    });
    connect(r, &QNetworkReply::finished, this, [this, r] {
        r->deleteLater();
        m_reply.clear();
        if (r->error() != QNetworkReply::NoError && r->error() != QNetworkReply::OperationCanceledError) {
            m_error = tr_("Модель не ответила: %1", r->errorString());
            if (!m_messages.isEmpty() && m_messages.last().toMap()["content"].toString().isEmpty())
                m_messages.removeLast();
            emit chatChanged();
        }
        emit messagesChanged();
    });
    emit messagesChanged();
}

void NeuralModule::stop()
{
    if (m_reply)
        m_reply->abort();
}

void NeuralModule::clearChat()
{
    stop();
    m_messages.clear();
    emit messagesChanged();
}
