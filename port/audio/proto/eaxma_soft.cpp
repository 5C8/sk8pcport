#include "eaxma_soft.h"
#include "../xma/sk8xma.h"

namespace sk8audio {

uint32_t be32(const uint8_t *p)
{
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}

EaXmaSoft::EaXmaSoft(int channels, int sampleRate) : mChannels(channels)
{
    for (int c = 0; c < channels; c += 2)
    {
        int n = channels - c >= 2 ? 2 : 1;
        Sk8Xma *x = sk8xma_open(n, sampleRate);
        if (!x)
            mOk = false;
        mPairs.push_back({ x, n, c });
    }
}

EaXmaSoft::~EaXmaSoft()
{
    for (auto &p : mPairs)
        sk8xma_close(p.x);
}

void EaXmaSoft::reset()
{
    for (auto &p : mPairs)
        sk8xma_reset(p.x);
}

namespace {
struct SinkCtx { std::vector<std::vector<float>> *out; int first; };
void sink(void *user, const float *const *planes, int channels, int samples)
{
    SinkCtx *s = static_cast<SinkCtx *>(user);
    for (int c = 0; c < channels; c++)
        (*s->out)[s->first + c].insert((*s->out)[s->first + c].end(), planes[c], planes[c] + samples);
}
} // namespace

bool EaXmaSoft::decodeChunk(const uint8_t *payload, uint32_t bytes, std::vector<std::vector<float>> &out)
{
    if (out.size() < static_cast<size_t>(mChannels))
        out.resize(mChannels);
    const uint8_t *p = payload, *end = payload + bytes;
    for (auto &pair : mPairs)
    {
        if (p + 4 > end)
            return false;
        uint32_t n = (be32(p) >> 2);      // bytes incl. the word; low 2 bits: XMA decoder table
        if (n < 4 || p + n > end)
            return false;
        const uint8_t *d = p + 4;
        uint32_t left = n - 4;
        SinkCtx ctx{ &out, pair.first };
        while (left)
        {
            uint32_t k = left > SK8XMA_PACKET_BYTES ? SK8XMA_PACKET_BYTES : left;
            if (sk8xma_feed(pair.x, d, static_cast<int>(k), sink, &ctx) < 0)
                mErrors++;
            d += k; left -= k;
        }
        p += n;
    }
    return true;
}

void EaXmaSoft::finish(std::vector<std::vector<float>> &out)
{
    for (auto &p : mPairs) { int a, b; sk8xma_stats(p.x, &a, &b); mFramesIn += a; mFramesOut += b; mErrors += sk8xma_errors(p.x); }
    if (out.size() < static_cast<size_t>(mChannels))
        out.resize(mChannels);
    for (auto &pair : mPairs)
    {
        SinkCtx ctx{ &out, pair.first };
        int trim = sk8xma_drain(pair.x, sink, &ctx);
        for (int c = 0; c < pair.ch; c++)
        {
            auto &v = out[pair.first + c];
            v.resize(v.size() > static_cast<size_t>(trim) ? v.size() - trim : 0);
        }
    }
}

} // namespace sk8audio
