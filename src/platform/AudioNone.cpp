#include "AudioBackend.h"

// Systems without a sound layer yet (Windows, see docs/WINDOWS.md): the page opens and says so.
class AudioNone : public AudioBackend
{
public:
    explicit AudioNone(QObject *parent) : AudioBackend(parent) {}
    bool ready() const override { return false; }
    QString error() const override { return "no sound layer for this system yet"; }
    QList<AudioDevice> outputs() const override { return {}; }
    QList<AudioDevice> inputs() const override { return {}; }
    QList<AudioStream> streams() const override { return {}; }
    void setOutput(const QString &) override {}
    void setInput(const QString &) override {}
    void setVolume(const QString &, bool, int) override {}
    void setMuted(const QString &, bool, bool) override {}
    void setStreamVolume(quint32, bool, int) override {}
    bool startCleanMic(const QString &) override { return false; }
    void stopCleanMic() override {}
    bool cleanMicRunning() const override { return false; }
    void setMic(const MicSettings &) override {}
    MicView micView() override { return {}; }
    float outputPeak() const override { return 0; }
    void setMetering(bool) override {}
};

AudioBackend *AudioBackend::create(QObject *parent)
{
    return new AudioNone(parent);
}
