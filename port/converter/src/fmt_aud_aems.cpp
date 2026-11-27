// AEMS module banks (.abk, "ABKC", members of the audio .big archives): written by the Xbox tool chain in the
// console's own (big-endian) byte order and read with raw struct accesses by rwaudiocore 3.02 (aemsdef.h;
// saemsamb.cpp SNDAEMS_addmodulebank, saems.cpp SNDAEMSI_resolvemodulebank / InterpretModule /
// SNDAEMSI_CreateModuleInstance / the SNDAEMSI_update* component functions, GetSampleInfoFromBank). The PC build
// reads them natively, so they are converted to little-endian here (docs/endianness_audit.md):
//
//   ModuleBank header (92): id[4], ver, 3 bytes, platform, targetType, u16 nummodules, 20 x 32-bit words.
//   Modules (60 each + one s32 data offset per player and class controller), the bytecode (u8 type, u8 route
//   count, 2 pad, routes {s32 source, s32 destination}, s32 state size; 0xFF ends a module), the module data
//   (MODULEINSTANCE, then each component state in its type's layout: 32-bit words with the narrow fields listed in
//   component_layout), the TABLE and SAMPLEGROUP records the components point at, the function and static data
//   fixup tables, the interface references and the CRCs of the IDs they name.
//   The Snd10 sample bank ("S10A" header: id[4], u8 version, pad, u16 serialNumber, s32 numSamples; then s32
//   offset per sample, read natively by GetSampleInfoFromBank, saems.cpp:186), the offsets little-endian; the
//   samples are SndPlayer1 SNR / SNS data (EA-defined big-endian bit stream, byte data here).
//   ModuleBank::platform (5 = Xenon as shipped) becomes 0x48, the "little-endian bank" marker the PC
//   SNDAEMS_addmodulebank checks.
//
// The walk claims every byte (FlatSwap); it follows port/audio/tools/aems_check.py, whose expected images
// (aems_expected.py) the PC runtime swap this replaces was tested against (sk8aems_test, 186 banks).
#include "fmt_util.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <set>

