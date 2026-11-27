// sk8pc/paths.h - the game's devices on the host file system.
//
// The game names files on Xbox devices: "d:\data\big\render.big", "D:/data/...", "game:\...",
// "cache:\...", or relative to the current directory (rwfilesystem prepends its CWD, "d:").  The
// PC layer maps the device to a host directory:
//
//   d:, game:, dvd:,  the data root (--data; holds data\...)          read + write (dev kit style:
//   e:, devkit:,                                                      logs land in <root>\logs)
//   hdd:, xe:
//   cache:, z:        the cache directory (--cache)                   (the utility drive is never
//                                                                     mounted on PC, see xstorage)
//   anything else     not mapped (MapGamePath fails; net:, remote:, http:, big: are rwfilesystem
//                     devices of their own and never reach this layer)
//
// Name case: the data was authored on Windows with mixed-case names that the code spells
// differently ("DIST_skybox.rx2" vs "dist_skybox.rx2").  Windows file systems ignore case; on a
// case-sensitive host ResolveCase() walks the path component by component (cached).
//
// Converted names: the converter (port/converter, pc_output_name) renames the Xbox containers:
// .rx2 -> .rw4, .xsf -> .csf, .xsm -> .csm, .xst -> .cst, .xss -> .css, .xmm -> .cmm.  The game
// code has PC twins for the names it builds itself; PcAssetName() is the same mapping for the
// file driver's fallback (an Xbox name that reaches the driver is served under its PC name and
// logged, so the missing twin can be found).
#ifndef SK8PC_PATHS_H
#define SK8PC_PATHS_H

#include <stddef.h>

namespace sk8pc {

void PathsInit(const char* dataRoot, const char* cacheDir);

const char* GetDataRoot();
const char* GetCacheDir();

// Maps a game path to a host path (native separators).  A path without a device is taken
// relative to the data root.  Returns false (and leaves out empty) for an unmapped device.
bool MapGamePath(const char* gamePath, char* out, size_t outSize);

// The host path for a path the game hands to the C runtime or Win32 directly (fopen,
// CreateFileA, ...): a path on an Xbox device or a relative one (the console's current directory
// is d:) is mapped as above, an absolute host path is kept.  Returns out, or "" (and false-y
// out[0]) when the device is not mapped.  The game's own PC twins call this; the file guard
// (sk8pc/fsguard.h) applies the same rule to every call that has no twin.
const char* MapFopenPath(const char* path, char* out, size_t outSize);

// Xbox container extension -> PC extension (see above).  Returns true and writes the PC name
// when the name has one of the six Xbox extensions (case-insensitive), else false.
bool PcAssetName(const char* name, char* out, size_t outSize);

// Case-insensitive resolution of an existing host path (identity on Windows).  Returns true
// when the file or directory exists; out receives the path with the on-disk spelling.
bool ResolveCase(const char* hostPath, char* out, size_t outSize);

// Creates every missing directory of a host path's parent.
bool CreateParentDirectories(const char* hostPath);

// UTF-8 path -> UTF-16 (Windows API calls); returns false when it does not fit.
bool Utf8ToWide(const char* in, wchar_t* out, size_t outCount);

} // namespace sk8pc

#endif // SK8PC_PATHS_H
