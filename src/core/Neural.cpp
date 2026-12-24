#include "Neural.h"

#include <QDataStream>
#include <QIODevice>
#include <algorithm>
#include <cmath>
#include <numbers>

Neural::Neural(const std::vector<int> &layers, Act act, Loss loss, quint32 seed) : m_layers(layers), m_act(act), m_loss(loss)
{
    std::mt19937 rng(seed);
    for (size_t l = 0; l + 1 < layers.size(); ++l) {
        const int in = layers[l], out = layers[l + 1];
        const float scale = act == Act::Relu ? std::sqrt(2.f / float(in)) : std::sqrt(2.f / float(in + out));
        std::normal_distribution<float> d(0, scale);
        std::vector<float> w(size_t(out) * size_t(in + 1));
        for (int i = 0; i < out; ++i)
            for (int j = 0; j < in; ++j)
                w[size_t(i) * size_t(in + 1) + size_t(j)] = d(rng);
        // Two inputs in -1..1 are too weak for tanh: start with steeper, shifted neurons.
        if (l == 0 && in == 2 && act != Act::Relu)
            for (int i = 0; i < out; ++i) {
                float *row = &w[size_t(i) * 3];
                row[0] *= 4;
                row[1] *= 4;
                row[2] = d(rng) * 2;
            }
        m_m.emplace_back(w.size());
        m_v.emplace_back(w.size());
        m_g.emplace_back(w.size());
        m_w.push_back(std::move(w));
    }
    for (int n : layers) {
        m_out.emplace_back(size_t(n));
        m_delta.emplace_back(size_t(n));
    }
}

float Neural::activate(float v) const
{
    switch (m_act) {
    case Act::Tanh: return std::tanh(v);
    case Act::Relu: return v > 0 ? v : 0.f;
    case Act::Sigmoid: return 1.f / (1.f + std::exp(-v));
    }
    return v;
}

float Neural::slope(float o) const
{
    switch (m_act) {
    case Act::Tanh: return 1 - o * o;
    case Act::Relu: return o > 0 ? 1.f : 0.f;
    case Act::Sigmoid: return o * (1 - o);
    }
    return 1;
}

const std::vector<float> &Neural::forward(const float *x)
{
    std::copy(x, x + m_layers[0], m_out[0].begin());
    for (size_t l = 0; l < m_w.size(); ++l) {
        const int in = m_layers[l], out = m_layers[l + 1];
        const bool last = l + 1 == m_w.size();
        const float *w = m_w[l].data();
        const float *a = m_out[l].data();
        for (int i = 0; i < out; ++i, w += in + 1) {
            float s = w[in];
            for (int j = 0; j < in; ++j)
                s += w[j] * a[j];
            m_out[l + 1][size_t(i)] = last ? s : activate(s);
        }
    }
    auto &o = m_out.back();
    if (m_loss == Loss::Binary) {
        for (float &v : o)
            v = 1.f / (1.f + std::exp(-v));
    } else {
        const float top = *std::max_element(o.begin(), o.end());
        float sum = 0;
        for (float &v : o)
            sum += v = std::exp(v - top);
        for (float &v : o)
            v /= sum;
    }
    return o;
}

float Neural::train(const float *xs, const int *labels, int batch, float rate, float l2)
{
    for (auto &g : m_g)
        std::fill(g.begin(), g.end(), 0.f);
    double loss = 0;
    const int inputs = m_layers[0];
    for (int b = 0; b < batch; ++b) {
        const auto &o = forward(xs + b * inputs);
        auto &d = m_delta.back();
        if (m_loss == Loss::Binary) {
            const float y = float(labels[b]), p = std::clamp(o[0], 1e-6f, 1 - 1e-6f);
            d[0] = o[0] - y;
            loss -= y > 0.5f ? std::log(p) : std::log(1 - p);
        } else {
            for (size_t i = 0; i < d.size(); ++i)
                d[i] = o[i] - (int(i) == labels[b] ? 1.f : 0.f);
            loss -= std::log(std::max(o[size_t(labels[b])], 1e-7f));
        }
        for (int l = int(m_w.size()) - 1; l >= 0; --l) {
            const int in = m_layers[size_t(l)], out = m_layers[size_t(l) + 1];
            const float *a = m_out[size_t(l)].data();
            auto &below = m_delta[size_t(l)];
            if (l > 0)
                std::fill(below.begin(), below.end(), 0.f);
            const float *w = m_w[size_t(l)].data();
            float *g = m_g[size_t(l)].data();
            for (int i = 0; i < out; ++i, w += in + 1, g += in + 1) {
                const float e = m_delta[size_t(l) + 1][size_t(i)];
                if (e == 0)
                    continue;
                for (int j = 0; j < in; ++j)
                    g[j] += e * a[j];
                g[in] += e;
                if (l > 0)
                    for (int j = 0; j < in; ++j)
                        below[size_t(j)] += e * w[j];
            }
            if (l > 0)
                for (int j = 0; j < in; ++j)
                    below[size_t(j)] *= slope(a[j]);
        }
    }
    ++m_step;
    constexpr float b1 = 0.9f, b2 = 0.999f;
    const float fix = rate * std::sqrt(1 - std::pow(b2, float(m_step))) / (1 - std::pow(b1, float(m_step)));
    for (size_t l = 0; l < m_w.size(); ++l)
        for (size_t i = 0; i < m_w[l].size(); ++i) {
            const float g = m_g[l][i] / float(batch) + l2 * m_w[l][i];
            m_m[l][i] = b1 * m_m[l][i] + (1 - b1) * g;
            m_v[l][i] = b2 * m_v[l][i] + (1 - b2) * g * g;
            m_w[l][i] -= fix * m_m[l][i] / (std::sqrt(m_v[l][i]) + 1e-8f);
        }
    return float(loss / batch);
}

