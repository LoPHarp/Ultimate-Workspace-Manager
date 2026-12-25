#pragma once

#include "AudioBackend.h"
#include "Module.h"

// Plan item 1: outputs, microphone with a virtual clean source, presets per program.
class AudioModule : public Module
{
    Q_OBJECT
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY changed)
    Q_PROPERTY(QVariantList inputs READ inputs NOTIFY changed)
    Q_PROPERTY(QVariantList players READ players NOTIFY changed)
    Q_PROPERTY(QVariantList recorders READ recorders NOTIFY changed)
    Q_PROPERTY(bool cleanMic READ cleanMic WRITE setCleanMic NOTIFY changed)
    // virtual | apo | needs: who cleans the voice, see AudioBackend::CleanWay
    Q_PROPERTY(QString cleanWay READ cleanWay NOTIFY changed)
    Q_PROPERTY(bool denoiser READ denoiser CONSTANT)
    Q_PROPERTY(QVariantList presets READ presets NOTIFY presetChanged)
    Q_PROPERTY(QString preset READ preset NOTIFY presetChanged)
    Q_PROPERTY(QVariantMap mic READ mic NOTIFY presetChanged)
    Q_PROPERTY(QVariantList rules READ rules NOTIFY presetChanged)
    Q_PROPERTY(bool autoPreset READ autoPreset WRITE setAutoPreset NOTIFY presetChanged)
    Q_PROPERTY(QVariantMap meter READ meter NOTIFY meterChanged)
    Q_PROPERTY(double peak READ peak NOTIFY meterChanged)

public:
    explicit AudioModule(QObject *parent);

    QString lamp() const override;
    QString line() const override;

    bool ready() const { return m_audio->ready(); }
    QString error() const { return m_audio->error(); }
    QVariantList outputs() const;
    QVariantList inputs() const;
    QVariantList players() const { return streams(false); }
    QVariantList recorders() const { return streams(true); }
    bool cleanMic() const { return m_audio->cleanMicRunning(); }
    void setCleanMic(bool on);
    QString cleanWay() const;
    bool denoiser() const { return MicDsp::hasDenoiser(); }
    QVariantList presets() const;
    QString preset() const { return m_current.id; }
    QVariantMap mic() const { return m_current.toJson().toVariantMap(); }
    QVariantList rules() const { return m_rules; }
    bool autoPreset() const { return setting("audio.autoPreset", true).toBool(); }
    void setAutoPreset(bool on);
    QVariantMap meter() const { return m_meter; }
    double peak() const { return m_peak; }

    Q_INVOKABLE void useOutput(const QString &id);
    Q_INVOKABLE void useInput(const QString &id);
    Q_INVOKABLE void setVolume(const QString &id, bool input, int percent) { m_audio->setVolume(id, input, percent); }
    Q_INVOKABLE void setMuted(const QString &id, bool input, bool muted) { m_audio->setMuted(id, input, muted); }
    Q_INVOKABLE void setStreamVolume(int index, bool recording, int percent) { m_audio->setStreamVolume(quint32(index), recording, percent); }
    Q_INVOKABLE void nextOutput();
    Q_INVOKABLE void usePreset(const QString &id);
    Q_INVOKABLE void tune(const QString &key, const QVariant &value);
    Q_INVOKABLE void resetPreset();
    Q_INVOKABLE void setRule(int row, const QString &app, const QString &preset);
    Q_INVOKABLE void addRule(const QString &app, const QString &preset);
    Q_INVOKABLE void removeRule(int row);
    Q_INVOKABLE QString apoConfig() const;
    Q_INVOKABLE void setWatching(bool page);
    // Finds an output by the name written in a profile.
    bool applyOutput(const QString &name);

signals:
    void changed();
    void presetChanged();
    void meterChanged();

private:
    QVariantList streams(bool recording) const;
    void onChanged();
    void savePresets();
    void autoSwitch();
    QString realInput() const;

    AudioBackend *m_audio;
    QList<MicSettings> m_presets;
    MicSettings m_current;
    QVariantList m_rules;
    QVariantMap m_meter;
    QTimer m_tick;
    QString m_autoFor;
    double m_peak = 0;
    bool m_page = false, m_restored = false;
};
