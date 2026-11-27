// Port of the game's XAS1 encoder/decoder (see xas1.h). Arithmetic follows encxas1.cpp/decxas1process.cpp.
#include "xas1.h"
#include <cmath>
#include <cstring>

namespace sk8audio {
namespace {

constexpr int kMiniSamples = 32, kMiniGroup = 4, kMiniBytes = 19, kMiniDataBytes = 15;

const float kEncFilter[4][2] = { { 0.0f, 0.0f }, { -0.9375f, 0.0f }, { -1.796875f, 0.8125f }, { -1.53125f, 0.859375f } };
const float kDecFilter[4][2] = { { 0.0f, 0.0f }, { 0.9375f, 0.0f }, { 1.796875f, -0.8125f }, { 1.53125f, -0.859375f } };

inline float fabs_(float v) { return v > 0 ? v : -v; }

void custom_interleave(const uint8_t *src, uint8_t *dst)
{
    for (int i = 0; i < kMiniGroup; i++)
        std::memcpy(dst + i * 4, src + i * kMiniBytes, 4);
    const uint8_t *s = src + 4;
    uint8_t *d = dst + kMiniGroup * 4;
    for (int i = 0; i < kMiniDataBytes; i++)
    {
        for (int j = 0; j < kMiniGroup; j++)
            d[j] = s[i + j * kMiniBytes];
        d += kMiniGroup;
    }
}

// Xas1Enc::EncodeBlock (3.02.00 variant).
void encode_block(const float *src, uint8_t *dest, int channels)
{
    float dstarr[4][kMiniSamples - 2];
    float maxerror[4];
    uint8_t blocks[kXasBlockBytes];
    int filter = 0;
    for (int chan = 0; chan < channels; chan++)
    {
        uint8_t *pg = blocks;
        const float *ps = src;
        for (int sb = 0; sb < kMiniGroup; sb++)
        {
            float minError = 1e9f;
            int s2 = static_cast<int>(ps[chan] * 32767.0f + 8.0f) & ~0xF;
            int s1 = static_cast<int>(ps[channels + chan] * 32767.0f + 8.0f) & ~0xF;
            if (s2 > 0x7FF0) s2 = 0x7FF0;
            if (s1 > 0x7FF0) s1 = 0x7FF0;
            const float *smp = ps + 2 * channels + chan;
            for (int j = 0; j < 4; j++)
            {
                int smp1 = s1, smp2 = s2;
                maxerror[j] = 0.0f;
                for (int i = 0; i < kMiniSamples - 2; i++)
                {
                    dstarr[j][i] = smp[i * channels] * 32767.0f;
                    float e = kEncFilter[j][0] * smp1 + kEncFilter[j][1] * smp2 + smp[i * channels] * 32767.0f;
                    float ae = fabs_(e);
                    if (maxerror[j] < ae) maxerror[j] = ae;
                    smp2 = smp1;
                    smp1 = static_cast<int>(smp[i * channels] * 32767.0f);
                }
                if (minError > maxerror[j]) { minError = maxerror[j]; filter = j; }
                if (j == 0 && maxerror[0] <= 7.0f) { filter = 0; break; }
            }
            ps += kMiniSamples * channels;
            int peak = static_cast<int>(maxerror[filter]);
            if (peak > 0x7FFF) peak = 0x7FFF; else if (peak < -0x8000) peak = -0x8000;
            int shift, bit = 1 << 14;
            for (shift = 0; shift < 12; shift++, bit >>= 1)
                if ((peak + (bit >> 3)) & bit) break;
            float d2 = static_cast<float>(s2), d1 = static_cast<float>(s1);
            s2 |= filter; s1 |= shift;
            pg[0] = static_cast<uint8_t>(s2); pg[1] = static_cast<uint8_t>(s2 >> 8);
            pg[2] = static_cast<uint8_t>(s1); pg[3] = static_cast<uint8_t>(s1 >> 8);
            pg += 4;
            for (int i = 0; i < kMiniSamples - 2; ++i)
            {
                float output = dstarr[filter][i] + kEncFilter[filter][0] * d1 + kEncFilter[filter][1] * d2;
                int q = (static_cast<int>(output * (1L << shift)) + 0x800) & ~0xFFF;
                if (q > 0x7FFF) q = 0x7FFF; else if (q < -0x8000) q = -0x8000;
                if (i & 1) { *pg |= (q >> 12) & 0x0F; ++pg; }
                else *pg = static_cast<uint8_t>((q >> 8) & 0xF0);
                float decoded = static_cast<float>(q >> shift);
                float diff = decoded - (kEncFilter[filter][0] * d1 + kEncFilter[filter][1] * d2);
                d2 = d1; d1 = diff;
            }
        }
        custom_interleave(blocks, dest);
        dest += kXasBlockBytes;
    }
}

// Xas1Dec::DecodeChannel.
void decode_channel(const uint8_t *p, float *dst)
{
    static float shiftLut[13];
    static bool init = false;
    if (!init)
    {
        for (int s = 0; s < 13; s++)
            shiftLut[s] = static_cast<float>(1 << (12 - s)) * (1.0f / static_cast<float>(1ull << (15 + 12 + 16)));
        init = true;
    }
    float f0[4], f1[4], sm[4];
    for (int b = 0; b < 4; b++)
    {
        int filt = p[0] & 0x0F;
        f0[b] = kDecFilter[filt & 3][0]; f1[b] = kDecFilter[filt & 3][1];
        dst[b * kMiniSamples] = static_cast<float>((p[0] & 0xF0) + (static_cast<int8_t>(p[1]) << 8)) * (1.0f / 32768.0f);
        int shift = p[2] & 0x0F;
        sm[b] = shiftLut[shift > 12 ? 12 : shift];
        dst[b * kMiniSamples + 1] = static_cast<float>((p[2] & 0xF0) + (static_cast<int8_t>(p[3]) << 8)) * (1.0f / 32768.0f);
        p += 4;
    }
    float *d = dst + 2;
    for (int i = 0; i < 15; ++i)
    {
        for (int b = 0; b < 4; b++)
        {
            int s0 = static_cast<int>(static_cast<uint32_t>(p[b] >> 4) << 28);
            int s1 = static_cast<int>(static_cast<uint32_t>(p[b]) << 28);
            float *t = d + b * kMiniSamples;
            t[0] = s0 * sm[b] + f0[b] * t[-1] + f1[b] * t[-2];
            t[1] = s1 * sm[b] + f0[b] * t[0] + f1[b] * t[-1];
        }
        d += 2; p += 4;
    }
}

} // namespace

std::vector<uint8_t> xas1_encode(const float *in, int numFrames, int channels)
{
    int blocks = (numFrames + kXasBlockSamples - 1) / kXasBlockSamples;
    std::vector<uint8_t> out(static_cast<size_t>(blocks) * kXasBlockBytes * channels);
    std::vector<float> tmp(static_cast<size_t>(kXasBlockSamples) * channels);
    for (int b = 0; b < blocks; b++)
    {
        int first = b * kXasBlockSamples;
        int n = numFrames - first < kXasBlockSamples ? numFrames - first : kXasBlockSamples;
        const float *src = in + static_cast<size_t>(first) * channels;
        if (n < kXasBlockSamples)
        {
            std::memcpy(tmp.data(), src, sizeof(float) * n * channels);
            for (int j = n; j < kXasBlockSamples; j++)
                for (int k = 0; k < channels; k++)
                    tmp[j * channels + k] = tmp[(n - 1) * channels + k];
            src = tmp.data();
        }
        encode_block(src, out.data() + static_cast<size_t>(b) * kXasBlockBytes * channels, channels);
    }
    return out;
}

void xas1_decode(const uint8_t *src, int numFrames, int channels, std::vector<std::vector<float>> &out)
{
    int blocks = (numFrames + kXasBlockSamples - 1) / kXasBlockSamples;
    out.assign(channels, std::vector<float>(static_cast<size_t>(blocks) * kXasBlockSamples));
    for (int b = 0; b < blocks; b++)
        for (int c = 0; c < channels; c++)
        {
            decode_channel(src, out[c].data() + static_cast<size_t>(b) * kXasBlockSamples);
            src += kXasBlockBytes;
        }
    for (auto &v : out)
        v.resize(numFrames);
}

} // namespace sk8audio
