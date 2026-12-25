#include "AudioBackend.h"

#include "I18n.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSettings>
#include <QTimer>
#include <algorithm>

#include <qt_windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>  // the names of properties below need it first
#include <functiondiscoverykeys_devpkey.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

// The interface behind the "Set as default device" button. It is not in the SDK,
// every program that switches outputs uses it by this description.
MIDL_INTERFACE("f8679f50-850a-41cf-9c72-430f290290c8")
IPolicyConfig : public IUnknown
{
public:
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat(PCWSTR, void **) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat(PCWSTR, INT, void **) = 0;
    virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat(PCWSTR) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat(PCWSTR, void *, void *) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod(PCWSTR, INT, PINT64, PINT64) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod(PCWSTR, PINT64) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetShareMode(PCWSTR, void *) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetShareMode(PCWSTR, void *) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyValue(PCWSTR, const PROPERTYKEY &, PROPVARIANT *) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPropertyValue(PCWSTR, const PROPERTYKEY &, PROPVARIANT *) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(PCWSTR, ERole) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetEndpointVisibility(PCWSTR, INT) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IPolicyConfig, 0xf8679f50, 0x850a, 0x41cf, 0x9c, 0x72, 0x43, 0x0f, 0x29, 0x02, 0x90, 0xc8)
#endif
static const CLSID kPolicyConfig = {0x870af99c, 0x171d, 0x4f9e, {0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9}};

// Sound of Windows. The microphone is cleaned by Equalizer APO: this class writes its settings.
class AudioWasapi final : public AudioBackend
{
public:
    explicit AudioWasapi(QObject *parent) : AudioBackend(parent)
    {
        CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&m_all));
        read();
        // Windows can call back from its own threads; a look once a second is simpler and costs nothing.
        m_poll.setInterval(1000);
        connect(&m_poll, &QTimer::timeout, this, [this] {
            const QByteArray before = m_print;
            read();
            if (before != m_print)
                emit changed();
        });
        m_poll.start();
        QTimer::singleShot(0, this, [this] { emit changed(); });
    }

    bool ready() const override { return bool(m_all); }
    QString error() const override { return m_all ? QString() : tr_("Нет звукового сервера"); }
    QList<AudioDevice> outputs() const override { return m_out; }
    QList<AudioDevice> inputs() const override { return m_in; }
    QList<AudioStream> streams() const override { return m_streams; }

    void setOutput(const QString &id) override { makeDefault(id, m_out); }
    void setInput(const QString &id) override { makeDefault(id, m_in); }

    void setVolume(const QString &id, bool, int percent) override
    {
        if (const auto v = volumeOf(id))
            v->SetMasterVolumeLevelScalar(float(std::clamp(percent, 0, 100)) / 100, nullptr);
        refresh();
    }
    void setMuted(const QString &id, bool, bool muted) override
    {
        if (const auto v = volumeOf(id))
            v->SetMute(muted, nullptr);
        refresh();
    }
    void setStreamVolume(quint32 index, bool, int percent) override
    {
        if (const auto v = m_volumes.value(index))
            v->SetMasterVolume(float(std::clamp(percent, 0, 100)) / 100, nullptr);
        refresh();
    }

    bool startCleanMic(const QString &source) override
    {
        if (apoFolder().isEmpty())
            return false;
        m_source = source;
        m_clean = true;
        write();
        return true;
    }
    void stopCleanMic() override
    {
        m_clean = false;
        write();
    }
    bool cleanMicRunning() const override { return m_clean; }
    void setMic(const MicSettings &settings) override
    {
        m_mic = settings;
        if (m_clean)
            write();
    }
    CleanWay cleanWay() const override { return apoFolder().isEmpty() ? CleanWay::NeedsApo : CleanWay::Apo; }
    MicView micView() override { return {}; }

    float outputPeak() const override
    {
        float peak = 0;
        if (m_meter)
            m_meter->GetPeakValue(&peak);
        return peak;
    }
    void setMetering(bool) override {}

