// input_sdl.cpp - pads through SDL3's gamepad API (input_internal.h).
//
// Every pad SDL knows: DualSense / DualShock 4 (HIDAPI drivers, USB and Bluetooth with the
// enhanced reports that rumble needs, player-number LEDs, light bar), Switch Pro / Joy-Cons,
// Xbox pads, and generic pads through SDL's built-in database plus gamecontrollerdb.txt
// (sdl_mappings_file).  Hot-plug: a pad gets the first user slot that neither this driver nor
// XInput uses, and moves when XInput later shows up at its slot.
//
// Button mapping, trigger / stick conversion and the HIDAPI hints follow rexglue's
// src/input/sdl/sdl_input_driver.cpp (Xenia, Copyright 2020 Ben Vanik, BSD licence; ReXGlue
// modifications Tom Clay 2026; THIRD_PARTY/README.md).  The threading differs: here SDL lives on
// one thread of its own (init, event pump, state reads, rumble), which needs no window and no UI
// thread; the game reads a copy of the state under a lock.  Rumble is held (the game calls
// XInputSetState only when its motor speeds change) and refreshed every second with a 2 s
// duration, so a hung process stops shaking the pad soon.
#include "input_internal.h"
#include "sk8pc/log.h"

#if defined(SK8_HAVE_SDL3)

#include <xinputdefs.h>

// The Linux build compiles the platform layer with the game's MSVC identity (_MSC_VER, docs/linux_port.md), which
// would send SDL's headers down their MSVC path (<sal.h>, MSVC intrinsics): hide it from them.
#if defined(SK8_POSIX)
#pragma push_macro("_MSC_VER")
#undef _MSC_VER
#endif
#include <SDL3/SDL.h>
#if defined(SK8_POSIX)
#pragma pop_macro("_MSC_VER")
#endif

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <math.h>
#include <mutex>
#include <stdio.h>
#include <string.h>
#include <thread>

namespace sk8pc {
namespace input {

namespace {

const char* TypeName(SDL_GamepadType t)
{
    switch (t)
    {
        case SDL_GAMEPAD_TYPE_STANDARD: return "generic";
        case SDL_GAMEPAD_TYPE_XBOX360: return "Xbox 360";
        case SDL_GAMEPAD_TYPE_XBOXONE: return "Xbox One";
        case SDL_GAMEPAD_TYPE_PS3: return "PS3";
        case SDL_GAMEPAD_TYPE_PS4: return "PS4";
        case SDL_GAMEPAD_TYPE_PS5: return "PS5";
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO: return "Switch Pro";
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT: return "Joy-Con L";
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT: return "Joy-Con R";
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return "Joy-Con pair";
        case SDL_GAMEPAD_TYPE_GAMECUBE: return "GameCube";
        default: return "unknown";
    }
}

uint16_t AliasBits(ButtonAlias a)
{
    switch (a)
    {
        case kAliasBack: return XINPUT_GAMEPAD_BACK;
        case kAliasStart: return XINPUT_GAMEPAD_START;
        case kAliasGuide: return 0x0400;   // XINPUT_GAMEPAD_GUIDE (not in the public header)
        default: return 0;
    }
}

struct Pad
{
    SDL_Gamepad* gamepad;
    SDL_JoystickID id;
    PadState state;          // guarded by mLock
    char name[96];
    const char* type;
    bool playstation;        // DualShock 3 / 4, DualSense: PlayStation button prompts
    bool wireless;
    uint16_t wantLeft, wantRight;   // guarded by mLock (set by the game thread)
    uint16_t sentLeft, sentRight;   // SDL thread
    uint64_t sentUs;
};

class SdlDriver : public Driver
{
public:
    explicit SdlDriver(bool skipXboxPads) : mSkipXbox(skipXboxPads) { memset(mPads, 0, sizeof(mPads)); }

    const char* Name() const override { return "sdl"; }

    bool Init() override
    {
        mStop = false;
        mThread = std::thread([this] { Run(); });
        // SDL_Init enumerates every HID device and asks each for its strings; a device slow to
        // answer (seen: ~5 s per HidD_Get*String call, 20 s in all, with a DualSense on USB)
        // would hold up the game's start.  Wait briefly so a quick failure can still fall back
        // to XInput (backend=sdl); otherwise SDL finishes on its thread and its pads appear
        // (as hot-plugs) when it is ready.
        std::unique_lock<std::mutex> lock(mLock);
        if (!mInitCv.wait_for(lock, std::chrono::milliseconds(250), [this] { return mInitDone; }))
        {
            Log("[sk8pc] input: SDL still starting (HID enumeration): its pads appear when it is ready\n");
            return true;
        }
        if (!mInitOk)
        {
            lock.unlock();
            mThread.join();
            return false;
        }
        return true;
    }

