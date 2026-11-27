// xcontent.cpp - XContent on PC: save-game packages as plain files in the saves directory, one
// storage device (the hard drive, id 1).  Owner: save lane.  Declared in port/xdk_shim/xcontent.h;
// layout and options in sk8pc/saves.h and docs/saves.md.
//
// realmemcard_xenon (the game's memory card layer) runs on this unchanged:
//
//   device selector    XShowDeviceSelectorUI picks device 1 at once (no Guide on PC); cancelled
//                      (ERROR_CANCELLED) when there is no device or it has less free space than
//                      requested, as the console's selector ends when nothing can be chosen
//   device             XContentGetDeviceData / GetDeviceState: the saves directory's volume, size
//                      and free space capped below 4 GB (realmemcard keeps them in 32-bit fields);
//                      ERROR_DEVICE_NOT_CONNECTED without a device
//   packages           XContentCreate mounts <saves>\<name>.info (+ .sav) under a root name;
//                      the dispositions and errors are the console's: OPEN_EXISTING of a missing
//                      package -> ERROR_PATH_NOT_FOUND, CREATE_NEW of an existing one ->
//                      ERROR_ALREADY_EXISTS, unreadable .info -> ERROR_FILE_CORRUPT
//   files              "<root>:\<file>" through the file guard (SavesMapContentPath): the file
//                      named like the package is <name>.sav, others <name>.files\<file>; writes
//                      go to .staging\<name>\, XContentClose commits them (MoveFileEx
//                      REPLACE_EXISTING | WRITE_THROUGH per file), so the committed save is either
//                      the old or the new one; CREATE_ALWAYS packages start empty and drop their
//                      old files on commit.  XContentFlush commits nothing (files may still be
//                      open); a crash between flush and close keeps the previous save
//   enumeration        XContentCreateEnumerator snapshots the <name>.info files of the
//                      type (by name); a package whose .info is unreadable is listed with its file
//                      name and no display name, and opening it reports it corrupt
//   delete             XContentDelete renames the .info into .trash\ first (the package is gone in
//                      one step), then the package's other files, and removes them there
//   creator            the profile XUID stored in the .info (for people); every package is the
//                      local player's (one fixed local XUID), so the signed-in profile is reported
//                      as the creator of all of them
//   one folder         all packages are side by side in the saves folder (one local profile; the
//                      game's skaters are ALIAS_<name> packages); SavesInit moves the saves of the
//                      per-gamertag layout (<saves>\<gamertag>\, 2026-11-21) up into it
//   import             SavesInit copies the profile's packages of earlier builds (directories
//                      with content.bin + files\) into this layout once
#include <xtl.h>

#include "sk8pc/log.h"
#include "sk8pc/saves.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include <algorithm>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace sk8pc {

namespace {

const XCONTENTDEVICEID kDeviceId = 1;
const ULONGLONG kDeviceBytesCap = 0xFFFFF000ull;    // just below 4 GB, whole 4 KB clusters
const wchar_t kDeviceName[] = L"Hard Drive";

std::wstring gSaves;                    // "" = no storage device
bool gDeviceRemoved = false;
ULONGLONG gFreeLimit = 0;

std::mutex gLock;                       // mounts, enumerators

// What the console keeps in a package's header (<name>.info on PC).
struct ContentMeta
{
    DWORD contentType;
    DWORD contentFlags;                 // XContentCreate attribute flags (NOPROFILE_TRANSFER, ...)
    ULONGLONG creator;                  // XUID of the profile that created the package
    FILETIME created;
    WCHAR displayName[XCONTENT_MAX_DISPLAYNAME_LENGTH];
    CHAR fileName[XCONTENT_MAX_FILENAME_LENGTH];
};

// ---- small file helpers ------------------------------------------------------------------------

bool Exists(const std::wstring& p)
{
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool IsDir(const std::wstring& p)
{
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

bool IsFile(const std::wstring& p)
{
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

bool MakeDir(const std::wstring& p)
{
    return CreateDirectoryW(p.c_str(), NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
}

bool MakeDirs(const std::wstring& p)
{
    for (size_t i = 0; i < p.size(); ++i)
        if ((p[i] == L'\\' || p[i] == L'/') && i > 0 && p[i - 1] != L':' && !(i == 1 && p[0] == L'\\'))
            CreateDirectoryW(p.substr(0, i).c_str(), NULL);
    return MakeDir(p);
}

// A bookkeeping directory (.staging, .trash): hidden, as the player has nothing to do there.
bool MakeHiddenDir(const std::wstring& p)
{
    if (IsDir(p))
        return true;
    if (!MakeDirs(p))
        return false;
    SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_HIDDEN);
    return true;
}

bool ReadWhole(const std::wstring& p, std::vector<unsigned char>* out)
{
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    LARGE_INTEGER size;
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart < (1 << 26);
    if (ok)
    {
        out->resize((size_t)size.QuadPart);
        DWORD got = 0;
        ok = out->empty() || (::ReadFile(h, &(*out)[0], (DWORD)out->size(), &got, NULL) && got == out->size());
    }
    CloseHandle(h);
    return ok;
}

// Removes a directory tree (best effort).
void DeleteTree(const std::wstring& dir)
{
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (f != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L".."))
                continue;
            const std::wstring p = dir + L"\\" + fd.cFileName;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                DeleteTree(p);
            else
            {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY)
                    SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL);
                DeleteFileW(p.c_str());
            }
        } while (FindNextFileW(f, &fd));
        FindClose(f);
    }
    RemoveDirectoryW(dir.c_str());
}

// The files (relative paths) under dir, recursively.
void ListFiles(const std::wstring& dir, const std::wstring& rel, std::vector<std::wstring>* out)
{
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileW((dir + (rel.empty() ? L"" : L"\\" + rel) + L"\\*").c_str(), &fd);
    if (f == INVALID_HANDLE_VALUE)
        return;
    do
    {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L".."))
            continue;
        const std::wstring r = rel.empty() ? std::wstring(fd.cFileName) : rel + L"\\" + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            ListFiles(dir, r, out);
        else
            out->push_back(r);
    } while (FindNextFileW(f, &fd));
    FindClose(f);
}

std::string Utf8(const std::wstring& w)
{
    char buf[2048];
    if (!WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, buf, sizeof(buf), NULL, NULL))
        return std::string();
    return buf;
}

std::wstring Wide(const char* utf8)
{
    wchar_t buf[2048];
    if (!MultiByteToWideChar(CP_UTF8, 0, utf8, -1, buf, 2048))
        return std::wstring();
    return buf;
}

bool EndsWithI(const std::wstring& s, const wchar_t* tail)
{
    const size_t n = wcslen(tail);
    return s.size() > n && !_wcsicmp(s.c_str() + s.size() - n, tail);
}

// ---- names -------------------------------------------------------------------------------------

bool KeepChar(unsigned char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
           (c && strchr(" _-.()+,=@#$&!'~;[]{}", c) != NULL);
}

// Package name -> file name stem: bytes a Windows name cannot hold (and a leading '.', trailing
// '.' / ' ', DOS device names) become %XX.
std::wstring EscapeName(const char* name, bool keepWildcards = false)
{
    static const char* const kDevices[] = {"CON", "PRN", "AUX", "NUL", "COM1", "COM2", "COM3", "COM4", "COM5",
                                           "COM6", "COM7", "COM8", "COM9", "LPT1", "LPT2", "LPT3", "LPT4",
                                           "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"};
    const size_t n = strlen(name);
    size_t stem = 0;
    while (stem < n && name[stem] != '.')
        ++stem;
    bool device = false;
    for (const char* d : kDevices)
        if (strlen(d) == stem && !_strnicmp(name, d, stem))
            device = true;
    std::wstring out;
    for (size_t i = 0; i < n; ++i)
    {
        const unsigned char c = (unsigned char)name[i];
        const bool edge = (i == 0 && (c == '.' || device)) || (i == n - 1 && (c == '.' || c == ' '));
        if ((KeepChar(c) || (keepWildcards && (c == '*' || c == '?'))) && !edge)
            out += (wchar_t)c;
        else
        {
            wchar_t hex[4];
            swprintf(hex, 4, L"%%%02X", c);
            out += hex;
        }
    }
    return out;
}

