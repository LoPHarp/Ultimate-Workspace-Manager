#include "AudioBackend.h"

#include "I18n.h"

#include <QCoreApplication>
#include <QHash>
#include <QTimer>
#include <atomic>
#include <cmath>
#include <cstring>
#include <pulse/pulseaudio.h>

namespace {

constexpr const char *kSink = "uwm_mic_bus";
constexpr const char *kSource = "uwm_clean_mic";
constexpr int kView = 4096;

int percent(const pa_cvolume &v)
{
    return qRound(double(pa_cvolume_avg(&v)) * 100 / PA_VOLUME_NORM);
}

class AudioPulse final : public AudioBackend
{
public:
    explicit AudioPulse(QObject *parent) : AudioBackend(parent)
    {
        m_refresh.setSingleShot(true);
        m_refresh.setInterval(40);
        connect(&m_refresh, &QTimer::timeout, this, &AudioPulse::refresh);
        m_reconnect.setSingleShot(true);
        m_reconnect.setInterval(4000);
        connect(&m_reconnect, &QTimer::timeout, this, &AudioPulse::open);
        m_loop = pa_threaded_mainloop_new();
        pa_threaded_mainloop_start(m_loop);
        open();
    }

    ~AudioPulse() override
    {
        stopCleanMic();
        pa_threaded_mainloop_lock(m_loop);
        dropStream(m_meter);
        if (m_context) {
            pa_context_set_state_callback(m_context, nullptr, nullptr);
            pa_context_disconnect(m_context);
            pa_context_unref(m_context);
        }
        pa_threaded_mainloop_unlock(m_loop);
        pa_threaded_mainloop_stop(m_loop);
        pa_threaded_mainloop_free(m_loop);
    }

    bool ready() const override { return m_ready; }
    QString error() const override { return m_error; }
    QList<AudioDevice> outputs() const override { return m_outputs; }
    QList<AudioDevice> inputs() const override { return m_inputs; }
    QList<AudioStream> streams() const override { return m_streams; }

    void setOutput(const QString &id) override
    {
        run([&] {
            free_(pa_context_set_default_sink(m_context, id.toUtf8(), nullptr, nullptr));
            for (const AudioStream &s : std::as_const(m_streams))
                if (!s.recording && !s.binary.isEmpty())
                    free_(pa_context_move_sink_input_by_name(m_context, s.index, id.toUtf8(), nullptr, nullptr));
        });
    }
    void setInput(const QString &id) override
    {
        run([&] {
            free_(pa_context_set_default_source(m_context, id.toUtf8(), nullptr, nullptr));
            for (const AudioStream &s : std::as_const(m_streams))
                if (s.recording && s.app != ourName())
                    free_(pa_context_move_source_output_by_name(m_context, s.index, id.toUtf8(), nullptr, nullptr));
        });
    }
    void setVolume(const QString &id, bool input, int value) override
    {
        run([&] {
            pa_cvolume v;
            pa_cvolume_set(&v, m_channels.value(id, 2), pa_volume_t(double(qBound(0, value, 150)) * PA_VOLUME_NORM / 100));
            free_(input ? pa_context_set_source_volume_by_name(m_context, id.toUtf8(), &v, nullptr, nullptr)
                        : pa_context_set_sink_volume_by_name(m_context, id.toUtf8(), &v, nullptr, nullptr));
        });
    }
    void setMuted(const QString &id, bool input, bool muted) override
    {
        run([&] {
            free_(input ? pa_context_set_source_mute_by_name(m_context, id.toUtf8(), muted, nullptr, nullptr)
                        : pa_context_set_sink_mute_by_name(m_context, id.toUtf8(), muted, nullptr, nullptr));
        });
    }
    void setStreamVolume(quint32 index, bool recording, int value) override
    {
        run([&] {
            pa_cvolume v;
            pa_cvolume_set(&v, m_streamChannels.value({index, recording}, 2), pa_volume_t(double(qBound(0, value, 150)) * PA_VOLUME_NORM / 100));
            free_(recording ? pa_context_set_source_output_volume(m_context, index, &v, nullptr, nullptr)
                            : pa_context_set_sink_input_volume(m_context, index, &v, nullptr, nullptr));
        });
    }

