#include "VoiceAudio.h"
#include "VoiceApps.h"
#include <QtLogging>
#include <algorithm>
#include <thread>
#include <obs.h>
#include <windows.h>
#include <audioclient.h>
#include <audioclientactivationparams.h>
#include <mmdeviceapi.h>
#include <wrl/client.h>
#include <wrl/implements.h>
#pragma comment(lib, "mmdevapi.lib")
using Microsoft::WRL::ComPtr;
namespace cf {
namespace {
constexpr DWORD kRate = 48000, kCheckMs = 2000;
class Handle {
  public:
    explicit Handle(bool manual = false) : h(CreateEventW(nullptr, manual, FALSE, nullptr)) {}
    ~Handle() { CloseHandle(h); }
    Handle(const Handle &) = delete;
    Handle &operator=(const Handle &) = delete;
    const HANDLE h;
};
class Activation : public Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, Microsoft::WRL::FtmBase,
                                                       IActivateAudioInterfaceCompletionHandler> {
  public:
    Handle done;
    HRESULT STDMETHODCALLTYPE ActivateCompleted(IActivateAudioInterfaceAsyncOperation *) override {
        SetEvent(done.h);
        return S_OK;
    }
};
// The sound of a process and its children, or of everything but them.
HRESULT open(DWORD process, bool exclude, HANDLE ready, ComPtr<IAudioClient> &client, ComPtr<IAudioCaptureClient> &capture) {
    AUDIOCLIENT_ACTIVATION_PARAMS params{};
    params.ActivationType = AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK;
    params.ProcessLoopbackParams.TargetProcessId = process;
    params.ProcessLoopbackParams.ProcessLoopbackMode =
        exclude ? PROCESS_LOOPBACK_MODE_EXCLUDE_TARGET_PROCESS_TREE : PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE;
    PROPVARIANT blob{};
    blob.vt = VT_BLOB;
    blob.blob.cbSize = sizeof params;
    blob.blob.pBlobData = reinterpret_cast<BYTE *>(&params);
    auto handler = Microsoft::WRL::Make<Activation>();
    ComPtr<IActivateAudioInterfaceAsyncOperation> operation;
    HRESULT hr = ActivateAudioInterfaceAsync(VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK, __uuidof(IAudioClient), &blob, handler.Get(), &operation);
    if (FAILED(hr))
        return hr;
    if (WaitForSingleObject(handler->done.h, 5000) != WAIT_OBJECT_0)
        return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
    HRESULT activated = E_FAIL;
    ComPtr<IUnknown> unknown;
    if (FAILED(hr = operation->GetActivateResult(&activated, &unknown)) || FAILED(hr = activated) || FAILED(hr = unknown.As(&client)))
        return hr;
    WAVEFORMATEX format{};
    format.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
    format.nChannels = 2;
    format.nSamplesPerSec = kRate;
    format.wBitsPerSample = 32;
    format.nBlockAlign = 8;
    format.nAvgBytesPerSec = kRate * 8;
    if (FAILED(hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 0, 0, &format, nullptr)) ||
        FAILED(hr = client->SetEventHandle(ready)) || FAILED(hr = client->GetService(IID_PPV_ARGS(&capture))))
        return hr;
    return client->Start();
}
class SplitAudio {
  public:
    SplitAudio(obs_source_t *source, bool exclude) : source_(source), exclude_(exclude), thread_([this] { run(); }) {}
    ~SplitAudio() {
        SetEvent(stop_.h);
        thread_.join();
    }

