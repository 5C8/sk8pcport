// options.cpp - command line of the PC executable (sk8pc/options.h).
#include "sk8pc/options.h"
#include "sk8pc/log.h"
#include "sk8pc/paths.h"
#include "sk8pc/saves.h"
#include "sk8mods/sk8mods.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <strings.h>
#include <unistd.h>
#include <sys/stat.h>
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#endif

#if !defined(_WIN32)
extern "C" size_t sk8w_exe_path(char* out, size_t size);   // port/compat/win32/src/misc.cpp
#endif

namespace sk8pc {

namespace {

Options gOptions;
Options gBootOptions;    // as this run started
Options gSavedOptions;   // as video.ini holds them now (SetVideoSetting)
bool gSavedFpsCapAuto = true;

const char kHelp[] =
    "sk8 [options] [game arguments]\n"
    "  --data <dir>        directory mapped to d: (holds data\\...); default <exe dir>\\data\n"
    "  --cache <dir>       directory of cache:; default %LOCALAPPDATA%\\Skate\\cache\n"
    "  --log <file>        log file; default %LOCALAPPDATA%\\Skate\\logs\\sk8.log (--no-log: none)\n"
    "  --dumps <dir>       crash dump directory; default %LOCALAPPDATA%\\Skate\\crashes\n"
    "  --saves <dir>       save games and profile settings; default Documents\\My Games\\Skate\\Saves\n"
    "  --no-saves          no storage device: the game runs without saving\n"
    "  --windowed          windowed (default)\n"
    "  --fullscreen        borderless full screen (Alt+Enter toggles)\n"
    "  --size <w>x<h>      window client size; default 1280x720 (full screen: the monitor)\n"
    "  --render-size <w>x<h>  render size; default the window's size times the render scale\n"
    "  --render-scale <f>  render size / window size (0.25 .. 4; default 1)\n"
    "  --aspect <a>        auto (the window's), or 16:9, 21:9, 4:3, 2.39 ...: the render size is the largest\n"
    "                      rectangle of that aspect in the window (letterboxed)\n"
    "  --msaa <n>          scene multisampling: off, 2, 4 (the game's default), 8\n"
    "  --vsync, --no-vsync wait for the display's refresh (default off)\n"
    "  --fps-cap <n>       frame rate limit: auto (the monitor's refresh rate, default), n, 0 = none\n"
    "  --anisotropy <n>    anisotropic texture filtering 2..16 (0 = the game's filtering)\n"
    "  --hud-spread, --no-hud-spread  wide screens: HUD at the screen edges (default) or in a centred 16:9 band\n"
    "  --debug-overlays    the debug build's overlays (debug text / shapes, statistics); default off\n"
    "  --video-config <f>  the video settings file; default video.ini next to input.ini (--no-video-config)\n"
    "  --video-set <k>=<v> a video.ini setting for this run (repeatable)\n"
    "  --console           open a console and mirror the log to it\n"
    "  --no-activate       do not bring the window to the foreground\n"
    "  --config <dir>      directory of input.ini; default %APPDATA%\\Skate\n"
    "  --input-config <f>  the input settings file itself (--no-input-config: defaults only)\n"
    "  --input <backend>   auto (XInput + SDL), sdl, xinput\n"
    "  --input-set <k>=<v> an input.ini setting for this run (repeatable)\n"
    "  --mod <name>=on|off a compiled-in mod on or off for this run (mods.ini otherwise; repeatable)\n"
    "  --skate3-data       add Skate 3 to the mods that need it (OffBoard, High Cam): opens the setup window\n"
    "  --no-rumble         no vibration; --background-input: pads work unfocused\n"
    "  --no-xinput         = --input sdl\n"
    "  --help              this text\n"
    "  --autopress <list>  TEST ONLY: scripted presses, e.g. START@5,A@8.5+300 (see options.h)\n"
    "  --offscreen         TEST ONLY: window outside the desktop, behind other windows\n"
    "Every other argument is passed to the game.\n";

void Copy(char* dst, const char* src)
{
    strncpy(dst, src, kMaxPath - 1);
    dst[kMaxPath - 1] = 0;
}

void StripTrailingSeparators(char* p)
{
    size_t n = strlen(p);
    while (n > 1 && (p[n - 1] == '\\' || p[n - 1] == '/') && !(n == 3 && p[1] == ':'))
        p[--n] = 0;
}

void MakeAbsolute(char* path)
{
#if defined(_WIN32)
    wchar_t wide[kMaxPath], full[kMaxPath];
    if (!Utf8ToWide(path, wide, kMaxPath))
        return;
    DWORD n = GetFullPathNameW(wide, kMaxPath, full, NULL);
    if (n == 0 || n >= kMaxPath)
        return;
    WideCharToMultiByte(CP_UTF8, 0, full, -1, path, kMaxPath, NULL, NULL);
#else
    if (path[0] == '/')
        return;
    char cwd[kMaxPath];
    if (!getcwd(cwd, sizeof(cwd)))
        return;
    char tmp[kMaxPath];
    snprintf(tmp, sizeof(tmp), "%s/%s", cwd, path);
    Copy(path, tmp);
#endif
    StripTrailingSeparators(path);
}

void ExeDirectory(char* out)
{
#if defined(_WIN32)
    wchar_t wide[kMaxPath];
    DWORD n = GetModuleFileNameW(NULL, wide, kMaxPath);
    if (n == 0 || n >= kMaxPath)
    {
        Copy(out, ".");
        return;
    }
    WideCharToMultiByte(CP_UTF8, 0, wide, -1, out, kMaxPath, NULL, NULL);
#else
    // the compat layer's: /proc/self/exe, or the program when started through the dynamic loader by hand
    if (sk8w_exe_path(out, kMaxPath) == 0)
    {
        Copy(out, ".");
        return;
    }
#endif
    char* slash = NULL;
    for (char* p = out; *p; ++p)
        if (*p == '\\' || *p == '/')
            slash = p;
    if (slash)
        *slash = 0;
}

bool IsDirectory(const char* path)
{
#if defined(_WIN32)
    wchar_t wide[kMaxPath];
    if (!Utf8ToWide(path, wide, kMaxPath))
        return false;
    DWORD a = GetFileAttributesW(wide);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

void Join(char* out, const char* dir, const char* name)
{
#if defined(_WIN32)
    snprintf(out, kMaxPath, "%s\\%s", dir, name);
#else
    snprintf(out, kMaxPath, "%s/%s", dir, name);
#endif
}

// --data may name the d: root (it has data\) or the data folder itself (it has big\ but no
// data\): then the parent is the root.  Returns a note for the log, or NULL.
const char* NormaliseDataRoot(char* root)
{
    char probe[kMaxPath];
    Join(probe, root, "data");
    if (IsDirectory(probe))
        return NULL;
    Join(probe, root, "big");
    if (IsDirectory(probe))
    {
        char* slash = NULL;
        for (char* p = root; *p; ++p)
            if (*p == '\\' || *p == '/')
                slash = p;
        if (slash && slash != root)
        {
            *slash = 0;
            return "the data directory names the data folder itself (big\\ inside): using its parent as d:";
        }
    }
    return "the data root has no data\\ folder: file opens will fail";
}

// Default saves directory: <Documents>\My Games\Skate\Saves (POSIX: $XDG_DATA_HOME/Skate/Saves or
// ~/.local/share/Skate/Saves; sk8pc/saves.h); <exe dir>\saves when none is known.
void DefaultSavesDir(char* out, const char* exeDir)
{
    if (!SavesDefaultDir(out, kMaxPath))
        Join(out, exeDir, "saves");
}

// Per-user folders of the game (docs/DECISIONS.md 2026-11-21: the install folder holds only the executables and
// data\).  Windows: settings in %APPDATA%\<name>, cache / logs / crash dumps in %LOCALAPPDATA%\<name>.  POSIX:
// settings $XDG_CONFIG_HOME/<name> (~/.config/<name>), cache $XDG_CACHE_HOME/<name> (~/.cache/<name>), logs and
// crash dumps $XDG_STATE_HOME/<name> (~/.local/state/<name>).  false (out = <exe dir>) when none is known.
enum UserDirKind { kUserConfig, kUserCache, kUserState };

bool UserDir(char* out, UserDirKind kind, const char* name, const char* exeDir)
{
#if defined(_WIN32)
    wchar_t wide[kMaxPath];
    const DWORD n = GetEnvironmentVariableW(kind == kUserConfig ? L"APPDATA" : L"LOCALAPPDATA", wide, kMaxPath);
    char base[kMaxPath];
    if (n > 0 && n < kMaxPath && WideCharToMultiByte(CP_UTF8, 0, wide, -1, base, kMaxPath, NULL, NULL) > 0)
    {
        snprintf(out, kMaxPath, "%s\\%s", base, name);
        return true;
    }
#else
    const char* xdg = getenv(kind == kUserConfig ? "XDG_CONFIG_HOME" : kind == kUserCache ? "XDG_CACHE_HOME" : "XDG_STATE_HOME");
    const char* home = getenv("HOME");
    if (xdg && xdg[0])
    {
        snprintf(out, kMaxPath, "%s/%s", xdg, name);
        return true;
    }
    if (home && home[0])
    {
        snprintf(out, kMaxPath, "%s/%s/%s", home, kind == kUserConfig ? ".config" : kind == kUserCache ? ".cache" : ".local/state",
                 name);
        return true;
    }
#endif
    Copy(out, exeDir);
    return false;
}

const char kUserDirName[] = "Skate";
const char kOldConfigDirName[] = "Skate1PC";   // the settings folder of builds before 2026-11-21

// Default config directory: %APPDATA%\Skate (POSIX: $XDG_CONFIG_HOME/Skate or ~/.config/Skate); <exe dir> when
// neither is known.
void DefaultConfigDir(char* out, const char* exeDir)
{
    UserDir(out, kUserConfig, kUserDirName, exeDir);
}

bool CopyOneFile(const char* from, const char* to)
{
#if defined(_WIN32)
    wchar_t wf[kMaxPath], wt[kMaxPath];
    return Utf8ToWide(from, wf, kMaxPath) && Utf8ToWide(to, wt, kMaxPath) && CopyFileW(wf, wt, TRUE);
#else
    FILE* in = fopen(from, "rb");
    if (!in)
        return false;
    FILE* out = fopen(to, "wb");
    bool ok = out != NULL;
    char buf[8192];
    size_t got;
    while (ok && (got = fread(buf, 1, sizeof(buf), in)) > 0)
        ok = fwrite(buf, 1, got, out) == got;
    fclose(in);
    if (out)
        ok = fclose(out) == 0 && ok;
    return ok;
#endif
}

bool MakeDirectory(const char* path)
{
#if defined(_WIN32)
    wchar_t wide[kMaxPath];
    return Utf8ToWide(path, wide, kMaxPath) && (CreateDirectoryW(wide, NULL) || GetLastError() == ERROR_ALREADY_EXISTS);
#else
    return mkdir(path, 0755) == 0 || IsDirectory(path);
#endif
}

// Settings of earlier builds (%APPDATA%\Skate1PC): copied once into the new default config directory, when that
// does not exist yet and the old one does.  The old folder is never changed or deleted (it also holds the saves
// of builds before 2026-11-20, which SavesInit imports from there).
void MigrateOldConfig(const char* configDir, const char* exeDir, char* note, size_t noteSize)
{
    char old[kMaxPath];
    if (IsDirectory(configDir) || !UserDir(old, kUserConfig, kOldConfigDirName, exeDir) || !IsDirectory(old))
        return;
    if (!MakeDirectory(configDir))
        return;
    static const char* const kFiles[] = {"video.ini", "input.ini", "gamecontrollerdb.txt"};
    char copied[128] = "";
    for (const char* f : kFiles)
    {
        char from[kMaxPath], to[kMaxPath];
        Join(from, old, f);
        Join(to, configDir, f);
        if (CopyOneFile(from, to))
            snprintf(copied + strlen(copied), sizeof(copied) - strlen(copied), " %s", f);
    }
    snprintf(note + strlen(note), noteSize - strlen(note),
             "[sk8pc] settings: new settings folder %s; copied from %s (kept as it is):%s\n", configDir, old,
             copied[0] ? copied : " nothing");
}

// Appends "key=value" to the input overrides.
void AddInputOverride(Options& o, const char* key, const char* value)
{
    const size_t n = strlen(o.inputOverrides);
    snprintf(o.inputOverrides + n, sizeof(o.inputOverrides) - n, "%s%s%s\n", key, value ? "=" : "", value ? value : "");
}

// fps_cap=auto: resolved to the monitor's refresh rate after parsing.
const unsigned kFpsCapAuto = ~0u;

// The primary monitor's refresh rate in Hz (0 when unknown).
unsigned MonitorRefreshRate()
{
#if defined(_WIN32)
    DEVMODEW dm;
    memset(&dm, 0, sizeof(dm));
    dm.dmSize = sizeof(dm);
    if (EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency > 1)
        return dm.dmDisplayFrequency;
#endif
    return 0;
}

// "key=value" lines of the command line's video settings (applied after video.ini).
char gVideoOverrides[2048];

void AddVideoOverride(const char* key, const char* value)
{
    const size_t n = strlen(gVideoOverrides);
    snprintf(gVideoOverrides + n, sizeof(gVideoOverrides) - n, "%s%s%s\n", key, value ? "=" : "", value ? value : "");
}

bool ParseSize(const char* s, unsigned* w, unsigned* h);

bool ParseBool(const char* v, bool* out)
{
    if (!_stricmp(v, "1") || !_stricmp(v, "true") || !_stricmp(v, "on") || !_stricmp(v, "yes"))
        *out = true;
    else if (!_stricmp(v, "0") || !_stricmp(v, "false") || !_stricmp(v, "off") || !_stricmp(v, "no"))
        *out = false;
    else
        return false;
    return true;
}

// "auto" / "window" = 0; "16:9", "16x9", "16/9" or a number (0.25 .. 8).
bool ParseAspect(const char* v, float* out)
{
    if (!_stricmp(v, "auto") || !_stricmp(v, "window") || !strcmp(v, "0"))
    {
        *out = 0.0f;
        return true;
    }
    float a = 0.0f, b = 0.0f;
    char sep = 0;
    if (sscanf(v, "%f%c%f", &a, &sep, &b) == 3 && (sep == ':' || sep == 'x' || sep == '/') && a > 0.0f && b > 0.0f)
        a = a / b;
    else if (sscanf(v, "%f", &a) != 1)
        return false;
    if (a < 0.25f || a > 8.0f)
        return false;
    *out = a;
    return true;
}

// One video setting (a video.ini line or the command line). false: unknown key or bad value.
bool SetVideoKey(Options& o, const char* key, const char* v)
{
    unsigned a = 0, b = 0;
    bool flag = false;
    if (!_stricmp(key, "width") && sscanf(v, "%u", &a) == 1 && a >= 64 && a <= 16384)
        o.width = a;
    else if (!_stricmp(key, "height") && sscanf(v, "%u", &a) == 1 && a >= 64 && a <= 16384)
        o.height = a;
    else if (!_stricmp(key, "size") && ParseSize(v, &a, &b))
        o.width = a, o.height = b;
    else if (!_stricmp(key, "fullscreen") && ParseBool(v, &flag))
        o.fullscreen = flag;
    else if (!_stricmp(key, "render_size") && (!_stricmp(v, "auto") || !strcmp(v, "0")))
        o.renderWidth = o.renderHeight = 0;
    else if (!_stricmp(key, "render_size") && ParseSize(v, &a, &b))
        o.renderWidth = a, o.renderHeight = b;
    else if (!_stricmp(key, "render_scale"))
    {
        float f = 0.0f;
        if (sscanf(v, "%f", &f) != 1 || f < 0.25f || f > 4.0f)
            return false;
        o.renderScale = f;
    }
    else if (!_stricmp(key, "aspect"))
        return ParseAspect(v, &o.aspect);
    else if (!_stricmp(key, "msaa"))
    {
        if (!_stricmp(v, "game") || !_stricmp(v, "default"))
            o.msaa = -1;
        else if (!_stricmp(v, "off") || !strcmp(v, "0") || !strcmp(v, "1"))
            o.msaa = 1;
        else if (sscanf(v, "%u", &a) == 1 && (a == 2 || a == 4 || a == 8))
            o.msaa = (int)a;
        else
            return false;
    }
    else if (!_stricmp(key, "vsync"))
    {
        if (!_stricmp(v, "game") || !_stricmp(v, "default"))
            o.vsync = -1;
        else if (ParseBool(v, &flag))
            o.vsync = flag ? 1 : 0;
        else
            return false;
    }
    else if (!_stricmp(key, "fps_cap") && !_stricmp(v, "auto"))
        o.fpsCap = kFpsCapAuto;
    else if (!_stricmp(key, "fps_cap") && sscanf(v, "%u", &a) == 1 && a <= 1000)
        o.fpsCap = a;
    else if (!_stricmp(key, "anisotropy") && sscanf(v, "%u", &a) == 1 && a <= 16)
        o.anisotropy = a <= 1 ? 0 : a;
    else if (!_stricmp(key, "hud_spread") && ParseBool(v, &flag))
        o.hudSpread = flag;
    else if (!_stricmp(key, "motion_blur") && ParseBool(v, &flag))
        o.motionBlur = flag;
    else if (!_stricmp(key, "depth_of_field") && ParseBool(v, &flag))
        o.depthOfField = flag;
    else if (!_stricmp(key, "color_tint") && ParseBool(v, &flag))
        o.colorTint = flag;
    else if (!_stricmp(key, "debug_overlays") && ParseBool(v, &flag))
        o.debugOverlays = flag;
    else if (!_stricmp(key, "fx_reference_fps"))
    {
        float f = 0.0f;
        if (sscanf(v, "%f", &f) != 1 || f < 0.0f || f > 1000.0f)
            return false;
        o.fxReferenceFps = f;
    }
    else
        return false;
    return true;
}

// Applies "key=value" lines ([sections], ';' / '#' comments and blank lines are skipped); bad
// lines are listed in `bad`.
void ApplyVideoLines(Options& o, const char* text, const char* what, char* bad, size_t badSize)
{
    while (text && *text)
    {
        const char* end = strpbrk(text, "\r\n");
        const size_t len = end ? (size_t)(end - text) : strlen(text);
        char line[512];
        snprintf(line, sizeof(line), "%.*s", (int)(len < sizeof(line) - 1 ? len : sizeof(line) - 1), text);
        text = end ? end + 1 : NULL;
        char* s = line;
        while (*s == ' ' || *s == '\t')
            ++s;
        if (!*s || *s == ';' || *s == '#' || *s == '[')
            continue;
        char* eq = strchr(s, '=');
        if (!eq)
        {
            snprintf(bad + strlen(bad), badSize - strlen(bad), " %s: '%s'", what, s);
            continue;
        }
        *eq = 0;
        char* key = s;
        char* value = eq + 1;
        if (char* c = strpbrk(value, ";#"))
            *c = 0;
        for (char* k = eq - 1; k >= key && (*k == ' ' || *k == '\t'); --k)
            *k = 0;
        while (*value == ' ' || *value == '\t')
            ++value;
        for (char* t = value + strlen(value); t > value && (t[-1] == ' ' || t[-1] == '\t'); --t)
            t[-1] = 0;
        if (!SetVideoKey(o, key, value))
            snprintf(bad + strlen(bad), badSize - strlen(bad), " %s: %s=%s", what, key, value);
    }
}

const char kDefaultVideoIni[] =
    "; Skate video settings (the command line overrides them: sk8 --help).\n"
    "[video]\n"
    "; Window client size (full screen: the monitor's size).\n"
    "width=1280\n"
    "height=720\n"
    "; Borderless full screen (Alt+Enter toggles).\n"
    "fullscreen=false\n"
    "; Render size: auto = the window's size times render_scale, or e.g. 2560x1440.\n"
    "render_size=auto\n"
    "render_scale=1.0\n"
    "; auto = the window's aspect; or 16:9, 21:9, 4:3, 2.39 ... (letterboxed in the window).\n"
    "aspect=auto\n"
    "; Scene multisampling: off, 2, 4, 8.\n"
    "msaa=4\n"
    "vsync=false\n"
    "; Frame rate limit: auto = the monitor's refresh rate (240 when unknown), a number, or 0 = none\n"
    "; (uncapped loading screens run at 1000+ fps; the renderer stops at 1000 in any case).\n"
    "fps_cap=auto\n"
    "; Anisotropic filtering 2..16, 0 = the game's own filtering.\n"
    "anisotropy=8\n"
    "; Wide screens: HUD elements at the screen edges (true) or in a centred 16:9 band (false).\n"
    "hud_spread=true\n"
    "; The game's post effects: motion blur, depth of field (distance blur), district colour grade (colour cube).\n"
    "motion_blur=true\n"
    "depth_of_field=true\n"
    "color_tint=true\n"
    "\n"
    "[debug]\n"
    "; The debug build's overlays: debug text and shapes, physics / state text, heap and frame statistics.\n"
    "debug_overlays=false\n"
    "; Post-FX smoothing (tone map adaptation, district colour crossfade) in real time at this console frame\n"
    "; rate; 0 = once per rendered frame as on the console (faster at high frame rates).\n"
    "fx_reference_fps=30\n";

// Reads video.ini; a missing file is written with the defaults (first run).
void LoadVideoConfig(Options& o, char* bad, size_t badSize, char* note, size_t noteSize)
{
    if (!o.videoConfig[0])
        return;
#if defined(_WIN32)
    wchar_t wide[kMaxPath];
    if (!Utf8ToWide(o.videoConfig, wide, kMaxPath))
        return;
    FILE* f = _wfopen(wide, L"rb");
#else
    FILE* f = fopen(o.videoConfig, "rb");
#endif
    if (!f)
    {
#if defined(_WIN32)
        wchar_t dir[kMaxPath];
        if (Utf8ToWide(o.configDir, dir, kMaxPath))
            CreateDirectoryW(dir, NULL);
        FILE* w = _wfopen(wide, L"wb");
#else
        FILE* w = fopen(o.videoConfig, "wb");
#endif
        if (w)
        {
            for (const char* c = kDefaultVideoIni; *c; ++c)
            {
#if defined(_WIN32)
                if (*c == '\n')
                    fputc('\r', w);   // CRLF for Notepad
#endif
                fputc(*c, w);
            }
            fclose(w);
            snprintf(note, noteSize, "[sk8pc] video: wrote the default settings to %s\n", o.videoConfig);
        }
        ApplyVideoLines(o, kDefaultVideoIni, "video.ini", bad, badSize);
        return;
    }
    static char text[16384];
    const size_t got = fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    text[got] = 0;
    const char* start = text;
    if (got >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF)
        start += 3;   // UTF-8 BOM (Notepad)
    ApplyVideoLines(o, start, "video.ini", bad, badSize);
}

bool ParseSize(const char* s, unsigned* w, unsigned* h)
{
    unsigned a = 0, b = 0;
    if (sscanf(s, "%ux%u", &a, &b) != 2 || a < 64 || b < 64 || a > 16384 || b > 16384)
        return false;
    *w = a;
    *h = b;
    return true;
}

} // namespace

// Notes about the command line for the log (PlatformStartup prints them once the log is open).
const char* gSk8OptionNotes = "";

const Options& GetOptions()
{
    return gOptions;
}

const char* GetGameLogDir()
{
    static char dir[kMaxPath];
    Copy(dir, gOptions.logPath);
    char* slash = NULL;
    for (char* p = dir; *p; ++p)
        if (*p == '\\' || *p == '/')
            slash = p;
    if (!slash)
        dir[0] = 0;
    else
        *slash = 0;
    return dir;
}

namespace {
volatile long gDebugOverlays = -1;   // -1: not set at run time, the option decides
}

void SetDebugOverlays(bool on)
{
#if defined(_WIN32)
    InterlockedExchange(&gDebugOverlays, on ? 1 : 0);
#else
    __atomic_store_n(&gDebugOverlays, on ? 1 : 0, __ATOMIC_RELAXED);
#endif
}

bool GetDebugOverlays()
{
    const long v = gDebugOverlays;
    return v < 0 ? gOptions.debugOverlays : v != 0;
}

const char* OptionsHelpText()
{
    return kHelp;
}

void SetDataRoot(const char* root)
{
    char r[kMaxPath];
    Copy(r, root);
    MakeAbsolute(r);
    NormaliseDataRoot(r);
    Copy(gOptions.dataRoot, r);
    Copy(gBootOptions.dataRoot, r);
    Copy(gSavedOptions.dataRoot, r);
}

int ParseOptions(int argc, char** argv, Options* options, char** gameArgv)
{
    Options& o = gOptions;
    memset(&o, 0, sizeof(o));
    ExeDirectory(o.exeDir);
    Join(o.dataRoot, o.exeDir, "data");
    // Cache, log and crash dumps in the user's local folder (%LOCALAPPDATA%\Skate), not next to the executable.
    char local[kMaxPath], state[kMaxPath], logs[kMaxPath];
    UserDir(local, kUserCache, kUserDirName, o.exeDir);
    UserDir(state, kUserState, kUserDirName, o.exeDir);
    Join(o.cacheDir, local, "cache");
    Join(logs, state, "logs");
    Join(o.logPath, logs, "sk8.log");
    Join(o.dumpDir, state, "crashes");
    DefaultSavesDir(o.savesDir, o.exeDir);
    o.width = 1280;
    o.height = 720;
    o.fullscreen = false;
    o.renderScale = 1.0f;
    o.msaa = -1;
    o.vsync = -1;
    o.fpsCap = kFpsCapAuto;
    o.hudSpread = true;
    o.motionBlur = true;
    o.depthOfField = true;
    o.colorTint = true;
    o.fxReferenceFps = 30.0f;
    gVideoOverrides[0] = 0;
    bool videoConfigGiven = false;
    o.console = false;
    o.activate = true;
    DefaultConfigDir(o.configDir, o.exeDir);
    bool inputConfigGiven = false;
    bool configDirGiven = false;

    int n = 0;
    gameArgv[n++] = argc > 0 ? argv[0] : (char*)"sk8";
    char unknown[512] = "";
    char bad[512] = "";
    char obsolete[256] = "";

    for (int i = 1; i < argc; ++i)
    {
        const char* a = argv[i];
        const bool hasValue = i + 1 < argc;
        if (strncmp(a, "--", 2) != 0)
        {
            gameArgv[n++] = argv[i];
            continue;
        }
        if (!strcmp(a, "--data") && hasValue)
        {
            Copy(o.dataRoot, argv[++i]);
            o.dataRootGiven = true;
        }
        else if (!strcmp(a, "--import-source") && hasValue)
            Copy(o.importSource, argv[++i]);
        else if (!strcmp(a, "--import-shots") && hasValue)
            Copy(o.importShots, argv[++i]);
        else if (!strcmp(a, "--import-cancel-after") && hasValue)
            o.importCancelAfter = (float)atof(argv[++i]);
        else if (!strcmp(a, "--skate3-data"))   // mods: the Skate 3 step of the first-run window (mods/sk8mods/firstrun)
            o.skate3Data = true;
        else if (!strcmp(a, "--cache") && hasValue)
            Copy(o.cacheDir, argv[++i]);
        else if (!strcmp(a, "--log") && hasValue)
            Copy(o.logPath, argv[++i]);
        else if (!strcmp(a, "--no-log"))
            o.logPath[0] = 0;
        else if (!strcmp(a, "--dumps") && hasValue)
            Copy(o.dumpDir, argv[++i]);
        else if (!strcmp(a, "--saves") && hasValue)
            Copy(o.savesDir, argv[++i]);
        else if (!strcmp(a, "--no-saves"))
            o.savesDir[0] = 0;
        else if (!strcmp(a, "--windowed"))
            AddVideoOverride("fullscreen", "false");
        else if (!strcmp(a, "--fullscreen"))
            AddVideoOverride("fullscreen", "true");
        else if (!strcmp(a, "--size") && hasValue)
            AddVideoOverride("size", argv[++i]);
        else if (!strcmp(a, "--render-size") && hasValue)
            AddVideoOverride("render_size", argv[++i]);
        else if (!strcmp(a, "--render-scale") && hasValue)
            AddVideoOverride("render_scale", argv[++i]);
        else if (!strcmp(a, "--aspect") && hasValue)
            AddVideoOverride("aspect", argv[++i]);
        else if (!strcmp(a, "--msaa") && hasValue)
            AddVideoOverride("msaa", argv[++i]);
        else if (!strcmp(a, "--vsync"))
            AddVideoOverride("vsync", "true");
        else if (!strcmp(a, "--no-vsync"))
            AddVideoOverride("vsync", "false");
        else if (!strcmp(a, "--fps-cap") && hasValue)
            AddVideoOverride("fps_cap", argv[++i]);
        else if (!strcmp(a, "--anisotropy") && hasValue)
            AddVideoOverride("anisotropy", argv[++i]);
        else if (!strcmp(a, "--hud-spread"))
            AddVideoOverride("hud_spread", "true");
        else if (!strcmp(a, "--no-hud-spread"))
            AddVideoOverride("hud_spread", "false");
        else if (!strcmp(a, "--debug-overlays") || !strcmp(a, "--debug-overlay"))
            AddVideoOverride("debug_overlays", "true");
        else if (!strcmp(a, "--no-debug-overlays"))
            AddVideoOverride("debug_overlays", "false");
        else if (!strcmp(a, "--video-set") && hasValue)
            AddVideoOverride(argv[++i], NULL);
        else if (!strcmp(a, "--video-config") && hasValue)
        {
            Copy(o.videoConfig, argv[++i]);
            videoConfigGiven = true;
        }
        else if (!strcmp(a, "--no-video-config"))
        {
            o.videoConfig[0] = 0;
            videoConfigGiven = true;
        }
        else if (!strcmp(a, "--console"))
            o.console = true;
        else if (!strcmp(a, "--no-activate"))
            o.activate = false;
        else if (!strcmp(a, "--config") && hasValue)
        {
            Copy(o.configDir, argv[++i]);
            configDirGiven = true;
        }
        else if (!strcmp(a, "--input-config") && hasValue)
        {
            Copy(o.inputConfig, argv[++i]);
            inputConfigGiven = true;
        }
        else if (!strcmp(a, "--no-input-config"))
        {
            o.inputConfig[0] = 0;
            inputConfigGiven = true;
        }
        else if (!strcmp(a, "--input") && hasValue)
            AddInputOverride(o, "backend", argv[++i]);
        else if (!strcmp(a, "--input-set") && hasValue)
            AddInputOverride(o, argv[++i], NULL);
        else if (!strcmp(a, "--mod") && hasValue)   // a compiled-in mod on / off for this run (mods/sk8mods)
            sk8mods::AddCommandLine(argv[++i]);
        // Options of the removed keyboard + mouse pad: accepted and ignored, so that old
        // launchers still work.
        else if (!strcmp(a, "--keyboard-pad") && hasValue)
        {
            ++i;
            snprintf(obsolete + strlen(obsolete), sizeof(obsolete) - strlen(obsolete), " %s %s", a, argv[i]);
        }
        else if (!strcmp(a, "--no-mnk"))
            snprintf(obsolete + strlen(obsolete), sizeof(obsolete) - strlen(obsolete), " %s", a);
        else if (!strcmp(a, "--no-rumble"))
            AddInputOverride(o, "rumble", "false");
        else if (!strcmp(a, "--background-input"))
            AddInputOverride(o, "background_input", "true");
        else if (!strcmp(a, "--no-xinput"))
            AddInputOverride(o, "backend", "sdl");
        else if (!strcmp(a, "--offscreen"))
            o.offscreen = true;
        else if (!strcmp(a, "--autopress") && hasValue)
            Copy(o.autopress, argv[++i]);
        else if (!strcmp(a, "--help") || !strcmp(a, "--h"))
            o.help = true;
        else
        {
            snprintf(unknown + strlen(unknown), sizeof(unknown) - strlen(unknown), " %s", a);
            gameArgv[n++] = argv[i];
        }
    }
    gameArgv[n] = NULL;

    MakeAbsolute(o.dataRoot);
    MakeAbsolute(o.cacheDir);
    if (o.logPath[0])
        MakeAbsolute(o.logPath);
    MakeAbsolute(o.dumpDir);
    if (o.savesDir[0])
        MakeAbsolute(o.savesDir);
    if (inputConfigGiven)
    {
        if (o.inputConfig[0])
        {
            MakeAbsolute(o.inputConfig);
            // the file's directory is the config directory (gamecontrollerdb.txt next to it)
            Copy(o.configDir, o.inputConfig);
            char* slash = NULL;
            for (char* p = o.configDir; *p; ++p)
                if (*p == '\\' || *p == '/')
                    slash = p;
            if (slash)
                *slash = 0;
        }
    }
    else
    {
        MakeAbsolute(o.configDir);
        Join(o.inputConfig, o.configDir, "input.ini");
    }
    static char migrateNote[3 * kMaxPath];
    migrateNote[0] = 0;
    if (!configDirGiven && !inputConfigGiven)
        MigrateOldConfig(o.configDir, o.exeDir, migrateNote, sizeof(migrateNote));
    const char* rootNote = NormaliseDataRoot(o.dataRoot);

    // Video settings: video.ini (in the config directory unless given), then the command line.
    if (videoConfigGiven)
    {
        if (o.videoConfig[0])
            MakeAbsolute(o.videoConfig);
    }
    else
        Join(o.videoConfig, o.configDir, "video.ini");
    static char videoNote[kMaxPath + 64];
    videoNote[0] = 0;
    LoadVideoConfig(o, bad, sizeof(bad), videoNote, sizeof(videoNote));
    ApplyVideoLines(o, gVideoOverrides, "command line", bad, sizeof(bad));
    gSavedFpsCapAuto = o.fpsCap == kFpsCapAuto;
    if (o.fpsCap == kFpsCapAuto)
    {
        const unsigned hz = MonitorRefreshRate();
        o.fpsCap = hz >= 30 && hz <= 1000 ? hz : 240;
    }
    gBootOptions = o;
    gSavedOptions = o;

    if (options)
        *options = o;

    // The log is not open yet when this runs; the notes are logged by PlatformStartup through
    // these statics.
    static char notes[1600 + 3 * kMaxPath];
    notes[0] = 0;
    if (unknown[0])
        snprintf(notes + strlen(notes), sizeof(notes) - strlen(notes),
                 "[sk8pc] options: unknown --options passed to the game:%s\n", unknown);
    if (obsolete[0])
        snprintf(notes + strlen(notes), sizeof(notes) - strlen(notes),
                 "[sk8pc] options: obsolete option(s) ignored (keyboard + mouse input was removed):%s\n",
                 obsolete);
    if (bad[0])
        snprintf(notes + strlen(notes), sizeof(notes) - strlen(notes),
                 "[sk8pc] options: ignored bad values:%s\n", bad);
    if (rootNote)
        snprintf(notes + strlen(notes), sizeof(notes) - strlen(notes), "[sk8pc] options: %s (%s)\n",
                 rootNote, o.dataRoot);
    if (migrateNote[0])
        snprintf(notes + strlen(notes), sizeof(notes) - strlen(notes), "%s", migrateNote);
    if (videoNote[0])
        snprintf(notes + strlen(notes), sizeof(notes) - strlen(notes), "%s", videoNote);
    snprintf(notes + strlen(notes), sizeof(notes) - strlen(notes),
             "[sk8pc] video: window %ux%u%s, render %s%ux%u scale %.2f, aspect %s%.3f, msaa %d, vsync %d, fps cap %u, "
             "anisotropy %u, hud spread %d, motion blur %d, depth of field %d, color tint %d, fx reference fps %.1f (%s)\n",
             o.width, o.height, o.fullscreen ? " full screen" : "", o.renderWidth ? "" : "auto ", o.renderWidth,
             o.renderHeight, o.renderScale, o.aspect > 0.0f ? "" : "auto ", o.aspect, o.msaa, o.vsync, o.fpsCap,
             o.anisotropy, o.hudSpread ? 1 : 0, o.motionBlur ? 1 : 0, o.depthOfField ? 1 : 0,
             o.colorTint ? 1 : 0, o.fxReferenceFps,o.videoConfig[0] ? o.videoConfig : "no video.ini");
    gSk8OptionNotes = notes;
    return n;
}

// ---- video settings changed at run time ------------------------------------------------------------------------

namespace {

VideoSettingsListener gVideoListener = NULL;

bool ReadWholeFile(const char* path, char** out, size_t* size)
{
    *out = NULL;
    *size = 0;
#if defined(_WIN32)
    wchar_t wide[kMaxPath];
    if (!Utf8ToWide(path, wide, kMaxPath))
        return false;
    FILE* f = _wfopen(wide, L"rb");
#else
    FILE* f = fopen(path, "rb");
#endif
    if (!f)
        return true;   // missing: empty
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0 || n > (1 << 20))
    {
        fclose(f);
        return false;
    }
    *out = (char*)malloc((size_t)n + 1);
    if (!*out)
    {
        fclose(f);
        return false;
    }
    *size = fread(*out, 1, (size_t)n, f);
    (*out)[*size] = 0;
    fclose(f);
    return true;
}

} // namespace

bool WriteIniKey(const char* path, const char* key, const char* value)
{
    if (!path || !path[0] || !key || !value)
        return false;
    char* text = NULL;
    size_t size = 0;
    if (!ReadWholeFile(path, &text, &size))
        return false;
#if defined(_WIN32)
    const bool crlf = text ? strstr(text, "\r\n") != NULL : true;
#else
    const bool crlf = text ? strstr(text, "\r\n") != NULL : false;
#endif
    const char* eolText = crlf ? "\r\n" : "\n";
    const size_t keyLen = strlen(key);
    // The new file: the old one plus at most one line.
    const size_t cap = size + keyLen + strlen(value) + 16;
    char* out = (char*)malloc(cap);
    if (!out)
    {
        free(text);
        return false;
    }
    size_t o = 0;
    bool done = false;
    const char* p = text ? text : "";
    while (*p)
    {
        const char* eol = strchr(p, '\n');
        const char* next = eol ? eol + 1 : p + strlen(p);
        const char* s = p;
        while (s < next && (*s == ' ' || *s == '\t'))
            ++s;
        bool match = false;
        bool spaced = false;
        if (!done && (size_t)(next - s) > keyLen && !_strnicmp(s, key, keyLen))
        {
            const char* e = s + keyLen;
            spaced = *e == ' ' || *e == '\t';
            while (*e == ' ' || *e == '\t')
                ++e;
            match = *e == '=';
        }
        if (match)
        {
            o += (size_t)snprintf(out + o, cap - o, spaced ? "%s = %s%s" : "%s=%s%s", key, value, eolText);
            done = true;
        }
        else
        {
            memcpy(out + o, p, (size_t)(next - p));
            o += (size_t)(next - p);
        }
        p = next;
    }
    if (!done)
    {
        if (o > 0 && out[o - 1] != '\n')
            o += (size_t)snprintf(out + o, cap - o, "%s", eolText);
        o += (size_t)snprintf(out + o, cap - o, "%s=%s%s", key, value, eolText);
    }
    free(text);
#if defined(_WIN32)
    wchar_t wide[kMaxPath];
    FILE* f = Utf8ToWide(path, wide, kMaxPath) ? _wfopen(wide, L"wb") : NULL;
#else
    FILE* f = fopen(path, "wb");
#endif
    bool ok = false;
    if (f)
    {
        ok = fwrite(out, 1, o, f) == o;
        ok = fclose(f) == 0 && ok;
    }
    free(out);
    if (!ok)
        Logf("[sk8pc] settings: could not write %s=%s to %s\n", key, value, path);
    return ok;
}

const Options& GetSavedVideoOptions()
{
    return gSavedOptions;
}

const Options& GetBootOptions()
{
    return gBootOptions;
}

bool VideoFpsCapAuto()
{
    return gSavedFpsCapAuto;
}

void SetVideoSettingsListener(VideoSettingsListener listener)
{
    gVideoListener = listener;
}

bool SetVideoSetting(const char* key, const char* value, bool live)
{
    Options saved = gSavedOptions;
    if (!SetVideoKey(saved, key, value))
        return false;
    const bool fpsAuto = saved.fpsCap == kFpsCapAuto;
    if (fpsAuto)
    {
        const unsigned hz = MonitorRefreshRate();
        saved.fpsCap = hz >= 30 && hz <= 1000 ? hz : 240;
    }
    if (!_stricmp(key, "fps_cap"))
        gSavedFpsCapAuto = fpsAuto;
    gSavedOptions = saved;
    WriteIniKey(gOptions.videoConfig, key, value);
    if (live)
    {
        Options run = gOptions;
        SetVideoKey(run, key, value);
        if (run.fpsCap == kFpsCapAuto)
            run.fpsCap = saved.fpsCap;
        gOptions = run;
        if (gVideoListener)
            gVideoListener();
    }
    Logf("[sk8pc] settings: video %s=%s (%s)\n", key, value, live ? "applied" : "next launch");
    return true;
}

} // namespace sk8pc
