// Helpers for the non-arena format converters (src/fmt_*.cpp).
//
// FlatSwap: converts one flat file by explicit field widths. Every byte must be claimed exactly
// once (swapped by its width, or claimed as byte data); values are always read from the source
// in the source byte order, so a walker can follow offsets / counts after swapping them. A second
// claim of the same bytes with the same width is accepted (two references to one array); any
// other overlap throws. `finish()` throws when non-zero bytes were left unclaimed (and returns
// the count of unclaimed zero bytes, which are padding).
//
// Walkers are written against `const FlatSwap&` reads in the source order, so the same walker
// run on the converted output with `from = kLittle` must give the input back: that is the
// round-trip check of every format (`flat_roundtrip`).
#pragma once
#include "sk8conv/endian.h"
#include "sk8conv/fileconv.h"

#include <functional>
#include <string>
#include <vector>

namespace sk8 {

class FlatSwap {
public:
    FlatSwap(const std::vector<uint8_t>& in, Endian from) : out(in), in_(in.data()), n_(in.size()), from_(from), width_(in.size(), 0) {}
    FlatSwap(const uint8_t* p, size_t n, Endian from) : out(p, p + n), in_(p), n_(n), from_(from), width_(n, 0) {}

    size_t size() const { return n_; }
    Endian from() const { return from_; }
    const uint8_t* src() const { return in_; }
    void need(size_t off, size_t len) const {
        if (off > n_ || len > n_ - off) throw Error(strf("read of %zu bytes at 0x%zX past end 0x%zX", len, off, n_));
    }
    uint8_t u8(size_t o) const { need(o, 1); return in_[o]; }
    uint16_t u16(size_t o) const { need(o, 2); return from_.r16(in_ + o); }
    uint32_t u32(size_t o) const { need(o, 4); return from_.r32(in_ + o); }
    uint64_t u64(size_t o) const { need(o, 8); return from_.r64(in_ + o); }
    float f32(size_t o) const {
        uint32_t v = u32(o);
        float f;
        memcpy(&f, &v, 4);
        return f;
    }

    // Swaps `count` values of `width` bytes (1, 2, 4, 8) at `off`.
    void sw(size_t off, unsigned width, size_t count = 1) {
        need(off, size_t(width) * count);
        for (size_t i = 0; i < count; ++i) {
            const size_t o = off + i * width;
            if (mark(o, width, uint8_t(width)) && width > 1) swap_bytes(&out[o], width);
        }
    }
    // Byte data (strings, bytes): claimed, not swapped.
    void bytes(size_t off, size_t n) {
        need(off, n);
        for (size_t i = 0; i < n; ++i) mark(off + i, 1, 0x80);
    }
    bool claimed(size_t off) const { return off < n_ && width_[off] != 0; }
    // Claims every not yet claimed byte of [off, off+n) as byte data (zero padding of a struct).
    void pad(size_t off, size_t n) {
        need(off, n);
        for (size_t i = 0; i < n; ++i)
            if (!width_[off + i]) width_[off + i] = 0x80;
    }
    // Throws when non-zero bytes are unclaimed; returns the unclaimed (zero) byte count.
    size_t finish(const char* what) const {
        size_t zeros = 0, first = SIZE_MAX, bad = 0;
        for (size_t i = 0; i < n_; ++i)
            if (!width_[i]) {
                if (in_[i]) {
                    if (first == SIZE_MAX) first = i;
                    ++bad;
                } else
                    ++zeros;
            }
        if (bad) throw Error(strf("%s: %zu non-zero bytes unclaimed (first at 0x%zX)", what, bad, first));
        return zeros;
    }

    std::vector<uint8_t> out;

private:
    // false: an identical re-claim (same start, same width), already done
    bool mark(size_t o, unsigned width, uint8_t tag) {
        bool same = tag == 0x80 || starts_[o];
        for (unsigned k = 0; k < width && same; ++k) same = width_[o + k] == tag;
        if (same) return false;
        for (unsigned k = 0; k < width; ++k)
            if (width_[o + k]) throw Error(strf("bytes at 0x%zX claimed twice (width %u vs %u)", o + k, width, unsigned(width_[o + k])));
        for (unsigned k = 0; k < width; ++k) width_[o + k] = tag;
        if (tag != 0x80) starts_[o] = true;
        return true;
    }

    const uint8_t* in_;
    size_t n_;
    Endian from_;
    std::vector<uint8_t> width_;
    std::vector<bool> starts_ = std::vector<bool>(n_, false);
};

// Runs `walk` on `in` (from big-endian) and returns the output; throws on unclaimed bytes.
inline std::vector<uint8_t> flat_convert(const std::vector<uint8_t>& in, const std::function<void(FlatSwap&)>& walk,
                                         const char* what, Endian from = kBig) {
    FlatSwap s(in, from);
    walk(s);
    s.finish(what);
    return std::move(s.out);
}

// Round trip: the walker on the converted data (from little-endian) must give the input back.
inline std::string flat_roundtrip(const std::vector<uint8_t>& in, const std::vector<uint8_t>& out,
                                  const std::function<void(FlatSwap&)>& walk, const char* what) {
    FlatSwap s(out, kLittle);
    walk(s);
    s.finish(what);
    if (s.out != in) {
        size_t i = 0;
        while (i < in.size() && i < s.out.size() && in[i] == s.out[i]) ++i;
        return strf("round trip differs at 0x%zX", i);
    }
    return "";
}

inline FileConvResult fmt_converted(std::vector<uint8_t> out, std::string note = "") {
    FileConvResult r;
    r.status = FileConvResult::Converted;
    r.out = std::move(out);
    r.why = std::move(note);
    return r;
}
inline FileConvResult fmt_pending(std::string why) {
    FileConvResult r;
    r.status = FileConvResult::Pending;
    r.why = std::move(why);
    return r;
}

} // namespace sk8
