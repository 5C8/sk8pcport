// misc.cpp - user name, language, rand_s and the wide-path variants of a few file functions on POSIX
// (port/compat/win32, docs/linux_port.md).
#include "handles.h"

#include <pwd.h>
#include <unistd.h>

using namespace sk8w;

extern "C" {

// ---- user / locale (the login name; the language of LC_ALL / LC_MESSAGES / LANG) ----------------------------
BOOL WINAPI GetUserNameA(LPSTR buf, LPDWORD size)
{
    const char* n = getenv("USER");
    if (!n || !*n)
    {
        struct passwd* pw = getpwuid(getuid());
        n = pw ? pw->pw_name : "player";
    }
    DWORD len = (DWORD)strlen(n);
    if (!buf || *size < len + 1)
    {
        *size = len + 1;
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return FALSE;
    }
    memcpy(buf, n, len + 1);
    *size = len + 1;
    return TRUE;
}

static LANGID LangFromEnv()
{
    const char* v = getenv("LC_ALL");
    if (!v || !*v)
        v = getenv("LC_MESSAGES");
    if (!v || !*v)
        v = getenv("LANG");
    if (!v || !*v || !strcmp(v, "C") || !strcmp(v, "POSIX"))
        return MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US);
    struct Map
    {
        const char* code;
        WORD lang, sub;
    };
    static const Map kMap[] = {
        {"en_GB", LANG_ENGLISH, SUBLANG_ENGLISH_UK}, {"en_AU", LANG_ENGLISH, SUBLANG_ENGLISH_AUS},
        {"en_CA", LANG_ENGLISH, SUBLANG_ENGLISH_CAN}, {"en", LANG_ENGLISH, SUBLANG_ENGLISH_US},
        {"fr", LANG_FRENCH, 1}, {"de", LANG_GERMAN, 1}, {"es", LANG_SPANISH, 1}, {"it", LANG_ITALIAN, 1},
        {"ja", LANG_JAPANESE, 1}, {"ko", LANG_KOREAN, 1}, {"pt_BR", LANG_PORTUGUESE, SUBLANG_PORTUGUESE_BRAZILIAN},
        {"pt", LANG_PORTUGUESE, SUBLANG_PORTUGUESE}, {"pl", LANG_POLISH, 1}, {"ru", LANG_RUSSIAN, 1},
        {"zh_TW", LANG_CHINESE, SUBLANG_CHINESE_TRADITIONAL}, {"zh_HK", LANG_CHINESE, SUBLANG_CHINESE_TRADITIONAL},
        {"zh", LANG_CHINESE, SUBLANG_CHINESE_SIMPLIFIED}, {"nl", LANG_DUTCH, 1}, {"sv", LANG_SWEDISH, 1},
        {"nb", LANG_NORWEGIAN, 1}, {"no", LANG_NORWEGIAN, 1}, {"da", LANG_DANISH, 1}, {"fi", LANG_FINNISH, 1},
    };
    for (const Map& m : kMap)
        if (!strncmp(v, m.code, strlen(m.code)))
            return MAKELANGID(m.lang, m.sub);
    return MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US);
}
LANGID WINAPI GetUserDefaultUILanguage(void)
{
    return LangFromEnv();
}
LANGID WINAPI GetUserDefaultLangID(void)
{
    return LangFromEnv();
}
LANGID WINAPI GetSystemDefaultLangID(void)
{
    return LangFromEnv();
}

errno_t rand_s(unsigned int* value)
{
    if (!value)
        return EINVAL;
    FILE* f = fopen("/dev/urandom", "rb");
    bool ok = f && fread(value, sizeof(*value), 1, f) == 1;
    if (f)
        fclose(f);
    if (!ok)
        *value = (unsigned)rand() ^ ((unsigned)rand() << 16);
    return 0;
}

