// paths.cpp - the game's devices on the host file system (sk8pc/paths.h).
#include "sk8pc/paths.h"
#include "sk8mods/sk8mods.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <dirent.h>
#include <errno.h>
#include <strings.h>
#include <sys/stat.h>
#include <mutex>
#include <string>
#include <unordered_map>
#endif

namespace sk8pc {

namespace {

char gDataRoot[520] = ".";
char gCacheDir[520] = "cache";

#if defined(_WIN32)
const char kSep = '\\';
#else
const char kSep = '/';
#endif

// The host directory of a device name (without its colon), NULL when it is not mapped.
const char* DeviceRoot(const char* dev, size_t len)
{
    char lower[16];
    if (len >= sizeof(lower))
        return NULL;
    for (size_t i = 0; i < len; ++i)
        lower[i] = (char)tolower((unsigned char)dev[i]);
    lower[len] = 0;
    // The title's own devices: the disc (d:, game:, dvd:) and, on a dev kit, the title's
    // directory on the kit drive (e:, devkit:, hdd:, xe: as Xbox Neighborhood names it).
    if (!strcmp(lower, "d") || !strcmp(lower, "game") || !strcmp(lower, "dvd") || !strcmp(lower, "e") ||
        !strcmp(lower, "devkit") || !strcmp(lower, "hdd") || !strcmp(lower, "xe"))
        return gDataRoot;
    // The utility drive (cache:, z: on the original Xbox).
    if (!strcmp(lower, "cache") || !strcmp(lower, "z"))
        return gCacheDir;
    return NULL;
}

bool HasExtension(const char* name, const char* ext, size_t* dot)
{
    const size_t n = strlen(name), e = strlen(ext);
    if (n < e)
        return false;
    for (size_t i = 0; i < e; ++i)
        if (tolower((unsigned char)name[n - e + i]) != ext[i])
            return false;
    *dot = n - e;
    return true;
}

} // namespace

void PathsInit(const char* dataRoot, const char* cacheDir)
{
    if (dataRoot && dataRoot[0])
    {
        strncpy(gDataRoot, dataRoot, sizeof(gDataRoot) - 1);
        gDataRoot[sizeof(gDataRoot) - 1] = 0;
    }
    if (cacheDir && cacheDir[0])
    {
        strncpy(gCacheDir, cacheDir, sizeof(gCacheDir) - 1);
        gCacheDir[sizeof(gCacheDir) - 1] = 0;
    }
}

const char* GetDataRoot()
{
    return gDataRoot;
}

const char* GetCacheDir()
{
    return gCacheDir;
}

bool MapGamePath(const char* gamePath, char* out, size_t outSize)
{
    if (!out || outSize == 0)
        return false;
    out[0] = 0;
    if (!gamePath)
        return false;

    const char* root = gDataRoot;
    const char* rest = gamePath;
    const char* colon = strchr(gamePath, ':');
    if (colon)
    {
        root = DeviceRoot(gamePath, (size_t)(colon - gamePath));
        if (!root)
            return false;
        rest = colon + 1;
    }
    while (*rest == '\\' || *rest == '/')
        ++rest;
    if (rest[0] == '.' && (rest[1] == '\\' || rest[1] == '/'))
        rest += 2;
    if (root == gDataRoot && sk8mods::OverlayLookup(rest, out, outSize))   // a mod's data overlay (mods/sk8mods)
        return true;

    size_t n = (size_t)snprintf(out, outSize, "%s%c", root, kSep);
    if (n >= outSize)
    {
        out[0] = 0;
        return false;
    }
    // Copy with native separators, folding repeated ones ("data\\content/world//x").
    char prev = kSep;
    for (const char* p = rest; *p; ++p)
    {
        char c = (*p == '\\' || *p == '/') ? kSep : *p;
        if (c == kSep && prev == kSep)
            continue;
        if (n + 1 >= outSize)
        {
            out[0] = 0;
            return false;
        }
        out[n++] = c;
        prev = c;
    }
    out[n] = 0;
    return true;
}

namespace {

// Whether path lies in dir (case-insensitive, either separator).
bool UnderDir(const char* path, const char* dir)
{
    const size_t n = strlen(dir);
    if (n == 0)
        return false;
    for (size_t i = 0; i < n; ++i)
    {
        char a = path[i], b = dir[i];
        if (!a)
            return false;
        if (a == '/')
            a = '\\';
        if (b == '/')
            b = '\\';
        if (tolower((unsigned char)a) != tolower((unsigned char)b))
            return false;
    }
    return path[n] == 0 || path[n] == '\\' || path[n] == '/';
}

} // namespace

const char* MapFopenPath(const char* path, char* out, size_t outSize)
{
    if (!out || outSize == 0)
        return out;
    out[0] = 0;
    if (!path)
        return out;
    if (UnderDir(path, gDataRoot) || UnderDir(path, gCacheDir) ||
        ((path[0] == '\\' || path[0] == '/') && (path[1] == '\\' || path[1] == '/')))
    {
        if (strlen(path) + 1 <= outSize)
            strcpy(out, path);
        return out;
    }
    if (!MapGamePath(path, out, outSize))
        out[0] = 0;
    return out;
}

bool PcAssetName(const char* name, char* out, size_t outSize)
{
    static const char* const kMap[][2] = {{".rx2", ".rw4"}, {".xsf", ".csf"}, {".xsm", ".csm"},
                                          {".xss", ".css"}, {".xst", ".cst"}, {".xmm", ".cmm"}};
    for (const auto& m : kMap)
    {
        size_t dot = 0;
        if (!HasExtension(name, m[0], &dot))
            continue;
        if (dot + 5 > outSize)
            return false;
        memmove(out, name, dot);
        memcpy(out + dot, m[1], 5);
        return true;
    }
    return false;
}

bool Utf8ToWide(const char* in, wchar_t* out, size_t outCount)
{
#if defined(_WIN32)
    int n = MultiByteToWideChar(CP_UTF8, 0, in, -1, out, (int)outCount);
    if (n <= 0)
    {
        // Not UTF-8 (the game's strings are ASCII / Latin-1): the ANSI code page.
        n = MultiByteToWideChar(CP_ACP, 0, in, -1, out, (int)outCount);
    }
    return n > 0;
#else
    size_t i = 0;
    for (; in[i] && i + 1 < outCount; ++i)
        out[i] = (unsigned char)in[i];
    out[i] = 0;
    return in[i] == 0;
#endif
}

#if defined(_WIN32)

bool ResolveCase(const char* hostPath, char* out, size_t outSize)
{
    // NTFS / FAT ignore case: the path is used as it is.
    wchar_t wide[1024];
    if (!Utf8ToWide(hostPath, wide, 1024))
        return false;
    if (strlen(hostPath) + 1 > outSize)
        return false;
    strcpy(out, hostPath);
    return GetFileAttributesW(wide) != INVALID_FILE_ATTRIBUTES;
}

bool CreateParentDirectories(const char* hostPath)
{
    wchar_t wide[1024];
    if (!Utf8ToWide(hostPath, wide, 1024))
        return false;
    // Walk the separators after the drive / share part and create each prefix.
    for (wchar_t* p = wide; *p; ++p)
    {
        if ((*p != L'\\' && *p != L'/') || p == wide || p[-1] == L':')
            continue;
        if (p - wide == 1 && (wide[0] == L'\\' || wide[0] == L'/'))
            continue;
        const wchar_t keep = *p;
        *p = 0;
        CreateDirectoryW(wide, NULL);
        *p = keep;
    }
    return true;
}

#else

namespace {

std::mutex gCaseLock;
std::unordered_map<std::string, std::string> gCaseCache;   // lower-case dir path -> real path

// Finds name in dir ignoring case; writes the on-disk spelling.
bool FindEntry(const std::string& dir, const char* name, size_t len, std::string* real)
{
    DIR* d = opendir(dir.empty() ? "/" : dir.c_str());
    if (!d)
        return false;
    bool found = false;
    while (dirent* e = readdir(d))
    {
        if (strlen(e->d_name) == len && strncasecmp(e->d_name, name, len) == 0)
        {
            *real = e->d_name;
            found = true;
            if (strncmp(e->d_name, name, len) == 0)
                break;   // exact spelling wins
        }
    }
    closedir(d);
    return found;
}

} // namespace

bool ResolveCase(const char* hostPath, char* out, size_t outSize)
{
    struct stat st;
    if (stat(hostPath, &st) == 0)
    {
        if (strlen(hostPath) + 1 > outSize)
            return false;
        strcpy(out, hostPath);
        return true;
    }
    std::lock_guard<std::mutex> lock(gCaseLock);
    std::string resolved;
    const char* p = hostPath;
    if (*p == '/')
        ++p;
    while (*p)
    {
        const char* end = strchr(p, '/');
        const size_t len = end ? (size_t)(end - p) : strlen(p);
        std::string key = resolved + "/" + std::string(p, len);
        for (char& c : key)
            c = (char)tolower((unsigned char)c);
        auto it = gCaseCache.find(key);
        if (it != gCaseCache.end())
            resolved = it->second;
        else
        {
            std::string real;
            if (!FindEntry(resolved, p, len, &real))
                return false;
            resolved += "/" + real;
            gCaseCache[key] = resolved;
        }
        p += len;
        while (*p == '/')
            ++p;
    }
    if (resolved.size() + 1 > outSize)
        return false;
    strcpy(out, resolved.c_str());
    return true;
}

bool CreateParentDirectories(const char* hostPath)
{
    std::string path(hostPath);
    for (size_t i = 1; i < path.size(); ++i)
    {
        if (path[i] != '/')
            continue;
        std::string prefix = path.substr(0, i);
        mkdir(prefix.c_str(), 0755);
    }
    return true;
}

#endif

} // namespace sk8pc
