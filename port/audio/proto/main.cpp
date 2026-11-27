// sk8audio_proto: Skate 1 PC audio prototype.
//   decode <snr> <sns> <out.wav>       EA-XMA sound (SNR header + chunk data) -> float WAV via sk8xma
//   xas1 <in.wav> <out.xas> <out.wav>   game XAS1 encoder + decoder round trip, with timings
//   info                                build info
#include "eaxma_soft.h"
#include "xas1.h"
#include "../xma/sk8xma.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace sk8audio;

namespace {

std::vector<uint8_t> read_file(const char *path)
{
    std::vector<uint8_t> d;
    FILE *f = std::fopen(path, "rb");
    if (!f)
        return d;
    std::fseek(f, 0, SEEK_END);
    long n = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    d.resize(n);
    if (n && std::fread(d.data(), 1, n, f) != static_cast<size_t>(n))
        d.clear();
    std::fclose(f);
    return d;
}

bool write_file(const char *path, const void *p, size_t n)
{
    FILE *f = std::fopen(path, "wb");
    if (!f)
        return false;
    bool ok = std::fwrite(p, 1, n, f) == n;
    return std::fclose(f) == 0 && ok;
}

void put32(std::vector<uint8_t> &v, uint32_t x) { for (int i = 0; i < 4; i++) v.push_back(uint8_t(x >> (8 * i))); }
void put16(std::vector<uint8_t> &v, uint16_t x) { v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8)); }