private:
    static QString take(wchar_t *text)
    {
        const QString s = QString::fromWCharArray(text ? text : L"");
        CoTaskMemFree(text);
        return s;
    }
    static const wchar_t *wide(const QString &s) { return reinterpret_cast<const wchar_t *>(s.utf16()); }

    ComPtr<IMMDevice> device(const QString &id) const
    {
        ComPtr<IMMDevice> d;
        if (m_all)
            m_all->GetDevice(wide(id), &d);
        return d;
    }
    ComPtr<IAudioEndpointVolume> volumeOf(const QString &id) const
    {
        ComPtr<IAudioEndpointVolume> v;
        if (const auto d = device(id))
            d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, reinterpret_cast<void **>(v.GetAddressOf()));
        return v;
    }
    void makeDefault(const QString &id, const QList<AudioDevice> &known)
    {
        if (std::none_of(known.begin(), known.end(), [&id](const AudioDevice &d) { return d.id == id; }))
            return;
        ComPtr<IPolicyConfig> policy;
        if (SUCCEEDED(CoCreateInstance(kPolicyConfig, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&policy))))
            for (const ERole role : {eConsole, eMultimedia, eCommunications})
                policy->SetDefaultEndpoint(wide(id), role);
        refresh();
    }
    void refresh()
    {
        read();
        emit changed();
    }

    QList<AudioDevice> list(EDataFlow flow)
    {
        QList<AudioDevice> out;
        ComPtr<IMMDevice> def;
        QString defId;
        if (SUCCEEDED(m_all->GetDefaultAudioEndpoint(flow, eConsole, &def))) {
            wchar_t *id = nullptr;
            def->GetId(&id);
            defId = take(id);
        }
        if (flow == eRender) {
            m_meter.Reset();
            if (def)
                def->Activate(__uuidof(IAudioMeterInformation), CLSCTX_ALL, nullptr, reinterpret_cast<void **>(m_meter.GetAddressOf()));
        }
        ComPtr<IMMDeviceCollection> all;
        UINT n = 0;
        if (FAILED(m_all->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, &all)) || FAILED(all->GetCount(&n)))
            return out;
        for (UINT i = 0; i < n; ++i) {
            ComPtr<IMMDevice> d;
            if (FAILED(all->Item(i, &d)))
                continue;
            AudioDevice a;
            wchar_t *id = nullptr;
            d->GetId(&id);
            a.id = take(id);
            a.isDefault = a.id == defId;
            ComPtr<IPropertyStore> store;
            if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &store))) {
                PROPVARIANT v;
                PropVariantInit(&v);
                if (SUCCEEDED(store->GetValue(PKEY_Device_FriendlyName, &v)) && v.vt == VT_LPWSTR)
                    a.name = QString::fromWCharArray(v.pwszVal);
                PropVariantClear(&v);
                if (SUCCEEDED(store->GetValue(PKEY_AudioEndpoint_FormFactor, &v)) && v.vt == VT_UI4)
                    a.headphones = v.ulVal == Headphones || v.ulVal == Headset;
                PropVariantClear(&v);
            }
            ComPtr<IAudioEndpointVolume> volume;
            if (SUCCEEDED(d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, reinterpret_cast<void **>(volume.GetAddressOf())))) {
                float level = 0;
                BOOL muted = FALSE;
                volume->GetMasterVolumeLevelScalar(&level);
                volume->GetMute(&muted);
                a.volume = qRound(level * 100);
                a.muted = muted;
            }
            sessions(d.Get(), a.name, flow == eCapture);
            out.append(a);
        }
        return out;
    }

    // Programs that play or listen right now.
    void sessions(IMMDevice *d, const QString &where, bool recording)
    {
        ComPtr<IAudioSessionManager2> manager;
        ComPtr<IAudioSessionEnumerator> all;
        int n = 0;
        if (FAILED(d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, reinterpret_cast<void **>(manager.GetAddressOf()))) || FAILED(manager->GetSessionEnumerator(&all)) || FAILED(all->GetCount(&n)))
            return;
        for (int i = 0; i < n; ++i) {
            ComPtr<IAudioSessionControl> control;
            ComPtr<IAudioSessionControl2> more;
            ComPtr<ISimpleAudioVolume> volume;
            AudioSessionState state = AudioSessionStateInactive;
            DWORD pid = 0;
            if (FAILED(all->GetSession(i, &control)) || FAILED(control.As(&more)) || FAILED(control.As(&volume)) || FAILED(control->GetState(&state)) || state != AudioSessionStateActive
                || more->IsSystemSoundsSession() == S_OK || FAILED(more->GetProcessId(&pid)) || !pid || pid == GetCurrentProcessId())
                continue;
            AudioStream s;
            if (const HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
                wchar_t path[1024];
                DWORD size = 1024;
                if (QueryFullProcessImageNameW(h, 0, path, &size))
                    s.icon = QDir::fromNativeSeparators(QString::fromWCharArray(path, int(size)));
                CloseHandle(h);
            }
            s.index = quint32(pid) * 2 + quint32(recording);
            s.binary = QFileInfo(s.icon).completeBaseName();
            wchar_t *title = nullptr;
            control->GetDisplayName(&title);
            s.app = take(title);
            if (s.app.isEmpty() || s.app.startsWith('@'))
                s.app = s.binary;
            s.device = where;
            s.recording = recording;
            float level = 1;
            BOOL muted = FALSE;
            volume->GetMasterVolume(&level);
            volume->GetMute(&muted);
            s.volume = qRound(level * 100);
            s.muted = muted;
            m_volumes[s.index] = volume;
            m_streams.append(s);
        }
    }

    void read()
    {
        if (!m_all)
            return;
        m_streams.clear();
        m_volumes.clear();
        m_out = list(eRender);
        m_in = list(eCapture);
        m_print.clear();
        for (const auto &l : {m_out, m_in})
            for (const AudioDevice &d : l)
                m_print += d.id.toUtf8() + char('0' + d.isDefault) + char('0' + d.muted) + QByteArray::number(d.volume) + ';';
        for (const AudioStream &s : std::as_const(m_streams))
            m_print += QByteArray::number(s.index) + ':' + QByteArray::number(s.volume) + ';';
    }

    static QString apoFolder()
    {
        const QString dir = QSettings("HKEY_LOCAL_MACHINE\\SOFTWARE\\EqualizerAPO", QSettings::NativeFormat).value("ConfigPath").toString();
        return QFileInfo(dir).isDir() ? QDir::fromNativeSeparators(dir) : QString();
    }

    // Own file next to config.txt and one line in it. What the person wrote there stays.
    void write() const
    {
        const QString dir = apoFolder();
        if (dir.isEmpty())
            return;
        QString name;
        for (const AudioDevice &d : m_in)
            if (d.id == m_source)
                name = d.name;
        const auto put = [](const QString &path, const QByteArray &text) {
            QFile now(path);
            if (now.open(QIODevice::ReadOnly) && now.readAll() == text)
                return;
            now.close();
            // Not through a new file: the folder of APO may refuse to create one.
            if (now.open(QIODevice::WriteOnly | QIODevice::Truncate))
                now.write(text);
        };
        put(dir + "/uwm-mic.txt", m_clean ? eqapo::config(m_mic, name).toUtf8() : QByteArray("# Ultimate Workspace Manager: off\n"));
        QFile main(dir + "/config.txt");
        QByteArray text = main.open(QIODevice::ReadOnly) ? main.readAll() : QByteArray();
        main.close();
        if (!text.contains("Include: uwm-mic.txt"))
            put(dir + "/config.txt", text + (text.isEmpty() || text.endsWith('\n') ? "" : "\r\n") + "Include: uwm-mic.txt\r\n");
    }

    ComPtr<IMMDeviceEnumerator> m_all;
    ComPtr<IAudioMeterInformation> m_meter;
    QList<AudioDevice> m_out, m_in;
    QList<AudioStream> m_streams;
    QHash<quint32, ComPtr<ISimpleAudioVolume>> m_volumes;
    QByteArray m_print;
    QTimer m_poll;
    MicSettings m_mic;
    QString m_source;
    bool m_clean = false;
};

AudioBackend *AudioBackend::create(QObject *parent)
{
    return new AudioWasapi(parent);
}