    bool startCleanMic(const QString &source) override
    {
        if (!m_ready || source.isEmpty() || source == kSource)
            return false;
        stopCleanMic();
        m_micSource = source;
        const QByteArray title = tr_("Чистый микрофон UWM").toUtf8();
        run([&] {
            // A sink nobody hears; programs record its monitor under a human name.
            free_(pa_context_load_module(m_context, "module-null-sink",
                                         QByteArray("sink_name=") + kSink + " rate=48000 channels=1 sink_properties=device.description=\"UWM-bus\"",
                                         [](pa_context *, uint32_t i, void *self) { static_cast<AudioPulse *>(self)->m_modules[0] = i; }, this));
            free_(pa_context_load_module(m_context, "module-remap-source",
                                         QByteArray("source_name=") + kSource + " master=" + kSink + ".monitor source_properties=\"device.description='" + title + "'\"",
                                         [](pa_context *, uint32_t i, void *self) {
                                             auto *a = static_cast<AudioPulse *>(self);
                                             a->m_modules[1] = i;
                                             a->openMicStreams();
                                         },
                                         this));
        });
        m_mic = true;
        return true;
    }
    void stopCleanMic() override
    {
        if (!m_mic)
            return;
        m_mic = false;
        run([&] {
            dropStream(m_record);
            dropStream(m_play);
            for (uint32_t &m : m_modules)
                if (m != PA_INVALID_INDEX) {
                    free_(pa_context_unload_module(m_context, m, nullptr, nullptr));
                    m = PA_INVALID_INDEX;
                }
        });
        QMutexLocker lock(&m_viewLock);
        m_fifo.clear();
        m_view = {};
    }
    bool cleanMicRunning() const override { return m_mic; }
    void setMic(const MicSettings &s) override
    {
        QMutexLocker lock(&m_dspLock);
        m_dsp.setSettings(s);
    }
    MicView micView() override
    {
        std::vector<float> before, after;
        MicView v;
        {
            QMutexLocker lock(&m_viewLock);
            before = m_before;
            after = m_after;
            v = m_view;
        }
        if (before.size() == size_t(kView)) {
            v.before = spectrumDb(before.data(), kView, 64);
            v.after = spectrumDb(after.data(), kView, 64);
        }
        return v;
    }
    float outputPeak() const override { return m_peak; }
    void setMetering(bool on) override
    {
        m_metering = on;
        run([&] { openMeter(); });
    }

private:
    static QString ourName() { return QStringLiteral("Ultimate Workspace Manager"); }
    static void free_(pa_operation *o)
    {
        if (o)
            pa_operation_unref(o);
    }
    template <typename F>
    void run(F f)
    {
        pa_threaded_mainloop_lock(m_loop);
        if (m_context && m_ready)
            f();
        pa_threaded_mainloop_unlock(m_loop);
    }
    static void dropStream(pa_stream *&s)
    {
        if (!s)
            return;
        pa_stream_set_read_callback(s, nullptr, nullptr);
        pa_stream_set_write_callback(s, nullptr, nullptr);
        pa_stream_disconnect(s);
        pa_stream_unref(s);
        s = nullptr;
    }

    void open()
    {
        pa_threaded_mainloop_lock(m_loop);
        if (m_context) {
            pa_context_set_state_callback(m_context, nullptr, nullptr);
            pa_context_disconnect(m_context);
            pa_context_unref(m_context);
        }
        m_context = pa_context_new(pa_threaded_mainloop_get_api(m_loop), ourName().toUtf8());
        pa_context_set_state_callback(m_context, [](pa_context *c, void *self) {
            const auto st = pa_context_get_state(c);
            QMetaObject::invokeMethod(static_cast<AudioPulse *>(self), [a = static_cast<AudioPulse *>(self), st] { a->onState(st); }, Qt::QueuedConnection);
        }, this);
        pa_context_connect(m_context, nullptr, PA_CONTEXT_NOFAIL, nullptr);
        pa_threaded_mainloop_unlock(m_loop);
    }

