// saves_test.cpp - self-checking test of the PC save-game layer (sk8pc_saves_test).
//
//   sk8pc_saves_test [--keep]
//
// Drives the game's own memory card code - RealmcIface::XenonUtil of realmemcard_xenon, compiled
// as it is - on the XContent layer of port/platform (xcontent.cpp) and the file guard, in a
// scratch saves directory under %TEMP% that is removed at the end (--keep leaves it):
//
//   first boot (no package) -> create + write (staged until close) -> enumerate (display name) ->
//   size -> read back + EOF -> overwrite (old save intact until the commit) -> package file
//   search -> corrupt .info -> delete -> "full" device -> removed device -> import of an earlier
//   build's saves (every XUID folder) -> per-gamertag folders moved up (name collision: both kept)
//   -> no device at all; profile settings (default, write, read back, file).  The local player has
//   one fixed XUID whatever the gamertag (run as gamertag "GamerB"): saves stamped with other
//   (gamertag-derived) XUIDs open as the player's own.
// The saves are plain files: <saves>\<package>.sav + .info (+ .png), all in one folder (sk8pc/saves.h).
// Exit code 0 = all checks passed.
#include "sk8pc/fsguard.h"
#include "sk8pc/log.h"
#include "sk8pc/paths.h"
#include "sk8pc/saves.h"

#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "realmemcard_core/memalloc.h"
#include "source/lib/xenon_util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

using namespace RealmcIface;
typedef eastl::basic_string<char, RealmcCore::allocator> Str;
typedef eastl::basic_string<wchar_t, RealmcCore::allocator> WStr;

namespace {

int gFailures = 0;
int gAsserts = 0;

void Check(bool ok, const char* what)
{
    sk8pc::Logf("[test] %s: %s\n", ok ? "ok  " : "FAIL", what);
    printf("[test] %s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++gFailures;
}

void CheckCr(ICardResult got, ICardResult want, const char* what)
{
    char line[256];
    snprintf(line, sizeof(line), "%s (got %d, want %d)", what, (int)got, (int)want);
    Check(got == want, line);
}

bool OnAssert(const char* expr, const char* file, int line, const char*, const char* msg, va_list)
{
    ++gAsserts;
    printf("[test] assert %s at %s:%d %s\n", expr ? expr : "", file ? file : "", line, msg ? msg : "");
    return false;
}

// realmemcard's allocations (every block through _aligned_malloc, so Free needs no size).
class AlignedAllocator : public EA::Allocator::ICoreAllocator
{
public:
    void* Alloc(unsigned int size, const char*, unsigned int) { return _aligned_malloc(size ? size : 1, 8); }
    void* Alloc(unsigned int size, const char*, unsigned int, unsigned int align, unsigned int)
    {
        return _aligned_malloc(size ? size : 1, align > 8 ? align : 8);
    }
    void Free(void* block, unsigned int) { _aligned_free(block); }
};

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
                DeleteFileW(p.c_str());
        } while (FindNextFileW(f, &fd));
        FindClose(f);
    }
    RemoveDirectoryW(dir.c_str());
}

bool WriteHostFile(const std::wstring& p, const void* data, size_t size)
{
    HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    DWORD w = 0;
    const bool ok = WriteFile(h, data, (DWORD)size, &w, NULL) && w == size;
    CloseHandle(h);
    return ok;
}

bool WriteHostFile(const std::wstring& p, const std::vector<char>& v)
{
    return WriteHostFile(p, &v[0], v.size());
}

// A package's .info as the layer writes it, created by the profile xuid.
std::string InfoText(const char* name, const char* display, unsigned long long xuid)
{
    char t[512];
    snprintf(t, sizeof(t), "[Save]\r\nDisplayName=%s\r\nFileName=%s\r\nType=SavedGame\r\nFlags=0x00000010\r\nCreator=%016llX\r\n",
             display, name, xuid);
    return t;
}

long long HostFileSize(const std::wstring& p)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a))
        return -1;
    return ((long long)a.nFileSizeHigh << 32) | a.nFileSizeLow;
}

std::vector<char> Pattern(unsigned size, unsigned seed)
{
    std::vector<char> v(size);
    unsigned x = seed;
    for (unsigned i = 0; i < size; ++i)
    {
        x = x * 1103515245u + 12345u;
        v[i] = (char)(x >> 16);
    }
    return v;
}

ICardResult WriteSave(XenonMemcardState& state, const char* name, const wchar_t* display, const std::vector<char>& data,
                      const std::wstring& committedPath, long long* committedSizeBeforeClose)
{
    FileInfo fi;
    memset(&fi, 0, sizeof(fi));
    ICardResult cr = XenonUtil::OpenFile(state, Str(name), WStr(display), FOM_CREATE, TITLE_DEFAULT, fi);
    if (cr != CR_SUCCESS)
        return cr;
    unsigned written = 0;
    cr = XenonUtil::WriteFile(fi.fhandle, (void*)&data[0], (unsigned)data.size(), &written);
    if (committedSizeBeforeClose)
        *committedSizeBeforeClose = HostFileSize(committedPath);
    char icon[16] = {(char)0x89, 'P', 'N', 'G'};
    const ICardResult close = XenonUtil::CloseFile(state, fi, DataBuffer(sizeof(icon), icon));
    return cr != CR_SUCCESS ? cr : close;
}

} // namespace

