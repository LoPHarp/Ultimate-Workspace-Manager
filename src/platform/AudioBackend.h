#pragma once

#include "MicDsp.h"

#include <QMutex>
#include <QObject>
#include <QVariantList>

struct AudioDevice
{
    QString id, name;
    bool isDefault = false;
    bool muted = false;
    int volume = 0;  // percent
    bool headphones = false;
};

struct AudioStream
{
    quint32 index = 0;
    QString app, binary, icon, device;
    int volume = 0;
    bool muted = false;
    bool recording = false;
};

// Sound of the whole system. Linux: PulseAudio protocol, PipeWire speaks it too.
class AudioBackend : public QObject
{
    Q_OBJECT

public:
    static AudioBackend *create(QObject *parent);

    virtual bool ready() const = 0;
    virtual QString error() const = 0;
    virtual QList<AudioDevice> outputs() const = 0;
    virtual QList<AudioDevice> inputs() const = 0;
    virtual QList<AudioStream> streams() const = 0;

    // Makes the device the default one and moves what already plays there.
    virtual void setOutput(const QString &id) = 0;
    virtual void setInput(const QString &id) = 0;
    virtual void setVolume(const QString &id, bool input, int percent) = 0;
    virtual void setMuted(const QString &id, bool input, bool muted) = 0;
    virtual void setStreamVolume(quint32 index, bool recording, int percent) = 0;

    // Virtual microphone with our processing between the real one and the programs.
    virtual bool startCleanMic(const QString &source) = 0;
    virtual void stopCleanMic() = 0;
    virtual bool cleanMicRunning() const = 0;
    virtual void setMic(const MicSettings &settings) = 0;
    // Virtual: a second microphone of our own. Apo: Equalizer APO does the work on Windows.
    enum class CleanWay { Virtual, Apo, NeedsApo };
    virtual CleanWay cleanWay() const { return CleanWay::Virtual; }

    struct MicView
    {
        float inDb = -90, outDb = -90, reduction = 0;
        bool open = false;
        std::vector<float> before, after;  // spectrum, dB
    };
    virtual MicView micView() = 0;
    // 0..1 peak of the default output, for the home screen
    virtual float outputPeak() const = 0;
    virtual void setMetering(bool on) = 0;

signals:
    void changed();

protected:
    using QObject::QObject;
};