bool write_wav(const char *path, const std::vector<std::vector<float>> &pl, int rate, size_t frames)
{
    int ch = static_cast<int>(pl.size());
    std::vector<uint8_t> h;
    uint32_t data = static_cast<uint32_t>(frames * ch * 4);
    h.insert(h.end(), { 'R', 'I', 'F', 'F' }); put32(h, 36 + data);
    h.insert(h.end(), { 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ' }); put32(h, 16);
    put16(h, 3); put16(h, uint16_t(ch)); put32(h, rate); put32(h, rate * ch * 4); put16(h, uint16_t(ch * 4)); put16(h, 32);
    h.insert(h.end(), { 'd', 'a', 't', 'a' }); put32(h, data);
    size_t base = h.size();
    h.resize(base + data);
    float *o = reinterpret_cast<float *>(h.data() + base);
    for (size_t i = 0; i < frames; i++)
        for (int c = 0; c < ch; c++)
            *o++ = i < pl[c].size() ? pl[c][i] : 0.0f;
    return write_file(path, h.data(), h.size());
}

bool read_wav(const char *path, std::vector<float> &inter, int &ch, int &rate)
{
    auto b = read_file(path);
    if (b.size() < 44 || std::memcmp(b.data(), "RIFF", 4))
        return false;
    size_t p = 12;
    int tag = 0, bits = 0;
    while (p + 8 <= b.size())
    {
        uint32_t sz; std::memcpy(&sz, &b[p + 4], 4);
        if (!std::memcmp(&b[p], "fmt ", 4))
        {
            uint16_t t, c, bp; uint32_t r;
            std::memcpy(&t, &b[p + 8], 2); std::memcpy(&c, &b[p + 10], 2); std::memcpy(&r, &b[p + 12], 4); std::memcpy(&bp, &b[p + 22], 2);
            tag = t; ch = c; rate = static_cast<int>(r); bits = bp;
        }
        else if (!std::memcmp(&b[p], "data", 4))
        {
            if (tag != 3 || bits != 32)
                return false;
            inter.resize(sz / 4);
            std::memcpy(inter.data(), &b[p + 8], sz);
            return true;
        }
        p += 8 + sz + (sz & 1);
    }
    return false;
}

// SndPlayer1::UnpackHeader (bit fields, most significant first, read a byte at a time).
struct Snr { int codec, channels, rate, playType, loop; uint32_t numSamples; };
struct Bits
{
    const uint8_t *b; unsigned pos = 0;
    uint32_t get(unsigned n)
    {
        uint32_t v = 0;
        while (n)
        {
            unsigned i = pos / 8, bp = pos % 8, nb = 8 - bp;
            if (nb > n) nb = n;
            v = (v << nb) | ((b[i] >> (8 - bp - nb)) & ((1u << nb) - 1));
            pos += nb; n -= nb;
        }
        return v;
    }
};
Snr parse_snr(const uint8_t *p)
{
    Bits g{ p };
    Snr s;
    g.get(4);
    s.codec = int(g.get(4)); s.channels = int(g.get(6)) + 1; s.rate = int(g.get(18));
    s.playType = int(g.get(2)); s.loop = int(g.get(1)); s.numSamples = g.get(29);
    return s;
}

double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

int cmd_decode(const char *snrPath, const char *snsPath, const char *outPath)
{
    auto hdr = read_file(snrPath), sns = read_file(snsPath);
    if (hdr.size() < 8 || sns.empty()) { std::fprintf(stderr, "read failed\n"); return 2; }
    Snr s = parse_snr(hdr.data());
    if (s.codec != 3) { std::fprintf(stderr, "codec %d is not EA-XMA\n", s.codec); return 2; }
    std::vector<std::vector<float>> out(s.channels);
    for (auto &v : out) v.reserve(s.numSamples + 8192);
    double t0 = now();
    EaXmaSoft dec(s.channels, s.rate);
    if (!dec.ok()) { std::fprintf(stderr, "sk8xma_open failed\n"); return 3; }
    size_t pos = 0; uint64_t samples = 0; int chunks = 0;
    while (pos + 8 <= sns.size() && samples < s.numSamples)
    {
        uint32_t w = be32(&sns[pos]), n = be32(&sns[pos + 4]);
        uint32_t size = w & 0x7FFFFFFF;
        if (size < 8 || pos + size > sns.size()) { std::fprintf(stderr, "bad chunk at %zu\n", pos); return 4; }
        if (!dec.decodeChunk(&sns[pos + 8], size - 8, out)) { std::fprintf(stderr, "bad pair data at %zu\n", pos); return 4; }
        samples += n; pos += size; chunks++;
        if (w >> 31) break;
    }
    size_t before = out[0].size();
    dec.finish(out);
    double t1 = now();
    size_t got = out[0].size();
    double secs = double(s.numSamples) / s.rate;
    std::printf("decode ch=%d rate=%d header_samples=%u chunk_samples=%llu chunks=%d decoded=%zu (before drain %zu) "
                "time=%.4fs audio=%.2fs speed=%.0fx cpu_per_stream=%.3f%% packet_errors=%d frames_in=%d frames_out=%d\n",
                s.channels, s.rate, s.numSamples, (unsigned long long)samples, chunks, got, before, t1 - t0, secs,
                secs / (t1 - t0), 100.0 * (t1 - t0) / secs, dec.mErrors, dec.mFramesIn, dec.mFramesOut);
    return write_wav(outPath, out, s.rate, s.numSamples) ? 0 : 5;
}

int cmd_xas1(const char *inPath, const char *xasPath, const char *outPath)
{
    std::vector<float> in; int ch = 0, rate = 0;
    if (!read_wav(inPath, in, ch, rate)) { std::fprintf(stderr, "need a float WAV\n"); return 2; }
    int frames = static_cast<int>(in.size() / ch);
    double t0 = now();
    auto enc = xas1_encode(in.data(), frames, ch);
    double t1 = now();
    std::vector<std::vector<float>> out;
    const int reps = 5;
    for (int r = 0; r < reps; r++)
        xas1_decode(enc.data(), frames, ch, out);
    double t2 = now();
    double secs = double(frames) / rate;
    double dec = (t2 - t1) / reps;
    std::printf("xas1 ch=%d rate=%d frames=%d bytes=%zu kbps=%.1f encode=%.3fs (%.0fx) decode=%.4fs (%.0fx) cpu_per_stream=%.3f%%\n",
                ch, rate, frames, enc.size(), enc.size() * 8.0 / secs / 1000.0, t1 - t0, secs / (t1 - t0), dec, secs / dec,
                100.0 * dec / secs);
    write_file(xasPath, enc.data(), enc.size());
    return write_wav(outPath, out, rate, frames) ? 0 : 5;
}

} // namespace

int main(int argc, char **argv)
{
    if (argc >= 5 && !std::strcmp(argv[1], "decode"))
        return cmd_decode(argv[2], argv[3], argv[4]);
    if (argc >= 5 && !std::strcmp(argv[1], "xas1"))
        return cmd_xas1(argv[2], argv[3], argv[4]);
    if (argc >= 2 && !std::strcmp(argv[1], "info"))
    {
        std::printf("sk8xma api %d, ffmpeg %s, pointer size %d\n", sk8xma_api_version(), sk8xma_ffmpeg_version(), int(sizeof(void *)));
        return 0;
    }
    std::fprintf(stderr, "usage: sk8audio_proto decode <snr> <sns> <out.wav> | xas1 <in.wav> <out.xas> <out.wav> | info\n");
    return 1;
}