    void onState(pa_context_state_t st)
    {
        if (st == PA_CONTEXT_READY) {
            m_ready = true;
            m_error.clear();
            run([&] {
                // A copy of the program that was killed could not take its microphone away.
                free_(pa_context_get_module_info_list(m_context, [](pa_context *c, const pa_module_info *i, int eol, void *) {
                    if (!eol && i && i->argument && (strstr(i->argument, kSink) || strstr(i->argument, kSource)))
                        free_(pa_context_unload_module(c, i->index, nullptr, nullptr));
                }, nullptr));
                pa_context_set_subscribe_callback(m_context, [](pa_context *, pa_subscription_event_type_t, uint32_t, void *self) {
                    QMetaObject::invokeMethod(static_cast<AudioPulse *>(self), [a = static_cast<AudioPulse *>(self)] { a->m_refresh.start(); }, Qt::QueuedConnection);
                }, this);
                free_(pa_context_subscribe(m_context, pa_subscription_mask_t(PA_SUBSCRIPTION_MASK_SINK | PA_SUBSCRIPTION_MASK_SOURCE | PA_SUBSCRIPTION_MASK_SINK_INPUT
                                                                             | PA_SUBSCRIPTION_MASK_SOURCE_OUTPUT | PA_SUBSCRIPTION_MASK_SERVER),
                                           nullptr, nullptr));
            });
            refresh();
        } else if (st == PA_CONTEXT_FAILED || st == PA_CONTEXT_TERMINATED) {
            m_ready = false;
            m_mic = false;
            m_record = m_play = m_meter = nullptr;
            m_modules[0] = m_modules[1] = PA_INVALID_INDEX;
            m_error = tr_("Звуковой сервер не отвечает. Попробую снова сам.");
            m_outputs.clear();
            m_inputs.clear();
            m_streams.clear();
            emit changed();
            m_reconnect.start();
        }
    }

    // Answers arrive on the PulseAudio thread and are collected here, then handed over at once.
    struct Snapshot
    {
        AudioPulse *owner;
        QString sink, source;
        QList<AudioDevice> outputs, inputs;
        QList<AudioStream> streams;
        QHash<QString, uint8_t> channels;
        QHash<std::pair<quint32, bool>, uint8_t> streamChannels;
        QHash<uint32_t, QString> sinkNames, sourceNames, clients;
    };

    void refresh()
    {
        if (!m_ready)
            return;
        auto *s = new Snapshot{this, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}};
        run([&] {
            free_(pa_context_get_server_info(m_context, [](pa_context *, const pa_server_info *i, void *d) {
                auto *s = static_cast<Snapshot *>(d);
                if (i) {
                    s->sink = QString::fromUtf8(i->default_sink_name);
                    s->source = QString::fromUtf8(i->default_source_name);
                }
            }, s));
            free_(pa_context_get_sink_info_list(m_context, [](pa_context *, const pa_sink_info *i, int eol, void *d) {
                auto *s = static_cast<Snapshot *>(d);
                if (eol || !i)
                    return;
                const QString id = QString::fromUtf8(i->name);
                s->sinkNames[i->index] = id;
                s->channels[id] = i->volume.channels;
                if (id.startsWith(kSink))
                    return;
                const char *form = pa_proplist_gets(i->proplist, PA_PROP_DEVICE_FORM_FACTOR);
                const QString port = i->active_port ? QString::fromUtf8(i->active_port->name) : QString(), name = QString::fromUtf8(i->description);
                const bool head = (form && (qstrcmp(form, "headphone") == 0 || qstrcmp(form, "headset") == 0)) || port.contains("headphone")
                    || name.contains("наушник", Qt::CaseInsensitive) || name.contains("head", Qt::CaseInsensitive);
                s->outputs.append({id, name, id == s->sink, i->mute != 0, percent(i->volume), head});
            }, s));
            free_(pa_context_get_source_info_list(m_context, [](pa_context *, const pa_source_info *i, int eol, void *d) {
                auto *s = static_cast<Snapshot *>(d);
                if (eol || !i)
                    return;
                const QString id = QString::fromUtf8(i->name);
                s->sourceNames[i->index] = id;
                s->channels[id] = i->volume.channels;
                if (i->monitor_of_sink == PA_INVALID_INDEX)
                    s->inputs.append({id, QString::fromUtf8(i->description), id == s->source, i->mute != 0, percent(i->volume), false});
            }, s));
            free_(pa_context_get_sink_input_info_list(m_context, [](pa_context *, const pa_sink_input_info *i, int eol, void *d) {
                if (!eol && i)
                    addStream(static_cast<Snapshot *>(d), i->index, i->proplist, i->sink, i->volume, i->mute, false);
            }, s));
            // The last answer closes the snapshot.
            free_(pa_context_get_source_output_info_list(m_context, [](pa_context *, const pa_source_output_info *i, int eol, void *d) {
                auto *s = static_cast<Snapshot *>(d);
                if (!eol && i) {
                    addStream(s, i->index, i->proplist, i->source, i->volume, i->mute, true);
                    return;
                }
                QMetaObject::invokeMethod(s->owner, [s] {
                    s->owner->take(*s);
                    delete s;
                }, Qt::QueuedConnection);
            }, s));
        });
    }