// ---- wide-path file functions ----------------------------------------------------------------------------
BOOL WINAPI CopyFileW(LPCWSTR a, LPCWSTR b, BOOL failIfExists)
{
    return CopyFileA(WideToUtf8(a).c_str(), WideToUtf8(b).c_str(), failIfExists);
}
BOOL WINAPI SetFileAttributesW(LPCWSTR name, DWORD attrs)
{
    return SetFileAttributesA(WideToUtf8(name).c_str(), attrs);
}
DWORD WINAPI GetFullPathNameW(LPCWSTR name, DWORD n, LPWSTR buf, LPWSTR* filePart)
{
    char tmp[4096];
    DWORD r = GetFullPathNameA(WideToUtf8(name).c_str(), sizeof(tmp), tmp, nullptr);
    if (!r || r >= sizeof(tmp))
        return 0;
    U16String w = Utf8ToWide(tmp);
    if (w.size() + 1 > n)
        return (DWORD)w.size() + 1;
    memcpy(buf, w.c_str(), (w.size() + 1) * sizeof(wchar_t));
    if (filePart)
    {
        LPWSTR last = buf;
        for (LPWSTR p = buf; *p; ++p)
            if (*p == L'/')
                last = p + 1;
        *filePart = last;
    }
    return (DWORD)w.size();
}
BOOL WINAPI GetDiskFreeSpaceExW(LPCWSTR dir, PULARGE_INTEGER a, PULARGE_INTEGER t, PULARGE_INTEGER f)
{
    return GetDiskFreeSpaceExA(dir ? WideToUtf8(dir).c_str() : nullptr, a, t, f);
}
BOOL WINAPI GetHandleInformation(HANDLE h, LPDWORD flags)
{
    if (h == NULL || h == INVALID_HANDLE_VALUE)
    {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    if (flags)
        *flags = 0;
    return TRUE;
}

}  // extern "C"

// ---- the executable's path ----------------------------------------------------------------------------------
// /proc/self/exe, except when the program was started through the dynamic loader by hand
// ("ld-linux.so.2 [--library-path ...] ./sk8 ..."): then the program is the first argument after the loader's options.
extern "C" size_t sk8w_exe_path(char* out, size_t size)
{
    char exe[4096];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    if (n <= 0)
        return 0;
    exe[n] = 0;
    const char* base = strrchr(exe, '/');
    base = base ? base + 1 : exe;
    if (!strncmp(base, "ld-linux", 8) || !strncmp(base, "ld-", 3))
    {
        FILE* f = fopen("/proc/self/cmdline", "rb");
        if (f)
        {
            char args[8192];
            size_t len = fread(args, 1, sizeof(args) - 1, f);
            fclose(f);
            args[len] = 0;
            const char* a = args + strlen(args) + 1;   // skip the loader
            while (a < args + len && a[0] == '-' && a[1] == '-')
            {
                const bool takesValue = strcmp(a, "--list") && strcmp(a, "--verify");
                a += strlen(a) + 1;
                if (takesValue && a < args + len)
                    a += strlen(a) + 1;
            }
            char real[4096];
            if (a < args + len && realpath(a, real))
            {
                strncpy(exe, real, sizeof(exe) - 1);
                exe[sizeof(exe) - 1] = 0;
            }
        }
    }
    size_t l = strlen(exe);
    if (l + 1 > size)
        return 0;
    memcpy(out, exe, l + 1);
    return l;
}

extern "C" DWORD WINAPI GetTempPathW(DWORD n, LPWSTR buf)
{
    char tmp[4096];
    DWORD r = GetTempPathA(sizeof(tmp), tmp);
    if (!r || r >= sizeof(tmp))
        return 0;
    U16String w = Utf8ToWide(tmp);
    if (w.size() + 1 > n)
        return (DWORD)w.size() + 1;
    memcpy(buf, w.c_str(), (w.size() + 1) * sizeof(wchar_t));
    return (DWORD)w.size();
}
