// sk8pc audio sink: backend selection, the pump thread shared by the backends, fold-down, null and WAV
// backends. XAudio2: audiosink_xaudio2.cpp. Interface: include/sk8pc/audiosink.h.
#include "sk8pc/audiosink.h"
#include "audiosink_internal.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace sk8pc {
namespace audio {

void FoldDown51(const float *in, float *out, int frames, int outChannels)
{
    // ITU-R BS.775 fold-down without the LFE: centre and surrounds at -3 dB into each side; the sum is scaled so
    // a signal at full scale on every channel does not clip (1 + 0.7071 + 0.7071).
    const float k = 0.70710678f;
    const float norm = 1.0f / (1.0f + 2.0f * k);
    for (int i = 0; i < frames; ++i)
    {
        const float *f = in + 6 * i;
        float l = (f[0] + k * f[2] + k * f[4]) * norm;
        float r = (f[1] + k * f[2] + k * f[5]) * norm;
        if (outChannels == 1)
            out[i] = 0.5f * (l + r);
        else
        {
            out[2 * i] = l;
            out[2 * i + 1] = r;
        }
    }
}

void SetCurrentThreadName(const char *name)
{
#if defined(_WIN32)
    typedef HRESULT(WINAPI * SetThreadDescriptionFn)(HANDLE, PCWSTR);
    static SetThreadDescriptionFn fn = reinterpret_cast<SetThreadDescriptionFn>(
        reinterpret_cast<void *>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetThreadDescription")));
    if (fn && name)
    {
        wchar_t w[64];
        size_t i = 0;
        for (; name[i] && i < 63; ++i)
            w[i] = static_cast<wchar_t>(name[i]);
        w[i] = 0;
        fn(GetCurrentThread(), w);
    }
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
#else
    (void)name;
#endif
}

// ---- SinkBase -----------------------------------------------------------------------------------

SinkBase::SinkBase(const SinkDesc &desc) : mDesc(desc)
{
    mPacket.resize(size_t(desc.framesPerPacket) * desc.channels);
}

SinkBase::~SinkBase() {}

void SinkBase::PullDevicePacket(float *out, int deviceChannels)
{
    mDesc.pull(mDesc.user, mPacket.data(), mDesc.framesPerPacket);
    ++mPulled;
    const int frames = mDesc.framesPerPacket;
    if (deviceChannels >= mDesc.channels)
    {
        // pass through, extra device channels silent
        for (int i = 0; i < frames; ++i)
            for (int c = 0; c < deviceChannels; ++c)
                out[i * deviceChannels + c] = c < mDesc.channels ? mPacket[size_t(i) * mDesc.channels + c] : 0.0f;
    }
    else if (mDesc.channels == 6)
        FoldDown51(mPacket.data(), out, frames, deviceChannels);
    else
    {
        for (int i = 0; i < frames; ++i)
            for (int c = 0; c < deviceChannels; ++c)
                out[i * deviceChannels + c] = mPacket[size_t(i) * mDesc.channels + c];
    }
}

// ---- null / WAV backends: a paced thread ----------------------------------------------------------

namespace {

class ThreadSink : public SinkBase
{
public:
    ThreadSink(const SinkDesc &desc, const char *name, int deviceChannels, bool paced, const std::string &wavPath)
        : SinkBase(desc), mName(name), mDeviceChannels(deviceChannels), mPaced(paced), mWavPath(wavPath)
    {
    }
    ~ThreadSink() override
    {
        Stop();
        FinishWav();
    }
    int DeviceChannels() const override { return mDeviceChannels; }
    const char *BackendName() const override { return mName; }
    bool Start() override
    {
        if (mThread.joinable())
            return true;
        if (!mWavPath.empty() && !mWav)
        {
            mWav = std::fopen(mWavPath.c_str(), "wb");
            if (!mWav)
                return false;
            std::vector<unsigned char> h(44, 0);
            std::fwrite(h.data(), 1, h.size(), mWav);
        }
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
        if (mThread.joinable())
            mThread.join();
    }
    unsigned long long Underruns() const override { return 0; }

private:
    void Run()
    {
        SetCurrentThreadName(mDesc.threadName ? mDesc.threadName : "sk8 audio");
        std::vector<float> out(size_t(mDesc.framesPerPacket) * mDeviceChannels);
        const auto period = std::chrono::duration<double>(double(mDesc.framesPerPacket) / mDesc.sampleRate);
        auto next = std::chrono::steady_clock::now();
        while (mRun)
        {
            PullDevicePacket(out.data(), mDeviceChannels);
            if (mWav)
            {
                std::fwrite(out.data(), sizeof(float), out.size(), mWav);
                mWavFrames += mDesc.framesPerPacket;
            }
            if (mPaced && mRun)
            {
                next += std::chrono::duration_cast<std::chrono::steady_clock::duration>(period);
                std::this_thread::sleep_until(next);
            }
        }
        if (mDeleteOnExit)
        {
            mThread.detach();
            delete this;
        }
    }
    void FinishWav()
    {
        if (!mWav)
            return;
        auto put32 = [](unsigned char *p, unsigned v) { for (int i = 0; i < 4; ++i) p[i] = (unsigned char)(v >> (8 * i)); };
        auto put16 = [](unsigned char *p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); };
        unsigned char h[44];
        const unsigned data = unsigned(mWavFrames * mDeviceChannels * 4);
        std::memcpy(h, "RIFF", 4); put32(h + 4, 36 + data); std::memcpy(h + 8, "WAVEfmt ", 8); put32(h + 16, 16);
        put16(h + 20, 3); put16(h + 22, unsigned(mDeviceChannels)); put32(h + 24, unsigned(mDesc.sampleRate));
        put32(h + 28, unsigned(mDesc.sampleRate * mDeviceChannels * 4)); put16(h + 32, unsigned(mDeviceChannels * 4));
        put16(h + 34, 32); std::memcpy(h + 36, "data", 4); put32(h + 40, data);
        std::fseek(mWav, 0, SEEK_SET);
        std::fwrite(h, 1, sizeof(h), mWav);
        std::fclose(mWav);
        mWav = nullptr;
    }

    const char *mName;
    int mDeviceChannels;
    bool mPaced;
    std::string mWavPath;
    std::FILE *mWav = nullptr;
    unsigned long long mWavFrames = 0;
    std::atomic<bool> mRun{ false };
    std::thread mThread;
};

} // namespace

Sink *OpenSink(const SinkDesc &descIn, const char **why)
{
    static std::string sWhy;
    SinkDesc desc = descIn;
    if (desc.queuedPackets <= 0)
        desc.queuedPackets = 3;
    std::string backend = desc.backend ? desc.backend : "";
    if (backend.empty())
    {
        const char *env = std::getenv("SK8_AUDIO_SINK");
        backend = env && *env ? env : "";
    }
    if (backend.empty())
    {
#if defined(_WIN32)
        backend = "xaudio2";
#elif defined(SK8AUDIO_HAVE_SDL3)
        backend = "sdl3";
#else
        backend = "null";
#endif
    }
    Sink *s = nullptr;
    if (backend == "null")
        s = new ThreadSink(desc, "null", 2, true, std::string());
    else if (backend.compare(0, 4, "wav:") == 0)
        s = new ThreadSink(desc, "wav", desc.channels, true, backend.substr(4));
    else if (backend.compare(0, 8, "wavfast:") == 0)
        s = new ThreadSink(desc, "wavfast", desc.channels, false, backend.substr(8));
    else if (backend.compare(0, 5, "wav2:") == 0)
        s = new ThreadSink(desc, "wav2", 2, true, backend.substr(5));
#if defined(_WIN32)
    else if (backend == "xaudio2")
    {
        s = OpenXAudio2Sink(desc, &sWhy);
        if (!s)
        {
            // no device / no XAudio2: keep the mixer running on the null sink so the game's timing holds
            std::fprintf(stderr, "[sk8 audio] XAudio2 output unavailable (%s): no sound\n", sWhy.c_str());
            s = new ThreadSink(desc, "null", 2, true, std::string());
        }
    }
#elif defined(SK8AUDIO_HAVE_SDL3)
    else if (backend == "sdl3")
    {
        s = OpenSdl3Sink(desc, &sWhy);
        if (!s)
        {
            // no device / no sound server: keep the mixer running on the null sink so the game's timing holds
            std::fprintf(stderr, "[sk8 audio] SDL3 output unavailable (%s): no sound\n", sWhy.c_str());
            s = new ThreadSink(desc, "null", 2, true, std::string());
        }
    }
#endif
    else
    {
        sWhy = "unknown audio sink '" + backend + "'";
        if (why)
            *why = sWhy.c_str();
        return nullptr;
    }
    return s;
}

void CloseSink(Sink *sink)
{
    if (!sink)
        return;
    SinkBase *base = static_cast<SinkBase *>(sink);
    if (base->OnOwnThread())
    {
        base->RequestSelfDelete();
        sink->Stop();
        return;
    }
    sink->Stop();
    delete sink;
}

} // namespace audio
} // namespace sk8pc