std::string UnescapeName(const wchar_t* dir)
{
    std::string out;
    for (const wchar_t* p = dir; *p; ++p)
    {
        unsigned v = 0;
        if (*p == L'%' && p[1] && p[2] && swscanf(p + 1, L"%2x", &v) == 1)
        {
            out += (char)v;
            p += 2;
        }
        else
            out += (char)(*p < 0x80 ? *p : '_');
    }
    return out;
}

// '*' / '?' match, ignoring case (the console's content file system ignores case).
bool WildMatch(const char* pat, const char* s)
{
    if (!*pat)
        return !*s;
    if (*pat == '*')
        return WildMatch(pat + 1, s) || (*s && WildMatch(pat, s + 1));
    return *s && (*pat == '?' || tolower((unsigned char)*pat) == tolower((unsigned char)*s)) && WildMatch(pat + 1, s + 1);
}

// The folder of a content type inside the saves folder ("" = the saves folder itself); NULL for
// a type the device does not hold.
const wchar_t* TypeSubdir(DWORD contentType)
{
    switch (contentType)
    {
        case XCONTENTTYPE_SAVEDGAME:   return L"";
        case XCONTENTTYPE_MARKETPLACE: return L"Marketplace";
        case XCONTENTTYPE_PUBLISHER:   return L"Publisher";
        default:                       return NULL;
    }
}

const char* TypeName(DWORD contentType)
{
    switch (contentType)
    {
        case XCONTENTTYPE_SAVEDGAME:   return "SavedGame";
        case XCONTENTTYPE_MARKETPLACE: return "Marketplace";
        case XCONTENTTYPE_PUBLISHER:   return "Publisher";
        default:                       return NULL;
    }
}

bool DeviceUp()
{
    return !gSaves.empty() && !gDeviceRemoved && IsDir(gSaves);
}

// The folder of a local user's saves: the saves directory itself (one local profile on PC; the
// game's skaters are its ALIAS_<name> packages, side by side).
bool UserDir(DWORD userIndex, std::wstring* out)
{
    XUID xuid = 0;
    if (gSaves.empty() || XUserGetSigninState(userIndex) == eXUserSigninState_NotSignedIn ||
        XUserGetXUID(userIndex, &xuid) != ERROR_SUCCESS)
        return false;
    *out = gSaves;
    return MakeDir(*out);
}

// A package on disk: <dir>\<stem>.info / .sav / .png / .files\ .
struct Pkg
{
    std::wstring dir;           // the saves folder, or its type folder
    std::wstring stem;          // the package name, escaped

    std::wstring Info() const { return dir + L"\\" + stem + L".info"; }
    std::wstring Sav() const { return dir + L"\\" + stem + L".sav"; }
    std::wstring Png() const { return dir + L"\\" + stem + L".png"; }
    std::wstring Files() const { return dir + L"\\" + stem + L".files"; }
    std::wstring Staging() const { return dir + L"\\.staging\\" + stem; }
    std::string Name() const { return UnescapeName(stem.c_str()); }
    bool Same(const Pkg& o) const { return !_wcsicmp(dir.c_str(), o.dir.c_str()) && !_wcsicmp(stem.c_str(), o.stem.c_str()); }
};

bool PackageOf(DWORD userIndex, const XCONTENT_DATA* data, Pkg* out)
{
    std::wstring user;
    const wchar_t* sub = TypeSubdir(data->dwContentType);
    if (!sub || !UserDir(userIndex, &user))
        return false;
    char name[XCONTENT_MAX_FILENAME_LENGTH + 1];
    memcpy(name, data->szFileName, XCONTENT_MAX_FILENAME_LENGTH);
    name[XCONTENT_MAX_FILENAME_LENGTH] = 0;
    if (!name[0])
        return false;
    out->dir = sub[0] ? user + L"\\" + sub : user;
    out->stem = EscapeName(name);
    return true;
}

// The committed files of a package, as paths relative to its folder ("X.sav", "X.files\y").
void CommittedFiles(const Pkg& p, std::vector<std::wstring>* out)
{
    if (IsFile(p.Sav()))
        out->push_back(p.stem + L".sav");
    std::vector<std::wstring> extra;
    ListFiles(p.Files(), L"", &extra);
    for (const std::wstring& f : extra)
        out->push_back(p.stem + L".files\\" + f);
}

// ---- <name>.info ------------------------------------------------------------------------------

std::string MetaText(const ContentMeta& m)
{
    char line[600];
    std::string t;
    snprintf(line, sizeof(line), "; Skate save: what the game calls %s.sav and who made it. Keep it next to that file.\r\n[Save]\r\n",
             m.fileName);
    t += line;
    std::wstring display(m.displayName, wcsnlen(m.displayName, XCONTENT_MAX_DISPLAYNAME_LENGTH));
    for (wchar_t& c : display)
        if (c < 0x20)
            c = L' ';
    t += "DisplayName=" + Utf8(display) + "\r\n";
    snprintf(line, sizeof(line), "FileName=%s\r\nType=%s\r\nFlags=0x%08lX\r\nCreator=%016llX\r\n", m.fileName,
             TypeName(m.contentType) ? TypeName(m.contentType) : "?", (unsigned long)m.contentFlags,
             (unsigned long long)m.creator);
    t += line;
    SYSTEMTIME st;
    if (FileTimeToSystemTime(&m.created, &st))
    {
        snprintf(line, sizeof(line), "Created=%04u-%02u-%02uT%02u:%02u:%02uZ\r\n", st.wYear, st.wMonth, st.wDay, st.wHour,
                 st.wMinute, st.wSecond);
        t += line;
    }
    return t;
}

// Parses a .info; false when it is not one (damaged).  The package's name is its file name.
bool ParseMeta(const std::vector<unsigned char>& bytes, const Pkg& p, DWORD contentType, ContentMeta* m)
{
    memset(m, 0, sizeof(*m));
    std::string text(bytes.begin(), bytes.end());
    bool section = false, haveType = false, haveCreator = false;
    size_t pos = 0;
    while (pos < text.size())
    {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(pos, end - pos);
        pos = end + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
            line.pop_back();
        if (line.empty() || line[0] == ';')
            continue;
        if (line == "[Save]")
        {
            section = true;
            continue;
        }
        const size_t eq = line.find('=');
        if (!section || eq == std::string::npos)
            return false;
        const std::string key = line.substr(0, eq), value = line.substr(eq + 1);
        if (key == "DisplayName")
        {
            const std::wstring w = Wide(value.c_str());
            wcsncpy(m->displayName, w.c_str(), XCONTENT_MAX_DISPLAYNAME_LENGTH - 1);
        }
        else if (key == "Type")
        {
            if (!TypeName(contentType) || _stricmp(value.c_str(), TypeName(contentType)))
                return false;
            haveType = true;
        }
        else if (key == "Flags")
            m->contentFlags = strtoul(value.c_str(), NULL, 0);
        else if (key == "Creator")
        {
            char* stop = NULL;
            m->creator = _strtoui64(value.c_str(), &stop, 16);
            haveCreator = stop && stop != value.c_str() && !*stop;
        }
        else if (key == "Created")
        {
            SYSTEMTIME st;
            memset(&st, 0, sizeof(st));
            unsigned y, mo, d, h, mi, s;
            if (sscanf(value.c_str(), "%u-%u-%uT%u:%u:%uZ", &y, &mo, &d, &h, &mi, &s) == 6)
            {
                st.wYear = (WORD)y, st.wMonth = (WORD)mo, st.wDay = (WORD)d;
                st.wHour = (WORD)h, st.wMinute = (WORD)mi, st.wSecond = (WORD)s;
                SystemTimeToFileTime(&st, &m->created);
            }
        }
        // FileName= is for people reading the file: the package's name is the file's name
    }
    if (!section || !haveType || !haveCreator)
        return false;
    m->contentType = contentType;
    strncpy(m->fileName, p.Name().c_str(), XCONTENT_MAX_FILENAME_LENGTH - 1);
    return true;
}

