// sk8pc/options.h - command line of the PC executable.
//
// The executable takes the game's own arguments unchanged (they go on to AppMan::Run and from
// there to Sk8AppMan::InitBoot, e.g. "-test ..." for trap2) plus the port's options, which all
// start with "--" and are removed before the game sees argv:
//
//   --data <dir>         directory mapped to the game's d: / game: device (it holds data\...);
//                        default <exe dir>\data (a directory that itself looks like the data
//                        folder, i.e. has big\ but no data\, is accepted: its parent is used)
//   --cache <dir>        directory of the cache: device (default %LOCALAPPDATA%\Skate\cache, POSIX
//                        $XDG_CACHE_HOME/Skate or ~/.cache/Skate)
//   --log <file>         log file (default %LOCALAPPDATA%\Skate\logs\sk8.log, POSIX $XDG_STATE_HOME/Skate
//                        or ~/.local/state/Skate, then logs/sk8.log); --no-log disables it
//   --dumps <dir>        where the crash handler writes minidumps (default %LOCALAPPDATA%\Skate\crashes)
//   --saves <dir>        the storage device for save games and profile settings (sk8pc/saves.h;
//                        default Documents\My Games\Skate\Saves, POSIX: $XDG_DATA_HOME or
//                        ~/.local/share, then Skate/Saves); --no-saves: no storage device
//   --windowed           windowed (default); --fullscreen: borderless full screen
//   --size <w>x<h>       client size of the window (default 1280x720)
//   --console            open a console window and mirror the log to it
//   --no-activate        do not bring the window to the foreground (tests, tools)
//   --config <dir>       directory of input.ini and video.ini (default %APPDATA%\Skate, POSIX:
//                        $XDG_CONFIG_HOME/Skate or ~/.config/Skate; the settings of %APPDATA%\Skate1PC
//                        are copied there once); --input-config <file> names the file itself,
//                        --no-input-config: built-in defaults only, nothing written
//   --input <backend>    auto | sdl | xinput (port/platform/README.md, "Input")
//   --input-set <k>=<v>  any input.ini setting for this run (repeatable), e.g. rumble=false
//   --mod <name>=on|off  a compiled-in mod (mods/) on or off for this run; mods.ini keeps the setting otherwise
//   --no-rumble, --background-input: shorthands for the input.ini settings of the same meaning
//   --no-xinput          = --input sdl
//   --keyboard-pad <n>, --no-mnk: obsolete (the keyboard + mouse pad was removed); accepted
//                        and ignored with a log line so that old launchers still work
//   --help               print this list and exit
//   --autopress <list>   TEST ONLY: scripted pad presses on user 0, e.g.
//                        "START@5,A@8.5,DOWN@10+400" (button@seconds after start[+hold ms],
//                        hold default 150 ms; entries split by ',' or ';', decimal '.' or ','; a bad entry exits; buttons A B X Y START BACK LB RB LT RT LS RS UP
//                        DOWN LEFT RIGHT, LUP/LDOWN/LLEFT/LRIGHT = left stick,
//                        RUP/RDOWN/RLEFT/RRIGHT = right stick; entries overlap freely)
//   --offscreen          TEST ONLY: the window is placed outside the desktop and behind every other
//                        window (it still renders and can be captured); use with --no-activate
#ifndef SK8PC_OPTIONS_H
#define SK8PC_OPTIONS_H

namespace sk8pc {

enum { kMaxPath = 520 };

struct Options
{
    char dataRoot[kMaxPath];     // the d: root (absolute, no trailing separator)
    char cacheDir[kMaxPath];
    char logPath[kMaxPath];      // empty: no log file
    char dumpDir[kMaxPath];
    char savesDir[kMaxPath];     // empty: no storage device (--no-saves)
    char exeDir[kMaxPath];
    unsigned width;
    unsigned height;
    bool fullscreen;
    bool console;
    bool activate;
    char configDir[kMaxPath];    // holds input.ini (the file guard lets the game read it)
    char inputConfig[kMaxPath];  // input.ini; empty: none (--no-input-config)
    char inputOverrides[2048];   // input settings from the command line, "key=value" lines
    bool help;
    char autopress[kMaxPath];    // test only: scripted presses (empty: none)
    bool offscreen;              // test only: the window outside the desktop (--offscreen)

