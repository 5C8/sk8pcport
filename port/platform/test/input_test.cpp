// input_test.cpp - the input system outside the game (sk8pc_input_test, a console program).
//
//   sk8pc_input_test [--seconds N] [--rumble] [--selftest] [platform / input options]
//
// Starts the platform layer as pcmain does (options, input.ini, drivers, a small window: pads
// drive the users while it is focused), lists the drivers and what is connected at each user,
// then prints every user's state whenever it changes (and every pad plugged in or out) for N
// seconds (default 60; 0 = until the window is closed).
//
//   --rumble    while A / B is held on a pad, its left / right motor runs (through the same
//               InputSetVibration the game calls, so rumble_strength etc. apply)
//   --selftest  automated checks, no physical device needed: settings file written / parsed,
//               command-line overrides, --autopress through the system into user 0.
//               Exit code 0 = passed.  Run it with e.g.
//               --input-config <scratch>\input.ini --autopress A@0.3+300,RUP@0.8+200 --no-activate
//
// By default the log goes to <exe dir>\sk8pc_input_test.log (not the game's sk8pc.log) and there
// is no save device.
#include "sk8pc/input.h"
#include "sk8pc/log.h"
#include "sk8pc/options.h"
#include "sk8pc/platform.h"
#include "sk8pc/window.h"

#include <xinputdefs.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>

