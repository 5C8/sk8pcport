// input_internal.h - the input system's drivers and settings (port/platform/input_*.cpp).
//
// Not a public header: the game and the rest of the platform layer use sk8pc/input.h.
//
//   input_system.cpp   InputInit / InputGetPad / InputSetVibration: merges the drivers into the
//                      game's four user slots (adapted from rexglue's input_system.cpp, Xenia
//                      BSD licence: THIRD_PARTY/README.md)
//   input_config.cpp   the settings: input.ini + command-line overrides
//   input_xinput.cpp   Xbox pads through XInput (Windows)
//   input_sdl.cpp      every pad SDL3 knows (PlayStation, Switch, Xbox, generic + gamecontrollerdb)
//   input.cpp          the keystroke queue, TEST --autopress
#ifndef SK8PC_INPUT_INTERNAL_H
#define SK8PC_INPUT_INTERNAL_H

#include "sk8pc/input.h"

#include <stddef.h>
#include <stdint.h>

namespace sk8pc {
namespace input {

// ---- settings (input_config.cpp) -------------------------------------------------------------

enum Backend
{
    kBackendAuto,    // Windows: XInput for Xbox pads + SDL for the rest; elsewhere SDL
    kBackendSdl,     // SDL for every pad (Xbox pads too)
    kBackendXInput,  // XInput only (Xbox pads and pads that emulate one)
};

// button_prompts: which controller's button art the game shows (sk8pc::GetPromptStyle).
enum PromptsMode
{
    kPromptsModeAuto,          // the last-used pad's family
    kPromptsModeXbox,
    kPromptsModePlayStation,
};

enum ButtonAlias
{
    kAliasNone,
    kAliasBack,
    kAliasStart,
    kAliasGuide,     // passed through as XINPUT bit 0x0400 (the game does not read it)
};

struct Settings
{
    Backend backend;
    bool backgroundInput;      // pads keep driving the game while the window is not focused
    bool rumble;
    unsigned rumbleStrength;   // percent, 0..200
    unsigned rumbleMinSpeed;   // motor speeds below this are sent as 0 (0..65535)
    unsigned deadzonePercent;  // extra radial dead zone on SDL sticks (0: the game's own only)

    char sdlMappingsFile[520]; // gamecontrollerdb.txt: relative = exe dir, then the config dir
    bool sdlPlayerLeds;        // player-number LEDs (DualSense, Switch)
    char sdlLightbar[16];      // "player", "off" or RRGGBB (DualSense / DualShock 4 light bar)
    ButtonAlias guideButton;   // what Guide / PS / Home does
    ButtonAlias touchpadButton;// what the PS touchpad click does (default Back)
    bool sdlXboxPads;          // auto backend on Windows: SDL takes Xbox pads too (false = XInput)
    PromptsMode buttonPrompts; // button_prompts: auto (last-used pad), xbox, playstation

    char configFile[520];      // the ini this came from ("" = none)
};

// Defaults, then the ini file (written with the defaults when missing), then the overrides
// ("key=value" lines).  Unknown keys and bad values are logged and ignored; the settings of the
// removed keyboard + mouse pad (mnk_*, keybind_*, backend = mnk) are ignored with one log line.
void LoadSettings(const char* iniPath, const char* overrides, const char* exeDir);
const Settings& GetSettings();

// ---- drivers of the backend (input_system.cpp) ---------------------------------------------------------------

void CreateDrivers();
// A live backend change: the running drivers stop, the settings' backend's start.
void RestartDrivers();

// ---- drivers ---------------------------------------------------------------------------------

class Driver
{
public:
    virtual ~Driver() {}
    virtual const char* Name() const = 0;
    virtual bool Init() = 0;               // false: not available on this host
    virtual void Shutdown() = 0;
    // False when nothing of this driver is at that user index.
    virtual bool GetState(unsigned user, PadState* state) = 0;
    // True when a device of this driver at that user index took the speeds.
    virtual bool SetVibration(unsigned user, uint16_t leftMotor, uint16_t rightMotor) = 0;
    // Name of the device at that user index for diagnostics ("" when none).
    virtual void Describe(unsigned user, char* out, size_t outSize) = 0;
    // Drivers that are not physical devices on the user's desk (the scripted presses) are read
    // while the window is not focused.
    virtual bool IgnoresFocus() const { return false; }
    // Whether a physical pad of this driver sits at that user index (cheap; any thread).
    virtual bool HasPad(unsigned /*user*/) const { return false; }
    // The button prompts that fit the pad at that user index (sk8pc::PromptStyle), or -1 for no opinion (no pad,
    // scripted presses). Called with the driver's state just read, from InputGetPad.
    virtual int PromptStyleOf(unsigned /*user*/) { return -1; }
};

Driver* CreateXInputDriver();       // NULL off Windows
Driver* CreateSdlDriver(bool skipXboxPads);  // NULL without SDL3
Driver* CreateAutoPressDriver();    // TEST --autopress

// Whether another driver already has a pad at that user index (SDL leaves XInput's slots free).
bool UserTakenByOtherDriver(const Driver* self, unsigned user);
// The executable's directory and the config directory (gamecontrollerdb.txt lookup).
const char* ExeDir();
const char* ConfigDir();

// ---- keyboard state, TEST --autopress (input.cpp) --------------------------------------------

// The user the keyboard's keystrokes (XInputGetKeystroke) and the --autopress presses belong to.
enum { kKeyboardUser = 0 };

void KeysReset();

// TEST --autopress: parse (exits on a bad list), whether any, sample (true while one is held).
void AutoPressInit(const char* list);
bool AutoPressConfigured();
bool AutoPressSample(PadState* state);
// TEST press file "UNPLUG+<ms>": the user's pad reads as disconnected now (a pulled controller).
bool TestUnplugged(unsigned user);
// TEST SK8_AUTOTYPE=<text>@<seconds>;...: keyboard typing (input.cpp), typed when the game polls keystrokes.
void AutoTypeInit();

uint64_t NowMicros();

} // namespace input
} // namespace sk8pc

#endif // SK8PC_INPUT_INTERNAL_H
