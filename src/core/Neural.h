#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <random>
#include <vector>

// A small fully connected network written from scratch: forward, backward, Adam.
class Neural
{
public:
    enum class Act { Tanh, Relu, Sigmoid };
    enum class Loss { Binary, Softmax };

    Neural() = default;
    Neural(const std::vector<int> &layers, Act act, Loss loss, quint32 seed = 1);

    // Values of the output layer; layer activations stay available in out().
    const std::vector<float> &forward(const float *x);
    // One Adam step over a batch, returns mean loss. label: 0/1 or a class index.
    float train(const float *xs, const int *labels, int batch, float rate, float l2 = 0);

    const std::vector<int> &layers() const { return m_layers; }
    const std::vector<float> &out(int layer) const { return m_out[size_t(layer)]; }
    // Row-major [to][from], the last column is the bias.
    const std::vector<float> &weights(int layer) const { return m_w[size_t(layer)]; }
    float weight(int layer, int to, int from) const { return m_w[size_t(layer)][size_t(to) * size_t(m_layers[size_t(layer)] + 1) + size_t(from)]; }
    qint64 parameters() const;
    bool empty() const { return m_layers.empty(); }

    // Weights as int8 with one scale per layer.
    QByteArray save() const;
    static Neural load(const QByteArray &bytes);

private:
    float activate(float v) const;
    float slope(float out) const;

    std::vector<int> m_layers;
    Act m_act = Act::Tanh;
    Loss m_loss = Loss::Binary;
    std::vector<std::vector<float>> m_w, m_m, m_v, m_g, m_out, m_delta;
    int m_step = 0;
};

namespace dataset {

struct Point
{
    float x, y;
    int label;
};

// circles | xor | spiral | moons | islands
std::vector<Point> make(const QString &kind, int count, float noise, quint32 seed);

}

// 28x28 image centred the way the training set was: 20x20 box, centre of mass in the middle.
std::vector<float> centreDigit(const std::vector<float> &ink, int width, int height);