// Reads <name>.info; false when missing or damaged.
bool ReadMeta(const Pkg& p, DWORD contentType, ContentMeta* meta)
{
    std::vector<unsigned char> bytes;
    return ReadWhole(p.Info(), &bytes) && bytes.size() < 16384 && ParseMeta(bytes, p, contentType, meta);
}

bool WriteMeta(const Pkg& p, const ContentMeta& meta)
{
    const std::string t = MetaText(meta);
    return SavesWriteFileAtomic(p.Info().c_str(), t.data(), t.size());
}

ContentMeta MakeMeta(DWORD userIndex, const XCONTENT_DATA* data, DWORD flags)
{
    ContentMeta m;
    memset(&m, 0, sizeof(m));
    m.contentType = data->dwContentType;
    m.contentFlags = flags & ~0xFu;
    XUserGetXUID(userIndex, &m.creator);
    GetSystemTimeAsFileTime(&m.created);
    memcpy(m.displayName, data->szDisplayName, sizeof(m.displayName));
    m.displayName[XCONTENT_MAX_DISPLAYNAME_LENGTH - 1] = 0;
    memcpy(m.fileName, data->szFileName, sizeof(m.fileName));
    m.fileName[XCONTENT_MAX_FILENAME_LENGTH - 1] = 0;
    return m;
}

// ---- mounts ------------------------------------------------------------------------------------

struct Mount
{
    Pkg pkg;
    DWORD userIndex;
    bool replace;           // CREATE_ALWAYS / TRUNCATE_EXISTING of an existing package: starts empty
    bool pendingMeta;       // .info written on commit
    ContentMeta meta;
};

std::map<std::string, Mount> gMounts;   // lower-case root name -> mount

std::string RootKey(LPCSTR root)
{
    std::string k(root ? root : "");
    while (!k.empty() && (k.back() == ':' || k.back() == '\\'))
        k.pop_back();
    for (char& c : k)
        c = (char)tolower((unsigned char)c);
    return k;
}

Mount* FindMountForPackage(const Pkg& pkg)
{
    for (auto& m : gMounts)
        if (m.second.pkg.Same(pkg))
            return &m.second;
    return NULL;
}

// Moves the staged files over the committed ones.  Returns false when one could not be moved
// (still open): it stays staged and is committed by the next close of the package.
bool Commit(Mount& m)
{
    const Pkg& p = m.pkg;
    const std::wstring staging = p.Staging();
    std::vector<std::wstring> staged;
    ListFiles(staging, L"", &staged);
    if (m.replace)
    {
        std::vector<std::wstring> old;
        CommittedFiles(p, &old);
        for (const std::wstring& f : old)
            if (std::find_if(staged.begin(), staged.end(), [&](const std::wstring& s) { return !_wcsicmp(s.c_str(), f.c_str()); }) == staged.end())
                DeleteFileW((p.dir + L"\\" + f).c_str());
        if (IsDir(p.Files()))
            RemoveDirectoryW(p.Files().c_str());    // when empty
    }
    bool ok = true;
    for (const std::wstring& f : staged)
    {
        const std::wstring to = p.dir + L"\\" + f;
        const size_t slash = to.find_last_of(L'\\');
        MakeDirs(to.substr(0, slash));
        if (!MoveFileExW((staging + L"\\" + f).c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        {
            ok = false;
            Logf("[sk8 saves] commit of \"%s\" failed (error %lu): kept staged\n", Utf8(f).c_str(), GetLastError());
        }
    }
    if (m.pendingMeta)
        ok = WriteMeta(p, m.meta) && ok;
    return ok;
}

void RemoveStaging(const Pkg& p)
{
    DeleteTree(p.Staging());
    RemoveDirectoryW((p.dir + L"\\.staging").c_str());     // when empty
}

DWORD Finish(PXOVERLAPPED o, DWORD result)
{
    if (!o)
        return result;
    o->InternalHigh = 0;
    o->dwExtendedError = result;
    o->InternalLow = result;
    if (o->hEvent)
        SetEvent(o->hEvent);
    if (o->pCompletionRoutine)
        o->pCompletionRoutine(result, 0, o);
    return ERROR_IO_PENDING;
}

// ---- enumerators -------------------------------------------------------------------------------

struct Enumerator
{
    std::vector<XCONTENT_DATA> items;
    size_t next;
    DWORD perCall;
};

std::map<HANDLE, Enumerator> gEnums;

void PruneEnumerators()
{
    for (auto it = gEnums.begin(); it != gEnums.end();)
    {
        DWORD flags;
        if (!GetHandleInformation(it->first, &flags))
            it = gEnums.erase(it);
        else
            ++it;
    }
}

// ---- start-up: interrupted work, saves of earlier builds ---------------------------------------

// Deletions and saves a crash interrupted (never committed, so never part of a save).
void CleanUpFolder(const std::wstring& dir)
{
    if (IsDir(dir + L"\\.trash"))
        DeleteTree(dir + L"\\.trash");
    if (IsDir(dir + L"\\.staging"))
        DeleteTree(dir + L"\\.staging");
}

void CleanUp()
{
    CleanUpFolder(gSaves);
    CleanUpFolder(gSaves + L"\\Publisher");
    CleanUpFolder(gSaves + L"\\Marketplace");
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileW((gSaves + L"\\.import-*").c_str(), &fd);
    if (f == INVALID_HANDLE_VALUE)
        return;
    do
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !wcsncmp(fd.cFileName, L".import-", 8))
            DeleteTree(gSaves + L"\\" + fd.cFileName);      // an import that did not finish
    while (FindNextFileW(f, &fd));
    FindClose(f);
}

bool IsTypeFolder(const wchar_t* name)
{
    return !_wcsicmp(name, L"Publisher") || !_wcsicmp(name, L"Marketplace");
}

bool SameBytes(const std::wstring& a, const std::wstring& b)
{
    std::vector<unsigned char> x, y;
    return ReadWhole(a, &x) && ReadWhole(b, &y) && x == y;
}

struct MoveCounts
{
    int moved = 0;          // files and .files folders moved up
    int same = 0;           // already there, byte for byte (the source copy was removed)
    int kept = 0;           // packages / files left where they were: the name is taken
};

// Moves the saves of folder src into dst (both on the saves volume: renames, atomic per file),
// never replacing anything in dst.  The files of one package (<stem>.info / .sav / .png / .files)
// move together: if any of them is taken in dst by a different file, the whole package stays in
// src (both are kept) and is reported.  The .info moves first, so an interrupted move leaves a
// package whose remaining files follow at the next start.  Publisher\ / Marketplace\ the same way.
void MoveSavesUp(const std::wstring& src, const std::wstring& dst, const char* what, MoveCounts* c)
{
    struct Entry { std::wstring name; bool dir; };
    std::map<std::wstring, std::vector<Entry>> groups;      // lower-case stem -> its files
    std::vector<std::wstring> typeFolders;
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileW((src + L"\\*").c_str(), &fd);
    if (f == INVALID_HANDLE_VALUE)
        return;
    do
    {
        const std::wstring n(fd.cFileName);
        const bool dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (n[0] == L'.')
            continue;       // ".", "..", bookkeeping (cleared before)
        if (dir && IsTypeFolder(n.c_str()))
        {
            typeFolders.push_back(n);
            continue;
        }
        if (!dir && EndsWithI(n, L".tmp"))
        {
            DeleteFileW((src + L"\\" + n).c_str());     // an atomic write that never finished
            continue;
        }
        std::wstring stem = n;
        for (const wchar_t* sfx : {L".info", L".sav", L".png", L".files"})
            if (EndsWithI(n, sfx) && (dir == !wcscmp(sfx, L".files")))
                stem = n.substr(0, n.size() - wcslen(sfx));
        for (wchar_t& ch : stem)
            ch = towlower(ch);
        groups[stem].push_back(Entry{n, dir});
    } while (FindNextFileW(f, &fd));
    FindClose(f);

    for (auto& g : groups)
    {
        std::vector<Entry>& files = g.second;
        std::stable_sort(files.begin(), files.end(), [](const Entry& x, const Entry& y) {
            return EndsWithI(x.name, L".info") && !EndsWithI(y.name, L".info");
        });
        std::wstring taken;
        for (const Entry& e : files)
            if (Exists(dst + L"\\" + e.name) &&
                (e.dir || !IsFile(dst + L"\\" + e.name) || !SameBytes(src + L"\\" + e.name, dst + L"\\" + e.name)))
                taken = e.name;
        if (!taken.empty())
        {
            ++c->kept;
            Logf("[sk8 saves] %s: %s\\%s* NOT moved: %s already has a different %s; both are kept (to use the "
                 "other one, rename all its files to a new name and move them into %s)\n",
                 what, Utf8(src).c_str(), Utf8(files[0].name.substr(0, g.first.size())).c_str(), Utf8(dst).c_str(),
                 Utf8(taken).c_str(), Utf8(dst).c_str());
            continue;
        }
        MakeDirs(dst);
        for (const Entry& e : files)
        {
            const std::wstring from = src + L"\\" + e.name, to = dst + L"\\" + e.name;
            if (Exists(to))
            {
                DeleteFileW(from.c_str());      // the same bytes are there already
                ++c->same;
            }
            else if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH))
                ++c->moved;
            else
            {
                ++c->kept;
                Logf("[sk8 saves] %s: moving %s to %s failed (error %lu): left where it is\n", what, Utf8(from).c_str(),
                     Utf8(to).c_str(), GetLastError());
            }
        }
    }
    for (const std::wstring& t : typeFolders)
    {
        CleanUpFolder(src + L"\\" + t);
        MoveSavesUp(src + L"\\" + t, dst + L"\\" + t, what, c);
        RemoveDirectoryW((src + L"\\" + t).c_str());     // when empty
    }
}

