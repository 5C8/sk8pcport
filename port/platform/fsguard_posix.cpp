// fsguard_posix.cpp - the file system guard (sk8pc/fsguard.h) on Linux / POSIX. docs/linux_port.md.
//
// Windows rewrites the executable's file imports; here every file call of the game already goes through the Win32 /
// CRT subset of port/compat/win32, which asks sk8w_path_filter (installed below) before it touches the file system.
// The rules are the Windows ones (fsguard.h): allowed directories pass, Xbox devices / relative paths are mapped to
// the data root and cache (sk8pc/paths.h), mounted save packages to the saves directory, anything else is refused.
// System directories the game never names (/proc, /dev, /usr ...) are not reached through this path at all: the
// C library, SDL, the Vulkan loader and drivers call the kernel directly.
#if !defined(_WIN32)

#include "sk8pc/fsguard.h"
#include "sk8pc/log.h"
#include "sk8pc/paths.h"
#include "sk8pc/saves.h"

#include <ctype.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include <atomic>
#include <mutex>
#include <string>
#include <vector>

extern "C" int (*sk8w_path_filter)(const char* in, int write, char* out, size_t outSize);
extern "C" int (*sk8w_find_name_filter)(const char* spec, const char* hostName, char* out, size_t outSize);

#define MAX_PATH_SK8 260

