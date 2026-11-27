// sk8pc audio sink: SDL3 backend (Linux and other non-Windows hosts: PipeWire, PulseAudio or ALSA, whichever SDL
// finds at run time). An audio stream bound to the default playback device in the device's channel layout (5.1 when
// it has 6 or more channels, else stereo / mono through FoldDown51); the sink thread keeps `queuedPackets` mixer
// packets queued on the stream and pulls the next one from the Dac whenever the queue drops below that, so the Dac
// mixes on this thread, as on the console and with XAudio2.
#include "audiosink_internal.h"

#if !defined(_WIN32) && defined(SK8AUDIO_HAVE_SDL3)

#include <SDL3/SDL.h>

#include <chrono>
#include <cstdio>
#include <thread>

namespace sk8pc {
namespace audio {

namespace {

class Sdl3Sink : public SinkBase
{
public:
    explicit Sdl3Sink(const SinkDesc &desc) : SinkBase(desc) {}

    ~Sdl3Sink() override
    {
        Stop();
        if (mStream)
            SDL_DestroyAudioStream(mStream);
    }

    bool Open(std::string *why)
    {
        if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO))
        {
            *why = std::string("SDL audio init: ") + SDL_GetError();
            return false;
        }
        SDL_AudioSpec device{};
        int deviceFrames = 0;
        int deviceChannels = 2;
        if (SDL_GetAudioDeviceFormat(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &device, &deviceFrames))
            deviceChannels = device.channels;
        mDeviceChannels = deviceChannels >= mDesc.channels ? mDesc.channels : (deviceChannels >= 2 ? 2 : 1);
        SDL_AudioSpec spec{};
        spec.format = SDL_AUDIO_F32;
        spec.channels = mDeviceChannels;
        spec.freq = mDesc.sampleRate;
        mStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (!mStream)
        {
            *why = std::string("SDL_OpenAudioDeviceStream: ") + SDL_GetError();
            return false;
        }
        mPacketBytes = mDesc.framesPerPacket * mDeviceChannels * int(sizeof(float));
        mBuffer.assign(size_t(mDesc.framesPerPacket) * mDeviceChannels, 0.0f);
        mDriver = SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "?";
        std::fprintf(stderr, "[sk8 audio] SDL3 output: driver %s, %d channels, %d Hz (device %d ch, %d frames)\n",
                     mDriver.c_str(), mDeviceChannels, mDesc.sampleRate, deviceChannels, deviceFrames);
        return true;
    }

    int DeviceChannels() const override { return mDeviceChannels; }
    const char *BackendName() const override { return "sdl3"; }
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
        if (mThread.joinable())
            mThread.join();
        if (mStream)
            SDL_PauseAudioStreamDevice(mStream);
    }

private:
    void Run()
    {
        SetCurrentThreadName(mDesc.threadName ? mDesc.threadName : "sk8 audio");
        const int target = mPacketBytes * mDesc.queuedPackets;
        // prime the queue, then let the device run
        for (int i = 0; i < mDesc.queuedPackets && mRun; ++i)
            PushPacket();
        SDL_ResumeAudioStreamDevice(mStream);
        const auto packetTime = std::chrono::microseconds(1000000LL * mDesc.framesPerPacket / mDesc.sampleRate);
        while (mRun)
        {
            const int queued = SDL_GetAudioStreamQueued(mStream);
            if (queued < 0)
                break;
            if (queued == 0)
                ++mUnderruns;
            if (queued < target)
            {
                PushPacket();
                continue;
            }
            // wait for about a quarter packet of playback
            std::this_thread::sleep_for(packetTime / 4);
        }
        if (mDeleteOnExit)
        {
            mThread.detach();
            delete this;
        }
    }

    void PushPacket()
    {
        PullDevicePacket(mBuffer.data(), mDeviceChannels);
        SDL_PutAudioStreamData(mStream, mBuffer.data(), mPacketBytes);
    }

    SDL_AudioStream *mStream = nullptr;
    std::vector<float> mBuffer;
    std::string mDriver;
    int mDeviceChannels = 2;
    int mPacketBytes = 0;
    std::atomic<bool> mRun{false};
    std::atomic<unsigned long long> mUnderruns{0};
    std::thread mThread;
};

}  // namespace

Sink *OpenSdl3Sink(const SinkDesc &desc, std::string *why)
{
    Sdl3Sink *s = new Sdl3Sink(desc);
    if (!s->Open(why))
    {
        delete s;
        return nullptr;
    }
    return s;
}

}  // namespace audio
}  // namespace sk8pc

#endif
