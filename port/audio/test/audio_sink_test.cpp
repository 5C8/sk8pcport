// sk8audio_sink_test: opens the platform audio sink (default backend, or argv[1]) with the Dac's format and
// lets it pull silence for two seconds; checks the pull rate (48000 / 256 packets per second) and underruns.
// Silent on purpose: it can run while someone uses the machine's speakers.
#include "sk8pc/audiosink.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>

static std::atomic<int> gPulls{ 0 };

static void Pull(void *, float *out, int frames)
{
    std::memset(out, 0, sizeof(float) * 6 * frames);
    ++gPulls;
}

int main(int argc, char **argv)
{
    sk8pc::audio::SinkDesc d;
    d.sampleRate = 48000;
    d.channels = 6;
    d.framesPerPacket = 256;
    d.queuedPackets = 3;
    d.pull = Pull;
    d.user = nullptr;
    d.backend = argc > 1 ? argv[1] : nullptr;
    d.threadName = "sink test";
    const char *why = "";
    sk8pc::audio::Sink *s = sk8pc::audio::OpenSink(d, &why);
    if (!s)
    {
        std::printf("no sink: %s\n", why);
        return 1;
    }
    std::printf("backend %s, device channels %d\n", s->BackendName(), s->DeviceChannels());
    s->Start();
    std::this_thread::sleep_for(std::chrono::seconds(1));
    const int p0 = gPulls;
    std::this_thread::sleep_for(std::chrono::seconds(2));
    const int p1 = gPulls;
    const unsigned long long underruns = s->Underruns();
    sk8pc::audio::CloseSink(s);
    const double rate = (p1 - p0) / 2.0;
    std::printf("pulls/s %.1f (expected %.1f), underruns %llu\n", rate, 48000.0 / 256, underruns);
    return rate > 180 && rate < 195 ? 0 : 2;
}
