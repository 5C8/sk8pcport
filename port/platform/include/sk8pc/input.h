// sk8pc/input.h - controller input of the PC port.
//
// One interface for every host: InputGetPad() returns the state of a user's pad in the XInput
// layout the game was written for (XINPUT_GAMEPAD buttons / triggers / sticks).  Behind it an
// input system (port/platform/input_system.cpp, after rexglue's / Xenia's) merges drivers into
// the four user slots: buttons OR'ed, the larger trigger / stick deflection wins.
//
//   * SDL3 (input_sdl.cpp): PlayStation (DualSense / DualShock 4 over USB and Bluetooth, player
//     LEDs, light bar), Switch, generic pads through SDL's gamepad database plus a
//     gamecontrollerdb.txt; hot-plug; rumble.
//   * XInput (input_xinput.cpp, Windows): Xbox pads.  backend=auto (the Windows default) lets
//     XInput serve the Xbox pads and SDL everything else, as the sk83 build does.
//   * TEST --autopress: scripted presses on user 0 (input_system.cpp).
//
// There is no keyboard + mouse pad (removed 2026-11-19, docs/DECISIONS.md): the game is played
// with a controller.  The keyboard only feeds XInputGetKeystroke (typing into the game's on-screen
// keyboard: keyboard_usb.cpp -> BackEndState_VirtualKeyboard::ReceiveChar) and the
// window's own shortcuts (Alt+Enter).
//
// Settings: input.ini in the config directory (default %APPDATA%\Skate1PC\input.ini, written
// with the defaults when missing) and command-line overrides; port/platform/README.md lists them.
//
// Thread safety: key events arrive on the window thread, the game samples pads on its
// timer thread (Sk8AppMan::TimerCallback -> PollHardwareForInput), SDL runs on a thread of its
// own; all shared state is atomic or locked.
#ifndef SK8PC_INPUT_H
#define SK8PC_INPUT_H

#include <stddef.h>
#include <stdint.h>

namespace sk8pc {

enum { kMaxPads = 4 };

// XINPUT_GAMEPAD-compatible pad state.
struct PadState
{
    uint32_t packet;      // changes whenever the state changes
    uint16_t buttons;     // XINPUT_GAMEPAD_* bits
    uint8_t leftTrigger;  // 0..255
    uint8_t rightTrigger;
    int16_t thumbLX;      // -32768..32767, up = positive
    int16_t thumbLY;
    int16_t thumbRX;
    int16_t thumbRY;
};

// A keystroke for XInputGetKeystroke (keyboard_usb.cpp: text entry on the virtual keyboard).
struct Keystroke
{
    uint16_t virtualKey;  // Windows VK_* code
    uint16_t unicode;     // UTF-16 code unit, 0 if none
    uint16_t flags;       // XINPUT_KEYSTROKE_* (KEYDOWN / KEYUP / REPEAT, modifiers, VALIDUNICODE)
};

struct InputConfig
{
    const char* configFile; // input.ini (read, written with the defaults when missing); NULL: none
    const char* overrides;  // command-line settings, "key=value" lines; NULL: none
    const char* exeDir;     // where a relative gamecontrollerdb.txt is looked for first
    const char* autopress;  // TEST ONLY (--autopress): scripted presses on user 0, or NULL
};

void InputInit(const InputConfig& config);
void InputShutdown();

// False when no pad (or --autopress) is at that user index.
bool InputGetPad(unsigned user, PadState* state);
// Vibration (0..65535 per motor).
void InputSetVibration(unsigned user, uint16_t leftMotor, uint16_t rightMotor);
// Pops the next keystroke of the keyboard (attached to user 0); false if none.
bool InputPopKeystroke(unsigned user, Keystroke* keystroke);

// Event entry points for the window layer (window thread).
// A key (VK_* code) went down / up: a keystroke with the key's own character only for Enter ('\n', what the game
// tests), Backspace ('\b') and Esc (0x1B); Ctrl+V types the clipboard's text.  The typed characters come from
// InputOnChar (Win32 WM_CHAR: keyboard layout, dead keys, AltGr, IME), each a KEYDOWN | VALIDUNICODE keystroke.
void InputOnKey(int virtualKey, bool down, bool repeat);
void InputOnChar(uint16_t utf16, bool repeat);
void InputOnFocus(bool focused);   // losing the focus releases every key

// A taker of the keyboard ahead of the game (the online chat prompt, port/online/game/chat.cpp): every key and typed
// character goes to it first, and one it takes (true) the game does not get; a paste it takes types the clipboard
// into it. `ctrl`: Ctrl is held without Alt (AltGr types characters). Called where the keys arrive (the window thread;
// TEST autotype: the game's). NULL: none.
typedef bool (*KeyTaker)(int virtualKey, bool down, bool repeat, bool ctrl);
typedef bool (*CharTaker)(uint16_t utf16, bool repeat);
void InputSetKeyboardTaker(KeyTaker key, CharTaker character);

// Settings changed at run time (the game's options screens): `key` / `value` as in input.ini, written into it (the
// rest of the file is kept). live: also applied to this run (rumble_strength); otherwise only saved (backend: the
// drivers are chosen at start). false: unknown key or bad value. Main thread.
bool InputSetSetting(const char* key, const char* value, bool live);
// "auto", "sdl" or "xinput": the backend this run uses, or (saved) the one input.ini now names.
const char* InputBackendSetting(bool saved);
unsigned InputRumbleStrength();   // percent

// Button prompts (docs/DECISIONS.md 2026-11-20): the game shows the button art of the controller used last.
// PlayStation pads (DualSense, DualShock 4, DualShock 3: SDL's pad type) give PlayStation prompts, every other pad
// (Xbox, Switch, generic) Xbox prompts. A pad counts as used when a button is pressed, a trigger pulled past half
// way or a stick pushed past half way. input.ini button_prompts = xbox / playstation (or the environment variable
// SK8_PROMPTS, for tests) fixes the style. Until a pad is used: the style of the first pad found, else Xbox.
// Any thread.
enum PromptStyle
{
    kPromptStyleXbox = 0,
    kPromptStylePlayStation = 1,
};
PromptStyle GetPromptStyle();

// Diagnostics (sk8pc_input_test, the log): the active drivers ("xinput sdl"), and what is
// connected at a user index ("xinput: Xbox pad; sdl: DualSense"; "" when nothing).
const char* InputDriverNames();
void InputDescribeUser(unsigned user, char* out, size_t outSize);

} // namespace sk8pc

#endif // SK8PC_INPUT_H
