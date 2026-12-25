// fsguard_win32.cpp - the file system guard (sk8pc/fsguard.h) on Windows.
//
// The executable's import address table entries of the CRT and Win32 file functions are pointed
// at the hooks below; each hook decides with FsCheckPath and calls the original function (taken
// from the import table before it was rewritten) with the path to use, or fails the call.
#include "sk8pc/fsguard.h"
#include "sk8pc/log.h"
#include "sk8pc/paths.h"
#include "sk8pc/saves.h"

#if defined(_WIN32)

#include <windows.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include <atomic>
#include <mutex>

namespace sk8pc {

namespace {

enum { kPath = 1024 };

struct Dir
{
    wchar_t path[kPath];
    size_t len;
    bool writable;
    bool exactFile;   // the entry is one file (the log), not a directory
};

Dir gDirs[16];
int gDirCount = 0;
bool gInstalled = false;
std::atomic<unsigned> gMapped{0}, gRefused{0};

// ---- helpers -----------------------------------------------------------------------------------

bool FullPath(const wchar_t* in, wchar_t* out, size_t n)
{
    const DWORD r = GetFullPathNameW(in, (DWORD)n, out, NULL);
    return r > 0 && r < n;
}

void AddDir(const char* utf8, bool writable, bool exactFile)
{
    if (!utf8 || !utf8[0] || gDirCount >= (int)(sizeof(gDirs) / sizeof(gDirs[0])))
        return;
    wchar_t wide[kPath];
    Dir& d = gDirs[gDirCount];
    if (!Utf8ToWide(utf8, wide, kPath) || !FullPath(wide, d.path, kPath))
        return;
    d.len = wcslen(d.path);
    while (!exactFile && d.len > 3 && (d.path[d.len - 1] == L'\\' || d.path[d.len - 1] == L'/'))
        d.path[--d.len] = 0;
    d.writable = writable;
    d.exactFile = exactFile;
    ++gDirCount;
}

// The allowed entry that holds the full path, or NULL.
const Dir* FindDir(const wchar_t* full, bool write)
{
    const Dir* readOnly = NULL;
    for (int i = 0; i < gDirCount; ++i)
    {
        const Dir& d = gDirs[i];
        if (_wcsnicmp(full, d.path, d.len) != 0)
            continue;
        const wchar_t next = full[d.len];
        if (d.exactFile ? next != 0 : (next != 0 && next != L'\\' && next != L'/' && d.path[d.len - 1] != L'\\'))
            continue;
        if (d.writable || !write)
            return &d;
        readOnly = &d;
    }
    (void)readOnly;
    return NULL;
}

bool IsSpecialName(const wchar_t* p)
{
    if (!wcsncmp(p, L"\\\\.\\", 4) || !_wcsnicmp(p, L"\\\\?\\pipe\\", 9))
        return true;
    // Device interface paths ("\\?\HID#VID_054C&PID_0CE6...#{4d1e55b2-...}[\KBD]", SDL's HIDAPI
    // and raw input): not files. A drive ("\\?\C:\"), UNC ("\\?\UNC\") or object-manager
    // ("\\?\GLOBALROOT\") path is.
    if (!wcsncmp(p, L"\\\\?\\", 4) && p[4] && p[5] != L':' && _wcsnicmp(p + 4, L"UNC\\", 4) != 0 &&
        _wcsnicmp(p + 4, L"GLOBALROOT", 10) != 0 && wcsstr(p + 4, L"#{") != NULL)
        return true;
    static const wchar_t* const kNames[] = {L"CON", L"NUL", L"CONIN$", L"CONOUT$", L"PRN", L"AUX"};
    for (const wchar_t* n : kNames)
        if (!_wcsicmp(p, n))
            return true;
    return false;
}

// One log line per path (FNV hash table), repeated at 10, 100, ... occurrences.
bool ShouldLog(const wchar_t* path, bool refused)
{
    static std::mutex lock;
    static unsigned hashes[1024], counts[1024];
    unsigned h = refused ? 0x9E3779B9u : 2166136261u;
    for (const wchar_t* p = path; *p; ++p)
        h = (h ^ (unsigned)towlower(*p)) * 16777619u;
    if (!h)
        h = 1;
    std::lock_guard<std::mutex> g(lock);
    for (unsigned i = 0; i < 1024; ++i)
    {
        const unsigned s = (h + i) & 1023;
        if (hashes[s] == h || hashes[s] == 0)
        {
            hashes[s] = h;
            const unsigned c = ++counts[s];
            for (unsigned n = 1; n <= c; n *= 10)
                if (n == c)
                    return true;
            return false;
        }
    }
    return true;
}

bool IsXboxDriveLetter(wchar_t c)
{
    c = (wchar_t)towlower(c);
    return c == L'd' || c == L'e' || c == L'z';
}

// Maps an Xbox / relative path through sk8pc::MapGamePath; the result must stay in a writable
// root (a "..\.." escape is refused).
bool MapXbox(const wchar_t* in, wchar_t* out, size_t outCount)
{
    char utf8[kPath], host[kPath];
    if (WideCharToMultiByte(CP_UTF8, 0, in, -1, utf8, kPath, NULL, NULL) <= 0)
        return false;
    if (!MapGamePath(utf8, host, kPath))
        return false;
    wchar_t wide[kPath];
    if (!Utf8ToWide(host, wide, kPath) || !FullPath(wide, out, outCount))
        return false;
    return FindDir(out, true) != NULL;
}

} // namespace

FsVerdict FsCheckPath(const wchar_t* path, bool write, wchar_t* out, size_t outCount)
{
    wchar_t local[kPath];
    if (!out)
    {
        out = local;
        outCount = kPath;
    }
    out[0] = 0;
    if (!path || !path[0] || IsSpecialName(path))
    {
        if (path && wcslen(path) < outCount)
            wcscpy(out, path);
        return kFsPass;
    }
    const wchar_t* p = path;
    if (!wcsncmp(p, L"\\\\?\\", 4) && p[4] && p[5] == L':')
        p += 4;   // \\?\C:\... = C:\...

    const bool unc = (p[0] == L'\\' || p[0] == L'/') && (p[1] == L'\\' || p[1] == L'/');
    const bool driveAbsolute = p[0] && p[1] == L':' && (p[2] == L'\\' || p[2] == L'/') &&
                               ((p[0] >= L'a' && p[0] <= L'z') || (p[0] >= L'A' && p[0] <= L'Z'));
    if (unc || driveAbsolute)
    {
        wchar_t full[kPath];
        if (FullPath(p, full, kPath) && FindDir(full, write))
        {
            if (wcslen(p) >= outCount)
                return kFsRefused;
            wcscpy(out, p);
            return kFsPass;
        }
        if (driveAbsolute && IsXboxDriveLetter(p[0]) && MapXbox(p, out, outCount))
            return kFsMapped;
        out[0] = 0;
        return kFsRefused;
    }

    // "name:..." - an Xbox device (or a drive-relative "X:name").
    const wchar_t* colon = wcschr(p, L':');
    if (colon)
    {
        bool deviceName = colon > p;
        for (const wchar_t* c = p; c < colon; ++c)
            if (!iswalnum(*c) && *c != L'_')
                deviceName = false;
        if (!deviceName || (colon - p == 1 && !IsXboxDriveLetter(p[0])))
            return kFsRefused;
        // a file of a mounted save package ("rmcsave:\<file>")
        if (SavesMapContentPath(p, write, out, outCount))
            return kFsContent;
        return MapXbox(p, out, outCount) ? kFsMapped : kFsRefused;
    }

    // Relative or root-relative: the console's current directory is d:.
    return MapXbox(p, out, outCount) ? kFsMapped : kFsRefused;
}

unsigned FsGuardMappedCount()
{
    return gMapped.load();
}

unsigned FsGuardRefusedCount()
{
    return gRefused.load();
}

namespace {

// Decides for a hook: false = refused (logged). out receives the path to call with.
// Whether full is a directory above a writable allowed directory ("C:\Users" above the data
// root): CreateParentDirectories walks those, and creating or probing them changes nothing.
bool IsAncestorOfAllowed(const wchar_t* full)
{
    size_t n = wcslen(full);
    while (n > 0 && (full[n - 1] == L'\\' || full[n - 1] == L'/'))
        --n;
    if (n == 0)
        return false;
    for (int i = 0; i < gDirCount; ++i)
    {
        const Dir& d = gDirs[i];
        if (d.writable && d.len > n && _wcsnicmp(d.path, full, n) == 0 && (d.path[n] == L'\\' || d.path[n] == L'/'))
            return true;
    }
    return false;
}

bool GuardW(const char* api, const wchar_t* in, bool write, wchar_t* out)
{
    FsVerdict v = FsCheckPath(in, write, out, kPath);
    if (v == kFsRefused && in && (strstr(api, "CreateDirectory") || strstr(api, "mkdir") || strstr(api, "GetFileAttributes")))
    {
        wchar_t full[kPath];
        if (FullPath(in, full, kPath) && IsAncestorOfAllowed(full) && wcslen(in) < kPath)
        {
            wcscpy(out, in);
            v = kFsPass;
        }
    }
    if (v == kFsPass || v == kFsContent)
        return true;
    char a[kPath], b[kPath];
    WideCharToMultiByte(CP_UTF8, 0, in ? in : L"", -1, a, kPath, NULL, NULL);
    if (v == kFsMapped)
    {
        gMapped.fetch_add(1);
        if (ShouldLog(in, false))
        {
            WideCharToMultiByte(CP_UTF8, 0, out, -1, b, kPath, NULL, NULL);
            Logf("[sk8 fsguard] %s %s \"%s\" -> %s (console path without a PC twin)\n", api,
                 write ? "write" : "read", a, b);
        }
        return true;
    }
    gRefused.fetch_add(1);
    if (ShouldLog(in, true))
        Logf("[sk8 fsguard] REFUSED %s %s \"%s\": outside the game's directories\n", api,
             write ? "write" : "read", a);
    return false;
}

// ANSI variants: the A functions take the ANSI code page.
bool GuardA(const char* api, const char* in, bool write, char* out)
{
    wchar_t win[kPath], wout[kPath];
    if (!in)
    {
        out[0] = 0;
        return true;
    }
    if (MultiByteToWideChar(CP_ACP, 0, in, -1, win, kPath) <= 0)
        return false;
    if (!GuardW(api, win, write, wout))
        return false;
    return WideCharToMultiByte(CP_ACP, 0, wout, -1, out, kPath, NULL, NULL) > 0;
}

bool ModeWrites(const char* mode)
{
    return mode && (strchr(mode, 'w') || strchr(mode, 'a') || strchr(mode, '+'));
}

bool ModeWritesW(const wchar_t* mode)
{
    return mode && (wcschr(mode, L'w') || wcschr(mode, L'a') || wcschr(mode, L'+'));
}

bool FlagsWrite(int flags)
{
    return (flags & (_O_WRONLY | _O_RDWR | _O_CREAT | _O_TRUNC | _O_APPEND)) != 0;
}

bool AccessWrites(DWORD access, DWORD disposition)
{
    return (access & (GENERIC_WRITE | GENERIC_ALL | FILE_WRITE_DATA | FILE_APPEND_DATA | DELETE |
                      FILE_WRITE_ATTRIBUTES | FILE_WRITE_EA | WRITE_DAC | WRITE_OWNER)) != 0 ||
           disposition != OPEN_EXISTING;
}

// ---- originals ---------------------------------------------------------------------------------

#define SK8_FSG_REAL(name, ret, cc, args) typedef ret(cc* name##_fn) args; name##_fn r_##name = NULL;
SK8_FSG_REAL(fopen, FILE*, __cdecl, (const char*, const char*))
SK8_FSG_REAL(_wfopen, FILE*, __cdecl, (const wchar_t*, const wchar_t*))
SK8_FSG_REAL(fopen_s, errno_t, __cdecl, (FILE**, const char*, const char*))
SK8_FSG_REAL(_wfopen_s, errno_t, __cdecl, (FILE**, const wchar_t*, const wchar_t*))
SK8_FSG_REAL(_fsopen, FILE*, __cdecl, (const char*, const char*, int))
SK8_FSG_REAL(_wfsopen, FILE*, __cdecl, (const wchar_t*, const wchar_t*, int))
SK8_FSG_REAL(_open, int, __cdecl, (const char*, int, int))
SK8_FSG_REAL(_wopen, int, __cdecl, (const wchar_t*, int, int))
SK8_FSG_REAL(_sopen, int, __cdecl, (const char*, int, int, int))
SK8_FSG_REAL(_wsopen, int, __cdecl, (const wchar_t*, int, int, int))
SK8_FSG_REAL(_sopen_s, errno_t, __cdecl, (int*, const char*, int, int, int))
SK8_FSG_REAL(_wsopen_s, errno_t, __cdecl, (int*, const wchar_t*, int, int, int))
SK8_FSG_REAL(remove, int, __cdecl, (const char*))
SK8_FSG_REAL(_wremove, int, __cdecl, (const wchar_t*))
SK8_FSG_REAL(_unlink, int, __cdecl, (const char*))
SK8_FSG_REAL(_wunlink, int, __cdecl, (const wchar_t*))
SK8_FSG_REAL(rename, int, __cdecl, (const char*, const char*))
SK8_FSG_REAL(_wrename, int, __cdecl, (const wchar_t*, const wchar_t*))
SK8_FSG_REAL(_mkdir, int, __cdecl, (const char*))
SK8_FSG_REAL(_wmkdir, int, __cdecl, (const wchar_t*))
SK8_FSG_REAL(_rmdir, int, __cdecl, (const char*))
SK8_FSG_REAL(_wrmdir, int, __cdecl, (const wchar_t*))
SK8_FSG_REAL(_access, int, __cdecl, (const char*, int))
SK8_FSG_REAL(_waccess, int, __cdecl, (const wchar_t*, int))
SK8_FSG_REAL(CreateFileA, HANDLE, WINAPI, (LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE))
SK8_FSG_REAL(CreateFileW, HANDLE, WINAPI, (LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE))
SK8_FSG_REAL(CreateFile2, HANDLE, WINAPI, (LPCWSTR, DWORD, DWORD, DWORD, void*))
SK8_FSG_REAL(DeleteFileA, BOOL, WINAPI, (LPCSTR))
SK8_FSG_REAL(DeleteFileW, BOOL, WINAPI, (LPCWSTR))
SK8_FSG_REAL(MoveFileA, BOOL, WINAPI, (LPCSTR, LPCSTR))
SK8_FSG_REAL(MoveFileW, BOOL, WINAPI, (LPCWSTR, LPCWSTR))
SK8_FSG_REAL(MoveFileExA, BOOL, WINAPI, (LPCSTR, LPCSTR, DWORD))
SK8_FSG_REAL(MoveFileExW, BOOL, WINAPI, (LPCWSTR, LPCWSTR, DWORD))
SK8_FSG_REAL(CopyFileA, BOOL, WINAPI, (LPCSTR, LPCSTR, BOOL))
SK8_FSG_REAL(CopyFileW, BOOL, WINAPI, (LPCWSTR, LPCWSTR, BOOL))
SK8_FSG_REAL(CreateDirectoryA, BOOL, WINAPI, (LPCSTR, LPSECURITY_ATTRIBUTES))
SK8_FSG_REAL(CreateDirectoryW, BOOL, WINAPI, (LPCWSTR, LPSECURITY_ATTRIBUTES))
SK8_FSG_REAL(RemoveDirectoryA, BOOL, WINAPI, (LPCSTR))
SK8_FSG_REAL(RemoveDirectoryW, BOOL, WINAPI, (LPCWSTR))
SK8_FSG_REAL(FindFirstFileA, HANDLE, WINAPI, (LPCSTR, LPWIN32_FIND_DATAA))
SK8_FSG_REAL(FindFirstFileW, HANDLE, WINAPI, (LPCWSTR, LPWIN32_FIND_DATAW))
SK8_FSG_REAL(FindFirstFileExA, HANDLE, WINAPI, (LPCSTR, FINDEX_INFO_LEVELS, LPVOID, FINDEX_SEARCH_OPS, LPVOID, DWORD))
SK8_FSG_REAL(FindFirstFileExW, HANDLE, WINAPI, (LPCWSTR, FINDEX_INFO_LEVELS, LPVOID, FINDEX_SEARCH_OPS, LPVOID, DWORD))
SK8_FSG_REAL(GetFileAttributesA, DWORD, WINAPI, (LPCSTR))
SK8_FSG_REAL(GetFileAttributesW, DWORD, WINAPI, (LPCWSTR))
SK8_FSG_REAL(GetFileAttributesExA, BOOL, WINAPI, (LPCSTR, GET_FILEEX_INFO_LEVELS, LPVOID))
SK8_FSG_REAL(GetFileAttributesExW, BOOL, WINAPI, (LPCWSTR, GET_FILEEX_INFO_LEVELS, LPVOID))
SK8_FSG_REAL(SetFileAttributesA, BOOL, WINAPI, (LPCSTR, DWORD))
SK8_FSG_REAL(SetFileAttributesW, BOOL, WINAPI, (LPCWSTR, DWORD))
#undef SK8_FSG_REAL

// ---- hooks -------------------------------------------------------------------------------------

// FsSetTimingHook: times a hook's whole call (guard + real function).
std::atomic<FsTimingHook> gTimingHook{nullptr};
LARGE_INTEGER gQpcFrequency;
struct FsTimed
{
    const void* path;
    bool wide;
    LARGE_INTEGER start;
    FsTimed(const void* p, bool w) : path(p), wide(w)
    {
        start.QuadPart = 0;
        if (gTimingHook.load(std::memory_order_relaxed) != nullptr)
            QueryPerformanceCounter(&start);
    }
    ~FsTimed()
    {
        if (start.QuadPart == 0)
            return;
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        if (FsTimingHook hook = gTimingHook.load(std::memory_order_relaxed))
            hook((unsigned long long)((now.QuadPart - start.QuadPart) * 1000000000.0 / gQpcFrequency.QuadPart), path, wide);
    }
};

#define DENY_CRT(value) do { errno = EACCES; return value; } while (0)
#define DENY_WIN(value) do { SetLastError(ERROR_ACCESS_DENIED); return value; } while (0)

FILE* __cdecl H_fopen(const char* p, const char* m)
{
    FsTimed timed(p, false);
    char o[kPath];
    if (!GuardA("fopen", p, ModeWrites(m), o)) DENY_CRT(NULL);
    return r_fopen(p ? o : p, m);
}
FILE* __cdecl H__wfopen(const wchar_t* p, const wchar_t* m)
{
    FsTimed timed(p, true);
    wchar_t o[kPath];
    if (!GuardW("_wfopen", p, ModeWritesW(m), o)) DENY_CRT(NULL);
    return r__wfopen(p ? o : p, m);
}
errno_t __cdecl H_fopen_s(FILE** f, const char* p, const char* m)
{
    FsTimed timed(p, false);
    char o[kPath];
    if (!GuardA("fopen_s", p, ModeWrites(m), o)) { if (f) *f = NULL; return EACCES; }
    return r_fopen_s(f, p ? o : p, m);
}
errno_t __cdecl H__wfopen_s(FILE** f, const wchar_t* p, const wchar_t* m)
{
    FsTimed timed(p, true);
    wchar_t o[kPath];
    if (!GuardW("_wfopen_s", p, ModeWritesW(m), o)) { if (f) *f = NULL; return EACCES; }
    return r__wfopen_s(f, p ? o : p, m);
}
FILE* __cdecl H__fsopen(const char* p, const char* m, int sh)
{
    char o[kPath];
    if (!GuardA("_fsopen", p, ModeWrites(m), o)) DENY_CRT(NULL);
    return r__fsopen(p ? o : p, m, sh);
}
FILE* __cdecl H__wfsopen(const wchar_t* p, const wchar_t* m, int sh)
{
    wchar_t o[kPath];
    if (!GuardW("_wfsopen", p, ModeWritesW(m), o)) DENY_CRT(NULL);
    return r__wfsopen(p ? o : p, m, sh);
}
// _open / _sopen are variadic in the headers (the permission argument is optional); __cdecl
// lets the hook read the argument slot whether or not the caller passed it.
int __cdecl H__open(const char* p, int fl, int pm)
{
    char o[kPath];
    if (!GuardA("_open", p, FlagsWrite(fl), o)) DENY_CRT(-1);
    return r__open(p ? o : p, fl, pm);
}
int __cdecl H__wopen(const wchar_t* p, int fl, int pm)
{
    wchar_t o[kPath];
    if (!GuardW("_wopen", p, FlagsWrite(fl), o)) DENY_CRT(-1);
    return r__wopen(p ? o : p, fl, pm);
}
int __cdecl H__sopen(const char* p, int fl, int sh, int pm)
{
    char o[kPath];
    if (!GuardA("_sopen", p, FlagsWrite(fl), o)) DENY_CRT(-1);
    return r__sopen(p ? o : p, fl, sh, pm);
}
int __cdecl H__wsopen(const wchar_t* p, int fl, int sh, int pm)
{
    wchar_t o[kPath];
    if (!GuardW("_wsopen", p, FlagsWrite(fl), o)) DENY_CRT(-1);
    return r__wsopen(p ? o : p, fl, sh, pm);
}
errno_t __cdecl H__sopen_s(int* fd, const char* p, int fl, int sh, int pm)
{
    char o[kPath];
    if (!GuardA("_sopen_s", p, FlagsWrite(fl), o)) { if (fd) *fd = -1; return EACCES; }
    return r__sopen_s(fd, p ? o : p, fl, sh, pm);
}
errno_t __cdecl H__wsopen_s(int* fd, const wchar_t* p, int fl, int sh, int pm)
{
    wchar_t o[kPath];
    if (!GuardW("_wsopen_s", p, FlagsWrite(fl), o)) { if (fd) *fd = -1; return EACCES; }
    return r__wsopen_s(fd, p ? o : p, fl, sh, pm);
}
int __cdecl H_remove(const char* p)
{
    char o[kPath];
    if (!GuardA("remove", p, true, o)) DENY_CRT(-1);
    return r_remove(p ? o : p);
}
int __cdecl H__wremove(const wchar_t* p)
{
    wchar_t o[kPath];
    if (!GuardW("_wremove", p, true, o)) DENY_CRT(-1);
    return r__wremove(p ? o : p);
}
int __cdecl H__unlink(const char* p)
{
    char o[kPath];
    if (!GuardA("_unlink", p, true, o)) DENY_CRT(-1);
    return r__unlink(p ? o : p);
}
int __cdecl H__wunlink(const wchar_t* p)
{
    wchar_t o[kPath];
    if (!GuardW("_wunlink", p, true, o)) DENY_CRT(-1);
    return r__wunlink(p ? o : p);
}
int __cdecl H_rename(const char* a, const char* b)
{
    char oa[kPath], ob[kPath];
    if (!GuardA("rename", a, true, oa) || !GuardA("rename", b, true, ob)) DENY_CRT(-1);
    return r_rename(a ? oa : a, b ? ob : b);
}
int __cdecl H__wrename(const wchar_t* a, const wchar_t* b)
{
    wchar_t oa[kPath], ob[kPath];
    if (!GuardW("_wrename", a, true, oa) || !GuardW("_wrename", b, true, ob)) DENY_CRT(-1);
    return r__wrename(a ? oa : a, b ? ob : b);
}
int __cdecl H__mkdir(const char* p)
{
    char o[kPath];
    if (!GuardA("_mkdir", p, true, o)) DENY_CRT(-1);
    return r__mkdir(p ? o : p);
}
int __cdecl H__wmkdir(const wchar_t* p)
{
    wchar_t o[kPath];
    if (!GuardW("_wmkdir", p, true, o)) DENY_CRT(-1);
    return r__wmkdir(p ? o : p);
}
int __cdecl H__rmdir(const char* p)
{
    char o[kPath];
    if (!GuardA("_rmdir", p, true, o)) DENY_CRT(-1);
    return r__rmdir(p ? o : p);
}
int __cdecl H__wrmdir(const wchar_t* p)
{
    wchar_t o[kPath];
    if (!GuardW("_wrmdir", p, true, o)) DENY_CRT(-1);
    return r__wrmdir(p ? o : p);
}
int __cdecl H__access(const char* p, int m)
{
    char o[kPath];
    if (!GuardA("_access", p, (m & 2) != 0, o)) DENY_CRT(-1);
    return r__access(p ? o : p, m);
}
int __cdecl H__waccess(const wchar_t* p, int m)
{
    wchar_t o[kPath];
    if (!GuardW("_waccess", p, (m & 2) != 0, o)) DENY_CRT(-1);
    return r__waccess(p ? o : p, m);
}
HANDLE WINAPI H_CreateFileA(LPCSTR p, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD d, DWORD f, HANDLE t)
{
    FsTimed timed(p, false);
    char o[kPath];
    if (!GuardA("CreateFileA", p, AccessWrites(a, d), o)) DENY_WIN(INVALID_HANDLE_VALUE);
    return r_CreateFileA(p ? o : p, a, s, sa, d, f, t);
}
HANDLE WINAPI H_CreateFileW(LPCWSTR p, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD d, DWORD f, HANDLE t)
{
    FsTimed timed(p, true);
    wchar_t o[kPath];
    if (!GuardW("CreateFileW", p, AccessWrites(a, d), o)) DENY_WIN(INVALID_HANDLE_VALUE);
    return r_CreateFileW(p ? o : p, a, s, sa, d, f, t);
}
HANDLE WINAPI H_CreateFile2(LPCWSTR p, DWORD a, DWORD s, DWORD d, void* x)
{
    FsTimed timed(p, true);
    wchar_t o[kPath];
    if (!GuardW("CreateFile2", p, AccessWrites(a, d), o)) DENY_WIN(INVALID_HANDLE_VALUE);
    return r_CreateFile2(p ? o : p, a, s, d, x);
}
BOOL WINAPI H_DeleteFileA(LPCSTR p)
{
    char o[kPath];
    if (!GuardA("DeleteFileA", p, true, o)) DENY_WIN(FALSE);
    return r_DeleteFileA(p ? o : p);
}
BOOL WINAPI H_DeleteFileW(LPCWSTR p)
{
    wchar_t o[kPath];
    if (!GuardW("DeleteFileW", p, true, o)) DENY_WIN(FALSE);
    return r_DeleteFileW(p ? o : p);
}
BOOL WINAPI H_MoveFileA(LPCSTR a, LPCSTR b)
{
    char oa[kPath], ob[kPath];
    if (!GuardA("MoveFileA", a, true, oa) || !GuardA("MoveFileA", b, true, ob)) DENY_WIN(FALSE);
    return r_MoveFileA(a ? oa : a, b ? ob : b);
}
BOOL WINAPI H_MoveFileW(LPCWSTR a, LPCWSTR b)
{
    wchar_t oa[kPath], ob[kPath];
    if (!GuardW("MoveFileW", a, true, oa) || !GuardW("MoveFileW", b, true, ob)) DENY_WIN(FALSE);
    return r_MoveFileW(a ? oa : a, b ? ob : b);
}
BOOL WINAPI H_MoveFileExA(LPCSTR a, LPCSTR b, DWORD f)
{
    char oa[kPath], ob[kPath];
    if (!GuardA("MoveFileExA", a, true, oa) || !GuardA("MoveFileExA", b, true, ob)) DENY_WIN(FALSE);
    return r_MoveFileExA(a ? oa : a, b ? ob : b, f);
}
BOOL WINAPI H_MoveFileExW(LPCWSTR a, LPCWSTR b, DWORD f)
{
    wchar_t oa[kPath], ob[kPath];
    if (!GuardW("MoveFileExW", a, true, oa) || !GuardW("MoveFileExW", b, true, ob)) DENY_WIN(FALSE);
    return r_MoveFileExW(a ? oa : a, b ? ob : b, f);
}
BOOL WINAPI H_CopyFileA(LPCSTR a, LPCSTR b, BOOL f)
{
    char oa[kPath], ob[kPath];
    if (!GuardA("CopyFileA", a, false, oa) || !GuardA("CopyFileA", b, true, ob)) DENY_WIN(FALSE);
    return r_CopyFileA(a ? oa : a, b ? ob : b, f);
}
BOOL WINAPI H_CopyFileW(LPCWSTR a, LPCWSTR b, BOOL f)
{
    wchar_t oa[kPath], ob[kPath];
    if (!GuardW("CopyFileW", a, false, oa) || !GuardW("CopyFileW", b, true, ob)) DENY_WIN(FALSE);
    return r_CopyFileW(a ? oa : a, b ? ob : b, f);
}
BOOL WINAPI H_CreateDirectoryA(LPCSTR p, LPSECURITY_ATTRIBUTES sa)
{
    char o[kPath];
    if (!GuardA("CreateDirectoryA", p, true, o)) DENY_WIN(FALSE);
    return r_CreateDirectoryA(p ? o : p, sa);
}
BOOL WINAPI H_CreateDirectoryW(LPCWSTR p, LPSECURITY_ATTRIBUTES sa)
{
    wchar_t o[kPath];
    if (!GuardW("CreateDirectoryW", p, true, o)) DENY_WIN(FALSE);
    return r_CreateDirectoryW(p ? o : p, sa);
}
BOOL WINAPI H_RemoveDirectoryA(LPCSTR p)
{
    char o[kPath];
    if (!GuardA("RemoveDirectoryA", p, true, o)) DENY_WIN(FALSE);
    return r_RemoveDirectoryA(p ? o : p);
}
BOOL WINAPI H_RemoveDirectoryW(LPCWSTR p)
{
    wchar_t o[kPath];
    if (!GuardW("RemoveDirectoryW", p, true, o)) DENY_WIN(FALSE);
    return r_RemoveDirectoryW(p ? o : p);
}
// A search inside a save package: the console's content file system has no "." / ".." entries,
// the host directory does (listed first): they are skipped.
bool IsContentSearchA(const char* p)
{
    wchar_t w[kPath], o[kPath];
    return p && MultiByteToWideChar(CP_ACP, 0, p, -1, w, kPath) > 0 && FsCheckPath(w, false, o, kPath) == kFsContent;
}
template <class Data, class Next>
HANDLE SkipDotEntries(HANDLE h, Data* d, Next next)
{
    while (h != INVALID_HANDLE_VALUE && d->cFileName[0] == '.' &&
           (d->cFileName[1] == 0 || (d->cFileName[1] == '.' && d->cFileName[2] == 0)))
    {
        if (!next(h, d))
        {
            FindClose(h);
            SetLastError(ERROR_FILE_NOT_FOUND);
            return INVALID_HANDLE_VALUE;
        }
    }
    return h;
}
// The name a content search reports: the package's own file is <name>.sav on disk (saves.h).
void ContentFoundNameW(LPCWSTR p, LPWIN32_FIND_DATAW d)
{
    wchar_t n[MAX_PATH];
    if (SavesContentFoundName(p, d->cFileName, n, MAX_PATH))
    {
        wcscpy(d->cFileName, n);
        d->cAlternateFileName[0] = 0;
    }
}
void ContentFoundNameA(LPCSTR p, LPWIN32_FIND_DATAA d)
{
    wchar_t wp[kPath], wn[MAX_PATH], n[MAX_PATH];
    if (MultiByteToWideChar(CP_ACP, 0, p, -1, wp, kPath) > 0 && MultiByteToWideChar(CP_ACP, 0, d->cFileName, -1, wn, MAX_PATH) > 0 &&
        SavesContentFoundName(wp, wn, n, MAX_PATH) && WideCharToMultiByte(CP_ACP, 0, n, -1, d->cFileName, MAX_PATH, NULL, NULL) > 0)
        d->cAlternateFileName[0] = 0;
}
HANDLE WINAPI H_FindFirstFileA(LPCSTR p, LPWIN32_FIND_DATAA d)
{
    FsTimed timed(p, false);
    char o[kPath];
    if (!GuardA("FindFirstFileA", p, false, o)) DENY_WIN(INVALID_HANDLE_VALUE);
    HANDLE h = r_FindFirstFileA(p ? o : p, d);
    if (!IsContentSearchA(p))
        return h;
    h = SkipDotEntries(h, d, FindNextFileA);
    if (h != INVALID_HANDLE_VALUE)
        ContentFoundNameA(p, d);
    return h;
}
HANDLE WINAPI H_FindFirstFileW(LPCWSTR p, LPWIN32_FIND_DATAW d)
{
    FsTimed timed(p, true);
    wchar_t o[kPath], c[kPath];
    if (!GuardW("FindFirstFileW", p, false, o)) DENY_WIN(INVALID_HANDLE_VALUE);
    HANDLE h = r_FindFirstFileW(p ? o : p, d);
    if (!p || FsCheckPath(p, false, c, kPath) != kFsContent)
        return h;
    h = SkipDotEntries(h, d, FindNextFileW);
    if (h != INVALID_HANDLE_VALUE)
        ContentFoundNameW(p, d);
    return h;
}
HANDLE WINAPI H_FindFirstFileExA(LPCSTR p, FINDEX_INFO_LEVELS l, LPVOID d, FINDEX_SEARCH_OPS s, LPVOID f, DWORD x)
{
    FsTimed timed(p, false);
    char o[kPath];
    if (!GuardA("FindFirstFileExA", p, false, o)) DENY_WIN(INVALID_HANDLE_VALUE);
    return r_FindFirstFileExA(p ? o : p, l, d, s, f, x);
}
HANDLE WINAPI H_FindFirstFileExW(LPCWSTR p, FINDEX_INFO_LEVELS l, LPVOID d, FINDEX_SEARCH_OPS s, LPVOID f, DWORD x)
{
    FsTimed timed(p, true);
    wchar_t o[kPath];
    if (!GuardW("FindFirstFileExW", p, false, o)) DENY_WIN(INVALID_HANDLE_VALUE);
    return r_FindFirstFileExW(p ? o : p, l, d, s, f, x);
}
DWORD WINAPI H_GetFileAttributesA(LPCSTR p)
{
    FsTimed timed(p, false);
    char o[kPath];
    if (!GuardA("GetFileAttributesA", p, false, o)) DENY_WIN(INVALID_FILE_ATTRIBUTES);
    return r_GetFileAttributesA(p ? o : p);
}
DWORD WINAPI H_GetFileAttributesW(LPCWSTR p)
{
    FsTimed timed(p, true);
    wchar_t o[kPath];
    if (!GuardW("GetFileAttributesW", p, false, o)) DENY_WIN(INVALID_FILE_ATTRIBUTES);
    return r_GetFileAttributesW(p ? o : p);
}
BOOL WINAPI H_GetFileAttributesExA(LPCSTR p, GET_FILEEX_INFO_LEVELS l, LPVOID d)
{
    FsTimed timed(p, false);
    char o[kPath];
    if (!GuardA("GetFileAttributesExA", p, false, o)) DENY_WIN(FALSE);
    return r_GetFileAttributesExA(p ? o : p, l, d);
}
BOOL WINAPI H_GetFileAttributesExW(LPCWSTR p, GET_FILEEX_INFO_LEVELS l, LPVOID d)
{
    FsTimed timed(p, true);
    wchar_t o[kPath];
    if (!GuardW("GetFileAttributesExW", p, false, o)) DENY_WIN(FALSE);
    return r_GetFileAttributesExW(p ? o : p, l, d);
}
BOOL WINAPI H_SetFileAttributesA(LPCSTR p, DWORD a)
{
    char o[kPath];
    if (!GuardA("SetFileAttributesA", p, true, o)) DENY_WIN(FALSE);
    return r_SetFileAttributesA(p ? o : p, a);
}
BOOL WINAPI H_SetFileAttributesW(LPCWSTR p, DWORD a)
{
    wchar_t o[kPath];
    if (!GuardW("SetFileAttributesW", p, true, o)) DENY_WIN(FALSE);
    return r_SetFileAttributesW(p ? o : p, a);
}

#undef DENY_CRT
#undef DENY_WIN

struct HookEntry
{
    const char* name;
    void* hook;
    void** real;
};

#define E(n) {#n, (void*)&H_##n, (void**)&r_##n}
const HookEntry kHooks[] = {
    E(fopen), E(_wfopen), E(fopen_s), E(_wfopen_s), E(_fsopen), E(_wfsopen), E(_open), E(_wopen),
    E(_sopen), E(_wsopen), E(_sopen_s), E(_wsopen_s), E(remove), E(_wremove), E(_unlink),
    E(_wunlink), E(rename), E(_wrename), E(_mkdir), E(_wmkdir), E(_rmdir), E(_wrmdir), E(_access),
    E(_waccess), E(CreateFileA), E(CreateFileW), E(CreateFile2), E(DeleteFileA), E(DeleteFileW),
    E(MoveFileA), E(MoveFileW), E(MoveFileExA), E(MoveFileExW), E(CopyFileA), E(CopyFileW),
    E(CreateDirectoryA), E(CreateDirectoryW), E(RemoveDirectoryA), E(RemoveDirectoryW),
    E(FindFirstFileA), E(FindFirstFileW), E(FindFirstFileExA), E(FindFirstFileExW),
    E(GetFileAttributesA), E(GetFileAttributesW), E(GetFileAttributesExA), E(GetFileAttributesExW),
    E(SetFileAttributesA), E(SetFileAttributesW),
};
#undef E

// Points every import of the names in kHooks at the hook; the first original pointer found is
// kept as the one the hook calls.  Returns the number of rewritten entries.
int PatchModule(HMODULE module)
{
    BYTE* base = (BYTE*)module;
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return 0;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress)
        return 0;
    int patched = 0;
    for (IMAGE_IMPORT_DESCRIPTOR* imp = (IMAGE_IMPORT_DESCRIPTOR*)(base + dir.VirtualAddress); imp->Name; ++imp)
    {
        if (!imp->OriginalFirstThunk)
            continue;
        IMAGE_THUNK_DATA* names = (IMAGE_THUNK_DATA*)(base + imp->OriginalFirstThunk);
        IMAGE_THUNK_DATA* funcs = (IMAGE_THUNK_DATA*)(base + imp->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++funcs)
        {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal))
                continue;
            const char* name = (const char*)((IMAGE_IMPORT_BY_NAME*)(base + names->u1.AddressOfData))->Name;
            for (const HookEntry& h : kHooks)
            {
                if (strcmp(name, h.name) != 0)
                    continue;
                if ((void*)funcs->u1.Function == h.hook)
                    break;
                if (!*h.real)
                    *h.real = (void*)funcs->u1.Function;
                DWORD old = 0;
                if (VirtualProtect(&funcs->u1.Function, sizeof(funcs->u1.Function), PAGE_READWRITE, &old))
                {
                    funcs->u1.Function = (ULONG_PTR)h.hook;
                    VirtualProtect(&funcs->u1.Function, sizeof(funcs->u1.Function), old, &old);
                    ++patched;
                }
                break;
            }
        }
    }
    return patched;
}

} // namespace

