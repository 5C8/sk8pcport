// Small non-arena formats: Localizer language packs, eacore_locale LOCH files, ICE camera data,
// subtitles, the scene directory and the career progression tables.
//
//   localizer  fe/languages/*/LANGUAGE_*.BIN  little-endian on disc, kept as is. The Xbox game swaps
//              it unconditionally at load (rw::ForcedEndianSwap32/16): Localizer.cpp:261,267
//              (chunk, header -> LocalizerChunk.hpp:43-45,75), :291,293 (records), :314,318 +
//              LocalizerHistogram.cpp:21,24 (histogram), through localizer.hpp:28-41. The PC build
//              must make those swaps no-ops (the data is already in host order).
//   locale     memcard/LOCALE_*.loc ("LOCH")  little-endian, read with EA::Endian::little_get
//              (eacore_locale locale.cpp:96, GetState / GetString); the UTF-16 swap at
//              locale.cpp:108-140 is compiled for big-endian hosts only. Kept as is, no code change.
//   ice        scene/ice.bin  little-endian chunk tree. ICE::PlatEndianSwap (icemath.h:387-402)
//              calls EndianSwap32/16 (icemath.cpp:268,284), which store the host value as
//              little-endian bytes: a swap on Xbox, the identity on PC. Non-float element values
//              are MSB-first bit streams (ICEElement.cpp:258), byte-oriented. Kept as is.
//   subtitle   fe/subtitles/subtitle.bin  big-endian, raw casts (subtitlemanager.cpp:30-130,
//              subtitler.cpp:137-142; structs fe_thumbnail.h:617-635): swapped.
//   scenebin   scene/scene.bin  big-endian, raw casts (scenebindirectory.cpp:296-320; structs
//              scenetypes.h:49-84): swapped.
//   progress   progression/*.sp  big-endian, raw casts (progressionmanager.cpp:1340-1376; record
//              cImportedChallengeWrapper, progressiondata.h:17-41, 1024 bytes): swapped.
#include "fmt_util.h"

#include "sk8conv/io.h"

#include <cmath>
#include <cstring>