// Saves of the layout of 2026-11-21 (one folder per gamertag, <saves>\<gamertag>\...): moved up
// into the saves folder itself.  A folder is removed once it is empty.  Returns whether there was
// one (its saves were imported from the earlier builds' folder already, if there were any).
bool MigrateProfileFolders()
{
    std::vector<std::wstring> folders;
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileW((gSaves + L"\\*").c_str(), &fd);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    do
    {
        const std::wstring n(fd.cFileName);
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && n[0] != L'.' && !IsTypeFolder(n.c_str()) &&
            !EndsWithI(n, L".files"))
            folders.push_back(n);
    } while (FindNextFileW(f, &fd));
    FindClose(f);
    for (const std::wstring& n : folders)
    {
        const std::wstring dir = gSaves + L"\\" + n;
        CleanUpFolder(dir);
        MoveCounts c;
        MoveSavesUp(dir, gSaves, "move to one folder", &c);
        const bool removed = RemoveDirectoryW(dir.c_str()) != FALSE;     // when empty
        Logf("[sk8 saves] moved %d file(s) of %s up into %s (saves are no longer kept per gamertag)%s%s%s\n", c.moved,
             Utf8(dir).c_str(), Utf8(gSaves).c_str(), c.same ? "; identical copies already there removed" : "",
             c.kept ? "; some were kept where they are, see above" : "",
             removed ? "; folder removed" : "; folder kept (not empty)");
    }
    return !folders.empty();
}

// content.bin of earlier builds (to 2026-11-20): <saves>\<XUID>\<type>\<package>\content.bin.
#pragma pack(push, 1)
struct LegacyMeta
{
    char magic[4];                      // "S1CM"
    DWORD version;                      // 1
    DWORD contentType;
    DWORD contentFlags;
    ULONGLONG creator;
    FILETIME created;
    WCHAR displayName[XCONTENT_MAX_DISPLAYNAME_LENGTH];
    CHAR fileName[XCONTENT_MAX_FILENAME_LENGTH];
    DWORD crc;                          // CRC-32 of everything above
};
#pragma pack(pop)

DWORD Crc32(const void* data, size_t size)
{
    DWORD crc = 0xFFFFFFFFu;
    const unsigned char* p = (const unsigned char*)data;
    for (size_t i = 0; i < size; ++i)
    {
        crc ^= p[i];
        for (int k = 0; k < 8; ++k)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

bool ReadLegacyMeta(const std::wstring& pkgDir, LegacyMeta* meta)
{
    std::vector<unsigned char> bytes;
    if (!ReadWhole(pkgDir + L"\\content.bin", &bytes) || bytes.size() != sizeof(LegacyMeta))
        return false;
    memcpy(meta, &bytes[0], sizeof(*meta));
    return !memcmp(meta->magic, "S1CM", 4) && meta->version == 1 &&
           meta->crc == Crc32(meta, offsetof(LegacyMeta, crc));
}

// The import of earlier builds' saves happened (or there was nothing to import): a hidden file in
// the saves folder.
const wchar_t kImportedMarker[] = L".imported";

// Copies one profile folder of an earlier build (from = <old saves>\<XUID>) into the saves folder.
// Built in a hidden .import-legacy folder, then moved up like the per-gamertag folders (never
// replacing a file).  Returns false when it should be tried again next start.
bool ImportLegacyProfile(const std::wstring& from)
{
    const std::wstring tmp = gSaves + L"\\.import-legacy";
    DeleteTree(tmp);
    if (!MakeHiddenDir(tmp))
        return false;
    bool ok = true;
    int packages = 0, skipped = 0;
    if (IsFile(from + L"\\profile.ini"))
        ok = CopyFileW((from + L"\\profile.ini").c_str(), (tmp + L"\\profile.ini").c_str(), FALSE) != FALSE;
    static const struct { const wchar_t* legacyDir; DWORD type; } kTypes[] = {
        {L"savedgame", XCONTENTTYPE_SAVEDGAME}, {L"publisher", XCONTENTTYPE_PUBLISHER}, {L"marketplace", XCONTENTTYPE_MARKETPLACE}};
    for (const auto& t : kTypes)
    {
        const std::wstring typeDir = from + L"\\" + t.legacyDir;
        WIN32_FIND_DATAW fd;
        HANDLE f = FindFirstFileW((typeDir + L"\\*").c_str(), &fd);
        if (f == INVALID_HANDLE_VALUE)
            continue;
        do
        {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.')
                continue;
            const std::wstring old = typeDir + L"\\" + fd.cFileName;
            LegacyMeta lm;
            if (!ReadLegacyMeta(old, &lm) || lm.contentType != t.type)
            {
                Logf("[sk8 saves] import: %s has no readable content.bin: not imported\n", Utf8(old).c_str());
                ++skipped;
                continue;
            }
            lm.fileName[XCONTENT_MAX_FILENAME_LENGTH - 1] = 0;
            lm.displayName[XCONTENT_MAX_DISPLAYNAME_LENGTH - 1] = 0;
            Pkg p;
            p.dir = TypeSubdir(t.type)[0] ? tmp + L"\\" + TypeSubdir(t.type) : tmp;
            p.stem = EscapeName(lm.fileName);
            MakeDir(p.dir);
            ContentMeta m;
            memset(&m, 0, sizeof(m));
            m.contentType = lm.contentType;
            m.contentFlags = lm.contentFlags;
            m.creator = lm.creator;
            m.created = lm.created;
            memcpy(m.displayName, lm.displayName, sizeof(m.displayName));
            memcpy(m.fileName, lm.fileName, sizeof(m.fileName));
            std::vector<std::wstring> files;
            ListFiles(old + L"\\files", L"", &files);
            for (const std::wstring& rel : files)
            {
                const std::wstring dst = !_wcsicmp(rel.c_str(), p.stem.c_str()) ? p.Sav() : p.Files() + L"\\" + rel;
                MakeDirs(dst.substr(0, dst.find_last_of(L'\\')));
                ok = CopyFileW((old + L"\\files\\" + rel).c_str(), dst.c_str(), FALSE) && ok;
            }
            if (IsFile(old + L"\\thumbnail.png"))
                ok = CopyFileW((old + L"\\thumbnail.png").c_str(), p.Png().c_str(), FALSE) && ok;
            ok = WriteMeta(p, m) && ok;
            ++packages;
            Logf("[sk8 saves] import: \"%s\" (%s) -> %s.sav\n", lm.fileName, Utf8(m.displayName).c_str(), Utf8(p.stem).c_str());
        } while (FindNextFileW(f, &fd));
        FindClose(f);
    }
    if (!ok)
    {
        Logf("[sk8 saves] import from %s failed (error %lu): nothing imported, tried again next start\n",
             Utf8(from).c_str(), GetLastError());
        DeleteTree(tmp);
        return false;
    }
    MoveCounts c;
    MoveSavesUp(tmp, gSaves, "import", &c);
    DeleteTree(tmp);
    Logf("[sk8 saves] imported %d save(s) from %s into %s: %d file(s) (the old folder is left as it is)%s%s\n",
         packages, Utf8(from).c_str(), Utf8(gSaves).c_str(), c.moved + c.same,
         skipped ? "; some were unreadable, see above" : "",
         c.kept ? "; some names were taken in the saves folder and were not imported, see above" : "");
    return true;
}

// Imports the saves of an earlier build (legacy = its saves directory: one folder per XUID, which
// was derived from the gamertag then).  Every one is the local player's now (the PC has one fixed
// local XUID), so all XUID folders are imported, in name order; a name already taken is kept out
// and logged.  Returns false when it should be tried again next start.
bool ImportLegacy(const std::wstring& legacy)
{
    std::vector<std::wstring> profiles;
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileW((legacy + L"\\*").c_str(), &fd);
    if (f == INVALID_HANDLE_VALUE)
        return true;
    do
    {
        const std::wstring n(fd.cFileName);
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && n.size() == 16 &&
            n.find_first_not_of(L"0123456789ABCDEFabcdef") == std::wstring::npos)
            profiles.push_back(n);
    } while (FindNextFileW(f, &fd));
    FindClose(f);
    std::sort(profiles.begin(), profiles.end());
    bool ok = true;
    for (const std::wstring& n : profiles)
        ok = ImportLegacyProfile(legacy + L"\\" + n) && ok;
    return ok;
}

} // namespace

