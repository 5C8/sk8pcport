// sk8pc audio sink, Windows backend: XAudio2 2.9 of the system (XAudio2_9.dll, part of Windows 10 and later;
// loaded at run time, no redistributable, no import library).
//
// One float source voice of 6 channels (5.1, or the device's 2 / 1 after the sink's fold-down) at the mixer's
// rate, `queuedPackets` buffers of one mixer packet each. The sink thread refills a buffer whenever the voice
// has finished one (OnBufferEnd signals it), so the Dac mixes on this thread, as the console's Dac thread did
// on XAudio's packet callbacks.
#include "audiosink_internal.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <xaudio2.h>
#include <mmreg.h>

// <ksmedia.h> values (its <ks.h> clashes with <objbase.h> under clang): speaker masks, IEEE float sub-format.
static const DWORD kSpeakerMono = 0x4, kSpeakerStereo = 0x3, kSpeaker51 = 0x3F;
static const GUID kSubtypeIeeeFloat = { 0x00000003, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };

#include <atomic>
#include <cstdio>
#include <thread>
#include <vector>

namespace sk8pc {
namespace audio {

namespace {

typedef HRESULT(WINAPI *XAudio2CreateFn)(IXAudio2 **ppXAudio2, UINT32 Flags, XAUDIO2_PROCESSOR XAudio2Processor);

class VoiceCallback : public IXAudio2VoiceCallback
{
public:
    HANDLE event = nullptr;
    void STDMETHODCALLTYPE OnVoiceProcessingPassStart(UINT32) override {}
    void STDMETHODCALLTYPE OnVoiceProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnStreamEnd() override {}
    void STDMETHODCALLTYPE OnBufferStart(void *) override {}
    void STDMETHODCALLTYPE OnBufferEnd(void *) override { SetEvent(event); }
    void STDMETHODCALLTYPE OnLoopEnd(void *) override {}
    void STDMETHODCALLTYPE OnVoiceError(void *, HRESULT) override { SetEvent(event); }
};

class XAudio2Sink : public SinkBase
{
public:
    explicit XAudio2Sink(const SinkDesc &desc) : SinkBase(desc) {}

    ~XAudio2Sink() override
    {
        Stop();
        if (mSource)
            mSource->DestroyVoice();
        if (mMaster)
            mMaster->DestroyVoice();
        if (mXAudio2)
            mXAudio2->Release();
        if (mCallback.event)
            CloseHandle(mCallback.event);
        if (mDll)
            FreeLibrary(mDll);
        if (mComInit)
            CoUninitialize();
    }

    bool Open(std::string *why)
    {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        mComInit = SUCCEEDED(hr);
        mDll = LoadLibraryExW(L"XAudio2_9.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!mDll)
            return Fail(why, "XAudio2_9.dll not found");
        XAudio2CreateFn create = reinterpret_cast<XAudio2CreateFn>(reinterpret_cast<void *>(GetProcAddress(mDll, "XAudio2Create")));
        if (!create)
            return Fail(why, "XAudio2Create missing");
        hr = create(&mXAudio2, 0, XAUDIO2_DEFAULT_PROCESSOR);
        if (FAILED(hr))
            return Fail(why, "XAudio2Create failed", hr);
        hr = mXAudio2->CreateMasteringVoice(&mMaster, XAUDIO2_DEFAULT_CHANNELS, XAUDIO2_DEFAULT_SAMPLERATE);
        if (FAILED(hr))
            return Fail(why, "no audio device (CreateMasteringVoice)", hr);
        XAUDIO2_VOICE_DETAILS details = {};
        mMaster->GetVoiceDetails(&details);
        const int masterChannels = int(details.InputChannels);
        mDeviceChannels = masterChannels >= mDesc.channels ? mDesc.channels : (masterChannels >= 2 ? 2 : 1);

        WAVEFORMATEXTENSIBLE fmt = {};
        fmt.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
        fmt.Format.nChannels = WORD(mDeviceChannels);
        fmt.Format.nSamplesPerSec = DWORD(mDesc.sampleRate);
        fmt.Format.wBitsPerSample = 32;
        fmt.Format.nBlockAlign = WORD(4 * mDeviceChannels);
        fmt.Format.nAvgBytesPerSec = fmt.Format.nSamplesPerSec * fmt.Format.nBlockAlign;
        fmt.Format.cbSize = sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX);
        fmt.Samples.wValidBitsPerSample = 32;
        fmt.dwChannelMask = mDeviceChannels == 6 ? kSpeaker51 : (mDeviceChannels == 2 ? kSpeakerStereo : kSpeakerMono);
        fmt.SubFormat = kSubtypeIeeeFloat;

        mCallback.event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        hr = mXAudio2->CreateSourceVoice(&mSource, &fmt.Format, XAUDIO2_VOICE_NOPITCH,
                                         XAUDIO2_DEFAULT_FREQ_RATIO, &mCallback);
        if (FAILED(hr))
            return Fail(why, "CreateSourceVoice failed", hr);
        mBuffers.assign(size_t(mDesc.queuedPackets + 1), std::vector<float>(size_t(mDesc.framesPerPacket) * mDeviceChannels));
        return true;
    }