namespace sk8 {

namespace {

bool printable_z(const uint8_t* p, size_t n) {
    // a NUL-terminated (or full) ASCII / Latin-1 string
    for (size_t i = 0; i < n; ++i) {
        if (p[i] == 0) return true;
        if (p[i] < 0x20 && p[i] != '\t' && p[i] != '\n' && p[i] != '\r') return false;
    }
    return true;
}

bool finite_f(float f) { return std::isfinite(f); }

// ------------------------------------------------------------------ Localizer (kept, validated)

const uint32_t kLocLanguage = 0x00039000, kLocHistogram = 0x00039001;

// Validates a language pack / histogram chunk read little-endian; "" when it is consistent.
std::string localizer_check(const std::vector<uint8_t>& d) {
    Bytes b(d.data(), d.size(), kLittle);
    if (d.size() < 8) return "shorter than a chunk header";
    const uint32_t id = b.u32(0), size = b.u32(4);
    if (size + 8ull != d.size()) return strf("chunk size %u does not match the file (%zu)", size, d.size());
    if (id == kLocLanguage) {
        const uint32_t h = 8;
        const int32_t n = int32_t(b.u32(h)), rec = int32_t(b.u32(h + 4)), str = int32_t(b.u32(h + 8));
        if (n < 0 || rec < 28 || str < rec || uint64_t(rec) + uint64_t(n) * 8 > uint64_t(str) || h + uint64_t(str) > d.size())
            return strf("bad language header (records %d at %d, strings at %d)", n, rec, str);
        if (!printable_z(b.at(h + 12, 16), 16)) return "category name is not text";
        const size_t strings = h + size_t(str), end = d.size();
        uint32_t prev = 0;
        for (int32_t i = 0; i < n; ++i) {
            const uint32_t hash = b.u32(h + rec + 8 * i), off = b.u32(h + rec + 8 * i + 4);
            if (i && hash < prev) return strf("record %d: hashes not sorted", i);
            prev = hash;
            if (strings + off >= end) return strf("record %d: string offset 0x%X out of range", i, off);
            if (!memchr(d.data() + strings + off, 0, end - strings - off)) return strf("record %d: string not terminated", i);
        }
        return "";
    }
    if (id == kLocHistogram) {
        const int32_t n = int32_t(b.u32(8));
        if (n < 0 || 4 + uint64_t(n) * 2 > size) return strf("histogram count %d does not fit", n);
        return "";
    }
    return strf("unknown chunk id 0x%08X", id);
}

bool localizer_match(const std::string&, const std::string& base, const std::string& ext, const uint8_t* h, size_t n) {
    return ext == ".bin" && base.compare(0, 9, "language_") == 0 && n >= 4 && (le32(h) == kLocLanguage || le32(h) == kLocHistogram);
}
FileConvResult localizer_convert(const FileConvInput& in) {
    std::string e = localizer_check(*in.data);
    if (!e.empty()) return fmt_pending("Localizer chunk: " + e);
    return fmt_converted(*in.data, "little-endian on disc, kept; PC build must disable the load-time ForcedEndianSwap");
}
std::string localizer_verify(const FileConvInput& in, const FileConvResult& r) {
    if (r.out != *in.data) return "output differs from the input";
    return localizer_check(r.out);
}

// ------------------------------------------------------------------ eacore_locale LOCH (kept, validated)

std::string locale_check(const std::vector<uint8_t>& d) {
    Bytes b(d.data(), d.size(), kLittle);
    if (d.size() < 20 || memcmp(d.data(), "LOCH", 4)) return "no LOCH header";
    const uint32_t hsize = b.u32(4), flags = b.u32(8);
    const unsigned langs = b.u16(12);
    if (langs == 0 || langs > 64 || 16 + 4ull * langs > hsize || hsize > d.size()) return strf("bad header (%u languages, size %u)", langs, hsize);
    uint32_t strings = UINT32_MAX;
    if (flags & 1) {
        // LOCI index chunk right after the header
        if (hsize + 16 > d.size() || memcmp(d.data() + hsize, "LOCI", 4)) return "index flag set but no LOCI chunk";
        strings = b.u32(hsize + 8);
    }
    for (unsigned l = 0; l < langs; ++l) {
        const uint32_t off = b.u32(16 + 4 * l);
        if (off + 16ull > d.size() || memcmp(d.data() + off, "LOCL", 4)) return strf("language %u: no LOCL chunk at 0x%X", l, off);
        const uint32_t csize = b.u32(off + 4), count = b.u32(off + 12);
        if (off + uint64_t(csize) > d.size() || 16 + 4ull * count > csize) return strf("language %u: chunk does not fit", l);
        if (strings != UINT32_MAX && count != strings) return strf("language %u: %u strings, index has %u", l, count, strings);
        for (uint32_t s = 0; s < count; ++s) {
            const uint32_t so = b.u32(off + 16 + 4 * s);
            if (so < 16 + 4 * count || so >= csize || (so & 1)) return strf("language %u string %u: offset 0x%X", l, s, so);
            size_t p = off + size_t(so);
            for (;; p += 2) {
                if (p + 2 > off + size_t(csize)) return strf("language %u string %u: not terminated", l, s);
                const uint16_t c = b.u16(p);
                if (!c) break;
                if (c >= 0xD800 && c < 0xE000) continue;     // surrogates are fine
                if (c < 0x20 && c != '\n' && c != '\r' && c != '\t') return strf("language %u string %u: control character U+%04X", l, s, c);
            }
        }
    }
    return "";
}

bool locale_match(const std::string&, const std::string&, const std::string& ext, const uint8_t* h, size_t n) {
    return ext == ".loc" && n >= 4 && memcmp(h, "LOCH", 4) == 0;
}
FileConvResult locale_convert(const FileConvInput& in) {
    std::string e = locale_check(*in.data);
    if (!e.empty()) return fmt_pending("LOCH: " + e);
    return fmt_converted(*in.data, "little-endian, read with little_get: kept");
}
std::string locale_verify(const FileConvInput& in, const FileConvResult& r) {
    if (r.out != *in.data) return "output differs from the input";
    return locale_check(r.out);
}

// ------------------------------------------------------------------ ICE camera data (kept, validated)

// Chunk tree (ICEChunk.h): {u32 ID; u32 Size} + Size bytes; bit 31 = nested. The bundle
// (0x80000000) holds camera sets, each set holds groups {u32 scene hash; u32 take count; takes}.
std::string ice_check(const std::vector<uint8_t>& d) {
    Bytes b(d.data(), d.size(), kLittle);
    if (d.size() < 8 || b.u32(0) != 0x80000000u || b.u32(4) + 8ull != d.size()) return "no ICE bundle chunk spanning the file";
    size_t o = 8, sets = 0, groups = 0;
    while (o < d.size()) {
        const uint32_t id = b.u32(o), size = b.u32(o + 4);
        if (!(id & 0x80000000u) || o + 8 + uint64_t(size) > d.size()) return strf("camera set at 0x%zX: id 0x%08X size %u", o, id, size);
        size_t g = o + 8;
        const size_t end = o + 8 + size;
        while (g < end) {
            const uint32_t gid = b.u32(g), gsize = b.u32(g + 4);
            if ((gid & 0x80000000u) || g + 8 + uint64_t(gsize) > end || gsize < 8) return strf("group at 0x%zX: id 0x%08X size %u", g, gid, gsize);
            const uint32_t takes = b.u32(g + 12);
            if (takes == 0 || takes > gsize / 16) return strf("group at 0x%zX: %u takes in %u bytes", g, takes, gsize);
            // first take (ICETakeData: node links 8, Group 4, Length float at +12): a sane length
            if (gsize >= 8 + 16) {
                const uint32_t v = b.u32(g + 16 + 12);
                float len;
                memcpy(&len, &v, 4);
                if (!finite_f(len) || len < 0.0f || len > 1e5f) return strf("group at 0x%zX: take length %g", g, double(len));
            }
            ++groups;
            g += 8 + gsize;
        }
        if (g != end) return strf("camera set at 0x%zX: groups overrun", o);
        ++sets;
        o = end;
    }
    if (!sets || !groups) return "no camera sets";
    return "";
}

bool ice_match(const std::string&, const std::string& base, const std::string& ext, const uint8_t* h, size_t n) {
    return ext == ".bin" && base == "ice.bin" && n >= 4 && le32(h) == 0x80000000u;
}
FileConvResult ice_convert(const FileConvInput& in) {
    std::string e = ice_check(*in.data);
    if (!e.empty()) return fmt_pending("ICE: " + e);
    return fmt_converted(*in.data, "little-endian on disc; ICE's EndianSwap32/16 are the identity on PC: kept");
}
std::string ice_verify(const FileConvInput& in, const FileConvResult& r) {
    if (r.out != *in.data) return "output differs from the input";
    return ice_check(r.out);
}

// ------------------------------------------------------------------ subtitles (swapped)

// SubtitleFileHeader_t {u32 fileIDA ('subt'), fileIDB, numSubtitles, numBytesData}, then
// SubtitleLookupInfo_t {u32 mNameHash; u32 mPosition}[numSubtitles], then per subtitle a run of
// SubtitleInfo_t {u16 startTime; u16 pad; u32 stringHash} ended by startTime 0xFFFF.
void subtitle_walk(FlatSwap& s) {
    s.sw(0, 4, 4);
    const uint32_t n = s.u32(8), bytes = s.u32(12);
    const size_t table = 16, data = table + size_t(n) * 8;
    if (data + uint64_t(bytes) != s.size()) throw Error(strf("subtitle: %u entries + %u data bytes do not match the file size %zu", n, bytes, s.size()));
    s.sw(table, 4, size_t(n) * 2);
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t pos = s.u32(table + 8 * i + 4);
        if (pos % 4) throw Error(strf("subtitle %u: position 0x%X not aligned", i, pos));
        size_t o = data + pos;
        for (unsigned k = 0;; ++k, o += 8) {
            if (o + 8 > s.size()) throw Error(strf("subtitle %u: key list not terminated", i));
            if (k > 4096) throw Error(strf("subtitle %u: key list too long", i));
            s.sw(o, 2);
            s.bytes(o + 2, 2);          // padding (holds leftovers of the tool's buffer)
            s.sw(o + 4, 4);
            if (s.u16(o) == 0xFFFF) break;
        }
    }
}
std::string subtitle_plausible(const std::vector<uint8_t>& le) {
    Bytes b(le.data(), le.size(), kLittle);
    if (memcmp(le.data(), "tbus", 4)) return "magic";
    const uint32_t n = b.u32(8);
    const size_t data = 16 + size_t(n) * 8;
    for (uint32_t i = 0; i < n; ++i) {
        size_t o = data + b.u32(16 + 8 * i + 4);
        // start times are tenths of a second (subtitler.cpp:137); one shipped list has a key
        // earlier than its predecessor, so only the hashes are checked
        for (;; o += 8) {
            if (b.u16(o) == 0xFFFF) break;
            if (b.u32(o + 4) == 0) return strf("subtitle %u: zero string hash", i);
        }
    }
    return "";
}
bool subtitle_match(const std::string&, const std::string&, const std::string& ext, const uint8_t* h, size_t n) {
    return ext == ".bin" && n >= 4 && memcmp(h, "subt", 4) == 0;
}
FileConvResult subtitle_convert(const FileConvInput& in) { return fmt_converted(flat_convert(*in.data, subtitle_walk, "subtitle")); }
std::string subtitle_verify(const FileConvInput& in, const FileConvResult& r) {
    std::string e = flat_roundtrip(*in.data, r.out, subtitle_walk, "subtitle");
    return e.empty() ? subtitle_plausible(r.out) : e;
}

// ------------------------------------------------------------------ scene directory (swapped)

// SceneBinFileHeader_t {u32 fileIDA ('scen'), fileIDB, numScenes, numSceneInfos};
// SceneBinProperties_t (104 bytes) [numScenes]; SceneBinCharacterInfo_t (148 bytes, chars) [numSceneInfos].
void scenebin_walk(FlatSwap& s) {
    s.sw(0, 4, 4);
    const uint32_t scenes = s.u32(8), infos = s.u32(12);
    if (16 + uint64_t(scenes) * 104 + uint64_t(infos) * 148 != s.size())
        throw Error(strf("scene.bin: %u scenes + %u characters do not match the file size %zu", scenes, infos, s.size()));
    for (uint32_t i = 0; i < scenes; ++i) {
        const size_t o = 16 + size_t(i) * 104;
        s.sw(o, 4);              // mNameHash
        s.bytes(o + 4, 4);       // mType, mIsInGame, mIsReplayOn, mCameraTrack
        s.sw(o + 8, 4, 7);       // location, orientation, length
        s.sw(o + 36, 2, 2);      // mNumSceneInfoCharacters, mPosSceneInfoStart
        s.bytes(o + 40, 64);     // mName
    }
    s.bytes(16 + size_t(scenes) * 104, size_t(infos) * 148);
}
std::string scenebin_plausible(const std::vector<uint8_t>& le) {
    Bytes b(le.data(), le.size(), kLittle);
    const uint32_t scenes = b.u32(8), infos = b.u32(12);
    for (uint32_t i = 0; i < scenes; ++i) {
        const size_t o = 16 + size_t(i) * 104;
        for (unsigned k = 0; k < 7; ++k) {
            uint32_t v = b.u32(o + 8 + 4 * k);
            float f;
            memcpy(&f, &v, 4);
            if (!finite_f(f) || std::fabs(f) > 1e6f) return strf("scene %u: float %u = %g", i, k, double(f));
        }
        const unsigned nc = b.u16(o + 36), first = b.u16(o + 38);
        if (first + nc > infos) return strf("scene %u: characters %u..%u beyond %u", i, first, first + nc, infos);
        if (!printable_z(le.data() + o + 40, 64) || le[o + 40] == 0) return strf("scene %u: name", i);
    }
    for (uint32_t i = 0; i < infos; ++i)
        if (!printable_z(le.data() + 16 + scenes * 104 + i * 148, 32)) return strf("character %u: name", i);
    return "";
}
bool scenebin_match(const std::string&, const std::string& base, const std::string& ext, const uint8_t* h, size_t n) {
    return ext == ".bin" && base == "scene.bin" && n >= 4 && memcmp(h, "scen", 4) == 0;
}
FileConvResult scenebin_convert(const FileConvInput& in) { return fmt_converted(flat_convert(*in.data, scenebin_walk, "scene.bin")); }
std::string scenebin_verify(const FileConvInput& in, const FileConvResult& r) {
    std::string e = flat_roundtrip(*in.data, r.out, scenebin_walk, "scene.bin");
    return e.empty() ? scenebin_plausible(r.out) : e;
}

// ------------------------------------------------------------------ progression tables (swapped)

// {int challengeCount; int recordSize (1024)} then cImportedChallengeWrapper[challengeCount]:
// 0x000 chars 32 x 7 + 512 + 7 x 32 (= 960), 0x3C0 int x 13, 0x3F4 pad 4, 0x3F8 u64 mKey.
const uint32_t kChallengeSize = 1024;
void progress_walk(FlatSwap& s) {
    s.sw(0, 4, 2);
    const uint32_t n = s.u32(0), rs = s.u32(4);
    if (rs != kChallengeSize && 8 + uint64_t(n) * rs == s.size())
        throw Error(strf("progression: record size %u is not sizeof(cImportedChallengeWrapper) = 1024 (an older layout; "
                         "LoadBinaryData asserts on it, progressionmanager.cpp:1373, and loads only tutorial_ / demo_ / progress.sp)", rs));
    if (rs != kChallengeSize || 8 + uint64_t(n) * rs != s.size())
        throw Error(strf("progression: %u records of %u bytes do not match the file size %zu", n, rs, s.size()));
    for (uint32_t i = 0; i < n; ++i) {
        const size_t o = 8 + size_t(i) * kChallengeSize;
        s.bytes(o, 960);
        s.sw(o + 960, 4, 13);
        s.bytes(o + 1012, 4);    // alignment padding before mKey
        s.sw(o + 1016, 8);
    }
}
std::string progress_plausible(const std::vector<uint8_t>& le) {
    Bytes b(le.data(), le.size(), kLittle);
    const uint32_t n = b.u32(0);
    for (uint32_t i = 0; i < n; ++i) {
        const size_t o = 8 + size_t(i) * kChallengeSize;
        if (!le[o] || !printable_z(le.data() + o, 32)) return strf("challenge %u: name", i);
        const int32_t path = int32_t(b.u32(o + 960)), rank = int32_t(b.u32(o + 964)), type = int32_t(b.u32(o + 1008));
        if (path < -1 || path > 64 || rank < -1 || rank > 1000 || type < -1 || type > 1000)
            return strf("challenge %u: path %d rank %d type %d", i, path, rank, type);
        for (unsigned k = 2; k < 12; ++k) {
            const int32_t v = int32_t(b.u32(o + 960 + 4 * k));
            if (v < -10000000 || v > 10000000) return strf("challenge %u: int %u = %d", i, k, v);
        }
    }
    return "";
}
bool progress_match(const std::string&, const std::string&, const std::string& ext, const uint8_t*, size_t) { return ext == ".sp"; }
FileConvResult progress_convert(const FileConvInput& in) { return fmt_converted(flat_convert(*in.data, progress_walk, "progression")); }
std::string progress_verify(const FileConvInput& in, const FileConvResult& r) {
    std::string e = flat_roundtrip(*in.data, r.out, progress_walk, "progression");
    return e.empty() ? progress_plausible(r.out) : e;
}

} // namespace

