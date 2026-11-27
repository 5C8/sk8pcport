// Helpers shared by the pegasus type descriptions (src/types_pegasus_*.cpp): bounds and
// plausibility checks for the custom hooks. Every check throws sk8::Error, so a layout the
// description does not expect stops the conversion of that arena instead of passing through.
#pragma once
#include "sk8conv/typedesc.h"

#include <cmath>
#include <cstring>
#include <initializer_list>

namespace sk8 {
namespace peg {

inline void expect(bool ok, const char* what) {
    if (!ok) throw Error(what);
}

inline float rf32(const SwapContext& c, uint32_t off) {
    uint32_t v = c.r32(off);
    float f;
    memcpy(&f, &v, 4);
    return f;
}

// `count` floats at `off` must be finite and within +-limit (0 = any finite value).
inline void check_floats(const SwapContext& c, uint32_t off, uint64_t count, float limit, const char* what) {
    for (uint64_t i = 0; i < count; ++i) {
        float f = rf32(c, off + uint32_t(i * 4));
        if (!std::isfinite(f) || (limit > 0 && std::fabs(f) > limit))
            throw Error(strf("%s: implausible float %g at 0x%X", what, double(f), off + uint32_t(i * 4)));
    }
}

// Claims `n` bytes that must all be zero (alignment padding the exporter cleared).
inline void claim_zero(SwapContext& c, uint32_t off, uint64_t n, const char* what) {
    for (uint64_t i = 0; i < n; ++i)
        if (c.r8(off + uint32_t(i)))
            throw Error(strf("%s: non-zero byte at 0x%X in what should be padding", what, off + uint32_t(i)));
    c.claim(off, n);
}

// Claims the NUL-terminated string at `off` (including the NUL); returns the offset after it.
inline uint32_t claim_cstr(SwapContext& c, uint32_t off, const char* what) {
    uint32_t e = off;
    while (true) {
        if (e >= c.size()) throw Error(strf("%s: string at 0x%X is not terminated inside the object", what, off));
        if (!c.r8(e)) break;
        ++e;
    }
    c.claim(off, uint64_t(e) + 1 - off);
    return e + 1;
}

// A string table [off, end): claimed opaque (characters only).
inline void claim_strings(SwapContext& c, uint32_t off, uint32_t end, const char* what) {
    if (end < off || end > c.size())
        throw Error(strf("%s: string table 0x%X..0x%X is outside the object", what, off, end));
    c.claim(off, end - off);
}

// A string offset must be inside [lo, hi) and start a string (first byte of the table or after a NUL).
inline void check_string_ref(const SwapContext& c, uint32_t ref, uint32_t lo, uint32_t hi, const char* what) {
    if (ref < lo || ref >= hi) throw Error(strf("%s: string offset 0x%X outside the string table 0x%X..0x%X", what, ref, lo, hi));
    if (ref != lo && c.r8(ref - 1) != 0) throw Error(strf("%s: string offset 0x%X does not start a string", what, ref));
}

// Claims the zero padding from `off` to the end of the object; it must be shorter than `max`.
inline void claim_tail_pad(SwapContext& c, uint32_t off, uint32_t max, const char* what) {
    if (off > c.size() || c.size() - off >= max)
        throw Error(strf("%s: data ends at 0x%X but the object is 0x%zX bytes", what, off, c.size()));
    claim_zero(c, off, c.size() - off, what);
}

// Checks that an object id is null (when allowed) or resolves in this arena to an object of one
// of the given types (any type when the list is empty; a subreference resolves to the object it
// points into). Without an arena (single-object tests) only the section bits are checked.
inline void check_object_id(const SwapContext& c, uint32_t off, bool may_be_null, const char* what,
                            std::initializer_list<uint32_t> types) {
    uint32_t id = c.r32(off);
    if (!id) {
        if (!may_be_null) throw Error(strf("%s: null object id", what));
        return;
    }
    uint32_t section = id >> kObjectIndexBits;
    if (section != 0 && section != 2) throw Error(strf("%s: 0x%X is not an object id of this arena", what, id));
    if (!c.arena()) return;
    uint32_t index = 0, sub = 0;
    if (!c.arena()->resolve(id, &index, &sub)) throw Error(strf("%s: object id 0x%X does not resolve", what, id));
    if (types.size() == 0) return;
    uint32_t t = c.arena()->arena().objects[index].type_id;
    // swap-test's masked pass blanks objects of other lanes to NULL in place; shipped data never
    // points at a NULL object (the unmasked whole-arena pass checks the real type)
    if (t == kTypeNull) return;
    for (uint32_t want : types)
        if (t == want) return;
    throw Error(strf("%s: object id 0x%X is a 0x%08X, not the expected type", what, id, t));
}

} // namespace peg
} // namespace sk8
