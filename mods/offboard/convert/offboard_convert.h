// mods/offboard/convert/offboard_convert.h - the OffBoard mod's data step (sk8convert --skate3, mod_data.h): builds
// data\mods\offboard\ from the player's Skate 3 copy and converted Skate 1 data. C++ port of the Python tools in
// mods/offboard/tools (build_overlay.py and tools/data/*.py), which stay the reference: the step's output must equal
// theirs byte for byte from the same input.
//
// The step runs its parts in order; each part is one converter and registers itself with OFFBOARD_CONVERT_PART:
//   10 anim    SkaterOffBoardDB.abin + the two    (tools/data/anim_convert.py)        -> state.clip_names
//              SkaterOffBoard<Side>Hand.abin
//   20 vault   offboard.vlt / offboard.bin        (vault_offboard.py + vault_separate.py)
//   30 graph   the merged graphs + camera Lua     (graph_convert.py --mod, graph_camera_shots.py)
//   40 audio   offboard.big                       (audio_offboard.py)
// A part puts its PC-format files into state.files under their game paths (kOverlayFiles).
#pragma once
#include "sk8mods/convert/mod_data.h"

#include <map>
#include <string>
#include <vector>

namespace offboard_conv {

using Ctx = sk8mods_conv::ModDataContext;

struct State {
    std::map<std::string, std::vector<uint8_t>> files;   // game path ("data/anim/SkaterOffBoardDB.abin") -> PC bytes
    std::vector<std::string> clip_names;                  // anim: every record name of the database (clip_names.txt)
};

struct Part {
    const char* name;
    int order;
    bool (*run)(const Ctx& ctx, State& state, std::string* why);
};
int register_part(const Part& p);
struct PartRegistrar {
    explicit PartRegistrar(const Part& p) { register_part(p); }
};
#define OFFBOARD_CONVERT_PART(var, ...) static ::offboard_conv::PartRegistrar var(::offboard_conv::Part{__VA_ARGS__})

// The overlay's files, in index order (build_overlay.py FILES).
enum { kNumOverlayFiles = 10 };
extern const char* const kOverlayFiles[kNumOverlayFiles];

} // namespace offboard_conv
