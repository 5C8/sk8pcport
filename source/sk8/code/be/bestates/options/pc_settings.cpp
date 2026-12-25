// PC port: the PC rows of the game's own options screens (pc_settings.h).

/// \file
/// Sk8::PcSettings: rows, values and how each applies. video.ini / input.ini are written through the platform layer
/// (sk8pc::SetVideoSetting, sk8pc::InputSetSetting), the one place the settings live; the game's profile save is not
/// involved.

#include "pc_settings.h"

#if defined(SK8_PC_SETTINGS)

#include "Localizer/localizer.hpp"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "sk8pc/input.h"
#include "sk8pc/options.h"
#include "sk8pc/window.h"
#include "sk8mods/sk8mods.h"

#include <stdio.h>
#include <string.h>

namespace Sk8 {
namespace PcSettings {

namespace {

enum DisplayRow
{
    kRow_WindowMode,
    kRow_Resolution,
    kRow_RenderScale,
    kRow_Aspect,
    kRow_Msaa,
    kRow_Vsync,
    kRow_FrameCap,
    kRow_Anisotropy,
    kRow_HudSpread,
    kRow_MotionBlur,
    kRow_DepthOfField,
    kRow_ColorTint,
    kRow_EffectsLink,   // DISPLAY SETTINGS' EFFECTS row: opens kPage_Effects (no value)
    kRow_DebugOverlays,
    kRow_DisplayCount
};

enum SettingsRow
{
    kRow_RumbleStrength,
    kRow_InputBackend,
    kRow_SettingsCount
};

const unsigned kRenderScales[] = { 50, 67, 75, 100, 125, 150, 200 };   // percent
const struct { const char *value; const char *label; float aspect; } kAspects[] =
{
    { "auto", "WINDOW", 0.0f },
    { "16:9", "16:9", 16.0f / 9.0f },
    { "16:10", "16:10", 16.0f / 10.0f },
    { "21:9", "21:9", 21.0f / 9.0f },
    { "32:9", "32:9", 32.0f / 9.0f },
    { "4:3", "4:3", 4.0f / 3.0f },
    { "5:4", "5:4", 5.0f / 4.0f },
};
const int kMsaa[] = { 1, 2, 4, 8 };
const unsigned kFrameCaps[] = { 0 /* auto */, 30, 60, 75, 120, 144, 165, 240, 1000 /* none */ };
const unsigned kAnisotropy[] = { 0, 2, 4, 8, 16 };
const unsigned kRumbleStrengths[] = { 0, 25, 50, 75, 100, 125, 150, 175, 200 };
const char *const kBackends[] = { "auto", "xinput", "sdl" };
const char *const kBackendLabels[] = { "AUTO", "XINPUT", "SDL" };

#define PC_COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

// Full screen state asked for and not yet seen (RequestGameWindowFullscreen applies at the next message pump).
int gFullscreenAsked = -1;

// Monitor modes for the resolution row (GetDisplayModes), read once.
enum { kMaxModes = 48 };
unsigned gModeW[kMaxModes];
unsigned gModeH[kMaxModes];
int gModeCount = -1;

void LoadModes()
{
    if (gModeCount >= 0)
        return;
    gModeCount = (int)sk8pc::GetDisplayModes(gModeW, gModeH, kMaxModes);
    if (gModeCount == 0)
    {
        static const unsigned w[] = { 1280, 1600, 1920, 2560, 3840 };
        static const unsigned h[] = { 720, 900, 1080, 1440, 2160 };
        for (int i = 0; i < 5; ++i)
        {
            gModeW[i] = w[i];
            gModeH[i] = h[i];
        }
        gModeCount = 5;
    }
}

const char *OnOff(bool on)
{
    // The game's own localized On / Off (packed Localizer strings; ASCII passes through unchanged).
    const char *s = EA::Localizer::LocalizerManager::GetPackedString(const_cast<char *>(on ? "ID_COMMON_ON" : "ID_COMMON_OFF"), false);
    return s != NULL ? s : (on ? "ON" : "OFF");
}

bool Fullscreen()
{
    if (gFullscreenAsked >= 0 && (gFullscreenAsked != 0) == sk8pc::IsGameWindowFullscreen())
        gFullscreenAsked = -1;
    return gFullscreenAsked >= 0 ? gFullscreenAsked != 0 : sk8pc::IsGameWindowFullscreen();
}

// Index of the value nearest `v` in a table (ascending).
int Nearest(const unsigned *table, int count, unsigned v)
{
    int best = 0;
    for (int i = 1; i < count; ++i)
    {
        const unsigned d = table[i] > v ? table[i] - v : v - table[i];
        const unsigned b = table[best] > v ? table[best] - v : v - table[best];
        if (d < b)
            best = i;
    }
    return best;
}

int AspectIndex(float aspect)
{
    int best = 0;
    if (aspect <= 0.0f)
        return 0;
    float bestDiff = 1e9f;
    for (int i = 1; i < PC_COUNT(kAspects); ++i)
    {
        const float d = kAspects[i].aspect > aspect ? kAspects[i].aspect - aspect : aspect - kAspects[i].aspect;
        if (d < bestDiff)
        {
            bestDiff = d;
            best = i;
        }
    }
    return bestDiff < 0.01f ? best : -1;   // -1: a custom aspect from video.ini
}

int ResolutionIndex(unsigned w, unsigned h)
{
    LoadModes();
    for (int i = 0; i < gModeCount; ++i)
        if (gModeW[i] == w && gModeH[i] == h)
            return i;
    return -1;
}

// The current index of a display row and its value count (the value list of Change).
int DisplayIndex(int row, int *count)
{
    const sk8pc::Options &o = sk8pc::GetOptions();
    switch (row)
    {
    case kRow_WindowMode:
        *count = 2;
        return Fullscreen() ? 1 : 0;
    case kRow_Resolution:
    {
        // WINDOW (the window's size, following it), then the monitor's modes.
        LoadModes();
        *count = gModeCount + 1;
        if (o.renderWidth == 0 || o.renderHeight == 0)
            return 0;
        const int mode = ResolutionIndex(o.renderWidth, o.renderHeight);
        return mode < 0 ? -1 : mode + 1;
    }
    case kRow_RenderScale:
        *count = PC_COUNT(kRenderScales);
        return Nearest(kRenderScales, *count, (unsigned)(o.renderScale * 100.0f + 0.5f));
    case kRow_Aspect:
        *count = PC_COUNT(kAspects);
        return AspectIndex(o.aspect);
    case kRow_Msaa:
    {
        *count = PC_COUNT(kMsaa);
        const int m = o.msaa < 0 ? 4 : o.msaa;
        for (int i = 0; i < *count; ++i)
            if (kMsaa[i] == m)
                return i;
        return 2;
    }
    case kRow_Vsync:
        *count = 2;
        return o.vsync > 0 ? 1 : 0;
    case kRow_FrameCap:
        *count = PC_COUNT(kFrameCaps);
        if (sk8pc::VideoFpsCapAuto())
            return 0;
        if (o.fpsCap == 0)
            return *count - 1;
        return 1 + Nearest(kFrameCaps + 1, *count - 2, o.fpsCap);
    case kRow_Anisotropy:
        *count = PC_COUNT(kAnisotropy);
        return Nearest(kAnisotropy, *count, o.anisotropy);
    case kRow_HudSpread:
        *count = 2;
        return o.hudSpread ? 1 : 0;
    case kRow_MotionBlur:
        *count = 2;
        return o.motionBlur ? 1 : 0;
    case kRow_DepthOfField:
        *count = 2;
        return o.depthOfField ? 1 : 0;
    case kRow_ColorTint:
        *count = 2;
        return o.colorTint ? 1 : 0;
    case kRow_DebugOverlays:
        *count = 2;
        return sk8pc::GetDebugOverlays() ? 1 : 0;
    }
    *count = 0;
    return 0;
}

int SettingsIndex(int row, int *count)
{
    switch (row)
    {
    case kRow_RumbleStrength:
        *count = PC_COUNT(kRumbleStrengths);
        return Nearest(kRumbleStrengths, *count, sk8pc::InputRumbleStrength());
    case kRow_InputBackend:
    {
        *count = PC_COUNT(kBackends);
        const char *b = sk8pc::InputBackendSetting(true);
        for (int i = 0; i < *count; ++i)
            if (strcmp(b, kBackends[i]) == 0)
                return i;
        return 0;
    }
    }
    *count = 0;
    return 0;
}

// Sets a display row to the value at `index`.
void SetDisplay(int row, int index)
{
    char buf[32];
    switch (row)
    {
    // The render size settings apply live: the renderer remakes its targets between frames once the size
    // settles (render/pc_resize.cpp); window mode switches the window (the render size follows with WINDOW).
    case kRow_WindowMode:
        gFullscreenAsked = index != 0 ? 1 : 0;
        sk8pc::RequestGameWindowFullscreen(index != 0);
        sk8pc::SetVideoSetting("fullscreen", index != 0 ? "true" : "false", true);
        break;
    case kRow_Resolution:
        if (index == 0)
            snprintf(buf, sizeof(buf), "auto");
        else
        {
            LoadModes();
            snprintf(buf, sizeof(buf), "%ux%u", gModeW[index - 1], gModeH[index - 1]);
        }
        sk8pc::SetVideoSetting("render_size", buf, true);
        break;
    case kRow_RenderScale:
        snprintf(buf, sizeof(buf), "%.2f", kRenderScales[index] / 100.0f);
        sk8pc::SetVideoSetting("render_scale", buf, true);
        break;
    case kRow_Aspect:
        sk8pc::SetVideoSetting("aspect", kAspects[index].value, true);
        break;
    case kRow_Msaa:
        if (kMsaa[index] == 1)
            snprintf(buf, sizeof(buf), "off");
        else
            snprintf(buf, sizeof(buf), "%d", kMsaa[index]);
        sk8pc::SetVideoSetting("msaa", buf, true);
        break;
    case kRow_Vsync:
        sk8pc::SetVideoSetting("vsync", index != 0 ? "true" : "false", true);
        break;
    case kRow_FrameCap:
        if (index == 0)
            snprintf(buf, sizeof(buf), "auto");
        else
            snprintf(buf, sizeof(buf), "%u", index == PC_COUNT(kFrameCaps) - 1 ? 0u : kFrameCaps[index]);
        sk8pc::SetVideoSetting("fps_cap", buf, true);
        break;
    case kRow_Anisotropy:
        snprintf(buf, sizeof(buf), "%u", kAnisotropy[index]);
        sk8pc::SetVideoSetting("anisotropy", buf, true);
        break;
    case kRow_HudSpread:
        sk8pc::SetVideoSetting("hud_spread", index != 0 ? "true" : "false", true);
        // The HUD movie's edge offset (FrontEndManager::SetScreenSize); debug text follows by itself.
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().RefreshScreenSize();
        break;
    case kRow_MotionBlur:
        // The debug menu's Enable Motion Blur follows at the next frame (render/renderman.cpp MotionBlurOn).
        sk8pc::SetVideoSetting("motion_blur", index != 0 ? "true" : "false", true);
        break;
    case kRow_DepthOfField:
        // PostFX::Apply reads it each frame.
        sk8pc::SetVideoSetting("depth_of_field", index != 0 ? "true" : "false", true);
        break;
    case kRow_ColorTint:
        // The debug menu's Enable Color Tint follows at the next frame (render/renderman.cpp ColorTintOn).
        sk8pc::SetVideoSetting("color_tint", index != 0 ? "true" : "false", true);
        break;
    case kRow_DebugOverlays:
        sk8pc::SetVideoSetting("debug_overlays", index != 0 ? "true" : "false", true);
        sk8pc::SetDebugOverlays(index != 0);
        break;
    }
}

void SetSettings(int row, int index)
{
    char buf[16];
    switch (row)
    {
    case kRow_RumbleStrength:
        snprintf(buf, sizeof(buf), "%u", kRumbleStrengths[index]);
        sk8pc::InputSetSetting("rumble_strength", buf, true);
        break;
    case kRow_InputBackend:
        // Live: the input system shuts its drivers down and starts the new backend's (InputSetSetting).
        sk8pc::InputSetSetting("backend", kBackends[index], true);
        break;
    }
}

} // namespace

namespace {

const char *TextOf(bool display, int row)
{
    static char text[160];
    const sk8pc::Options &o = sk8pc::GetOptions();
    int count = 0;
    text[0] = 0;
    if (display)
    {
        const int index = DisplayIndex(row, &count);
        switch (row)
        {
        case kRow_WindowMode:
            snprintf(text, sizeof(text), "#WINDOW MODE: %s", index != 0 ? "BORDERLESS FULLSCREEN" : "WINDOWED");
            break;
        case kRow_Resolution:
            if (index == 0)
                snprintf(text, sizeof(text), "#RESOLUTION: WINDOW");
            else
                snprintf(text, sizeof(text), "#RESOLUTION: %u x %u", o.renderWidth, o.renderHeight);
            break;
        case kRow_RenderScale:
            snprintf(text, sizeof(text), "#RENDER SCALE: %u%%", kRenderScales[index]);
            break;
        case kRow_Aspect:
            if (index < 0)
                snprintf(text, sizeof(text), "#ASPECT RATIO: %.2f:1", o.aspect);
            else
                snprintf(text, sizeof(text), "#ASPECT RATIO: %s", kAspects[index].label);
            break;
        case kRow_Msaa:
            if (kMsaa[index] == 1)
                snprintf(text, sizeof(text), "#ANTI-ALIASING (MSAA): %s", OnOff(false));
            else
                snprintf(text, sizeof(text), "#ANTI-ALIASING (MSAA): %dX", kMsaa[index]);
            break;
        case kRow_Vsync:
            snprintf(text, sizeof(text), "#VSYNC: %s", OnOff(index != 0));
            break;
        case kRow_FrameCap:
            if (index == 0)
                snprintf(text, sizeof(text), "#FRAME RATE LIMIT: AUTO (%u)", o.fpsCap);
            else if (index == count - 1)
                snprintf(text, sizeof(text), "#FRAME RATE LIMIT: %s", OnOff(false));
            else
                snprintf(text, sizeof(text), "#FRAME RATE LIMIT: %u", kFrameCaps[index]);
            break;
        case kRow_Anisotropy:
            if (kAnisotropy[index] == 0)
                snprintf(text, sizeof(text), "#ANISOTROPIC FILTERING: %s", OnOff(false));
            else
                snprintf(text, sizeof(text), "#ANISOTROPIC FILTERING: %uX", kAnisotropy[index]);
            break;
        case kRow_HudSpread:
            snprintf(text, sizeof(text), "#HUD AT SCREEN EDGES: %s", OnOff(index != 0));
            break;
        case kRow_MotionBlur:
            snprintf(text, sizeof(text), "#MOTION BLUR: %s", OnOff(index != 0));
            break;
        case kRow_DepthOfField:
            snprintf(text, sizeof(text), "#DEPTH OF FIELD: %s", OnOff(index != 0));
            break;
        case kRow_ColorTint:
            snprintf(text, sizeof(text), "#COLOR TINT: %s", OnOff(index != 0));
            break;
        case kRow_EffectsLink:
            snprintf(text, sizeof(text), "#EFFECTS");
            break;
        case kRow_DebugOverlays:
            snprintf(text, sizeof(text), "#DEBUG OVERLAYS: %s", OnOff(index != 0));
            break;
        }
    }
    else
    {
        const int index = SettingsIndex(row, &count);
        switch (row)
        {
        case kRow_RumbleStrength:
            snprintf(text, sizeof(text), "#RUMBLE STRENGTH: %u%%", kRumbleStrengths[index]);
            break;
        case kRow_InputBackend:
            snprintf(text, sizeof(text), "#CONTROLLER BACKEND: %s", kBackendLabels[index]);
            break;
        }
    }
    (void)o;
    return text;
}

void ChangeOf(bool display, int row, int dir)
{
    int count = 0;
    int index = display ? DisplayIndex(row, &count) : SettingsIndex(row, &count);
    if (count <= 0)
        return;
    // Every row cycles, as the game's own option rows do: A and Right go to the next value, Left to the previous
    // one, both wrapping round (an ON / OFF row flips on every press).
    int next;
    if (index < 0)
        next = dir < 0 ? count - 1 : 0;   // a value from video.ini that no entry has: start from an end
    else
        next = (index + (dir < 0 ? count - 1 : 1)) % count;
    if (next == index)
        return;
    if (display)
        SetDisplay(row, next);
    else
        SetSettings(row, next);
    FE::GlobalFEPlaySound(dir < 0 ? FE::FE_SOUND_OPTIONS_OFF : FE::FE_SOUND_OPTIONS_ON);
}


// The rows of each page: display rows (true) or controller rows (false), by id.
struct RowRef
{
    bool display;
    int id;
};
const RowRef kVideoRows[] = {
    { true, kRow_WindowMode }, { true, kRow_Resolution }, { true, kRow_RenderScale }, { true, kRow_Aspect },
    { true, kRow_Msaa }, { true, kRow_Vsync }, { true, kRow_FrameCap }, { true, kRow_Anisotropy },
};
const RowRef kControlsRows[] = { { false, kRow_RumbleStrength }, { false, kRow_InputBackend } };
const RowRef kDisplayExtraRows[] = { { true, kRow_HudSpread }, { true, kRow_EffectsLink }, { true, kRow_DebugOverlays } };
const RowRef kEffectsRows[] = { { true, kRow_MotionBlur }, { true, kRow_DepthOfField }, { true, kRow_ColorTint } };
const char *const kLinks[] = { "#VIDEO SETTINGS", "#CONTROLLER SETTINGS", "#MODS" };

int gSettingsGameRows = 0;
const int kMenuVisibleRows = 8;   // every list of the game's options movie (see ChangePcRow)

// MODS is a link of the Settings page when a mod is compiled in and the page stays within the menu's rows; else
// (career, signed in: 6 game rows + 3 links) it is the last row of the CONTROLLER SETTINGS page.
bool ModsOnSettingsPage()
{
    return sk8mods::RowCount() > 0 && gSettingsGameRows + PC_COUNT(kLinks) <= kMenuVisibleRows;
}
bool ModsOnControlsPage()
{
    return sk8mods::RowCount() > 0 && !ModsOnSettingsPage();
}

// The links shown: MODS only when a mod is compiled in and fits (with none the page is as before).
int LinkCount()
{
    return ModsOnSettingsPage() ? PC_COUNT(kLinks) : PC_COUNT(kLinks) - 1;
}

// A row of the MODS page: "#<LABEL>: ON / OFF / ON (RESTART) / OFF (<note>)".
const char *ModText(int row)
{
    static char text[96];
    sk8mods::Value v = sk8mods::kValue_Off;
    const char *label = sk8mods::RowLabel(row, &v);
    if (v == sk8mods::kValue_NeedsData)   // data not installed (sk8mods::SetDataMissing): "OFF (NEEDS SKATE 3 DATA)"
    {
        const char *note = sk8mods::RowNote(row);
        snprintf(text, sizeof(text), "#%s: %s (%s)", label, OnOff(false), note ? note : "NO DATA");
        return text;
    }
    snprintf(text, sizeof(text), "#%s: %s%s", label, OnOff(v != sk8mods::kValue_Off),
             v == sk8mods::kValue_OnRestart ? " (RESTART)" : "");
    return text;
}

const RowRef *RowsOf(Page page, int *count)
{
    switch (page)
    {
    case kPage_Video:        *count = PC_COUNT(kVideoRows); return kVideoRows;
    case kPage_Controls:     *count = PC_COUNT(kControlsRows); return kControlsRows;
    case kPage_DisplayExtra: *count = PC_COUNT(kDisplayExtraRows); return kDisplayExtraRows;
    case kPage_Effects:      *count = PC_COUNT(kEffectsRows); return kEffectsRows;
    default:                 *count = 0; return NULL;
    }
}

} // namespace

void SetSettingsGameRows(int rows)
{
    gSettingsGameRows = rows;
}

bool IsModsLinkRow(Page page, int row)
{
    return page == kPage_Controls && ModsOnControlsPage() && row == PC_COUNT(kControlsRows);
}

bool IsEffectsLinkRow(Page page, int row)
{
    int count = 0;
    const RowRef *rows = RowsOf(page, &count);
    return row >= 0 && row < count && rows[row].display && rows[row].id == kRow_EffectsLink;
}

int GetCount(Page page)
{
#if defined(SK8_ONLINE_ON)
    if (page == kPage_PauseOnline)
        return Sk8Online::PauseRowCount();
    if (page == kPage_ChallengeOptions)
        return Sk8Online::ChallengeOptionCount();
#endif
    if (page == kPage_SettingsLinks)
        return LinkCount();
    if (page == kPage_Controls && ModsOnControlsPage())
        return PC_COUNT(kControlsRows) + 1;
    if (page == kPage_Mods)
        return sk8mods::RowCount();
    int count = 0;
    RowsOf(page, &count);
    return count;
}

const char *GetText(Page page, int row)
{
#if defined(SK8_ONLINE_ON)
    if (page == kPage_PauseOnline)
        return Sk8Online::PauseRowText(row);
    if (page == kPage_ChallengeOptions)
        return Sk8Online::ChallengeOptionText(row);
#endif
    if (page == kPage_SettingsLinks)
        return row >= 0 && row < LinkCount() ? kLinks[row] : "#";
    if (page == kPage_Mods)
        return row >= 0 && row < sk8mods::RowCount() ? ModText(row) : "#";
    if (IsModsLinkRow(page, row))
        return kLinks[2];
    int count = 0;
    const RowRef *rows = RowsOf(page, &count);
    return row >= 0 && row < count ? TextOf(rows[row].display, rows[row].id) : "#";
}

bool IsEnabled(Page page, int row)
{
#if defined(SK8_ONLINE_ON)
    if (page == kPage_PauseOnline)
        return Sk8Online::PauseRowEnabled(row);
#endif
    (void)page;
    (void)row;
    return true;
}

void Change(Page page, int row, int dir)
{
#if defined(SK8_ONLINE_ON)
    if (page == kPage_ChallengeOptions)
    {
        if (row >= 0 && row < Sk8Online::ChallengeOptionCount())
        {
            Sk8Online::ChallengeOptionChange(row, dir);
            FE::GlobalFEPlaySound(dir < 0 ? FE::FE_SOUND_OPTIONS_OFF : FE::FE_SOUND_OPTIONS_ON);
        }
        return;
    }
#endif
    if (page == kPage_Mods)
    {
        if (sk8mods::RowChange(row, dir))
            FE::GlobalFEPlaySound(dir < 0 ? FE::FE_SOUND_OPTIONS_OFF : FE::FE_SOUND_OPTIONS_ON);
        return;
    }
    int count = 0;
    const RowRef *rows = RowsOf(page, &count);
    if (row >= 0 && row < count)
        ChangeOf(rows[row].display, rows[row].id, dir);
}

} // namespace PcSettings
} // namespace Sk8

#endif // SK8_PC_SETTINGS
