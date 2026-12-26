#include "MicDsp.h"
#include "Neural.h"

#include <QtTest>
#include <cmath>
#include <numbers>

class TestMath : public QObject
{
    Q_OBJECT

    static float tone(MicDsp &d, float hz, float amp, int blocks = 60)
    {
        float block[MicDsp::kBlock], peak = 0;
        for (int b = 0, t = 0; b < blocks; ++b) {
            for (float &v : block)
                v = amp * std::sin(2 * std::numbers::pi_v<float> * hz * float(t++) / MicDsp::kRate);
            d.process(block);
            if (b > blocks / 2)
                for (float v : block)
                    peak = std::max(peak, std::abs(v));
        }
        return 20 * std::log10(peak / amp);
    }

private slots:
    void learns_data()
    {
        QTest::addColumn<QString>("kind");
        QTest::addColumn<int>("steps");
        QTest::newRow("circles") << "circles" << 600;
        QTest::newRow("xor") << "xor" << 600;
        QTest::newRow("moons") << "moons" << 800;
        QTest::newRow("spiral") << "spiral" << 3000;
    }
    void learns()
    {
        QFETCH(QString, kind);
        QFETCH(int, steps);
        auto points = dataset::make(kind, 300, 0.05f, 3);
        std::shuffle(points.begin(), points.end(), std::mt19937(9));
        Neural net({2, 12, 12, 1}, Neural::Act::Tanh, Neural::Loss::Binary, 5);
        std::vector<float> xs;
        std::vector<int> ys;
        for (const auto &p : points) {
            xs.insert(xs.end(), {p.x, p.y});
            ys.push_back(p.label);
        }
        const float first = net.train(xs.data(), ys.data(), 300, 0.f);
        float loss = first;
        for (int i = 0; i < steps; ++i)
            loss = net.train(xs.data() + (i % 10) * 60, ys.data() + (i % 10) * 30, 30, 0.01f);
        int right = 0;
        for (size_t i = 0; i < points.size(); ++i)
            right += (net.forward(&xs[i * 2])[0] > 0.5f) == (ys[i] == 1);
        QVERIFY2(right > 285, qPrintable(QString("%1 of 300, loss %2 -> %3").arg(right).arg(first).arg(loss)));
        const Neural copy = Neural::load(net.save());
        QCOMPARE(copy.parameters(), net.parameters());
        QVERIFY(Neural::load("junk").empty());
    }

    void lowCut()
    {
        MicDsp d;
        MicSettings s;
        s.denoise = false;
        s.gateDb = -90;
        s.compress = 0;
        s.lowCutHz = 100;
        d.setSettings(s);
        QVERIFY(tone(d, 30, 0.1f) < -30);
        QVERIFY(std::abs(tone(d, 1000, 0.1f)) < 0.5f);
    }
    void gainAndLimit()
    {
        MicDsp d;
        MicSettings s;
        s.denoise = false;
        s.gateDb = -90;
        s.compress = 0;
        s.gainDb = 12;
        d.setSettings(s);
        QVERIFY(std::abs(tone(d, 1000, 0.05f) - 12) < 0.5f);
        QVERIFY(0.9f * std::pow(10.f, tone(d, 1000, 0.9f) / 20) <= 1.0f);  // never clips
    }
    void gate()
    {
        MicDsp d;
        MicSettings s;
        s.denoise = false;
        s.compress = 0;
        s.gateDb = -40;
        d.setSettings(s);
        QVERIFY(tone(d, 1000, 0.2f) > -1);
        QVERIFY(tone(d, 1000, 0.002f, 200) < -60);
    }
    void denoise()
    {
        if (!MicDsp::hasDenoiser())
            QSKIP("built without RNNoise");
        MicDsp d;
        MicSettings s;
        s.gateDb = -90;
        s.compress = 0;
        d.setSettings(s);
        std::mt19937 rng(1);
        std::normal_distribution<float> n(0, 0.02f);
        float block[MicDsp::kBlock];
        for (int i = 0; i < 300; ++i) {
            for (float &v : block)
                v = n(rng);
            d.process(block);
        }
        QVERIFY2(d.outputDb() < d.inputDb() - 15, qPrintable(QString("%1 -> %2 dB").arg(d.inputDb()).arg(d.outputDb())));
    }
    void spectrum()
    {
        std::vector<float> x(4096);
        for (size_t i = 0; i < x.size(); ++i)
            x[i] = 0.5f * std::sin(2 * std::numbers::pi_v<float> * 1000 * float(i) / 48000);
        const auto s = spectrumDb(x.data(), 4096, 40);
        const auto top = std::max_element(s.begin(), s.end()) - s.begin();
        const double hz = 60 * std::pow(16000.0 / 60, (double(top) + 0.5) / 40);
        QVERIFY(hz > 850 && hz < 1200);
        QVERIFY(std::abs(s[size_t(top)] + 6) < 2);
    }
    void equalizerCurve()
    {
        MicSettings s;
        s.lowCutHz = 100;
        s.midHz = 1000;
        s.midDb = 6;
        const auto r = MicDsp::response(s, {20, 1000, 200});
        QVERIFY(r[0] < -40);
        QVERIFY(std::abs(r[1] - 6) < 0.3);
        QVERIFY(std::abs(r[2]) < 1.5);
        // the curve shows what the sound really goes through
        MicDsp d;
        s.denoise = false;
        s.gateDb = -90;
        s.compress = 0;
        d.setSettings(s);
        QVERIFY(std::abs(tone(d, 1000, 0.05f) - r[1]) < 0.5);
    }
    void automaticSetup()
    {
        const std::vector<float> room(60, -55.f), speech(150, -28.f);
        MicSettings s;
        QVERIFY(s.autoTune(room, speech));
        QVERIFY(s.gateDb > -55 && s.gateDb < -35);
        QVERIFY(s.gainDb > 5 && s.gainDb < 12);
        QVERIFY(s.denoise && s.compDb > -28 && s.compDb < -15);
        MicSettings kept;
        QVERIFY(!kept.autoTune(room, std::vector<float>(150, -53.f)));
        QCOMPARE(kept.gateDb, MicSettings().gateDb);
        QCOMPARE(MicSettings::fromJson(s.toJson()).compDb, s.compDb);
    }
    void apoConfig()
    {
        const QString c = eqapo::config(MicSettings::presets()[0], "Микрофон (HyperX)");
        QVERIFY(c.contains("Preamp: 8.0 dB") && c.contains("Device: Микрофон HyperX") && c.contains("HPQ Fc 90.0 Hz"));
    }
    void digit()
    {
        std::vector<float> ink(200 * 200);
        for (int y = 20; y < 120; ++y)
            for (int x = 30; x < 45; ++x)
                ink[size_t(y * 200 + x)] = 1;
        const auto d = centreDigit(ink, 200, 200);
        double sum = 0, mx = 0, my = 0;
        for (int i = 0; i < 784; ++i) {
            sum += d[size_t(i)];
            mx += d[size_t(i)] * (i % 28 + 0.5);
            my += d[size_t(i)] * (i / 28 + 0.5);
        }
        QVERIFY(sum > 40);
        QVERIFY(std::abs(mx / sum - 14) < 0.6 && std::abs(my / sum - 14) < 0.6);
    }
};

QTEST_GUILESS_MAIN(TestMath)
#include "tst_math.moc"
