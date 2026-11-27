// Arena conversion: container re-serialisation (arena.h) + per-type content swap (typedesc.h).
#pragma once
#include "sk8conv/arena.h"
#include "sk8conv/job.h"
#include "sk8conv/typedesc.h"

#include <string>
#include <vector>

namespace sk8 {

struct ArenaConvertResult {
    bool ok = false;
    std::vector<uint8_t> out;            // only when ok
    std::vector<TypeIssue> issues;       // why not: undescribed types (id + object count), unclaimed data
    std::string error;                   // container-level failure
    std::string text() const;            // one line for logs
};

// Converts one arena to `to` (xb2 -> w32, or back for tests). Never emits a file whose objects
// were not all converted: any undescribed type or unclaimed block makes ok == false and names
// the type id and the number of objects.
ArenaConvertResult convert_arena(const uint8_t* data, size_t n, const ArenaTarget& to);

// Output name of an input file, following the game's own per-platform naming: the arena
// extension .rx2 becomes .rw4, and the five stream extensions, which the game takes from
// assman::XenonStream*Ext() (packages/assmanex/dev/include/assmanex/assetstream.h: "xsf", "xsm",
// "xss", "xst", "xmm", all platform-lettered; PS3 "ps?", Wii "ws?"), become .csf .csm .css .cst
// .cmm. Every other name is unchanged.
std::string pc_output_name(const std::string& rel);

struct ConvertOptions {
    unsigned threads = 0;
    ProgressFn progress;
    bool dry_run = false;                // convert in memory, write nothing
};

struct ConvertReport {
    uint64_t arenas = 0, converted = 0, failed = 0, other_files = 0;
    std::string text;                    // summary + per-type blockers
};

// Converts the loose arenas of a tree: <in>/x/y.rx2 -> <out>/x/y.rw4. (Archive members and
// stream records are walked and counted as well; rewriting their containers comes with the
// container stage.) Files that fail are not written and are listed with the blocking types.
ConvertReport convert_tree(const std::string& in_root, const std::string& out_root, const ConvertOptions& opt);

} // namespace sk8