  private:
    obs_source_t *source_;
    const bool exclude_;
    Handle stop_{true}, again_;
    std::thread thread_; // last: it uses the members above
    DWORD target() const {
        const DWORD voice = runningVoiceApp().process;
        return voice || !exclude_ ? voice : GetCurrentProcessId();
    }
    void run() {
        const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        DWORD followed = 0;
        HRESULT last = S_OK;
        do {
            const DWORD process = target();
            if (!process)
                continue;
            if (process != followed)
                qInfo("%s: process %lu", exclude_ ? "PC sound without" : "Voice chat", process);
            followed = process;
            const HRESULT hr = listen(process);
            if (hr != last && FAILED(hr))
                qWarning("Split audio stopped: 0x%08lx", static_cast<unsigned long>(hr));
            last = hr;
            if (SUCCEEDED(hr))
                SetEvent(again_.h); // another process to follow: at once
        } while (!stopped());
        if (SUCCEEDED(com))
            CoUninitialize();
    }
    bool stopped() const {
        const HANDLE both[]{stop_.h, again_.h};
        return WaitForMultipleObjects(2, both, FALSE, kCheckMs) == WAIT_OBJECT_0;
    }
    // Until the source is closed or another process has to be followed.
    HRESULT listen(DWORD process) {
        Handle ready;
        ComPtr<IAudioClient> client;
        ComPtr<IAudioCaptureClient> capture;
        if (const HRESULT hr = open(process, exclude_, ready.h, client, capture); FAILED(hr))
            return hr;
        ULONGLONG checked = GetTickCount64();
        const HANDLE both[]{stop_.h, ready.h};
        for (;;) {
            if (WaitForMultipleObjects(2, both, FALSE, kCheckMs) == WAIT_OBJECT_0)
                break;
            if (const HRESULT hr = drain(capture.Get()); FAILED(hr))
                return hr;
            if (GetTickCount64() - checked >= kCheckMs) {
                checked = GetTickCount64();
                if (target() != process)
                    break;
            }
        }
        client->Stop();
        return S_OK;
    }
    HRESULT drain(IAudioCaptureClient *capture) {
        for (UINT32 waiting = 0;;) {
            HRESULT hr = capture->GetNextPacketSize(&waiting);
            if (FAILED(hr) || !waiting)
                return hr;
            BYTE *data = nullptr;
            UINT32 frames = 0;
            DWORD flags = 0;
            UINT64 position = 0, time = 0;
            if (FAILED(hr = capture->GetBuffer(&data, &frames, &flags, &position, &time)))
                return hr;
            obs_source_audio audio{};
            static const float silence[4800 * 2]{};
            const bool silent = flags & AUDCLNT_BUFFERFLAGS_SILENT;
            audio.data[0] = silent ? reinterpret_cast<const uint8_t *>(silence) : data;
            audio.frames = silent ? std::min<UINT32>(frames, 4800) : frames;
            audio.speakers = SPEAKERS_STEREO;
            audio.format = AUDIO_FORMAT_FLOAT;
            audio.samples_per_sec = kRate;
            audio.timestamp = flags & AUDCLNT_BUFFERFLAGS_TIMESTAMP_ERROR ? os_time(frames) : time * 100;
            obs_source_output_audio(source_, &audio);
            capture->ReleaseBuffer(frames);
        }
    }
    static uint64_t os_time(UINT32 frames) {
        LARGE_INTEGER now, frequency;
        QueryPerformanceCounter(&now);
        QueryPerformanceFrequency(&frequency);
        return uint64_t(double(now.QuadPart) / double(frequency.QuadPart) * 1e9) - uint64_t(frames) * 1000000000ull / kRate;
    }
};
template <bool exclude> void add(const char *id) {
    obs_source_info info{};
    info.id = id;
    info.type = OBS_SOURCE_TYPE_INPUT;
    info.output_flags = OBS_SOURCE_AUDIO | OBS_SOURCE_DO_NOT_DUPLICATE;
    info.get_name = [](void *) { return exclude ? "ClipForge PC audio" : "ClipForge voice chat"; };
    info.create = [](obs_data_t *, obs_source_t *source) -> void * { return new SplitAudio(source, exclude); };
    info.destroy = [](void *data) { delete static_cast<SplitAudio *>(data); };
    obs_register_source(&info);
}
} // namespace

void registerVoiceAudio() {
    add<false>(kVoiceOnly);
    add<true>(kAllButVoice);
}
bool voiceAudioAvailable() {
    bool works = false;
    std::thread([&works] {
        const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        {
            Handle ready;
            ComPtr<IAudioClient> client;
            ComPtr<IAudioCaptureClient> capture;
            const HRESULT hr = open(GetCurrentProcessId(), true, ready.h, client, capture);
            works = SUCCEEDED(hr);
            if (works)
                client->Stop();
            else
                qWarning("Per-process audio unavailable: 0x%08lx", static_cast<unsigned long>(hr));
        }
        if (SUCCEEDED(com))
            CoUninitialize();
    }).join();
    return works;
}
} // namespace cf