    static void addStream(Snapshot *s, uint32_t index, pa_proplist *p, uint32_t device, const pa_cvolume &v, int mute, bool rec)
    {
        const auto prop = [p](const char *k) { return QString::fromUtf8(pa_proplist_gets(p, k)); };
        AudioStream a;
        a.index = index;
        a.app = prop(PA_PROP_APPLICATION_NAME);
        a.binary = prop(PA_PROP_APPLICATION_PROCESS_BINARY);
        a.icon = prop(PA_PROP_APPLICATION_ICON_NAME);
        a.device = (rec ? s->sourceNames : s->sinkNames).value(device);
        a.volume = percent(v);
        a.muted = mute != 0;
        a.recording = rec;
        s->streamChannels[{index, rec}] = v.channels;
        // Our own meters and module internals are not programs.
        if (a.app.isEmpty() || a.app == ourName())
            return;
        s->streams.append(a);
    }

    void take(const Snapshot &s)
    {
        const QString before = m_sinkName;
        m_outputs = s.outputs;
        m_inputs = s.inputs;
        m_streams = s.streams;
        m_channels = s.channels;
        m_streamChannels = s.streamChannels;
        m_sinkName = s.sink;
        if (before != m_sinkName)
            run([&] { openMeter(); });
        emit changed();
    }

    void openMeter()
    {
        dropStream(m_meter);
        m_peak = 0;
        if (!m_metering || m_sinkName.isEmpty())
            return;
        const pa_sample_spec spec{PA_SAMPLE_FLOAT32NE, 30, 1};
        m_meter = pa_stream_new(m_context, "meter", &spec, nullptr);
        const pa_buffer_attr attr{uint32_t(-1), 0, 0, 0, sizeof(float)};
        pa_stream_set_read_callback(m_meter, [](pa_stream *st, size_t, void *self) {
            const void *data = nullptr;
            size_t n = 0;
            while (pa_stream_readable_size(st) > 0 && pa_stream_peek(st, &data, &n) == 0 && n) {
                if (data)
                    static_cast<AudioPulse *>(self)->m_peak = std::min(1.f, std::abs(static_cast<const float *>(data)[n / sizeof(float) - 1]));
                pa_stream_drop(st);
            }
        }, this);
        pa_stream_connect_record(m_meter, QString(m_sinkName + ".monitor").toUtf8(), &attr, pa_stream_flags_t(PA_STREAM_PEAK_DETECT | PA_STREAM_ADJUST_LATENCY | PA_STREAM_DONT_MOVE));
    }