void FsSetTimingHook(FsTimingHook hook)
{
    QueryPerformanceFrequency(&gQpcFrequency);
    gTimingHook.store(hook, std::memory_order_relaxed);
}

void FsGuardInstall(const FsGuardDirs& dirs)
{
    if (gInstalled)
        return;
    gDirCount = 0;
    AddDir(dirs.dataRoot, true, false);
    AddDir(dirs.cacheDir, true, false);
    AddDir(dirs.logFile, true, true);
    AddDir(dirs.dumpDir, true, false);
    AddDir(dirs.savesDir, true, false);
    AddDir(dirs.exeDir, false, false);
    AddDir(dirs.configFile, true, true);
    AddDir(dirs.videoConfigFile, true, true);
    AddDir(dirs.modsConfigFile, true, true);
    AddDir(dirs.onlineConfigFile, true, true);
    AddDir(dirs.gameLogDir, true, false);
    AddDir(dirs.configDir, false, false);
    char windows[MAX_PATH];
    wchar_t wwin[MAX_PATH];
    if (GetWindowsDirectoryW(wwin, MAX_PATH) &&
        WideCharToMultiByte(CP_UTF8, 0, wwin, -1, windows, MAX_PATH, NULL, NULL) > 0)
        AddDir(windows, false, false);

    const int n = PatchModule(GetModuleHandleW(NULL));
    gInstalled = true;
    Logf("[sk8pc] file guard: %d imports routed (writes stay in the data root, the cache, the saves, the log and the dump directory)\n", n);
}

} // namespace sk8pc

#endif // _WIN32 (POSIX: fsguard_posix.cpp)
