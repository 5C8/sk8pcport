// Audio / movie data the Xbox wrote in its own (big-endian) byte order, converted to little-endian on disk
// (docs/endianness_audit.md). The Xbox readers cast the data and read it natively:
//
//   splice  audio/splicer*.big members *.bnk: i32 sizeData, i32 numSplices, SPLICE_Data[numSplices] (20 bytes),
//           SPLICE_SampleRef[refs] (24 bytes), u32 numSamples, i32 toc[numSamples], then SndPlayer1 samples
//           (AudioAssetManager::ResolveData audioassetmanager.cpp:416, SpliceManager::LoadSpliceData; structs
//           splicemanager.h). Multi-byte fields swapped; the byte fields after eSpliceType and Az are tool data
//           read as bytes and stay; the first splice's pSampleRefList (0 in every shipped bank, set by
//           LoadSpliceData) is 1 in a converted bank (checked by the PC build). Layout: splice_check.py.
//   grain   audio/grains.big members *.grain: f32 grain size, f32 length, i32 part count, u32 28 (not read),
//           i32 part offsets[count], SndPlayer1 sound data (GrainPlayer AudBoard::Initialze, AudBoard.cpp:131).
//           The four header words and the offsets swapped (word 3 = 28 little-endian: checked by the PC build).
//   ems     audio/skate.ems: u32 count + tEmitterVolume[count] (twelve 32-bit words and a 64-bit key, 56 bytes;
//           emittersystem.cpp:1068).
//   mxb     audio/MixMap*.mxb: Nicotine mix map, 32-bit words only (audiosystem.cpp:427).
//   vp6     movies/*.vp6: EA movie chunks (id, little-endian size; MVhd little-endian). The audio data chunks
//           SCDl hold a 32-bit frame count and one 32-bit sample offset per channel that sst.cpp
//           SNDSTRMI_parsedata reads natively (sst.cpp:282); the stream count chunk SCCl holds one 32-bit count
//           (not read by Skate 1). Those words are swapped. The SCHl header's tags are read a byte at a time
//           (SNDI_getb, sgettag.cpp) and the samples are EA-XMA blocks: both EA-defined big-endian, kept.
//
// The SndPlayer1 samples inside splice and grain banks are SNR headers (EA bit stream, big-endian on every
// platform: EAAudioCore sndplayerfileformat.h) and SNS chunks (big-endian on every platform: EAAudioCore
// sndplayer1.cpp "the values are always stored big endian"): byte data here.
#include "fmt_util.h"

#include "sk8conv/io.h"

#include <cstring>

