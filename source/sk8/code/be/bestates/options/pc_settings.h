// PC port: the PC rows of the game's own options screens.

/// \file
/// Sk8::PcSettings: the video and controller settings of the PC port (video.ini / input.ini, docs/video_settings.md)
/// as rows of the game's options screens, in the pause menu (BackEndState_Options) and in the main menu's Options
/// (BackEndState_MainMenuOptions): the Settings page gets two entries, VIDEO SETTINGS and CONTROLLER SETTINGS,
/// that open PC pages drawn with the Display / Settings screen states of the same movie; the Display page gets
/// HUD AT SCREEN EDGES and DEBUG OVERLAYS after the game's rows. No list grows past the menu's 8 visible rows (the
/// game's lists never scroll; a refreshed, scrolled list loses the selected row's text). The rows behave like the
/// game's option rows ("VIBRATION: ON"): A / Right step to the next value, Left to the previous one, wrapping round;
/// the menu shows "<LABEL>: <VALUE>". Every setting applies at once (the render size ones through a live render size
/// change, render/pc_resize.cpp).
///
/// The labels are English in every language (the Localizer tables have no PC strings); On / Off come from the
/// game's own ID_COMMON_ON / ID_COMMON_OFF.

#ifndef BE_BESTATES_OPTIONS_PC_SETTINGS_H
#define BE_BESTATES_OPTIONS_PC_SETTINGS_H

#if defined _MSC_VER
    #pragma once
#endif

#if !defined(EA_PLATFORM_XENON)
#define SK8_PC_SETTINGS 1
#endif

namespace Sk8 {
namespace PcSettings {

enum Page
{
    kPage_Video = 0,          ///< "VIDEO SETTINGS": its own page (the Display screen state, "DISPLAY SETTINGS")
    kPage_Controls = 1,       ///< "CONTROLLER SETTINGS": its own page (the Settings screen state, "SETTINGS")
    kPage_DisplayExtra = 2,   ///< after the game's Display rows (HUD at screen edges, EFFECTS link, debug overlays)
    kPage_SettingsLinks = 3,  ///< after the game's Settings rows: the entries that open the pages above (and MODS)
    kPage_Mods = 4,           ///< "MODS": one row per compiled-in mod (mods/sk8mods; the Settings screen state); the
                              ///< MODS link is shown only when a mod is compiled in
    kPage_Effects = 5,        ///< "EFFECTS" (from DISPLAY SETTINGS; the Display screen state): motion blur, depth of
                              ///< field, color tint
    kPage_PauseOnline = 6,    ///< after the pause menu's own rows, an online game's host's: CHALLENGE OPTIONS (lobby
                              ///< skate; opens the page below) or END CHALLENGE (a Spot Battle in play; asks first)
    kPage_ChallengeOptions = 7 ///< "CHALLENGE OPTIONS": the room's challenge's options (port/online/game/options.cpp; the
                              ///< Settings screen state); Back returns to the pause menu
};

/// Whether a row can be picked (a greyed one cannot: CHALLENGE OPTIONS of a challenge without options).
bool IsEnabled(Page page, int row);

/// The number of game rows above the Settings links (set by the options screen before it counts its rows). The
/// menu shows 8 rows: when the game rows and the three links would need more (GAME SETTINGS in career, signed in:
/// 6 + 3), the MODS link moves to the end of the CONTROLLER SETTINGS page.
void SetSettingsGameRows(int rows);

/// Whether the CONTROLLER SETTINGS row opens the MODS page (the moved MODS link).
bool IsModsLinkRow(Page page, int row);

/// Whether the row is DISPLAY SETTINGS' EFFECTS row (opens kPage_Effects; Back returns to DISPLAY SETTINGS).
bool IsEffectsLinkRow(Page page, int row);

/// The number of PC rows on a page.
int GetCount(Page page);

/// The row's menu text, "#<label>: <value>" (a literal for the Apt text fields; static buffer).
const char *GetText(Page page, int row);

/// Steps the row's value: dir +1 (Right) and 0 (A) to the next value, -1 (Left) to the previous one, wrapping round.
/// Saves it (video.ini / input.ini), applies it when it can change while running, plays the options sound.
void Change(Page page, int row, int dir);

} // namespace PcSettings
} // namespace Sk8

#endif // BE_BESTATES_OPTIONS_PC_SETTINGS_H
