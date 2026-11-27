// sk8xma_census: decodes every EA-XMA sound of the data through the sk8xma library (loaded at run time, as the
// game loads it) and checks that each decodes to its header's sample count.
//
//   sk8xma_census <manifest.tsv> <out.tsv> [--threads N] [--wav <dir> --every K] [--ids a,b,c] [--limit N]
//                 [--loops | --chunk-streams]
//
// manifest: tools/xma_manifest.py (id, label, name, kind, channels, rate, samples, file, offset, loop start).
// out: id, kind, channels, rate, header samples, decoded samples, ok, packet/frame errors, peak, rms (dBFS).
// --wav writes float WAVs of every K-th sound (and of --ids) for the reference comparison (xma_compare.py).
// --loops decodes as SndPlayer1 feeds a looping sound: the chunk at the loop start is a new feed (FEEDTYPE_NEW),
//   so the part before it ends there (drained, trimmed, its length checked) and fresh decoders take the loop; the
//   loop itself replays that same stream. A loop start that is not at a chunk boundary is an error.
// --chunk-streams decodes every chunk as its own stream (evidence: RAM .abk chunks are independent streams).
#include "sk8xma_loader.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace {

int gForceRate = 0;   // --force-rate: decode with another rate than the header's (rate sensitivity check)
bool gChunkStreams = false;   // --chunk-streams: every chunk is its own XMA stream (fresh decoder, drained and trimmed)
bool gLoops = false;          // --loops: as SndPlayer1 feeds it, the chunk at the loop start begins a new stream

struct Row
{
    long id;
    std::string label, name, kind, file;
    int channels, rate;
    long long samples, offset;
    long long loopStart = -1;   // manifest column 10 (optional): loop start sample, -1 without a loop
};

struct Result
{
    long long decoded = 0;
    int errors = 0;
    int framesIn = 0, framesOut = 0;
    double peak = 0, rms = 0;
    bool readOk = true;
    int chunkMismatch = 0;   // --chunk-streams / --loops: streams whose decoded length differs from their sample count
    bool loopOffChunk = false;   // --loops: the loop start is not at a chunk boundary
};

uint32_t be32(const uint8_t *p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }

std::vector<std::string> split(const std::string &s, char c)
{
    std::vector<std::string> v;
    size_t a = 0;
    for (;;)
    {
        size_t b = s.find(c, a);
        v.push_back(s.substr(a, b == std::string::npos ? std::string::npos : b - a));
        if (b == std::string::npos)
            return v;
        a = b + 1;
    }
}

struct Sink
{
    std::vector<std::vector<float>> *out;
    int first;
};

void sinkFn(void *user, const float *const *planes, int channels, int samples)
{
    Sink *s = static_cast<Sink *>(user);
    for (int c = 0; c < channels; c++)
        (*s->out)[s->first + c].insert((*s->out)[s->first + c].end(), planes[c], planes[c] + samples);
}

void put32(std::vector<uint8_t> &v, uint32_t x) { for (int i = 0; i < 4; i++) v.push_back(uint8_t(x >> (8 * i))); }
void put16(std::vector<uint8_t> &v, uint16_t x) { v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8)); }

bool writeWav(const std::string &path, const std::vector<std::vector<float>> &pl, int rate, size_t frames)
{
    int ch = int(pl.size());
    std::vector<uint8_t> h;
    uint32_t data = uint32_t(frames * ch * 4);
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
    FILE *f = std::fopen(path.c_str(), "wb");
    if (!f)
        return false;
    bool ok = std::fwrite(h.data(), 1, h.size(), f) == h.size();
    return std::fclose(f) == 0 && ok;
}

