# Third-party code in the platform layer's input system

| Part | Source | Licence |
|---|---|---|
| `input_system.cpp` (drivers merged into the four user slots: OR'ed buttons, larger trigger / stick axis, unfocused = nothing pressed, vibration filter) | adapted from rexglue `src/input/input_system.cpp` (Xenia, Copyright 2013 Ben Vanik; ReXGlue modifications Tom Clay 2026) | BSD 3-clause, `LICENSE.rexglue-xenia.txt` |
| `input_sdl.cpp` (SDL button table incl. paddles and PS touchpad = Back, trigger / stick conversion, HIDAPI PlayStation hints, Xbox pads left to XInput) | adapted from rexglue `src/input/sdl/sdl_input_driver.cpp` (Xenia, Copyright 2020 Ben Vanik; ReXGlue modifications Tom Clay 2026) | BSD 3-clause, `LICENSE.rexglue-xenia.txt` |
| SDL 3 (joystick, gamepad, HIDAPI subsystems; statically linked into the executable) | <https://github.com/libsdl-org/SDL>, the tree vendored by rexglue at `thirdparty/sdl3` (CMake `SK8_SDL3_DIR`), release-3.4.x branch | zlib, `LICENSE.SDL3.txt` |

The changes against the originals: no cvar system (settings come from `input.ini`, see `../README.md`),
SDL on a thread of its own instead of the UI thread, the packet number and held / refreshed rumble kept by the
input system, slot allocation that avoids XInput's pads, configurable Guide / touchpad
buttons and light bar.

Whoever distributes the executable must ship these notices and licence texts (BSD clause 2, zlib clause 3 for
source distributions).
