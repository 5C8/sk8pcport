// sk8pc/platform.h - start-up and shutdown of the PC platform layer.
//
// pcmain.cpp (scaffold's PC twin of xbox2main.cpp) calls PlatformStartup first thing in main():
//
//   options (command line) -> log file + debug-output capture -> crash handler -> paths (d:,
//   cache:) -> timer resolution -> input (input.ini; SDL / XInput pads)
//   -> the game window
//
// and PlatformShutdown after AppMan::Run returned.  ArmExitWatchdog bounds the clean shutdown:
// when the game has not left main within the given time after the window was closed, the process
// is ended (log flushed, stack of the main thread logged).
#ifndef SK8PC_PLATFORM_H
#define SK8PC_PLATFORM_H

namespace sk8pc {

// Returns false when the process should end right away (--help, no window); *gameArgc /
// *gameArgv receive the game's arguments (the port's options removed).
bool PlatformStartup(int argc, char** argv, int* gameArgc, char*** gameArgv);
void PlatformShutdown();

// Ends the process after PlatformShutdown without the C++ static destructors and atexit
// handlers (and without DLL detach on Windows). The console title never leaves main (no exit
// path on Xbox 360: the dashboard ends it), so the game's static objects were never meant to be
// destroyed: Apt's StringPool::saConstant strings, for one, hand their static buffers to the
// already-gone Apt pool on destruction (an access violation and a minidump after a clean quit).
[[noreturn]] void PlatformExit(int code);

void ArmExitWatchdog(unsigned seconds);

// Title of the window and of log headers.
const char* GetProductName();

} // namespace sk8pc

#endif // SK8PC_PLATFORM_H
