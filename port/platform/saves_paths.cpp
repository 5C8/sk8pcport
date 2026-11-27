// saves_paths.cpp - where the saves directory is on the host (sk8pc/saves.h): the PC place for a
// game's saves, as Spore / SimCity use it, and the folder earlier PC builds used.
//
//   Windows   <Documents>\My Games\Skate\Saves      Documents = the known folder (follows a
//                                                   redirected or OneDrive-backed Documents)
//   POSIX     $XDG_DATA_HOME/Skate/Saves, else ~/.local/share/Skate/Saves
//
// Earlier builds (to 2026-11-20) kept XContent-style packages in %APPDATA%\Skate1PC\saves
// (POSIX: $XDG_DATA_HOME or ~/.local/share, then Skate1PC/saves); SavesInit imports them once.
//
// TEST ONLY: SK8_TEST_DOCUMENTS=<dir> stands in for the Documents folder, SK8_TEST_OLD_SAVES=<dir>
// for the earlier saves folder (tests must never read or write the user's real ones).
#include "sk8pc/saves.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#include <shlobj.h>
#if defined(_MSC_VER) || defined(__clang__)
    #pragma comment(lib, "shell32.lib")     // SHGetKnownFolderPath
    #pragma comment(lib, "ole32.lib")       // CoTaskMemFree
#endif
#endif

namespace sk8pc {

namespace {

#if defined(_WIN32)
// An environment variable as UTF-8; false when unset or too long.
bool EnvUtf8(const wchar_t* name, char* out, size_t n)
{
    wchar_t wide[1024];
    const DWORD len = GetEnvironmentVariableW(name, wide, 1024);
    return len > 0 && len < 1024 && WideCharToMultiByte(CP_UTF8, 0, wide, -1, out, (int)n, NULL, NULL) > 0;
}
#endif

} // namespace

bool SavesDefaultDir(char* out, size_t n)
{
    out[0] = 0;
#if defined(_WIN32)
    char docs[1024];
    if (!EnvUtf8(L"SK8_TEST_DOCUMENTS", docs, sizeof(docs)))
    {
        PWSTR path = NULL;
        const bool ok = SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_DEFAULT, NULL, &path)) && path &&
                        WideCharToMultiByte(CP_UTF8, 0, path, -1, docs, sizeof(docs), NULL, NULL) > 0;
        CoTaskMemFree(path);
        if (!ok)
            return false;
    }
    const int w = snprintf(out, n, "%s\\My Games\\Skate\\Saves", docs);
#else
    const char* xdg = getenv("XDG_DATA_HOME");
    const char* home = getenv("HOME");
    int w = -1;
    if (xdg && xdg[0])
        w = snprintf(out, n, "%s/Skate/Saves", xdg);
    else if (home && home[0])
        w = snprintf(out, n, "%s/.local/share/Skate/Saves", home);
#endif
    if (w <= 0 || (size_t)w >= n)
    {
        out[0] = 0;
        return false;
    }
    return true;
}

bool SavesLegacyDir(char* out, size_t n)
{
    out[0] = 0;
    int w = -1;
#if defined(_WIN32)
    char base[1024];
    if (EnvUtf8(L"SK8_TEST_OLD_SAVES", base, sizeof(base)))
        w = snprintf(out, n, "%s", base);
    else if (EnvUtf8(L"APPDATA", base, sizeof(base)))
        w = snprintf(out, n, "%s\\Skate1PC\\saves", base);
#else
    const char* test = getenv("SK8_TEST_OLD_SAVES");
    const char* xdg = getenv("XDG_DATA_HOME");
    const char* home = getenv("HOME");
    if (test && test[0])
        w = snprintf(out, n, "%s", test);
    else if (xdg && xdg[0])
        w = snprintf(out, n, "%s/Skate1PC/saves", xdg);
    else if (home && home[0])
        w = snprintf(out, n, "%s/.local/share/Skate1PC/saves", home);
#endif
    if (w <= 0 || (size_t)w >= n)
    {
        out[0] = 0;
        return false;
    }
    return true;
}

bool SavesLegacyDirOverridden()
{
#if defined(_WIN32)
    char test[1024];
    return EnvUtf8(L"SK8_TEST_OLD_SAVES", test, sizeof(test));
#else
    const char* test = getenv("SK8_TEST_OLD_SAVES");
    return test && test[0];
#endif
}

} // namespace sk8pc
