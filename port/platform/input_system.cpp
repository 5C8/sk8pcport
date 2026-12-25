// input_system.cpp - the input system: drivers merged into the game's four user slots.
//
// Adapted from rexglue's src/input/input_system.cpp (Xenia, Copyright 2013 Ben Vanik, BSD
// licence; ReXGlue modifications Tom Clay 2026; the notice is in THIRD_PARTY/README.md): every
// driver is asked for the user index, the answers are merged (buttons OR'ed, the larger trigger,
// the larger deflection per stick axis), an unfocused window sees connected pads with nothing
// pressed, vibration is filtered (minimum motor speed, on / off) before it reaches the pads.
// Unlike the SDK the packet number is kept here (it changes exactly when the merged state does,
// whatever the drivers count) and vibration is re-sent on focus changes, because the game only
// calls XInputSetState when its motor speeds change.
#include "input_internal.h"
#include "sk8pc/log.h"
#include "sk8pc/window.h"

#include <atomic>
#include <chrono>
#include <mutex>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace sk8pc {
namespace input {

namespace {

enum { kMaxDrivers = 6 };
Driver* gDrivers[kMaxDrivers];
unsigned gDriverCount = 0;
// Guards gDrivers / gDriverCount against a live backend change (RestartDrivers). Recursive: a driver's own
// GetState may ask UserTakenByOtherDriver. Order: gDriversLock, then gTrackLock.
std::recursive_mutex gDriversLock;
std::atomic<bool> gReady{false};
char gDriverNames[96] = "";
char gExeDir[520] = "";
char gConfigDir[520] = "";

struct UserTrack
{
    PadState last;
    uint32_t packet;
    bool connected;
    uint16_t wantLeft, wantRight;   // the game's motor speeds
    uint16_t sentLeft, sentRight;   // what the pads were last given
    bool sentValid;
};

std::mutex gTrackLock;
UserTrack gTrack[kMaxPads];
bool gWasActive = false;

// Button prompts (GetPromptStyle): each driver's last state per user (to see a pad being used), and the style of
// the pad used last (-1: none used or found yet). gDriverLast is guarded by gDriversLock.
PadState gDriverLast[kMaxDrivers][kMaxPads];
std::atomic<int> gAutoStyle{-1};
std::atomic<bool> gAutoStyleFromUse{false};

bool PastHalf(int16_t v)
{
    return v > 16384 || v < -16384;
}

// A button newly pressed, a trigger newly pulled past half way or a stick newly pushed past half way.
bool PadUsed(const PadState& now, const PadState& before)
{
    if (now.buttons & ~before.buttons)
        return true;
    if ((now.leftTrigger > 128 && before.leftTrigger <= 128) || (now.rightTrigger > 128 && before.rightTrigger <= 128))
        return true;
    return (PastHalf(now.thumbLX) && !PastHalf(before.thumbLX)) || (PastHalf(now.thumbLY) && !PastHalf(before.thumbLY)) ||
           (PastHalf(now.thumbRX) && !PastHalf(before.thumbRX)) || (PastHalf(now.thumbRY) && !PastHalf(before.thumbRY));
}

// gDriversLock held. used: the pad was just used (else it was only seen: counts while none was used yet).
void NotePadStyle(unsigned driver, unsigned user, bool used)
{
    if (!used && gAutoStyleFromUse.load())
        return;
    const int style = gDrivers[driver]->PromptStyleOf(user);
    if (style < 0)
        return;
    if (used)
        gAutoStyleFromUse = true;
    const int before = gAutoStyle.exchange(style);
    if (before != style)
        Logf("[sk8pc] input: button prompts follow %s user %u (%s): %s\n", gDrivers[driver]->Name(), user,
             used ? "used" : "found", style == kPromptStylePlayStation ? "PlayStation" : "Xbox");
}

int16_t LargerAxis(int16_t a, int16_t b)
{
    return (a < 0 ? -(int)a : (int)a) >= (b < 0 ? -(int)b : (int)b) ? a : b;
}

void Merge(PadState* into, const PadState& s)
{
    into->buttons = (uint16_t)(into->buttons | s.buttons);
    into->leftTrigger = into->leftTrigger > s.leftTrigger ? into->leftTrigger : s.leftTrigger;
    into->rightTrigger = into->rightTrigger > s.rightTrigger ? into->rightTrigger : s.rightTrigger;
    into->thumbLX = LargerAxis(into->thumbLX, s.thumbLX);
    into->thumbLY = LargerAxis(into->thumbLY, s.thumbLY);
    into->thumbRX = LargerAxis(into->thumbRX, s.thumbRX);
    into->thumbRY = LargerAxis(into->thumbRY, s.thumbRY);
}

bool SameState(const PadState& a, const PadState& b)
{
    return a.buttons == b.buttons && a.leftTrigger == b.leftTrigger && a.rightTrigger == b.rightTrigger &&
           a.thumbLX == b.thumbLX && a.thumbLY == b.thumbLY && a.thumbRX == b.thumbRX && a.thumbRY == b.thumbRY;
}

// Whether physical pads drive the game now (the window is focused, or background input is on).
bool PadsActive()
{
    return GetSettings().backgroundInput || IsGameWindowFocused();
}

uint16_t FilterMotor(uint16_t speed)
{
    const Settings& s = GetSettings();
    if (!s.rumble)
        return 0;
    unsigned v = (unsigned)speed * s.rumbleStrength / 100u;
    if (v > 0xFFFF)
        v = 0xFFFF;
    return v >= s.rumbleMinSpeed ? (uint16_t)v : 0;
}

// gTrackLock held.
void SendVibrationLocked(unsigned user, bool active)
{
    UserTrack& t = gTrack[user];
    const uint16_t l = active ? FilterMotor(t.wantLeft) : 0;
    const uint16_t r = active ? FilterMotor(t.wantRight) : 0;
    if (t.sentValid && l == t.sentLeft && r == t.sentRight)
        return;
    t.sentLeft = l;
    t.sentRight = r;
    t.sentValid = true;
    for (unsigned i = 0; i < gDriverCount; ++i)
        gDrivers[i]->SetVibration(user, l, r);
}

void AddDriver(Driver* d)
{
    if (!d)
        return;
    if (gDriverCount >= kMaxDrivers || !d->Init())
    {
        delete d;
        return;
    }
    gDrivers[gDriverCount++] = d;
    snprintf(gDriverNames + strlen(gDriverNames), sizeof(gDriverNames) - strlen(gDriverNames), "%s%s",
             gDriverNames[0] ? " " : "", d->Name());
}

void DirName(const char* path, char* out, size_t n)
{
    snprintf(out, n, "%s", path ? path : "");
    char* slash = NULL;
    for (char* p = out; *p; ++p)
        if (*p == '\\' || *p == '/')
            slash = p;
    if (slash)
        *slash = 0;
    else
        out[0] = 0;
}

// TEST --autopress: the scripted presses (input.cpp) as a driver of their own on the keyboard's
// user, read even while the window is not focused.
class AutoPressDriver : public Driver
{
public:
    const char* Name() const override { return "autopress"; }
    bool Init() override { return AutoPressConfigured(); }
    void Shutdown() override {}
    bool GetState(unsigned user, PadState* s) override
    {
        if (user != kKeyboardUser)
            return false;
        memset(s, 0, sizeof(*s));
        AutoPressSample(s);
        return true;
    }
    bool SetVibration(unsigned, uint16_t, uint16_t) override { return false; }
    void Describe(unsigned user, char* out, size_t n) override
    {
        if (user == kKeyboardUser && n)
            snprintf(out, n, "TEST scripted presses");
    }
    bool IgnoresFocus() const override { return true; }
};

} // namespace

Driver* CreateAutoPressDriver()
{
    return new AutoPressDriver();
}

bool UserTakenByOtherDriver(const Driver* self, unsigned user)
{
    std::lock_guard<std::recursive_mutex> drivers(gDriversLock);
    for (unsigned i = 0; i < gDriverCount; ++i)
        if (gDrivers[i] != self && gDrivers[i]->HasPad(user))
            return true;
    return false;
}

const char* ExeDir()
{
    return gExeDir;
}

const char* ConfigDir()
{
    return gConfigDir;
}

uint64_t NowMicros()
{
    return (uint64_t)std::chrono::duration_cast<std::chrono::microseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

} // namespace input

using namespace input;

void InputInit(const InputConfig& config)
{
    snprintf(gExeDir, sizeof(gExeDir), "%s", config.exeDir ? config.exeDir : "");
    DirName(config.configFile, gConfigDir, sizeof(gConfigDir));
    LoadSettings(config.configFile, config.overrides, config.exeDir);
    KeysReset();
    AutoPressInit(config.autopress);
    AutoTypeInit();   // TEST SK8_AUTOTYPE
    memset(gTrack, 0, sizeof(gTrack));

    CreateDrivers();
    gReady = true;
    const Settings& s = GetSettings();
    static const char* const kBackendNames[] = {"auto", "sdl", "xinput"};
    Logf("[sk8pc] input: backend %s, drivers: %s; rumble %s (%u%%), background input %s\n",
         kBackendNames[s.backend], gDriverNames[0] ? gDriverNames : "(none)", s.rumble ? "on" : "off",
         s.rumbleStrength, s.backgroundInput ? "on" : "off");
}

namespace input {

// The drivers of the backend in the settings (gDriversLock held or not yet shared).
void CreateDrivers()
{
    std::lock_guard<std::recursive_mutex> lock(gDriversLock);
    const Settings& s = GetSettings();
    Backend backend = s.backend;
    bool xinput = false;
    switch (backend)
    {
        case kBackendAuto:
#if defined(_WIN32)
            if (!s.sdlXboxPads)
            {
                AddDriver(CreateXInputDriver());
                xinput = gDriverCount > 0;
            }
#endif
            AddDriver(CreateSdlDriver(xinput));
            break;
        case kBackendSdl:
        {
            const unsigned before = gDriverCount;
            AddDriver(CreateSdlDriver(false));
            if (gDriverCount == before)
            {
                Log("[sk8pc] input: SDL unavailable: falling back to XInput\n");
                AddDriver(CreateXInputDriver());
            }
            break;
        }
        case kBackendXInput:
            AddDriver(CreateXInputDriver());
            break;
    }
    if (AutoPressConfigured())
        AddDriver(CreateAutoPressDriver());
}

// A live backend change (the options screens, InputSetSetting): the running drivers are taken out under the
// lock, shut down and deleted outside it (SDL joins its thread, which may ask UserTakenByOtherDriver), then the
// new backend's drivers start. The pads reconnect with fresh packet numbers.
void RestartDrivers()
{
    Driver* old[kMaxDrivers];
    unsigned oldCount = 0;
    {
        std::lock_guard<std::recursive_mutex> lock(gDriversLock);
        oldCount = gDriverCount;
        for (unsigned i = 0; i < oldCount; ++i)
            old[i] = gDrivers[i];
        gDriverCount = 0;
        gDriverNames[0] = 0;
        memset(gDriverLast, 0, sizeof(gDriverLast));
    }
    for (unsigned i = 0; i < oldCount; ++i)
    {
        for (unsigned u = 0; u < kMaxPads; ++u)
            old[i]->SetVibration(u, 0, 0);
        old[i]->Shutdown();
        delete old[i];
    }
    {
        std::lock_guard<std::mutex> track(gTrackLock);
        for (unsigned u = 0; u < kMaxPads; ++u)
            gTrack[u].sentValid = false;
    }
    CreateDrivers();
    Logf("[sk8pc] input: drivers restarted: %s\n", gDriverNames[0] ? gDriverNames : "(none)");
}

} // namespace input

void InputShutdown()
{
    if (!gReady.exchange(false))
        return;
    std::lock_guard<std::recursive_mutex> drivers(gDriversLock);
    for (unsigned u = 0; u < kMaxPads; ++u)
        for (unsigned i = 0; i < gDriverCount; ++i)
            gDrivers[i]->SetVibration(u, 0, 0);
    // The drivers stay allocated: the game's timer thread may still be sampling (it then sees
    // nothing connected once gReady is false).
    for (unsigned i = 0; i < gDriverCount; ++i)
        gDrivers[i]->Shutdown();
}

bool InputGetPad(unsigned user, PadState* state)
{
    if (user >= kMaxPads || !state || !gReady.load())
        return false;
    std::lock_guard<std::recursive_mutex> drivers(gDriversLock);
    const bool active = PadsActive();
    PadState merged;
    memset(&merged, 0, sizeof(merged));
    bool connected = false;
    for (unsigned i = 0; i < gDriverCount && !TestUnplugged(user); ++i)
    {
        PadState s;
        memset(&s, 0, sizeof(s));
        if (!gDrivers[i]->GetState(user, &s))
            continue;
        connected = true;
        // An unfocused window sees its pads connected with nothing pressed.
        if (!active && !gDrivers[i]->IgnoresFocus())
            continue;
        if (i < kMaxDrivers)
        {
            const bool used = PadUsed(s, gDriverLast[i][user]);
            gDriverLast[i][user] = s;
            if (used || gAutoStyle.load() < 0)
                NotePadStyle(i, user, used);
        }
        Merge(&merged, s);
    }

    std::lock_guard<std::mutex> lock(gTrackLock);
    UserTrack& t = gTrack[user];
    if (active != gWasActive)
    {
        gWasActive = active;
        for (unsigned u = 0; u < kMaxPads; ++u)
            SendVibrationLocked(u, active);
    }
    if (!connected)
    {
        if (t.connected)
        {
            t.connected = false;
            t.sentValid = false;
        }
        return false;
    }
    if (!t.connected || !SameState(merged, t.last))
        ++t.packet;   // XInput starts a newly connected pad with a fresh packet number too
    t.connected = true;
    t.last = merged;
    merged.packet = t.packet;
    *state = merged;
    return true;
}

void InputSetVibration(unsigned user, uint16_t leftMotor, uint16_t rightMotor)
{
    if (user >= kMaxPads || !gReady.load())
        return;
    std::lock_guard<std::recursive_mutex> drivers(gDriversLock);
    std::lock_guard<std::mutex> lock(gTrackLock);
    gTrack[user].wantLeft = leftMotor;
    gTrack[user].wantRight = rightMotor;
    SendVibrationLocked(user, PadsActive());
}

PromptStyle GetPromptStyle()
{
    // SK8_PROMPTS (tests: offscreen runs have no pad) overrides input.ini's button_prompts: xbox, playstation, or
    // playstation@<seconds> (Xbox until that many seconds after the first ask: the live switch).
    static double switchAt = -1.0;
    static const uint64_t startUs = NowMicros();
    static const int forced = [] {
        const char* e = getenv("SK8_PROMPTS");
        if (!e || !*e)
            return -1;
        if (!strncmp(e, "playstation@", 12))
        {
            switchAt = atof(e + 12);
            return (int)kPromptStylePlayStation;
        }
        if (!strcmp(e, "playstation") || !strcmp(e, "ps"))
            return (int)kPromptStylePlayStation;
        if (!strcmp(e, "xbox"))
            return (int)kPromptStyleXbox;
        return -1;
    }();
    if (forced >= 0)
    {
        if (switchAt >= 0.0 && (double)(NowMicros() - startUs) * 1e-6 < switchAt)
            return kPromptStyleXbox;
        return (PromptStyle)forced;
    }
    switch (GetSettings().buttonPrompts)
    {
        case kPromptsModeXbox: return kPromptStyleXbox;
        case kPromptsModePlayStation: return kPromptStylePlayStation;
        default: break;
    }
    const int s = gAutoStyle.load();
    return s == kPromptStylePlayStation ? kPromptStylePlayStation : kPromptStyleXbox;
}

const char* InputDriverNames()
{
    return gDriverNames;
}

void InputDescribeUser(unsigned user, char* out, size_t outSize)
{
    if (!out || !outSize)
        return;
    out[0] = 0;
    if (user >= kMaxPads)
        return;
    std::lock_guard<std::recursive_mutex> drivers(gDriversLock);
    for (unsigned i = 0; i < gDriverCount; ++i)
    {
        char d[160];
        d[0] = 0;
        gDrivers[i]->Describe(user, d, sizeof(d));
        if (!d[0])
            continue;
        const size_t n = strlen(out);
        snprintf(out + n, outSize - n, "%s%s: %s", n ? "; " : "", gDrivers[i]->Name(), d);
    }
}

} // namespace sk8pc