namespace sk8 {

namespace {

bool ext_is(const std::string& ext, const char* e) { return ext == e; }

// ------------------------------------------------------------------ splicer banks (.bnk)

const size_t kSpliceData = 20, kSpliceRef = 24, kSpliceRefListOffset = 16;

void walk_splice(FlatSwap& s) {
    if (s.size() < 12) throw Error("splice bank shorter than its header");
    s.sw(0, 4, 2);
    const uint32_t sizeData = s.u32(0), numSplices = s.u32(4);
    if (uint64_t(numSplices) * kSpliceData > sizeData || 8ull + sizeData + 4 > s.size())
        throw Error(strf("bad splice header (sizeData %u, %u splices)", sizeData, numSplices));
    size_t refs = 0;
    for (uint32_t i = 0; i < numSplices; ++i) {
        const size_t p = 8 + i * kSpliceData;
        s.sw(p + 0, 4);       // NameHash
        s.sw(p + 4, 2);       // SpliceIndex
        s.bytes(p + 6, 2);    // eSpliceType, Num_SampleRefs
        s.sw(p + 8, 2, 4);    // Volume, Pitch, RND_Pitch, RND_Vol
        s.bytes(p + 16, 4);   // pSampleRefList (run time; the converted marker)
        refs += s.u8(p + 7);
    }
    if (numSplices * kSpliceData + refs * kSpliceRef != sizeData)
        throw Error(strf("sizeData %u != %u splices + %zu references", sizeData, numSplices, refs));
    const size_t r0 = 8 + numSplices * kSpliceData;
    for (size_t k = 0; k < refs; ++k) {
        const size_t p = r0 + k * kSpliceRef;
        s.sw(p + 0, 2);       // SampleIndex
        s.bytes(p + 2, 2);    // eSpliceType, tool byte
        s.sw(p + 4, 2, 3);    // Volume, Pitch, Offset
        s.bytes(p + 10, 2);   // Az, tool byte
        s.sw(p + 12, 2, 5);   // Duration, FadeIn, FadeOut, RND_Vol, RND_Pitch
        s.bytes(p + 22, 2);   // Priority, eRollOffType
    }
    const size_t sb = 8 + size_t(sizeData);
    s.sw(sb, 4);
    const uint32_t numSamples = s.u32(sb);
    s.need(sb + 4, size_t(numSamples) * 4);
    s.sw(sb + 4, 4, numSamples);
    const size_t data = sb + 4 + size_t(numSamples) * 4;
    for (uint32_t i = 0; i < numSamples; ++i)
        if (s.u32(sb + 4 + 4 * i) >= s.size() - data) throw Error(strf("sample %u offset past the end", i));
    s.bytes(data, s.size() - data);       // SndPlayer1 samples (EA big-endian by definition)
}

bool splice_match(const std::string&, const std::string&, const std::string& ext, const uint8_t* h, size_t n) {
    return ext_is(ext, ".bnk") && n >= 8;
}
FileConvResult splice_convert(const FileConvInput& in) {
    std::vector<uint8_t> out = flat_convert(*in.data, walk_splice, "splice bank");
    if (le32(&out[4]) != 0) {
        if (le32(&out[8 + kSpliceRefListOffset]) != 0) throw Error("first splice's pSampleRefList is not 0 as shipped");
        put_le32(&out[8 + kSpliceRefListOffset], 1);   // converted marker (LoadSpliceData overwrites it)
    }
    return fmt_converted(std::move(out));
}
std::string splice_verify(const FileConvInput& in, const FileConvResult& r) {
    std::vector<uint8_t> back = r.out;
    if (le32(&back[4]) != 0) put_le32(&back[8 + kSpliceRefListOffset], 0);
    return flat_roundtrip(*in.data, back, walk_splice, "splice bank (round trip)");
}

// ------------------------------------------------------------------ grain banks (.grain)

void walk_grain(FlatSwap& s) {
    if (s.size() < 16) throw Error("grain bank shorter than its header");
    s.sw(0, 4, 4);
    const float gs = s.f32(0), len = s.f32(4);
    const uint32_t n = s.u32(8), marker = s.u32(12);
    // 28 in every Xbox bank, 29 in every PS3 bank (docs/ps3_source.md); never read by the game
    if (marker != 28 && marker != 29) throw Error(strf("grain word 3 is %u, not 28 (Xbox) or 29 (PS3)", marker));
    if (!(gs > 0 && gs < 10 && len > 0 && len < 3600) || n == 0 || n > 100000) throw Error("implausible grain header");
    s.need(16, size_t(n) * 4);
    s.sw(16, 4, n);
    const size_t data = 16 + size_t(n) * 4;
    for (uint32_t i = 0; i < n; ++i)
        if (s.u32(16 + 4 * i) >= s.size() - data) throw Error(strf("part %u offset past the end", i));
    s.bytes(data, s.size() - data);
}
bool grain_match(const std::string&, const std::string&, const std::string& ext, const uint8_t*, size_t n) {
    return ext_is(ext, ".grain") && n >= 16;
}
// The PC reader takes a little-endian 28 in word 3 as "converted" (AudBoard::CheckConverted): a PS3 bank's 29
// becomes 28 there.
FileConvResult grain_convert(const FileConvInput& in) {
    std::vector<uint8_t> out = flat_convert(*in.data, walk_grain, "grain bank");
    if (le32(&out[12]) == 29) put_le32(&out[12], 28);
    return fmt_converted(std::move(out));
}
std::string grain_verify(const FileConvInput& in, const FileConvResult& r) {
    if (r.out.size() < 16 || le32(&r.out[12]) != 28) return "grain word 3 is not 28";
    std::vector<uint8_t> o = r.out;
    put_le32(&o[12], be32(&(*in.data)[12]));
    return flat_roundtrip(*in.data, o, walk_grain, "grain bank (round trip)");
}

// ------------------------------------------------------------------ emitter volumes (skate.ems)

const size_t kEmitterVolume = 56;

void walk_ems(FlatSwap& s) {
    s.sw(0, 4);
    const uint32_t n = s.u32(0);
    if (4ull + uint64_t(n) * kEmitterVolume != s.size()) throw Error(strf("%u emitter volumes do not fill the file", n));
    for (uint32_t i = 0; i < n; ++i) {
        const size_t p = 4 + i * kEmitterVolume;
        s.sw(p, 4, 12);
        s.sw(p + 48, 8);
    }
}
bool ems_match(const std::string&, const std::string&, const std::string& ext, const uint8_t*, size_t n) {
    return ext_is(ext, ".ems") && n >= 4;
}
FileConvResult ems_convert(const FileConvInput& in) { return fmt_converted(flat_convert(*in.data, walk_ems, "emitter volumes")); }
std::string ems_verify(const FileConvInput& in, const FileConvResult& r) {
    return flat_roundtrip(*in.data, r.out, walk_ems, "emitter volumes (round trip)");
}

// ------------------------------------------------------------------ Nicotine mix maps (.mxb)

void walk_mxb(FlatSwap& s) {
    if (s.size() % 4) throw Error("mix map size is not a multiple of 4");
    s.sw(0, 4, s.size() / 4);
}
bool mxb_match(const std::string&, const std::string&, const std::string& ext, const uint8_t*, size_t n) {
    return ext_is(ext, ".mxb") && n >= 4;
}
FileConvResult mxb_convert(const FileConvInput& in) { return fmt_converted(flat_convert(*in.data, walk_mxb, "mix map")); }
std::string mxb_verify(const FileConvInput& in, const FileConvResult& r) {
    return flat_roundtrip(*in.data, r.out, walk_mxb, "mix map (round trip)");
}

// ------------------------------------------------------------------ movie audio (.vp6)

// Channel count of a SCHl chunk: a GSTR generic stream patch (8 bytes) followed by tags {type, size (0xFF: u32be
// size follows), value (size bytes, big-endian)}; 0xFC pads, 0xFD has no size, 0xFE / 0xFF end (sgettag.cpp,
// sgparse.cpp). Channels = tag 130 (kSndTagNumChan).
unsigned schl_channels(const uint8_t* p, size_t n) {
    if (n < 16 || memcmp(p + 8, "GSTR", 4) != 0) throw Error("SCHl without a GSTR patch");
    size_t q = 16;
    unsigned channels = 0;
    while (q < n) {
        while (q < n && p[q] == 0xFC) ++q;
        if (q >= n) break;
        const uint8_t t = p[q++];
        if (t == 0xFF || t == 0xFE) break;
        if (t == 0xFD) continue;
        if (q >= n) break;
        size_t sz = p[q++];
        if (sz == 0xFF) {
            if (q + 4 > n) break;
            sz = be32(p + q);
            q += 4;
        }
        if (q + sz > n) throw Error("SCHl tag past the chunk");
        if (t == 130 && sz >= 1 && sz <= 4) {
            channels = 0;
            for (size_t k = 0; k < sz; ++k) channels = channels << 8 | p[q + k];
        }
        q += sz;
    }
    if (channels < 1 || channels > 8) throw Error(strf("SCHl channel count %u", channels));
    return channels;
}

// Swaps the native words of every SCDl / SCCl chunk from `from` order to the other; returns the converted file.
std::vector<uint8_t> convert_vp6(const std::vector<uint8_t>& in, Endian from, size_t* scdl_count) {
    const Endian to = from.big ? kLittle : kBig;
    std::vector<uint8_t> out = in;
    const size_t n = in.size();
    size_t p = 0, scdl = 0;
    unsigned channels = 0;
    while (p + 8 <= n) {
        const uint8_t* c = in.data() + p;
        const uint32_t size = le32(c + 4);
        if (size < 8 || size > n - p) throw Error(strf("chunk at 0x%zX has a bad size %u", p, size));
        if (memcmp(c, "SCHl", 4) == 0) {
            channels = schl_channels(c, size);
        } else if (memcmp(c, "SCCl", 4) == 0) {
            if (size < 12) throw Error("short SCCl");
            to.w32(&out[p + 8], from.r32(c + 8));
        } else if (memcmp(c, "SCDl", 4) == 0) {
            if (!channels) throw Error("SCDl before SCHl");
            if (size < 12 + 4 * channels) throw Error("short SCDl");
            const uint32_t frames = from.r32(c + 8);
            const size_t samples = 12 + 4 * channels;
            for (unsigned k = 0; k <= channels; ++k) {
                const uint32_t v = from.r32(c + 8 + 4 * k);
                if (k > 0 && v >= size - samples && frames) throw Error(strf("SCDl at 0x%zX: channel %u offset past the chunk", p, k - 1));
                to.w32(&out[p + 8 + 4 * k], v);
            }
            ++scdl;
        }
        p += size;
    }
    if (p != n) throw Error(strf("%zu bytes after the last chunk", n - p));
    if (scdl_count) *scdl_count = scdl;
    return out;
}

bool vp6_match(const std::string&, const std::string&, const std::string& ext, const uint8_t* h, size_t n) {
    return ext_is(ext, ".vp6") && n >= 8 && memcmp(h, "MVhd", 4) == 0;
}
FileConvResult vp6_convert(const FileConvInput& in) {
    size_t scdl = 0;
    std::vector<uint8_t> out = convert_vp6(*in.data, kBig, &scdl);
    return fmt_converted(std::move(out), strf("%zu SCDl chunks", scdl));
}
std::string vp6_verify(const FileConvInput& in, const FileConvResult& r) {
    // round trip, and nothing but the SCDl / SCCl words may differ
    std::vector<uint8_t> back = convert_vp6(r.out, kLittle, nullptr);
    if (back != *in.data) {
        size_t i = 0;
        while (i < back.size() && back[i] == (*in.data)[i]) ++i;
        return strf("round trip differs at 0x%zX", i);
    }
    return "";
}

} // namespace

void register_fmt_aud_misc() {
    register_file_format({"splice", "splicer bank (big-endian raw casts: swapped)",
                          "audioassetmanager.cpp:416 splicemanager.cpp:40 splicemanager.h", splice_match, splice_convert,
                          splice_verify});
    register_file_format({"grain", "grain bank (big-endian raw casts: swapped)", "AudBoard.cpp:131 AudBoard::Initialze",
                          grain_match, grain_convert, grain_verify});
    register_file_format({"ems", "emitter volumes (big-endian raw casts: swapped)", "emittersystem.cpp:1068", ems_match,
                          ems_convert, ems_verify});
    register_file_format({"mxb", "Nicotine mix map (big-endian 32-bit words: swapped)", "audiosystem.cpp:427 Nicotine",
                          mxb_match, mxb_convert, mxb_verify});
    register_file_format({"vp6", "EA movie: SCDl frame count / sample offsets and SCCl count swapped (native reads)",
                          "sst.cpp:282 SNDSTRMI_parsedata", vp6_match, vp6_convert, vp6_verify});
}

} // namespace sk8