// ---- sk8pc/saves.h -----------------------------------------------------------------------------

bool SavesInit(const char* savesDir)
{
    gSaves.clear();
    if (!savesDir || !savesDir[0])
    {
        Log("[sk8 saves] no storage device (--no-saves): the game runs without saving\n");
        return false;
    }
    wchar_t wide[1024], full[1024];
    if (!MultiByteToWideChar(CP_UTF8, 0, savesDir, -1, wide, 1024) || !GetFullPathNameW(wide, 1024, full, NULL))
        return false;
    std::wstring dir(full);
    while (dir.size() > 3 && (dir.back() == L'\\' || dir.back() == L'/'))
        dir.pop_back();
    if (!MakeDirs(dir) || !IsDir(dir))
    {
        Logf("[sk8 saves] cannot create the saves directory %s: no storage device\n", savesDir);
        return false;
    }
    gSaves = dir;
    CleanUp();
    Logf("[sk8 saves] storage device: %s\n", savesDir);

    // Saves of the per-gamertag layout (<saves>\<gamertag>\) move up into the saves folder.
    const bool hadProfileFolders = MigrateProfileFolders();

    // Saves of earlier builds (every XUID folder there): imported into the default directory (or
    // from a test's copy) once.
    // A per-gamertag folder means that layout's own import ran already.
    char def[1024], legacy[1024];
    wchar_t wdef[1024], defFull[1024], wlegacy[1024], legacyFull[1024];
    const bool isDefault = SavesDefaultDir(def, sizeof(def)) && MultiByteToWideChar(CP_UTF8, 0, def, -1, wdef, 1024) &&
                           GetFullPathNameW(wdef, 1024, defFull, NULL) && !_wcsicmp(defFull, gSaves.c_str());
    const std::wstring marker = gSaves + L"\\" + kImportedMarker;
    if ((isDefault || SavesLegacyDirOverridden()) && !IsFile(marker))
    {
        bool done = true;
        if (!hadProfileFolders && SavesLegacyDir(legacy, sizeof(legacy)) &&
            MultiByteToWideChar(CP_UTF8, 0, legacy, -1, wlegacy, 1024) && GetFullPathNameW(wlegacy, 1024, legacyFull, NULL) &&
            _wcsicmp(legacyFull, gSaves.c_str()) && IsDir(legacyFull))
            done = ImportLegacy(legacyFull);
        static const char kText[] = "; Skate: the saves of earlier builds (%APPDATA%\\Skate1PC\\saves) were imported into this folder,\r\n"
                                    "; or there were none. Delete this file to import them again (files already here are never replaced).\r\n";
        if (done && SavesWriteFileAtomic(marker.c_str(), kText, sizeof(kText) - 1))
            SetFileAttributesW(marker.c_str(), FILE_ATTRIBUTE_HIDDEN);
    }
    return true;
}

const char* GetSavesDir()
{
    static char utf8[1024];
    WideCharToMultiByte(CP_UTF8, 0, gSaves.c_str(), -1, utf8, sizeof(utf8), NULL, NULL);
    return utf8;
}

bool SavesDeviceAvailable()
{
    return DeviceUp();
}

void SavesSetFreeBytesLimit(unsigned long long bytes)
{
    gFreeLimit = bytes;
}

void SavesSetDeviceRemoved(bool removed)
{
    gDeviceRemoved = removed;
}

bool SavesUserDirectory(unsigned userIndex, wchar_t* out, size_t outCount)
{
    std::wstring dir;
    if (!UserDir(userIndex, &dir) || dir.size() >= outCount)
        return false;
    wcscpy(out, dir.c_str());
    return true;
}

bool SavesWriteFileAtomic(const wchar_t* path, const void* data, size_t size)
{
    const std::wstring tmp = std::wstring(path) + L".tmp";
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    DWORD wrote = 0;
    bool ok = (size == 0 || (::WriteFile(h, data, (DWORD)size, &wrote, NULL) && wrote == size)) &&
              FlushFileBuffers(h);
    CloseHandle(h);
    ok = ok && MoveFileExW(tmp.c_str(), path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!ok)
        DeleteFileW(tmp.c_str());
    return ok;
}

namespace {

// Splits "<root>:\a\b" into the lower-case root key and its components; false for a path that
// cannot be a content path ("." / "..", non-ASCII: the console's content file names are ASCII).
bool SplitContentPath(const wchar_t* path, std::string* key, std::vector<std::string>* comps)
{
    const wchar_t* colon = path ? wcschr(path, L':') : NULL;
    if (!colon || colon == path)
        return false;
    for (const wchar_t* p = path; p < colon; ++p)
        *key += (char)tolower(*p < 0x80 ? (int)*p : '_');
    std::string comp;
    for (const wchar_t* p = colon + 1;; ++p)
    {
        if (*p && *p != L'\\' && *p != L'/')
        {
            if (*p >= 0x80)
                return false;
            comp += (char)*p;
            continue;
        }
        if (comp == "." || comp == "..")
            return false;
        if (!comp.empty())
            comps->push_back(comp);
        comp.clear();
        if (!*p)
            break;
    }
    return true;
}

} // namespace