namespace sk8pc {

namespace {

// No allocation through operator new here: the filter runs on every file call of every thread, inside the game's
// own allocator's reach (the game replaces operator new; the Windows guard uses fixed buffers too).
template <class T>
struct MallocAlloc
{
    typedef T value_type;
    MallocAlloc() = default;
    template <class U>
    MallocAlloc(const MallocAlloc<U>&) {}
    T* allocate(size_t n) { return static_cast<T*>(malloc(n * sizeof(T))); }
    void deallocate(T* p, size_t) { free(p); }
    template <class U>
    bool operator==(const MallocAlloc<U>&) const { return true; }
    template <class U>
    bool operator!=(const MallocAlloc<U>&) const { return false; }
};
typedef std::basic_string<char, std::char_traits<char>, MallocAlloc<char>> String;

struct Dir
{
    String path;
    bool writable;
    bool exactFile;
};

Dir gDirs[16];
int gDirCount = 0;
bool gInstalled = false;
std::atomic<unsigned> gMapped{0}, gRefused{0};
std::atomic<FsTimingHook> gTimingHook{nullptr};

// Lexically normalised absolute path ("a/./b/../c" -> "a/c"; relative ones against the current directory).
String Normalize(const char* in)
{
    String p(in);
    for (char& c : p)
        if (c == '\\')
            c = '/';
    if (p.empty() || p[0] != '/')
    {
        char cwd[PATH_MAX];
        if (getcwd(cwd, sizeof(cwd)))
            p = String(cwd) + "/" + p;
    }
    // components into `out`, ".." popping the last one
    String out;
    size_t i = 0;
    while (i <= p.size())
    {
        size_t j = p.find('/', i);
        if (j == String::npos)
            j = p.size();
        const size_t len = j - i;
        const char* c = p.c_str() + i;
        i = j + 1;
        if (len == 0 || (len == 1 && c[0] == '.'))
            continue;
        if (len == 2 && c[0] == '.' && c[1] == '.')
        {
            const size_t slash = out.rfind('/');
            out.resize(slash == String::npos ? 0 : slash);
            continue;
        }
        out += '/';
        out.append(c, len);
    }
    return out.empty() ? String("/") : out;
}

void AddDir(const char* path, bool writable, bool exactFile)
{
    if (!path || !path[0])
        return;
    if (gDirCount >= (int)(sizeof(gDirs) / sizeof(gDirs[0])))
        return;
    gDirs[gDirCount++] = Dir{Normalize(path), writable, exactFile};
}

const Dir* FindDir(const String& full, bool write)
{
    for (int k = 0; k < gDirCount; ++k)
    {
        const Dir& d = gDirs[k];
        const size_t n = d.path.size();
        if (strncasecmp(full.c_str(), d.path.c_str(), n) != 0)
            continue;
        const char next = full.c_str()[n];
        if (d.exactFile ? next != 0 : (next != 0 && next != '/' && d.path != "/"))
            continue;
        if (d.writable || !write)
            return &d;
    }
    return nullptr;
}

// A directory above a writable allowed one (CreateParentDirectories walks those).
bool IsAncestorOfAllowed(const String& full)
{
    for (int k = 0; k < gDirCount; ++k)
    {
        const Dir& d = gDirs[k];
        if (d.writable && d.path.size() > full.size() && !strncasecmp(d.path.c_str(), full.c_str(), full.size()) &&
            (d.path[full.size()] == '/' || full == "/"))
            return true;
    }
    return false;
}

bool ShouldLog(const char* path, bool refused)
{
    static std::mutex lock;
    static unsigned hashes[1024], counts[1024];
    unsigned h = refused ? 0x9E3779B9u : 2166136261u;
    for (const char* c = path; *c; ++c)
        h = (h ^ (unsigned)tolower((unsigned char)*c)) * 16777619u;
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

bool IsXboxDriveLetter(char c)
{
    c = (char)tolower((unsigned char)c);
    return c == 'd' || c == 'e' || c == 'z';
}

bool MapXbox(const char* in, String* out)
{
    char host[PATH_MAX];
    if (!MapGamePath(in, host, sizeof(host)))
        return false;
    *out = Normalize(host);
    return FindDir(*out, true) != nullptr;
}

// The verdict for a UTF-8 path; out = the path to use (pass / mapped / content).
FsVerdict Check(const char* path, bool write, String* out)
{
    out->clear();
    if (!path || !path[0])
        return kFsPass;
    const char* p = path;
    // POSIX absolute paths: allowed directories (and their parents, for directory creation) pass
    if (p[0] == '/' && p[1] != '/')
    {
        // the kernel's views of the process (read only): what the Windows guard's read-only system directory is
        if (!write && (!strncmp(p, "/proc/", 6) || !strncmp(p, "/sys/", 5)))
        {
            *out = p;
            return kFsPass;
        }
        const String full = Normalize(p);
        if (FindDir(full, write) || IsAncestorOfAllowed(full))
        {
            *out = p;
            return kFsPass;
        }
        return kFsRefused;
    }
    const bool unc = (p[0] == '\\' || p[0] == '/') && (p[1] == '\\' || p[1] == '/');
    if (unc)
        return kFsRefused;
    const bool driveAbsolute = isalpha((unsigned char)p[0]) && p[1] == ':' && (p[2] == '\\' || p[2] == '/');
    if (driveAbsolute)
        return IsXboxDriveLetter(p[0]) && MapXbox(p, out) ? kFsMapped : kFsRefused;
    // "name:..." - an Xbox device
    const char* colon = strchr(p, ':');
    if (colon)
    {
        bool deviceName = colon > p;
        for (const char* c = p; c < colon; ++c)
            if (!isalnum((unsigned char)*c) && *c != '_')
                deviceName = false;
        if (!deviceName || (colon - p == 1 && !IsXboxDriveLetter(p[0])))
            return kFsRefused;
        // a file of a mounted save package ("rmcsave:\<file>")
        wchar_t wide[1024], wout[1024];
        if (Utf8ToWide(p, wide, 1024) && SavesMapContentPath(wide, write, wout, 1024))
        {
            char utf8[PATH_MAX];
            size_t k = 0;
            for (const wchar_t* w = wout; *w && k + 4 < sizeof(utf8); ++w)
            {
                unsigned c = (unsigned short)*w;
                if (c < 0x80)
                    utf8[k++] = (char)c;
                else if (c < 0x800)
                {
                    utf8[k++] = (char)(0xC0 | (c >> 6));
                    utf8[k++] = (char)(0x80 | (c & 0x3F));
                }
                else
                {
                    utf8[k++] = (char)(0xE0 | (c >> 12));
                    utf8[k++] = (char)(0x80 | ((c >> 6) & 0x3F));
                    utf8[k++] = (char)(0x80 | (c & 0x3F));
                }
            }
            utf8[k] = 0;
            *out = utf8;
            return kFsContent;
        }
        return MapXbox(p, out) ? kFsMapped : kFsRefused;
    }
    // relative or root-relative: the console's current directory is d:
    return MapXbox(p, out) ? kFsMapped : kFsRefused;
}

int Filter(const char* in, int write, char* out, size_t outSize)
{
    String mapped;
    const FsVerdict v = Check(in, write != 0, &mapped);
    switch (v)
    {
        case kFsPass:
            return 0;
        case kFsMapped:
        case kFsContent:
            if (mapped.size() + 1 > outSize)
                return 2;
            memcpy(out, mapped.c_str(), mapped.size() + 1);
            if (v == kFsMapped)
            {
                ++gMapped;
                if (ShouldLog(in, false))
                    Logf("[fsguard] %s %s -> %s (needs a twin)\n", write ? "write" : "read", in, mapped.c_str());
            }
            return 1;
        default:
            ++gRefused;
            if (ShouldLog(in, true))
                Logf("[fsguard] refused %s %s\n", write ? "write" : "read", in);
            return 2;
    }
}

// Searches of a mounted save package report the console's names (the package's own file is <name>.sav on disk) and
// no "." / "..", as the Windows guard's FindFirstFile hooks do.
int FindNameFilter(const char* spec, const char* hostName, char* out, size_t outSize)
{
    String mapped;
    if (Check(spec, false, &mapped) != kFsContent)
        return 0;
    if (!strcmp(hostName, ".") || !strcmp(hostName, ".."))
        return 2;
    wchar_t wspec[1024], whost[MAX_PATH_SK8], wout[MAX_PATH_SK8];
    if (!Utf8ToWide(spec, wspec, 1024) || !Utf8ToWide(hostName, whost, MAX_PATH_SK8) ||
        !SavesContentFoundName(wspec, whost, wout, MAX_PATH_SK8))
        return 0;
    size_t k = 0;
    for (const wchar_t* w = wout; *w && k + 1 < outSize; ++w)
        out[k++] = (unsigned short)*w < 0x80 ? (char)*w : '_';
    out[k] = 0;
    return 1;
}

} // namespace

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
    AddDir(dirs.onlineConfigFile, true, true);
    AddDir(dirs.gameLogDir, true, false);
    AddDir(dirs.configDir, false, false);
    sk8w_path_filter = &Filter;
    sk8w_find_name_filter = &FindNameFilter;
    gInstalled = true;
    Logf("[sk8pc] file guard: on (writes stay in the data root, the cache, the saves, the log and the dump directory)\n");
}

void FsSetTimingHook(FsTimingHook hook)
{
    gTimingHook.store(hook, std::memory_order_relaxed);
}

FsVerdict FsCheckPath(const wchar_t* path, bool write, wchar_t* out, size_t outCount)
{
    char utf8[PATH_MAX];
    size_t k = 0;
    for (const wchar_t* w = path; w && *w && k + 1 < sizeof(utf8); ++w)
        utf8[k++] = (unsigned short)*w < 0x80 ? (char)*w : '?';
    utf8[k] = 0;
    String mapped;
    const FsVerdict v = Check(utf8, write, &mapped);
    if (out && outCount)
    {
        const String s = v == kFsPass ? String(utf8) : mapped;
        size_t n = s.size() < outCount - 1 ? s.size() : outCount - 1;
        for (size_t i = 0; i < n; ++i)
            out[i] = (wchar_t)(unsigned char)s[i];
        out[n] = 0;
        if (v == kFsRefused)
            out[0] = 0;
    }
    return v;
}

unsigned FsGuardMappedCount()
{
    return gMapped.load();
}

unsigned FsGuardRefusedCount()
{
    return gRefused.load();
}

} // namespace sk8pc

#endif // !_WIN32
