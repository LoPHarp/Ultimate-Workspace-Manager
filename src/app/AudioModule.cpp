#include "AudioModule.h"

#include <QJsonArray>
#include <cmath>

AudioModule::AudioModule(QObject *parent) : Module("audio", parent), m_audio(AudioBackend::create(this)), m_presets(MicSettings::presets())
{
    // Saved presets replace the built-in ones with the same id.
    for (const QVariant &v : setting("audio.presets").toList()) {
        const MicSettings s = MicSettings::fromJson(QJsonObject::fromVariantMap(v.toMap()));
        for (MicSettings &p : m_presets)
            if (p.id == s.id)
                p = s;
    }
    m_rules = setting("audio.rules", QVariantList{QVariantMap{{"app", "Discord"}, {"preset", "discord"}}, QVariantMap{{"app", "Telegram"}, {"preset", "telegram"}},
                                                  QVariantMap{{"app", "OBS"}, {"preset", "record"}}}).toList();
    m_current = m_presets[0];
    const QString last = setting("audio.preset").toString();
    for (const MicSettings &p : std::as_const(m_presets))
        if (p.id == last)
            m_current = p;
    m_audio->setMic(m_current);
    m_audio->setMetering(true);
    connect(m_audio, &AudioBackend::changed, this, &AudioModule::onChanged);
    m_tick.setInterval(40);
    connect(&m_tick, &QTimer::timeout, this, [this] {
        m_peak = std::max(double(m_audio->outputPeak()), m_peak * 0.82);
        if (m_autoStage == "silence" || m_autoStage == "voice")
            listen();
        if (m_page) {
            const auto v = m_audio->micView();
            QVariantList a, b;
            for (float x : v.before)
                a.append(x);
            for (float x : v.after)
                b.append(x);
            m_meter = {{"in", v.inDb}, {"out", v.outDb}, {"open", v.open}, {"reduction", v.reduction}, {"before", a}, {"after", b}};
        }
        emit meterChanged();
    });
    m_tick.start();
}

QString AudioModule::lamp() const
{
    return ready() ? "on" : "bad";
}

QString AudioModule::line() const
{
    if (!ready())
        return tr_("Нет звукового сервера");
    if (cleanMic())
        return tr_("Чистый микрофон: %1", tr_(m_current.name.toUtf8()));
    for (const AudioDevice &d : m_audio->outputs())
        if (d.isDefault)
            return d.name;
    return tr_("Нет устройства вывода");
}

static QVariantMap deviceMap(const AudioDevice &d)
{
    return {{"id", d.id}, {"name", d.name}, {"isDefault", d.isDefault}, {"muted", d.muted}, {"volume", d.volume}, {"headphones", d.headphones}};
}

QVariantList AudioModule::outputs() const
{
    QVariantList l;
    for (const AudioDevice &d : m_audio->outputs())
        l.append(deviceMap(d));
    return l;
}

QVariantList AudioModule::inputs() const
{
    QVariantList l;
    for (const AudioDevice &d : m_audio->inputs())
        l.append(deviceMap(d));
    return l;
}

QVariantList AudioModule::streams(bool recording) const
{
    QVariantList l;
    for (const AudioStream &s : m_audio->streams())
        if (s.recording == recording)
            l.append(QVariantMap{{"index", s.index}, {"app", s.app}, {"binary", s.binary}, {"icon", s.icon}, {"volume", s.volume}, {"muted", s.muted}, {"device", s.device}});
    return l;
}

QVariantList AudioModule::presets() const
{
    QVariantList l;
    for (const MicSettings &p : m_presets)
        l.append(QVariantMap{{"id", p.id}, {"name", p.name}});
    return l;
}

void AudioModule::onChanged()
{
    if (ready() && !m_restored) {
        m_restored = true;
        if (setting("audio.cleanMic").toBool())
            QTimer::singleShot(0, this, [this] { setCleanMic(true); });
    }
    autoSwitch();
    emit changed();
    emit stateChanged();
}