Result decodeRow(const Sk8XmaApi *api, const Row &r, std::vector<std::vector<float>> *keep)
{
    Result res;
    FILE *f = std::fopen(r.file.c_str(), "rb");
    if (!f)
    {
        res.readOk = false;
        return res;
    }
    _fseeki64(f, r.offset, SEEK_SET);
    const int pairs = (r.channels + 1) / 2;
    std::vector<Sk8Xma *> dec(pairs);
    for (int p = 0; p < pairs; p++)
        dec[p] = api->open(r.channels - 2 * p >= 2 ? 2 : 1, gForceRate ? gForceRate : r.rate);
    std::vector<std::vector<float>> out(r.channels);
    for (auto &v : out)
        v.reserve(size_t(r.samples) + 8192);
    long long chunkSamples = 0;
    bool loopStreamStarted = false;
    std::vector<uint8_t> buf;
    // Ends the stream decoded so far (drain, end trim), checks its length, starts the next one on fresh decoders.
    auto endStream = [&](long long expected) {
        for (int p = 0; p < pairs; p++)
        {
            Sink s{ &out, 2 * p };
            int trim = api->drain(dec[p], sinkFn, &s);
            for (int c = 2 * p; c < 2 * p + 2 && c < r.channels; c++)
            {
                auto &v = out[c];
                v.resize(v.size() > size_t(trim) ? v.size() - trim : 0);
                if ((long long)v.size() != expected)
                {
                    res.chunkMismatch++;
                    if (getenv("SK8XMA_CENSUS_VERBOSE"))
                        std::fprintf(stderr, "id %ld stream end at %lld: decoded %zu (trim %d)\n", r.id, expected, v.size(), trim);
                }
            }
            api->reset(dec[p]);
        }
    };
    while (chunkSamples < r.samples)
    {
        uint8_t hdr[8];
        if (std::fread(hdr, 1, 8, f) != 8)
        {
            res.readOk = false;
            break;
        }
        uint32_t w = be32(hdr), n = be32(hdr + 4), size = w & 0x7FFFFFFF;
        if (size < 8)
        {
            res.readOk = false;
            break;
        }
        buf.resize(size - 8);
        if (std::fread(buf.data(), 1, buf.size(), f) != buf.size())
        {
            res.readOk = false;
            break;
        }
        if (gLoops && r.loopStart > 0 && chunkSamples == r.loopStart)
        {
            endStream(chunkSamples);
            loopStreamStarted = true;
        }
        size_t q = 0;
        for (int p = 0; p < pairs; p++)
        {
            if (q + 4 > buf.size())
            {
                res.readOk = false;
                break;
            }
            uint32_t bytes = be32(&buf[q]) >> 2;
            if (bytes < 4 || q + bytes > buf.size())
            {
                res.readOk = false;
                break;
            }
            Sink s{ &out, 2 * p };
            for (uint32_t o = 4; o < bytes; o += SK8XMA_PACKET_BYTES)
            {
                uint32_t k = bytes - o < SK8XMA_PACKET_BYTES ? bytes - o : SK8XMA_PACKET_BYTES;
                api->feed(dec[p], &buf[q + o], int(k), sinkFn, &s);
            }
            q += bytes;
        }
        chunkSamples += n;
        if (gChunkStreams && res.readOk)
            endStream(chunkSamples);
        if (!res.readOk || (w >> 31))
            break;
    }
    std::fclose(f);
    // SndPlayer1 starts the loop only where a chunk begins (numSamplesFed == loopStart)
    if (gLoops && r.loopStart > 0 && !loopStreamStarted)
        res.loopOffChunk = true;
    long long decoded = -1;
    for (int p = 0; p < pairs; p++)
    {
        Sink s{ &out, 2 * p };
        // (--chunk-streams: every chunk was drained already; errors and frame counts add up over resets)
        int trim = gChunkStreams ? 0 : api->drain(dec[p], sinkFn, &s);
        int a = 0, b = 0;
        api->stats(dec[p], &a, &b);
        res.framesIn += a;
        res.framesOut += b;
        res.errors += api->errors(dec[p]);
        api->close(dec[p]);
        for (int c = 2 * p; c < 2 * p + 2 && c < r.channels; c++)
        {
            auto &v = out[c];
            v.resize(v.size() > size_t(trim) ? v.size() - trim : 0);
            decoded = decoded < 0 ? (long long)v.size() : (std::min)(decoded, (long long)v.size());
        }
    }
    res.decoded = decoded < 0 ? 0 : decoded;
    double sum = 0;
    long long cnt = 0;
    for (auto &v : out)
        for (float x : v)
        {
            double a = std::fabs(x);
            if (a > res.peak)
                res.peak = a;
            sum += double(x) * x;
            cnt++;
        }
    res.rms = cnt ? std::sqrt(sum / cnt) : 0;
    if (keep)
        *keep = std::move(out);
    return res;
}

double db(double x) { return x > 0 ? 20.0 * std::log10(x) : -999.0; }

} // namespace

