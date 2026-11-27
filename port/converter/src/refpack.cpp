#include "sk8conv/refpack.h"
#include "sk8conv/endian.h"

#include <algorithm>
#include <memory>

namespace sk8 {

bool refpack_parse_header(const uint8_t* p, size_t n, RefpackHeader* h) {
    if (n < 2) return false;
    unsigned sig = (unsigned(p[0]) << 8) | p[1];
    if ((sig & 0x3EFF) != 0x10FB) return false;
    unsigned width = (sig & 0x8000) ? 4 : 3;
    size_t pos = 2 + ((sig & 0x0100) ? width : 0);   // optional compressed-size field
    if (n < pos + width) return false;
    uint32_t size = 0;
    for (unsigned i = 0; i < width; ++i) size = (size << 8) | p[pos + i];
    if (h) {
        h->header_size = uint32_t(pos + width);
        h->unpacked_size = size;
    }
    return true;
}

bool refpack_sniff(const uint8_t* p, size_t n, uint64_t packed_size, uint32_t* unpacked_size) {
    RefpackHeader h;
    if (!refpack_parse_header(p, n, &h)) return false;
    // best case is 1028 bytes out of a 4-byte command
    if (h.unpacked_size == 0 || uint64_t(h.unpacked_size) / 300 > packed_size) return false;
    if (unpacked_size) *unpacked_size = h.unpacked_size;
    return true;
}

void refpack_decompress(const uint8_t* src, size_t n, std::vector<uint8_t>& out, size_t* consumed) {
    RefpackHeader h;
    if (!refpack_parse_header(src, n, &h)) throw Error("not a RefPack stream");
    const size_t size = h.unpacked_size;
    out.resize(size);
    uint8_t* const d0 = out.data();
    size_t d = 0;
    size_t s = h.header_size;

    auto need_src = [&](size_t k) {
        if (k > n - s) throw Error("RefPack: input truncated");
    };
    auto literals = [&](size_t run) {
        if (!run) return;
        need_src(run);
        if (run > size - d) throw Error("RefPack: output overrun (literals)");
        memcpy(d0 + d, src + s, run);
        d += run;
        s += run;
    };
    auto reference = [&](size_t dist, size_t run) {
        if (dist > d) throw Error("RefPack: reference before start of output");
        if (run > size - d) throw Error("RefPack: output overrun (reference)");
        const uint8_t* ref = d0 + d - dist;
        uint8_t* dst = d0 + d;
        if (dist >= run) {
            memcpy(dst, ref, run);
        } else {
            for (size_t i = 0; i < run; ++i) dst[i] = ref[i];   // overlapping: byte by byte
        }
        d += run;
    };

    for (;;) {
        need_src(1);
        unsigned first = src[s++];
        if (!(first & 0x80)) {                       // short: dist <= 1024, len 3..10
            need_src(1);
            unsigned second = src[s++];
            literals(first & 3);
            reference(((first & 0x60) << 3) + second + 1, ((first & 0x1C) >> 2) + 3);
        } else if (!(first & 0x40)) {                // long: dist <= 16384, len 4..67
            need_src(2);
            unsigned second = src[s++], third = src[s++];
            literals(second >> 6);
            reference(((second & 0x3F) << 8) + third + 1, (first & 0x3F) + 4);
        } else if (!(first & 0x20)) {                // very long: dist <= 131072, len 5..1028
            need_src(3);
            unsigned second = src[s++], third = src[s++], fourth = src[s++];
            literals(first & 3);
            reference((((first & 0x10) >> 4) << 16) + (second << 8) + third + 1,
                      (((first & 0x0C) >> 2) << 8) + fourth + 5);
        } else {
            size_t run = ((first & 0x1F) << 2) + 4;  // literal block
            if (run <= 112) {
                literals(run);
            } else {
                literals(first & 3);                 // end of stream (+0..3 literals)
                break;
            }
        }
    }
    if (d != size) throw Error(strf("RefPack: stream ended at %zu of %zu bytes", d, size));
    if (consumed) *consumed = s;
}

namespace {

const uint32_t kWindow = 1u << 17;
const uint32_t kMaxDist = kWindow - 1;     // MAX_LOOKBACK_LONG: safe for the 128 KB ring decoders
const uint32_t kMaxLen = 1028;
const unsigned kHashBits = 16;
const uint32_t kNone = 0xFFFFFFFFu;

inline uint32_t hash3(const uint8_t* p) {
    uint32_t v = uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16);
    return (v * 0x9E3779B1u) >> (32 - kHashBits);
}

inline bool usable(uint32_t len, uint32_t dist) {
    return len >= 5 || (len == 4 && dist <= 16384) || (len == 3 && dist <= 1024);
}

} // namespace