void register_fmt_misc() {
    register_file_format({"localizer", "Localizer language pack (little-endian on disc: kept; PC must disable the load-time swap)",
                          "Localizer.cpp:261-318 ForcedEndianSwap; LocalizerChunk.hpp:43,75; LocalizerHistogram.cpp:21", localizer_match,
                          localizer_convert, localizer_verify});
    register_file_format({"locale", "eacore_locale LOCH file (little-endian, little_get: kept)", "eacore_locale locale.cpp:96-140",
                          locale_match, locale_convert, locale_verify});
    register_file_format({"ice", "ICE camera data (little-endian; ICE swaps to host order, identity on PC: kept)",
                          "ICEManager.cpp:814-860, icemath.cpp:268", ice_match, ice_convert, ice_verify});
    register_file_format({"subtitle", "subtitle table (big-endian raw casts: swapped)", "subtitlemanager.cpp:30-130 fe_thumbnail.h:617",
                          subtitle_match, subtitle_convert, subtitle_verify});
    register_file_format({"scenebin", "scene directory (big-endian raw casts: swapped)", "scenebindirectory.cpp:296 scenetypes.h:49",
                          scenebin_match, scenebin_convert, scenebin_verify});
    register_file_format({"progress", "career progression table (big-endian raw casts: swapped)",
                          "progressionmanager.cpp:1340 progressiondata.h:17", progress_match, progress_convert, progress_verify});
}

} // namespace sk8