    void Shutdown() override
    {
        if (!mThread.joinable())
            return;
        mStop = true;
        bool initDone;
        {
            std::lock_guard<std::mutex> lock(mLock);
            initDone = mInitDone;
        }
        // Still inside SDL_Init (a stalled HID device): do not hold up the exit for it.  The
        // driver object is never freed, so the thread finishes on its own.
        if (initDone)
            mThread.join();
        else
            mThread.detach();
    }

    bool GetState(unsigned user, PadState* s) override
    {
        if (user >= kMaxPads)
            return false;
        std::lock_guard<std::mutex> lock(mLock);
        if (!mPads[user].gamepad)
            return false;
        *s = mPads[user].state;
        return true;
    }

    bool SetVibration(unsigned user, uint16_t l, uint16_t r) override
    {
        if (user >= kMaxPads)
            return false;
        std::lock_guard<std::mutex> lock(mLock);
        if (!mPads[user].gamepad)
            return false;
        mPads[user].wantLeft = l;
        mPads[user].wantRight = r;
        return true;   // sent by the SDL thread within a few ms
    }

    void Describe(unsigned user, char* out, size_t n) override
    {
        if (user >= kMaxPads || !n)
            return;
        std::lock_guard<std::mutex> lock(mLock);
        const Pad& p = mPads[user];
        if (p.gamepad)
            snprintf(out, n, "%s (%s%s)", p.name, p.type, p.wireless ? ", wireless" : "");
    }

    bool HasPad(unsigned user) const override
    {
        return user < kMaxPads && mHasPad[user].load();
    }

    int PromptStyleOf(unsigned user) override
    {
        if (user >= kMaxPads)
            return -1;
        std::lock_guard<std::mutex> lock(mLock);
        if (!mPads[user].gamepad)
            return -1;
        return mPads[user].playstation ? kPromptStylePlayStation : kPromptStyleXbox;
    }

private:
    void Run()
    {
        // As the sk83 build (and Xenia): SDL must not change the process timer resolution, the
        // PlayStation HIDAPI drivers with enhanced reports (Bluetooth pads only rumble in that
        // mode) and their player LEDs, and events with no SDL window focused.
        SDL_SetHintWithPriority(SDL_HINT_TIMER_RESOLUTION, "0", SDL_HINT_OVERRIDE);
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5, "1");
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS4, "1");
        SDL_SetHint(SDL_HINT_JOYSTICK_ENHANCED_REPORTS, "1");
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5_PLAYER_LED, GetSettings().sdlPlayerLeds ? "1" : "0");
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");

        const uint64_t t0 = NowMicros();
        const bool ok = SDL_Init(SDL_INIT_GAMEPAD);
        const unsigned ms = (unsigned)((NowMicros() - t0) / 1000u);
        if (!ok)
            Logf("[sk8pc] input: SDL %d.%d.%d: SDL_Init(GAMEPAD) failed: %s\n", SDL_MAJOR_VERSION,
                 SDL_MINOR_VERSION, SDL_MICRO_VERSION, SDL_GetError());
        else
        {
            Logf("[sk8pc] input: SDL %d.%d.%d gamepads%s (started in %u ms on its thread)\n", SDL_MAJOR_VERSION,
                 SDL_MINOR_VERSION, SDL_MICRO_VERSION, mSkipXbox ? " (Xbox pads left to XInput)" : "", ms);
            LoadMappings();
        }
        {
            std::lock_guard<std::mutex> lock(mLock);
            mInitOk = ok;
            mInitDone = true;
        }
        mInitCv.notify_all();
        if (!ok || mStop.load())
        {
            if (ok)
                SDL_Quit();
            return;
        }

