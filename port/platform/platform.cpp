// platform.cpp - start-up and shutdown of the PC platform layer (sk8pc/platform.h).
#include "sk8pc/platform.h"
#include "sk8pc/crash.h"
#include "sk8pc/locktrace.h"
#include "sk8pc/firstrun.h"
#include "sk8pc/fsguard.h"
#include "sk8pc/input.h"
#include "sk8pc/log.h"
#include "sk8pc/options.h"
#include "sk8pc/paths.h"
#include "sk8pc/saves.h"
#include "sk8pc/window.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <thread>
#include <chrono>
#endif

namespace sk8pc {

extern const char* gSk8OptionNotes;

namespace {

char** gGameArgv = nullptr;
bool gTimerPeriodSet = false;

#if defined(_WIN32)
DWORD WINAPI WatchdogThread(void* param)
{
    const DWORD seconds = (DWORD)(ULONG_PTR)param;
    Sleep(seconds * 1000);
    Logf("[sk8pc] exit watchdog: the game did not shut down within %lu s after the exit request\n", seconds);
    CrashReportHang("exit watchdog: shutdown stuck", 60000);   // what the stuck threads wait for
    HardExit(0);
    return 0;
}

void OpenConsole()
{
    if (!AttachConsole(ATTACH_PARENT_PROCESS))
        AllocConsole();
    FILE* f = NULL;
    freopen_s(&f, "CONOUT$", "w", stdout);
    freopen_s(&f, "CONOUT$", "w", stderr);
    SetConsoleOutputCP(CP_UTF8);
}

typedef UINT(WINAPI* TimePeriodFn)(UINT);   // timeBeginPeriod / timeEndPeriod (winmm, loaded at run time)
#endif

void LogHeader(int argc, char** argv)
{
    const Options& o = GetOptions();
    Logf("[sk8pc] %s, %s build\n", GetProductName(),
#if defined(EA_PLATFORM_PTR_SIZE) && EA_PLATFORM_PTR_SIZE == 8
         "64-bit"
#else
         sizeof(void*) == 8 ? "64-bit" : "32-bit"
#endif
    );
    char line[2048] = "";
    for (int i = 0; i < argc; ++i)
        snprintf(line + strlen(line), sizeof(line) - strlen(line), "%s%s", i ? " " : "", argv[i]);
    Logf("[sk8pc] command line: %s\n", line);
    Logf("[sk8pc] d: = %s\n", o.dataRoot);
    Logf("[sk8pc] cache: = %s\n", o.cacheDir);
    if (gSk8OptionNotes && gSk8OptionNotes[0])
        Log(gSk8OptionNotes);
}

} // namespace

const char* GetProductName()
{
    return "Skate";
}

bool PlatformStartup(int argc, char** argv, int* gameArgc, char*** gameArgv)
{
    gGameArgv = (char**)calloc((size_t)argc + 2, sizeof(char*));
    Options o;
    const int n = ParseOptions(argc, argv, &o, gGameArgv);
    *gameArgc = n;
    *gameArgv = gGameArgv;

#if defined(_WIN32)
    if (o.console || o.help)
        OpenConsole();
#endif
    if (o.help)
    {
        fputs(OptionsHelpText(), stdout);
        fflush(stdout);
        return false;
    }

    LogOpen(o.logPath, o.console);
    LogCaptureDebugOutput();
    CrashInstall(o.dumpDir);
    LockTraceInit();
    LogHeader(argc, argv);

    // No --data: the game data is <exe dir>\data; without valid PC data there, the first-run import asks for the
    // Xbox 360 game and converts it (before the game window, the renderer and the file guard exist).
    if (!o.dataRootGiven && FirstRunImportEnabled())
    {
        FirstRunConfig fc;
        fc.exeDir = o.exeDir;
        fc.source = o.importSource;
        fc.shotsDir = o.importShots;
        fc.cancelAfter = o.importCancelAfter;
        fc.activate = o.activate;
        fc.modDataStep = o.skate3Data;   // mods: --skate3-data (mods/sk8mods/firstrun)
        fc.log = Log;
        const FirstRunResult fr = RunFirstRun(fc);
        if (fr == kFirstRunQuit)
        {
            Log("[sk8pc] no game data, or the setup window was closed: stopping\n");
            LogClose();
            return false;
        }
        if (fr == kFirstRunImported)
        {
            char data[kMaxPath];
            snprintf(data, sizeof(data), "%s%cdata", o.exeDir,
#if defined(_WIN32)
                     '\\'
#else
                     '/'
#endif
            );
            SetDataRoot(data);
            o = GetOptions();
            Logf("[sk8pc] d: = %s (after the import)\n", o.dataRoot);
        }
    }

    // The cache directory (default %LOCALAPPDATA%\Skate\cache) with its parents: the renderer creates only the
    // last level for its pipeline cache.
    if (o.cacheDir[0])
    {
        char probe[kMaxPath + 8];
        snprintf(probe, sizeof(probe), "%s%c.", o.cacheDir,
#if defined(_WIN32)
                 '\\'
#else
                 '/'
#endif
        );
        CreateParentDirectories(probe);
    }
    PathsInit(o.dataRoot, o.cacheDir);
    SavesInit(o.savesDir);     // the storage device for save games; none with --no-saves

    // From here on no file call of the executable leaves the game's directories.
    FsGuardDirs gd;
    gd.dataRoot = o.dataRoot;
    gd.cacheDir = o.cacheDir;
    gd.logFile = o.logPath;
    gd.dumpDir = o.dumpDir;
    gd.exeDir = o.exeDir;
    gd.savesDir = GetSavesDir();
    gd.configDir = o.configDir;
    gd.configFile = o.inputConfig;
    gd.videoConfigFile = o.videoConfig;
    char modsConfig[kMaxPath] = {};   // sk8mods' on/off settings (mods.ini next to input.ini)
    if (o.configDir[0])
        snprintf(modsConfig, sizeof(modsConfig), "%s\\mods.ini", o.configDir);
    gd.modsConfigFile = modsConfig;
    char onlineConfig[kMaxPath] = {};   // online play's settings (online-config.json next to input.ini: the online name, the server)
    if (o.configDir[0])
        snprintf(onlineConfig, sizeof(onlineConfig), "%s\\online-config.json", o.configDir);
    gd.onlineConfigFile = onlineConfig;
    gd.gameLogDir = GetGameLogDir();
    FsGuardInstall(gd);

#if defined(_WIN32)
    // 1 ms scheduler granularity: the timer thread's waitable timer and every Sleep(1) of the
    // game rely on it (the console's scheduler is much finer than Windows' default 15.6 ms).
    if (HMODULE winmm = LoadLibraryW(L"winmm.dll"))
    {
        TimePeriodFn begin = (TimePeriodFn)GetProcAddress(winmm, "timeBeginPeriod");
        gTimerPeriodSet = begin && begin(1) == 0;
    }
#endif

    InputConfig ic;
    ic.configFile = o.inputConfig[0] ? o.inputConfig : NULL;
    ic.overrides = o.inputOverrides;
    ic.exeDir = o.exeDir;
    ic.autopress = o.autopress[0] ? o.autopress : NULL;
    InputInit(ic);

    GameWindowDesc wd;
    wd.title = GetProductName();
    wd.width = o.width;
    wd.height = o.height;
    wd.fullscreen = o.fullscreen;
    wd.activate = o.activate;
    wd.offscreen = o.offscreen;
    if (!CreateGameWindow(wd))
    {
        Log("[sk8pc] no game window: stopping\n");
        LogClose();
        return false;
    }
    return true;
}

void PlatformShutdown()
{
    Logf("[sk8pc] platform shutdown (file guard: %u console paths mapped, %u calls refused)\n",
         FsGuardMappedCount(), FsGuardRefusedCount());
    InputShutdown();
    DestroyGameWindow();
#if defined(_WIN32)
    if (gTimerPeriodSet)
        if (HMODULE winmm = GetModuleHandleW(L"winmm.dll"))
            if (TimePeriodFn end = (TimePeriodFn)GetProcAddress(winmm, "timeEndPeriod"))
                end(1);
#endif
    LogClose();
}

void PlatformExit(int code)
{
    fflush(NULL);
#if defined(_WIN32)
    TerminateProcess(GetCurrentProcess(), (UINT)code);
#endif
    _Exit(code);
}

void ArmExitWatchdog(unsigned seconds)
{
    static bool armed = false;
    if (armed)
        return;
    armed = true;
#if defined(_WIN32)
    HANDLE t = CreateThread(NULL, 64 * 1024, WatchdogThread, (void*)(ULONG_PTR)seconds, 0, NULL);
    if (t)
        CloseHandle(t);
#else
    std::thread([seconds] {
        std::this_thread::sleep_for(std::chrono::seconds(seconds));
        Logf("[sk8pc] exit watchdog: no shutdown within %u s\n", seconds);
        HardExit(0);
    }).detach();
#endif
}

} // namespace sk8pc
