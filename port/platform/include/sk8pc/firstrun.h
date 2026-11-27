// sk8pc/firstrun.h - first-run import of the Xbox 360 game data (port/firstrun, docs/first_run_import.md).
//
// Without --data the game's data lives in <exe dir>\data. When that folder holds no valid PC data (no completion
// marker written by an import of this converter version, and no hand-made PC data tree), the executable opens a
// small window before the game starts: the player picks the Xbox 360 game (disc image .iso, or its folder); it is
// checked (default.xex title id), converted in-process on worker threads into <exe dir>\data.importing with a
// progress bar, and renamed to <exe dir>\data only when every file converted. Then the game starts in the same
// process. An interrupted import resumes from data.importing at the next start.
#ifndef SK8PC_FIRSTRUN_H
#define SK8PC_FIRSTRUN_H

namespace sk8pc {

struct FirstRunConfig
{
    const char* exeDir;          // <exe dir>
    const char* source;          // TEST ONLY: the source path, no dialogs (NULL / "": ask)
    const char* shotsDir;        // TEST ONLY: BMP of the window at each step (NULL / "": none)
    float cancelAfter;           // TEST ONLY: press Cancel after this many seconds of conversion (0: never)
    bool activate;               // bring the window to the foreground
    bool modDataStep;            // mods: --skate3-data: open the window on the mods' Skate 3 step even with valid data
    void (*log)(const char* line);
};

enum FirstRunResult
{
    kFirstRunNotNeeded,          // <exe dir>\data is valid: start normally
    kFirstRunImported,           // the import finished: <exe dir>\data is valid now
    kFirstRunQuit,               // the player quit (or the import cannot run): stop the program
};

// Main thread, before the game window and renderer exist.
FirstRunResult RunFirstRun(const FirstRunConfig& config);

// The executable that wants the import (sk8.exe) enables it before main(); tools and tests that share
// PlatformStartup do not get a window.
void EnableFirstRunImport();
bool FirstRunImportEnabled();

} // namespace sk8pc

#endif // SK8PC_FIRSTRUN_H