namespace sk8 {

namespace {

const size_t kHdr = 92, kModule = 60, kInstance = 24, kPlatformOffset = 8;
const uint8_t kLittleEndianMarker = 0x48;

inline size_t a4(size_t x) { return (x + 3) & ~size_t(3); }

struct Narrow {
    uint32_t off;
    unsigned width;   // 1 = byte data, 2 = 16-bit
};

// Narrow fields of a component state of type t at c, the expected state size, and the record pointer fields
// ({offset: true = TABLE, false = SAMPLEGROUP}). Every other byte of the state is part of a 32-bit word.
size_t component_layout(const FlatSwap& s, int t, size_t c, std::vector<Narrow>& nw, std::map<uint32_t, bool>& ptrs) {
    auto u8 = [&](size_t o) { return s.u8(c + o); };
    auto u16 = [&](size_t o) { return s.u16(c + o); };
    auto by = [&](uint32_t o, uint32_t n) {
        for (uint32_t i = 0; i < n; ++i) nw.push_back({o + i, 1});
    };
    auto hw = [&](uint32_t o) { nw.push_back({o, 2}); };
    switch (t) {
    case 0: return 20;                                  // ClassDestructorState
    case 1: by(16, 4); return 20 + 4 * u8(16);          // ClassDataState
    case 2: return 28;                                  // GlobalVariableState
    case 3: return 4;                                   // CREATESTATE
    case 4: return 16;                                  // DESTROYSTATE
    case 5: {                                           // CallFunctionState
        by(8, 4);
        const size_t n = u8(9);
        return 12 + (u8(8) ? 8 * n : 0) + 4 + 4 * n;
    }
    case 6: by(12, 4); return 24;                       // COUNTERSTATE
    case 7: return 16;                                  // RANDOMSTATE
    case 8: {                                           // RANDOMSHUFFLESTATE
        hw(0);
        by(2, 2);
        hw(8);
        hw(10);
        const unsigned es = u8(2), rng = u16(10), io = u16(0);
        if (es != 1 && es != 2) throw Error(strf("shuffle entry size %u", es));
        if (io != a4(16 + es * rng)) throw Error(strf("shuffle inputoffset %u, range %u x %u", io, rng, es));
        if (es == 1)
            by(16, io - 16);
        else
            for (unsigned i = 0; i < (io - 16) / 2; ++i) hw(16 + 2 * i);
        return io + 4;
    }
    case 9: ptrs[0] = true; return 20;                  // RANDOMWEIGHTEDSTATE
    case 10: by(16, 4); return 24;                      // RANGETRIGSTATE
    case 11: by(4, 4); return 16;                       // DELAYTRIGSTATE
    case 12: {                                          // STATEGENSTATE
        hw(0);
        by(2, 2);
        const unsigned n = u8(2);
        if (u16(0) != 8 + 4 * n) throw Error(strf("stategen inputoffset %u for %u inputs", u16(0), n));
        return 8 + 8 * n;
    }
    case 13: case 17: case 19: case 20: case 22:        // MERGE / MUX / MIN / MAX / ADD
        by(0, 4);
        return 4 + 4 * u8(0) + (t == 17 ? 4 : 0);
    case 14: {                                          // ENVELOPESTATE
        hw(0);
        by(2, 2);
        by(16, 2);
        hw(18);
        const unsigned n = u8(16);
        if (u16(0) != 24 + 8 * n) throw Error(strf("envelope inputoffset %u for %u segments", u16(0), n));
        return 24 + 8 * n + 4;
    }
    case 15: ptrs[0] = true; return 16;                 // TABLESTATE
    case 16:                                            // DELAYLINESTATE
        for (uint32_t o : {0u, 2u, 4u, 6u}) hw(o);
        if (u16(0) != 12 + 4 * u16(2)) throw Error(strf("delayline inputoffset %u for %u slots", u16(0), u16(2)));
        return 12 + 4 * u16(2) + 8;
    case 18: by(0, 2); hw(2); return 12 + 4 * u8(0);    // DEMUXSTATE
    case 21: by(0, 4); return 8 + 4 * u8(0);            // SCALESTATE
    case 23: case 24: case 25: case 26: case 33: case 34: case 36: return 8;
    case 27: {                                          // PLAYERSTATE
        by(12, 8);
        ptrs[4] = false;
        const unsigned n = u8(14);
        for (unsigned i = 0; i < n; ++i) by(28 + 12 * i, 4);
        return 28 + 12 * n + (u8(15) ? 8 : 0) + (u8(17) ? 32 : 0);
    }
    case 28: by(0, 4); return 16;                       // OSCILLATORSTATE
    case 29: return 28;                                 // RAMPSTATE
    case 30: by(0, 4); return 8 + 4 * u8(0);            // ADDMAXSTATE
    case 31: case 32: case 35: return 12;
    case 37: by(24, 4); return 28 + 4 * u8(24);         // FunctionState
    case 38: {                                          // ControlClassState
        by(12, 4);
        const size_t n = u8(13);
        return 16 + (u8(12) ? 8 * n : 0) + 8 + 4 * n;
    }
    case 39: return 24;                                 // SetGlobalVariableState
    default: throw Error(strf("component type %d", t));
    }
}

void walk_bank(FlatSwap& s) {
    const size_t n = s.size();
    if (n < kHdr || memcmp(s.src(), "ABKC", 4) != 0) throw Error("no ABKC");
    auto s32 = [&](size_t o) { return int32_t(s.u32(o)); };

    // ModuleBank
    const unsigned nummodules = s.u16(10);
    const int32_t totalsize = s32(20), residentsize = s32(24), moduleoffset = s32(28), sfxbankoffset = s32(32),
                  sfxbanksize = s32(36), midioff = s32(40), midisize = s32(44), funcfix = s32(48),
                  staticfix = s32(52), interfaces = s32(56);
    s.bytes(0, 10);
    s.sw(10, 2);
    s.sw(12, 4, (kHdr - 12) / 4);
    if (size_t(totalsize) != n) throw Error(strf("totalsize %d, file %zu", totalsize, n));
    if (midioff || midisize) throw Error("midi bank");
    static const uint8_t kRuntime[32] = {0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    if (memcmp(s.src() + 60, kRuntime, 32) != 0) throw Error("run-time header fields not as shipped");
    if (moduleoffset != int32_t(kHdr)) throw Error(strf("moduleoffset %d", moduleoffset));

    // Snd10 sample bank: header, offset table, then the samples (byte data)
    if (sfxbankoffset) {
        const size_t sb = size_t(sfxbankoffset);
        s.need(sb, size_t(sfxbanksize));
        if (memcmp(s.src() + sb, "S10A", 4) != 0 || sfxbankoffset != residentsize) throw Error(strf("sample bank at %d", sfxbankoffset));
        if (funcfix != sfxbankoffset + sfxbanksize) throw Error("tables not right after the sample bank");
        s.bytes(sb, 6);                     // id, version, pad
        s.sw(sb + 6, 2);                    // serialNumber
        s.sw(sb + 8, 4);                    // numSamples
        const int32_t ns = s32(sb + 8);
        if (ns < 0 || 12 + 4 * size_t(ns) > size_t(sfxbanksize)) throw Error(strf("sample bank: %d samples", ns));
        s.sw(sb + 12, 4, size_t(ns));
        int32_t prev = 0;
        for (int32_t i = 0; i < ns; ++i) {
            const int32_t o = s32(sb + 12 + 4 * size_t(i));
            if (o == -1) continue;          // unused slot
            if (o < 12 + 4 * ns || o >= sfxbanksize || o <= prev) throw Error(strf("sample %d offset %d", i, o));
            prev = o;
        }
        const size_t data = sb + 12 + 4 * size_t(ns);
        s.bytes(data, sb + size_t(sfxbanksize) - data);
    }

    // modules
    struct Mod {
        unsigned ng, nf, npl, cdp, cdap, ncc;
        uint32_t pcode, pdata, datasize, destroyoff;
        std::vector<int32_t> offs;
    };
    std::vector<Mod> mods;
    size_t o = kHdr;
    for (unsigned i = 0; i < nummodules; ++i) {
        for (size_t k = 4; k < 28; k += 4)
            if (s.u32(o + k)) throw Error(strf("module %u run-time fields not zero", i));
        if (s.u16(o + 28) || s.u32(o + 56)) throw Error(strf("module %u run-time fields not zero", i));
        Mod m;
        m.ng = s.u16(o + 32);
        m.nf = s.u16(o + 34);
        m.npl = s.u8(o + 36);
        m.cdp = s.u8(o + 37);
        m.cdap = s.u8(o + 38);
        m.ncc = s.u8(o + 39);
        m.pcode = s.u32(o + 40);
        m.pdata = s.u32(o + 44);
        m.datasize = s.u32(o + 48);
        m.destroyoff = s.u32(o + 52);
        s.sw(o, 4, 7);
        s.sw(o + 28, 2, 4);
        s.bytes(o + 36, 4);
        s.sw(o + 40, 4, 5);
        const unsigned cnt = m.npl + m.ncc;
        for (unsigned k = 0; k < cnt; ++k) m.offs.push_back(s32(o + kModule + 4 * k));
        s.sw(o + kModule, 4, cnt);
        mods.push_back(m);
        o += kModule + 4 * cnt;
    }

    // bytecode + module data
    std::map<uint32_t, int> comp_type;              // component state offset -> type
    std::map<uint32_t, bool> pointer_fields;        // record pointer field -> table?
    for (size_t mi = 0; mi < mods.size(); ++mi) {
        const Mod& m = mods[mi];
        size_t p = m.pcode, c = m.pdata;
        s.need(c, kInstance);
        for (size_t k = 0; k < kInstance; ++k)
            if (s.u8(c + k)) throw Error(strf("module %zu instance header not zero", mi));
        s.sw(c, 4, kInstance / 4);
        c += kInstance;
        std::vector<int> types;
        while (s.u8(p) != 0xFF) {
            const int t = s.u8(p);
            const unsigned nr = s.u8(p + 1);
            if (s.u8(p + 2) || s.u8(p + 3)) throw Error("instruction pad not zero");
            s.bytes(p, 4);
            for (unsigned r = 0; r < nr; ++r) {
                const int32_t src = s32(p + 4 + 8 * r), dst = s32(p + 8 + 8 * r);
                if ((src != -1 && (src & 3)) || (dst & 3)) throw Error("route not word aligned");
            }
            s.sw(p + 4, 4, 2 * nr);
            const int32_t size = s32(p + 4 + 8 * nr);
            s.sw(p + 4 + 8 * nr, 4);
            if (size <= 0 || (size & 3) || c + size_t(size) > size_t(m.pdata) + m.datasize)
                throw Error(strf("component size %d", size));
            std::vector<Narrow> nw;
            std::map<uint32_t, bool> ptrs;
            const size_t exp = component_layout(s, t, c, nw, ptrs);
            if (exp != size_t(size)) throw Error(strf("component type %d state %zu bytes, the bytecode says %d", t, exp, size));
            std::vector<uint8_t> narrow(size_t(size), 0);
            for (const Narrow& f : nw) {
                if (f.width == 2) s.sw(c + f.off, 2);
                else s.bytes(c + f.off, 1);
                for (unsigned k = 0; k < f.width; ++k) narrow[f.off + k] = 1;
            }
            for (size_t k = 0; k < size_t(size); k += 4) {
                const int cnt = narrow[k] + narrow[k + 1] + narrow[k + 2] + narrow[k + 3];
                if (cnt == 0) s.sw(c + k, 4);
                else if (cnt != 4) throw Error(strf("component type %d: narrow fields split a word at %zu", t, k));
            }
            for (const auto& pf : ptrs) pointer_fields[uint32_t(c + pf.first)] = pf.second;
            comp_type[uint32_t(c)] = t;
            types.push_back(t);
            c += size_t(size);
            p += 4 + 8 * nr + 4;
        }
        if (s.u8(p + 1) || s.u8(p + 2) || s.u8(p + 3)) throw Error("end instruction");
        s.bytes(p, 4);
        if (c != size_t(m.pdata) + m.datasize) throw Error(strf("module %zu data size mismatch", mi));
        // subscription components lead the data in CreateModuleInstance's order
        std::vector<int> lead;
        lead.insert(lead.end(), m.cdp, 0);
        lead.insert(lead.end(), m.ng, 2);
        lead.insert(lead.end(), m.cdap, 1);
        lead.insert(lead.end(), m.nf, 37);
        if (types.size() < lead.size() || !std::equal(lead.begin(), lead.end(), types.begin()))
            throw Error(strf("module %zu subscription components out of order", mi));
        auto at = comp_type.find(m.pdata + m.destroyoff);
        if (at == comp_type.end() || at->second != 4) throw Error(strf("module %zu destroy offset", mi));
        for (size_t k = 0; k < m.offs.size(); ++k) {
            const int want = k < m.npl ? 27 : 38;
            auto it = comp_type.find(uint32_t(int32_t(m.pdata) + m.offs[k]));
            if (it == comp_type.end() || it->second != want) throw Error(strf("module %zu data offset %zu", mi, k));
        }
    }

    // function fixups (none shipped) and static data fixups (each one is a component's record pointer)
    const int32_t nff = s32(size_t(funcfix));
    if (nff) throw Error("function fixups");
    s.sw(size_t(funcfix), 4);
    const int32_t nsf = s32(size_t(staticfix));
    if (nsf < 0) throw Error("static data fixups");
    s.sw(size_t(staticfix), 4, 1 + size_t(nsf));
    std::map<int32_t, bool> targets;
    for (int32_t k = 0; k < nsf; ++k) {
        const uint32_t f = s.u32(size_t(staticfix) + 4 + 4 * size_t(k));
        auto it = pointer_fields.find(f);
        if (it == pointer_fields.end()) throw Error(strf("static data fixup %d is not a record pointer", k));
        const bool table = it->second;
        pointer_fields.erase(it);
        auto ins = targets.insert({s32(f), table});
        if (ins.first->second != table) throw Error("record used as table and sample group");
    }
    if (!pointer_fields.empty()) throw Error(strf("%zu record pointers without a fixup", pointer_fields.size()));
    for (const auto& tg : targets) {
        const size_t t = size_t(tg.first);
        if (tg.second) {
            const unsigned es = s.u8(t);
            if ((es != 1 && es != 2 && es != 4) || s.u8(t + 1)) throw Error(strf("table entry size %u", es));
            size_t ne = s.u16(t + 2);
            const int32_t tmin = s32(t + 4), tmax = s32(t + 8);
            if (ne == 0) ne = 0x10000;                  // u16 count: 65,536 entries store 0
            if (s.f32(t + 12) == 1.0f && int64_t(ne) != int64_t(tmax) - tmin + 1) throw Error("table entry count");
            s.bytes(t, 2);
            s.sw(t + 2, 2);
            s.sw(t + 4, 4, 3);
            if (es > 1) s.sw(t + 16, es, ne);
            else s.bytes(t + 16, ne);
            s.pad(t + 16 + es * ne, a4(es * ne) - es * ne);
        } else {
            const int32_t ne = s32(t);
            if (ne < 0) throw Error("sample group count");
            s.sw(t, 4);
            for (int32_t e = 0; e < ne; ++e) {
                const size_t q = t + 4 + 12 * size_t(e);
                s.sw(q, 2);
                s.bytes(q + 2, 6);
                s.sw(q + 8, 4);
            }
        }
    }

    // interface references and the IDs they name (u16 system CRC, u16 interface CRC, NUL-terminated name)
    const int32_t nif = s32(size_t(interfaces));
    if (nif < 0) throw Error("interface count");
    s.sw(size_t(interfaces), 4);
    std::set<int32_t> ids;
    for (int32_t k = 0; k < nif; ++k) {
        const size_t q = size_t(interfaces) + 4 + 12 * size_t(k);
        const int32_t ho = s32(q), ido = s32(q + 4);
        const unsigned t = s.u8(q + 8);
        if (t > 2 || (ho & 3) || ho >= residentsize) throw Error(strf("interface reference %d", k));
        s.sw(q, 4, 2);
        s.bytes(q + 8, 4);
        ids.insert(ido);
    }
    for (int32_t ido : ids) {
        size_t e = size_t(ido) + 4;
        while (s.u8(e)) {
            const uint8_t ch = s.u8(e);
            if (ch < 0x20 || ch > 0x7E) throw Error("interface name");
            ++e;
        }
        if (e == size_t(ido) + 4) throw Error("empty interface name");
        s.sw(size_t(ido), 2, 2);
        s.bytes(size_t(ido) + 4, e + 1 - size_t(ido) - 4);
    }
    // what is left is zero padding (FlatSwap::finish rejects non-zero bytes)
}

// ------------------------------------------------------------------ PS3 banks
//
// PS3 banks (ModuleBank::platform 10, docs/ps3_source.md) are the same structures laid out with 8-byte pointers
// and 8-byte alignment (the tool's LP64 layout): ModuleBank 120 bytes, Module 104 + 4 per data offset,
// MODULEINSTANCE 48, every component state rounded up to 8, and the states holding pointers, Csis handles or
// clients wider (aemsdef.h / csis.h). The bytecode, TABLE / SAMPLEGROUP records, sample bank, fixup and interface
// tables are the same formats. ps3_to_xbox() lays a PS3 bank out the Xbox way (big-endian, platform 5) and maps
// every offset (module code / data, route sources and destinations, data offsets, record pointers, static fixups,
// interface handles and IDs); the Xbox walk then converts it like any Xbox bank. Checked against the Xbox disc: for
// all 186 banks the result equals the Xbox bank byte for byte up to the sample bank, except 13 banks whose
// SAMPLEGROUP priorities / one parameter differ in content, and the tables after the sample bank equal the Xbox
// ones shifted by the (EA Layer 3 vs EA-XMA) sample bank size difference (the PS3 lane's scripts\
// aems_conv.py, the prototype of this code).
const uint8_t kPlatformPs3 = 10, kPlatformXenon = 5;
const size_t kPs3Hdr = 120, kPs3Module = 104, kPs3Instance = 48;

// Fixed fields (Xbox offset, PS3 offset, bytes) and the variable tail (Xbox start, PS3 start) of the states that
// differ; record pointers: the Xbox 4-byte field and the PS3 8-byte slot.
struct Ps3StateMap {
    int type;
    struct F {
        uint32_t x, p, n;
    } f[5];
    unsigned nf;
    int32_t tail_x, tail_p;        // -1: no tail
    int32_t ptr_x, ptr_p;          // record pointer, -1: none
};
const Ps3StateMap kPs3States[] = {
    {0, {{16, 32, 4}}, 1, -1, -1, -1, -1},                                                // ClassDestructorState
    {1, {{16, 32, 4}}, 1, 20, 40, -1, -1},                                                // ClassDataState
    {2, {{4, 8, 4}, {24, 48, 4}}, 2, -1, -1, -1, -1},                                     // GlobalVariableState
    {4, {{12, 24, 4}}, 1, -1, -1, -1, -1},                                                // DESTROYSTATE
    {5, {{4, 8, 4}, {8, 16, 4}}, 2, 12, 24, -1, -1},                                      // CallFunctionState
    {9, {{4, 8, 4}, {8, 12, 4}, {12, 16, 4}, {16, 24, 4}}, 4, -1, -1, 0, 0},              // RANDOMWEIGHTEDSTATE
    {15, {{4, 8, 4}, {8, 12, 4}, {12, 16, 4}}, 3, -1, -1, 0, 0},                          // TABLESTATE
    {27, {{12, 24, 8}}, 1, 20, 32, 4, 8},                                                 // PLAYERSTATE
    {37, {{4, 8, 4}, {24, 48, 4}}, 2, 28, 56, -1, -1},                                    // FunctionState
    {39, {{4, 8, 4}, {8, 16, 12}}, 2, 20, 32, -1, -1},                                    // SetGlobalVariableState
};
const Ps3StateMap* ps3_state_map(int t) {
    for (const Ps3StateMap& m : kPs3States)
        if (m.type == t) return &m;
    return nullptr;
}

// Xbox size of a state from its (big-endian) content: component_layout's rules.
size_t xbox_state_size(int t, const uint8_t* s) {
    switch (t) {
    case 23: case 24: case 25: case 26: case 33: case 34: case 36: return 8;
    case 31: case 32: case 35: return 12;
    case 3: return 4;
    case 6: return 24;
    case 7: return 16;
    case 8: return size_t(be16(s)) + 4;
    case 10: return 24;
    case 11: return 16;
    case 12: return 8 + 8 * size_t(s[2]);
    case 13: case 17: case 19: case 20: case 22: return 4 + 4 * size_t(s[0]) + (t == 17 ? 4 : 0);
    case 14: return 24 + 8 * size_t(s[16]) + 4;
    case 16: return 12 + 4 * size_t(be16(s + 2)) + 8;
    case 18: return 12 + 4 * size_t(s[0]);
    case 21: return 8 + 4 * size_t(s[0]);
    case 28: return 16;
    case 29: return 28;
    case 30: return 8 + 4 * size_t(s[0]);
    default: throw Error(strf("PS3 bank: component type %d", t));
    }
}
// Xbox size of a PS3 state of a widened type (PS3 content)
size_t xbox_state_size_ps3(int t, const uint8_t* p) {
    switch (t) {
    case 0: return 20;
    case 1: return 20 + 4 * size_t(p[32]);
    case 2: return 28;
    case 4: return 16;
    case 5: return 12 + (p[16] ? 8 * size_t(p[17]) : 0) + 4 + 4 * size_t(p[17]);
    case 9: return 20;
    case 15: return 16;
    case 27: return 28 + 12 * size_t(p[26]) + (p[27] ? 8 : 0) + (p[29] ? 32 : 0);
    case 37: return 28 + 4 * size_t(p[48]);
    case 39: return 24;
    default: throw Error(strf("PS3 bank: component type %d", t));
    }
}
// PS3 field offset inside a state of type t -> its Xbox offset (route sources / destinations, handles)
uint32_t map_state_field(int t, uint32_t p) {
    const Ps3StateMap* m = ps3_state_map(t);
    if (!m) return p;
    for (unsigned i = 0; i < m->nf; ++i)
        if (p >= m->f[i].p && p < m->f[i].p + m->f[i].n) return m->f[i].x + (p - m->f[i].p);
    if (m->tail_p >= 0 && p >= uint32_t(m->tail_p)) return uint32_t(m->tail_x) + (p - uint32_t(m->tail_p));
    if (m->ptr_p >= 0 && p == uint32_t(m->ptr_p)) return uint32_t(m->ptr_x);
    if (p == 0 && (t == 2 || t == 5 || t == 37 || t == 39)) return 0;     // the Csis handle at the start
    throw Error(strf("PS3 bank: field %u of a type %d state has no Xbox place", p, t));
}

std::vector<uint8_t> ps3_to_xbox(const std::vector<uint8_t>& d) {
    auto u32 = [&](size_t o) {
        if (o + 4 > d.size()) throw Error("PS3 bank: read past the end");
        return be32(&d[o]);
    };
    auto s32 = [&](size_t o) { return int32_t(u32(o)); };
    if (d.size() < kPs3Hdr || memcmp(d.data(), "ABKC", 4) != 0 || d[kPlatformOffset] != kPlatformPs3) throw Error("not a PS3 bank");
    const unsigned nm = be16(&d[10]);
    const uint32_t resident = u32(24), modoff = u32(28), sfx = u32(32), sfxsize = u32(36), funcfix = u32(48), staticfix = u32(52),
                   iface = u32(56);
    if (modoff != kPs3Hdr || u32(40) || u32(44) || sfx != resident || funcfix != sfx + sfxsize) throw Error("PS3 bank: header layout");

    struct Ins {
        int t;
        std::vector<std::pair<int32_t, int32_t>> routes;
        uint32_t at, pat, psize, xat = 0, xsize = 0;
    };
    struct Mod {
        size_t at;
        unsigned npl, ncc;
        uint32_t pcode, pdata, datasize, destroy, code_end = 0, xdatasize = 0;
        std::vector<int32_t> offs;
        std::vector<Ins> ins;
        size_t xat = 0, xcode = 0, xdata = 0;
    };
    std::vector<Mod> mods;
    size_t o = kPs3Hdr;
    for (unsigned i = 0; i < nm; ++i) {
        Mod m;
        m.at = o;
        if (u32(o + 72) || u32(o + 80)) throw Error("PS3 bank: 64-bit module pointer");
        m.npl = d[o + 64];
        m.ncc = d[o + 67];
        m.pcode = u32(o + 76);
        m.pdata = u32(o + 84);
        m.datasize = u32(o + 88);
        m.destroy = u32(o + 92);
        for (unsigned k = 0; k < m.npl + m.ncc; ++k) m.offs.push_back(s32(o + kPs3Module + 4 * k));
        o += kPs3Module + 4 * size_t(m.npl + m.ncc);
        mods.push_back(std::move(m));
    }
    const size_t mods_end = o;
    for (Mod& m : mods) {
        size_t p = m.pcode;
        uint32_t c = m.pdata + uint32_t(kPs3Instance);
        if (size_t(m.pdata) + kPs3Instance > d.size()) throw Error("PS3 bank: module data");
        for (size_t k = 0; k < kPs3Instance; ++k)
            if (d[m.pdata + k]) throw Error("PS3 bank: module instance header not zero");
        uint32_t xo = uint32_t(kInstance);
        while (true) {
            if (p >= d.size()) throw Error("PS3 bank: bytecode past the end");
            if (d[p] == 0xFF) break;
            Ins in;
            in.t = d[p];
            const unsigned nr = d[p + 1];
            for (unsigned r = 0; r < nr; ++r) in.routes.push_back({s32(p + 4 + 8 * r), s32(p + 8 + 8 * r)});
            in.psize = u32(p + 4 + 8 * nr);
            in.at = uint32_t(p);
            in.pat = c;
            if (size_t(c) + in.psize > size_t(m.pdata) + m.datasize) throw Error("PS3 bank: component state past the module data");
            const uint8_t* st = &d[c];
            if (ps3_state_map(in.t)) {
                in.xsize = uint32_t(xbox_state_size_ps3(in.t, st));
            } else {
                in.xsize = uint32_t(xbox_state_size(in.t, st));
                if (align_up(in.xsize, 8) != in.psize) throw Error(strf("PS3 bank: type %d state %u bytes, Xbox %u", in.t, in.psize, in.xsize));
                for (size_t k = in.xsize; k < in.psize; ++k)
                    if (st[k]) throw Error("PS3 bank: state padding not zero");
            }
            in.xat = xo;
            xo += in.xsize;
            c += in.psize;
            p += 8 + 8 * size_t(nr);
            m.ins.push_back(std::move(in));
        }
        m.code_end = uint32_t(p + 4);
        if (c != m.pdata + m.datasize) throw Error("PS3 bank: module data size");
        m.xdatasize = xo;
    }
    // blocks (bytecode and module data) in file order
    struct Block {
        uint32_t start, end;
        bool data;
        Mod* m;
    };
    std::vector<Block> blocks;
    for (Mod& m : mods) {
        blocks.push_back({m.pcode, m.code_end, false, &m});
        blocks.push_back({m.pdata, m.pdata + m.datasize, true, &m});
    }
    std::sort(blocks.begin(), blocks.end(), [](const Block& a, const Block& b) { return a.start < b.start; });
    if (!blocks.empty() && blocks[0].start < mods_end) throw Error("PS3 bank: blocks overlap the modules");

    std::vector<uint8_t> x(kHdr, 0);
    memcpy(x.data(), d.data(), 60);
    x[kPlatformOffset] = kPlatformXenon;
    put_be32(&x[64], 0xFFFFFFFFu);       // the run-time words as the Xbox files have them (walk_bank: kRuntime)
    put_be32(&x[68], 0xFFFFFFFFu);
    for (Mod& m : mods) {
        m.xat = x.size();
        x.resize(x.size() + kModule + 4 * size_t(m.npl + m.ncc), 0);
    }
    bool prev_code = false;
    for (const Block& b : blocks) {
        if (b.data && prev_code)
            while (x.size() % 8) x.push_back(0);   // the data area starts 8-aligned, data blocks follow packed
        prev_code = !b.data;
        if (b.data) {
            b.m->xdata = x.size();
            x.resize(x.size() + b.m->xdatasize, 0);
        } else {
            b.m->xcode = x.size();
            x.insert(x.end(), d.begin() + b.start, d.begin() + b.end);
        }
    }
    // PS3 offset of a field in module data (or a module's class handle) -> Xbox offset
    auto map_off = [&](uint32_t off) -> uint32_t {
        for (const Mod& m : mods) {
            if (off >= m.pdata && off < m.pdata + m.datasize) {
                for (const Ins& in : m.ins)
                    if (off >= in.pat && off < in.pat + in.psize) return uint32_t(m.xdata + in.xat + map_state_field(in.t, off - in.pat));
                throw Error("PS3 bank: offset into the module instance header");
            }
            if (off == m.at + 8) return uint32_t(m.xat + 4);     // Module::classHandle
        }
        throw Error(strf("PS3 bank: offset 0x%X is not in module data", off));
    };
    // records named by the static fixups (TABLE for random-weighted / table states, SAMPLEGROUP for players)
    const int32_t nsf = s32(staticfix);
    if (nsf < 0) throw Error("PS3 bank: static fixups");
    std::vector<uint32_t> fixups;
    std::map<uint32_t, bool> records;   // PS3 offset -> table?
    for (int32_t k = 0; k < nsf; ++k) {
        const uint32_t f = u32(staticfix + 4 + 4 * size_t(k));
        if (u32(f)) throw Error("PS3 bank: 64-bit record pointer");
        fixups.push_back(f);
        bool known = false;
        for (const Mod& m : mods)
            for (const Ins& in : m.ins) {
                const Ps3StateMap* sm = ps3_state_map(in.t);
                if (sm && sm->ptr_p >= 0 && f == in.pat + uint32_t(sm->ptr_p)) {
                    records[u32(f + 4)] = in.t != 27;
                    known = true;
                }
            }
        if (!known) throw Error("PS3 bank: static fixup is not a record pointer");
    }
    std::map<uint32_t, uint32_t> rec_x;
    for (const auto& r : records) {
        while (x.size() % 4) x.push_back(0);
        rec_x[r.first] = uint32_t(x.size());
        size_t size;
        if (r.second) {
            const size_t es = d[r.first];
            size_t ne = be16(&d[r.first + 2]);
            if (!ne) ne = 0x10000;
            size = 16 + a4(es * ne);
        } else {
            const int32_t ne = s32(r.first);
            if (ne < 0) throw Error("PS3 bank: sample group count");
            size = 4 + 12 * size_t(ne);
        }
        if (r.first + size > resident) throw Error("PS3 bank: record past the resident part");
        x.insert(x.end(), d.begin() + r.first, d.begin() + r.first + size);
    }
    // states, modules, bytecode
    for (Mod& m : mods) {
        for (const Ins& in : m.ins) {
            const uint8_t* p = &d[in.pat];
            uint8_t* q = &x[m.xdata + in.xat];
            const Ps3StateMap* sm = ps3_state_map(in.t);
            if (!sm) {
                memcpy(q, p, in.xsize);
            } else {
                for (unsigned i = 0; i < sm->nf; ++i) memcpy(q + sm->f[i].x, p + sm->f[i].p, sm->f[i].n);
                if (sm->tail_x >= 0 && in.xsize > uint32_t(sm->tail_x)) {
                    if (sm->tail_p + (in.xsize - sm->tail_x) > in.psize) throw Error("PS3 bank: state tail");
                    memcpy(q + sm->tail_x, p + sm->tail_p, in.xsize - sm->tail_x);
                }
                if (sm->ptr_x >= 0) {
                    if (be32(p + sm->ptr_p)) throw Error("PS3 bank: 64-bit record pointer");
                    const uint32_t v = be32(p + sm->ptr_p + 4);
                    put_be32(q + sm->ptr_x, v ? rec_x.at(v) : 0);
                }
            }
        }
        uint8_t* mx = &x[m.xat];
        memcpy(mx, &d[m.at], 4);                        // id
        memcpy(mx + 28, &d[m.at + 56], 12);             // cur / max instances, counts, flags
        auto state_at = [&](uint32_t pdata_rel) -> uint32_t {
            for (const Ins& in : m.ins)
                if (in.pat == m.pdata + pdata_rel) return in.xat;
            throw Error("PS3 bank: module data offset does not name a component");
        };
        put_be32(mx + 40, uint32_t(m.xcode));
        put_be32(mx + 44, uint32_t(m.xdata));
        put_be32(mx + 48, m.xdatasize);
        put_be32(mx + 52, state_at(m.destroy));
        for (size_t k = 0; k < m.offs.size(); ++k) put_be32(mx + kModule + 4 * k, state_at(uint32_t(m.offs[k])));
        for (size_t k = 0; k < m.ins.size(); ++k) {
            const Ins& in = m.ins[k];
            uint8_t* q = &x[m.xcode + (in.at - m.pcode)];
            for (size_t r = 0; r < in.routes.size(); ++r) {
                const int32_t src = in.routes[r].first, dst = in.routes[r].second;
                const int32_t xsrc = src == -1 ? -1 : int32_t(map_state_field(in.t, uint32_t(src)));
                const uint32_t abs = uint32_t(int64_t(in.pat) + dst);
                const Ins* tg = nullptr;
                for (const Ins& j : m.ins)
                    if (abs >= j.pat && abs < j.pat + j.psize) tg = &j;
                if (!tg) throw Error("PS3 bank: route destination outside the module data");
                const int32_t xdst = int32_t(tg->xat + map_state_field(tg->t, abs - tg->pat)) - int32_t(in.xat);
                put_be32(q + 4 + 8 * r, uint32_t(xsrc));
                put_be32(q + 8 + 8 * r, uint32_t(xdst));
            }
            put_be32(q + 4 + 8 * in.routes.size(), in.xsize);
        }
    }
    // resident part 128-aligned, then the sample bank as shipped
    while (x.size() % 128) x.push_back(0);
    const uint32_t xres = uint32_t(x.size());
    if (size_t(sfx) + sfxsize > d.size()) throw Error("PS3 bank: sample bank past the end");
    x.insert(x.end(), d.begin() + sfx, d.begin() + sfx + sfxsize);
    if (s32(funcfix)) throw Error("PS3 bank: function fixups");
    const uint32_t xff = uint32_t(x.size());
    x.resize(x.size() + 4, 0);
    const uint32_t xsf = uint32_t(x.size());
    x.resize(x.size() + 4 + 4 * fixups.size(), 0);
    put_be32(&x[xsf], uint32_t(nsf));
    for (size_t k = 0; k < fixups.size(); ++k) put_be32(&x[xsf + 4 + 4 * k], map_off(fixups[k]));
    const uint32_t xif = uint32_t(x.size());
    const int32_t nif = s32(iface);
    if (nif < 0) throw Error("PS3 bank: interface count");
    x.resize(x.size() + 4 + 12 * size_t(nif), 0);
    put_be32(&x[xif], uint32_t(nif));
    std::map<uint32_t, uint32_t> id_x;
    for (int32_t k = 0; k < nif; ++k) id_x[u32(iface + 4 + 12 * size_t(k) + 4)] = 0;
    for (auto& id : id_x) {
        size_t e = id.first + 4;
        while (e < d.size() && d[e]) ++e;
        if (e >= d.size()) throw Error("PS3 bank: interface name");
        id.second = uint32_t(x.size());
        x.insert(x.end(), d.begin() + id.first, d.begin() + e + 1);
        while (x.size() % 4) x.push_back(0);
    }
    for (int32_t k = 0; k < nif; ++k) {
        const size_t q = iface + 4 + 12 * size_t(k);
        uint8_t* xq = &x[xif + 4 + 12 * size_t(k)];
        put_be32(xq, map_off(u32(q)));
        put_be32(xq + 4, id_x.at(u32(q + 4)));
        memcpy(xq + 8, &d[q + 8], 4);
    }
    put_be32(&x[20], uint32_t(x.size()));    // totalsize
    put_be32(&x[24], xres);                  // residentsize
    put_be32(&x[28], uint32_t(kHdr));        // moduleoffset
    put_be32(&x[32], xres);                  // sfxbankoffset
    put_be32(&x[36], sfxsize);
    put_be32(&x[48], xff);
    put_be32(&x[52], xsf);
    put_be32(&x[56], xif);
    return x;
}

bool aems_match(const std::string&, const std::string&, const std::string& ext, const uint8_t* head, size_t len) {
    return ext == ".abk" && len >= 4 && memcmp(head, "ABKC", 4) == 0;
}

FileConvResult aems_convert(const FileConvInput& in) {
    std::vector<uint8_t> xbox;
    const std::vector<uint8_t>* src = in.data;
    if (src->size() > kPlatformOffset && (*src)[kPlatformOffset] == kPlatformPs3) {
        xbox = ps3_to_xbox(*src);
        src = &xbox;
    }
    const std::vector<uint8_t>& d = *src;
    if (d.size() > kPlatformOffset && d[kPlatformOffset] == kLittleEndianMarker)
        return fmt_pending("already little-endian (platform marker 0x48)");
    std::vector<uint8_t> out = flat_convert(d, walk_bank, "aems");
    out[kPlatformOffset] = kLittleEndianMarker;
    return fmt_converted(std::move(out), xbox.empty() ? "" : "PS3 bank: laid out the Xbox way");
}

std::string aems_verify(const FileConvInput& in, const FileConvResult& r) {
    std::vector<uint8_t> xbox;
    const std::vector<uint8_t>* src = in.data;
    if (src->size() > kPlatformOffset && (*src)[kPlatformOffset] == kPlatformPs3) {
        xbox = ps3_to_xbox(*src);
        src = &xbox;
    }
    if (r.out.size() != src->size()) return "size changed";
    if (r.out[kPlatformOffset] != kLittleEndianMarker) return "platform marker not set";
    std::vector<uint8_t> o = r.out;
    o[kPlatformOffset] = (*src)[kPlatformOffset];
    return flat_roundtrip(*src, o, walk_bank, "aems");
}

} // namespace

void register_fmt_aud_aems() {
    register_file_format({"aems", "AEMS module bank + S10A offset table (Xbox order, raw struct reads: swapped; platform 0x48)",
                          "saemsamb.cpp:28 SNDAEMS_addmodulebank, saems.cpp:186 GetSampleInfoFromBank, aemsdef.h",
                          aems_match, aems_convert, aems_verify});
}

} // namespace sk8