    // PulseAudio thread from here on.
    void openMicStreams()
    {
        if (!m_mic || m_record)
            return;
        const pa_sample_spec spec{PA_SAMPLE_FLOAT32NE, MicDsp::kRate, 1};
        constexpr uint32_t chunk = MicDsp::kBlock * sizeof(float);
        const pa_buffer_attr rec{uint32_t(-1), 0, 0, 0, chunk}, play{chunk * 6, chunk * 3, chunk, chunk, 0};
        m_play = pa_stream_new(m_context, "clean microphone", &spec, nullptr);
        pa_stream_connect_playback(m_play, kSink, &play, pa_stream_flags_t(PA_STREAM_ADJUST_LATENCY | PA_STREAM_DONT_MOVE), nullptr, nullptr);
        m_record = pa_stream_new(m_context, "raw microphone", &spec, nullptr);
        pa_stream_set_read_callback(m_record, [](pa_stream *st, size_t, void *self) { static_cast<AudioPulse *>(self)->onMic(st); }, this);
        pa_stream_connect_record(m_record, m_micSource.toUtf8(), &rec, pa_stream_flags_t(PA_STREAM_ADJUST_LATENCY | PA_STREAM_DONT_MOVE));
    }

    void onMic(pa_stream *st)
    {
        const void *data = nullptr;
        size_t n = 0;
        while (pa_stream_readable_size(st) > 0 && pa_stream_peek(st, &data, &n) == 0 && n) {
            const size_t count = n / sizeof(float), old = m_fifo.size();
            m_fifo.resize(old + count, 0.f);
            if (data)
                std::memcpy(m_fifo.data() + old, data, n);
            pa_stream_drop(st);
        }
        while (m_fifo.size() >= MicDsp::kBlock) {
            float block[MicDsp::kBlock], raw[MicDsp::kBlock];
            std::copy_n(m_fifo.begin(), MicDsp::kBlock, block);
            std::copy_n(m_fifo.begin(), MicDsp::kBlock, raw);
            m_fifo.erase(m_fifo.begin(), m_fifo.begin() + MicDsp::kBlock);
            MicView v;
            {
                QMutexLocker lock(&m_dspLock);
                m_dsp.process(block);
                v.inDb = m_dsp.inputDb();
                v.reduction = m_dsp.reductionDb();
                v.outDb = m_dsp.outputDb();
                v.open = m_dsp.gateOpen();
            }
            if (m_play && pa_stream_get_state(m_play) == PA_STREAM_READY && pa_stream_writable_size(m_play) >= sizeof(block))
                pa_stream_write(m_play, block, sizeof(block), nullptr, 0, PA_SEEK_RELATIVE);
            QMutexLocker lock(&m_viewLock);
            m_view = v;
            const auto push = [](std::vector<float> &to, const float *from) {
                to.insert(to.end(), from, from + MicDsp::kBlock);
                if (to.size() > size_t(kView))
                    to.erase(to.begin(), to.end() - kView);
            };
            push(m_before, raw);
            push(m_after, block);
        }
    }

    pa_threaded_mainloop *m_loop = nullptr;
    pa_context *m_context = nullptr;
    pa_stream *m_meter = nullptr, *m_record = nullptr, *m_play = nullptr;
    uint32_t m_modules[2] = {PA_INVALID_INDEX, PA_INVALID_INDEX};
    std::atomic<bool> m_ready{false}, m_mic{false};
    std::atomic<float> m_peak{0};
    bool m_metering = false;
    QString m_error, m_sinkName, m_micSource;
    QList<AudioDevice> m_outputs, m_inputs;
    QList<AudioStream> m_streams;
    QHash<QString, uint8_t> m_channels;
    QHash<std::pair<quint32, bool>, uint8_t> m_streamChannels;
    QTimer m_refresh, m_reconnect;
    QMutex m_dspLock, m_viewLock;
    MicDsp m_dsp;
    std::vector<float> m_fifo, m_before, m_after;
    MicView m_view;
};

}

AudioBackend *AudioBackend::create(QObject *parent)
{
    return new AudioPulse(parent);
}
