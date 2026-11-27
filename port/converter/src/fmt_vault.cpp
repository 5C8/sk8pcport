// attribsys load-and-go vault: data/db/skater.vlt + its dependency skater.bin.
//
// Reader: packages/attribsys/1.1.0.0/attribsys/runtime/common/attribloadandgo.cpp
//   Vault::Vault (:366) walks the chunks {u32 type; u32 size} with raw casts, Vault::Initialize
//   (:504) applies the PtrN fixups (PtrRef {u32 fixupOffset; u16 type; u16 index; u64 offset})
//   and hands each ExpN export to its policy (attribdatabase.cpp:222/316/424) which uses the
//   records in place: DatabaseLoadData, ClassLoadData, CollectionLoadData (attribprivate.h:104-173),
//   Definition (attribsys.h:476), Array (attribhashmap.h:78), node values (attribhashmap.h:330).
// Game side: sk8/code/main/skater_attribsys.cpp:482 LoadAttributeSystemVault loads the vault and
//   each dependency (skater.bin) with FileLoader::SyncLoad and no byte swap anywhere: both files
//   must be little-endian on PC.
// skater.bin is a raw dependency block (no parsed chunks: its leading 'StrE' header is data no
//   code reads): strings, definition tables, collection layouts, arrays, values, and Attrib::Blob
//   payloads, which are Lua 5.1 binary chunks (little-endian already; lundump.c:233 swaps them on
//   the big-endian Xbox and is a no-op on PC). Pointer slots are listed in the vault's PtrN, so the
//   pair is converted by one walk over both files, typed from the export records down; attribute
//   values are typed by the vault's own type table (DatabaseLoadData names + sizes) and the field
//   layouts of the game structs below (headers quoted per entry). Every byte of both files must be
//   claimed by that walk (FlatSwap), every PtrN slot must be a described pointer field, and an
//   attribute type without a layout leaves both files pending.
#include "fmt_util.h"

#include "sk8conv/io.h"

#include <cmath>
#include <map>
#include <set>
#include <unordered_map>

