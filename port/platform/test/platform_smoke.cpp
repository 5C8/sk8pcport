// platform_smoke.cpp - self-checking smoke test of the PC platform layer (sk8pc_platform_test).
//
//   sk8pc_platform_test [--frames N] [--crash] [platform options, e.g. --data <dir> --no-activate]
//
// Starts the platform layer as pcmain does (options, log, crash handler, paths, input, window),
// then checks the device mapping and the converted-name mapping, paces N frames (default 120) at
// 60 Hz with a high-resolution waitable timer the way PCExecutionMan's timer thread does, pumping
// the window meanwhile, and reports the measured frame rate and the pad state.
// --crash ends with an access violation so the crash handler's report and minidump can be checked.
// Exit code 0 = all checks passed.
#include "sk8pc/crash.h"
#include "sk8pc/fsguard.h"
#include "sk8pc/input.h"
#include "sk8pc/log.h"
#include "sk8pc/options.h"
#include "sk8pc/paths.h"
#include "sk8pc/platform.h"
#include "sk8pc/window.h"

#include <xinputdefs.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

static int gFailures = 0;

static void Check(bool ok, const char* what)
{
    sk8pc::Logf("[test] %s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++gFailures;
}

static void CheckMap(const char* game, const char* expectSuffix)
{
    char host[1024];
    const bool mapped = sk8pc::MapGamePath(game, host, sizeof(host));
    char expect[1024];
    if (expectSuffix)
        snprintf(expect, sizeof(expect), "%s%s", sk8pc::GetDataRoot(), expectSuffix);
    const bool ok = expectSuffix ? (mapped && !_stricmp(host, expect)) : !mapped;
    char what[2200];
    snprintf(what, sizeof(what), "MapGamePath(%s) -> %s", game, mapped ? host : "(not mapped)");
    Check(ok, what);
}

int main(int argc, char** argv)
{
    int frames = 120;
    bool crash = false;
    // Strip the test's own options; the rest are the platform's.
    char** rest = (char**)calloc((size_t)argc + 1, sizeof(char*));
    int n = 0;
    for (int i = 0; i < argc; ++i)
    {
        if (!strcmp(argv[i], "--frames") && i + 1 < argc)
            frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--crash"))
            crash = true;
        else
            rest[n++] = argv[i];
    }

    int gameArgc = 0;
    char** gameArgv = NULL;
    if (!sk8pc::PlatformStartup(n, rest, &gameArgc, &gameArgv))
    {
        fprintf(stderr, "PlatformStartup failed\n");
        return 2;
    }
    Check(gameArgc >= 1, "game arguments passed on");
    for (int i = 1; i < gameArgc; ++i)
        sk8pc::Logf("[test] game argument: %s\n", gameArgv[i]);

    // OutputDebugString capture: the game's print channels end there.
    OutputDebugStringA("[test] OutputDebugStringA reaches the log\n");

    CheckMap("d:\\data\\big\\render.big", "\\data\\big\\render.big");
    CheckMap("D:/data/content/world//stream/BAM.xst", "\\data\\content\\world\\stream\\BAM.xst");
    CheckMap("game:\\AdClientLog.txt", "\\AdClientLog.txt");
    CheckMap("data\\db/skater.vlt", "\\data\\db\\skater.vlt");
    CheckMap("net:\\remote\\x", NULL);
    CheckMap("http:www", NULL);

    char pc[512];
    Check(sk8pc::PcAssetName("data\\content\\textures\\cubemap.RX2", pc, sizeof(pc)) &&
              !strcmp(pc, "data\\content\\textures\\cubemap.rw4"),
          "PcAssetName .RX2 -> .rw4");
    Check(sk8pc::PcAssetName("BAM.xss", pc, sizeof(pc)) && !strcmp(pc, "BAM.css"), "PcAssetName .xss -> .css");
    Check(!sk8pc::PcAssetName("render.big", pc, sizeof(pc)), "PcAssetName leaves .big alone");

    // File guard: a console path written with plain fopen lands under the data root, never on
    // the host's D: drive; a host path outside the game's directories is refused.
    {
        typedef DWORD(WINAPI * GetAttrFn)(LPCWSTR);
        // The real function (the executable's import of it is routed through the guard).
        GetAttrFn realAttr = (GetAttrFn)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetFileAttributesW");
        char name[64];
        snprintf(name, sizeof(name), "sk8pc_guard_%lu.txt", GetCurrentProcessId());
        char xbox[128];
        snprintf(xbox, sizeof(xbox), "d:\\%s", name);
        wchar_t hostD[128];
        swprintf(hostD, 128, L"D:\\sk8pc_guard_%lu.txt", GetCurrentProcessId());
        const bool hostBefore = realAttr(hostD) != INVALID_FILE_ATTRIBUTES;
        FILE* f = fopen(xbox, "w");
        if (f)
        {
            fputs("guard\n", f);
            fclose(f);
        }
        char mapped[1024];
        snprintf(mapped, sizeof(mapped), "%s\\%s", sk8pc::GetDataRoot(), name);
        wchar_t wmapped[1024];
        sk8pc::Utf8ToWide(mapped, wmapped, 1024);
        Check(f != NULL && realAttr(wmapped) != INVALID_FILE_ATTRIBUTES, "fopen(\"d:\\sk8pc_guard_<pid>.txt\", \"w\") lands under the data root");
        Check(!hostBefore && realAttr(hostD) == INVALID_FILE_ATTRIBUTES, "no file on the host's D: drive");
        Check(remove(xbox) == 0 && realAttr(wmapped) == INVALID_FILE_ATTRIBUTES, "remove(\"d:\\...\") removes the mapped file");

        HANDLE hf = CreateFileA("game:\\sk8pc_guard_cf.txt", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        Check(hf != INVALID_HANDLE_VALUE, "CreateFileA(\"game:\\...\") opens under the data root");
        if (hf != INVALID_HANDLE_VALUE)
        {
            CloseHandle(hf);
            DeleteFileA("game:\\sk8pc_guard_cf.txt");
        }

        wchar_t temp[MAX_PATH], outside[MAX_PATH + 64];
        GetTempPathW(MAX_PATH, temp);
        swprintf(outside, MAX_PATH + 64, L"%ssk8pc_guard_outside_%lu.txt", temp, GetCurrentProcessId());
        FILE* o = _wfopen(outside, L"w");
        if (o)
            fclose(o);
        Check(o == NULL && realAttr(outside) == INVALID_FILE_ATTRIBUTES, "write outside the game's directories refused");
        Check(CreateFileW(L"C:\\Windows\\sk8pc_guard.txt", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL) ==
                  INVALID_HANDLE_VALUE && GetLastError() == ERROR_ACCESS_DENIED,
              "write into the Windows directory refused");
        Check(GetFileAttributesW(L"C:\\Windows\\System32\\kernel32.dll") != INVALID_FILE_ATTRIBUTES,
              "reads in the Windows directory pass");
        Check(fopen("net:\\remote\\x.txt", "r") == NULL, "unmapped device refused");
        Check(fopen("d:\\..\\..\\..\\sk8pc_escape.txt", "w") == NULL, "d:\\..\\.. escape refused");
        sk8pc::Logf("[test] file guard: %u mapped, %u refused\n", sk8pc::FsGuardMappedCount(), sk8pc::FsGuardRefusedCount());
    }

    unsigned w = 0, h = 0, gen = 0;
    sk8pc::GetGameWindowSize(&w, &h, &gen);
    Check(sk8pc::GetGameWindow() != nullptr && w > 0 && h > 0, "window created");
    Check(sk8pc::IsWindowThread(), "main thread owns the window");

    // 60 Hz pacing like PCExecutionMan::timerThread (period minus the average error).
    HANDLE timer = CreateWaitableTimerExW(NULL, NULL,
                                          CREATE_WAITABLE_TIMER_MANUAL_RESET | CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                          TIMER_ALL_ACCESS);
    const bool highRes = timer != NULL;
    if (!timer)
        timer = CreateWaitableTimer(NULL, TRUE, NULL);
    const LONGLONG period = 10000000 / 60;
    LONGLONG requested = period;
    LONGLONG errors[60] = {0};
    int idx = 0;
    LARGE_INTEGER freq, t0, last;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);
    last = t0;
    LARGE_INTEGER due;
    due.QuadPart = -requested;
    SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE);
    double worst = 0;
    // The first frames include the window's first paint and the error average filling up.
    const int kWarmup = frames > 40 ? 10 : 0;
    LARGE_INTEGER warm = t0;
    sk8pc::PadState pad = {};
    bool anyPad = false;
    for (int f = 0; f < frames && !sk8pc::IsCloseRequested(); ++f)
    {
        sk8pc::WaitPumpingMessages(timer, ~0u);
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        const LONGLONG frame = (now.QuadPart - last.QuadPart) * 10000000 / freq.QuadPart;
        last = now;
        if (f == kWarmup)
            warm = now;
        if (f > 0 && frame / 10000.0 > worst)
            worst = frame / 10000.0;
        errors[idx] = frame - requested;
        idx = (idx + 1) % 60;
        LONGLONG avg = 0;
        for (LONGLONG e : errors)
            avg += e;
        avg /= 60;
        requested = period - avg;
        if (requested < period / 4)
            requested = period / 4;
        due.QuadPart = -requested;
        SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE);
        for (unsigned u = 0; u < sk8pc::kMaxPads; ++u)
            if (sk8pc::InputGetPad(u, &pad) && (pad.buttons || pad.thumbLX || pad.thumbLY))
                anyPad = true;
    }
    LARGE_INTEGER end;
    QueryPerformanceCounter(&end);
    const double seconds = double(end.QuadPart - warm.QuadPart) / double(freq.QuadPart);
    const double hz = (frames - kWarmup) / seconds;
    sk8pc::Logf("[test] %d frames (after warm-up) in %.3f s = %.2f Hz (%s timer), longest frame %.2f ms\n", frames - kWarmup, seconds, hz,
                highRes ? "high-resolution" : "normal", worst);
    Check(hz > 58.5 && hz < 61.5, "main loop pacing at 60 Hz");
    sk8pc::Logf("[test] user 0: %s\n", sk8pc::InputGetPad(0, &pad) ? "a pad" : "no pad (controllers only)");
    sk8pc::Logf("[test] input seen during the run: %s\n", anyPad ? "yes" : "no");
    CloseHandle(timer);

    if (crash)
    {
        sk8pc::Log("[test] provoking an access violation\n");
        volatile int* p = (volatile int*)(uintptr_t)0x10;
        *p = 1;
    }

    sk8pc::Logf("[test] %s (%d failures)\n", gFailures ? "FAILED" : "passed", gFailures);
    sk8pc::PlatformShutdown();
    return gFailures ? 1 : 0;
}
