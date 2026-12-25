# port/platform - the PC platform layer

PC implementations of the Xbox SDK names the game calls (one `.cpp` per API family, declared by
`port/xdk_shim`), plus the port's own services: command line (`sk8pc/options.h`), log, crash handler, device
paths and the file guard (`sk8pc/paths.h`, `sk8pc/fsguard.h`), save games (`sk8pc/saves.h`), the game window
(`sk8pc/window.h`) and input (`sk8pc/input.h`, below). Start-up order: `sk8pc/platform.h`. Third-party code and
licences: `THIRD_PARTY/README.md`.

## Input

The game reads pads through `cPCPadDevice` (scaffold `pcpad.cpp`) -> `sk8pc::InputGetPad` /
`InputSetVibration`, and XInput callers through `xinput.cpp`; both see the input system's four user slots.
The system (`input_system.cpp`, after the rexglue / Xenia input system the sk83 build uses) asks every driver
for a user index and merges the answers: buttons OR'ed, the larger trigger and stick deflection per axis.
While the window is not focused the pads read as connected with nothing pressed (`background_input`).

| Driver | File | What |
|---|---|---|
| `sdl` | `input_sdl.cpp` | SDL3 gamepads on a thread of their own: DualSense / DualShock 4 (HIDAPI, USB and Bluetooth with enhanced reports, player LEDs, light bar), Switch Pro / Joy-Cons, generic pads through SDL's database and `gamecontrollerdb.txt`, Xbox pads with `backend = sdl`; hot-plug; rumble held and refreshed. PS touchpad click = Back, paddles = Y / B / X / A, Guide / PS / Home configurable |
| `xinput` | `input_xinput.cpp` | Xbox pads through XInput 1.4 (1.3, 9.1.0), Windows |
| `autopress` | `input.cpp`, `input_system.cpp` | TEST `--autopress`: scripted presses on user 0, read even unfocused |

There is no keyboard + mouse driver: it was removed on 2026-11-19 (`docs/DECISIONS.md`), the game is played with
a controller. The keyboard still feeds `XInputGetKeystroke` (user 0: typing into text fields, below) and the
window's own shortcuts (Alt+Enter: full screen).

### Typing into text fields

The game's on-screen keyboard (`BackEndState_VirtualKeyboard`: the skater / profile name on a new save, and every
other text entry: Lua's `VirtualKeyboard` state, the debug menu's test field) takes typing from the PC keyboard
through the console's own USB keyboard / chatpad path, unchanged: `StateManagerBackEnd` polls
`USBKeyboard::CheckKeyboard` (`fe/keyboard_usb.cpp`: `XInputGetKeystroke(i, XINPUT_FLAG_KEYBOARD)`, one keystroke
per front-end update) and hands each character to `ReceiveChar` while the keyboard screen is up and no popup is
open. The pad keeps working on the same screen at the same time.

| Key | What the game gets |
|---|---|
| characters | the window's `WM_CHAR` (`rhi::WindowEventType::kChar`): keyboard layout, Shift / AltGr, dead keys, IME results; a `KEYDOWN \| VALIDUNICODE` keystroke each after the key's own keystroke. The field's mask still applies (the save name takes A-Z and 0-9 only, made upper case, 9 characters; a refused character plays the error sound) |
| Enter | `'\n'` = accept (empty: the game's "enter a name" popup) |
| Backspace | `'\b'` = delete the last character |
| Esc | cancel, like the pad's B (`SK8_PC` in `ReceiveChar`: the console build ignores a typed escape) |
| Ctrl+V, Shift+Insert | the clipboard's text up to its first line break, as typed characters |
| Caps Lock | its state rides on each keystroke (`XINPUT_KEYSTROKE_CAPSLOCK`); the game sets its on-screen caps key from it, as on the console |
| arrows, Home, End | nothing: the game's field has no movable cursor (it types and deletes at the end only) |

Characters outside the Basic Multilingual Plane cannot be typed (the game stores UCS-2). Nothing in Skate 1 calls
the system keyboard (`XShowKeyboardUI`), so there is no PC stand-in for it. Gameplay does not read the keyboard.

`InputSetKeyboardTaker` (sk8pc/input.h) puts a taker ahead of the game: every key and typed character goes to it first,
and one it takes never reaches the keystroke queue (a paste it takes types the clipboard into it). The online lobby
chat's prompt is the one taker (port/online/game/chat.cpp: T opens it in an online game; while it is open it takes
every key).