namespace sk8 {

namespace {

// ------------------------------------------------------------------ Attrib::StringToKey

uint64_t hash64_key(const std::string& s) {
    if (s.empty()) return 0;
    const uint8_t* k = reinterpret_cast<const uint8_t*>(s.data());
    const uint32_t length = uint32_t(s.size());
    uint64_t a = 0xABCDEF0011223344ull, b = a, c = 0x9E3779B97F4A7C13ull;
    auto mix = [&]() {
        a -= b; a -= c; a ^= (c >> 43);
        b -= c; b -= a; b ^= (a << 9);
        c -= a; c -= b; c ^= (b >> 8);
        a -= b; a -= c; a ^= (c >> 38);
        b -= c; b -= a; b ^= (a << 23);
        c -= a; c -= b; c ^= (b >> 5);
        a -= b; a -= c; a ^= (c >> 35);
        b -= c; b -= a; b ^= (a << 49);
        c -= a; c -= b; c ^= (b >> 11);
        a -= b; a -= c; a ^= (c >> 12);
        b -= c; b -= a; b ^= (a << 18);
        c -= a; c -= b; c ^= (b >> 22);
    };
    uint32_t len = length, i = 0;
    auto le = [&](uint32_t o) { return le64(k + o); };
    while (len >= 24) {
        a += le(i);
        b += le(i + 8);
        c += le(i + 16);
        mix();
        i += 24;
        len -= 24;
    }
    c += length;
    for (uint32_t j = 0; j < len; ++j) {
        const uint64_t ch = k[i + j];
        if (j >= 16) c += ch << (8 * (j - 15));
        else if (j >= 8) b += ch << (8 * (j - 8));
        else a += ch << (8 * j);
    }
    mix();
    return c;
}

// ------------------------------------------------------------------ attribute type layouts
//
// Tokens (32-bit layout, natural alignment as the Xbox compiler laid it out; pad bytes are
// written as N_ and must be zero):
//   b u8   h u16   w u32/int/enum   f float   d u64   F double
//   s char* (PtrN slot or 0; the target C string is claimed)   n pointer that must be 0 in the file
//   L Attrib::Blob {u32 size; const void* data} (payload claimed as bytes; checked to be a Lua chunk)
//   {Type} nested type; a count prefix repeats a token.
struct TypeLayout {
    const char* name;
    const char* spec;
    const char* source;
};
const TypeLayout kLayouts[] = {
    {"EA::Reflection::Text", "s", "attribsys.h"},
    {"EA::Reflection::Double", "F", ""},
    {"EA::Reflection::Type", "d", ""},
    {"EA::Reflection::UInt16", "h", ""},
    {"EA::Reflection::UInt64", "d", ""},
    {"EA::Reflection::Bool", "b", ""},
    {"EA::Reflection::Char", "b", ""},
    {"EA::Reflection::Int32", "w", ""},
    {"EA::Reflection::Float", "f", ""},
    {"EA::Reflection::Int16", "h", ""},
    {"EA::Reflection::UInt32", "w", ""},
    {"EA::Reflection::UInt8", "b", ""},
    {"EA::Reflection::Int8", "b", ""},
    {"EA::Reflection::Int64", "d", ""},
    {"Attrib::Blob", "L", "attribsys.h Blob {mSize; mData}"},
    {"Attrib::RefSpec", "d d n 4_", "attribsys.h RefSpec {mClassKey; mCollectionKey; mCollectionPtr}"},
    {"Attrib::Key", "d", ""},
    {"Attrib::Types::FloatColour", "4f", "Lion maths/matrix.h"},
    {"Attrib::Types::Matrix", "16f", "Lion maths/matrix.h"},
    {"Attrib::Types::Quaternion", "4f", ""},
    {"Attrib::Types::Vector4", "4f", "Lion maths/matrix.h"},
    {"Attrib::Types::Vector3", "3f", "Lion maths/matrix.h"},
    {"Attrib::Types::Vector2", "2f", "Lion maths/matrix.h"},
    {"rw::math::Vector4", "4f", "rwmath vpu/vector4.h (__vector4)"},
    {"rw::math::Vector3", "3f w", "rwmath vpu/vector3.h (__vector4, w unused)"},
    {"rw::math::Vector2", "2f 2w", "rwmath vpu/vector2.h (__vector4, z w unused)"},
    {"AudBoard::GrainParams", "5f 12_", "grainplayer/audboard.h:53 (5 floats; the vault type is 32 bytes)"},
    {"Anim::tAnimBranchInfo", "w f", "anim/shared/animformats.h"},
    {"Anim::tAnimClipBlock", "3s", "sk8extern/anim/animclipblock.h"},
    {"Anim::tAnimTransitionInfo", "s 3f", "sk8extern/anim/animtransitioninfo.h"},
    {"Sk8::AI::ProfileTrickEntry", "w f", "sk8extern/challenge/profiletrickentry.h"},
    {"Sk8::Audio::ANSpeechRefSpec", "w 4_ {Attrib::RefSpec}", "audio/voicereflections.h"},
    {"Sk8::Audio::CMSpeechRefSpec", "w 4_ {Attrib::RefSpec}", "audio/voicereflections.h"},
    {"Sk8::Audio::LWSpeechRefSpec", "w 4_ {Attrib::RefSpec}", "audio/voicereflections.h"},
    {"Sk8::Audio::MCSpeechRefSpec", "w 4_ {Attrib::RefSpec}", "audio/voicereflections.h"},
    {"Sk8::Audio::DJSongInfo", "w 2f", "audio/music/musictasks.h"},
    {"Sk8::Audio::GarageBandSongInfo", "w 2f", "audio/music/musictasks.h"},
    {"Sk8::Audio::LocationSongInfo", "w 2f", "audio/music/musictasks.h"},
    {"Sk8::Audio::QuadSongInfo", "w 2f", "audio/music/musictasks.h"},
    {"Sk8::Audio::IPodSongInfo", "w 2f w", "audio/music/musictasks.h"},
    {"Sk8::Audio::LWSpeechMap", "5w", "audio/music/musictasks.h:944 (+ tLWSpeechMap :936)"},
    {"Sk8::Audio::MCSpeechMap", "5w", "audio/music/musictasks.h:1039 (+ tMCSpeechMap :1031)"},
    {"Sk8::Audio::LocationalTweaks", "6f 5w", "audio/music/musictasks.h"},
    {"Sk8::Audio::MusicTweaks", "4f", "audio/music/musictasks.h"},
    {"Sk8::Audio::Utils::SlopeParams", "4f", "audio/sndutils.h"},
    {"Sk8::Audio::tANSpeechTuning", "f b b 2_ w b 3_ f w f w f w", "audio/music/musictasks.h"},
    {"Sk8::Audio::tCMSpeechTuning", "f b b 2_ w b 3_ f w f w f w", "audio/music/musictasks.h"},
    {"Sk8::Audio::tLWSpeechTuning", "f b b 2_ w b 3_ f w f w w w", "audio/music/musictasks.h"},
    {"Sk8::Audio::tMCSpeechTuning", "f b b 2_ w b 3_ f w f w w w", "audio/music/musictasks.h"},
    {"Sk8::Audio::tMaterialInfo", "10w {Attrib::RefSpec}", "audio/materialinfo.h"},
    {"Sk8::AudioSurfaceMap", "10w", "command/commanddata.h (+ tAudioReflectedSurfaces musictasks.h:3386)"},
    {"Sk8::Challenge::tCameraPanInfo", "7f", "sk8extern/challenge/camerapaninfo.h"},
    {"Sk8::Challenge::tCompetitorInfo", "s w", "challenge/challengestatus.h"},
    {"Sk8::Challenge::tContextSpeechInfo", "w h 2_ w", "challenge/challengestatus.h"},
    {"Sk8::Challenge::tOwnSpotSpeechInfo", "w h 2_ w", "challenge/challengestatus.h"},
    {"Sk8::Challenge::tTrickSequenceInfo", "4s 5w", "challenge/challengestatus.h"},
    {"Sk8::Challenge::tFilmMeasurementObjective", "w w {Sk8::Challenge::tTrickSequenceInfo}", "challenge/challengestatus.h"},
    {"Sk8::Challenge::tFollowTheLeaderWarningInfo", "w w w h 2_ w w h 2_ w w", "challenge/challengestatus.h:1136-1160"},
    {"Sk8::Challenge::tGlobalSpawnCharacterInfo", "{Attrib::RefSpec} s w s 4_", "sk8extern/challenge/globalspawncharacterinfo.h"},
    {"Sk8::Challenge::tLocationID", "s", "challenge/challengestatus.h"},
    {"Sk8::Challenge::tModelInfo", "s", "challenge/challengestatus.h"},
    {"Sk8::Challenge::tRoundPaths", "50s w w", "challenge/challengestatus.h:1193"},
    {"Sk8::Challenge::tSpawnLivingWorldOnWaypointInfo", "{Attrib::RefSpec} s 4_ d w 4_", "sk8extern/challenge/globalspawncharacterinfo.h"},
    {"Sk8::Challenge::tSpectatorSpawnInfo", "s 4_ d f 4_ {Attrib::RefSpec}", "sk8extern/challenge/spectatorspawninfo.h"},
    {"Sk8::Challenge::tSpeechInfo", "w h 2_", "challenge/challengestatus.h"},
    {"Sk8::Challenge::tTrickTypeBonus", "s w", "challenge/challengestatus.h"},
    {"Sk8::Challenge::tTriggerVolumeInstanceID", "s 4_ d", "challenge/challengestatus.h"},
    {"Sk8::Challenge::tUnlockableInstanceID", "s 4_ d", "challenge/challengestatus.h"},
    {"Sk8::Challenge::tWaypointInstanceID", "s 4_ d", "challenge/challengestatus.h:1226"},
    {"Sk8::Challenge::tVisualEditorData", "b 3_ s s 4_ d w 4_", "challenge/challengestatus.h"},
    {"Sk8::FEMessageToSoundTrigger", "2w", "command/commanddata.h"},
    {"Sk8::Input::tRumbleInfo", "3f", "sk8extern/input/rumbleinfo.h"},
    {"Sk8::LivingWorld::tLWCensusEntry", "{Attrib::RefSpec} w 4_", "livingworld/livingworldreflecttypes.h"},
    {"Sk8::LivingWorld::tLWGroupEntry", "{Attrib::RefSpec} f 4_", "livingworld/livingworldreflecttypes.h"},
    {"Sk8::LivingWorld::tLocomotionSpeedIntentMapping", "f s 5s", "livingworld/datatypes.h:373"},
    {"Sk8::LivingWorld::tPedestrianBoneAdjustMap", "w f", "livingworld/datatypes.h:386"},
    {"Sk8::LivingWorld::tRecoveryCollisionIntervals", "2f", "livingworld/datatypes.h"},
    {"Sk8::Physics::DeckForceTuning", "4f f b b 2_ s 4_", "physics/physdata.h"},
    {"Sk8::Physics::PhysicsControllerData", "4f", "physics/physdata.h"},
    {"Sk8::Physics::SkeletonBoneData", "2f b b 2_ w f w", "physics/skeleton/physicsskeletonbonedata.h"},
    {"Sk8::Physics::SkeletonDriveData", "4f b 3_ f", "physics/skeleton/physicsskeletonbonedata.h"},
    {"Sk8::Physics::SkeletonJointData", "b 3_ 4f", "physics/skeleton/physicsskeletonbonedata.h:74"},
    {"Sk8::PointGraphData4", "8f", "util/pointgraph.h"},
    {"Sk8::PointGraphData8", "16f", "util/pointgraph.h"},
    {"Sk8::PointGraphData16", "32f", "util/pointgraph.h"},
    {"Sk8::PointNegGraphData4", "12f", "util/pointgraph.h"},
    {"Sk8::PointNegGraphData8", "20f", "util/pointgraph.h"},
    {"Sk8::PointNegGraphData16", "36f", "util/pointgraph.h"},
    {"Sk8::Render::cDirectionalLightData", "16f 15f w b 15_", "render/renderreflecttypes.h"},
    {"Sk8::Render::cSimpleLightData", "w 3f 4f b 15_", "render/renderreflecttypes.h"},
    {"Sk8::Render::tTechniqueData", "{Attrib::RefSpec} {Attrib::RefSpec} s 4_", "render/renderreflecttypes.h"},
    {"Sk8::Render::tVTShaderData", "24f", "render/RenderView.h"},
    {"Sk8::Render::tViewportData", "4f", "render/RenderView.h"},
    {"Sk8::Score::TrickMetricPoints", "7f", "score/trickpattern.h"},
    {"Sk8::Score::TrickMetricTypes", "7w", "score/trickpattern.h"},
    {"tLuaScript", "s", "sk8generated challenge_messagehandlers.h"},
};

// 4-byte enums: Sk8 naming (last part e<Upper>..., E<Upper>... in Score, SPCH*Type*, ePart_*) and
// MORPH_ZONES (be/be_online.h:54); every one used by the shipped vault was checked to be an enum.
bool is_enum_name(const std::string& n) {
    const size_t c = n.rfind("::");
    const std::string last = c == std::string::npos ? n : n.substr(c + 2);
    if (last.size() >= 2 && last[0] == 'e' && last[1] >= 'A' && last[1] <= 'Z') return true;
    if (n.compare(0, 12, "Sk8::Score::") == 0 && last.size() >= 2 && last[0] == 'E' && last[1] >= 'A' && last[1] <= 'Z') return true;
    if (last.compare(0, 4, "SPCH") == 0 || last.compare(0, 6, "ePart_") == 0) return true;
    return last == "MORPH_ZONES";
}

// ------------------------------------------------------------------ the walk

const uint32_t kVers = 0x56657273, kDepN = 0x4465704E, kStrN = 0x5374724E, kDatN = 0x4461744E, kPtrN = 0x5074724E,
               kExpN = 0x4578704E, kStrE = 0x53747245;

struct Loc {
    int f = -1;          // 0 vault, 1 bin
    uint32_t off = 0;
    bool ok() const { return f >= 0; }
};

struct Stats {
    uint64_t pointers = 0, strings = 0, floats = 0, values = 0, arrays = 0, blobs = 0, collections = 0, classes = 0;
    uint64_t nonfinite = 0, bad_strings = 0;
};

class Walk {
public:
    Walk(const std::vector<uint8_t>& vlt, const std::vector<uint8_t>& bin, Endian from)
        : v_(vlt, from), b_(bin, from) {}
    FlatSwap& file(int f) { return f ? b_ : v_; }
    Stats st;