void refpack_compress(const uint8_t* src, size_t n, std::vector<uint8_t>& out, int effort) {
    if (n > 0xFFFFFFF0u) throw Error("RefPack: input too large");
    if (effort < 1) effort = 1;
    out.clear();
    out.reserve(n / 2 + 64);
    if (n > 0xFFFFFF) {
        out.push_back(0x90);
        out.push_back(0xFB);
        out.push_back(uint8_t(n >> 24));
    } else {
        out.push_back(0x10);
        out.push_back(0xFB);
    }
    out.push_back(uint8_t(n >> 16));
    out.push_back(uint8_t(n >> 8));
    out.push_back(uint8_t(n));

    std::unique_ptr<uint32_t[]> head(new uint32_t[size_t(1) << kHashBits]);
    std::unique_ptr<uint32_t[]> prev(new uint32_t[kWindow]);
    std::fill(head.get(), head.get() + (size_t(1) << kHashBits), kNone);
    const uint32_t mask = kWindow - 1;
    const uint32_t N = uint32_t(n);

    auto insert = [&](uint32_t p) {
        if (p + 3 > N) return;
        uint32_t k = hash3(src + p);
        prev[p & mask] = head[k];
        head[k] = p;
    };

    // Emits whole 4..112 byte literal blocks; leaves 0..3 literals for the next command.
    auto flush = [&](uint32_t lit_start, uint32_t end) -> uint32_t {
        uint32_t num = end - lit_start;
        while (num > 3) {
            uint32_t k = std::min<uint32_t>(num & ~3u, 112);
            out.push_back(uint8_t(0xE0 + ((k - 4) >> 2)));
            out.insert(out.end(), src + lit_start, src + lit_start + k);
            lit_start += k;
            num -= k;
        }
        return lit_start;
    };

    uint32_t pos = 0, lit_start = 0, misses = 0;
    while (pos < N) {
        uint32_t best = 0, best_dist = 0;
        if (pos + 3 <= N) {
            const uint32_t max_len = std::min<uint32_t>(N - pos, kMaxLen);
            uint32_t cand = head[hash3(src + pos)];
            int chain = effort;
            while (cand != kNone && chain--) {
                uint32_t dist = pos - cand;
                if (dist > kMaxDist) break;
                if (src[cand + best] == src[pos + best] && src[cand] == src[pos]) {
                    uint32_t len = 0;
                    while (len < max_len && src[cand + len] == src[pos + len]) ++len;
                    if (len > best && usable(len, dist)) {
                        best = len;
                        best_dist = dist;
                        if (len == max_len) break;
                    }
                }
                cand = prev[cand & mask];
            }
        }
        if (best == 0) {
            insert(pos);
            // incompressible data (audio, DXT): step faster the longer nothing matches
            uint32_t step = 1 + (misses >> 6);
            ++misses;
            pos = (step > N - pos) ? N : pos + step;
            continue;
        }
        misses = 0;
        lit_start = flush(lit_start, pos);
        uint32_t lits = pos - lit_start;
        uint32_t dd = best_dist - 1;
        if (best <= 10 && best_dist <= 1024) {
            out.push_back(uint8_t(((dd >> 3) & 0x60) | ((best - 3) << 2) | lits));
            out.push_back(uint8_t(dd));
        } else if (best <= 67 && best_dist <= 16384) {
            out.push_back(uint8_t(0x80 | (best - 4)));
            out.push_back(uint8_t((lits << 6) | (dd >> 8)));
            out.push_back(uint8_t(dd));
        } else {
            uint32_t l5 = best - 5;
            out.push_back(uint8_t(0xC0 | ((dd >> 12) & 0x10) | ((l5 >> 6) & 0x0C) | lits));
            out.push_back(uint8_t(dd >> 8));
            out.push_back(uint8_t(dd));
            out.push_back(uint8_t(l5));
        }
        out.insert(out.end(), src + lit_start, src + pos);
        // index the matched bytes (sparsely inside long matches: speed over ratio)
        uint32_t stride = best <= 32 ? 1 : 4;
        for (uint32_t i = 0; i < best; i += stride) insert(pos + i);
        pos += best;
        lit_start = pos;
    }
    lit_start = flush(lit_start, N);
    uint32_t lits = N - lit_start;
    out.push_back(uint8_t(0xFC + lits));
    out.insert(out.end(), src + lit_start, src + N);
}

} // namespace sk8
