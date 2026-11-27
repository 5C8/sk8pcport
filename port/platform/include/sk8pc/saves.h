// sk8pc/saves.h - the saves directory: the console's storage device for save games and profile
// settings (port/platform/xcontent.cpp, xprofile.cpp; XDK names in port/xdk_shim/xcontent.h).
//
// The game saves through realmemcard_xenon, which is compiled as it is: XContentCreate mounts a
// save package under a root name ("rmcsave:"), then the game's own CreateFileA / ReadFile /
// WriteFile / FindFirstFileA calls work on "rmcsave:\<file>".  realmemcard keeps exactly one file
// per package, named like the package, so on PC a package is a plain file (docs/saves.md):
//
//   <saves>\                                all saves side by side (one local profile on PC; the
//                                           game's skaters are its ALIAS_<skater> packages)
//       profile.ini                         profile settings (XUserWrite/ReadProfileSettings)
//       <package>.sav                       the package's file named like the package: the
//                                           game's own save data, byte for byte (ALIAS_<skater>)
//       <package>.info                      what the console keeps in the package header: the
//                                           game's display name, file name, type, creator XUID
//                                           (text); the package exists while this file does
//       <package>.png                       XContentSetThumbnail bytes, if any
//       <package>.files\<file>              any other file of the package (realmemcard has none)
//       Publisher\, Marketplace\            the same for those content types
//       .staging\<package>\                 files written while the package is mounted; moved
//                                           over the committed ones by XContentClose (atomic
//                                           per file)
//       .trash\                             packages being deleted (renamed first, then removed)
//       .imported                           the earlier builds' saves were imported (hidden)
//
// <saves> is --saves (default <Documents>\My Games\Skate\Saves, see SavesDefaultDir); --no-saves:
// no storage device at all, the game runs its "no device" flows.  Package names are kept as the
// game gives them; characters a Windows file name cannot hold are written %XX.  The file guard
// (sk8pc/fsguard.h) allows writes inside <saves> and maps "<mounted root>:\<file>" through
// SavesMapContentPath.  Saves of the per-gamertag layout (<saves>\<gamertag>\, 2026-11-21) are
// moved up into <saves> by SavesInit; saves of earlier builds (%APPDATA%\Skate1PC\saves, one XUID
// folder of package directories) are imported (copied) once.
#ifndef SK8PC_SAVES_H
#define SK8PC_SAVES_H

#include <stddef.h>

namespace sk8pc {

// Sets the saves directory and creates it ("" or NULL: no storage device).  Returns whether the
// device is available.  Call after the log is open, before the file guard is installed.  Saves in
// per-gamertag subfolders (the 2026-11-21 layout) are moved up into savesDir (never replacing a
// file: a package whose name is taken stays where it is, logged).  When savesDir is the default (or
// SK8_TEST_OLD_SAVES is set) and has no .imported marker and had no per-gamertag folder, the
// signed-in profile's saves of earlier builds are copied into it (the old folder is left as it is,
// files already there are never replaced), then the marker is written.
bool SavesInit(const char* savesDir);

// The default saves directory: <Documents>\My Games\Skate\Saves (POSIX: $XDG_DATA_HOME/Skate/Saves
// or ~/.local/share/Skate/Saves).  TEST ONLY: SK8_TEST_DOCUMENTS replaces the Documents folder.
// False (out empty) when none is known.
bool SavesDefaultDir(char* out, size_t outSize);

// The saves directory of earlier builds (%APPDATA%\Skate1PC\saves; POSIX $XDG_DATA_HOME or
// ~/.local/share, then Skate1PC/saves).  TEST ONLY: SK8_TEST_OLD_SAVES replaces it, and then
// SavesInit imports from it whatever the saves directory is.
bool SavesLegacyDir(char* out, size_t outSize);
bool SavesLegacyDirOverridden();

// The saves directory ("" when there is no device).
const char* GetSavesDir();

// Whether the storage device exists (the saves directory is usable).
bool SavesDeviceAvailable();

// The file guard's hook: when path names a file on a mounted content root ("rmcsave:\x"), writes
// the host path to use to out and returns true.  A write goes to the package's staging copy (the
// committed file is copied there first, so read-modify-write works); a read sees the staged copy
// while one exists.
bool SavesMapContentPath(const wchar_t* path, bool write, wchar_t* out, size_t outCount);

// For a search the file guard ran on a mapped content path: the name the console would report
// for a host file name found there ("ALIAS_X.sav" -> "ALIAS_X", %XX unescaped).  False: leave it.
bool SavesContentFoundName(const wchar_t* contentPath, const wchar_t* hostName, wchar_t* out, size_t outCount);

// Tests: caps the free space the device reports (bytes; 0 = no cap beyond the 32-bit one), and
// switches the device off / on at run time (as pulling a memory unit would).
void SavesSetFreeBytesLimit(unsigned long long bytes);
void SavesSetDeviceRemoved(bool removed);

// For the platform layer (xprofile.cpp): the directory of a local user's data (created; the saves
// directory itself), and an atomic file write (temporary file, flushed, then renamed over the
// target).
bool SavesUserDirectory(unsigned userIndex, wchar_t* out, size_t outCount);
bool SavesWriteFileAtomic(const wchar_t* path, const void* data, size_t size);

} // namespace sk8pc

#endif // SK8PC_SAVES_H
