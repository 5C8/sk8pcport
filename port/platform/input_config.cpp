// input_config.cpp - settings of the input system: input.ini + command-line overrides.
//
// One flat list of "key = value" settings (README.md, "Input").  kDefaultIni below is both the
// defaults (it is parsed first) and the file written when the user has none, so the two cannot
// drift apart.  Then the user's file is applied, then the command line's overrides
// (--input, --no-rumble, --input-set key=value, ...: options.cpp turns them into lines).
//
// The keyboard + mouse pad was removed (docs/DECISIONS.md, 2026-11-19); its settings in an
// existing input.ini (mnk_*, keybind_*, backend = mnk) are ignored with one log line.
#include "input_internal.h"
#include "sk8pc/log.h"
#include "sk8pc/options.h"
#include "sk8pc/paths.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace sk8pc {
namespace input {

namespace {

const char kDefaultIni[] =
    "# Skate input settings. Delete this file to get the defaults back.\n"
    "# Every key can also be given on the command line: --input-set key=value\n"
    "\n"
    "[input]\n"
    "# auto: Windows: XInput for Xbox pads + SDL for PlayStation / Switch / other pads;\n"
    "#       elsewhere SDL for all. sdl: SDL for every pad. xinput: XInput only.\n"
    "backend = auto\n"
    "# Pads keep driving the game while its window is not focused.\n"
    "background_input = false\n"
    "rumble = true\n"
    "# Percent (0..200) applied to the game's motor speeds.\n"
    "rumble_strength = 100\n"
    "# Motor speeds (0..65535) below this are sent as off.\n"
    "rumble_min_speed = 4096\n"
    "# Extra radial dead zone on SDL pads' sticks, percent (the game has its own).\n"
    "stick_deadzone = 0\n"
    "# Button prompts: auto (the controller used last: PlayStation pads show PlayStation buttons,\n"
    "# every other pad Xbox buttons), xbox, playstation.\n"
    "button_prompts = auto\n"
    "\n"
    "[sdl]\n"
    "# SDL controller mappings (https://github.com/mdqinc/SDL_GameControllerDB); a relative\n"
    "# path is looked for next to the executable, then next to this file.\n"
    "sdl_mappings_file = gamecontrollerdb.txt\n"
    "# Player-number LEDs (DualSense, Switch pads).\n"
    "sdl_player_leds = true\n"
    "# DualSense / DualShock 4 light bar: player (blue, red, green, pink), off, or RRGGBB.\n"
    "sdl_lightbar = player\n"
    "# What the Guide / PS / Home button does: none, back, start, guide.\n"
    "guide_button = none\n"
    "# What clicking the PlayStation touchpad does: back, start, none.\n"
    "touchpad_button = back\n"
    "# backend=auto on Windows: true lets SDL take Xbox pads too instead of XInput.\n"
    "sdl_xbox_pads = false\n";

Settings gSettings;
// Settings of the removed keyboard + mouse pad met while loading (logged once, at the end).
unsigned gObsoleteCount = 0;
char gObsoleteSource[520] = "";
const char kObsolete[] = "obsolete";

bool Same(const char* a, size_t alen, const char* b)
{
    const size_t blen = strlen(b);
    if (alen != blen)
        return false;
    for (size_t i = 0; i < alen; ++i)
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
            return false;
    return true;
}

void Trim(const char** s, const char** e)
{
    while (*s < *e && isspace((unsigned char)**s))
        ++*s;
    while (*e > *s && isspace((unsigned char)(*e)[-1]))
        --*e;
}

bool ParseBool(const char* v, size_t n, bool* out)
{
    if (Same(v, n, "true") || Same(v, n, "1") || Same(v, n, "yes") || Same(v, n, "on"))
        *out = true;
    else if (Same(v, n, "false") || Same(v, n, "0") || Same(v, n, "no") || Same(v, n, "off"))
        *out = false;
    else
        return false;
    return true;
}

bool ParseNumber(const char* v, size_t n, double lo, double hi, double* out)
{
    char buf[64];
    if (n == 0 || n >= sizeof(buf))
        return false;
    memcpy(buf, v, n);
    buf[n] = 0;
    for (char* c = buf; *c; ++c)
        if (*c == ',')
            *c = '.';   // "1,5" as typed with a Finnish / German keyboard
    char* end = NULL;
    const double d = strtod(buf, &end);
    if (end == buf || *end)
        return false;
    if (d < lo || d > hi)
        return false;
    *out = d;
    return true;
}

bool ParseAlias(const char* v, size_t n, ButtonAlias* out)
{
    if (Same(v, n, "none") || Same(v, n, "off"))
        *out = kAliasNone;
    else if (Same(v, n, "back") || Same(v, n, "select"))
        *out = kAliasBack;
    else if (Same(v, n, "start"))
        *out = kAliasStart;
    else if (Same(v, n, "guide"))
        *out = kAliasGuide;
    else
        return false;
    return true;
}

// Applies one "key = value"; false for an unknown key or a bad value.
bool Apply(const char* k, size_t kn, const char* v, size_t vn, const char** why)
{
    Settings& s = gSettings;
    double d = 0.0;
    *why = "bad value";
    if (Same(k, kn, "backend"))
    {
        if (Same(v, vn, "auto"))
            s.backend = kBackendAuto;
        else if (Same(v, vn, "sdl"))
            s.backend = kBackendSdl;
        else if (Same(v, vn, "xinput"))
            s.backend = kBackendXInput;
        else if (Same(v, vn, "mnk") || Same(v, vn, "none"))
            *why = kObsolete;   // the removed keyboard + mouse backend: the default stays
        else
            return false;
        return *why != kObsolete;
    }
    if (Same(k, kn, "background_input"))
        return ParseBool(v, vn, &s.backgroundInput);
    if (Same(k, kn, "rumble"))
        return ParseBool(v, vn, &s.rumble);
    if (Same(k, kn, "rumble_strength"))
    {
        if (!ParseNumber(v, vn, 0, 200, &d))
            return false;
        s.rumbleStrength = (unsigned)d;
        return true;
    }
    if (Same(k, kn, "rumble_min_speed"))
    {
        if (!ParseNumber(v, vn, 0, 65535, &d))
            return false;
        s.rumbleMinSpeed = (unsigned)d;
        return true;
    }
    if (Same(k, kn, "stick_deadzone"))
    {
        if (!ParseNumber(v, vn, 0, 90, &d))
            return false;
        s.deadzonePercent = (unsigned)d;
        return true;
    }
    if (Same(k, kn, "sdl_mappings_file"))
    {
        if (vn >= sizeof(s.sdlMappingsFile))
            return false;
        memcpy(s.sdlMappingsFile, v, vn);
        s.sdlMappingsFile[vn] = 0;
        return true;
    }
    if (Same(k, kn, "sdl_player_leds"))
        return ParseBool(v, vn, &s.sdlPlayerLeds);
    if (Same(k, kn, "sdl_lightbar"))
    {
        bool hex = vn == 6;
        for (size_t i = 0; hex && i < vn; ++i)
            hex = isxdigit((unsigned char)v[i]) != 0;
        if (!hex && !Same(v, vn, "player") && !Same(v, vn, "off"))
            return false;
        memcpy(s.sdlLightbar, v, vn);
        s.sdlLightbar[vn] = 0;
        return true;
    }
    if (Same(k, kn, "guide_button"))
        return ParseAlias(v, vn, &s.guideButton);
    if (Same(k, kn, "touchpad_button"))
        return ParseAlias(v, vn, &s.touchpadButton);
    if (Same(k, kn, "sdl_xbox_pads"))
        return ParseBool(v, vn, &s.sdlXboxPads);
    if (Same(k, kn, "button_prompts"))
    {
        if (Same(v, vn, "auto"))
            s.buttonPrompts = kPromptsModeAuto;
        else if (Same(v, vn, "xbox"))
            s.buttonPrompts = kPromptsModeXbox;
        else if (Same(v, vn, "playstation") || Same(v, vn, "ps"))
            s.buttonPrompts = kPromptsModePlayStation;
        else
            return false;
        return true;
    }
    // The removed keyboard + mouse pad: mnk_mode, mnk_user, mnk_sensitivity ..., keybind_a ...
    if ((kn > 4 && Same(k, 4, "mnk_")) || (kn > 8 && Same(k, 8, "keybind_")))
    {
        *why = kObsolete;
        return false;
    }
    *why = "unknown setting";
    return false;
}

// Parses ini text ("key = value", '#' / ';' comments, [sections] ignored).
void ParseText(const char* text, const char* source)
{
    const char* p = text;
    unsigned line = 0;
    while (*p)
    {
        ++line;
        const char* e = p;
        while (*e && *e != '\n')
            ++e;
        const char* s = p;
        const char* le = e;
        p = *e ? e + 1 : e;
        Trim(&s, &le);
        if (s == le || *s == '#' || *s == ';' || *s == '[')
            continue;
        const char* eq = s;
        while (eq < le && *eq != '=')
            ++eq;
        if (eq == le)
        {
            Logf("[sk8pc] input: %s:%u: no '=' in '%.*s'; ignored\n", source, line, (int)(le - s), s);
            continue;
        }
        const char* ks = s;
        const char* ke = eq;
        const char* vs = eq + 1;
        const char* ve = le;
        Trim(&ks, &ke);
        Trim(&vs, &ve);
        // A trailing comment after the value ("rumble = true  # ...").
        for (const char* c = vs; c < ve; ++c)
            if ((*c == '#' || *c == ';') && c > vs && isspace((unsigned char)c[-1]))
            {
                ve = c;
                Trim(&vs, &ve);
                break;
            }
        const char* why = "";
        if (Apply(ks, (size_t)(ke - ks), vs, (size_t)(ve - vs), &why))
            continue;
        if (why == kObsolete)
        {
            if (!gObsoleteCount++)
                snprintf(gObsoleteSource, sizeof(gObsoleteSource), "%s", source);
        }
        else
            Logf("[sk8pc] input: %s:%u: %s in '%.*s'; ignored\n", source, line, why, (int)(le - s), s);
    }
}

#if defined(_WIN32)
FILE* OpenUtf8(const char* path, const wchar_t* mode)
{
    wchar_t wide[1024];
    if (!Utf8ToWide(path, wide, 1024))
        return NULL;
    return _wfopen(wide, mode);
}
#else
FILE* OpenUtf8(const char* path, const char* mode)
{
    return fopen(path, mode);
}
#endif

bool ReadFileText(const char* path, char** out)
{
#if defined(_WIN32)
    FILE* f = OpenUtf8(path, L"rb");
#else
    FILE* f = OpenUtf8(path, "rb");
#endif
    if (!f)
        return false;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0 || n > (1 << 20))
    {
        fclose(f);
        return false;
    }
    char* buf = (char*)malloc((size_t)n + 1);
    const size_t got = buf ? fread(buf, 1, (size_t)n, f) : 0;
    fclose(f);
    if (!buf)
        return false;
    buf[got] = 0;
    // UTF-8 BOM (Notepad)
    if (got >= 3 && (unsigned char)buf[0] == 0xEF && (unsigned char)buf[1] == 0xBB && (unsigned char)buf[2] == 0xBF)
        memmove(buf, buf + 3, got - 2);
    *out = buf;
    return true;
}

void WriteDefaultFile(const char* path)
{
    CreateParentDirectories(path);
#if defined(_WIN32)
    FILE* f = OpenUtf8(path, L"wb");
#else
    FILE* f = OpenUtf8(path, "wb");
#endif
    if (!f)
    {
        Logf("[sk8pc] input: could not write the default settings to %s\n", path);
        return;
    }
#if defined(_WIN32)
    // CRLF for Notepad
    for (const char* c = kDefaultIni; *c; ++c)
    {
        if (*c == '\n')
            fputc('\r', f);
        fputc(*c, f);
    }
#else
    fputs(kDefaultIni, f);
#endif
    fclose(f);
    Logf("[sk8pc] input: wrote the default settings to %s\n", path);
}

} // namespace

