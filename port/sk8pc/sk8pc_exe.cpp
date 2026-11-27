// sk8pc_exe.cpp - the executable's own translation unit.
//
// The program entry of the game is main() in scaffold's pcmain.cpp (the PC twin of
// xbox2main.cpp, compiled in scaffold_lib.cpp); this file only adds what belongs to the
// executable image: the Windows GUI-subsystem entry WinMain forwarding to main() (POSIX: a static object), and the
// exports that ask hybrid-graphics laptops for the discrete GPU.
#if defined(_WIN32)

#include <windows.h>
#include <stdlib.h>

int main(int argc, char** argv);

extern "C" {
// NVIDIA Optimus / AMD PowerXpress: run on the high-performance GPU.
__declspec(dllexport) DWORD NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

namespace sk8pc {
void EnableFirstRunImport();   // sk8pc/firstrun.h: only the game asks for the Xbox 360 data on first start
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    sk8pc::EnableFirstRunImport();
    // The CRT has split the command line already (ANSI code page, like the console's argv).
    return main(__argc, __argv);
}

#else

namespace sk8pc {
void EnableFirstRunImport();   // sk8pc/firstrun.h: only the game asks for the game data on first start
}

namespace {
// No WinMain here: main() is the entry, so the executable's own TU switches the first-run import on before it runs
// (sets a flag only; the platform test tools, which do not link this file, keep it off).
struct EnableFirstRun {
    EnableFirstRun() { sk8pc::EnableFirstRunImport(); }
} gEnableFirstRun;
}

#endif