int main(int argc, char **argv)
{
    if (argc < 3)
    {
        std::fprintf(stderr, "usage: sk8xma_census <manifest.tsv> <out.tsv> [--threads N] [--wav dir --every K] [--ids a,b] [--limit N]\n");
        return 1;
    }
    int threads = int(std::thread::hardware_concurrency());
    std::string wavDir;
    long every = 0, limit = -1;
    std::set<long> ids;
    for (int i = 3; i < argc; i++)
    {
        if (!std::strcmp(argv[i], "--threads") && i + 1 < argc) threads = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--wav") && i + 1 < argc) wavDir = argv[++i];
        else if (!std::strcmp(argv[i], "--every") && i + 1 < argc) every = std::atol(argv[++i]);
        else if (!std::strcmp(argv[i], "--limit") && i + 1 < argc) limit = std::atol(argv[++i]);
        else if (!std::strcmp(argv[i], "--force-rate") && i + 1 < argc) gForceRate = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--chunk-streams")) gChunkStreams = true;
        else if (!std::strcmp(argv[i], "--loops")) gLoops = true;
        else if (!std::strcmp(argv[i], "--ids") && i + 1 < argc)
            for (auto &s : split(argv[++i], ','))
                ids.insert(std::atol(s.c_str()));
    }
    const Sk8XmaApi *api = sk8xma_api();
    if (!api)
    {
        std::fprintf(stderr, "sk8xma: %s\n", sk8xma_load_error());
        return 2;
    }
    std::printf("sk8xma api %d, FFmpeg %s, %d-bit\n", api->api_version(), api->ffmpeg_version(), int(sizeof(void *) * 8));

    std::vector<Row> rows;
    {
        FILE *f = std::fopen(argv[1], "rb");
        if (!f)
            return 2;
        char line[4096];
        std::fgets(line, sizeof(line), f);
        while (std::fgets(line, sizeof(line), f))
        {
            std::string s(line);
            while (!s.empty() && (s.back() == '\n' || s.back() == '\r'))
                s.pop_back();
            auto c = split(s, '\t');
            if (c.size() < 9)
                continue;
            Row r{ std::atol(c[0].c_str()), c[1], c[2], c[3], c[7], std::atoi(c[4].c_str()), std::atoi(c[5].c_str()),
                   std::atoll(c[6].c_str()), std::atoll(c[8].c_str()) };
            if (c.size() > 9 && !c[9].empty())
                r.loopStart = std::atoll(c[9].c_str());
            if (!ids.empty() && !every && !ids.count(r.id))
                continue;
            rows.push_back(r);
            if (limit > 0 && long(rows.size()) >= limit)
                break;
        }
        std::fclose(f);
    }

    std::vector<Result> results(rows.size());
    std::atomic<size_t> next{ 0 };
    auto t0 = std::chrono::steady_clock::now();
    auto work = [&]() {
        for (;;)
        {
            size_t i = next++;
            if (i >= rows.size())
                return;
            const Row &r = rows[i];
            bool wav = !wavDir.empty() && ((every && r.id % every == 0) || ids.count(r.id));
            std::vector<std::vector<float>> pcm;
            results[i] = decodeRow(api, r, wav ? &pcm : nullptr);
            if (wav)
                writeWav(wavDir + "/" + std::to_string(r.id) + ".wav", pcm, r.rate, size_t(results[i].decoded));
        }
    };
    std::vector<std::thread> pool;
    for (int t = 0; t < (threads > 0 ? threads : 1); t++)
        pool.emplace_back(work);
    for (auto &t : pool)
        t.join();
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    FILE *o = std::fopen(argv[2], "wb");
    if (!o)
        return 3;
    std::fprintf(o, "id\tkind\tchannels\trate\tsamples\tdecoded\tok\terrors\tframes_in\tframes_out\tpeak_db\trms_db\tlabel\tname\n");
    std::map<std::string, std::pair<long, long>> byKind;
    long bad = 0, errs = 0;
    double audio = 0;
    for (size_t i = 0; i < rows.size(); i++)
    {
        const Row &r = rows[i];
        const Result &x = results[i];
        bool ok = x.readOk && x.decoded == r.samples && x.chunkMismatch == 0 && !x.loopOffChunk;
        bad += !ok;
        errs += x.errors != 0;
        audio += double(r.samples) / r.rate;
        auto &k = byKind[r.kind];
        k.first++;
        k.second += !ok;
        std::fprintf(o, "%ld\t%s\t%d\t%d\t%lld\t%lld\t%d\t%d\t%d\t%d\t%.2f\t%.2f\t%s\t%s\n", r.id, r.kind.c_str(), r.channels,
                     r.rate, r.samples, x.decoded, ok ? 1 : 0, x.errors, x.framesIn, x.framesOut, db(x.peak), db(x.rms),
                     r.label.c_str(), r.name.c_str());
    }
    std::fclose(o);
    std::printf("%zu sounds, %.1f h of audio, %.1f s wall (%d threads): %ld not equal to the header sample count, "
                "%ld with packet/frame errors\n", rows.size(), audio / 3600, secs, threads, bad, errs);
    for (auto &k : byKind)
        std::printf("  %-8s %6ld sounds, %ld bad\n", k.first.c_str(), k.second.first, k.second.second);
    return bad ? 4 : 0;
}
