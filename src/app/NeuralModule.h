#pragma once

#include "Module.h"
#include "Neural.h"

#include <QImage>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QNetworkReply>

// Plan item 16: a network that learns before your eyes, a digit reader trained with the same
// engine, and a chat with a language model on this computer.
class NeuralModule : public Module
{
    Q_OBJECT
    // playground
    Q_PROPERTY(QString data READ data WRITE setData NOTIFY setupChanged)
    Q_PROPERTY(double noise READ noise WRITE setNoise NOTIFY setupChanged)
    Q_PROPERTY(QVariantList hidden READ hidden NOTIFY setupChanged)
    Q_PROPERTY(int act READ act WRITE setAct NOTIFY setupChanged)
    Q_PROPERTY(double rate READ rate WRITE setRate NOTIFY setupChanged)
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    Q_PROPERTY(int steps READ steps NOTIFY learned)
    Q_PROPERTY(double loss READ loss NOTIFY learned)
    Q_PROPERTY(double accuracy READ accuracy NOTIFY learned)
    Q_PROPERTY(QVariantList curve READ curve NOTIFY learned)
    Q_PROPERTY(int parameters READ parameters NOTIFY setupChanged)
    // digits
    Q_PROPERTY(bool digitsReady READ digitsReady CONSTANT)
    Q_PROPERTY(QVariantList chances READ chances NOTIFY digitChanged)
    Q_PROPERTY(int digit READ digit NOTIFY digitChanged)
    // chat
    Q_PROPERTY(QString server READ server WRITE setServer NOTIFY chatChanged)
    Q_PROPERTY(QStringList models READ models NOTIFY chatChanged)
    Q_PROPERTY(QString model READ model WRITE setModel NOTIFY chatChanged)
    Q_PROPERTY(QVariantList messages READ messages NOTIFY messagesChanged)
    Q_PROPERTY(bool answering READ answering NOTIFY messagesChanged)
    Q_PROPERTY(QString chatError READ chatError NOTIFY chatChanged)

public:
    explicit NeuralModule(QNetworkAccessManager *net, QObject *parent);

    QString lamp() const override { return m_running || m_models.size() ? "on" : "off"; }
    QString line() const override;

    QString data() const { return m_kind; }
    void setData(const QString &kind);
    double noise() const { return m_noise; }
    void setNoise(double v);
    QVariantList hidden() const;
    int act() const { return m_act; }
    void setAct(int a);
    double rate() const { return m_rate; }
    void setRate(double r);
    bool running() const { return m_running; }
    void setRunning(bool on);
    int steps() const { return m_steps; }
    double loss() const { return m_loss; }
    double accuracy() const { return m_accuracy; }
    QVariantList curve() const { return m_curve; }
    int parameters() const { return int(m_net.parameters()); }

    Q_INVOKABLE void setHidden(const QVariantList &sizes);
    Q_INVOKABLE void reset();
    Q_INVOKABLE void step();

    bool digitsReady() const { return !m_digits.empty(); }
    QVariantList chances() const { return m_chances; }
    int digit() const { return m_digit; }
    // Called by the drawing item with the ink of the canvas.
    void readDigit(const QImage &ink);

    QString server() const { return setting("neural.server", "http://localhost:11434").toString(); }
    void setServer(const QString &url);
    QStringList models() const { return m_models; }
    QString model() const { return setting("neural.model").toString(); }
    void setModel(const QString &m);
    QVariantList messages() const { return m_messages; }
    bool answering() const { return !m_reply.isNull(); }
    QString chatError() const { return m_error; }
    Q_INVOKABLE void findModels();
    Q_INVOKABLE void ask(const QString &text);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void clearChat();

    // for the painted items
    Neural &net() { return m_net; }
    const std::vector<dataset::Point> &points() const { return m_points; }
    const QImage &field() const { return m_field; }

signals:
    void setupChanged();
    void runningChanged();
    void learned();
    void digitChanged();
    void chatChanged();
    void messagesChanged();

private:
    void rebuild();
    void measure();

    Neural m_net, m_digits;
    std::vector<dataset::Point> m_points;
    std::vector<int> m_hidden{12, 12};
    QImage m_field;
    QTimer m_timer;
    QString m_kind = "spiral";
    double m_noise = 0.12, m_rate = 0.01, m_loss = 0, m_accuracy = 0;
    int m_act = 0, m_steps = 0;
    bool m_running = false;
    QVariantList m_curve;

    QVariantList m_chances;
    int m_digit = -1;

    QNetworkAccessManager *m_http;
    QPointer<QNetworkReply> m_reply;
    QByteArray m_stream;
    QStringList m_models;
    QVariantList m_messages;
    QString m_error;
};