    // Video settings: video.ini in the config directory, then the command line (docs/video_settings.md).
    char videoConfig[kMaxPath];  // video.ini; empty: none (--no-video-config)
    unsigned renderWidth;        // render size; 0 = from the window (render scale applied)
    unsigned renderHeight;
    float renderScale;           // render size / window size when the render size is not given (0.25 .. 4)
    float aspect;                // 0 = the window's; else the render size is the largest rectangle of this
                                 // aspect inside the window (the final pass letterboxes)
    int msaa;                    // scene multisampling: -1 = the game's (4x), 1 = off, 2, 4, 8
    int vsync;                   // -1 = the game's (off), 0 off, 1 on
    unsigned fpsCap;             // frames per second; 0 = none (the renderer still stops at 1000); "auto" (the
                                 // default) = the monitor's refresh rate (240 when unknown), resolved at parse
    unsigned anisotropy;         // 0 = the game's samplers; 2..16 = anisotropic filtering of mipmapped textures
    bool hudSpread;              // wide screens: HUD elements move out to the screen edges (else a centred 16:9 band)
    bool motionBlur;             // the post effects' motion blur (the debug menu's Enable Motion Blur); default on
    bool depthOfField;           // the post effects' depth of field (distance blur); default on
    bool colorTint;              // the district colour cube grade (the debug menu's Enable Color Tint); default on
    bool debugOverlays;          // the debug build's overlays (debug text, shapes, statistics); default off
    float fxReferenceFps;        // post-FX smoothing that the console steps once per rendered frame (tone map
                                 // exposure, colour cube crossfade, noise scroll, PB pulse) runs at this rate in
                                 // real time: 30 = the console's frame rate (default); 0 = per rendered frame

    // First-run import (sk8pc/firstrun.h, docs/first_run_import.md): only without --data.
    bool dataRootGiven;          // --data was given: never import, use it as it is
    char importSource[kMaxPath]; // TEST ONLY --import-source <iso|folder>: skip the source dialogs
    char importShots[kMaxPath];  // TEST ONLY --import-shots <dir>: BMP of the import window at each step
    float importCancelAfter;     // TEST ONLY --import-cancel-after <s>: press Cancel after s seconds of conversion
    bool skate3Data;             // mods: --skate3-data: the first-run window's Skate 3 step on its own (mods/sk8mods/firstrun)
};

// Parses argv, fills the options (defaults for what is not given) and writes the arguments that
// are not the port's to gameArgv (gameArgv[0] = argv[0]); gameArgv must have room for argc + 1
// entries and is NULL terminated.  Returns the number of game arguments.  Unknown "--" options
// are passed on to the game as well (and logged).
int ParseOptions(int argc, char** argv, Options* options, char** gameArgv);

// The options of this run (valid after ParseOptions).
const Options& GetOptions();

// The folder of the game's own console log (sk8/code/main/sk8printchannelman.cpp: <dir>\<date>\<time>.log): the
// folder of the log file (default %LOCALAPPDATA%\Skate\logs). "" with --no-log: the console's d:\logs.
const char* GetGameLogDir();

// The debug overlays of the zd build (debug overlay text and shapes, physics / state text, heap and frame
// statistics, front-end screen names): off unless debug_overlays=true (video.ini), --debug-overlays or
// this call (the in-game settings menu). Any thread; takes effect from the next frame.
void SetDebugOverlays(bool on);
bool GetDebugOverlays();

// The --help text.
const char* OptionsHelpText();

// After the first-run import made <exe dir>\data: the d: root of this run becomes `root` (normalised like
// --data: a data folder itself selects its parent). Before PathsInit / the file guard only.
void SetDataRoot(const char* root);

// ---- Video settings changed at run time (the game's options screens, be/bestates/options/pc_settings.cpp) ----
//
// video.ini stays the one source of truth: SetVideoSetting writes the key into it (the other lines and comments
// are kept) and, for a setting that applies at once (live), also changes this run's options (GetOptions) and calls
// the listener (the renderer: msaa, vsync, fps_cap, anisotropy). Keys that only take effect at the next start
// (width / height, render_scale, aspect) are saved without touching this run: GetSavedVideoOptions() has them.
// Main (game) thread.

// The video settings as video.ini now holds them (the command line's overrides of this run included); fpsCap is the
// resolved rate, VideoFpsCapAuto() tells whether the file says "auto".
const Options& GetSavedVideoOptions();
// The options this run started with.
const Options& GetBootOptions();
bool VideoFpsCapAuto();
// false: unknown key or bad value (nothing changed).
bool SetVideoSetting(const char* key, const char* value, bool live);
typedef void (*VideoSettingsListener)();
void SetVideoSettingsListener(VideoSettingsListener listener);

// Replaces the first "key = value" line of an ini file (case-insensitive key; the line's own spacing style is
// kept) or appends one; the rest of the file is kept as it is. false when the file cannot be written.
bool WriteIniKey(const char* path, const char* key, const char* value);

} // namespace sk8pc

#endif // SK8PC_OPTIONS_H
