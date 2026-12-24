// Trains the digit network of the "Neural lab" page with our own engine.
// Usage: train_digits <folder with x_train.bin y_train.bin x_test.bin y_test.bin (MNIST, raw uint8)> <out.nn>
#include "Neural.h"

#include <QFile>
#include <QTextStream>
#include <cmath>
#include <numeric>
#include <random>

static QByteArray read(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

int main(int argc, char **argv)
{
    QTextStream out(stdout);
    if (argc < 3)
        return 1;
    const QString dir = QString::fromLocal8Bit(argv[1]);
    const QByteArray x = read(dir + "/x_train.bin"), y = read(dir + "/y_train.bin"), tx = read(dir + "/x_test.bin"), ty = read(dir + "/y_test.bin");
    const int n = int(y.size()), tn = int(ty.size());
    Neural net({784, 96, 48, 10}, Neural::Act::Relu, Neural::Loss::Softmax, 7);
    std::mt19937 rng(11);
    std::vector<int> order(static_cast<size_t>(n));
    std::iota(order.begin(), order.end(), 0);
    constexpr int batch = 64;
    std::vector<float> xs(size_t(batch) * 784);
    std::vector<int> ys(batch);
    const auto test = [&](Neural &m) {
        int right = 0;
        std::vector<float> v(784);
        for (int i = 0; i < tn; ++i) {
            for (int k = 0; k < 784; ++k)
                v[size_t(k)] = float(uchar(tx[qsizetype(i) * 784 + k])) / 255.f;
            const auto &o = m.forward(v.data());
            right += int(std::max_element(o.begin(), o.end()) - o.begin()) == ty[i];
        }
        return 100.0 * right / tn;
    };
    const int epochs = argc > 3 ? atoi(argv[3]) : 10;
    for (int e = 0; e < epochs; ++e) {
        std::shuffle(order.begin(), order.end(), rng);
        double loss = 0;
        const float rate = 0.0015f * std::pow(0.72f, float(e));
        for (int b = 0; b + batch <= n; b += batch) {
            for (int s = 0; s < batch; ++s) {
                const int id = order[size_t(b + s)];
                ys[size_t(s)] = y[id];
                // A mouse draws worse than a pen: random turn, size, slant and shift.
                std::uniform_real_distribution<float> u(-1, 1);
                const float a = u(rng) * 0.22f, k = 1 + u(rng) * 0.13f, sl = u(rng) * 0.18f, dx = u(rng) * 1.6f, dy = u(rng) * 1.6f;
                const float c = std::cos(a) * k, d = std::sin(a) * k;
                for (int j = 0; j < 28; ++j)
                    for (int i = 0; i < 28; ++i) {
                        const float px = float(i) - 13.5f + dx, py = float(j) - 13.5f + dy;
                        const float qx = c * px + (sl - d) * py + 13.5f, qy = d * px + c * py + 13.5f;
                        const int x0 = int(std::floor(qx)), y0 = int(std::floor(qy));
                        const float fx = qx - float(x0), fy = qy - float(y0);
                        const auto at = [&](int xx, int yy) {
                            return xx < 0 || yy < 0 || xx > 27 || yy > 27 ? 0.f : float(uchar(x[qsizetype(id) * 784 + yy * 28 + xx]));
                        };
                        xs[size_t(s) * 784 + size_t(j * 28 + i)] = ((at(x0, y0) * (1 - fx) + at(x0 + 1, y0) * fx) * (1 - fy)
                                                                   + (at(x0, y0 + 1) * (1 - fx) + at(x0 + 1, y0 + 1) * fx) * fy) / 255.f;
                    }
            }
            loss += double(net.train(xs.data(), ys.data(), batch, rate));
        }
        out << "epoch " << e + 1 << " loss " << loss / (n / batch) << " test " << test(net) << "%\n";
        out.flush();
    }
    QFile f(QString::fromLocal8Bit(argv[2]));
    if (!f.open(QIODevice::WriteOnly))
        return 1;
    f.write(net.save());
    Neural small = Neural::load(net.save());
    out << "int8 " << test(small) << "% parameters " << small.parameters() << "\n";
}