    int DeviceChannels() const override { return mDeviceChannels; }
    const char *BackendName() const override { return "xaudio2"; }
    unsigned long long Underruns() const override { return mUnderruns; }

    bool Start() override
    {
        if (mThread.joinable())
            return true;
        mRun = true;
        mThread = std::thread([this] { Run(); });
        return true;
    }

    bool OnOwnThread() const override { return mThread.joinable() && mThread.get_id() == std::this_thread::get_id(); }

    void Stop() override
    {
        mRun = false;
        if (OnOwnThread())
            return;
        if (mCallback.event)
            SetEvent(mCallback.event);
        if (mThread.joinable())
            mThread.join();
        if (mSource)
        {
            mSource->Stop(0);
            mSource->FlushSourceBuffers();
        }
    }

private:
    bool Fail(std::string *why, const char *what, HRESULT hr = S_OK)
    {
        char b[160];
        if (hr != S_OK)
            std::snprintf(b, sizeof(b), "%s (0x%08lX)", what, static_cast<unsigned long>(hr));
        else
            std::snprintf(b, sizeof(b), "%s", what);
        if (why)
            *why = b;
        return false;
    }

    void Submit()
    {
        std::vector<float> &b = mBuffers[mNext];
        PullDevicePacket(b.data(), mDeviceChannels);
        XAUDIO2_BUFFER xb = {};
        xb.AudioBytes = UINT32(b.size() * sizeof(float));
        xb.pAudioData = reinterpret_cast<const BYTE *>(b.data());
        mSource->SubmitSourceBuffer(&xb);
        mNext = (mNext + 1) % mBuffers.size();
    }

    void Run()
    {
        SetCurrentThreadName(mDesc.threadName ? mDesc.threadName : "sk8 audio");
        // queue full, then start the voice
        for (int i = 0; i < mDesc.queuedPackets && mRun; ++i)
            Submit();
        mSource->Start(0);
        while (mRun)
        {
            XAUDIO2_VOICE_STATE st;
            mSource->GetState(&st, XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if (st.BuffersQueued == 0)
                ++mUnderruns;
            if (int(st.BuffersQueued) < mDesc.queuedPackets)
            {
                Submit();
                continue;
            }
            WaitForSingleObject(mCallback.event, 100);
        }
        if (mDeleteOnExit)
        {
            mThread.detach();
            delete this;
        }
    }

    HMODULE mDll = nullptr;
    bool mComInit = false;
    IXAudio2 *mXAudio2 = nullptr;
    IXAudio2MasteringVoice *mMaster = nullptr;
    IXAudio2SourceVoice *mSource = nullptr;
    VoiceCallback mCallback;
    int mDeviceChannels = 2;
    std::vector<std::vector<float>> mBuffers;
    size_t mNext = 0;
    std::atomic<bool> mRun{ false };
    std::atomic<unsigned long long> mUnderruns{ 0 };
    std::thread mThread;
};

} // namespace

Sink *OpenXAudio2Sink(const SinkDesc &desc, std::string *why)
{
    XAudio2Sink *s = new XAudio2Sink(desc);
    if (!s->Open(why))
    {
        delete s;
        return nullptr;
    }
    return s;
}

} // namespace audio
} // namespace sk8pc