QString AudioModule::realInput() const
{
    const QString chosen = setting("audio.input").toString();
    QString first, def;
    for (const AudioDevice &d : m_audio->inputs()) {
        if (d.id == "uwm_clean_mic")
            continue;
        if (d.id == chosen)
            return d.id;
        if (d.isDefault)
            def = d.id;
        if (first.isEmpty())
            first = d.id;
    }
    return def.isEmpty() ? first : def;
}

void AudioModule::setCleanMic(bool on)
{
    if (on) {
        const QString source = realInput();
        if (!m_audio->startCleanMic(source)) {
            emit toast(source.isEmpty() ? tr_("Микрофон не найден") : tr_("Чистый микрофон не запустился"), 3);
            return;
        }
        // Programs that use "the default microphone" pick it up by themselves.
        QTimer::singleShot(400, this, [this] { m_audio->setInput("uwm_clean_mic"); });
        say(Journal::Good, tr_("Чистый микрофон включён"));
    } else {
        const QString back = realInput();
        m_audio->stopCleanMic();
        if (!back.isEmpty())
            m_audio->setInput(back);
        say(Journal::Info, tr_("Чистый микрофон выключен"));
    }
    remember("audio.cleanMic", on);
    emit changed();
    emit stateChanged();
}

void AudioModule::useOutput(const QString &id)
{
    for (const AudioDevice &d : m_audio->outputs())
        if (d.id == id && !d.isDefault)
            say(Journal::Good, tr_("Звук идёт в «%1»", d.name));
    m_audio->setOutput(id);
}

void AudioModule::useInput(const QString &id)
{
    remember("audio.input", id);
    if (cleanMic()) {
        m_audio->startCleanMic(id);
        QTimer::singleShot(400, this, [this] { m_audio->setInput("uwm_clean_mic"); });
    } else {
        m_audio->setInput(id);
    }
}

void AudioModule::nextOutput()
{
    const auto all = m_audio->outputs();
    for (qsizetype i = 0; i < all.size(); ++i)
        if (all[i].isDefault) {
            useOutput(all[(i + 1) % all.size()].id);
            return;
        }
    if (!all.isEmpty())
        useOutput(all[0].id);
}

bool AudioModule::applyOutput(const QString &name)
{
    for (const AudioDevice &d : m_audio->outputs())
        if (d.id == name || d.name == name) {
            m_audio->setOutput(d.id);
            return true;
        }
    return false;
}

void AudioModule::usePreset(const QString &id)
{
    for (const MicSettings &p : std::as_const(m_presets))
        if (p.id == id && p.id != m_current.id) {
            m_current = p;
            m_audio->setMic(p);
            remember("audio.preset", id);
            emit presetChanged();
            emit stateChanged();
        }
}

void AudioModule::tune(const QString &key, const QVariant &value)
{
    QJsonObject o = m_current.toJson();
    o[key] = QJsonValue::fromVariant(value);
    m_current = MicSettings::fromJson(o);
    for (MicSettings &p : m_presets)
        if (p.id == m_current.id)
            p = m_current;
    m_audio->setMic(m_current);
    savePresets();
    emit presetChanged();
}

void AudioModule::resetPreset()
{
    for (const MicSettings &p : MicSettings::presets())
        if (p.id == m_current.id)
            m_current = p;
    for (MicSettings &p : m_presets)
        if (p.id == m_current.id)
            p = m_current;
    m_audio->setMic(m_current);
    savePresets();
    emit presetChanged();
}

void AudioModule::savePresets()
{
    QVariantList l;
    for (const MicSettings &p : std::as_const(m_presets))
        l.append(p.toJson().toVariantMap());
    remember("audio.presets", l);
}

void AudioModule::setAutoPreset(bool on)
{
    remember("audio.autoPreset", on);
    m_autoFor.clear();
    autoSwitch();
    emit presetChanged();
}

void AudioModule::autoSwitch()
{
    if (!autoPreset())
        return;
    // Not the window in front but the program that really listens to the microphone.
    for (const AudioStream &s : m_audio->streams()) {
        if (!s.recording)
            continue;
        for (const QVariant &v : std::as_const(m_rules)) {
            const QVariantMap r = v.toMap();
            const QString app = r["app"].toString();
            if (app.isEmpty() || !(s.app.contains(app, Qt::CaseInsensitive) || s.binary.contains(app, Qt::CaseInsensitive)))
                continue;
            if (m_autoFor != s.app) {
                m_autoFor = s.app;
                usePreset(r["preset"].toString());
                say(Journal::Good, tr_("%1 слушает микрофон: пресет «%2»", s.app, tr_(m_current.name.toUtf8())));
            }
            return;
        }
    }
    m_autoFor.clear();
}