namespace {

int gFailures = 0;

void Check(bool ok, const char* what)
{
    printf("[test] %s: %s\n", ok ? "ok  " : "FAIL", what);
    sk8pc::Logf("[test] %s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++gFailures;
}

void FormatState(const sk8pc::PadState& s, char* out, size_t n)
{
    static const struct { uint16_t bit; const char* name; } kButtons[] = {
        {XINPUT_GAMEPAD_A, "A"}, {XINPUT_GAMEPAD_B, "B"}, {XINPUT_GAMEPAD_X, "X"}, {XINPUT_GAMEPAD_Y, "Y"},
        {XINPUT_GAMEPAD_LEFT_SHOULDER, "LB"}, {XINPUT_GAMEPAD_RIGHT_SHOULDER, "RB"},
        {XINPUT_GAMEPAD_LEFT_THUMB, "LS"}, {XINPUT_GAMEPAD_RIGHT_THUMB, "RS"},
        {XINPUT_GAMEPAD_BACK, "Back"}, {XINPUT_GAMEPAD_START, "Start"}, {0x0400, "Guide"},
        {XINPUT_GAMEPAD_DPAD_UP, "Up"}, {XINPUT_GAMEPAD_DPAD_DOWN, "Down"},
        {XINPUT_GAMEPAD_DPAD_LEFT, "Left"}, {XINPUT_GAMEPAD_DPAD_RIGHT, "Right"},
    };
    char buttons[128] = "";
    for (const auto& b : kButtons)
        if (s.buttons & b.bit)
            snprintf(buttons + strlen(buttons), sizeof(buttons) - strlen(buttons), "%s%s", buttons[0] ? "+" : "", b.name);
    snprintf(out, n, "L(%6d,%6d) R(%6d,%6d) LT %3u RT %3u  %s", s.thumbLX, s.thumbLY, s.thumbRX, s.thumbRY,
             s.leftTrigger, s.rightTrigger, buttons[0] ? buttons : "-");
}

bool Same(const sk8pc::PadState& a, const sk8pc::PadState& b)
{
    return a.buttons == b.buttons && a.leftTrigger == b.leftTrigger && a.rightTrigger == b.rightTrigger &&
           a.thumbLX == b.thumbLX && a.thumbLY == b.thumbLY && a.thumbRX == b.thumbRX && a.thumbRY == b.thumbRY;
}

} // namespace

int main(int argc, char** argv)
{
    double seconds = 60.0;
    bool rumble = false, selftest = false, haveLog = false, haveSaves = false;
    char** rest = (char**)calloc((size_t)argc + 8, sizeof(char*));
    int n = 0;
    rest[n++] = argv[0];
    for (int i = 1; i < argc; ++i)
    {
        if (!strcmp(argv[i], "--seconds") && i + 1 < argc)
            seconds = atof(argv[++i]);
        else if (!strcmp(argv[i], "--rumble"))
            rumble = true;
        else if (!strcmp(argv[i], "--selftest"))
            selftest = true;
        else
        {
            haveLog |= !strcmp(argv[i], "--log") || !strcmp(argv[i], "--no-log");
            haveSaves |= !strcmp(argv[i], "--saves") || !strcmp(argv[i], "--no-saves");
            rest[n++] = argv[i];
        }
    }
    char logPath[MAX_PATH] = "";
    if (!haveLog)
    {
        char exe[MAX_PATH];
        GetModuleFileNameA(NULL, exe, MAX_PATH);
        char* slash = strrchr(exe, '\\');
        if (slash)
            *slash = 0;
        snprintf(logPath, sizeof(logPath), "%s\\sk8pc_input_test.log", exe);
        rest[n++] = (char*)"--log";
        rest[n++] = logPath;
    }
    if (!haveSaves)
        rest[n++] = (char*)"--no-saves";
    rest[n++] = (char*)"--size";
    rest[n++] = (char*)"480x270";
    if (selftest && seconds == 60.0)
        seconds = 3.0;

    int gameArgc = 0;
    char** gameArgv = NULL;
    if (!sk8pc::PlatformStartup(n, rest, &gameArgc, &gameArgv))
    {
        fprintf(stderr, "PlatformStartup failed\n");
        return 2;
    }
    const sk8pc::Options& o = sk8pc::GetOptions();
    printf("input settings: %s\n", o.inputConfig[0] ? o.inputConfig : "(none: built-in defaults)");
    printf("drivers: %s\n", sk8pc::InputDriverNames()[0] ? sk8pc::InputDriverNames() : "(none)");

    if (selftest)
    {
        if (o.inputConfig[0])
        {
            FILE* f = fopen(o.inputConfig, "rb");
            Check(f != NULL, "input.ini exists (written with the defaults when missing)");
            if (f)
            {
                char head[64] = "";
                fread(head, 1, sizeof(head) - 1, f);
                fclose(f);
                Check(strstr(head, "Skate input settings") != NULL, "input.ini has the default header");
            }
        }
        Check(strstr(sk8pc::InputDriverNames(), "mnk") == NULL, "no keyboard + mouse driver");
        char what[256];
        sk8pc::InputDescribeUser(0, what, sizeof(what));
        printf("user 0: %s\n", what[0] ? what : "(nothing)");
        if (o.autopress[0])
        {
            sk8pc::PadState pad;
            Check(sk8pc::InputGetPad(0, &pad), "user 0 connected (autopress)");
            Check(strstr(what, "autopress") != NULL, "user 0 described as autopress");
        }
    }

    printf("users (Ctrl+C or close the window to stop):\n");
    char last[sk8pc::kMaxPads][256];
    memset(last, 0, sizeof(last));
    bool sawA = false, sawRUp = false, autopressSeen = o.autopress[0] != 0;
    uint32_t lastPacket = 0;
    bool packetChanged = false;
    sk8pc::PadState prev[sk8pc::kMaxPads];
    bool prevConnected[sk8pc::kMaxPads] = {};
    memset(prev, 0, sizeof(prev));
    const ULONGLONG start = GetTickCount64();
    while (sk8pc::PumpWindowMessages())
    {
        const double t = (GetTickCount64() - start) / 1000.0;
        if (seconds > 0 && t >= seconds)
            break;
        for (unsigned u = 0; u < sk8pc::kMaxPads; ++u)
        {
            sk8pc::PadState s;
            const bool connected = sk8pc::InputGetPad(u, &s);
            char desc[256];
            sk8pc::InputDescribeUser(u, desc, sizeof(desc));
            if (strcmp(desc, last[u]) != 0)
            {
                printf("%7.2f s  user %u: %s\n", t, u, desc[0] ? desc : "(nothing)");
                snprintf(last[u], sizeof(last[u]), "%s", desc);
            }
            if (!connected)
            {
                prevConnected[u] = false;
                continue;
            }
            if (!prevConnected[u] || !Same(s, prev[u]))
            {
                char line[256];
                FormatState(s, line, sizeof(line));
                printf("%7.2f s  user %u: packet %5u  %s\n", t, u, s.packet, line);
                if (u == 0)
                {
                    packetChanged |= prevConnected[u] && s.packet != lastPacket;
                    lastPacket = s.packet;
                }
            }
            if (u == 0 && (s.buttons & XINPUT_GAMEPAD_A))
                sawA = true;
            if (u == 0 && s.thumbRY > 30000)
                sawRUp = true;
            if (rumble)
                sk8pc::InputSetVibration(u, (s.buttons & XINPUT_GAMEPAD_A) ? 0xC000 : 0,
                                         (s.buttons & XINPUT_GAMEPAD_B) ? 0xC000 : 0);
            prev[u] = s;
            prevConnected[u] = true;
        }
        fflush(stdout);
        Sleep(8);
    }

    if (selftest && autopressSeen)
    {
        Check(sawA, "--autopress A reached user 0 through the input system");
        if (strstr(o.autopress, "RUP"))
            Check(sawRUp, "--autopress RUP reached user 0's right stick");
        Check(packetChanged, "the packet number changes with the state");
    }
    for (unsigned u = 0; u < sk8pc::kMaxPads; ++u)
        sk8pc::InputSetVibration(u, 0, 0);
    sk8pc::PlatformShutdown();
    if (selftest)
        printf("%s (%d failures)\n", gFailures ? "FAILED" : "passed", gFailures);
    return gFailures ? 1 : 0;
}