bool SavesMapContentPath(const wchar_t* path, bool write, wchar_t* out, size_t outCount)
{
    std::string key;
    std::vector<std::string> comps;
    if (!SplitContentPath(path, &key, &comps))
        return false;

    std::lock_guard<std::mutex> g(gLock);
    auto it = gMounts.find(key);
    if (it == gMounts.end())
        return false;
    const Mount& m = it->second;
    const Pkg& p = m.pkg;
    // The file named like the package is <name>.sav; any other file (or a search that cannot match
    // that one) is under <name>.files\.  The names are the game's, escaped like package names.
    bool wildcard = false;
    for (const std::string& c : comps)
        wildcard |= c.find_first_of("*?") != std::string::npos;
    std::wstring rel;
    if (comps.size() == 1 && (wildcard ? WildMatch(comps[0].c_str(), p.Name().c_str()) : !_wcsicmp(EscapeName(comps[0].c_str()).c_str(), p.stem.c_str())))
        rel = p.stem + L".sav";
    else if (!comps.empty())
    {
        rel = p.stem + L".files";
        for (const std::string& c : comps)
            rel += L"\\" + EscapeName(c.c_str(), true);
    }
    std::wstring result;
    if (rel.empty())
        result = p.dir;     // the root itself
    else
    {
        const std::wstring staged = p.Staging() + L"\\" + rel;
        const std::wstring committed = p.dir + L"\\" + rel;
        if (write && !wildcard)
        {
            MakeHiddenDir(p.dir + L"\\.staging");
            MakeDirs(staged.substr(0, staged.find_last_of(L'\\')));
            // read-modify-write: the staged copy starts as the committed file
            if (!m.replace && !Exists(staged) && IsFile(committed))
                CopyFileW(committed.c_str(), staged.c_str(), FALSE);
            result = staged;
        }
        else if (m.replace || (!wildcard && Exists(staged)))
            result = staged;
        else
            result = committed;
    }
    if (result.size() >= outCount)
        return false;
    wcscpy(out, result.c_str());
    return true;
}

bool SavesContentFoundName(const wchar_t* contentPath, const wchar_t* hostName, wchar_t* out, size_t outCount)
{
    std::string key;
    std::vector<std::string> comps;
    if (!hostName || !SplitContentPath(contentPath, &key, &comps))
        return false;
    std::string name;
    {
        std::lock_guard<std::mutex> g(gLock);
        auto it = gMounts.find(key);
        if (it == gMounts.end())
            return false;
        const Pkg& p = it->second.pkg;
        if (!_wcsicmp(hostName, (p.stem + L".sav").c_str()))
            name = p.Name();
        else if (wcschr(hostName, L'%'))
            name = UnescapeName(hostName);
        else
            return false;
    }
    if (name.size() >= outCount)
        return false;
    for (size_t i = 0; i <= name.size(); ++i)
        out[i] = (wchar_t)(unsigned char)name[i];
    return true;
}

} // namespace sk8pc

using namespace sk8pc;