        uint64_t nextSlotCheck = 0;
        while (!mStop.load())
        {
            SDL_PumpEvents();
            SDL_Event e;
            while (SDL_PollEvent(&e))
            {
                if (e.type == SDL_EVENT_GAMEPAD_ADDED)
                    OnAdded(e.gdevice.which);
                else if (e.type == SDL_EVENT_GAMEPAD_REMOVED)
                    OnRemoved(e.gdevice.which);
            }
            ReadStates();
            UpdateRumble();
            const uint64_t now = NowMicros();
            if (now >= nextSlotCheck)
            {
                nextSlotCheck = now + 1000000;
                ResolveSlotClashes();
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }

        for (unsigned i = 0; i < kMaxPads; ++i)
            if (mPads[i].gamepad)
            {
                SDL_RumbleGamepad(mPads[i].gamepad, 0, 0, 0);
                SDL_CloseGamepad(mPads[i].gamepad);
                std::lock_guard<std::mutex> lock(mLock);
                mPads[i].gamepad = NULL;
                mHasPad[i] = false;
            }
        SDL_Quit();
    }

    void LoadMappings()
    {
        const char* file = GetSettings().sdlMappingsFile;
        if (!file[0])
            return;
        const bool absolute = file[0] == '/' || file[0] == '\\' || (file[0] && file[1] == ':');
        char tried[2][600];
        int n = 0;
        if (absolute)
            snprintf(tried[n++], sizeof(tried[0]), "%s", file);
        else
        {
            if (ExeDir()[0])
                snprintf(tried[n++], sizeof(tried[0]), "%s/%s", ExeDir(), file);
            if (ConfigDir()[0])
                snprintf(tried[n++], sizeof(tried[0]), "%s/%s", ConfigDir(), file);
        }
        for (int i = 0; i < n; ++i)
        {
            const int count = SDL_AddGamepadMappingsFromFile(tried[i]);
            if (count >= 0)
            {
                Logf("[sk8pc] input: SDL: %d controller mappings from %s\n", count, tried[i]);
                return;
            }
        }
        Logf("[sk8pc] input: SDL: no %s (next to the executable or input.ini): SDL's built-in pad "
             "database only\n", file);
    }

    int PickSlot(SDL_JoystickID id)
    {
        // The slot SDL remembers for the pad (player index), else the first one free here and
        // at XInput, else the first one free here.
        const int preferred = SDL_GetGamepadPlayerIndexForID(id);
        if (preferred >= 0 && preferred < kMaxPads && !mPads[preferred].gamepad &&
            !UserTakenByOtherDriver(this, (unsigned)preferred))
            return preferred;
        for (int i = 0; i < kMaxPads; ++i)
            if (!mPads[i].gamepad && !UserTakenByOtherDriver(this, (unsigned)i))
                return i;
        for (int i = 0; i < kMaxPads; ++i)
            if (!mPads[i].gamepad)
                return i;
        return -1;
    }

