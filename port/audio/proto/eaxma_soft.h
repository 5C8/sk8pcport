// Software EA-XMA decoding over sk8xma (the FFmpeg-backed DLL): the shape a PC EaXmaDec would take.
// One sk8xma instance per EA pair; a chunk's payload is split by the per-pair header words and each
// pair's bytes are fed as 2048-byte XMA packets (EaXmaDec::Service does the same with the hardware).
#pragma once
#include <cstdint>
#include <vector>

struct Sk8Xma;

namespace sk8audio {

class EaXmaSoft
{
public:
    EaXmaSoft(int channels, int sampleRate);
    ~EaXmaSoft();
    bool ok() const { return mOk; }
    // Decodes one chunk payload (after the 8-byte chunk header). Appends planar output to `out`.
    bool decodeChunk(const uint8_t *payload, uint32_t bytes, std::vector<std::vector<float>> &out);
    void reset();
    // End of the sound: drains the decoders' last frame.
    void finish(std::vector<std::vector<float>> &out);

private:
    struct Pair { Sk8Xma *x; int ch; int first; };
    std::vector<Pair> mPairs;
    int mChannels;
    bool mOk = true;
public:
    int mErrors = 0, mFramesIn = 0, mFramesOut = 0;
};

uint32_t be32(const uint8_t *p);

} // namespace sk8audio
