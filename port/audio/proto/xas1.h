// XAS1 ADPCM (rwaudiocore Xas1Enc / Xas1Dec, codec 4 of SndPlayer1): host-side port of the game's own
// encoder (source/packages/rwaudiocore/3.02.00/source/encoders/encxas1.cpp) and decoder
// (decoders/decxas1process.cpp) for the codec evaluation. 128 samples per channel -> 76 bytes.
#pragma once
#include <cstdint>
#include <vector>

namespace sk8audio {

constexpr int kXasBlockSamples = 128;
constexpr int kXasBlockBytes = 76;

// Encodes interleaved float frames (numFrames * channels); the tail is padded with the last frame like
// Xas1Enc::Flush. Output: per 128-frame block, one 76-byte group per channel.
std::vector<uint8_t> xas1_encode(const float *interleaved, int numFrames, int channels);

// Decodes `numFrames` frames from XAS1 groups into planar float (channels vectors).
void xas1_decode(const uint8_t *src, int numFrames, int channels, std::vector<std::vector<float>> &out);

} // namespace sk8audio
