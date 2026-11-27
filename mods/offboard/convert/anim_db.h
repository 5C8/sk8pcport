// mods/offboard/convert/anim_db.h - the parts of SkateToolkit's skate_toolkit/formats/abin.py that
// mods/offboard/tools/data/anim_convert.py uses, ported value for value: the Andale database reader (Database:
// records, hierarchy, clips / poses in the loader's map order, record lookup by name), FastString36 names, and the
// frame decoders (VBR = the reference codec, SkateNisViewer abin_dump; RD; Skate 1 parts) with the toolkit's exact
// float32 / float64 arithmetic. Reads either byte order (Skate 3 Xbox files are big-endian, the player's converted
// Skate 1 PC files little-endian: Skate1PC's fmt_abin swaps every field in place, so the values are the same).
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace offboard_conv {
namespace anim {

enum : uint32_t {
    HT_DBINFO = 1, HT_CLIP = 2, HT_POSE = 3, HT_HIER = 4, HT_PHYS = 5,
    HT_BLENDSPACE = 6, HT_PHASEBLEND = 7, HT_SWITCH = 8, HT_SELECTION = 11,
};

// ---- FastString36 (Util::encode6, seed 79235168, "0-9A-Z_")
bool name_words(const std::string& name, uint32_t out[6]);   // false: a character outside 0-9 A-Z a-z _
std::string decode_name(const uint32_t w[6]);                // "?" when a word does not decode

// SQT (s3, q4, t3) as float64, frame-major: v[(f * bones + b) * 10 + c]
struct Frames {
    int nf = 0, nb = 0;
    std::vector<double> v;
    void init(int frames, int bones);         // identity (s 1, q 0001, t 0)
    double* at(int f, int b) { return &v[(size_t(f) * nb + b) * 10]; }
    const double* at(int f, int b) const { return &v[(size_t(f) * nb + b) * 10]; }
};

struct Rec {
    size_t offset = 0, size = 0, data = 0;
    uint32_t type = 0, codec = 0, guid = 0;
    uint32_t words[6] = {};
    std::string name;
};

struct DbPart {
    size_t offset = 0;
    uint32_t header = 0;
    int part_index = 0, bones = 0;
    bool sk81 = false;
};

struct DbClip {
    const Rec* rec = nullptr;
    std::string codec;                        // "VBR", "RD", "SK81"
    float fps = 0;
    int num_frames = 0;
    uint32_t attributes = 0, blend_parts = 0, bitfield = 0;
    std::vector<DbPart> parts;
};

struct HierPart {
    std::string name;
    int first = 0, cnt = 0;
};

class Db {
public:
    // Throws std::runtime_error when there is no hierarchy.
    Db(std::vector<uint8_t> bytes, bool big_endian);
    std::vector<uint8_t> data;
    bool be = true;
    std::vector<Rec> records;
    int num_bones = 0;
    std::vector<int> parents;
    std::vector<HierPart> parts;
    std::vector<DbClip> clips;                // map order (last record of a name, sorted as the toolkit sorts)
    std::vector<DbClip> poses;

    uint32_t u32(size_t o) const;
    uint16_t u16(size_t o) const;
    int16_t i16(size_t o) const { return int16_t(u16(o)); }
    float f32(size_t o) const;
    const Rec* record(const std::string& name) const;   // last record of the name, nullptr if none
    int clip_index(const std::string& name) const;       // -1 if none
    int pose_index(const std::string& name) const;       // first pose of the name in map order, -1 if none

    Frames pose(int index) const;             // (1, bones) Database.pose
    Frames clip_frames(int index) const;      // (frames, bones) Database.clip_frames (VBR / SK81 / RD)

private:
    std::map<std::vector<uint32_t>, size_t> by_key_;
    std::map<std::string, int> clip_ix_;
    DbClip make_clip(const Rec& r, bool pose) const;
    Frames eval_parts(const std::vector<DbPart>& parts, int nf, const std::string& codec) const;
};

// VBR AnimationPart (big-endian Skate 3 data) -> (frames, part bones) float32 as abin.vbr_decode_part
struct VbrOut {
    int nf = 0, nb = 0;
    std::vector<float> v;                     // (f * nb + b) * 10 + c
};
VbrOut vbr_decode_part(const Db& db, size_t off);

} // namespace anim
} // namespace offboard_conv
