// PathFinder music maps (.mpf), PathFinder music streams (.mus) and Csis interface files (.csi): written by EA's
// tools in the target platform's byte order (big-endian for the Xbox 360) and read natively by the console code,
// so they are converted to little-endian on disk (docs/endianness_audit.md, docs/DECISIONS.md 2026-11-20).
//
//   mpf  data/audio/music/*.mpf ("PFDx" 5.03). Read with raw casts: pathinit.cpp PATH_addmapfile (header,
//        section pointers), pathi.h accessors, pathnode.cpp, pathaction.cpp, pathtrack.cpp. Every 32-bit unit of
//        the bit-field structs (PATHFINDNODE, PATHEVENT, PATHACTION) is converted as one 32-bit word; pathi.h
//        declares those bit-fields per host order, so a little-endian host reads the console's bits of each word.
//        The layout is the one port/audio/tools/mpf_check.py walks on every shipped map: header; 16-bit node and
//        event offset tables; nodes (4 words) + branches (s8, s8, u16); events (5 words) + actions (3 words);
//        named variables (16 chars + s32); routers, routes and track offsets (32-bit); track infos (u32, u16, u16,
//        u32 x3); sample offsets (32-bit) to mapfilelen.
//   mus  data/audio/music/*.mus. PATHMUSHEADER {checksum, numsamples, reserved[32]}, then PATHNODEOFFSETS {u32
//        nodechecksum, u16 index, u16 subindex, u32 snroffset, snsoffset, snrbytes, snsbytes, run-time gstream}
//        (28 bytes) read with raw casts (pathrwaudiocore.cpp FindSampleOffsets / the sub bank lookup; the lookups
//        stop at an entry whose snsoffset is 0), checksum read natively (pathtrack.cpp:646) and compared with the
//        map's PATHTRACKINFO::muschecksum. numsamples was written little-endian by the authoring tool and is never
//        read: kept. The table (numsamples entries + the terminating entry) becomes little-endian; the SNR / SNS
//        sample data after it is EA's cross-platform big-endian format and stays as it is.
//   csi  Csis interface files ("MOIR", members of the audio archives): Csis::System::Subscribe (csis.cpp) reads the
//        SystemDesc counts and CRC, each descriptor's name offset and CRC and each global's current value with raw
//        casts; "Interface files are exported per platform" (platform byte XENON, checked by Subscribe).
#include "fmt_util.h"

#include <cstring>

