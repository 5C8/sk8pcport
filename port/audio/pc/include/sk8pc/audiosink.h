// sk8pc/audiosink.h - the PC audio output: a pull-model sink behind rwaudiocore's Dac (dac_pc.cpp).
//
// The Dac mixes 256-frame packets of 6 channels (5.1, wave order FL FR FC LFE BL BR), float, 48 kHz, as on the
// console. A sink owns the output thread: it pulls one packet at a time from the Dac (PullFn) whenever the
// device has room for one, so the device buffer is the mixer quantum (about 5.3 ms) times the queue depth.
// When the device has fewer than 6 channels the sink folds the 5.1 packet down to stereo (or mono).
//
// Backends (SK8_AUDIO_SINK or the --audio option chooses; default: the platform's):
//   xaudio2     Windows: XAudio2 2.9 of the system (XAudio2_9.dll, Windows 10+; no redistributable)
//   null        no device: pulls at the real-time rate and discards (headless runs)
//   wav:<path>  writes the device signal to a float WAV file, at the real-time rate or as fast as the
//               consumer allows (wavfast:<path>); for tests
//   (later: sdl3 / pipewire on Linux, aaudio on Android, behind the same interface)
#ifndef SK8PC_AUDIOSINK_H
#define SK8PC_AUDIOSINK_H

namespace sk8pc {
namespace audio {

/// Fills frames * channels interleaved floats (the channels given to OpenSink). Called on the sink's thread.
typedef void (*PullFn)(void *user, float *interleaved, int frames);

struct SinkDesc
{
    int sampleRate;       ///< 48000
    int channels;         ///< 6
    int framesPerPacket;  ///< 256
    int queuedPackets;    ///< packets queued on the device (latency = queuedPackets * framesPerPacket)
    PullFn pull;
    void *user;
    const char *backend;  ///< NULL: SK8_AUDIO_SINK, else the platform default
    const char *threadName;
};

class Sink
{
public:
    virtual ~Sink() {}
    /// Channels of the device signal (6 or more: 5.1 passes through; 2: stereo fold-down; 1: mono).
    virtual int DeviceChannels() const = 0;
    virtual const char *BackendName() const = 0;
    /// Starts / stops pulling. Stop returns once the thread no longer calls PullFn.
    virtual bool Start() = 0;
    virtual void Stop() = 0;
    /// Packets pulled so far, device underruns seen (packets the device played as silence).
    virtual unsigned long long PacketsPulled() const = 0;
    virtual unsigned long long Underruns() const = 0;
};

/// Opens the sink; NULL when no backend can be opened (why receives a reason). Close with CloseSink.
Sink *OpenSink(const SinkDesc &desc, const char **why);
void CloseSink(Sink *sink);

/// Folds an interleaved 5.1 packet (wave order) down to outChannels (1 or 2), in place safe for out != in.
void FoldDown51(const float *in51, float *out, int frames, int outChannels);

} // namespace audio
} // namespace sk8pc

#endif // SK8PC_AUDIOSINK_H