void AudioModule::setRule(int row, const QString &app, const QString &preset)
{
    if (row < 0 || row >= m_rules.size())
        return;
    m_rules[row] = QVariantMap{{"app", app}, {"preset", preset}};
    remember("audio.rules", m_rules);
    m_autoFor.clear();
    autoSwitch();
    emit presetChanged();
}

void AudioModule::addRule(const QString &app, const QString &preset)
{
    m_rules.append(QVariantMap{{"app", app}, {"preset", preset}});
    setRule(int(m_rules.size()) - 1, app, preset);
}

void AudioModule::removeRule(int row)
{
    if (row < 0 || row >= m_rules.size())
        return;
    m_rules.removeAt(row);
    remember("audio.rules", m_rules);
    emit presetChanged();
}

QString AudioModule::cleanWay() const
{
    switch (m_audio->cleanWay()) {
    case AudioBackend::CleanWay::Virtual: return "virtual";
    case AudioBackend::CleanWay::Apo: return "apo";
    case AudioBackend::CleanWay::NeedsApo: return "needs";
    }
    return {};
}

QString AudioModule::apoConfig() const
{
    QString device;
    const QString id = realInput();
    for (const AudioDevice &d : m_audio->inputs())
        if (d.id == id)
            device = d.name;
    return eqapo::config(m_current, device);
}

void AudioModule::setWatching(bool page)
{
    m_page = page;
}

QVariantList AudioModule::eqCurve(const QVariantList &hz) const
{
    std::vector<double> in;
    for (const QVariant &v : hz)
        in.push_back(v.toDouble());
    QVariantList out;
    for (const double db : MicDsp::response(m_current, in))
        out.append(db);
    return out;
}

void AudioModule::startAuto()
{
    m_autoNote.clear();
    if (!cleanMic())
        setCleanMic(true);
    if (!cleanMic()) {
        m_autoStage = "failed";
        m_autoNote = tr_("Чистый микрофон не запустился");
    } else {
        m_autoStage = "silence";
        m_silence.clear();
        m_voice.clear();
        m_autoPart = 0;
        m_autoClock.start();
    }
    emit autoChanged();
}

void AudioModule::stopAuto()
{
    m_autoStage = "idle";
    emit autoChanged();
}

// Three seconds of the room, then six of the voice; the first moments of each are the person getting ready.
void AudioModule::listen()
{
    const bool quiet = m_autoStage == "silence";
    const qint64 ms = m_autoClock.elapsed(), length = quiet ? 3500 : 6500;
    if (ms > 500)
        (quiet ? m_silence : m_voice).push_back(m_audio->micView().inDb);
    m_autoPart = std::min(1.0, double(ms) / double(length));
    if (ms >= length) {
        if (quiet) {
            m_autoStage = "voice";
            m_autoPart = 0;
            m_autoClock.restart();
        } else {
            MicSettings s = m_current;
            double noise = -90, voice = -90;
            if (s.autoTune(m_silence, m_voice, &noise, &voice)) {
                m_current = s;
                for (MicSettings &p : m_presets)
                    if (p.id == s.id)
                        p = s;
                m_audio->setMic(s);
                savePresets();
                m_autoStage = "done";
                m_autoNote = tr_("Шум комнаты %1 dB, голос %2 dB. Порог, сжатие и усиление выставлены.", qRound(noise), qRound(voice));
                say(Journal::Good, tr_("Микрофон настроен автоматически"));
                emit presetChanged();
            } else {
                m_autoStage = "failed";
                m_autoNote = tr_("Голос почти не слышен над шумом (шум %1 dB, голос %2 dB). Проверьте, тот ли микрофон выбран, и говорите ближе.", qRound(noise), qRound(voice));
            }
        }
    }
    emit autoChanged();
}