    void run();

private:
    struct Type {
        std::string name;
        uint32_t size = 0;
        std::vector<std::pair<char, uint32_t>> toks;   // (code, count); code '{' = nested, count = index
        bool known = false;
    };

    void chunks();
    Loc ptr_at(int f, uint32_t slot, bool* fixed = nullptr);
    void claim_ptr(int f, uint32_t slot) {
        file(f).sw(slot, 4);
        claimed_ptrs_.insert(key(f, slot));
    }
    void cstring(Loc at);
    void value(int type, int f, uint32_t off, uint32_t avail);
    void array(int type, Loc at, uint32_t limit);
    int type_of_key(uint64_t k);
    int type_by_name(const std::string& n);
    void compile(Type& t);
    static uint64_t key(int f, uint32_t off) { return (uint64_t(f) << 32) | off; }

    FlatSwap v_, b_;
    std::unordered_map<uint64_t, Loc> fix_;      // (file, slot) -> target (f = -2: kPtrNull)
    std::set<uint64_t> claimed_ptrs_;
    // blocks reached through pointers, walked once (FlatSwap::sw swaps again on a re-claim)
    std::unordered_map<uint64_t, int> seen_;
    bool first_visit(Loc at, int what) {
        auto r = seen_.emplace(key(at.f, at.off), what);
        if (!r.second && r.first->second != what)
            throw Error(strf("block at %d:0x%X reached as two different things", at.f, at.off));
        return r.second;
    }
    std::vector<Type> types_;
    std::unordered_map<uint64_t, int> by_key_;
    uint32_t datn_ = 0, datn_end_ = 0, expn_ = 0, ptrn_ = 0, depn_ = 0;
};

void Walk::chunks() {
    FlatSwap& v = v_;
    uint32_t o = 0;
    while (o < v.size()) {
        const uint32_t type = v.u32(o), size = v.u32(o + 4);
        if (size < 8 || size > v.size() - o) throw Error(strf("vault chunk at 0x%X: bad size %u", o, size));
        v.sw(o, 4, 2);
        switch (type) {
        case kVers: v.sw(o + 8, 8); break;
        case kDepN: depn_ = o; break;
        case kStrN: break;              // no reader; its 8 bytes are zero in the shipped vault
        case kDatN: datn_ = o + 8; datn_end_ = o + size; break;
        case kExpN: expn_ = o; break;
        case kPtrN: ptrn_ = o; break;
        default: throw Error(strf("vault chunk at 0x%X: unknown type %08X", o, type));
        }
        o += size;
    }
    if (!depn_ || !expn_ || !ptrn_ || !datn_) throw Error("vault lacks DepN / ExpN / PtrN / DatN");
    // DepN: u64 count, u64 ids[count], u32 nameOffsets[count], names
    {
        const uint32_t n = uint32_t(v.u64(depn_ + 8)), end = depn_ + v.u32(depn_ + 4);
        if (n == 0 || n > 64) throw Error(strf("DepN count %u", n));
        v.sw(depn_ + 8, 8);
        v.sw(depn_ + 16, 8, n);
        const uint32_t offs = depn_ + 16 + 8 * n, names = offs + 4 * n;
        v.sw(offs, 4, n);
        for (uint32_t i = 0; i < n; ++i) cstring({0, names + v.u32(offs + 4 * i)});
        if (names > end) throw Error("DepN overruns its chunk");
        // dependency 1 must be the bin (the walk knows only these two blocks)
        if (n != 2) throw Error(strf("vault has %u dependencies (only the vault + one data block is supported)", n));
    }
    // PtrN: PtrRef records up to one of another type (that one is read too)
    {
        const uint32_t end = ptrn_ + v.u32(ptrn_ + 4);
        int target = -1;
        for (uint32_t p = ptrn_ + 8;; p += 16) {
            if (p + 16 > end) throw Error("PtrN has no terminator");
            const uint32_t slot = v.u32(p);
            const uint16_t t = v.u16(p + 4), idx = v.u16(p + 6);
            const uint64_t off = v.u64(p + 8);
            v.sw(p, 4);
            v.sw(p + 4, 2, 2);
            v.sw(p + 8, 8);
            if (t < 1 || t > 4) break;
            if (t == 2) {
                if (idx > 1) throw Error("PtrN SetTarget to an unknown dependency");
                target = idx;
                continue;
            }
            if (target < 0) throw Error("PtrN fixup before any SetTarget");
            if (t == 4) throw Error("PtrN export reference (kPtrExport) not supported");
            if (slot + 4 > file(target).size()) throw Error(strf("PtrN slot 0x%X outside dependency %d", slot, target));
            Loc to;
            if (t == 1) to.f = -2;
            else {
                if (idx > 1 || off > file(idx).size()) throw Error(strf("PtrN offset 0x%llX outside dependency %u", (unsigned long long)off, idx));
                to.f = idx;
                to.off = uint32_t(off);
            }
            if (!fix_.emplace(key(target, slot), to).second) throw Error(strf("PtrN slot 0x%X fixed twice", slot));
        }
    }
    // bin: its first 8 bytes are a 'StrE' header that nothing reads (raw block)
    if (b_.size() < 8 || b_.u32(0) != kStrE || b_.u32(4) > b_.size()) throw Error("dependency does not start with a StrE header");
    b_.sw(0, 4, 2);
}

Loc Walk::ptr_at(int f, uint32_t slot, bool* fixed) {
    auto it = fix_.find(key(f, slot));
    if (fixed) *fixed = it != fix_.end();
    claim_ptr(f, slot);
    ++st.pointers;
    if (it == fix_.end()) {
        if (file(f).u32(slot) != 0) throw Error(strf("pointer slot %d:0x%X holds 0x%X without a fixup", f, slot, file(f).u32(slot)));
        return Loc();
    }
    if (it->second.f < 0) return Loc();
    return it->second;
}

void Walk::cstring(Loc at) {
    FlatSwap& s = file(at.f);
    uint32_t e = at.off;
    while (true) {
        if (e >= s.size()) throw Error(strf("string at %d:0x%X not terminated", at.f, at.off));
        const uint8_t c = s.u8(e);
        if (!c) break;
        if (c < 0x20 && c != '\t' && c != '\n' && c != '\r') ++st.bad_strings;
        ++e;
    }
    s.bytes(at.off, e + 1 - at.off);
    ++st.strings;
}

int Walk::type_of_key(uint64_t k) {
    auto it = by_key_.find(k);
    if (it == by_key_.end()) throw Error(strf("attribute type key %016llX not in the vault's type table", (unsigned long long)k));
    return it->second;
}

int Walk::type_by_name(const std::string& n) {
    for (size_t i = 0; i < types_.size(); ++i)
        if (types_[i].name == n) return int(i);
    throw Error("nested type " + n + " not in the vault's type table");
}

void Walk::compile(Type& t) {
    const char* spec = nullptr;
    for (const TypeLayout& l : kLayouts)
        if (t.name == l.name) spec = l.spec;
    if (!spec && t.size == 4 && is_enum_name(t.name)) spec = "w";
    if (!spec) return;
    uint32_t size = 0;
    const char* p = spec;
    while (*p) {
        if (*p == ' ') {
            ++p;
            continue;
        }
        uint32_t n = 0;
        bool has_n = false;
        while (*p >= '0' && *p <= '9') {
            n = n * 10 + uint32_t(*p++ - '0');
            has_n = true;
        }
        if (!has_n) n = 1;
        if (*p == '{') {
            const char* e = strchr(p, '}');
            const int sub = type_by_name(std::string(p + 1, e));
            if (!types_[sub].known) compile(types_[sub]);
            if (!types_[sub].known) return;
            for (uint32_t i = 0; i < n; ++i) t.toks.push_back({'{', uint32_t(sub)});
            size += n * types_[sub].size;
            p = e + 1;
            continue;
        }
        const char c = *p++;
        uint32_t w = 0;
        switch (c) {
        case 'b': w = 1; break;
        case 'h': w = 2; break;
        case 'w': case 'f': case 's': case 'n': w = 4; break;
        case 'd': case 'F': case 'L': w = 8; break;
        case '_': w = 1; break;
        default: throw Error(strf("bad layout token '%c' for %s", c, t.name.c_str()));
        }
        t.toks.push_back({c, n});
        size += w * n;
    }
    if (size != t.size) throw Error(strf("layout of %s covers %u bytes, the vault says %u", t.name.c_str(), size, t.size));
    t.known = true;
}

void Walk::value(int type, int f, uint32_t off, uint32_t avail) {
    Type& t = types_[size_t(type)];
    if (!t.known) throw Error("no field layout for attribute type " + t.name);
    if (t.size > avail) throw Error(strf("value of %s (%u bytes) does not fit (%u)", t.name.c_str(), t.size, avail));
    FlatSwap& s = file(f);
    s.need(off, t.size);
    ++st.values;
    uint32_t o = off;
    for (const auto& tk : t.toks) {
        const uint32_t n = tk.second;
        switch (tk.first) {
        case 'b': s.sw(o, 1, n); o += n; break;
        case 'h': s.sw(o, 2, n); o += 2 * n; break;
        case 'w': s.sw(o, 4, n); o += 4 * n; break;
        case 'd': case 'F': s.sw(o, 8, n); o += 8 * n; break;
        case 'f':
            for (uint32_t i = 0; i < n; ++i, o += 4) {
                ++st.floats;
                if (!std::isfinite(s.f32(o))) ++st.nonfinite;
                s.sw(o, 4);
            }
            break;
        case '_': o += n; break;          // padding: left unclaimed, must be zero
        case 's':
            for (uint32_t i = 0; i < n; ++i, o += 4) {
                Loc to = ptr_at(f, o);
                if (to.ok()) cstring(to);
            }
            break;
        case 'n':
            for (uint32_t i = 0; i < n; ++i, o += 4) {
                bool fixed = false;
                Loc to = ptr_at(f, o, &fixed);
                if (fixed && to.ok()) throw Error(strf("%s: run-time pointer at %d:0x%X has a fixup", t.name.c_str(), f, o));
            }
            break;
        case 'L':
            for (uint32_t i = 0; i < n; ++i, o += 8) {
                const uint32_t size = s.u32(o);
                s.sw(o, 4);
                Loc to = ptr_at(f, o + 4);
                if (!to.ok()) {
                    if (size) throw Error("blob with a size and no data");
                    continue;
                }
                FlatSwap& d = file(to.f);
                d.need(to.off, size);
                // Lua 5.1 binary chunk: byte stream whose own header gives its byte order
                // (lundump.c:233 swaps when it differs from the host): claimed as bytes
                if (size < 12 || memcmp(d.src() + to.off, "\x1bLuaQ", 5) != 0)
                    throw Error(strf("blob at %d:0x%X is not a Lua 5.1 chunk", to.f, to.off));
                d.bytes(to.off, size);
                ++st.blobs;
            }
            break;
        case '{':
            value(int(n), f, o, types_[n].size);
            o += types_[n].size;
            break;
        }
    }
}

void Walk::array(int type, Loc at, uint32_t limit) {
    FlatSwap& s = file(at.f);
    const uint16_t alloc = s.u16(at.off), count = s.u16(at.off + 2), size = s.u16(at.off + 4), enc = s.u16(at.off + 6);
    s.sw(at.off, 2, 4);
    ++st.arrays;
    const Type& t = types_[size_t(type)];
    if (count > alloc) throw Error(strf("array at %d:0x%X: count %u > alloc %u", at.f, at.off, count, alloc));
    if (size != 0 && size != t.size) throw Error(strf("array at %d:0x%X: element size %u, type %s is %u", at.f, at.off, size, t.name.c_str(), t.size));
    const uint32_t pad = (enc >> 12) & 8;
    const uint32_t base = at.off + 8 + pad;
    const uint32_t esize = size ? size : 4;
    if (limit && 8 + pad + uint64_t(alloc) * esize > limit) throw Error(strf("array at %d:0x%X overruns its field", at.f, at.off));
    for (uint32_t i = 0; i < alloc; ++i) {
        if (size) value(type, at.f, base + i * esize, esize);
        else {
            Loc to = ptr_at(at.f, base + 4 * i);
            if (to.ok() && first_visit(to, type)) value(type, to.f, to.off, uint32_t(file(to.f).size() - to.off));
        }
    }
}

void Walk::run() {
    chunks();
    FlatSwap& v = v_;
    // export table
    const uint32_t nexp = uint32_t(v.u64(expn_ + 8));
    if (16 + 24ull * nexp > v.u32(expn_ + 4)) throw Error("ExpN overruns its chunk");
    v.sw(expn_ + 8, 8);
    struct Exp {
        uint64_t id, type;
        uint32_t bytes, off;
    };
    std::vector<Exp> ex(nexp);
    for (uint32_t i = 0; i < nexp; ++i) {
        const uint32_t e = expn_ + 16 + 24 * i;
        ex[i] = {v.u64(e), v.u64(e + 8), v.u32(e + 16), v.u32(e + 20)};
        v.sw(e, 8, 2);
        v.sw(e + 16, 4, 2);
        if (ex[i].off < datn_ || uint64_t(ex[i].off) + ex[i].bytes > datn_end_) throw Error("export data outside DatN");
    }
    const uint64_t kDb = hash64_key("Attrib::DatabaseLoadData"), kClass = hash64_key("Attrib::ClassLoadData"),
                   kColl = hash64_key("Attrib::CollectionLoadData");
    // database record: type names and sizes
    int ndb = 0;
    for (const Exp& e : ex) {
        if (e.type != kDb) continue;
        if (ndb++) throw Error("more than one database record");
        const uint32_t nt = v.u32(e.off + 8);
        if (16 + 4ull * nt > e.bytes || nt > 4096) throw Error("database record: bad type count");
        v.sw(e.off, 4, 3);
        Loc names = ptr_at(0, e.off + 12);
        if (!names.ok()) throw Error("database record without type names");
        types_.resize(nt);
        uint32_t p = names.off;
        for (uint32_t i = 0; i < nt; ++i) {
            FlatSwap& s = file(names.f);
            const uint32_t start = p;
            while (s.u8(p)) ++p;
            types_[i].name.assign(reinterpret_cast<const char*>(s.src() + start), p - start);
            cstring({names.f, start});
            ++p;
            types_[i].size = v.u32(e.off + 16 + 4 * i);
            by_key_[hash64_key(types_[i].name)] = int(i);
        }
        v.sw(e.off + 16, 4, nt);
    }
    if (ndb != 1) throw Error("no database record");
    for (Type& t : types_)
        if (!t.known) compile(t);
    // classes
    struct Def {
        uint64_t key, type;
        uint16_t off, size, max;
        uint8_t flags, align;
    };
    struct Cls {
        std::vector<Def> defs;
        uint32_t layout_size = 0;
    };
    std::map<uint64_t, Cls> classes;
    for (const Exp& e : ex) {
        if (e.type != kClass) continue;
        if (e.bytes != 40) throw Error("class record size");
        const uint32_t o = e.off;
        Cls c;
        const uint64_t ck = v.u64(o);
        const uint32_t nd = v.u32(o + 12), static_size = v.u32(o + 20);
        c.layout_size = v.u32(o + 28);
        v.sw(o, 8);
        v.sw(o + 8, 4, 2);
        v.sw(o + 20, 4);
        v.sw(o + 28, 4);
        v.sw(o + 32, 2, 2);
        Loc defs = ptr_at(0, o + 16);
        Loc stat = ptr_at(0, o + 24);
        if (stat.ok() || static_size) throw Error("class with static data (no layout known for it)");
        if (nd && !defs.ok()) throw Error("class without its definitions");
        const bool walk_defs = nd && first_visit(defs, 0x20000 + int(nd));
        for (uint32_t i = 0; i < nd; ++i) {
            FlatSwap& s = file(defs.f);
            const uint32_t d = defs.off + 24 * i;
            Def df{s.u64(d), s.u64(d + 8), s.u16(d + 16), s.u16(d + 18), s.u16(d + 20), s.u8(d + 22), s.u8(d + 23)};
            if (walk_defs) {
                s.sw(d, 8, 2);
                s.sw(d + 16, 2, 3);
                s.sw(d + 22, 1, 2);
            }
            if (df.flags & 16) throw Error("static definition (no layout known for static data)");
            if ((df.flags & 2) && uint32_t(df.off) + df.size > c.layout_size) throw Error("laid-out definition outside the class layout");
            type_of_key(df.type);
            c.defs.push_back(df);
        }
        if (!classes.emplace(ck, std::move(c)).second) throw Error("class defined twice");
        ++st.classes;
    }
    // collections
    for (const Exp& e : ex) {
        if (e.type == kDb || e.type == kClass) continue;
        if (e.type != kColl) throw Error(strf("export of unknown type %016llX", (unsigned long long)e.type));
        const uint32_t o = e.off;
        const uint64_t ck = v.u64(o + 8);
        const uint32_t ne = v.u32(o + 32);
        const uint16_t tl = v.u16(o + 38);
        if (48ull + 8ull * tl + 16ull * ne != e.bytes) throw Error("collection record size");
        v.sw(o, 8, 3);
        v.sw(o + 24, 4, 3);
        v.sw(o + 36, 2, 2);
        Loc layout = ptr_at(0, o + 40);
        auto cit = classes.find(ck);
        if (cit == classes.end()) throw Error("collection of a class the vault does not define");
        const Cls& c = cit->second;
        std::vector<int> tys(tl);
        for (uint32_t i = 0; i < tl; ++i) {
            const uint64_t k = v.u64(o + 48 + 8 * i);
            tys[i] = k ? type_of_key(k) : -1;
        }
        v.sw(o + 48, 8, tl);
        const uint32_t eo = o + 48 + 8 * tl;
        for (uint32_t i = 0; i < ne; ++i) {
            const uint32_t en = eo + 16 * i;
            const uint16_t ti = v.u16(en + 12);
            const uint8_t nf = v.u8(en + 14);
            v.sw(en, 8);
            v.sw(en + 12, 2);
            v.sw(en + 14, 1, 2);
            if (ti >= tl || tys[ti] < 0) throw Error("collection entry type index out of range");
            const int ty = tys[ti];
            if (nf & ~(64 | 2 | 1)) throw Error(strf("collection entry node flags %02X not supported", nf));
            if (nf & 64) {
                if (nf & 2) throw Error("by-value array");
                // the value lives in the node's 32-bit slot, from its first byte (GetPointer: &mValue)
                value(ty, 0, en + 8, 4);
                continue;
            }
            Loc to = ptr_at(0, en + 8);
            if (!to.ok()) continue;
            if (!first_visit(to, (nf & 2) ? 0x10000 + ty : ty)) continue;
            if (nf & 2) array(ty, to, 0);
            else value(ty, to.f, to.off, uint32_t(file(to.f).size() - to.off));
        }
        if (layout.ok()) {
            file(layout.f).need(layout.off, c.layout_size);
            for (const Def& d : c.defs) {
                if (!(d.flags & 2)) continue;
                const int ty = type_of_key(d.type);
                if (d.flags & 1) {
                    // Definition::mSize is the element size; the field holds the Array header and
                    // mMaxCount elements
                    FlatSwap& lf = file(layout.f);
                    if (lf.u16(layout.off + d.off) != d.max) throw Error("laid-out array: alloc differs from the definition's max count");
                    array(ty, {layout.f, uint32_t(layout.off + d.off)}, c.layout_size - d.off);
                }
                else value(ty, layout.f, layout.off + d.off, d.size);
            }
        }
        ++st.collections;
    }
    // every fixup slot must be a described pointer field
    for (const auto& kv : fix_)
        if (!claimed_ptrs_.count(kv.first))
            throw Error(strf("PtrN slot %d:0x%X is not a pointer field of any described record", int(kv.first >> 32), uint32_t(kv.first)));
}

// ------------------------------------------------------------------ format glue

std::string sibling_name(const std::string& rel, const std::string& base) {
    const size_t s = rel.find_last_of("/\\");
    if (s == std::string::npos) return base;
    return rel.substr(0, s + 1) + base;
}

std::string dep_name(const std::vector<uint8_t>& vlt) {
    // DepN name 1 (the vault's own name is 0)
    Bytes b(vlt.data(), vlt.size(), kBig);
    uint32_t o = 0;
    while (o + 8 <= vlt.size()) {
        const uint32_t t = b.u32(o), sz = b.u32(o + 4);
        if (sz < 8) break;
        if (t == kDepN) {
            const uint32_t n = uint32_t(b.u64(o + 8));
            if (n < 2 || n > 64) break;
            const uint32_t names = o + 16 + 12 * n, off = b.u32(o + 16 + 8 * n + 4);
            const uint8_t* p = b.at(names + off, 1);
            return std::string(reinterpret_cast<const char*>(p), strnlen(reinterpret_cast<const char*>(p), vlt.size() - names - off));
        }
        o += sz;
    }
    return "";
}

bool is_vault(const uint8_t* h, size_t n) { return n >= 16 && be32(h) == kVers && be32(h + 4) == 16; }
bool is_vault_bin(const uint8_t* h, size_t n) { return n >= 8 && be32(h) == kStrE; }

bool match_vault(const std::string&, const std::string&, const std::string& ext, const uint8_t* h, size_t n) {
    return (ext == ".vlt" && is_vault(h, n)) || (ext == ".bin" && is_vault_bin(h, n));
}

// Both halves of a pair: vlt + bin -> converted outputs (from big-endian).
struct Pair {
    std::vector<uint8_t> vlt, bin;
    bool this_is_vault = true;
};

bool load_pair(const FileConvInput& in, Pair* p, std::string* why) {
    const std::vector<uint8_t>& d = *in.data;
    p->this_is_vault = is_vault(d.data(), d.size());
    if (p->this_is_vault) {
        p->vlt = d;
        const std::string dep = dep_name(d);
        if (dep.empty()) {
            *why = "vault without a dependency name";
            return false;
        }
        if (!in.sibling || !in.sibling(sibling_name(in.rel, dep), &p->bin)) {
            *why = "dependency " + dep + " not found next to the vault";
            return false;
        }
    } else {
        p->bin = d;
        // the vault that names this block: <name>.vlt next to it
        const std::string base = in.rel.substr(in.rel.find_last_of("/\\") == std::string::npos ? 0 : in.rel.find_last_of("/\\") + 1);
        const std::string vname = replace_ext(base, ".vlt");
        if (!in.sibling || !in.sibling(sibling_name(in.rel, vname), &p->vlt) || !is_vault(p->vlt.data(), p->vlt.size())) {
            *why = "no vault " + vname + " next to this data block";
            return false;
        }
        if (lower(dep_name(p->vlt)) != lower(base)) {
            *why = vname + " does not name this block as its dependency";
            return false;
        }
    }
    return true;
}

FileConvResult convert_vault(const FileConvInput& in) {
    Pair p;
    std::string why;
    if (!load_pair(in, &p, &why)) return fmt_pending(why);
    Walk w(p.vlt, p.bin, kBig);
    try {
        w.run();
        w.file(0).finish("vault");
        w.file(1).finish("vault data block");
    } catch (const std::exception& e) {
        return fmt_pending(std::string("vault walk: ") + e.what());
    }
    std::string note = strf("%llu collections, %llu classes, %llu values, %llu pointers, %llu strings, %llu Lua chunks",
                            (unsigned long long)w.st.collections, (unsigned long long)w.st.classes, (unsigned long long)w.st.values,
                            (unsigned long long)w.st.pointers, (unsigned long long)w.st.strings, (unsigned long long)w.st.blobs);
    return fmt_converted(std::move(w.file(p.this_is_vault ? 0 : 1).out), note);
}

std::string verify_vault(const FileConvInput& in, const FileConvResult& r) {
    Pair p;
    std::string why;
    if (!load_pair(in, &p, &why)) return why;
    Walk w(p.vlt, p.bin, kBig);
    w.run();
    w.file(0).finish("vault");
    w.file(1).finish("vault data block");
    const Stats a = w.st;
    if ((p.this_is_vault ? w.file(0).out : w.file(1).out) != r.out) return "conversion is not deterministic";
    if (a.nonfinite) return strf("%llu non-finite float fields", (unsigned long long)a.nonfinite);
    if (a.bad_strings) return strf("%llu control characters in strings", (unsigned long long)a.bad_strings);
    if (!a.collections || !a.classes) return "no collections / classes";
    // round trip: the same walk over the little-endian pair gives both inputs back, same counts
    Walk back(w.file(0).out, w.file(1).out, kLittle);
    back.run();
    back.file(0).finish("vault (LE)");
    back.file(1).finish("vault data block (LE)");
    if (back.file(0).out != p.vlt) return "vault round trip differs";
    if (back.file(1).out != p.bin) return "data block round trip differs";
    if (back.st.values != a.values || back.st.pointers != a.pointers || back.st.strings != a.strings) return "LE walk differs";
    return "";
}

} // namespace

void register_fmt_vault() {
    FileFormat f;
    f.name = "vault";
    f.reason = "attribsys vault / data block (typed walk of both files, PtrN slots, attribute type layouts)";
    f.source = "attribsys attribloadandgo.cpp:366,504; attribprivate.h:104-173; skater_attribsys.cpp:482 (no swap); vault-1";
    f.match = match_vault;
    f.convert = convert_vault;
    f.verify = verify_vault;
    register_file_format(f);
}

} // namespace sk8