int main(int argc, char** argv)
{
    const bool keep = argc > 1 && !strcmp(argv[1], "--keep");
    SetEnvironmentVariableA("SK8_GAMERTAG", "GamerB");     // before the profile is first read
    EA::Assert::SetFailureCallback(OnAssert);
    static AlignedAllocator allocator;
    RealmcCore::GetMemAllocator(&allocator);

    // scratch directories
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    wchar_t root[MAX_PATH];
    swprintf(root, MAX_PATH, L"%ssk8pc_saves_test_%lu", tmp, GetCurrentProcessId());
    const std::wstring wroot(root), wsaves = wroot + L"\\saves";
    CreateDirectoryW(root, NULL);
    CreateDirectoryW((wroot + L"\\data").c_str(), NULL);
    char uroot[MAX_PATH * 3], udata[MAX_PATH * 3], ucache[MAX_PATH * 3], usaves[MAX_PATH * 3], ulog[MAX_PATH * 3];
    WideCharToMultiByte(CP_UTF8, 0, root, -1, uroot, sizeof(uroot), NULL, NULL);
    snprintf(udata, sizeof(udata), "%s\\data", uroot);
    snprintf(ucache, sizeof(ucache), "%s\\cache", uroot);
    snprintf(usaves, sizeof(usaves), "%s\\saves", uroot);
    snprintf(ulog, sizeof(ulog), "%s\\saves_test.log", uroot);

    sk8pc::LogOpen(ulog, false);
    sk8pc::PathsInit(udata, ucache);
    Check(sk8pc::SavesInit(usaves), "SavesInit creates the saves directory");
    sk8pc::FsGuardDirs gd;
    gd.dataRoot = udata;
    gd.cacheDir = ucache;
    gd.logFile = ulog;
    gd.dumpDir = uroot;         // writable, so the scratch root itself can be removed at the end
    gd.exeDir = uroot;
    gd.savesDir = sk8pc::GetSavesDir();
    sk8pc::FsGuardInstall(gd);      // routes the game's CreateFileA("rmcsave:\...") into the package

    XUID xuid = 0;
    XUserGetXUID(0, &xuid);
    wchar_t xuidName[24];
    swprintf(xuidName, 24, L"%016llX", (unsigned long long)xuid);
    char gamer[32] = {0};
    XUserGetName(0, gamer, sizeof(gamer));
    wchar_t gamerW[32];
    MultiByteToWideChar(CP_UTF8, 0, gamer, -1, gamerW, 32);
    Check(xuid == 0xE000000000000001ull, "the local player's XUID is the fixed one, whatever the gamertag");
    Check(!strcmp(gamer, "GamerB"), "the gamertag (SK8_GAMERTAG) is the display name");
    // XUIDs builds before 2026-11-21 derived from gamertags: "PlayerA" (a real save) and another
    const unsigned long long kPlayerAXuid = 0xE0000000A1B2C3D4ull, kGamerAXuid = 0xE00000001234567Full;
    const std::wstring profileDir = wsaves;     // one folder: no per-gamertag level
    const std::wstring pkg = profileDir + L"\\SKATE-Profile";     // + .sav / .info / .png
    const std::wstring committed = pkg + L".sav";

    XenonMemcardState state;
    XenonUtil::InitState(state, 0);
    XenonMemcardState::signedUserInd = 0;
    CheckCr(XenonUtil::CheckState(state), CR_SUCCESS, "user 0 is signed in");

    // ---- device ---------------------------------------------------------------------------
    CheckCr(XenonUtil::DeviceSelectorShow(state, 0, TITLE_DEFAULT), CR_SUCCESS, "device selector picks the hard drive");
    Check(state.activeCardData.deviceData.DeviceID == 1 && state.activeCardData.deviceData.DeviceType == XCONTENTDEVICETYPE_HDD,
          "active card is device 1 (HDD)");
    Check(state.activeCardData.deviceData.ulDeviceFreeBytes > 0 && state.activeCardData.deviceData.ulDeviceFreeBytes < 0x100000000ull &&
          state.activeCardData.deviceData.ulDeviceBytes >= state.activeCardData.deviceData.ulDeviceFreeBytes,
          "device sizes are below 4 GB and consistent");
    Check(!wcscmp(state.activeCardData.deviceData.wszFriendlyName, L"Hard Drive"), "device name");
    CheckCr(XenonUtil::CardExists(state.activeCardData), CR_SUCCESS, "CardExists");
    CheckCr(XenonUtil::CheckCardChanged(state), CR_SUCCESS, "no device change notification");

    // ---- first boot -----------------------------------------------------------------------
    FileInfo fi;
    memset(&fi, 0, sizeof(fi));
    CheckCr(XenonUtil::FindFirstEntry(state, TITLE_DEFAULT, fi), CR_NOENTRY, "first boot: no save package");
    unsigned size = 1234;
    CheckCr(XenonUtil::GetEntrySize(state, TITLE_DEFAULT, Str("SKATE-Profile"), &size, fi), CR_NOENTRY, "first boot: GetEntrySize finds nothing");
    Check(size == 0, "first boot: size 0");
    CheckCr(XenonUtil::OpenFile(state, Str("SKATE-Profile"), WStr(L"x"), FOM_READ, TITLE_DEFAULT, fi), CR_NOFILE, "first boot: opening the missing save is CR_NOFILE");
    Check(XenonUtil::CardResultToCardStatus(CR_NOFILE, state) == STATUS_ENTRY_NOT_FOUND, "CR_NOFILE -> STATUS_ENTRY_NOT_FOUND");

    // ---- create + write ------------------------------------------------------------------
    const std::vector<char> save1 = Pattern(10000, 1);
    long long before = 0;
    CheckCr(WriteSave(state, "SKATE-Profile", L"Skate Profile", save1, committed, &before), CR_SUCCESS, "create, write, close");
    Check(before == -1, "the new save is not visible before XContentClose (staged)");
    Check(HostFileSize(committed) == 10000, "committed file has the written size");
    Check(HostFileSize(pkg + L".png") == 16, "thumbnail stored");
    Check(HostFileSize(pkg + L".info") > 0, "package information stored");
    Check(GetFileAttributesW((profileDir + L"\\.staging").c_str()) == INVALID_FILE_ATTRIBUTES, "staging removed after the commit");
    Check(state.openContentCount == 0, "open content count back to 0");

    // ---- enumerate + size ------------------------------------------------------------------
    memset(&fi, 0, sizeof(fi));
    CheckCr(XenonUtil::FindFirstEntry(state, TITLE_DEFAULT, fi), CR_FOUNDENTRY, "enumeration finds the package");
    Check(!strcmp(fi.xContentData.szFileName, "SKATE-Profile") && !wcscmp(fi.xContentData.szDisplayName, L"Skate Profile") &&
          fi.xContentData.DeviceID == 1 && fi.xContentData.dwContentType == XCONTENTTYPE_SAVEDGAME,
          "enumerated content data (file name, display name, device, type)");
    CheckCr(XenonUtil::FindNextEntry(fi), CR_NOENTRY, "enumeration ends");
    Check(fi.fhandle == INVALID_HANDLE_VALUE, "enumeration handle closed");
    CheckCr(XenonUtil::GetEntrySize(state, TITLE_DEFAULT, Str("SKATE-Profile"), &size, fi), CR_FOUNDENTRY, "GetEntrySize finds the save");
    Check(size == 10000, "GetEntrySize reports 10000 bytes");
    Check(XenonUtil::UserSizeToFileSize(state.activeCardData, 10000) == (3 * 4 + 56) * 1024, "UserSizeToFileSize (3 clusters + 56 KB)");

    // ---- read back -------------------------------------------------------------------------
    memset(&fi, 0, sizeof(fi));
    CheckCr(XenonUtil::OpenFile(state, Str("SKATE-Profile"), WStr(L"Skate Profile"), FOM_READ, TITLE_DEFAULT, fi), CR_SUCCESS, "open for reading");
    std::vector<char> back(10000);
    unsigned got = 0;
    CheckCr(XenonUtil::ReadFile(fi.fhandle, &back[0], 10000, &got), CR_SUCCESS, "read 10000 bytes");
    Check(got == 10000 && back == save1, "read data matches");
    CheckCr(XenonUtil::ReadFile(fi.fhandle, &back[0], 16, &got), CR_ACCESS_BEYOND_EOF, "read past the end");
    CheckCr(XenonUtil::CloseFile(state, fi, DataBuffer(0, NULL)), CR_SUCCESS, "close after reading");

    // ---- overwrite: the old save stays whole until the commit -------------------------------
    const std::vector<char> save2 = Pattern(5000, 2);
    CheckCr(WriteSave(state, "SKATE-Profile", L"Skate Profile 2", save2, committed, &before), CR_SUCCESS, "overwrite");
    Check(before == 10000, "old save untouched while the new one is written");
    Check(HostFileSize(committed) == 5000, "new save committed");
    memset(&fi, 0, sizeof(fi));
    CheckCr(XenonUtil::FindFirstEntry(state, TITLE_DEFAULT, fi), CR_FOUNDENTRY, "enumerate after overwrite");
    Check(!wcscmp(fi.xContentData.szDisplayName, L"Skate Profile 2"), "display name replaced");
    XenonUtil::CloseEnum(fi);

    // ---- read-modify-write (FOM_READ_WRITE): starts from the committed file ------------------
    memset(&fi, 0, sizeof(fi));
    CheckCr(XenonUtil::OpenFile(state, Str("SKATE-Profile"), WStr(L"Skate Profile 2"), FOM_READ_WRITE, TITLE_DEFAULT, fi), CR_SUCCESS, "open read/write");
    CheckCr(XenonUtil::ReadFile(fi.fhandle, &back[0], 5000, &got), CR_SUCCESS, "read/write: reads the committed data");
    Check(memcmp(&back[0], &save2[0], 5000) == 0, "read/write: data matches");
    char tail[100] = {7};
    CheckCr(XenonUtil::WriteFile(fi.fhandle, tail, sizeof(tail), &got), CR_SUCCESS, "read/write: append");
    CheckCr(XenonUtil::CloseFile(state, fi, DataBuffer(0, NULL)), CR_SUCCESS, "read/write: close");
    Check(HostFileSize(committed) == 5100, "read/write: committed 5100 bytes");

    // ---- file search inside the package ------------------------------------------------------
    FileInfoEx fx;
    memset(&fx, 0, sizeof(fx));
    CheckCr(XenonUtil::FindFirstEntry(state, TITLE_DEFAULT, fx), CR_FOUNDENTRY, "enumerate for a file search");
    XenonUtil::CloseEnum(fx);
    fx.fhandle = (void*)1;      // "initialised by the enumeration" (asserted by FindFirstFileA)
    CheckCr(XenonUtil::FindFirstFileA(state, Str("*"), TITLE_DEFAULT, fx), CR_FOUNDENTRY, "FindFirstFileA in the package");
    Check(!strcmp(fx.findData.cFileName, "SKATE-Profile") && fx.isUserCreator, "found the save file; user is the creator");
    CheckCr(XenonUtil::FindNextFileA(state, fx), CR_NOENTRY, "FindNextFileA ends (package unmounted)");
    Check(state.openContentCount == 0, "file search unmounted the package");

    // ---- corrupt content data -------------------------------------------------------------
    {
        HANDLE h = CreateFileW((pkg + L".info").c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        DWORD w;
        WriteFile(h, "garbage!", 8, &w, NULL);
        CloseHandle(h);
    }
    memset(&fi, 0, sizeof(fi));
    const ICardResult corrupt = XenonUtil::OpenFile(state, Str("SKATE-Profile"), WStr(L""), FOM_READ, TITLE_DEFAULT, fi);
    CheckCr(corrupt, CR_CORRUPTFILE, "damaged package opens as corrupt");
    Check(XenonUtil::CardResultToCardStatus(corrupt, state) == STATUS_ENTRY_CORRUPTED, "-> STATUS_ENTRY_CORRUPTED");
    memset(&fi, 0, sizeof(fi));
    CheckCr(XenonUtil::FindFirstEntry(state, TITLE_DEFAULT, fi), CR_FOUNDENTRY, "damaged package is still listed");
    Check(!strcmp(fi.xContentData.szFileName, "SKATE-Profile"), "listed under its file name");
    XenonUtil::CloseEnum(fi);
    CheckCr(XenonUtil::GetEntrySize(state, TITLE_DEFAULT, Str("SKATE-Profile"), &size, fi), CR_CORRUPTFILE, "GetEntrySize of the damaged save");

    // ---- delete ---------------------------------------------------------------------------
    CheckCr(XenonUtil::Delete(state, Str("SKATE-Profile"), WStr(L""), TITLE_DEFAULT), CR_SUCCESS, "delete");
    Check(GetFileAttributesW((pkg + L".info").c_str()) == INVALID_FILE_ATTRIBUTES &&
          GetFileAttributesW((pkg + L".sav").c_str()) == INVALID_FILE_ATTRIBUTES &&
          GetFileAttributesW((pkg + L".png").c_str()) == INVALID_FILE_ATTRIBUTES &&
          GetFileAttributesW((profileDir + L"\\.trash").c_str()) == INVALID_FILE_ATTRIBUTES, "package files gone");
    CheckCr(XenonUtil::Delete(state, Str("SKATE-Profile"), WStr(L""), TITLE_DEFAULT), CR_NOFILE, "second delete: CR_NOFILE");
    memset(&fi, 0, sizeof(fi));
    CheckCr(XenonUtil::FindFirstEntry(state, TITLE_DEFAULT, fi), CR_NOENTRY, "no packages after delete");

    // ---- odd names round-trip --------------------------------------------------------------
    CheckCr(WriteSave(state, "CON.x <1>", L"odd", save2, L"", NULL), CR_SUCCESS, "save under a name Windows reserves");
    memset(&fi, 0, sizeof(fi));
    CheckCr(XenonUtil::FindFirstEntry(state, TITLE_DEFAULT, fi), CR_FOUNDENTRY, "odd name listed");
    Check(!strcmp(fi.xContentData.szFileName, "CON.x <1>"), "odd name round-trips");
    Check(HostFileSize(profileDir + L"\\%43ON.x %3C1%3E.sav") == 5000, "odd name stored escaped");
    XenonUtil::CloseEnum(fi);
    CheckCr(XenonUtil::Delete(state, Str("CON.x <1>"), WStr(L""), TITLE_DEFAULT), CR_SUCCESS, "delete odd name");

    // ---- device full ------------------------------------------------------------------------
    sk8pc::SavesSetFreeBytesLimit(64 * 1024);
    CheckCr(XenonUtil::UpdateDeviceInfo(state), CR_SUCCESS, "device info refresh");
    Check(state.activeCardData.deviceData.ulDeviceFreeBytes == 64 * 1024, "free space reports the limit");
    CheckCr(XenonUtil::DeviceSelectorShow(state, 1024 * 1024, TITLE_DEFAULT), CR_NO_DEVICE, "selector: no device can take 1 MB");
    Check(XenonUtil::CardResultToCardStatus(CR_DISKFULL, state) == STATUS_INSUFFICIENT_SPACE, "CR_DISKFULL -> STATUS_INSUFFICIENT_SPACE");
    sk8pc::SavesSetFreeBytesLimit(0);
    CheckCr(XenonUtil::DeviceSelectorShow(state, 1024 * 1024, TITLE_DEFAULT), CR_SUCCESS, "selector again with space");

    // ---- device removed -----------------------------------------------------------------------
    state.deviceWasSelectedOnce = true;
    sk8pc::SavesSetDeviceRemoved(true);
    CheckCr(XenonUtil::CardExists(state.activeCardData), CR_NOCARD, "removed: CardExists");
    memset(&fi, 0, sizeof(fi));
    CheckCr(XenonUtil::OpenFile(state, Str("SKATE-Profile"), WStr(L"x"), FOM_CREATE, TITLE_DEFAULT, fi), CR_NOCARD, "removed: create -> CR_NOCARD");
    CheckCr(XenonUtil::FindFirstEntry(state, TITLE_DEFAULT, fi), CR_NOCARD, "removed: enumerate -> CR_NOCARD");
    Check(XenonUtil::CardResultToCardStatus(CR_NOCARD, state) == STATUS_CARD_REMOVED, "removed: STATUS_CARD_REMOVED");
    CheckCr(XenonUtil::UpdateDeviceInfo(state), CR_NO_DEVICE, "removed: device info -> CR_NO_DEVICE");
    sk8pc::SavesSetDeviceRemoved(false);

    // ---- profile settings -----------------------------------------------------------------------
    {
        DWORD id = XPROFILE_OPTION_CONTROLLER_VIBRATION;
        unsigned char buf[128];
        XUSER_READ_PROFILE_SETTING_RESULT* r = (XUSER_READ_PROFILE_SETTING_RESULT*)buf;
        DWORD cb = sizeof(buf);
        Check(XUserReadProfileSettings(0, 0, 1, &id, &cb, r, NULL) == ERROR_SUCCESS && r->dwSettingsLen == 1 &&
              r->pSettings->dwSettingId == id && r->pSettings->data.nData == 1 && r->pSettings->source == XSOURCE_DEFAULT,
              "vibration reads its default (on)");
        XUSER_PROFILE_SETTING s;
        memset(&s, 0, sizeof(s));
        s.dwSettingId = id;
        s.data.type = XUSER_DATA_TYPE_INT32;
        s.data.nData = 0;
        Check(XUserWriteProfileSettings(0, 1, &s, NULL) == ERROR_SUCCESS, "vibration written");
        cb = sizeof(buf);
        Check(XUserReadProfileSettings(0, 0, 1, &id, &cb, r, NULL) == ERROR_SUCCESS && r->pSettings->data.nData == 0 &&
              r->pSettings->source == XSOURCE_TITLE, "vibration reads back off");
        Check(HostFileSize(profileDir + L"\\profile.ini") > 0, "profile.ini written");
        s.dwSettingId = XPROFILE_GAMER_DIFFICULTY;
        Check(XUserWriteProfileSettings(0, 1, &s, NULL) == ERROR_ACCESS_DENIED, "read-only setting refused");
        cb = 4;
        Check(XUserReadProfileSettings(0, 0, 1, &id, &cb, r, NULL) == ERROR_INSUFFICIENT_BUFFER && cb > 4, "small buffer: size returned");
        Check(XUserReadProfileSettings(0, 1, 1, &id, &cb, r, NULL) == ERROR_NO_SUCH_USER, "user 1 is not signed in");
    }

    // ---- import of an earlier build's saves (<old>\<XUID>\savedgame\<package>\content.bin + files\) ----
    {
        const std::wstring old = wroot + L"\\old", oldUser = old + L"\\E0000000A1B2C3D4", oldPkg = oldUser + L"\\savedgame\\ALIAS_OLD";
        CreateDirectoryW(old.c_str(), NULL);
        CreateDirectoryW(oldUser.c_str(), NULL);
        CreateDirectoryW((oldUser + L"\\savedgame").c_str(), NULL);
        CreateDirectoryW(oldPkg.c_str(), NULL);
        CreateDirectoryW((oldPkg + L"\\files").c_str(), NULL);
#pragma pack(push, 1)
        struct LegacyMeta
        {
            char magic[4];
            DWORD version, contentType, contentFlags;
            ULONGLONG creator;
            FILETIME created;
            WCHAR displayName[XCONTENT_MAX_DISPLAYNAME_LENGTH];
            CHAR fileName[XCONTENT_MAX_FILENAME_LENGTH];
            DWORD crc;
        } lm;
#pragma pack(pop)
        memset(&lm, 0, sizeof(lm));
        memcpy(lm.magic, "S1CM", 4);
        lm.version = 1;
        lm.contentType = XCONTENTTYPE_SAVEDGAME;
        lm.contentFlags = XCONTENTFLAG_NOPROFILE_TRANSFER;
        lm.creator = kPlayerAXuid;
        wcscpy(lm.displayName, L"OLD - skater");
        strcpy(lm.fileName, "ALIAS_OLD");
        DWORD crc = 0xFFFFFFFFu;
        for (size_t i = 0; i < offsetof(LegacyMeta, crc); ++i)
        {
            crc ^= ((unsigned char*)&lm)[i];
            for (int k = 0; k < 8; ++k)
                crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
        lm.crc = ~crc;
        const std::vector<char> oldSave = Pattern(7000, 3);
        DWORD w;
        HANDLE h = CreateFileW((oldPkg + L"\\content.bin").c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        WriteFile(h, &lm, sizeof(lm), &w, NULL);
        CloseHandle(h);
        h = CreateFileW((oldPkg + L"\\files\\ALIAS_OLD").c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        WriteFile(h, &oldSave[0], (DWORD)oldSave.size(), &w, NULL);
        CloseHandle(h);
        h = CreateFileW((oldUser + L"\\profile.ini").c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        WriteFile(h, "; old\r\n", 7, &w, NULL);
        CloseHandle(h);
        // a second profile folder (another gamertag of an earlier build): the local player's too
        const std::wstring oldA = old + L"\\E00000001234567F", oldPkgA = oldA + L"\\savedgame\\ALIAS_GAMERA";
        CreateDirectoryW(oldA.c_str(), NULL);
        CreateDirectoryW((oldA + L"\\savedgame").c_str(), NULL);
        CreateDirectoryW(oldPkgA.c_str(), NULL);
        CreateDirectoryW((oldPkgA + L"\\files").c_str(), NULL);
        {
            LegacyMeta la = lm;
            la.creator = kGamerAXuid;
            wcscpy(la.displayName, L"GAMERA - skater");
            memset(la.fileName, 0, sizeof(la.fileName));
            strcpy(la.fileName, "ALIAS_GAMERA");
            DWORD c2 = 0xFFFFFFFFu;
            for (size_t i = 0; i < offsetof(LegacyMeta, crc); ++i)
            {
                c2 ^= ((unsigned char*)&la)[i];
                for (int k = 0; k < 8; ++k)
                    c2 = (c2 >> 1) ^ (0xEDB88320u & (0u - (c2 & 1u)));
            }
            la.crc = ~c2;
            WriteHostFile(oldPkgA + L"\\content.bin", &la, sizeof(la));
            WriteHostFile(oldPkgA + L"\\files\\ALIAS_GAMERA", Pattern(1234, 9));
        }

        char uold[MAX_PATH * 3], unew[MAX_PATH * 3];
        WideCharToMultiByte(CP_UTF8, 0, old.c_str(), -1, uold, sizeof(uold), NULL, NULL);
        snprintf(unew, sizeof(unew), "%s\\saves2", uroot);
        SetEnvironmentVariableA("SK8_TEST_OLD_SAVES", uold);
        Check(sk8pc::SavesInit(unew), "SavesInit with an earlier build's saves folder");
        CheckCr(XenonUtil::DeviceSelectorShow(state, 0, TITLE_DEFAULT), CR_SUCCESS, "import: device selected again");
        const std::wstring newPkg = wroot + L"\\saves2\\ALIAS_OLD";
        Check(HostFileSize(newPkg + L".sav") == 7000, "import: ALIAS_OLD.sav copied");
        Check(HostFileSize(newPkg + L".info") > 0, "import: ALIAS_OLD.info written");
        Check(HostFileSize(wroot + L"\\saves2\\profile.ini") == 7, "import: profile.ini copied (into the saves folder itself)");
        Check(GetFileAttributesW((wroot + L"\\saves2\\" + gamerW).c_str()) == INVALID_FILE_ATTRIBUTES, "import: no per-gamertag folder");
        Check(HostFileSize(wroot + L"\\saves2\\.imported") > 0, "import: .imported marker written");
        Check(HostFileSize(wroot + L"\\saves2\\ALIAS_GAMERA.sav") == 1234, "import: the other XUID folder imported too");
        Check(HostFileSize(oldPkg + L"\\files\\ALIAS_OLD") == 7000 && HostFileSize(oldPkg + L"\\content.bin") == sizeof(lm),
              "import: the old folder is left as it was");
        memset(&fi, 0, sizeof(fi));
        CheckCr(XenonUtil::FindFirstEntry(state, TITLE_DEFAULT, fi), CR_FOUNDENTRY, "import: the imported saves are listed");
        Check(!strcmp(fi.xContentData.szFileName, "ALIAS_GAMERA"), "import: ALIAS_GAMERA listed first (name order)");
        CheckCr(XenonUtil::FindNextEntry(fi), CR_FOUNDENTRY, "import: next entry");
        Check(!strcmp(fi.xContentData.szFileName, "ALIAS_OLD") && !wcscmp(fi.xContentData.szDisplayName, L"OLD - skater"),
              "import: file name and display name kept");
        XenonUtil::CloseEnum(fi);
        memset(&fi, 0, sizeof(fi));
        CheckCr(XenonUtil::OpenFile(state, Str("ALIAS_OLD"), WStr(L"OLD - skater"), FOM_READ, TITLE_DEFAULT, fi), CR_SUCCESS,
                "import: opens under gamertag GamerB (made under PlayerA's derived XUID)");
        std::vector<char> data(7000);
        unsigned n = 0;
        CheckCr(XenonUtil::ReadFile(fi.fhandle, &data[0], 7000, &n), CR_SUCCESS, "import: read");
        Check(n == 7000 && data == oldSave, "import: data matches");
        XenonUtil::CloseFile(state, fi, DataBuffer(0, NULL));
        memset(&fi, 0, sizeof(fi));
        CheckCr(XenonUtil::OpenFile(state, Str("ALIAS_GAMERA"), WStr(L"GAMERA - skater"), FOM_READ, TITLE_DEFAULT, fi), CR_SUCCESS,
                "import: a save made under another gamertag opens");
        XenonUtil::CloseFile(state, fi, DataBuffer(0, NULL));
        // once: the .imported marker stops a second import (a deleted save is not brought back)
        DeleteFileW((newPkg + L".sav").c_str());
        DeleteFileW((newPkg + L".info").c_str());
        Check(sk8pc::SavesInit(unew), "SavesInit again");
        Check(HostFileSize(newPkg + L".sav") == -1, "import: only once");
        SetEnvironmentVariableA("SK8_TEST_OLD_SAVES", NULL);
    }

    // ---- per-gamertag folders of 2026-11-21 move up into the saves folder ----------------------
    {
        const std::wstring s3 = wroot + L"\\saves3", mine = s3 + L"\\" + gamerW, other = s3 + L"\\Other";
        CreateDirectoryW(s3.c_str(), NULL);
        CreateDirectoryW(mine.c_str(), NULL);
        CreateDirectoryW(other.c_str(), NULL);
        CreateDirectoryW((mine + L"\\.staging").c_str(), NULL);
        CreateDirectoryW((mine + L"\\.staging\\ALIAS_MINE").c_str(), NULL);
        const std::vector<char> mineSave = Pattern(4194368, 4), otherSave = Pattern(3000, 5), flatB = Pattern(2000, 6);
        const std::string mineInfo = InfoText("ALIAS_MINE", "MINE - skater", kPlayerAXuid);     // like a real save
        const std::string bInfo = InfoText("ALIAS_B", "B - skater", kGamerAXuid);
        const std::string ini = "; profile\r\n";
        WriteHostFile(mine + L"\\ALIAS_MINE.sav", mineSave);
        WriteHostFile(mine + L"\\ALIAS_MINE.info", mineInfo.data(), mineInfo.size());
        WriteHostFile(mine + L"\\ALIAS_MINE.png", "png", 3);
        WriteHostFile(mine + L"\\.staging\\ALIAS_MINE\\ALIAS_MINE.sav", "half", 4);
        WriteHostFile(mine + L"\\profile.ini", ini.data(), ini.size());
        WriteHostFile(mine + L"\\ALIAS_MINE.info.tmp", "x", 1);
        // a skater of the same name already in the flat folder (different bytes): both kept
        WriteHostFile(other + L"\\ALIAS_B.sav", otherSave);
        WriteHostFile(other + L"\\ALIAS_B.info", bInfo.data(), bInfo.size());
        WriteHostFile(s3 + L"\\ALIAS_B.sav", flatB);
        WriteHostFile(s3 + L"\\ALIAS_B.info", bInfo.data(), bInfo.size());
        WriteHostFile(other + L"\\profile.ini", ini.data(), ini.size());     // identical to the one moved first

        char u3[MAX_PATH * 3], uold[MAX_PATH * 3];
        WideCharToMultiByte(CP_UTF8, 0, s3.c_str(), -1, u3, sizeof(u3), NULL, NULL);
        snprintf(uold, sizeof(uold), "%s\\old", uroot);
        SetEnvironmentVariableA("SK8_TEST_OLD_SAVES", uold);     // must not import: the layout had folders
        Check(sk8pc::SavesInit(u3), "SavesInit over the per-gamertag layout");
        Check(HostFileSize(s3 + L"\\ALIAS_MINE.sav") == 4194368 && HostFileSize(s3 + L"\\ALIAS_MINE.info") == (long long)mineInfo.size() &&
              HostFileSize(s3 + L"\\ALIAS_MINE.png") == 3, "move up: ALIAS_MINE .sav/.info/.png in the saves folder");
        Check(HostFileSize(s3 + L"\\profile.ini") == (long long)ini.size(), "move up: profile.ini in the saves folder");
        Check(GetFileAttributesW(mine.c_str()) == INVALID_FILE_ATTRIBUTES, "move up: the emptied gamertag folder is removed");
        Check(HostFileSize(s3 + L"\\ALIAS_B.sav") == 2000, "collision: the save already in the saves folder is not replaced");
        Check(HostFileSize(other + L"\\ALIAS_B.sav") == 3000 && HostFileSize(other + L"\\ALIAS_B.info") == (long long)bInfo.size(),
              "collision: the other one stays in its folder (both kept)");
        Check(HostFileSize(other + L"\\profile.ini") == -1, "identical profile.ini already there: the duplicate is removed");
        Check(HostFileSize(s3 + L"\\ALIAS_OLD.sav") == -1, "no import of earlier builds over the per-gamertag layout");
        Check(HostFileSize(s3 + L"\\.imported") > 0, "marker written (the layout had imported already)");
        CheckCr(XenonUtil::DeviceSelectorShow(state, 0, TITLE_DEFAULT), CR_SUCCESS, "move up: device selected");
        memset(&fi, 0, sizeof(fi));
        CheckCr(XenonUtil::OpenFile(state, Str("ALIAS_MINE"), WStr(L"MINE - skater"), FOM_READ, TITLE_DEFAULT, fi), CR_SUCCESS,
                "move up: the moved save opens");
        std::vector<char> data(4194368);
        unsigned n = 0;
        CheckCr(XenonUtil::ReadFile(fi.fhandle, &data[0], (unsigned)data.size(), &n), CR_SUCCESS, "move up: read");
        Check(n == data.size() && data == mineSave, "move up: data matches");
        XenonUtil::CloseFile(state, fi, DataBuffer(0, NULL));
        // a new skater is saved flat
        const std::vector<char> fresh = Pattern(6000, 7);
        CheckCr(WriteSave(state, "ALIAS_NEW", L"NEW - skater", fresh, L"", NULL), CR_SUCCESS, "new skater saved");
        Check(HostFileSize(s3 + L"\\ALIAS_NEW.sav") == 6000 && HostFileSize(s3 + L"\\ALIAS_NEW.info") > 0, "new skater: files in the saves folder");
        {
            std::vector<char> info(512, 0);
            HANDLE h = CreateFileW((s3 + L"\\ALIAS_NEW.info").c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
            DWORD r = 0;
            ReadFile(h, &info[0], 511, &r, NULL);
            CloseHandle(h);
            Check(strstr(&info[0], "Creator=E000000000000001") != NULL, "new skater: stamped with the fixed local XUID");
        }
        // the moved save of a derived XUID: a search reports the player as its creator; saving it
        // again (CREATE_ALWAYS, as the game does) re-stamps its .info, the old data is replaced
        memset(&fx, 0, sizeof(fx));
        CheckCr(XenonUtil::FindFirstEntry(state, TITLE_DEFAULT, fx), CR_FOUNDENTRY, "derived XUID: enumerate");
        XenonUtil::CloseEnum(fx);
        Check(!strcmp(fx.xContentData.szFileName, "ALIAS_B"), "derived XUID: ALIAS_B first");
        fx.fhandle = (void*)1;
        CheckCr(XenonUtil::FindFirstFileA(state, Str("*"), TITLE_DEFAULT, fx), CR_FOUNDENTRY, "derived XUID: file search");
        Check(fx.isUserCreator, "derived XUID: the player is the creator (gamertag GamerB, made under another)");
        XenonUtil::FindNextFileA(state, fx);
        const std::vector<char> resave = Pattern(4194368, 8);
        CheckCr(WriteSave(state, "ALIAS_MINE", L"MINE - skater", resave, L"", NULL), CR_SUCCESS, "derived XUID: saves again");
        {
            std::vector<char> info(512, 0);
            HANDLE h = CreateFileW((s3 + L"\\ALIAS_MINE.info").c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
            DWORD r = 0;
            ReadFile(h, &info[0], 511, &r, NULL);
            CloseHandle(h);
            Check(strstr(&info[0], "Creator=E000000000000001") != NULL, "derived XUID: .info re-stamped by the save");
        }
        // a second start: the collision is reported again, nothing else changes
        Check(sk8pc::SavesInit(u3), "SavesInit again");
        Check(HostFileSize(s3 + L"\\ALIAS_B.sav") == 2000 && HostFileSize(other + L"\\ALIAS_B.sav") == 3000, "second start: both still kept");
        int listed = 0;
        memset(&fi, 0, sizeof(fi));
        for (ICardResult r = XenonUtil::FindFirstEntry(state, TITLE_DEFAULT, fi); r == CR_FOUNDENTRY; r = XenonUtil::FindNextEntry(fi))
            ++listed;
        Check(listed == 3, "second start: ALIAS_B, ALIAS_MINE, ALIAS_NEW listed");
        SetEnvironmentVariableA("SK8_TEST_OLD_SAVES", NULL);
    }

    // ---- no device at all -------------------------------------------------------------------------
    sk8pc::SavesInit("");
    CheckCr(XenonUtil::CardExists(state.activeCardData), CR_NOCARD, "no device: CardExists");
    CheckCr(XenonUtil::DeviceSelectorShow(state, 0, TITLE_DEFAULT), CR_NO_DEVICE, "no device: selector -> CR_NO_DEVICE");
    Check(state.activeCardData == CardData::Empty(), "no device: no active card");
    memset(&fi, 0, sizeof(fi));
    CheckCr(XenonUtil::OpenFile(state, Str("SKATE-Profile"), WStr(L"x"), FOM_CREATE, TITLE_DEFAULT, fi), CR_NOCARD, "no device: create -> CR_NOCARD");

    XenonUtil::CloseState(state);
    Check(gAsserts == 0, "no realmemcard assertion fired");

    printf("[test] %s (%d failures)\n", gFailures ? "FAILED" : "all checks passed", gFailures);
    sk8pc::LogClose();
    if (!keep)
        DeleteTree(wroot);
    else
        printf("[test] kept %s\n", uroot);
    return gFailures ? 1 : 0;
}
