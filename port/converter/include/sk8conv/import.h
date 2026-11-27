// First-run import of the Xbox 360 game (docs/first_run_import.md): check a source, convert it into a PC data
// folder, verify that everything converted and write the completion marker. Used by `sk8convert import`, the
// helper process the game's first-run window (port/firstrun) runs. The game itself only reads markers
// (check_pc_data) and renames the finished folder.
#pragma once
#include "sk8conv/tree.h"

#include <atomic>
#include <functional>
#include <string>

namespace sk8 {

// Completion marker in the root of a finished PC data folder, written last.
extern const char kPcDataMarker[];      // "sk8_data.txt"
extern const char kOldPcDataMarker[];   // "sk8pc_data.txt": the marker of builds before 2026-11-21, still accepted

enum class PcDataState { Valid, Missing, Outdated, Foreign };
// Valid: a marker with this converter's stamp, or a PC tree without a marker (made by sk8convert or by hand:
// big/ and content/textures/globaltextures.rw4). Outdated: a marker of another converter version.
// Foreign: anything else that is not empty. `note` says why.
PcDataState check_pc_data(const std::string& data_dir, std::string* note);

// Removes a tree without following links: a symbolic link or junction is removed itself, never its target's
// contents (docs/build_plan.md "SAFETY: data junctions").
void safe_remove_tree(const std::string& path);

struct ImportEvent {
    enum Kind { Source, Progress, Log } kind = Log;
    std::string text;              // Source: GameSource::description(); Log: a line
    std::string build;             // Source
    bool disc_image = false;       // Source
    TreeProgress progress;         // Progress
};

struct ImportOptions {
    std::string source;            // .iso, disc root folder or data folder
    std::string out_dir;           // <exe dir>/data.importing
    std::string shader_root;       // the PC shader tree (holds data/render/shaders/...); empty: the converter's
                                   // built-in containers (FileConvConfig::pc_shader_lookup)
    unsigned threads = 0;
    const std::atomic<bool>* cancel = nullptr;
    std::function<void(const ImportEvent&)> event;   // never called concurrently
};

struct ImportResult {
    enum Status { Ok, Cancelled, Failed } status = Failed;
    std::string message;           // Failed: for a person; Cancelled: note
    uint64_t files = 0;
    double seconds = 0;
};

// Checks the source (open_game_source), the PC shader tree and the free disk space, resumes an interrupted
// import of the same source in out_dir (anything else there is removed first), converts, requires every file to
// convert (allowed pending: see import.cpp) and writes the marker into out_dir. Never throws.
ImportResult import_game(const ImportOptions& opt);

} // namespace sk8
