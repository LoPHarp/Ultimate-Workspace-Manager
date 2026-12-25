#include "MicDsp.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>

#ifdef UWM_RNNOISE
#include <rnnoise.h>
#endif

QJsonObject MicSettings::toJson() const
{
    return {{"id", id}, {"name", name}, {"gainDb", gainDb}, {"denoise", denoise}, {"lowCutHz", lowCutHz}, {"gateDb", gateDb}, {"bassDb", bassDb},
            {"midDb", midDb}, {"trebleDb", trebleDb}, {"compress", compress}};
}

MicSettings MicSettings::fromJson(const QJsonObject &o)
{
    MicSettings s;
    s.id = o["id"].toString();
    s.name = o["name"].toString();
    s.gainDb = o["gainDb"].toDouble();
    s.denoise = o["denoise"].toBool(true);
    s.lowCutHz = o["lowCutHz"].toDouble(80);
    s.gateDb = o["gateDb"].toDouble(-50);
    s.bassDb = o["bassDb"].toDouble();
    s.midDb = o["midDb"].toDouble();
    s.trebleDb = o["trebleDb"].toDouble();
    s.compress = o["compress"].toDouble(0.3);
    return s;
}

QList<MicSettings> MicSettings::presets()
{
    return {
        {"discord", "Discord", 8, true, 90, -48, -2, 2, 3, 0.5},
        {"telegram", "Telegram", 12, true, 110, -45, -4, 3, 2, 0.6},
        {"clean", "Чистый голос", 4, true, 80, -90, 1, 0, 2, 0.25},
        {"record", "Запись", 0, false, 60, -90, 0, 0, 0, 0.0},
    };
}

void MicDsp::Biquad::set(double nb0, double nb1, double nb2, double a0, double na1, double na2)
{
    b0 = nb0 / a0;
    b1 = nb1 / a0;
    b2 = nb2 / a0;
    a1 = na1 / a0;
    a2 = na2 / a0;
}

void MicDsp::Biquad::highpass(double hz, double q)
{
    const double w = 2 * std::numbers::pi * hz / kRate, c = std::cos(w), a = std::sin(w) / (2 * q);
    set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a);
}

void MicDsp::Biquad::peak(double hz, double q, double db)
{
    const double g = std::pow(10, db / 40), w = 2 * std::numbers::pi * hz / kRate, c = std::cos(w), a = std::sin(w) / (2 * q);
    set(1 + a * g, -2 * c, 1 - a * g, 1 + a / g, -2 * c, 1 - a / g);
}

void MicDsp::Biquad::shelf(double hz, double db, bool high)
{
    const double g = std::pow(10, db / 40), w = 2 * std::numbers::pi * hz / kRate, c = std::cos(w), s = std::sin(w);
    const double a = s / 2 * std::sqrt(2.0), r = 2 * std::sqrt(g) * a, k = high ? -1 : 1;
    set(g * ((g + 1) - k * (g - 1) * c + r), k * 2 * g * ((g - 1) - k * (g + 1) * c), g * ((g + 1) - k * (g - 1) * c - r), (g + 1) + k * (g - 1) * c + r,
        -k * 2 * ((g - 1) + k * (g + 1) * c), (g + 1) + k * (g - 1) * c - r);
}

MicDsp::MicDsp()
{
#ifdef UWM_RNNOISE
    m_rnn = rnnoise_create(nullptr);
#endif
    setSettings({});
}

MicDsp::~MicDsp()
{
#ifdef UWM_RNNOISE
    rnnoise_destroy(static_cast<DenoiseState *>(m_rnn));
#endif
}

bool MicDsp::hasDenoiser()
{
#ifdef UWM_RNNOISE
    return true;
#else
    return false;
#endif
}

void MicDsp::setSettings(const MicSettings &s)
{
    m_s = s;
    if (s.lowCutHz > 0) {
        m_cut1.highpass(s.lowCutHz, 0.541);
        m_cut2.highpass(s.lowCutHz, 1.307);
    }
    m_bass.shelf(180, s.bassDb, false);
    m_mid.peak(1800, 0.9, s.midDb);
    m_treble.shelf(5500, s.trebleDb, true);
}

static float rmsDb(const float *x, int n)
{
    double e = 0;
    for (int i = 0; i < n; ++i)
        e += double(x[i]) * x[i];
    return float(std::max(-90.0, 10 * std::log10(e / n + 1e-12)));
}

