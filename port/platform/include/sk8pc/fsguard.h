// sk8pc/fsguard.h - the file system guard: no file call of the game leaves its directories.
//
// The game (and the libraries in it) call the C runtime and Win32 directly in places, with the
// console's paths: fopen("d:\\ots_stats.xml"), CreateFileA("d:\\data\\script\\..."), relative
// names that the console resolved against d:.  On a PC "d:" is a real drive.  The game's known
// sites have PC twins (sk8pc::MapFopenPath, FixFopenPath, the rwfilesystem driver); the guard is
// the safety net for everything else.
//
// FsGuardInstall() rewrites the executable's imports of the file entry points (the game, its
// libraries and the platform layer are linked statically into it; the system DLLs - CRT
// internals, D3D, drivers - keep their own imports and are not affected):
//
//   CRT    fopen _wfopen fopen_s _wfopen_s _fsopen _wfsopen _open _wopen _sopen _wsopen
//          _sopen_s _wsopen_s remove _wremove _unlink _wunlink rename _wrename _mkdir _wmkdir
//          _rmdir _wrmdir _access _waccess
//   Win32  CreateFileA/W CreateFile2 DeleteFileA/W MoveFileA/W MoveFileExA/W CopyFileA/W
//          CreateDirectoryA/W RemoveDirectoryA/W FindFirstFileA/W FindFirstFileExA/W
//          GetFileAttributesA/W GetFileAttributesExA/W SetFileAttributesA/W
//
// Every path goes through FsCheckPath:
//
//   1. a path inside an allowed directory passes unchanged: the data root and the cache
//      directory (read + write), the log file and the dump directory (write), the executable's
//      directory and the Windows directory (read only); the saves directory (read + write); the
//      input and video settings files (read + write) and its directory (read: gamecontrollerdb.txt);
//   2. a path on an Xbox device (d:, game:, dvd:, e:, devkit:, hdd:, xe:, cache:, z:), a
//      root-relative or a relative path (the console's current directory is d:) is mapped to the
//      data root / cache directory (sk8pc/paths.h) and logged once per path ("needs a twin");
//   3. a file on a mounted save package ("rmcsave:\<file>" after XContentCreate) is mapped into
//      the package in the saves directory (sk8pc/saves.h, SavesMapContentPath; not logged);
//   4. anything else - another drive, a UNC path, an unmapped device (net:, remote:, a content
//      root that is not mounted, ...), a read-only directory opened for writing - is refused: logged, and the call fails
//      with ERROR_ACCESS_DENIED / EACCES.
//
// Console and pipe names (CON, NUL, CONOUT$, \\.\pipe\...) and device interface paths
// ("\\?\hid#vid_054c&...": SDL's HIDAPI opens PlayStation / Switch pads by them) pass.
#ifndef SK8PC_FSGUARD_H
#define SK8PC_FSGUARD_H

#include <stddef.h>

namespace sk8pc {

enum FsVerdict
{
    kFsPass = 0,     // allowed as it is
    kFsMapped = 1,   // an Xbox / relative path, mapped to out
    kFsRefused = 2,  // outside the allowed directories
    kFsContent = 3,  // a file of a mounted save package, mapped to out
};

struct FsGuardDirs
{
    const char* dataRoot;
    const char* cacheDir;
    const char* logFile;   // may be "" / NULL
    const char* dumpDir;
    const char* exeDir;
    const char* savesDir;  // may be "" / NULL (no storage device)
    const char* configDir = nullptr;  // may be "" / NULL: read only (input.ini's directory)
    const char* configFile = nullptr; // may be "" / NULL: read + write (input.ini)
    const char* videoConfigFile = nullptr; // may be "" / NULL: read + write (video.ini: the options screens save it)
    const char* modsConfigFile = nullptr;  // may be "" / NULL: read + write (mods.ini: the MODS settings rows save it)
    const char* onlineConfigFile = nullptr; // may be "" / NULL: read + write (online-config.json: the online name and server)
    const char* gameLogDir = nullptr; // may be "" / NULL: read + write (the game's console log, GetGameLogDir)
};

// Installs the guard (Windows; no-op elsewhere).  Call after PathsInit.
void FsGuardInstall(const FsGuardDirs& dirs);

// The decision for one path.  out (when not NULL) receives the path to use: the input for
// kFsPass, the mapped host path for kFsMapped, "" for kFsRefused.
FsVerdict FsCheckPath(const wchar_t* path, bool write, wchar_t* out, size_t outCount);

// Timing hook (frame-time hitch log, RE_PC_HITCH): called after every guarded open / stat /
// directory search (CreateFile*, fopen*, GetFileAttributes*, FindFirstFile*) with the call's
// duration in nanoseconds, on the calling thread; `wide` tells which kind `path` is.
typedef void (*FsTimingHook)(unsigned long long ns, const void* path, bool wide);
void FsSetTimingHook(FsTimingHook hook);

// Counters for tests and the shutdown log.
unsigned FsGuardMappedCount();
unsigned FsGuardRefusedCount();

} // namespace sk8pc

#endif // SK8PC_FSGUARD_H
