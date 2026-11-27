// Speech data the Xbox wrote in its own (big-endian) byte order, converted to little-endian on disk
// (docs/endianness_audit.md). The Xbox readers cast the data and read it natively:
//
//   spch_evt  <bank>Events.evt (members of audio/<lang>/*speech.big): SPCH event database (VoxData, VoxEvent,
//             VoxSentence, VoxPhrase; spch Spchlib.h accessors, spchpick.c, spchrule.c, spchcsis.cpp,
//             spchrslv.c SPCH_AddEventDB / SPCH_ResolveData). Every 16 / 32-bit field swapped; VoxData::pad1
//             (byte 19, 0 in every shipped file) = 0x48 marks a converted database (checked by the PC build).
//   spch_hdr  <name>.hdr (members of the nested *hdr.big): VOXBANKHDR + sample table (spchbank.c SPCH_AddBank,
//             BANKHDR_* accessors). type, subID, bankBlocks, numSubBanks and the valid parameter masks swapped;
//             pad2 (byte 15) = 0x48 marks it.
//   spch_sth  <name>.sth (members of the nested *sth.big): 12-byte entries {s32 stream offset, 8-byte SNR header}
//             (speechsystem.cpp SpeechSystem::PlaySpeech reads the offset with a raw cast). The offset is
//             swapped; the SNR header is EA's big-endian bit stream on every platform and stays.
//   hla       audio/<lang>/*Hals.hla subtitle tables: u32 count + count u32 (sk8speechsystem.cpp LoadHALData).
//
// Layout of the event database and bank header: port/audio/tools/spch_check.py (walked on every shipped file).
#include "fmt_util.h"

#include "sk8conv/io.h"

#include <cstring>

