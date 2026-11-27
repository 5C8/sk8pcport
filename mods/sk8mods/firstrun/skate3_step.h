// mods/sk8mods/firstrun/skate3_step.h - the mods' optional Skate 3 step in the first-run window (port/firstrun).
//
// After the Skate 1 import succeeds, the window offers: "Skate 3 (optional): for the OffBoard and High Cam mods".
// The player picks a Skate 3 (Xbox 360) disc image or game folder, or skips. The step runs
// `sk8convert --skate3 <copy> --game <exe dir>` (mods/sk8mods/convert/mod_data.h) and shows its version check's
// message (another game, a modified db.big, an unknown version) or what it found and built. `sk8.exe --skate3-data`
// opens the window on this step alone (a player who skipped adds Skate 3 later, without importing Skate 1 again).
//
// The mods that need Skate 3 are the ones the converter has a step for (`sk8convert skate3-steps`): with every such
// mod folder deleted the step does not appear. Compiled into the first-run window by mods/mods.cmake
// (SK8PC_MOD_DATA_STEP); the hooks in port/firstrun/firstrun.cpp are marked "mods:".
//
// TEST ONLY: SK8_TEST_SKATE3=<copy> picks that copy without a dialog, SK8_TEST_SKATE3=skip presses Skip; the
// window's BMPs go to the import shots folder (--import-shots) as skate3_NN.bmp.
#pragma once

#if defined(SK8_HAVE_SDL3)
#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace sk8mods_fr {

struct StepInfo
{
    std::string mod;    // "offboard"
    std::string label;  // "OffBoard (Skate 3 walking)"
};

// The converter's Skate 3 steps (`<helper> skate3-steps`); empty when none (or the converter has no mods support).
std::vector<StepInfo> QuerySteps(const std::string& helper, void (*log)(const char*));

struct StepEnv
{
    SDL_Window* win = nullptr;
    SDL_Renderer* ren = nullptr;
    std::string exeDir;            // the folder that holds data\ (the converted Skate 1 data)
    std::string helper;            // sk8convert next to the game
    bool afterImport = false;      // shown right after the Skate 1 import (else on its own, --skate3-data)
    bool test = false;             // TEST ONLY: an --import-source run (without SK8_TEST_SKATE3 the step is skipped)
    const char* shotsDir = nullptr;
    void (*log)(const char*) = nullptr;
};

// Runs the step in the window (its own event loop). Returns false when the player closed the window (quit),
// true when the game should start (Skip, Continue).
bool RunSkate3Step(const StepEnv& env, const std::vector<StepInfo>& steps);

} // namespace sk8mods_fr

#endif // SK8_HAVE_SDL3