extern "C" {

// ------------------------------------------------------------------------------------------
// Device
// ------------------------------------------------------------------------------------------
DWORD WINAPI XContentGetDeviceState(XCONTENTDEVICEID DeviceID, PXOVERLAPPED pOverlapped)
{
    return Finish(pOverlapped, DeviceID == kDeviceId && DeviceUp() ? ERROR_SUCCESS : ERROR_DEVICE_NOT_CONNECTED);
}

DWORD WINAPI XContentGetDeviceData(XCONTENTDEVICEID DeviceID, PXDEVICE_DATA pDeviceData)
{
    if (!pDeviceData)
        return ERROR_INVALID_PARAMETER;
    memset(pDeviceData, 0, sizeof(*pDeviceData));
    if (DeviceID != kDeviceId || !DeviceUp())
        return ERROR_DEVICE_NOT_CONNECTED;
    ULARGE_INTEGER freeToCaller, total;
    if (!GetDiskFreeSpaceExW(gSaves.c_str(), &freeToCaller, &total, NULL))
        return ERROR_DEVICE_NOT_CONNECTED;
    pDeviceData->DeviceID = kDeviceId;
    pDeviceData->DeviceType = XCONTENTDEVICETYPE_HDD;
    pDeviceData->ulDeviceBytes = std::min<ULONGLONG>(total.QuadPart, kDeviceBytesCap);
    ULONGLONG freeBytes = std::min<ULONGLONG>(freeToCaller.QuadPart, kDeviceBytesCap);
    if (gFreeLimit)
        freeBytes = std::min<ULONGLONG>(freeBytes, gFreeLimit);
    pDeviceData->ulDeviceFreeBytes = freeBytes & ~0xFFFull;
    wcsncpy(pDeviceData->wszFriendlyName, kDeviceName, XCONTENTDEVICE_MAX_NAME_LENGTH - 1);
    return ERROR_SUCCESS;
}

DWORD WINAPI XContentGetDeviceName(XCONTENTDEVICEID DeviceID, LPWSTR wszName, DWORD cchName)
{
    if (!wszName || !cchName)
        return ERROR_INVALID_PARAMETER;
    wszName[0] = 0;
    if (DeviceID != kDeviceId || !DeviceUp())
        return ERROR_DEVICE_NOT_CONNECTED;
    if (cchName <= wcslen(kDeviceName))
        return ERROR_INSUFFICIENT_BUFFER;
    wcscpy(wszName, kDeviceName);
    return ERROR_SUCCESS;
}

DWORD WINAPI XShowDeviceSelectorUI(DWORD dwUserIndex, DWORD /*dwContentType*/, DWORD /*dwContentFlags*/,
                                   ULARGE_INTEGER uliBytesRequested, PXCONTENTDEVICEID pDeviceID,
                                   PXOVERLAPPED pOverlapped)
{
    if (!pDeviceID)
        return ERROR_INVALID_PARAMETER;
    if (XUserGetSigninState(dwUserIndex) == eXUserSigninState_NotSignedIn)
        return ERROR_NO_SUCH_USER;
    // No Guide: the only device is chosen at once, if it can take the request.
    XDEVICE_DATA dd;
    DWORD result = ERROR_CANCELLED;
    if (XContentGetDeviceData(kDeviceId, &dd) == ERROR_SUCCESS && dd.ulDeviceFreeBytes >= uliBytesRequested.QuadPart)
    {
        *pDeviceID = kDeviceId;
        result = ERROR_SUCCESS;
    }
    else
        Logf("[sk8 saves] device selector: no storage device can take %llu bytes\n",
             (unsigned long long)uliBytesRequested.QuadPart);
    return Finish(pOverlapped, result);
}

// ------------------------------------------------------------------------------------------
// Packages
// ------------------------------------------------------------------------------------------
DWORD WINAPI XContentCreateEx(DWORD dwUserIndex, LPCSTR szRootName, CONST XCONTENT_DATA* pContentData,
                              DWORD dwContentFlags, PDWORD pdwDisposition, PDWORD pdwLicenseMask,
                              SIZE_T /*dwFileCacheSize*/, ULARGE_INTEGER /*uliContentSize*/,
                              PXOVERLAPPED pOverlapped)
{
    if (pdwDisposition)
        *pdwDisposition = XCONTENT_NONE;
    if (pdwLicenseMask)
        *pdwLicenseMask = 0;
    const DWORD disposition = dwContentFlags & 0xF;
    const std::string key = RootKey(szRootName);
    if (!pContentData || key.empty() || disposition < CREATE_NEW || disposition > TRUNCATE_EXISTING)
        return Finish(pOverlapped, ERROR_INVALID_PARAMETER);
    if (XUserGetSigninState(dwUserIndex) == eXUserSigninState_NotSignedIn)
        return Finish(pOverlapped, ERROR_NO_SUCH_USER);
    if (pContentData->DeviceID != kDeviceId || !DeviceUp())
        return Finish(pOverlapped, ERROR_DEVICE_NOT_CONNECTED);
    Pkg pkg;
    if (!PackageOf(dwUserIndex, pContentData, &pkg))
        return Finish(pOverlapped, pContentData->szFileName[0] ? ERROR_INVALID_PARAMETER : ERROR_INVALID_NAME);

    std::lock_guard<std::mutex> g(gLock);
    if (gMounts.count(key))
        return Finish(pOverlapped, ERROR_ALREADY_ASSIGNED);
    if (FindMountForPackage(pkg))
        return Finish(pOverlapped, ERROR_SHARING_VIOLATION);

    const bool exists = IsFile(pkg.Info());
    ContentMeta meta;
    const bool metaOk = exists && ReadMeta(pkg, pContentData->dwContentType, &meta);
    if (exists && disposition == CREATE_NEW)
        return Finish(pOverlapped, ERROR_ALREADY_EXISTS);
    if (!exists && (disposition == OPEN_EXISTING || disposition == TRUNCATE_EXISTING))
        return Finish(pOverlapped, ERROR_PATH_NOT_FOUND);
    if (exists && !metaOk && (disposition == OPEN_EXISTING || disposition == OPEN_ALWAYS))
        return Finish(pOverlapped, ERROR_FILE_CORRUPT);

    Mount m;
    m.pkg = pkg;
    m.userIndex = dwUserIndex;
    m.replace = exists && (disposition == CREATE_ALWAYS || disposition == TRUNCATE_EXISTING || !metaOk);
    m.pendingMeta = m.replace;
    m.meta = MakeMeta(dwUserIndex, pContentData, dwContentFlags);
    if (exists && metaOk && disposition == TRUNCATE_EXISTING)
    {
        m.meta = meta;      // truncation keeps the package's identity
        m.pendingMeta = false;
    }

    // a crash may have left files staged: they never became part of the save
    if (IsDir(pkg.Staging()))
        DeleteTree(pkg.Staging());
    if (!exists)
    {
        // files of no package (a deletion a crash interrupted) are not part of the new one
        DeleteFileW(pkg.Sav().c_str());
        DeleteFileW(pkg.Png().c_str());
        if (IsDir(pkg.Files()))
            DeleteTree(pkg.Files());
        if (!MakeDirs(pkg.dir) || !WriteMeta(pkg, m.meta))
        {
            const DWORD err = GetLastError() == ERROR_DISK_FULL ? ERROR_DISK_FULL : ERROR_FUNCTION_FAILED;
            DeleteFileW(pkg.Info().c_str());
            return Finish(pOverlapped, err);
        }
    }
    gMounts[key] = m;
    if (pdwDisposition)
        *pdwDisposition = exists ? XCONTENT_OPENED_EXISTING : XCONTENT_CREATED_NEW;
    return Finish(pOverlapped, ERROR_SUCCESS);
}

DWORD WINAPI XContentCreate(DWORD dwUserIndex, LPCSTR szRootName, CONST XCONTENT_DATA* pContentData,
                            DWORD dwContentFlags, PDWORD pdwDisposition, PDWORD pdwLicenseMask,
                            PXOVERLAPPED pOverlapped)
{
    ULARGE_INTEGER size;
    size.QuadPart = 0;
    return XContentCreateEx(dwUserIndex, szRootName, pContentData, dwContentFlags, pdwDisposition,
                            pdwLicenseMask, 0, size, pOverlapped);
}

DWORD WINAPI XContentClose(LPCSTR szRootName, PXOVERLAPPED pOverlapped)
{
    std::lock_guard<std::mutex> g(gLock);
    auto it = gMounts.find(RootKey(szRootName));
    if (it == gMounts.end())
        return Finish(pOverlapped, ERROR_INVALID_PARAMETER);
    Commit(it->second);
    RemoveStaging(it->second.pkg);     // only what could not be committed is left
    gMounts.erase(it);
    return Finish(pOverlapped, ERROR_SUCCESS);
}

DWORD WINAPI XContentFlush(LPCSTR szRootName, PXOVERLAPPED pOverlapped)
{
    // Files may still be open: the commit happens at XContentClose.
    std::lock_guard<std::mutex> g(gLock);
    return Finish(pOverlapped, gMounts.count(RootKey(szRootName)) ? ERROR_SUCCESS : ERROR_INVALID_PARAMETER);
}

DWORD WINAPI XContentDelete(DWORD dwUserIndex, CONST XCONTENT_DATA* pContentData, PXOVERLAPPED pOverlapped)
{
    if (!pContentData)
        return Finish(pOverlapped, ERROR_INVALID_PARAMETER);
    if (pContentData->DeviceID != kDeviceId || !DeviceUp())
        return Finish(pOverlapped, ERROR_DEVICE_NOT_CONNECTED);
    Pkg pkg;
    if (!PackageOf(dwUserIndex, pContentData, &pkg))
        return Finish(pOverlapped, ERROR_FILE_NOT_FOUND);
    std::lock_guard<std::mutex> g(gLock);
    if (!IsFile(pkg.Info()))
        return Finish(pOverlapped, ERROR_FILE_NOT_FOUND);
    if (FindMountForPackage(pkg))
        return Finish(pOverlapped, ERROR_SHARING_VIOLATION);
    // Gone with the rename of the .info; the rest follows and may be interrupted harmlessly (files
    // without a .info are no package, and are cleared when one of that name is made).
    const std::wstring trash = pkg.dir + L"\\.trash";
    wchar_t unique[40];
    swprintf(unique, 40, L"\\%08lX%08lX", GetCurrentProcessId(), GetTickCount());
    const std::wstring to = trash + unique;
    if (!MakeHiddenDir(trash) || !MakeDir(to))
        return Finish(pOverlapped, ERROR_ACCESS_DENIED);
    if (!MoveFileExW(pkg.Info().c_str(), (to + L"\\" + pkg.stem + L".info").c_str(), MOVEFILE_WRITE_THROUGH))
    {
        const DWORD err = GetLastError();
        RemoveDirectoryW(to.c_str());
        RemoveDirectoryW(trash.c_str());
        return Finish(pOverlapped, err == ERROR_FILE_NOT_FOUND ? ERROR_FILE_NOT_FOUND : ERROR_ACCESS_DENIED);
    }
    MoveFileExW(pkg.Sav().c_str(), (to + L"\\" + pkg.stem + L".sav").c_str(), MOVEFILE_WRITE_THROUGH);
    MoveFileExW(pkg.Png().c_str(), (to + L"\\" + pkg.stem + L".png").c_str(), MOVEFILE_WRITE_THROUGH);
    MoveFileExW(pkg.Files().c_str(), (to + L"\\" + pkg.stem + L".files").c_str(), MOVEFILE_WRITE_THROUGH);
    DeleteTree(to);
    RemoveDirectoryW(trash.c_str());    // when empty
    return Finish(pOverlapped, ERROR_SUCCESS);
}

DWORD WINAPI XContentGetCreator(DWORD dwUserIndex, CONST XCONTENT_DATA* pContentData, PBOOL pfUserIsCreator,
                                PXUID pxuid, PXOVERLAPPED pOverlapped)
{
    if (!pContentData || !pfUserIsCreator)
        return Finish(pOverlapped, ERROR_INVALID_PARAMETER);
    *pfUserIsCreator = FALSE;
    if (pxuid)
        *pxuid = INVALID_XUID;
    if (pContentData->DeviceID != kDeviceId || !DeviceUp())
        return Finish(pOverlapped, ERROR_DEVICE_NOT_CONNECTED);
    Pkg pkg;
    if (!PackageOf(dwUserIndex, pContentData, &pkg))
        return Finish(pOverlapped, ERROR_PATH_NOT_FOUND);
    ContentMeta meta;
    {
        std::lock_guard<std::mutex> g(gLock);
        const Mount* m = FindMountForPackage(pkg);
        if (m && m->pendingMeta)
            meta = m->meta;
        else if (!ReadMeta(pkg, pContentData->dwContentType, &meta))
            return Finish(pOverlapped, IsFile(pkg.Info()) ? ERROR_FILE_CORRUPT : ERROR_PATH_NOT_FOUND);
    }
    // Every save in the saves folder is the local player's (one fixed local XUID on PC, whatever the
    // gamertag): it reports the signed-in profile as its creator, as the console does for a package
    // the same profile made.  The .info's Creator may still hold the gamertag-derived XUID of builds
    // before 2026-11-21; it is left as it is (rewritten when the game saves the package again).
    XUID self = INVALID_XUID;
    XUserGetXUID(dwUserIndex, &self);
    *pfUserIsCreator = self != INVALID_XUID;
    if (pxuid)
        *pxuid = self;
    return Finish(pOverlapped, ERROR_SUCCESS);
}

DWORD WINAPI XContentGetLicenseMask(PDWORD pdwLicenseMask, PXOVERLAPPED pOverlapped)
{
    if (pdwLicenseMask)
        *pdwLicenseMask = 0;
    return Finish(pOverlapped, ERROR_SUCCESS);
}

ULONGLONG WINAPI XContentCalculateSize(ULONGLONG cbData, DWORD cDirectories)
{
    // whole 4 KB clusters for the data and one per directory, plus the package overhead realmemcard
    // assumes for small packages (56 KB)
    return ((cbData + 4095) / 4096 + cDirectories) * 4096 + 56 * 1024;
}

DWORD WINAPI XContentSetThumbnail(DWORD dwUserIndex, CONST XCONTENT_DATA* pContentData, CONST BYTE* pbThumbnail,
                                  DWORD cbThumbnail, PXOVERLAPPED pOverlapped)
{
    if (!pContentData || (!pbThumbnail && cbThumbnail))
        return Finish(pOverlapped, ERROR_INVALID_PARAMETER);
    if (pContentData->DeviceID != kDeviceId || !DeviceUp())
        return Finish(pOverlapped, ERROR_DEVICE_NOT_CONNECTED);
    Pkg pkg;
    if (!PackageOf(dwUserIndex, pContentData, &pkg) || !IsFile(pkg.Info()))
        return Finish(pOverlapped, ERROR_PATH_NOT_FOUND);
    return Finish(pOverlapped, SavesWriteFileAtomic(pkg.Png().c_str(), pbThumbnail, cbThumbnail)
                                   ? ERROR_SUCCESS : ERROR_FUNCTION_FAILED);
}

DWORD WINAPI XContentGetThumbnail(DWORD dwUserIndex, CONST XCONTENT_DATA* pContentData, PBYTE pbThumbnail,
                                  PDWORD pcbThumbnail, PXOVERLAPPED pOverlapped)
{
    if (!pContentData || !pcbThumbnail)
        return Finish(pOverlapped, ERROR_INVALID_PARAMETER);
    if (pContentData->DeviceID != kDeviceId || !DeviceUp())
        return Finish(pOverlapped, ERROR_DEVICE_NOT_CONNECTED);
    Pkg pkg;
    std::vector<unsigned char> bytes;
    if (!PackageOf(dwUserIndex, pContentData, &pkg) || !IsFile(pkg.Info()))
        return Finish(pOverlapped, ERROR_PATH_NOT_FOUND);
    if (!ReadWhole(pkg.Png(), &bytes))
        return Finish(pOverlapped, ERROR_FILE_NOT_FOUND);
    const DWORD room = *pcbThumbnail;
    *pcbThumbnail = (DWORD)bytes.size();
    if (!pbThumbnail || room < bytes.size())
        return Finish(pOverlapped, ERROR_INSUFFICIENT_BUFFER);
    if (!bytes.empty())
        memcpy(pbThumbnail, &bytes[0], bytes.size());
    return Finish(pOverlapped, ERROR_SUCCESS);
}

// ------------------------------------------------------------------------------------------
// Enumeration
// ------------------------------------------------------------------------------------------
DWORD WINAPI XContentCreateEnumerator(DWORD dwUserIndex, XCONTENTDEVICEID DeviceID, DWORD dwContentType,
                                      DWORD /*dwContentFlags*/, DWORD cItem, PDWORD pcbBuffer, PHANDLE phEnum)
{
    if (!phEnum || cItem == 0)
        return ERROR_INVALID_PARAMETER;
    *phEnum = INVALID_HANDLE_VALUE;
    if (XUserGetSigninState(dwUserIndex) == eXUserSigninState_NotSignedIn)
        return ERROR_NO_SUCH_USER;
    // A device that is not there is an invalid argument (realmemcard: "no card").
    if ((DeviceID != XCONTENTDEVICE_ANY && DeviceID != kDeviceId) || (DeviceID == kDeviceId && !DeviceUp()))
        return (DWORD)E_INVALIDARG;
    const wchar_t* sub = TypeSubdir(dwContentType);
    if (!sub)
        return ERROR_INVALID_PARAMETER;

    Enumerator e;
    e.next = 0;
    e.perCall = cItem;
    std::wstring user;
    if (DeviceUp() && UserDir(dwUserIndex, &user))
    {
        const std::wstring dir = sub[0] ? user + L"\\" + sub : user;
        WIN32_FIND_DATAW fd;
        HANDLE f = FindFirstFileW((dir + L"\\*.info").c_str(), &fd);
        std::vector<std::wstring> names;     // package names (escaped): <name>.info
        if (f != INVALID_HANDLE_VALUE)
        {
            do
            {
                const std::wstring n(fd.cFileName);
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && n[0] != L'.' && EndsWithI(n, L".info"))
                    names.push_back(n.substr(0, n.size() - 5));
            } while (FindNextFileW(f, &fd));
            FindClose(f);
        }
        std::sort(names.begin(), names.end(), [](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
        for (const std::wstring& n : names)
        {
            XCONTENT_DATA cd;
            memset(&cd, 0, sizeof(cd));
            cd.DeviceID = kDeviceId;
            cd.dwContentType = dwContentType;
            Pkg p;
            p.dir = dir;
            p.stem = n;
            ContentMeta meta;
            if (ReadMeta(p, dwContentType, &meta))
            {
                memcpy(cd.szDisplayName, meta.displayName, sizeof(cd.szDisplayName));
                memcpy(cd.szFileName, meta.fileName, sizeof(cd.szFileName));
            }
            else
            {
                const std::string name = UnescapeName(n.c_str());
                strncpy(cd.szFileName, name.c_str(), XCONTENT_MAX_FILENAME_LENGTH - 1);
            }
            cd.szDisplayName[XCONTENT_MAX_DISPLAYNAME_LENGTH - 1] = 0;
            cd.szFileName[XCONTENT_MAX_FILENAME_LENGTH - 1] = 0;
            e.items.push_back(cd);
        }
    }
    HANDLE h = CreateEventA(NULL, TRUE, FALSE, NULL);       // CloseHandle ends it
    if (!h)
        return ERROR_NOT_ENOUGH_MEMORY;
    std::lock_guard<std::mutex> g(gLock);
    PruneEnumerators();
    gEnums[h] = e;
    *phEnum = h;
    if (pcbBuffer)
        *pcbBuffer = cItem * (DWORD)sizeof(XCONTENT_DATA);
    return ERROR_SUCCESS;
}

int Sk8XContentEnumerate(HANDLE hEnum, PVOID pvBuffer, DWORD cbBuffer, PDWORD pcItemsReturned,
                         PXOVERLAPPED pOverlapped, DWORD* pResult)
{
    std::lock_guard<std::mutex> g(gLock);
    auto it = gEnums.find(hEnum);
    if (it == gEnums.end())
        return 0;
    Enumerator& e = it->second;
    DWORD n = 0;
    const DWORD room = pvBuffer ? cbBuffer / (DWORD)sizeof(XCONTENT_DATA) : 0;
    while (n < room && n < e.perCall && e.next < e.items.size())
        ((XCONTENT_DATA*)pvBuffer)[n++] = e.items[e.next++];
    if (pcItemsReturned)
        *pcItemsReturned = n;
    DWORD result = ERROR_SUCCESS;
    if (n == 0)
        result = (room == 0 && e.next < e.items.size()) ? ERROR_INSUFFICIENT_BUFFER : ERROR_NO_MORE_FILES;
    if (pOverlapped)
    {
        pOverlapped->InternalHigh = n;
        pOverlapped->dwExtendedError = result;
        pOverlapped->InternalLow = result;
        if (pOverlapped->hEvent)
            SetEvent(pOverlapped->hEvent);
        if (pOverlapped->pCompletionRoutine)
            pOverlapped->pCompletionRoutine(result, n, pOverlapped);
        result = ERROR_IO_PENDING;
    }
    *pResult = result;
    return 1;
}

} // extern "C"