TEST: `SK8_AUTOTYPE="<text>@<seconds>;..."` types through the same path (`InputOnKey` / `InputOnChar`), seconds from
start, entries in time order; tokens `{ENTER}` `{BS}` `{ESC}` `{PASTE}` (Ctrl+V) `{LEFT}` `{RIGHT}` `{HOME}` `{END}`.

`backend = auto` (default on Windows) = XInput for Xbox pads + SDL for everything else (SDL leaves Xbox pads
alone); a pad gets the first user slot neither driver uses, and an SDL pad moves when XInput later puts an Xbox
pad at its slot. Elsewhere `auto` = SDL. Built without SDL3 (`-DSK8_INPUT_SDL3=OFF`, or no tree at
`SK8_SDL3_DIR`, default `../rexglue-skate3/thirdparty/sdl3`) the layer has XInput only.

### Settings: `input.ini`

`%APPDATA%\Skate\input.ini` (next to `video.ini`; POSIX `$XDG_CONFIG_HOME/Skate` or `~/.config/Skate`; copied once from
`%APPDATA%\Skate1PC` of earlier builds),
written with the defaults and comments the first time the game starts. `key = value`, `#` comments, sections
are only headings. The file guard lets the game read and write that one file and read its directory.

| Key | Default | Meaning |
|---|---|---|
| `backend` | `auto` | `auto`, `sdl`, `xinput` |
| `background_input` | `false` | pads drive the game while its window is not focused |
| `rumble` / `rumble_strength` / `rumble_min_speed` | `true` / `100` / `4096` | vibration on/off, percent 0..200, motor speeds below this are off |
| `stick_deadzone` | `0` | extra radial dead zone on SDL sticks, percent (the game has its own) |
| `sdl_mappings_file` | `gamecontrollerdb.txt` | SDL mappings; relative = next to the exe, then next to `input.ini` |
| `sdl_player_leds` | `true` | player-number LEDs (DualSense, Switch) |
| `sdl_lightbar` | `player` | DualSense / DS4 light bar: `player` (blue, red, green, pink), `off`, `RRGGBB` |
| `guide_button` | `none` | Guide / PS / Home / Share: `none`, `back`, `start`, `guide` |
| `touchpad_button` | `back` | PS touchpad click: `back`, `start`, `none` |
| `sdl_xbox_pads` | `false` | with `auto` on Windows: SDL takes Xbox pads too (no XInput) |
| `button_prompts` | `auto` | `auto` (the controller used last), `xbox`, `playstation`: "Button prompts" below |

The game's options screens change `rumble_strength` and `backend` (both at once: a new backend restarts the drivers; GAME SETTINGS > CONTROLLER SETTINGS) and write them into
`input.ini` (`sk8pc::InputSetSetting`; docs/video_settings.md, "In the game's options screens").

Settings of the removed keyboard + mouse pad (`mnk_*`, `keybind_*`, `backend = mnk`) in an older `input.ini` are
ignored with one log line. Other bad lines are logged and ignored.

### Command line

| Option | Same as |
|---|---|
| `--input <auto\|sdl\|xinput>` | `backend` |
| `--input-set <key>=<value>` (repeatable) | any key, this run only |
| `--no-rumble`, `--background-input` | `rumble = false`, `background_input = true` |
| `--keyboard-pad <n>`, `--no-mnk` (old) | nothing: accepted and ignored with a log line (keyboard + mouse removed) |
| `--no-xinput` (old) | `--input sdl` |
| `--config <dir>` / `--input-config <file>` / `--no-input-config` | another directory / file; built-in defaults only, nothing written |

Order: built-in defaults, then `input.ini`, then the command line. `--autopress` (TEST) is unchanged: scripted
presses on user 0, with any backend. Stick entries take an optional deflection in
percent (`RDOWN:35@43+2000` = right stick 35 % down for 2 s, e.g. a manual); overlapping entries add up (diagonals).

### Button prompts

