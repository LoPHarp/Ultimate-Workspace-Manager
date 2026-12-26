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
            {"midDb", midDb}, {"trebleDb", trebleDb}, {"compress", compress},
            {"bassHz", bassHz}, {"midHz", midHz}, {"midQ", midQ}, {"trebleHz", trebleHz}, {"gateHoldMs", gateHoldMs}, {"compDb", compDb},
            {"attackMs", attackMs}, {"releaseMs", releaseMs}};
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
    s.bassHz = std::clamp(o["bassHz"].toDouble(180), 60.0, 500.0);
    s.midHz = std::clamp(o["midHz"].toDouble(1800), 300.0, 5000.0);
    s.midQ = std::clamp(o["midQ"].toDouble(0.9), 0.3, 6.0);
    s.trebleHz = std::clamp(o["trebleHz"].toDouble(5500), 2500.0, 14000.0);
    s.gateHoldMs = std::clamp(o["gateHoldMs"].toDouble(200), 0.0, 1000.0);
    s.compDb = std::clamp(o["compDb"].toDouble(-18.4), -48.0, 0.0);
    s.attackMs = std::clamp(o["attackMs"].toDouble(1), 0.2, 50.0);
    s.releaseMs = std::clamp(o["releaseMs"].toDouble(52), 10.0, 500.0);
    return s;
}

QList<MicSettings> MicSettings::presets()
{
    return {
        {"discord", "Discord", 8, true, 90, -48, -2, 2, 3, 0.5},
        {"telegram", "Telegram", 12, true, 110, -45, -4, 3, 2, 0.6},
        {"clean", "Чистый голос", 4, true, 80, -90, 1, 0, 2, 0.25},
        {"record", "Запись", 0, false, 60, -90, 0, 0, 0, 0.0},
        {"studio", "Подкаст", 9, true, 75, -55, 2, -1.5, 2.5, 0.55, 140, 450, 1.1, 8000, 250, -24, 4, 120},
        {"stream", "Стрим", 12, true, 95, -46, 1, 2.5, 3.5, 0.7, 160, 2800, 1.0, 6500, 220, -26, 2, 80},
        {"noisy", "Шумная комната", 8, true, 140, -38, -3, 3, 0, 0.5, 200, 2200, 0.9, 5500, 120, -22, 1, 60},
        {"quiet", "Тихий микрофон", 20, true, 90, -55, 0, 2, 2, 0.6, 180, 1800, 0.9, 5500, 300, -34, 2, 100},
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
    m_bass.shelf(s.bassHz, s.bassDb, false);
    m_mid.peak(s.midHz, s.midQ, s.midDb);
    m_treble.shelf(s.trebleHz, s.trebleDb, true);
    // one-pole coefficients per sample
    m_attack = float(std::min(1.0, 1000.0 / (std::max(0.2, s.attackMs) * kRate)));
    m_release = float(std::min(1.0, 1000.0 / (std::max(1.0, s.releaseMs) * kRate) * 1.04));
}

double MicDsp::Biquad::magnitudeDb(double hz) const
{
    const std::complex<double> z = std::polar(1.0, -2 * std::numbers::pi * hz / kRate);
    return 20 * std::log10(std::abs((b0 + b1 * z + b2 * z * z) / (1.0 + a1 * z + a2 * z * z)) + 1e-9);
}

std::vector<double> MicDsp::response(const MicSettings &s, const std::vector<double> &hz)
{
    Biquad f[5];
    if (s.lowCutHz > 0) {
        f[0].highpass(s.lowCutHz, 0.541);
        f[1].highpass(s.lowCutHz, 1.307);
    }
    f[2].shelf(s.bassHz, s.bassDb, false);
    f[3].peak(s.midHz, s.midQ, s.midDb);
    f[4].shelf(s.trebleHz, s.trebleDb, true);
    std::vector<double> out;
    for (const double h : hz) {
        double db = 0;
        for (const Biquad &b : f)
            db += b.magnitudeDb(h);
        out.push_back(db);
    }
    return out;
}

bool MicSettings::autoTune(std::vector<float> silence, std::vector<float> voice, double *noiseDb, double *voiceDb)
{
    if (silence.size() < 10 || voice.size() < 10)
        return false;
    std::sort(silence.begin(), silence.end());
    std::sort(voice.begin(), voice.end());
    const auto at = [](const std::vector<float> &v, double part) { return double(v[size_t(part * double(v.size() - 1))]); };
    // the noise: what the room stays below most of the time; the voice: its loud half, pauses between words left out
    const double noise = at(silence, 0.9), loud = at(voice, 0.75);
    if (noiseDb)
        *noiseDb = noise;
    if (voiceDb)
        *voiceDb = loud;
    if (loud < noise + 8 || loud < -65)
        return false;
    denoise = noise > -68;
    lowCutHz = noise > -45 ? 120 : 85;
    gateDb = std::round(std::clamp(std::min(noise + (denoise ? 3 : 7), loud - 14), -75.0, -30.0));
    compress = 0.5;
    compDb = std::round(std::clamp(loud + 4, -40.0, -8.0));
    gainDb = std::round(std::clamp(-18 - loud - 1.5, 0.0, 30.0));
    attackMs = 2;
    releaseMs = 100;
    gateHoldMs = 250;
    return true;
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
            m_hold = int(m_s.gateHoldMs / 10) + 1;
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
    const float threshold = float(std::pow(10, m_s.compDb / 20)), ratio = 1 - 0.75f * amount;
    float squeeze = 1;
    for (int i = 0; i < kBlock; ++i) {
        float v = m_treble.run(m_mid.run(m_bass.run(x[i])));
        const float a = std::abs(v);
        m_env += (a - m_env) * (a > m_env ? m_attack : m_release);
        if (amount > 0 && m_env > threshold) {
            const float g = std::pow(m_env / threshold, ratio - 1);
            squeeze = std::min(squeeze, g);
            v *= g;
        }
        v *= gain * (1 + amount * 0.5f);
        // Soft limiter: straight up to 0.7, never above 1.
        const float m = std::abs(v);
        if (m > 0.7f)
            v = std::copysign(0.7f + 0.3f * std::tanh((m - 0.7f) / 0.3f), v);
        x[i] = v;
    }
    m_outDb = rmsDb(x, kBlock);
    m_reduction = -20 * std::log10(squeeze);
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
        t += QString("Filter %1: ON LSC Fc %3 Hz Gain %2 dB Q 0.707\n").arg(f++).arg(n(s.bassDb), n(s.bassHz));
    if (s.midDb != 0)
        t += QString("Filter %1: ON PK Fc %3 Hz Gain %2 dB Q %4\n").arg(f++).arg(n(s.midDb), n(s.midHz), n(s.midQ));
    if (s.trebleDb != 0)
        t += QString("Filter %1: ON HSC Fc %3 Hz Gain %2 dB Q 0.707\n").arg(f++).arg(n(s.trebleDb), n(s.trebleHz));
    if (s.denoise)
        t += "# RNNoise as a VST plugin, https://github.com/werman/noise-suppression-for-voice\nVSTPlugin: Library rnnoise_mono.dll\n";
    return t;
}

}