namespace sk8 {

namespace {

// ------------------------------------------------------------------ .mpf

const uint32_t kPathMapFileID = 0x50464478;   // 'PFDx'

void mpf_walk(FlatSwap& s) {
    if (s.size() < 72) throw Error("mpf: shorter than the header");
    if (s.u32(0) != kPathMapFileID) throw Error("mpf: no PFDx id");
    s.sw(0, 4);
    s.bytes(4, 4);                  // majorRev, minorRev, release, prerelease
    s.sw(8, 2, 2);                  // saveIncrement, generateID
    s.bytes(12, 6);                 // projectID, numtracks, numsections, numevents, numrouters, numnamedvars
    s.sw(18, 2);                    // numnodes
    s.sw(20, 4, 13);                // section offsets, mapfilelen, v40reserve[3]
    const uint32_t nodeoffsets = s.u32(20), nodedata = s.u32(24), eventoffsets = s.u32(28), eventdata = s.u32(32),
                   namedvars = s.u32(36), noderouters = s.u32(40), trackoffsets = s.u32(44), trackinfos = s.u32(48),
                   sampleoffsets = s.u32(52), mapfilelen = s.u32(56);
    const uint32_t r[] = {72, nodeoffsets, nodedata, eventoffsets, eventdata, namedvars, noderouters, trackoffsets,
                          trackinfos, sampleoffsets, mapfilelen};
    for (size_t i = 1; i < sizeof(r) / sizeof(r[0]); ++i)
        if (r[i] < r[i - 1]) throw Error(strf("mpf: section %zu out of order", i));
    if (mapfilelen > s.size()) throw Error("mpf: mapfilelen past the end of the file");

    for (uint32_t o = nodeoffsets; o + 2 <= nodedata; o += 2) s.sw(o, 2);
    for (uint32_t o = eventoffsets; o + 2 <= eventdata; o += 2) s.sw(o, 2);

    for (uint32_t o = nodedata; o + 16 <= eventoffsets;) {
        s.sw(o, 4, 4);
        const uint32_t numbranches = (s.u32(o + 4) >> 15) & 31;   // second word: routerID 12, numbranches 5, ...
        for (uint32_t b = 0; b < numbranches; ++b) {
            s.bytes(o + 16 + 4 * b, 2);   // controlmin, controlmax
            s.sw(o + 16 + 4 * b + 2, 2);  // dstnode
        }
        o += 16 + 4 * numbranches;
    }
    for (uint32_t o = eventdata; o + 20 <= namedvars;) {
        s.sw(o, 4, 5);
        const uint32_t numactions = s.u32(o + 12) & 0xFF;          // fourth word: eventID 24, numactions 8
        s.sw(o + 20, 4, 3 * numactions);
        o += 20 + 12 * numactions;
    }
    for (uint32_t o = namedvars; o + 20 <= noderouters; o += 20) {
        s.bytes(o, 16);
        s.sw(o + 16, 4);
    }
    for (uint32_t o = noderouters; o + 4 <= trackinfos; o += 4) s.sw(o, 4);
    for (uint32_t o = trackinfos; o + 20 <= sampleoffsets; o += 20) {
        s.sw(o, 4);
        s.sw(o + 4, 2, 2);
        s.sw(o + 8, 4, 3);
    }
    for (uint32_t o = sampleoffsets; o + 4 <= mapfilelen; o += 4) s.sw(o, 4);
}

bool mpf_match(const std::string&, const std::string&, const std::string& ext, const uint8_t* head, size_t len) {
    return ext == ".mpf" && len >= 4 && memcmp(head, "PFDx", 4) == 0;
}
FileConvResult mpf_convert(const FileConvInput& in) { return fmt_converted(flat_convert(*in.data, mpf_walk, "mpf")); }
std::string mpf_verify(const FileConvInput& in, const FileConvResult& r) { return flat_roundtrip(*in.data, r.out, mpf_walk, "mpf"); }

// ------------------------------------------------------------------ .mus

const size_t kMusHeader = 40, kMusEntry = 28;

// Number of PATHNODEOFFSETS entries the readers can reach: up to and including the first whose snsoffset is 0.
size_t mus_entries(const std::vector<uint8_t>& d, Endian e) {
    size_t n = 0;
    for (size_t o = kMusHeader;; o += kMusEntry) {
        if (o + kMusEntry > d.size()) throw Error("mus: offset table not terminated");
        ++n;
        if (e.r32(&d[o + 12]) == 0) return n;
    }
}

std::vector<uint8_t> mus_swap(const std::vector<uint8_t>& in, Endian from) {
    const size_t n = mus_entries(in, from);
    const uint32_t numsamples = le32(&in[4]);
    if (n != size_t(numsamples) + 1) throw Error(strf("mus: %zu entries before the terminator, header says %u", n - 1, numsamples));
    // The terminator can run into the first SNR header (Ipod_Stream.mus: its last word is the first iPod song's
    // header word, which must stay big-endian): convert only what lies before the sample data.
    size_t dataStart = in.size();
    for (size_t i = 0; i + 1 < n; ++i) dataStart = std::min<size_t>(dataStart, size_t(from.r32(&in[kMusHeader + i * kMusEntry + 8])) << 4);
    std::vector<uint8_t> out = in;
    std::swap(out[0], out[3]);   // checksum
    std::swap(out[1], out[2]);
    for (size_t i = 0; i < n; ++i) {
        uint8_t* e = &out[kMusHeader + i * kMusEntry];
        static const unsigned widths[] = {4, 2, 2, 4, 4, 4, 4, 4};   // ... gstream (run time) as a word
        for (unsigned w : widths) {
            if (size_t(e - out.data()) + w > dataStart) break;
            for (unsigned k = 0; k < w / 2; ++k) std::swap(e[k], e[w - 1 - k]);
            e += w;
        }
    }
    return out;
}

bool mus_match(const std::string&, const std::string&, const std::string& ext, const uint8_t*, size_t len) {
    return ext == ".mus" && len >= kMusHeader;
}
FileConvResult mus_convert(const FileConvInput& in) { return fmt_converted(mus_swap(*in.data, kBig)); }
std::string mus_verify(const FileConvInput& in, const FileConvResult& r) {
    if (mus_swap(r.out, kLittle) != *in.data) return "round trip differs";
    // every entry sane: index counts up, offsets ascend
    const size_t n = mus_entries(r.out, kLittle);
    for (size_t i = 0; i + 1 < n; ++i) {
        const uint8_t* e = &r.out[kMusHeader + i * kMusEntry];
        if (le16(e + 4) != i) return strf("mus: entry %zu has index %u", i, unsigned(le16(e + 4)));
    }
    return "";
}

// ------------------------------------------------------------------ .csi

// SystemDesc (40): id[4], ver, 3 x verCsisx, platform, resolved, u16 numFunctions, numClasses, numGlobalVariables,
// s16 crc, pad[2], then run-time pointers (3) and a CListDNode (2 words); FunctionDesc (12): clients (run-time),
// name offset, {s16 crc, s16 key (run-time)}; GlobalVariableDesc (16): clients, curVal, name offset, {crc, key};
// then the NUL-terminated names.
void csi_walk(FlatSwap& s) {
    if (s.size() < 40 || memcmp(s.src(), "MOIR", 4) != 0) throw Error("csi: no MOIR header");
    s.bytes(0, 10);
    s.sw(10, 2, 4);
    s.bytes(18, 2);
    s.sw(20, 4, 5);   // run-time words (zero in the file)
    const uint32_t nf = s.u16(10), nc = s.u16(12), ng = s.u16(14);
    size_t p = 40;
    size_t names_from = SIZE_MAX;
    auto name = [&](uint32_t off) {
        if (off >= s.size()) throw Error("csi: name offset past the end");
        size_t e = off;
        while (e < s.size() && s.src()[e]) ++e;
        if (e >= s.size()) throw Error("csi: name not terminated");
        s.bytes(off, e - off + 1);
        names_from = std::min<size_t>(names_from, off);
    };
    for (uint32_t i = 0; i < nf + nc; ++i, p += 12) {
        s.sw(p, 4, 2);
        s.sw(p + 8, 2, 2);
        name(s.u32(p + 4));
    }
    for (uint32_t i = 0; i < ng; ++i, p += 16) {
        s.sw(p, 4, 3);
        s.sw(p + 12, 2, 2);
        name(s.u32(p + 8));
    }
    if (names_from != SIZE_MAX && names_from < p) throw Error("csi: a name overlaps the descriptors");
}

// PS3 interface files (platform 7, docs/ps3_source.md) hold the same structs with 8-byte pointers: SystemDesc 64
// (the 20 data bytes, then 3 table pointers + CListDNode, zero), FunctionDesc 24 {clients 8, u64 name offset,
// {crc, key}, pad 4}, GlobalVariableDesc 32 {clients 8, curVal 4, pad 4, u64 name offset, {crc, key}, pad 4},
// then the names. Rewritten into the Xbox layout (platform XENON = 5, which Subscribe requires), names moved up.
const uint8_t kCsiPlatformXenon = 5, kCsiPlatformPs3 = 7;

bool csi_ps3_to_xbox(const std::vector<uint8_t>& d, std::vector<uint8_t>* out, std::string* why) {
    if (d.size() < 64 || memcmp(d.data(), "MOIR", 4) != 0 || d[8] != kCsiPlatformPs3) {
        *why = "not a PS3 interface file";
        return false;
    }
    const uint32_t nf = be16(&d[10]), nc = be16(&d[12]), ng = be16(&d[14]);
    for (size_t k = 20; k < 64; ++k)
        if (d[k]) {
            *why = "PS3 header run-time words not zero";
            return false;
        }
    const size_t descs = 64 + size_t(nf + nc) * 24 + size_t(ng) * 32;
    if (descs > d.size()) {
        *why = "PS3 descriptors past the end";
        return false;
    }
    const size_t xdescs = 40 + size_t(nf + nc) * 12 + size_t(ng) * 16;
    const int64_t delta = int64_t(xdescs) - int64_t(descs);
    std::vector<uint8_t> x(xdescs, 0);
    memcpy(x.data(), d.data(), 20);
    x[8] = kCsiPlatformXenon;
    auto name = [&](const uint8_t* p) -> uint32_t {
        if (be32(p) != 0 || be32(p + 4) < descs || be32(p + 4) >= d.size()) throw Error("csi (PS3): name offset");
        return uint32_t(int64_t(be32(p + 4)) + delta);
    };
    size_t p = 64, q = 40;
    for (uint32_t i = 0; i < nf + nc; ++i, p += 24, q += 12) {
        if (be32(&d[p]) || be32(&d[p + 4]) || be32(&d[p + 20])) throw Error("csi (PS3): function descriptor run-time words");
        put_be32(&x[q + 4], name(&d[p + 8]));
        memcpy(&x[q + 8], &d[p + 16], 4);
    }
    for (uint32_t i = 0; i < ng; ++i, p += 32, q += 16) {
        if (be32(&d[p]) || be32(&d[p + 4]) || be32(&d[p + 12]) || be32(&d[p + 28])) throw Error("csi (PS3): global descriptor run-time words");
        memcpy(&x[q + 4], &d[p + 8], 4);                    // curVal
        put_be32(&x[q + 8], name(&d[p + 16]));
        memcpy(&x[q + 12], &d[p + 24], 4);
    }
    x.insert(x.end(), d.begin() + descs, d.end());
    *out = std::move(x);
    return true;
}

bool csi_match(const std::string&, const std::string&, const std::string& ext, const uint8_t* head, size_t len) {
    return ext == ".csi" && len >= 4 && memcmp(head, "MOIR", 4) == 0;
}
FileConvResult csi_convert(const FileConvInput& in) {
    if (in.data->size() > 8 && (*in.data)[8] == kCsiPlatformPs3) {
        std::vector<uint8_t> x;
        std::string why;
        if (!csi_ps3_to_xbox(*in.data, &x, &why)) return fmt_pending(why);
        return fmt_converted(flat_convert(x, csi_walk, "csi (PS3)"));
    }
    return fmt_converted(flat_convert(*in.data, csi_walk, "csi"));
}
std::string csi_verify(const FileConvInput& in, const FileConvResult& r) {
    if (in.data->size() > 8 && (*in.data)[8] == kCsiPlatformPs3) {
        std::vector<uint8_t> x;
        std::string why;
        if (!csi_ps3_to_xbox(*in.data, &x, &why)) return why;
        return flat_roundtrip(x, r.out, csi_walk, "csi (PS3)");
    }
    return flat_roundtrip(*in.data, r.out, csi_walk, "csi");
}

} // namespace

void register_fmt_aud_path() {
    register_file_format({"mpf", "PathFinder music map (platform order, raw casts: little-endian words)",
                          "pathinit.cpp PATH_addmapfile; pathi.h; pathnode.cpp; pathaction.cpp", mpf_match, mpf_convert, mpf_verify});
    register_file_format({"mus", "PathFinder music stream: header checksum + PATHNODEOFFSETS little-endian (SNR/SNS data as shipped)",
                          "pathtrack.cpp:646; pathrwaudiocore.cpp FindSampleOffsets", mus_match, mus_convert, mus_verify});
    register_file_format({"csi", "Csis interface file (exported per platform, raw casts: little-endian)",
                          "csis.cpp Csis::System::Subscribe", csi_match, csi_convert, csi_verify});
}

} // namespace sk8
