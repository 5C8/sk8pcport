// mods/offboard/convert/offboard_step.cpp - the OffBoard data step (offboard_convert.h).
#include "offboard/convert/offboard_convert.h"

#include <algorithm>
#include <cstdlib>

namespace offboard_conv {

const char* const kOverlayFiles[kNumOverlayFiles] = {
    "data/anim/SkaterOffBoardDB.abin",
    "data/anim/SkaterOffBoardLeftHand.abin",
    "data/anim/SkaterOffBoardRightHand.abin",
    "data/db/offboard.vlt",
    "data/db/offboard.bin",
    "data/state/MotionGraph_OnBoard.xml",
    "data/state/ActionGraph_OnBoard.xml",
    "data/script/camera/Default_cameragraph.xml",
    "data/script/camera/Default_definitions.lua",
    "data/audio/offboard.big",
};

namespace {

std::vector<Part>& parts() {
    static std::vector<Part> p;
    return p;
}

const char* const kRequired[] = {"anim", "vault", "graph", "audio"};

// Development: OFFBOARD_CONVERT_PARTS=anim,vault runs only those parts (and the parts they need must be listed too),
// OFFBOARD_CONVERT_DUMP=<dir> writes every file they made there; such a run never installs anything.
bool run_step(const Ctx& ctx, std::string* why) {
    std::vector<Part> ps = parts();
    std::stable_sort(ps.begin(), ps.end(), [](const Part& a, const Part& b) { return a.order < b.order; });
    if (const char* only = getenv("OFFBOARD_CONVERT_PARTS")) {
        const std::string list = std::string(",") + only + ",";
        State st;
        for (const Part& p : ps) {
            if (list.find(std::string(",") + p.name + ",") == std::string::npos) continue;
            ctx.log(std::string("OffBoard (dev, OFFBOARD_CONVERT_PARTS): ") + p.name);
            if (!p.run(ctx, st, why)) {
                *why = std::string(p.name) + ": " + *why;
                return false;
            }
        }
        if (const char* dump = getenv("OFFBOARD_CONVERT_DUMP"))
            for (const auto& f : st.files) sk8mods_conv::write_out(dump, f.first, f.second);
        *why = "development run of some parts only (OFFBOARD_CONVERT_PARTS): nothing installed";
        return false;
    }
    for (const char* r : kRequired)
        if (std::none_of(ps.begin(), ps.end(), [&](const Part& p) { return std::string(p.name) == r; })) {
            *why = std::string("this sk8convert has no OffBoard \"") + r + "\" part";
            return false;
        }
    State st;
    for (const Part& p : ps) {
        ctx.log(std::string("OffBoard: ") + p.name);
        if (!p.run(ctx, st, why)) {
            *why = std::string(p.name) + ": " + *why;
            return false;
        }
    }
    std::vector<std::string> index;
    for (const char* f : kOverlayFiles) {
        auto it = st.files.find(f);
        if (it == st.files.end()) {
            *why = std::string("no part made ") + f;
            return false;
        }
        sk8mods_conv::write_out(ctx.out, f, it->second);
        index.push_back(f);
    }
    sk8mods_conv::write_index(ctx.out, "offboard", index);
    return true;
}

} // namespace

int register_part(const Part& p) {
    parts().push_back(p);
    return int(parts().size());
}

} // namespace offboard_conv

SK8MODS_DATA_STEP(g_offboard_step, "offboard", "OffBoard (Skate 3 walking)", "skate3", offboard_conv::run_step);
