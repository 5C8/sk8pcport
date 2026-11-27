// input_xinput.cpp - Xbox pads through XInput (Windows; input_internal.h).
//
// xinput1_4.dll (Windows 8+), then xinput1_3.dll / xinput9_1_0.dll, loaded at run time.  The
// backend "auto" pairs this driver with SDL: XInput serves the Xbox pads (and anything that
// presents itself as one, e.g. through Steam Input), SDL the rest.
#include "input_internal.h"
#include "sk8pc/log.h"

#if defined(_WIN32)

#include <xinputdefs.h>

#include <windows.h>

#include <atomic>
#include <string.h>

namespace sk8pc {
namespace input {

namespace {

typedef DWORD(WINAPI* XInputGetStateFn)(DWORD, XINPUT_STATE*);
typedef DWORD(WINAPI* XInputSetStateFn)(DWORD, XINPUT_VIBRATION*);

class XInputDriver : public Driver
{
public:
    const char* Name() const override { return "xinput"; }

    bool Init() override
    {
        static const wchar_t* const kDlls[] = {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"};
        for (const wchar_t* dll : kDlls)
        {
            HMODULE m = LoadLibraryW(dll);
            if (!m)
                continue;
            mGetState = (XInputGetStateFn)GetProcAddress(m, "XInputGetState");
            mSetState = (XInputSetStateFn)GetProcAddress(m, "XInputSetState");
            if (mGetState)
            {
                char name[64];
                WideCharToMultiByte(CP_UTF8, 0, dll, -1, name, sizeof(name), NULL, NULL);
                Logf("[sk8pc] input: XInput: %s\n", name);
                for (unsigned i = 0; i < kMaxPads; ++i)
                {
                    mNextProbe[i] = 0;
                    mConnected[i] = false;
                }
                return true;   // the DLL stays loaded (the timer thread may sample until exit)
            }
            FreeLibrary(m);
        }
        Log("[sk8pc] input: no XInput DLL\n");
        return false;
    }

    void Shutdown() override {}

    bool GetState(unsigned user, PadState* s) override
    {
        if (!mGetState || user >= kMaxPads)
            return false;
        // XInputGetState on an empty slot is slow (it probes the device): an empty slot is
        // probed again once a second.
        const uint64_t now = GetTickCount64();
        if (!mConnected[user].load() && now < mNextProbe[user].load())
            return false;
        XINPUT_STATE st;
        memset(&st, 0, sizeof(st));
        if (mGetState(user, &st) != ERROR_SUCCESS)
        {
            if (mConnected[user].exchange(false))
                Logf("[sk8pc] input: XInput pad %u disconnected\n", user);
            mNextProbe[user] = now + 1000;
            return false;
        }
        if (!mConnected[user].exchange(true))
            Logf("[sk8pc] input: XInput pad %u connected\n", user);
        s->packet = st.dwPacketNumber;
        s->buttons = st.Gamepad.wButtons;
        s->leftTrigger = st.Gamepad.bLeftTrigger;
        s->rightTrigger = st.Gamepad.bRightTrigger;
        s->thumbLX = st.Gamepad.sThumbLX;
        s->thumbLY = st.Gamepad.sThumbLY;
        s->thumbRX = st.Gamepad.sThumbRX;
        s->thumbRY = st.Gamepad.sThumbRY;
        return true;
    }

    bool SetVibration(unsigned user, uint16_t l, uint16_t r) override
    {
        if (!mSetState || user >= kMaxPads || !mConnected[user].load())
            return false;
        XINPUT_VIBRATION v;
        v.wLeftMotorSpeed = l;
        v.wRightMotorSpeed = r;
        return mSetState(user, &v) == ERROR_SUCCESS;
    }

    void Describe(unsigned user, char* out, size_t n) override
    {
        if (user < kMaxPads && mConnected[user].load() && n)
            strncpy(out, "Xbox pad", n - 1);
    }

    // Probes the slot when the game has not seen a pad there (SDL asks on hot-plug and about once
    // a second, from its own thread; XInputGetState is thread-safe).
    bool HasPad(unsigned user) const override
    {
        if (user >= kMaxPads || !mGetState)
            return false;
        if (mConnected[user].load())
            return true;
        XINPUT_STATE st;
        return mGetState(user, &st) == ERROR_SUCCESS;
    }

    // XInput serves Xbox pads (and pads that emulate one).
    int PromptStyleOf(unsigned user) override
    {
        return user < kMaxPads && mConnected[user].load() ? kPromptStyleXbox : -1;
    }

private:
    XInputGetStateFn mGetState = NULL;
    XInputSetStateFn mSetState = NULL;
    std::atomic<uint64_t> mNextProbe[kMaxPads];
    std::atomic<bool> mConnected[kMaxPads];
};

} // namespace

Driver* CreateXInputDriver()
{
    return new XInputDriver();
}

} // namespace input
} // namespace sk8pc

#else

namespace sk8pc {
namespace input {
Driver* CreateXInputDriver()
{
    return nullptr;
}
} // namespace input
} // namespace sk8pc

#endif