The game shows the button art of the controller used last (docs/DECISIONS.md, 2026-11-20): a PlayStation pad
(DualSense, DualShock 4 / 3: SDL's pad type) gives PlayStation prompts (Cross / Circle / Square / Triangle, L1 / R1
/ L2 / R2, L3 / R3, START / SELECT art), every other pad (Xbox through XInput or SDL, Switch, generic) Xbox prompts.
A pad counts as used when a button goes down, a trigger passes half way or a stick passes half way; until one is
used the first pad found decides, with no pad Xbox. `sk8pc::GetPromptStyle()` (`sk8pc/input.h`) answers from any
thread; the input system notes the style in `InputGetPad` (each driver's `PromptStyleOf`). Settings:
`button_prompts = auto | xbox | playstation` in `input.ini` (or `--input-set button_prompts=...`); the environment
variable `SK8_PROMPTS=xbox|playstation` overrides both (offscreen tests have no pad); `SK8_PROMPTS=playstation@<s>`
shows Xbox prompts for the first `<s>` seconds, then PlayStation (tests the live switch).

Where the prompts come from (all in the converted Xbox data, nothing re-encoded):

| Source | What switches |
|---|---|
| Apt movies (`fe\screens.big`) | The front-end movies are byte-identical on Xbox 360 and PS3 (2039 of 2042 `.apt/.const/.geo`; the 3 others are text-only changes in mainmenu / replay) and carry both art sets: `controls\button_item` exports `Xbox_A ... Xbox_Stick_Right_Down` and `PS3_A ... PS3_Stick_Right_Down`, and `SetButtonType(b)` attaches `"PS3_" + b` when `_global.PlatformCurrent == Platform_PS3`. Every texture of every Apt arena (`.rx2` / PS3 `.rps3`, 644 arenas) decodes to the same pixels on both, so the PS button textures are already in the Xbox data. The game sets the platform with `FrontEndManager::SetPlatform` (the Xbox build's own `FE/kbPlatformUI` debug variable); the PC passes the prompt style. Screens with their own PS3 frames (loading controller diagram `controllerloader`, `pressstart`, `mapscreen`, `partyplay`, `leaderboard`, `hud_tutorial_challenge_overlay`) pick them when they open |
| Strings (`LANGUAGE_*.BIN`) | 29 texts name buttons differently on PS3 (`LB` -> `L1`, `RS` -> `R3`, "tap the A button" -> "tap the cross button", "right bumper" -> "R1 button", ...). `port/sk8pc/res/prompts_ps_strings.txt` (compiled into the executable: `sk8pc/embedded.h`, generated by CMakeLists.txt) holds them, made by `tools/prompts/make_ps_strings.py` from the Xbox and PS3 tables: button-name labels in every language, sentences in English only (the PS3 data used, the PSN demo NPEB90031, has no other language); where the demo changed a sentence beyond its buttons the Xbox sentence gets the PS3 button names. `LocalizerManager::mPCOverrideCallback` (SK8_PC) returns them while the style is PlayStation |
| Fonts (`.gfn`) | nothing: identical on both, no button glyphs |
| Movies (`.vp6`) | not switched: the PS3 demo has 4 movies (no trick tips); a movie with Xbox buttons drawn in stays as it is |

Live switch (`sk8/code/fe/pc_prompts.cpp`, every front-end update): a style change sets the movie's platform and
calls `SetButtonType(this.mButtonImage)` on every `button_item` on screen (`AptPCCallMethodWithMember`, Apt.cpp), so
the bottom-bar buttons and HUD buttons change at once with their labels (L1 / L2 ... are text inside the art).
Other texts already on screen keep their words until their screen builds them again (a menu re-opened, the next
tip); the screens with PS3 frames switch when they next open. Not done: the PS3 builds' "Japanese" swap of Cross and
Circle (`PS3_UseCircleEnter`, never set by the PC); the online-only "Press BACK to open your Sidekick" (unchanged in
the PS3 data too).

Check with a DualSense: press any button on it in a menu -> the bottom-bar buttons become Cross / Circle; touch an
Xbox pad -> back to A / B. Log lines: `[sk8pc] input: button prompts follow sdl user 0 (used): PlayStation`,
`[sk8pc] prompts: PlayStation (N buttons on screen)`.

### Test

`sk8pc_input_test` (console): lists the drivers and what sits at each user, then prints each user's state when it
changes and every hot-plug; `--rumble` runs the left / right motor while A / B is held; `--seconds N` (default 60,
0 = until the window closes). `--selftest` checks the settings file and, with `--autopress
A@0.3+300,RUP@0.8+200`, the scripted presses through the system (exit code 0 = passed). Its log is
`sk8pc_input_test.log` next to the exe.
