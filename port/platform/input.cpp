// input.cpp - the keystroke queue and TEST --autopress (input_internal.h).
//
// Portable: the window layer reports key events as Windows virtual-key codes (another window
// layer translates to them).  The keyboard only feeds XInputGetKeystroke (keyboard_usb.cpp's
// debug terminal); the game is played with controllers.  The pads and the merging into the
// game's user slots are the input system's (input_system.cpp and its drivers).
#include "sk8pc/input.h"
#include "input_internal.h"
#include "sk8pc/log.h"
#include "sk8pc/options.h"
#include "sk8pc/window.h"

#include <rhi/rhi_window.h>

#include <xinputdefs.h>

#include <atomic>
#include <chrono>
#include <mutex>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <strings.h>
#define _strnicmp strncasecmp
#endif

namespace sk8pc {

namespace {

// ---------------------------------------------------------------------------------------------
// Key state (Windows VK_* codes), for the keystrokes' modifier flags.
// ---------------------------------------------------------------------------------------------

std::atomic<uint8_t> gKeys[256];

// Keystroke queue for XInputGetKeystroke (filled on the window thread, drained by the game: keyboard_usb.cpp takes
// one keystroke per front-end update, so a paste of a whole name has to fit).
std::mutex gQueueLock;
enum { kQueueSize = 512 };
Keystroke gQueue[kQueueSize];
unsigned gQueueHead = 0, gQueueCount = 0;

// Windows VK_* codes used here (every window layer reports keys as these).
enum
{
    kVkBack = 0x08, kVkReturn = 0x0D, kVkShift = 0x10, kVkControl = 0x11, kVkMenu = 0x12, kVkCapital = 0x14,
    kVkEscape = 0x1B, kVkInsert = 0x2D, kVkLShift = 0xA0, kVkRShift = 0xA1, kVkLControl = 0xA2,
    kVkRControl = 0xA3, kVkLMenu = 0xA4, kVkRMenu = 0xA5,
};

std::atomic<uint16_t> gLastDownVk{0};   // the key a typed character (InputOnChar) belongs to

// The taker of the keyboard ahead of the game (InputSetKeyboardTaker).
std::atomic<KeyTaker> gKeyTaker{nullptr};
std::atomic<CharTaker> gCharTaker{nullptr};

bool ShiftDown() { return gKeys[kVkShift] || gKeys[kVkLShift] || gKeys[kVkRShift]; }
bool CtrlDown() { return gKeys[kVkControl] || gKeys[kVkLControl] || gKeys[kVkRControl]; }
bool AltDown() { return gKeys[kVkMenu] || gKeys[kVkLMenu] || gKeys[kVkRMenu]; }

bool CapsLockOn()
{
#if defined(_WIN32)
    return (GetKeyState(VK_CAPITAL) & 1) != 0;
#else
    return false;
#endif
}

// Queues one keystroke with the modifier / caps lock flags of now (the console's XINPUT_KEYSTROKE: the game takes
// the caps lock state of each key for its on-screen caps key).
void Push(uint16_t vk, uint16_t unicode, uint16_t flags)
{
    Keystroke k;
    k.virtualKey = vk;
    k.unicode = unicode;
    k.flags = flags;
    if (unicode)
        k.flags |= XINPUT_KEYSTROKE_VALIDUNICODE;
    if (ShiftDown())
        k.flags |= XINPUT_KEYSTROKE_SHIFT;
    if (CtrlDown())
        k.flags |= XINPUT_KEYSTROKE_CTRL;
    if (AltDown())
        k.flags |= XINPUT_KEYSTROKE_ALT;
    if (CapsLockOn())
        k.flags |= XINPUT_KEYSTROKE_CAPSLOCK;
    std::lock_guard<std::mutex> lock(gQueueLock);
    if (gQueueCount == kQueueSize)
    {
        gQueueHead = (gQueueHead + 1) % kQueueSize;   // drop the oldest
        --gQueueCount;
    }
    gQueue[(gQueueHead + gQueueCount) % kQueueSize] = k;
    ++gQueueCount;
}

// Ctrl+V: the clipboard's text up to its first line break, as typed characters (at most the game's 128 character
// message; the field's own mask and length limit apply as for any key).
void PasteClipboard()
{
#if defined(_WIN32)
    if (!OpenClipboard(NULL))
        return;
    unsigned typed = 0;
    if (HANDLE h = GetClipboardData(CF_UNICODETEXT))
    {
        if (const wchar_t* text = (const wchar_t*)GlobalLock(h))
        {
            for (const wchar_t* p = text; *p && *p != L'\r' && *p != L'\n' && typed < 128; ++p, ++typed)
                InputOnChar(*p == L'\t' ? (uint16_t)' ' : (uint16_t)*p, false);
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
    Logf("[sk8pc] input: pasted %u characters\n", typed);
#endif
}

// ---------------------------------------------------------------------------------------------
// TEST ONLY: SK8_AUTOTYPE="<text>@<seconds>;..." types text as if from the keyboard (through InputOnKey /
// InputOnChar, the window's own path), seconds from InputInit.  Tokens in the text: {ENTER} {BS} {ESC} {PASTE}
// (Ctrl+V) {LEFT} {RIGHT} {HOME} {END}.  Each character is its key down, its character and its key up.
// ---------------------------------------------------------------------------------------------

struct AutoType
{
    uint64_t atMs;
    char text[96];
};
enum { kMaxAutoType = 16 };
AutoType gAutoType[kMaxAutoType];
std::atomic<unsigned> gAutoTypeCount{0};
std::atomic<unsigned> gAutoTypeNext{0};

uint64_t NowMs();

void TypeKey(int vk)
{
    InputOnKey(vk, true, false);
    InputOnKey(vk, false, false);
}

void TypeText(const char* s)
{
    static const struct { const char* name; int vk; } kTokens[] = {
        {"{ENTER}", kVkReturn}, {"{BS}", kVkBack}, {"{ESC}", kVkEscape}, {"{LEFT}", 0x25}, {"{RIGHT}", 0x27},
        {"{HOME}", 0x24}, {"{END}", 0x23},
    };
    while (*s)
    {
        bool token = false;
        for (const auto& t : kTokens)
        {
            const size_t n = strlen(t.name);
            if (!strncmp(s, t.name, n))
            {
                TypeKey(t.vk);
                s += n;
                token = true;
                break;
            }
        }
        if (token)
            continue;
        if (!strncmp(s, "{PASTE}", 7))
        {
            InputOnKey(kVkControl, true, false);
            TypeKey('V');
            InputOnKey(kVkControl, false, false);
            s += 7;
            continue;
        }
        // UTF-8 -> one UTF-16 code unit (BMP).
        const unsigned char c = (unsigned char)*s;
        unsigned cp = c, len = 1;
        if (c >= 0xE0 && s[1] && s[2])
            cp = ((c & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F), len = 3;
        else if (c >= 0xC0 && s[1])
            cp = ((c & 0x1F) << 6) | (s[1] & 0x3F), len = 2;
        const int vk = (cp >= 'a' && cp <= 'z') ? (int)(cp - 32) : (cp < 0x80 ? (int)cp : 0);
        InputOnKey(vk, true, false);
        InputOnChar((uint16_t)cp, false);
        InputOnKey(vk, false, false);
        s += len;
    }
}

void AutoTypeInit()
{
    const char* list = getenv("SK8_AUTOTYPE");
    if (!list || !*list)
        return;
    const uint64_t origin = NowMs();
    unsigned n = 0;
    const char* s = list;
    while (*s && n < kMaxAutoType)
    {
        const char* end = strchr(s, ';');
        if (!end)
            end = s + strlen(s);
        const char* at = NULL;
        for (const char* p = s; p < end; ++p)
            if (*p == '@')
                at = p;   // the last '@' of the entry: the text may hold '@'
        if (at)
        {
            AutoType& a = gAutoType[n];
            const size_t len = (size_t)(at - s) < sizeof(a.text) - 1 ? (size_t)(at - s) : sizeof(a.text) - 1;
            memcpy(a.text, s, len);
            a.text[len] = 0;
            a.atMs = origin + (uint64_t)(atof(at + 1) * 1000.0 + 0.5);
            Logf("[sk8pc] input: TEST autotype '%s' at %.2f s\n", a.text, atof(at + 1));
            ++n;
        }
        s = *end ? end + 1 : end;
    }
    gAutoTypeCount = n;
}

// Types the entries that are due (called where the game polls keystrokes).
void AutoTypeFire()
{
    const unsigned count = gAutoTypeCount.load();
    unsigned next = gAutoTypeNext.load();
    if (next >= count)
        return;
    const uint64_t now = NowMs();
    while (next < count && now >= gAutoType[next].atMs)
    {
        Logf("[sk8pc] input: TEST autotype '%s'\n", gAutoType[next].text);
        TypeText(gAutoType[next].text);
        gAutoTypeNext = ++next;
    }
}

bool ApplyAutoPress(int* lx, int* ly, int* rx, int* ry, uint8_t* lt, uint8_t* rt, uint16_t* buttons);

// ---------------------------------------------------------------------------------------------
// TEST ONLY: --autopress, scripted presses on the keyboard's user ("START@5,A@8.5+300"), an
// input driver of their own (input_system.cpp) that is read even while the window is not focused.
// Times count from InputInit.  Used by the boot tests to pass "press start" and walk menus
// without a person at the keyboard; the game samples the pad exactly as for a real press.
// ---------------------------------------------------------------------------------------------

struct AutoPress
{
    uint64_t startMs;
    uint64_t endMs;
    uint16_t buttons;
    int8_t lx, ly, rx, ry;
    uint8_t lt, rt;
    uint8_t pct;  // stick deflection in percent ("LUP:40@..."), 100 by default
};

enum { kMaxAutoPress = 64 };
AutoPress gAutoPress[kMaxAutoPress];
unsigned gAutoPressCount = 0;
uint64_t gAutoPressOrigin = 0;

uint64_t NowMs()
{
    return input::NowMicros() / 1000u;
}

bool AutoPressButton(const char* name, size_t len, AutoPress* p)
{
    static const struct { const char* name; uint16_t bits; int lx, ly, rx = 0, ry = 0, lt = 0, rt = 0; } kNames[] = {
        {"A", XINPUT_GAMEPAD_A, 0, 0}, {"B", XINPUT_GAMEPAD_B, 0, 0}, {"X", XINPUT_GAMEPAD_X, 0, 0},
        {"Y", XINPUT_GAMEPAD_Y, 0, 0}, {"START", XINPUT_GAMEPAD_START, 0, 0},
        {"BACK", XINPUT_GAMEPAD_BACK, 0, 0}, {"LB", XINPUT_GAMEPAD_LEFT_SHOULDER, 0, 0},
        {"RB", XINPUT_GAMEPAD_RIGHT_SHOULDER, 0, 0}, {"LS", XINPUT_GAMEPAD_LEFT_THUMB, 0, 0},
        {"RS", XINPUT_GAMEPAD_RIGHT_THUMB, 0, 0}, {"UP", XINPUT_GAMEPAD_DPAD_UP, 0, 0},
        {"DOWN", XINPUT_GAMEPAD_DPAD_DOWN, 0, 0}, {"LEFT", XINPUT_GAMEPAD_DPAD_LEFT, 0, 0},
        {"RIGHT", XINPUT_GAMEPAD_DPAD_RIGHT, 0, 0}, {"LUP", 0, 0, 1}, {"LDOWN", 0, 0, -1},
        {"LLEFT", 0, -1, 0}, {"LRIGHT", 0, 1, 0},
        {"RUP", 0, 0, 0, 0, 1}, {"RDOWN", 0, 0, 0, 0, -1}, {"RLEFT", 0, 0, 0, -1, 0},
        {"RRIGHT", 0, 0, 0, 1, 0}, {"LT", 0, 0, 0, 0, 0, 1, 0}, {"RT", 0, 0, 0, 0, 0, 0, 1},
    };
    for (const auto& n : kNames)
    {
        if (strlen(n.name) != len || _strnicmp(n.name, name, len) != 0)
            continue;
        p->buttons = n.bits;
        p->lx = (int8_t)n.lx;
        p->ly = (int8_t)n.ly;
        p->rx = (int8_t)n.rx;
        p->ry = (int8_t)n.ry;
        p->lt = (uint8_t)n.lt;
        p->rt = (uint8_t)n.rt;
        return true;
    }
    return false;
}

// TEST ONLY: SK8_TEST_PRESS_FILE=<path>, a file another program appends lines to while the game runs: each line
// "<BUTTON>[+hold ms]" (the --autopress names) is pressed when it is read (the file is read every 50 ms, from its
// end at start), and "TYPE <text>" is typed (SK8_AUTOTYPE's tokens). For walking menus step by step from outside, the frame captures read between the steps.
char gPressFile[520] = {0};
long gPressFileRead = 0;
uint64_t gPressFileChecked = 0;
// TEST "UNPLUG+<ms>": until when the keyboard user's pad reads as disconnected (InputTestUnplugged).
std::atomic<uint64_t> gUnpluggedUntil{0};

void PressFileInit()
{
    const char* path = getenv("SK8_TEST_PRESS_FILE");
    if (!path || !*path || strlen(path) >= sizeof(gPressFile))
        return;
    strcpy(gPressFile, path);
    if (FILE* f = fopen(gPressFile, "rb"))
    {
        fseek(f, 0, SEEK_END);
        gPressFileRead = ftell(f);
        fclose(f);
    }
    Logf("[sk8pc] input: TEST presses from %s\n", gPressFile);
}

void PressFilePoll()
{
    if (!gPressFile[0])
        return;
    const uint64_t now = NowMs();
    if (now - gPressFileChecked < 50)
        return;
    gPressFileChecked = now;
    FILE* f = fopen(gPressFile, "rb");
    if (!f)
        return;
    fseek(f, gPressFileRead, SEEK_SET);
    char line[128];
    while (fgets(line, sizeof(line), f))
    {
        size_t n = strlen(line);
        if (n == 0 || line[n - 1] != '\n')
            break;   // a line still being written
        gPressFileRead += (long)n;
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r' || line[n - 1] == ' '))
            line[--n] = 0;
        if (!strncmp(line, "TYPE ", 5))
        {
            Logf("[sk8pc] input: TEST %s\n", line);
            TypeText(line + 5);
            continue;
        }
        const char* plus = strchr(line, '+');
        // "UNPLUG+<ms>": the keyboard user's pad reads as disconnected that long (a pulled controller).
        if (plus && (size_t)(plus - line) == 6 && _strnicmp(line, "UNPLUG", 6) == 0)
        {
            gUnpluggedUntil.store(now + (uint64_t)(atof(plus + 1) + 0.5));
            Logf("[sk8pc] input: TEST %s\n", line);
            continue;
        }
        AutoPress p;
        memset(&p, 0, sizeof(p));
        if (!AutoPressButton(line, plus ? (size_t)(plus - line) : n, &p))
        {
            Logf("[sk8pc] input: TEST press file: unknown button '%s'\n", line);
            continue;
        }
        p.pct = 100;
        const double hold = plus ? atof(plus + 1) : 150.0;
        p.startMs = now;
        p.endMs = now + (uint64_t)(hold + 0.5);
        // The slot of a press that is over, else a new one.
        unsigned slot = gAutoPressCount;
        for (unsigned i = 0; i < gAutoPressCount; ++i)
        {
            if (gAutoPress[i].endMs <= now)
            {
                slot = i;
                break;
            }
        }
        if (slot >= kMaxAutoPress)
            continue;
        gAutoPress[slot] = p;
        if (slot == gAutoPressCount)
            ++gAutoPressCount;
        Logf("[sk8pc] input: TEST press %s\n", line);
    }
    fclose(f);
}

// A number with '.' or ',' as the decimal mark ("8.5", "8,5", "12"); advances *p. False if none.
bool ParseAutoPressNumber(const char** p, double* out)
{
    const char* s = *p;
    double v = 0.0;
    bool any = false;
    while (*s >= '0' && *s <= '9')
    {
        v = v * 10.0 + (*s++ - '0');
        any = true;
    }
    if ((*s == '.' || *s == ',') && s[1] >= '0' && s[1] <= '9')
    {
        ++s;
        double scale = 0.1;
        while (*s >= '0' && *s <= '9')
        {
            v += (*s++ - '0') * scale;
            scale *= 0.1;
        }
        any = true;
    }
    if (!any)
        return false;
    *p = s;
    *out = v;
    return true;
}

[[noreturn]] void AutoPressFail(const char* list, const char* at, const char* why)
{
    Logf("[sk8pc] input: TEST --autopress: %s at offset %d of '%s' (expected BUTTON@seconds[+ms], entries "
         "separated by ',' or ';', decimal mark '.' or ','); exiting\n", why, (int)(at - list), list);
    LogClose();
    exit(2);
}

// "START@5,A@8.5+300" / "DOWN@8,5+150;A@15": entries are BUTTON@seconds[+hold ms]; a ',' or ';'
// followed by a letter starts the next entry, so ',' also works as the decimal mark. Any entry that
// does not parse ends the process (a test script must not silently lose presses).
void ParseAutoPress(const char* list)
{
    gAutoPressCount = 0;
    gAutoPressOrigin = NowMs();
    if (!list)
        return;
    const char* s = list;
    while (*s)
    {
        if (gAutoPressCount >= kMaxAutoPress)
            AutoPressFail(list, s, "too many entries");
        const char* at = strchr(s, '@');
        if (!at)
            AutoPressFail(list, s, "no '@'");
        AutoPress p;
        memset(&p, 0, sizeof(p));
        const char* colon = (const char*)memchr(s, ':', (size_t)(at - s));
        if (!AutoPressButton(s, (size_t)((colon ? colon : at) - s), &p))
            AutoPressFail(list, s, "unknown button");
        p.pct = 100;
        if (colon)
        {
            const char* c = colon + 1;
            double pct = 0.0;
            if (!ParseAutoPressNumber(&c, &pct) || c != at || pct > 100.0)
                AutoPressFail(list, colon, "bad stick percentage (NAME:0..100@seconds)");
            p.pct = (uint8_t)(pct + 0.5);
        }
        const char* q = at + 1;
        double sec = 0.0, hold = 150.0;
        if (!ParseAutoPressNumber(&q, &sec))
            AutoPressFail(list, q, "bad time");
        if (*q == '+')
        {
            ++q;
            if (!ParseAutoPressNumber(&q, &hold))
                AutoPressFail(list, q, "bad hold");
        }
        if (*q && !((*q == ',' || *q == ';') && ((q[1] | 32) >= 'a' && (q[1] | 32) <= 'z')))
            AutoPressFail(list, q, "unexpected character");
        p.startMs = gAutoPressOrigin + (uint64_t)(sec * 1000.0 + 0.5);
        p.endMs = p.startMs + (uint64_t)(hold + 0.5);
        gAutoPress[gAutoPressCount++] = p;
        Logf("[sk8pc] input: TEST autopress %.*s at %.2f s for %.0f ms\n", (int)(at - s), s, sec, hold);
        s = *q ? q + 1 : q;
    }
    Logf("[sk8pc] input: TEST autopress: %u presses\n", gAutoPressCount);
}
// TEST ONLY (SK8_TEST_VIDEO="<seconds>:<key>=<value>;..."): video settings changed live at those times, as the
// options screens change them (sk8pc::SetVideoSetting; "fullscreen" also switches the window mode). The extra key
// "window=WxH" resizes the game window's client area. For scripted runs of the renderer's live paths (MSAA, render
// size, vsync, swap chain resize) on every back end.
struct VideoStep
{
    uint64_t atMs;
    char key[24];
    char value[40];
};
enum { kMaxVideoSteps = 32 };
VideoStep gVideoSteps[kMaxVideoSteps];
unsigned gVideoStepCount = 0;
std::atomic<unsigned> gVideoStepNext{0};

void VideoScriptInit()
{
    const char* list = getenv("SK8_TEST_VIDEO");
    if (!list || !*list)
        return;
    const uint64_t origin = NowMs();
    const char* s = list;
    while (*s && gVideoStepCount < kMaxVideoSteps)
    {
        const char* end = strchr(s, ';');
        if (!end)
            end = s + strlen(s);
        const char* colon = (const char*)memchr(s, ':', (size_t)(end - s));
        const char* eq = colon ? (const char*)memchr(colon, '=', (size_t)(end - colon)) : NULL;
        if (colon && eq && (size_t)(eq - colon - 1) < sizeof(VideoStep::key) && (size_t)(end - eq - 1) < sizeof(VideoStep::value))
        {
            VideoStep& v = gVideoSteps[gVideoStepCount++];
            v.atMs = origin + (uint64_t)(atof(s) * 1000.0 + 0.5);
            memcpy(v.key, colon + 1, (size_t)(eq - colon - 1));
            v.key[eq - colon - 1] = 0;
            memcpy(v.value, eq + 1, (size_t)(end - eq - 1));
            v.value[end - eq - 1] = 0;
            Logf("[sk8pc] input: TEST video %s=%s at %.2f s\n", v.key, v.value, atof(s));
        }
        s = *end ? end + 1 : end;
    }
}

void VideoScriptFire()
{
    unsigned next = gVideoStepNext.load();
    if (next >= gVideoStepCount)
        return;
    const uint64_t now = NowMs();
    while (next < gVideoStepCount && now >= gVideoSteps[next].atMs)
    {
        const VideoStep& v = gVideoSteps[next];
        gVideoStepNext = ++next;
        Logf("[sk8pc] input: TEST video %s=%s\n", v.key, v.value);
        if (!strcmp(v.key, "window"))
        {
            unsigned w = 0, h = 0;
            if (sscanf(v.value, "%ux%u", &w, &h) == 2 && GetGameWindow() != NULL)
                GetGameWindow()->SetClientSize(w, h);
            continue;
        }
        if (!strcmp(v.key, "fullscreen"))
            RequestGameWindowFullscreen(!strcmp(v.value, "true") || !strcmp(v.value, "1"));
        SetVideoSetting(v.key, v.value, true);
    }
}

// Adds the scripted presses active now; true when one is.
bool ApplyAutoPress(int* lx, int* ly, int* rx, int* ry, uint8_t* lt, uint8_t* rt, uint16_t* buttons)
{
    VideoScriptFire();
    PressFilePoll();
    if (!gAutoPressCount)
        return false;
    const uint64_t now = NowMs();
    bool any = false;
    for (unsigned i = 0; i < gAutoPressCount; ++i)
    {
        const AutoPress& p = gAutoPress[i];
        if (now < p.startMs || now >= p.endMs)
            continue;
        *buttons |= p.buttons;
        *lx += p.lx * p.pct;
        *ly += p.ly * p.pct;
        *rx += p.rx * p.pct;
        *ry += p.ry * p.pct;
        if (p.lt)
            *lt = 255;
        if (p.rt)
            *rt = 255;
        any = true;
    }
    return any;
}

} // namespace

namespace input {

void KeysReset()
{
    for (auto& k : gKeys)
        k = 0;
}

void AutoPressInit(const char* list)
{
    ParseAutoPress(list);
    VideoScriptInit();
    PressFileInit();
}

void AutoTypeInit()
{
    sk8pc::AutoTypeInit();
}

bool AutoPressConfigured()
{
    return gAutoPressCount != 0 || gVideoStepCount != 0 || gPressFile[0] != 0;   // SK8_TEST_VIDEO and the press file poll here too
}

bool TestUnplugged(unsigned user)
{
    return user == kKeyboardUser && gUnpluggedUntil.load() != 0 && NowMs() < gUnpluggedUntil.load();
}

bool AutoPressSample(PadState* s)
{
    int lx = 0, ly = 0, rx = 0, ry = 0;
    const bool any = ApplyAutoPress(&lx, &ly, &rx, &ry, &s->leftTrigger, &s->rightTrigger, &s->buttons);
    // Entries add up in percent of full deflection (overlapping entries make diagonals), clamped to +-100.
    auto axis = [](int v) -> int16_t { return v >= 100 ? 32767 : v <= -100 ? -32768 : (int16_t)(v * 32767 / 100); };
    s->thumbLX = axis(lx);
    s->thumbLY = axis(ly);
    s->thumbRX = axis(rx);
    s->thumbRY = axis(ry);
    return any;
}

} // namespace input

bool InputPopKeystroke(unsigned user, Keystroke* keystroke)
{
    if (user != input::kKeyboardUser && user != XUSER_INDEX_ANY)
        return false;
    AutoTypeFire();
    std::lock_guard<std::mutex> lock(gQueueLock);
    if (gQueueCount == 0)
        return false;
    *keystroke = gQueue[gQueueHead];
    gQueueHead = (gQueueHead + 1) % kQueueSize;
    --gQueueCount;
    return true;
}

void InputOnKey(int virtualKey, bool down, bool repeat)
{
    if (virtualKey < 0 || virtualKey > 255)
        return;
    gKeys[virtualKey] = down ? 1 : 0;

    // Paste: Ctrl+V or Shift+Insert (not AltGr+V: AltGr is Ctrl+Alt) types the clipboard's text.
    const bool paste = down && !repeat && !AltDown() &&
                       ((virtualKey == 'V' && CtrlDown()) || (virtualKey == kVkInsert && ShiftDown()));

    // A taker ahead of the game (the online chat prompt): a key it takes is not the game's.
    if (const KeyTaker taker = gKeyTaker.load())
    {
        if (taker(virtualKey, down, repeat, CtrlDown() && !AltDown()))
        {
            if (paste)
                PasteClipboard();
            return;
        }
    }

    // The keys the game's text entry reads by character (BackEndState_VirtualKeyboard::ReceiveChar, and the
    // debug terminal of keyboard_usb.cpp): Enter = '\n' (Windows' WM_CHAR would say '\r'), Backspace, Esc.
    // Every other key's character comes from InputOnChar, after the key's own keystroke.
    uint16_t unicode = 0;
    if (down)
    {
        if (virtualKey == kVkReturn)
            unicode = '\n';
        else if (virtualKey == kVkBack)
            unicode = '\b';
        else if (virtualKey == kVkEscape)
            unicode = 0x1B;
        gLastDownVk = (uint16_t)virtualKey;
    }
    Push((uint16_t)virtualKey, unicode,
         (uint16_t)((down ? XINPUT_KEYSTROKE_KEYDOWN : XINPUT_KEYSTROKE_KEYUP) | (repeat ? XINPUT_KEYSTROKE_REPEAT : 0)));

    if (paste)
        PasteClipboard();
}

void InputOnChar(uint16_t utf16, bool repeat)
{
    // Control characters (Enter / Backspace / Esc / Tab / Ctrl+letter) are handled as keys; the game stores UCS-2,
    // so characters outside the Basic Multilingual Plane (surrogate pairs) cannot be typed.
    if (utf16 < 0x20 || utf16 == 0x7F || (utf16 >= 0xD800 && utf16 <= 0xDFFF))
        return;
    if (const CharTaker taker = gCharTaker.load())
    {
        if (taker(utf16, repeat))
            return;
    }
    Push(gLastDownVk, utf16,
         (uint16_t)(XINPUT_KEYSTROKE_KEYDOWN | XINPUT_KEYSTROKE_VALIDUNICODE | (repeat ? XINPUT_KEYSTROKE_REPEAT : 0)));
}

void InputOnFocus(bool focused)
{
    if (!focused)
        input::KeysReset();
}

void InputSetKeyboardTaker(KeyTaker key, CharTaker character)
{
    gKeyTaker = key;
    gCharTaker = character;
}

} // namespace sk8pc