qint64 Neural::parameters() const
{
    qint64 n = 0;
    for (const auto &w : m_w)
        n += qint64(w.size());
    return n;
}

QByteArray Neural::save() const
{
    QByteArray out;
    QDataStream s(&out, QIODevice::WriteOnly);
    s.setFloatingPointPrecision(QDataStream::SinglePrecision);
    s << quint32(0x4e4e5531) << quint8(m_act) << quint8(m_loss) << quint8(m_layers.size());
    for (int n : m_layers)
        s << qint32(n);
    for (const auto &w : m_w) {
        float top = 1e-9f;
        for (float v : w)
            top = std::max(top, std::abs(v));
        s << top / 127.f;
        for (float v : w)
            s << qint8(std::lround(v / top * 127.f));
    }
    return out;
}

Neural Neural::load(const QByteArray &bytes)
{
    QDataStream s(bytes);
    s.setFloatingPointPrecision(QDataStream::SinglePrecision);
    quint32 magic = 0;
    quint8 act = 0, loss = 0, count = 0;
    s >> magic >> act >> loss >> count;
    if (magic != 0x4e4e5531 || count < 2 || count > 12)
        return {};
    std::vector<int> layers;
    for (int i = 0; i < count; ++i) {
        qint32 n = 0;
        s >> n;
        if (n < 1 || n > 4096)
            return {};
        layers.push_back(n);
    }
    Neural net(layers, Act(act), Loss(loss));
    for (auto &w : net.m_w) {
        float scale = 0;
        s >> scale;
        for (float &v : w) {
            qint8 q = 0;
            s >> q;
            v = float(q) * scale;
        }
    }
    return s.status() == QDataStream::Ok ? net : Neural();
}

namespace dataset {

std::vector<Point> make(const QString &kind, int count, float noise, quint32 seed)
{
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> u(0, 1);
    std::normal_distribution<float> g(0, 1);
    std::vector<Point> out;
    constexpr float pi = std::numbers::pi_v<float>;
    for (int i = 0; i < count; ++i) {
        const int c = i % 2;
        float x = 0, y = 0;
        if (kind == "xor") {
            x = (u(rng) * 0.8f + 0.1f) * (u(rng) < 0.5f ? -1.f : 1.f);
            y = (u(rng) * 0.8f + 0.1f) * ((x > 0) == (c == 0) ? 1.f : -1.f);
        } else if (kind == "spiral") {
            const float t = float(i / 2) / float(count / 2), a = t * 3.f * pi + (c ? pi : 0.f);
            x = t * 0.92f * std::sin(a);
            y = t * 0.92f * std::cos(a);
        } else if (kind == "moons") {
            const float a = u(rng) * pi;
            x = c ? 0.27f + 0.55f * std::cos(a) : -0.27f + 0.55f * std::cos(a);
            y = c ? 0.18f - 0.6f * std::sin(a) : -0.18f + 0.6f * std::sin(a);
        } else if (kind == "islands") {
            static constexpr float at[6][2] = {{-0.6f, 0.6f}, {0.05f, 0.65f}, {0.65f, 0.4f}, {-0.65f, -0.2f}, {0.1f, -0.05f}, {0.45f, -0.65f}};
            const int k = i % 6;
            x = at[k][0] + g(rng) * 0.1f;
            y = at[k][1] + g(rng) * 0.1f;
            out.push_back({x + g(rng) * noise * 0.2f, y + g(rng) * noise * 0.2f, k % 2});
            continue;
        } else {
            const float r = c ? 0.62f + u(rng) * 0.28f : u(rng) * 0.4f, a = u(rng) * 2 * pi;
            x = r * std::cos(a);
            y = r * std::sin(a);
        }
        out.push_back({x + g(rng) * noise * 0.2f, y + g(rng) * noise * 0.2f, c});
    }
    return out;
}

}

std::vector<float> centreDigit(const std::vector<float> &ink, int width, int height)
{
    std::vector<float> out(28 * 28);
    int x0 = width, y0 = height, x1 = -1, y1 = -1;
    const auto at = [&](int x, int y) { return x < 0 || y < 0 || x >= width || y >= height ? 0.f : ink[size_t(y) * size_t(width) + size_t(x)]; };
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            if (at(x, y) > 0.1f) {
                x0 = std::min(x0, x);
                x1 = std::max(x1, x);
                y0 = std::min(y0, y);
                y1 = std::max(y1, y);
            }
    if (x1 < 0)
        return out;
    const float side = float(std::max(x1 - x0, y1 - y0) + 1), scale = side / 20.f;
    double sum = 0, mx = 0, my = 0;
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            sum += at(x, y);
            mx += double(at(x, y)) * x;
            my += double(at(x, y)) * y;
        }
    const float cx = float(mx / sum) + 0.5f, cy = float(my / sum) + 0.5f;
    // Area average: a thick stroke on a big canvas must stay smooth after shrinking.
    const int n = std::max(1, int(std::ceil(scale)));
    for (int j = 0; j < 28; ++j)
        for (int i = 0; i < 28; ++i) {
            float v = 0;
            for (int b = 0; b < n; ++b)
                for (int a = 0; a < n; ++a)
                    v += at(int(std::floor(cx + (float(i) - 14 + (float(a) + 0.5f) / float(n)) * scale)), int(std::floor(cy + (float(j) - 14 + (float(b) + 0.5f) / float(n)) * scale)));
            out[size_t(j) * 28 + size_t(i)] = v / float(n * n);
        }
    return out;
}