namespace sk8 {

namespace {

const uint8_t kSpchConvertedMark = 0x48;
const size_t kEvtMarkOffset = 19, kHdrMarkOffset = 15;

size_t a4(size_t x) { return (x + 3) & ~size_t(3); }

// ------------------------------------------------------------------ event database (.evt)

// The CSIS subscription size (32 in every shipped database; spch_check.py csis_stride): the one after which the
// name table starts so that every subscription's name offset lands on a string start.
size_t csis_stride(const FlatSwap& s, size_t csis, unsigned numEvents) {
    const uint8_t* b = s.src();
    const size_t n = s.size();
    for (size_t sub : {20, 24, 28, 32, 36, 40}) {
        const size_t names = csis + numEvents * sub;
        if (names >= n || b[names - 1] != 0 || b[names] == 0) continue;
        bool ok = true;
        for (unsigned i = 0; i < numEvents && ok; ++i) {
            const size_t o = s.u32(csis + i * sub);
            ok = names + o < n && (o == 0 || b[names + o - 1] == 0) && b[names + o] != 0;
            for (size_t k = 8; k < sub && ok; ++k) ok = b[csis + i * sub + k] == 0;
        }
        if (ok) return sub;
    }
    return 0;
}

void walk_evt(FlatSwap& s) {
    if (s.size() < 24) throw Error("event database shorter than its header");
    s.bytes(0, 4);                       // revisions
    s.sw(4, 4);                          // csisOffset
    s.bytes(8, 4);
    s.sw(12, 2, 3);                      // saveIncrement, generateID, numEvents
    s.bytes(18, 2);                      // numGlobalMatchParms, pad1 (the marker)
    s.sw(20, 2, 2);                      // eventFilterLength, eventFilterPriority
    const size_t csis = s.u32(4);
    const unsigned numEvents = s.u16(16), numGlobal = s.u8(18);
    const size_t hdr = 24;
    s.sw(hdr, 2, numEvents);
    s.pad(hdr, a4(2 * numEvents));
    const size_t g = hdr + a4(2 * numEvents);
    s.bytes(g, numGlobal);
    for (unsigned ev = 0; ev < numEvents; ++ev) {
        const size_t e = size_t(s.u16(hdr + 2 * ev)) * 4;
        s.sw(e, 2, 3);                   // ID, expiryTime, priority
        s.bytes(e + 6, 6);
        const unsigned nSent = s.u8(e + 6), nRules = s.u8(e + 7), nCtx = s.u8(e + 8) >> 4, flags = s.u8(e + 10);
        size_t p = e + 12;
        s.sw(p, 2, nSent);
        s.pad(p, a4(2 * nSent));
        p += a4(2 * nSent);
        const size_t rd = ((nRules + 1) * 3) & ~3u;
        s.bytes(p, rd);
        p += rd;
        const size_t sr = a4((nRules + 7) / 8 * nSent * 2);
        s.bytes(p, sr);
        p += sr;
        const size_t cd = ((nCtx + 1) * 3) & ~3u;
        s.bytes(p, cd);
        p += cd;
        if (flags & 0x08) {              // exact parameter match: types mask + u16 per sentence
            s.sw(p, 4);
            s.sw(p + 4, 2, nSent);
            s.pad(p, a4(4 + 2 * nSent));
            p += a4(4 + 2 * nSent);
        }
        if (flags & 0x10) {              // follow group: u8 count + unaligned u16 IDs
            const unsigned n = s.u8(p);
            s.bytes(p, 1);
            for (unsigned i = 0; i < n; ++i) s.sw(p + 1 + 2 * i, 2);
            p += 1 + 2 * n;
        }
        for (unsigned si = 0; si < nSent; ++si) {
            const size_t st = e + size_t(s.u16(e + 12 + 2 * si)) * 4;
            s.bytes(st, 8);
            const unsigned nMatch = s.u8(st + 3), nCtxS = s.u8(st + 4), nPhr = s.u8(st + 2) >> 2;
            size_t q = st + 8;
            s.need(q, nPhr);
            std::vector<uint8_t> poffs(s.src() + q, s.src() + q + nPhr);
            s.pad(q, a4(nPhr));
            q += a4(nPhr);
            s.sw(q, 4, nCtxS);
            q += 4 * size_t(nCtxS);
            s.sw(q, 4, nMatch);
            for (uint8_t po : poffs) {
                const size_t ph = st + size_t(po) * 4;
                s.sw(ph, 2);             // bankID
                s.pad(ph, 8);
                const int nf = int8_t(s.u8(ph + 4));
                for (int k = 0; k < nf; ++k) {
                    s.sw(ph + 8 + 8 * size_t(k), 4);   // matchValues
                    s.pad(ph + 8 + 8 * size_t(k), 8);
                }
            }
        }
    }
    if (csis) {
        const size_t sub = csis_stride(s, csis, numEvents);
        if (sub != 32) throw Error(strf("CSIS subscription size %zu (the readers step 32)", sub));
        size_t c = csis;
        for (unsigned i = 0; i < numEvents; ++i, c += sub) {
            s.sw(c, 4);                  // name offset
            s.sw(c + 4, 2, 2);           // system / interface CRC
            s.pad(c, sub);
        }
        s.pad(c, s.size() - c);          // the names
        if (csis >= 4) {
            // 'p' (0x70) filler aligns the CSIS area
            for (size_t i = csis - 4; i < csis; ++i)
                if (!s.claimed(i) && s.src()[i] == 0x70) s.pad(i, 1);
        }
    }
}

bool evt_match(const std::string&, const std::string&, const std::string& ext, const uint8_t* h, size_t n) {
    return ext == ".evt" && n >= 24 && h[0] == 3 && h[1] == 21;
}

// PS3 event databases (docs/ps3_source.md) are the Xbox layout except the CSIS subscriptions at the end: 64 bytes
// each {u64 name offset, u16 system CRC, u16 interface CRC, run-time words (zero)} against the Xbox 32 {u32 name
// offset, the two CRCs, zeros}; the names follow the array (offsets from the names' start). Repacked to 32.
bool evt_ps3_to_xbox(const std::vector<uint8_t>& d, std::vector<uint8_t>* out) {
    if (d.size() < 24) return false;
    const size_t csis = be32(&d[4]);
    const unsigned numEvents = be16(&d[16]);
    if (!csis || csis + size_t(numEvents) * 64 > d.size()) return false;
    const size_t names = csis + size_t(numEvents) * 64;
    if (names >= d.size() || d[names - 1] != 0) return false;
    for (unsigned i = 0; i < numEvents; ++i) {
        const uint8_t* s = &d[csis + 64 * i];
        if (be32(s) != 0) return false;                     // high word of the 64-bit name offset
        const size_t o = be32(s + 4);
        if (names + o >= d.size() || (o && d[names + o - 1] != 0) || d[names + o] == 0) return false;
        for (size_t k = 12; k < 64; ++k)
            if (s[k]) return false;
    }
    out->assign(d.begin(), d.begin() + csis);
    for (unsigned i = 0; i < numEvents; ++i) {
        const uint8_t* s = &d[csis + 64 * i];
        uint8_t x[32] = {};
        memcpy(x, s + 4, 8);                                // name offset (low word), the two CRCs
        out->insert(out->end(), x, x + 32);
    }
    out->insert(out->end(), d.begin() + names, d.end());
    return true;
}

FileConvResult evt_convert(const FileConvInput& in) {
    std::vector<uint8_t> repacked;
    if (file_conv_config().platform == SourcePlatform::PS3) {
        if (!evt_ps3_to_xbox(*in.data, &repacked)) return fmt_pending("PS3 event database: CSIS subscriptions not the 64-byte form");
    }
    const std::vector<uint8_t>& d = repacked.empty() ? *in.data : repacked;
    if (d[kEvtMarkOffset] != 0) return fmt_pending(strf("VoxData::pad1 is 0x%02X (0 in shipped data)", d[kEvtMarkOffset]));
    std::vector<uint8_t> out = flat_convert(d, walk_evt, "spch event database");
    out[kEvtMarkOffset] = kSpchConvertedMark;
    return fmt_converted(std::move(out));
}

std::string evt_verify(const FileConvInput& in, const FileConvResult& r) {
    std::vector<uint8_t> o = r.out;
    if (o[kEvtMarkOffset] != kSpchConvertedMark) return "marker not set";
    o[kEvtMarkOffset] = (*in.data)[kEvtMarkOffset];
    std::vector<uint8_t> repacked;
    if (file_conv_config().platform == SourcePlatform::PS3 && evt_ps3_to_xbox(*in.data, &repacked))
        return flat_roundtrip(repacked, o, walk_evt, "spch event database (PS3, repacked)");
    return flat_roundtrip(*in.data, o, walk_evt, "spch event database");
}

// ------------------------------------------------------------------ bank header (.hdr)

void walk_hdr(FlatSwap& s) {
    if (s.size() < 16) throw Error("bank header shorter than VOXBANKHDR");
    s.sw(0, 2);                          // type
    s.bytes(2, 2);                       // parmFlags, numSamples
    s.sw(4, 4);                          // subID
    s.bytes(8, 2);                       // sampleRepeat, blockSize
    s.sw(10, 2, 2);                      // bankBlocks, numSubBanks
    s.bytes(14, 2);                      // pad, pad2 (the marker)
    const unsigned parmFlags = s.u8(2), ns = s.u8(3), srep = s.u8(8), np = parmFlags & 0x7F;
    size_t p = 16;
    s.pad(p, a4(16 + (np + 2) * ns) - 16);   // the samples (bytes)
    p = a4(16 + (np + 2) * ns);
    s.sw(p, 4, np);                      // valid parameter masks
    p += 4 * size_t(np);
    if (parmFlags & 0x80) {              // cycle bits
        s.bytes(p, (ns + 7) / 8 + 1);
        p += (ns + 7) / 8 + 1;
    }
    if (srep) {                          // sample repeat table
        s.bytes(p, srep + 1);
        p += srep + 1;
    }
    for (; p < s.size() && (p & 3) && s.src()[p] == 0x70; ++p) s.pad(p, 1);   // 'p' filler to the word
}

bool hdr_match(const std::string&, const std::string&, const std::string& ext, const uint8_t*, size_t n) {
    return ext == ".hdr" && n >= 16;
}

FileConvResult hdr_convert(const FileConvInput& in) {
    const std::vector<uint8_t>& d = *in.data;
    if (d[kHdrMarkOffset] != 0) return fmt_pending(strf("VOXBANKHDR pad2 is 0x%02X (0 in shipped data)", d[kHdrMarkOffset]));
    std::vector<uint8_t> out = flat_convert(d, walk_hdr, "spch bank header");
    out[kHdrMarkOffset] = kSpchConvertedMark;
    return fmt_converted(std::move(out));
}

std::string hdr_verify(const FileConvInput& in, const FileConvResult& r) {
    std::vector<uint8_t> o = r.out;
    if (o[kHdrMarkOffset] != kSpchConvertedMark) return "marker not set";
    o[kHdrMarkOffset] = (*in.data)[kHdrMarkOffset];
    return flat_roundtrip(*in.data, o, walk_hdr, "spch bank header");
}

// ------------------------------------------------------------------ stream header (.sth)

void walk_sth(FlatSwap& s) {
    if (s.size() % 12) throw Error(strf("stream header of %zu bytes (12-byte entries)", s.size()));
    for (size_t o = 0; o < s.size(); o += 12) {
        s.sw(o, 4);                      // stream offset
        s.bytes(o + 4, 8);               // SNR header (EA big-endian bit stream)
    }
}

// Every entry's SNR header must be a version 0 stream header without a loop (the 8 bytes the entry holds).
std::string sth_check(const std::vector<uint8_t>& d) {
    for (size_t o = 0; o + 12 <= d.size(); o += 12) {
        const uint32_t w1 = be32(&d[o + 4]), w2 = be32(&d[o + 8]);
        if ((w1 >> 28) != 0) return strf("entry at %zu: SNR version %u", o, w1 >> 28);
        if ((w2 >> 30) != 1 || ((w2 >> 29) & 1)) return strf("entry at %zu: not an unlooped stream header", o);
    }
    return "";
}

bool sth_match(const std::string&, const std::string&, const std::string& ext, const uint8_t*, size_t n) {
    return ext == ".sth" && n >= 12;
}

FileConvResult sth_convert(const FileConvInput& in) {
    const std::string c = sth_check(*in.data);
    if (!c.empty()) return fmt_pending(c);
    return fmt_converted(flat_convert(*in.data, walk_sth, "speech stream header"));
}

std::string sth_verify(const FileConvInput& in, const FileConvResult& r) {
    return flat_roundtrip(*in.data, r.out, walk_sth, "speech stream header");
}

// ------------------------------------------------------------------ subtitle tables (.hla)

void walk_hla(FlatSwap& s) {
    const uint32_t count = s.u32(0);
    if (4 + uint64_t(count) * 4 != s.size()) throw Error(strf("count %u does not match %zu bytes", count, s.size()));
    s.sw(0, 4, size_t(count) + 1);
}

bool hla_match(const std::string&, const std::string&, const std::string& ext, const uint8_t*, size_t n) {
    return ext == ".hla" && n >= 4;
}

FileConvResult hla_convert(const FileConvInput& in) {
    return fmt_converted(flat_convert(*in.data, walk_hla, "subtitle table"));
}

std::string hla_verify(const FileConvInput& in, const FileConvResult& r) {
    return flat_roundtrip(*in.data, r.out, walk_hla, "subtitle table");
}

} // namespace

void register_fmt_aud_spch() {
    register_file_format({"spch_evt", "speech event database (big-endian raw reads: swapped, VoxData::pad1 = 0x48)",
                          "spchrslv.c SPCH_AddEventDB; Spchlib.h accessors; spchpick.c; spchcsis.cpp", evt_match, evt_convert,
                          evt_verify});
    register_file_format({"spch_hdr", "speech bank header (big-endian raw reads: swapped, pad2 = 0x48)",
                          "spchbank.c SPCH_AddBank; BANKHDR_* accessors", hdr_match, hdr_convert, hdr_verify});
    register_file_format({"spch_sth", "speech stream header (stream offset raw read: swapped; SNR header kept)",
                          "speechsystem.cpp SpeechSystem::PlaySpeech pSth[sthOffset]", sth_match, sth_convert, sth_verify});
    register_file_format({"hla", "speech subtitle table (big-endian words: swapped)", "sk8speechsystem.cpp LoadHALData",
                          hla_match, hla_convert, hla_verify});
}

} // namespace sk8
