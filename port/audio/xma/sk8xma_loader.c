/* Run-time binding of sk8xma (sk8xma_loader.h). Not part of the LGPL library: this is the game side. */
#include "sk8xma_loader.h"

#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
  #define WIN32_LEAN_AND_MEAN
  #include <windows.h>
  typedef HMODULE LibHandle;
  #define SK8XMA_LIBNAME "sk8xma.dll"
#else
  #include <dlfcn.h>
  #include <pthread.h>
  typedef void *LibHandle;
  #if defined(__APPLE__)
    #define SK8XMA_LIBNAME "libsk8xma.dylib"
  #else
    #define SK8XMA_LIBNAME "libsk8xma.so"
  #endif
#endif

static Sk8XmaApi s_api;
static const Sk8XmaApi *s_result;
static char s_error[256];

#if defined(_WIN32)
static LibHandle open_lib(void)
{
    /* next to the executable first: the user replaces the file there */
    wchar_t path[MAX_PATH + 32];
    DWORD n = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (n > 0 && n < MAX_PATH)
    {
        wchar_t *slash = wcsrchr(path, L'\\');
        if (slash)
        {
            HMODULE h;
            wcscpy(slash + 1, L"" SK8XMA_LIBNAME);
            h = LoadLibraryExW(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
            if (h)
                return h;
        }
    }
    return LoadLibraryA(SK8XMA_LIBNAME);
}
static void *sym(LibHandle h, const char *name) { return (void *)GetProcAddress(h, name); }
#else
static LibHandle open_lib(void)
{
    LibHandle h = dlopen(SK8XMA_LIBNAME, RTLD_NOW | RTLD_LOCAL);
    if (!h)
        snprintf(s_error, sizeof(s_error), "%s", dlerror());
    return h;
}
static void *sym(LibHandle h, const char *name) { return dlsym(h, name); }
#endif

static void load_once(void)
{
    LibHandle h = open_lib();
    if (!h)
    {
        if (!s_error[0])
            snprintf(s_error, sizeof(s_error), "%s not found", SK8XMA_LIBNAME);
        return;
    }
#define BIND(field, name)                                                        \
    *(void **)&s_api.field = sym(h, name);                                       \
    if (!s_api.field)                                                            \
    {                                                                            \
        snprintf(s_error, sizeof(s_error), "%s: no entry point %s", SK8XMA_LIBNAME, name); \
        return;                                                                  \
    }
    BIND(api_version, "sk8xma_api_version");
    BIND(open, "sk8xma_open");
    BIND(feed, "sk8xma_feed");
    BIND(drain, "sk8xma_drain");
    BIND(reset, "sk8xma_reset");
    BIND(close, "sk8xma_close");
    BIND(errors, "sk8xma_errors");
    BIND(stats, "sk8xma_stats");
    BIND(ffmpeg_version, "sk8xma_ffmpeg_version");
#undef BIND
    if (s_api.api_version() != SK8XMA_API_VERSION)
    {
        snprintf(s_error, sizeof(s_error), "%s: API version %d, need %d", SK8XMA_LIBNAME, s_api.api_version(),
                 SK8XMA_API_VERSION);
        return;
    }
    s_result = &s_api;
}

#if defined(_WIN32)
static INIT_ONCE s_once = INIT_ONCE_STATIC_INIT;
static BOOL CALLBACK once_cb(PINIT_ONCE o, PVOID p, PVOID *c) { (void)o; (void)p; (void)c; load_once(); return TRUE; }
const Sk8XmaApi *sk8xma_api(void)
{
    InitOnceExecuteOnce(&s_once, once_cb, NULL, NULL);
    return s_result;
}
#else
static pthread_once_t s_once = PTHREAD_ONCE_INIT;
const Sk8XmaApi *sk8xma_api(void)
{
    pthread_once(&s_once, load_once);
    return s_result;
}
#endif

const char *sk8xma_load_error(void)
{
    return s_result ? "" : s_error;
}