void LoadSettings(const char* iniPath, const char* overrides, const char* exeDir)
{
    (void)exeDir;
    memset(&gSettings, 0, sizeof(gSettings));
    gObsoleteCount = 0;
    ParseText(kDefaultIni, "defaults");
    if (iniPath && iniPath[0])
    {
        snprintf(gSettings.configFile, sizeof(gSettings.configFile), "%s", iniPath);
        char* text = NULL;
        if (ReadFileText(iniPath, &text))
        {
            Logf("[sk8pc] input: settings from %s\n", iniPath);
            ParseText(text, iniPath);
            free(text);
        }
        else
            WriteDefaultFile(iniPath);
    }
    if (overrides && overrides[0])
        ParseText(overrides, "command line");
    if (gObsoleteCount)
        Logf("[sk8pc] input: ignored %u obsolete keyboard + mouse setting(s) (first in %s): keyboard + "
             "mouse input was removed, the game is played with a controller\n", gObsoleteCount,
             gObsoleteSource);
}

const Settings& GetSettings()
{
    return gSettings;
}

namespace {
// input.ini's backend as saved now (InputSetSetting; the drivers keep the one they started with).
Backend gSavedBackend = kBackendAuto;
bool gSavedBackendSet = false;
}

} // namespace input

bool InputSetSetting(const char* key, const char* value, bool live)
{
    using namespace input;
    if (!key || !value)
        return false;
    const Settings before = gSettings;
    const char* why = "";
    if (!Apply(key, strlen(key), value, strlen(value), &why))
    {
        gSettings = before;
        return false;
    }
    if (Same(key, strlen(key), "backend"))
    {
        gSavedBackend = gSettings.backend;
        gSavedBackendSet = true;
    }
    if (!live)
        gSettings = before;
    else if (Same(key, strlen(key), "backend") && before.backend != gSettings.backend)
        RestartDrivers();
    if (gSettings.configFile[0])
        WriteIniKey(gSettings.configFile, key, value);
    Logf("[sk8pc] settings: input %s=%s (%s)\n", key, value, live ? "applied" : "next launch");
    return true;
}

const char* InputBackendSetting(bool saved)
{
    using namespace input;
    const Backend b = saved && gSavedBackendSet ? gSavedBackend : gSettings.backend;
    return b == kBackendSdl ? "sdl" : b == kBackendXInput ? "xinput" : "auto";
}

unsigned InputRumbleStrength()
{
    return input::gSettings.rumbleStrength;
}
} // namespace sk8pc
