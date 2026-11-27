// Shared by the sink backends (not part of the interface).
#ifndef SK8PC_AUDIOSINK_INTERNAL_H
#define SK8PC_AUDIOSINK_INTERNAL_H

#include "sk8pc/audiosink.h"

#include <atomic>
#include <string>
#include <vector>

namespace sk8pc {
namespace audio {

class SinkBase : public Sink
{
public:
    explicit SinkBase(const SinkDesc &desc);
    ~SinkBase() override;
    unsigned long long PacketsPulled() const override { return mPulled; }
    /// CloseSink from the sink's own thread (a Dac released by a command its pull ran): the thread ends and deletes
    /// the sink itself once the pull returns.
    virtual bool OnOwnThread() const = 0;
    void RequestSelfDelete() { mDeleteOnExit = true; }

protected:
    /// Pulls one packet from the Dac and converts it to deviceChannels interleaved channels into out.
    void PullDevicePacket(float *out, int deviceChannels);

    SinkDesc mDesc;
    std::vector<float> mPacket;
    std::atomic<unsigned long long> mPulled{ 0 };
    std::atomic<bool> mDeleteOnExit{ false };
};

void SetCurrentThreadName(const char *name);

#if defined(_WIN32)
Sink *OpenXAudio2Sink(const SinkDesc &desc, std::string *why);
#elif defined(SK8AUDIO_HAVE_SDL3)
Sink *OpenSdl3Sink(const SinkDesc &desc, std::string *why);
#endif

} // namespace audio
} // namespace sk8pc

#endif