    void ApplyLeds(Pad& p, int slot)
    {
        const Settings& s = GetSettings();
        SDL_SetGamepadPlayerIndex(p.gamepad, s.sdlPlayerLeds ? slot : -1);
        static const uint8_t kPlayerColours[kMaxPads][3] = {
            {0x00, 0x30, 0xFF}, {0xFF, 0x10, 0x10}, {0x10, 0xD0, 0x10}, {0xFF, 0x30, 0xB0}};
        if (!strcmp(s.sdlLightbar, "off"))
            SDL_SetGamepadLED(p.gamepad, 0, 0, 0);
        else if (!strcmp(s.sdlLightbar, "player"))
            SDL_SetGamepadLED(p.gamepad, kPlayerColours[slot][0], kPlayerColours[slot][1], kPlayerColours[slot][2]);
        else
        {
            unsigned rgb = 0;
            sscanf(s.sdlLightbar, "%6x", &rgb);
            SDL_SetGamepadLED(p.gamepad, (uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb);
        }
    }

    void OnAdded(SDL_JoystickID id)
    {
        for (unsigned i = 0; i < kMaxPads; ++i)
            if (mPads[i].gamepad && mPads[i].id == id)
                return;   // already open (initial enumeration)
        const SDL_GamepadType type = SDL_GetGamepadTypeForID(id);
        const char* name = SDL_GetGamepadNameForID(id);
        if (mSkipXbox && (type == SDL_GAMEPAD_TYPE_XBOX360 || type == SDL_GAMEPAD_TYPE_XBOXONE))
        {
            Logf("[sk8pc] input: SDL: %s (%s) left to XInput\n", name ? name : "pad", TypeName(type));
            return;
        }
        const int slot = PickSlot(id);
        if (slot < 0)
        {
            Logf("[sk8pc] input: SDL: %s ignored: four pads already\n", name ? name : "pad");
            return;
        }
        SDL_Gamepad* gp = SDL_OpenGamepad(id);
        if (!gp)
        {
            Logf("[sk8pc] input: SDL: opening %s failed: %s\n", name ? name : "pad", SDL_GetError());
            return;
        }
        Pad p;
        memset(&p, 0, sizeof(p));
        p.gamepad = gp;
        p.id = id;
        snprintf(p.name, sizeof(p.name), "%s", SDL_GetGamepadName(gp) ? SDL_GetGamepadName(gp) : "pad");
        p.type = TypeName(SDL_GetGamepadType(gp));
        {
            const SDL_GamepadType t = SDL_GetGamepadType(gp);
            p.playstation = t == SDL_GAMEPAD_TYPE_PS3 || t == SDL_GAMEPAD_TYPE_PS4 || t == SDL_GAMEPAD_TYPE_PS5;
        }
        p.wireless = SDL_GetGamepadConnectionState(gp) == SDL_JOYSTICK_CONNECTION_WIRELESS;
        ApplyLeds(p, slot);
        {
            std::lock_guard<std::mutex> lock(mLock);
            mPads[slot] = p;
            mHasPad[slot] = true;
        }
        Logf("[sk8pc] input: SDL pad connected at user %d: %s (%s, %s, VID %04X PID %04X)\n", slot, p.name,
             p.type, p.wireless ? "wireless" : "wired", SDL_GetGamepadVendor(gp), SDL_GetGamepadProduct(gp));
    }

    void OnRemoved(SDL_JoystickID id)
    {
        for (unsigned i = 0; i < kMaxPads; ++i)
        {
            if (!mPads[i].gamepad || mPads[i].id != id)
                continue;
            SDL_Gamepad* gp = mPads[i].gamepad;
            Logf("[sk8pc] input: SDL pad disconnected from user %u: %s\n", i, mPads[i].name);
            {
                std::lock_guard<std::mutex> lock(mLock);
                memset(&mPads[i], 0, sizeof(mPads[i]));
                mHasPad[i] = false;
            }
            SDL_CloseGamepad(gp);
            return;
        }
    }

    // An Xbox pad that XInput put at the slot of one of ours: ours moves to a free slot.
    void ResolveSlotClashes()
    {
        for (int i = 0; i < kMaxPads; ++i)
        {
            if (!mPads[i].gamepad || !UserTakenByOtherDriver(this, (unsigned)i))
                continue;
            int to = -1;
            for (int j = 0; j < kMaxPads && to < 0; ++j)
                if (!mPads[j].gamepad && !UserTakenByOtherDriver(this, (unsigned)j))
                    to = j;
            if (to < 0)
                return;
            {
                std::lock_guard<std::mutex> lock(mLock);
                mPads[to] = mPads[i];
                memset(&mPads[i], 0, sizeof(mPads[i]));
                mHasPad[i] = false;
                mHasPad[to] = true;
            }
            ApplyLeds(mPads[to], to);
            Logf("[sk8pc] input: SDL pad %s moved from user %d to %d (XInput pad at %d)\n", mPads[to].name, i, to, i);
        }
    }

    int16_t Axis(SDL_Gamepad* gp, SDL_GamepadAxis a)
    {
        return (int16_t)SDL_GetGamepadAxis(gp, a);
    }

    void ReadStates()
    {
        // In SDL_GamepadButton order: the 15 standard buttons, MISC1, the four paddles,
        // TOUCHPAD, MISC2..6.  0 = nothing.
        const Settings& s = GetSettings();
        const uint16_t guide = AliasBits(s.guideButton);
        const uint16_t kMap[SDL_GAMEPAD_BUTTON_COUNT] = {
            XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_Y,
            XINPUT_GAMEPAD_BACK, guide, XINPUT_GAMEPAD_START,
            XINPUT_GAMEPAD_LEFT_THUMB, XINPUT_GAMEPAD_RIGHT_THUMB,
            XINPUT_GAMEPAD_LEFT_SHOULDER, XINPUT_GAMEPAD_RIGHT_SHOULDER,
            XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_RIGHT,
            guide,                                    // MISC1 (Xbox Share, PS mic, Switch capture)
            XINPUT_GAMEPAD_Y, XINPUT_GAMEPAD_B,       // paddles (Elite P1 / P3 ...), as rexglue
            XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_A,
            AliasBits(s.touchpadButton),              // PS touchpad click: Back by default
            0, 0, 0, 0, 0,
        };
        const float dz = (float)s.deadzonePercent / 100.0f;
        for (unsigned i = 0; i < kMaxPads; ++i)
        {
            SDL_Gamepad* gp = mPads[i].gamepad;
            if (!gp)
                continue;
            PadState st;
            memset(&st, 0, sizeof(st));
            for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b)
                if (kMap[b] && SDL_GetGamepadButton(gp, (SDL_GamepadButton)b))
                    st.buttons |= kMap[b];
            // Triggers 0..32767 -> 0..255; Y axes are down-positive in SDL, up-positive in
            // XInput (~v maps -32768..32767 onto 32767..-32768).
            const int lt = Axis(gp, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
            const int rt = Axis(gp, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
            st.leftTrigger = (uint8_t)(lt > 0 ? lt >> 7 : 0);
            st.rightTrigger = (uint8_t)(rt > 0 ? rt >> 7 : 0);
            st.thumbLX = Axis(gp, SDL_GAMEPAD_AXIS_LEFTX);
            st.thumbLY = (int16_t)~Axis(gp, SDL_GAMEPAD_AXIS_LEFTY);
            st.thumbRX = Axis(gp, SDL_GAMEPAD_AXIS_RIGHTX);
            st.thumbRY = (int16_t)~Axis(gp, SDL_GAMEPAD_AXIS_RIGHTY);
            if (dz > 0.0f)
            {
                DeadZone(&st.thumbLX, &st.thumbLY, dz);
                DeadZone(&st.thumbRX, &st.thumbRY, dz);
            }
            std::lock_guard<std::mutex> lock(mLock);
            mPads[i].state = st;
        }
    }

    static void DeadZone(int16_t* x, int16_t* y, float dz)
    {
        const float fx = *x / 32767.0f, fy = *y / 32767.0f;
        const float m = sqrtf(fx * fx + fy * fy);
        if (m <= dz)
        {
            *x = *y = 0;
            return;
        }
        const float scale = (m > 1.0f ? 1.0f : m - dz) / (1.0f - dz) / m;
        auto clamp = [](float v) -> int16_t { return (int16_t)(v > 32767.0f ? 32767 : v < -32768.0f ? -32768 : (int)v); };
        *x = clamp(fx * scale * 32767.0f);
        *y = clamp(fy * scale * 32767.0f);
    }

    void UpdateRumble()
    {
        const uint64_t now = NowMicros();
        for (unsigned i = 0; i < kMaxPads; ++i)
        {
            Pad& p = mPads[i];
            if (!p.gamepad)
                continue;
            uint16_t l, r;
            {
                std::lock_guard<std::mutex> lock(mLock);
                l = p.wantLeft;
                r = p.wantRight;
            }
            const bool changed = l != p.sentLeft || r != p.sentRight;
            const bool refresh = (l || r) && now - p.sentUs > 1000000;
            if (!changed && !refresh)
                continue;
            // XInput's left motor is the heavy low-frequency one, as SDL's first argument.
            SDL_RumbleGamepad(p.gamepad, l, r, (l || r) ? 2000 : 0);
            p.sentLeft = l;
            p.sentRight = r;
            p.sentUs = now;
        }
    }

    const bool mSkipXbox;
    std::thread mThread;
    std::atomic<bool> mStop{false};
    std::mutex mLock;
    std::condition_variable mInitCv;
    bool mInitDone = false;
    bool mInitOk = false;
    Pad mPads[kMaxPads];
    std::atomic<bool> mHasPad[kMaxPads] = {};
};

} // namespace

Driver* CreateSdlDriver(bool skipXboxPads)
{
    return new SdlDriver(skipXboxPads);
}

} // namespace input
} // namespace sk8pc

#else

namespace sk8pc {
namespace input {
Driver* CreateSdlDriver(bool)
{
    sk8pc::Log("[sk8pc] input: built without SDL3 (SK8_INPUT_SDL3): no SDL pads\n");
    return nullptr;
}
} // namespace input
} // namespace sk8pc

#endif
