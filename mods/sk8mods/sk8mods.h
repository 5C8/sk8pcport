// sk8mods.h - the PC port's mods framework (mods/README.md): a registry of the mods compiled into this build,
// their on/off setting (mods.ini in the config directory, --mod name=on|off for one run), the rows of the
// MODS settings page and the data overlays (data\mods\<name>\, listed by <name>.index).
//
// It knows nothing about any particular mod. With no mod compiled in, nothing registers: the MODS link is not
// shown and every game path maps as before. Part of the platform layer (sk8_platform), so the path mapping
// (sk8pc::MapGamePath) can ask it. Plain C++ without game headers.
#ifndef SK8MODS_SK8MODS_H
#define SK8MODS_SK8MODS_H

#include <stddef.h>

/// How the player starts the game, for messages ("start " SK8MODS_GAME_EXE " --skate3-data").
#if defined(_WIN32)
#define SK8MODS_GAME_EXE "sk8.exe"
#else
#define SK8MODS_GAME_EXE "./sk8"
#endif

namespace sk8mods {

enum { kMaxMods = 8, kMaxRows = 16 };

/// A mod's on/off state as the settings page shows it.
enum Value
{
    kValue_Off = 0,
    kValue_On = 1,
    kValue_OnRestart = 2,  ///< switched on, but its data was not loaded at boot: takes effect at the next start
    kValue_NeedsData = 3   ///< its data is not installed (SetDataMissing): shown OFF with the reason, cannot be switched on
};

/// Registers a mod (once; later calls return the same index). The setting is read from mods.ini
/// ("<name> = on|off", missing: defaultOn) and from --mod <name>=on|off (this run only, wins).
/// Returns the mod's index, or -1 when the table is full.
int Register(const char *name, const char *label, bool defaultOn);

/// The setting the mod booted with (what the game loaded at boot depends on this one).
bool EnabledAtBoot(const char *name);
/// The setting now (the MODS page can change it while running).
bool Enabled(const char *name);
/// Changes the setting and writes it to mods.ini. Calls the mod's listener (SetListener).
void SetEnabled(const char *name, bool on);

/// Called after the setting of a mod changed at run time (main thread).
typedef void (*Listener)(bool on);
void SetListener(const char *name, Listener listener);

/// Marks that the mod's data was (or was not) loaded at boot: "ON (RESTART)" is shown when it is switched on
/// without its data.
void SetDataLoaded(const char *name, bool loaded);

/// Marks that the mod's data is not installed at all (e.g. it must be built from another game the player supplies):
/// the MODS row shows "OFF" + `note` (short, upper case, e.g. "NEEDS SKATE 3 DATA") and cannot be switched on; the
/// mods.ini setting is kept, so the mod comes on by itself once its data is there. `logHint` goes to the log once.
void SetDataMissing(const char *name, const char *note, const char *logHint);
/// True when <dataRoot>\data\mods\<name>\<name>.index exists (the mod's data overlay is installed).
bool HasOverlay(const char *name);
/// The MODS row's note (SetDataMissing), or NULL.
const char *RowNote(int row);

/// ---- the MODS settings page (be/bestates/options/pc_settings.cpp) ----
int RowCount();
/// "<LABEL>: " + value, or the row's label; *value gets the row's Value.
const char *RowLabel(int row, Value *value);
/// Steps the row (dir -1 / 0 / +1); returns false when nothing changed.
bool RowChange(int row, int dir);

/// ---- data overlays ----
/// Serves the paths listed in <dataRoot>\data\mods\<name>\<name>.index from that folder (sk8pc::MapGamePath).
/// Returns the number of files listed (0: none / no index).
int RegisterOverlay(const char *name);
/// For the path mapping: `rest` is a d:-relative game path ("data\state\x.xml"); on a hit `out` gets the
/// overlay's host path and true is returned.
bool OverlayLookup(const char *rest, char *out, size_t outSize);

/// --mod <name>=on|off (options.cpp); repeatable.
void AddCommandLine(const char *assignment);

} // namespace sk8mods

#endif // SK8MODS_SK8MODS_H
