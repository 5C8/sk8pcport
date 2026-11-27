// mods/sk8mods/convert/mod_data.h - the optional data steps of the mods, run by sk8convert (port/converter).
//
// Some mods need data from another game that the port must not ship (the OffBoard and High Cam mods take their
// animations, graphs, vault rows and sounds from Skate 3). The player supplies that game; a mod's data step builds
// the mod's data overlay (<game>\data\mods\<mod>\, listed by <mod>.index, mods/sk8mods/sk8mods.h) from it and from
// the player's converted Skate 1 data:
//
//   sk8convert --skate3 <Skate 3 disc image (.iso) | Skate 3 folder> [--game <folder holding data\>] [--only <mod>]
//
// Registration: a mod's mods/<mod>/convert/*.cpp register their step with a static SK8MODS_DATA_STEP(...) object.
// The converter compiles them in through mods/sk8mods/convert/convert.cmake (the one hook in port/converter:
// CMakeLists.txt includes it when it exists, cli/main.cpp calls mod_data_main under SK8CONV_MOD_DATA). Deleting a
// mod folder deletes its step; with no step the command says so.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace sk8mods_conv {

// ---- Skate 3 (Xbox 360) ----------------------------------------------------------------------------------------

// One input file of a known Skate 3 version: path relative to the data folder (lower case, '/'), size, SHA-1.
struct Skate3File {
    const char* rel;
    uint64_t size;
    const char* sha1;
};

// A Skate 3 copy the player gave: a folder (default.xex + data\, or the data folder itself) or a disc image.
// Only versions whose input files are all known are accepted (open_skate3), so a step reads exactly the bytes its
// output was checked against.
struct Skate3Copy {
    std::string input;      // as given
    std::string mount;      // disc image mount prefix ("<iso>::"), "" for a folder
    std::string data;       // the data folder as sk8conv's io.h reads it
    uint32_t title_id = 0;  // default.xex (0 when only the data folder was given)
    std::string xex_version;
    std::string version;    // the known version's id (kSkate3Versions)
    std::string version_label;   // its short label ("retail, May 2010")
    std::string description() const;   // one line for logs and the overlay's source note

    std::string path(const std::string& rel) const;        // data-relative ("big/miscload.big") -> io.h path
    std::vector<uint8_t> read(const std::string& rel) const;
    // A member of a .big archive in the data folder (Skate 3's EB v3, or BIGF / BIG4), decompressed (member name as stored, compared without case
    // and with '/' == '\'). Throws sk8::Error when the archive or the member is missing.
    std::vector<uint8_t> read_member(const std::string& big_rel, const std::string& member) const;
    // The member names of a .big archive in the data folder, as stored, in table order (EB v3: "dir/name").
    std::vector<std::string> member_names(const std::string& big_rel) const;
};

// Skate 3 title id (default.xex).
constexpr uint32_t kSkate3TitleId = 0x454108E6;

// Opens and checks a Skate 3 copy: title id, then every file of kSkate3Files by size and SHA-1. On failure returns
// false and a message meant for the player (what was wrong, which file differs).
bool open_skate3(const std::string& path, Skate3Copy* out, std::string* error);

// ---- data steps --------------------------------------------------------------------------------------------------

struct ModDataContext {
    const Skate3Copy* skate3 = nullptr;
    std::string game;          // the folder that holds data\ (the converted Skate 1 PC data)
    std::string skate1;        // <game>/data
    std::string out;           // where the step writes its overlay (a fresh folder; renamed to data/mods/<mod> after)
    std::string scratch;       // a fresh folder for the step's reports / intermediates (kept with --keep)
    std::function<void(const std::string&)> log;
};

struct ModDataStep {
    const char* mod;           // the mod folder name ("offboard")
    const char* label;         // for the player ("OffBoard (Skate 3 walking)")
    const char* needs;         // the game it needs: "skate3"
    // Writes the mod's overlay into ctx.out: data/... at the game paths, then <mod>.index (one lower-case game
    // path per line) last. Returns false and the reason on failure (nothing is installed then).
    bool (*run)(const ModDataContext& ctx, std::string* error);
};

int register_step(const ModDataStep& step);
const std::vector<ModDataStep>& steps();

struct StepRegistrar {
    explicit StepRegistrar(const ModDataStep& s) { register_step(s); }
};
#define SK8MODS_DATA_STEP(var, ...) static ::sk8mods_conv::StepRegistrar var(::sk8mods_conv::ModDataStep{__VA_ARGS__})

// ---- helpers for steps -------------------------------------------------------------------------------------------

std::string sha1_hex(const uint8_t* p, size_t n);
// Writes <dir>/<rel> (creating folders); rel uses '/'.
void write_out(const std::string& dir, const std::string& rel, const std::vector<uint8_t>& data);
void write_out(const std::string& dir, const std::string& rel, const std::string& text);
// Writes <dir>/<mod>.index: the given game paths, lower case, one per line, '\n' line ends, trailing newline.
void write_index(const std::string& dir, const char* mod, const std::vector<std::string>& game_paths);

// `sk8convert --skate3 ...` / `sk8convert skate3-info <path>`; -1 when argv is not one of them.
int mod_data_main(int argc, char** argv);
void mod_data_usage();

} // namespace sk8mods_conv