void MicDsp::process(float *x)
{
    m_inDb = rmsDb(x, kBlock);
    if (m_s.lowCutHz > 0)
        for (int i = 0; i < kBlock; ++i)
            x[i] = m_cut2.run(m_cut1.run(x[i]));
#ifdef UWM_RNNOISE
    if (m_s.denoise && m_rnn) {
        // RNNoise works with 16-bit amplitudes.
        for (int i = 0; i < kBlock; ++i)
            x[i] *= 32768.f;
        rnnoise_process_frame(static_cast<DenoiseState *>(m_rnn), x, x);
        for (int i = 0; i < kBlock; ++i)
            x[i] /= 32768.f;
    }
#endif
    // Gate: opens at the threshold, holds 200 ms, closes softly.
    if (m_s.gateDb > -89) {
        if (rmsDb(x, kBlock) > m_s.gateDb)
            m_hold = 20;
        else if (m_hold > 0)
            --m_hold;
        const float target = m_hold > 0 ? 1.f : 0.f, step = target > m_gate ? 0.02f : 0.0004f;
        for (int i = 0; i < kBlock; ++i) {
            m_gate = target > m_gate ? std::min(target, m_gate + step) : std::max(target, m_gate - step);
            x[i] *= m_gate;
        }
    } else {
        m_gate = 1;
    }
    const float gain = float(std::pow(10, m_s.gainDb / 20)), amount = float(std::clamp(m_s.compress, 0.0, 1.0));
    const float threshold = 0.12f, ratio = 1 - 0.75f * amount;
    for (int i = 0; i < kBlock; ++i) {
        float v = m_treble.run(m_mid.run(m_bass.run(x[i])));
        const float a = std::abs(v);
        m_env = a > m_env ? m_env + (a - m_env) * 0.02f : m_env + (a - m_env) * 0.0004f;
        if (amount > 0 && m_env > threshold)
            v *= std::pow(m_env / threshold, ratio - 1);
        v *= gain * (1 + amount * 0.5f);
        // Soft limiter: straight up to 0.7, never above 1.
        const float m = std::abs(v);
        if (m > 0.7f)
            v = std::copysign(0.7f + 0.3f * std::tanh((m - 0.7f) / 0.3f), v);
        x[i] = v;
    }
    m_outDb = rmsDb(x, kBlock);
}

std::vector<float> spectrumDb(const float *samples, int count, int bands, float lowHz, float highHz, int rate)
{
    int n = 1;
    while (n * 2 <= count)
        n *= 2;
    std::vector<std::complex<float>> a(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i)
        a[size_t(i)] = samples[i] * (0.5f - 0.5f * std::cos(2 * std::numbers::pi_v<float> * float(i) / float(n)));
    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(a[size_t(i)], a[size_t(j)]);
    }
    for (int len = 2; len <= n; len <<= 1) {
        const std::complex<float> root = std::polar(1.f, -2 * std::numbers::pi_v<float> / float(len));
        for (int i = 0; i < n; i += len) {
            std::complex<float> w = 1;
            for (int k = 0; k < len / 2; ++k, w *= root) {
                const auto u = a[size_t(i + k)], v = a[size_t(i + k + len / 2)] * w;
                a[size_t(i + k)] = u + v;
                a[size_t(i + k + len / 2)] = u - v;
            }
        }
    }
    std::vector<float> out(size_t(bands), -100.f);
    for (int b = 0; b < bands; ++b) {
        const float f0 = lowHz * std::pow(highHz / lowHz, float(b) / float(bands)), f1 = lowHz * std::pow(highHz / lowHz, float(b + 1) / float(bands));
        const int i0 = std::clamp(int(f0 * float(n) / float(rate)), 1, n / 2 - 1), i1 = std::clamp(int(f1 * float(n) / float(rate)), i0, n / 2 - 1);
        float top = 0;
        for (int i = i0; i <= i1; ++i)
            top = std::max(top, std::abs(a[size_t(i)]));
        out[size_t(b)] = 20 * std::log10(top * 4 / float(n) + 1e-6f);
    }
    return out;
}

namespace eqapo {

QString config(const MicSettings &s, const QString &deviceName)
{
    const auto n = [](double v) { return QString::number(v, 'f', 1); };
    QString t = "# Ultimate Workspace Manager: " + s.name + "\n";
    // Equalizer APO looks for every word of this line in the name of the device, and brackets are not in it.
    QString device = deviceName;
    for (const char c : {'(', ')', ';', ','})
        device.replace(QChar(c), ' ');
    device = device.simplified();
    t += "Device: " + (device.isEmpty() ? QStringLiteral("Microphone") : device) + "\nStage: capture\n";
    t += "Preamp: " + n(s.gainDb) + " dB\n";
    int f = 1;
    if (s.lowCutHz > 0)
        t += QString("Filter %1: ON HPQ Fc %2 Hz Q 0.707\n").arg(f++).arg(n(s.lowCutHz));
    if (s.bassDb != 0)
        t += QString("Filter %1: ON LSC Fc 180 Hz Gain %2 dB Q 0.707\n").arg(f++).arg(n(s.bassDb));
    if (s.midDb != 0)
        t += QString("Filter %1: ON PK Fc 1800 Hz Gain %2 dB Q 0.9\n").arg(f++).arg(n(s.midDb));
    if (s.trebleDb != 0)
        t += QString("Filter %1: ON HSC Fc 5500 Hz Gain %2 dB Q 0.707\n").arg(f++).arg(n(s.trebleDb));
    if (s.denoise)
        t += "# RNNoise as a VST plugin, https://github.com/werman/noise-suppression-for-voice\nVSTPlugin: Library rnnoise_mono.dll\n";
    return t;
}

}
