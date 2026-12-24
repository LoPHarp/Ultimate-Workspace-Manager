#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <memory>
#include <vector>

struct MicSettings
{
    QString id, name;
    double gainDb = 0;       // boost
    bool denoise = true;     // RNNoise, when the library is there
    double lowCutHz = 80;    // 0 = off
    double gateDb = -50;     // below that the microphone is silent; -90 = off
    double bassDb = 0, midDb = 0, trebleDb = 0;
    double compress = 0.3;   // 0..1

    QJsonObject toJson() const;
    static MicSettings fromJson(const QJsonObject &o);
    static QList<MicSettings> presets();
};

// Mono 48 kHz, blocks of 480 samples: low cut -> denoise -> gate -> EQ -> compressor -> gain -> limiter
class MicDsp
{
public:
    static constexpr int kRate = 48000;
    static constexpr int kBlock = 480;

    MicDsp();
    ~MicDsp();

    static bool hasDenoiser();
    void setSettings(const MicSettings &s);
    void process(float *block);  // kBlock samples, -1..1

    float inputDb() const { return m_inDb; }
    float outputDb() const { return m_outDb; }
    bool gateOpen() const { return m_gate > 0.5f; }

private:
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        float run(float x)
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return float(y);
        }
        void set(double nb0, double nb1, double nb2, double a0, double na1, double na2);
        void highpass(double hz, double q);
        void peak(double hz, double q, double db);
        void shelf(double hz, double db, bool high);
    };

    MicSettings m_s;
    Biquad m_cut1, m_cut2, m_bass, m_mid, m_treble;
    void *m_rnn = nullptr;
    float m_gate = 0, m_env = 0, m_inDb = -90, m_outDb = -90;
    int m_hold = 0;
};

// log-spaced magnitude spectrum in dB for the picture on the page
std::vector<float> spectrumDb(const float *samples, int count, int bands, float lowHz = 60, float highHz = 16000, int rate = 48000);

namespace eqapo {

// config.txt of Equalizer APO with the same settings: this is what the Windows build writes.
QString config(const MicSettings &s, const QString &deviceName);

}
