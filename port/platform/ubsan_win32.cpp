// ubsan_win32.cpp - a recovering minimal UBSan runtime for the UB-audit build (docs/ub_audit.md).
//
// LLVM ships no i386 UBSan runtime for Windows.  With
//   -fsanitize=<checks> -fsanitize-minimal-runtime -fsanitize-recover=<checks> -DSK8_UBSAN
// clang calls the argument-less __ubsan_handle_<check>_minimal() at every failed check; this file
// defines them: each distinct (check, call site) is logged once ("[ubsan] <check> at <module>+<rva>"),
// and all sites with hit counts are written again at exit (and every 30 s) to <log>.ubsan.txt
// for symbolizing with llvm-symbolizer against sk8pc.pdb.  Not compiled without SK8_UBSAN.
#if defined(SK8_UBSAN) && defined(_WIN32)

#include "sk8pc/log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <intrin.h>

namespace {

enum { kMaxSites = 8192 };

struct Site
{
    const char* check;
    void* at;
    volatile LONG hits;
};

Site gSites[kMaxSites];
volatile LONG gSiteCount = 0;
SRWLOCK gLock = SRWLOCK_INIT;
volatile LONG gDumperStarted = 0;

__attribute__((no_sanitize("undefined"))) void DescribeRva(void* at, char* out, size_t outSize)
{
    HMODULE mod = NULL;
    char name[MAX_PATH] = "?";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)at, &mod) && mod)
    {
        char path[MAX_PATH];
        if (GetModuleFileNameA(mod, path, MAX_PATH))
        {
            const char* base = strrchr(path, '\\');
            strncpy(name, base ? base + 1 : path, sizeof(name) - 1);
            name[sizeof(name) - 1] = 0;
        }
    }
    _snprintf(out, outSize, "%s+0x%lx", name, (unsigned long)((uintptr_t)at - (uintptr_t)mod));
    out[outSize - 1] = 0;
}

__attribute__((no_sanitize("undefined"))) void Dump()
{
    const char* log = sk8pc::LogPath();
    char path[MAX_PATH + 16];
    _snprintf(path, sizeof(path), "%s.ubsan.txt", (log && *log) ? log : "sk8pc_ubsan");
    path[sizeof(path) - 1] = 0;
    FILE* f = fopen(path, "w");
    if (!f)
        return;
    AcquireSRWLockShared(&gLock);
    const LONG n = gSiteCount;
    for (LONG i = 0; i < n; ++i)
    {
        char where[MAX_PATH + 32];
        DescribeRva(gSites[i].at, where, sizeof(where));
        fprintf(f, "%s\t%s\t%ld\n", gSites[i].check, where, gSites[i].hits);
    }
    ReleaseSRWLockShared(&gLock);
    fclose(f);
}

DWORD WINAPI Dumper(void*)
{
    for (;;)
    {
        Sleep(30000);
        Dump();
    }
}

__attribute__((no_sanitize("undefined"))) void Report(const char* check, void* at)
{
    if (InterlockedCompareExchange(&gDumperStarted, 1, 0) == 0)
    {
        atexit(Dump);
        HANDLE t = CreateThread(NULL, 0, Dumper, NULL, 0, NULL);
        if (t)
            CloseHandle(t);
    }
    // Known site: count it.
    AcquireSRWLockShared(&gLock);
    LONG n = gSiteCount;
    for (LONG i = 0; i < n; ++i)
    {
        if (gSites[i].at == at && gSites[i].check == check)
        {
            InterlockedIncrement(&gSites[i].hits);
            ReleaseSRWLockShared(&gLock);
            return;
        }
    }
    ReleaseSRWLockShared(&gLock);
    AcquireSRWLockExclusive(&gLock);
    n = gSiteCount;
    for (LONG i = 0; i < n; ++i)
    {
        if (gSites[i].at == at && gSites[i].check == check)
        {
            ++gSites[i].hits;
            ReleaseSRWLockExclusive(&gLock);
            return;
        }
    }
    bool added = false;
    if (n < kMaxSites)
    {
        gSites[n].check = check;
        gSites[n].at = at;
        gSites[n].hits = 1;
        gSiteCount = n + 1;
        added = true;
    }
    ReleaseSRWLockExclusive(&gLock);
    if (added)
    {
        char where[MAX_PATH + 32];
        DescribeRva(at, where, sizeof(where));
        sk8pc::Logf("[ubsan] %s at %s\n", check, where);
    }
}

} // namespace

// The return address is inside the instrumented function, just after the handler call.
#define SK8_UBSAN_HANDLER(name)                                                                  \
    extern "C" __attribute__((no_sanitize("undefined"), noinline)) void                         \
        __ubsan_handle_##name##_minimal() { Report(#name, _ReturnAddress()); }                   \
    extern "C" __attribute__((no_sanitize("undefined"), noinline)) void                         \
        __ubsan_handle_##name##_minimal_abort() { Report(#name, _ReturnAddress()); abort(); }

SK8_UBSAN_HANDLER(type_mismatch)
SK8_UBSAN_HANDLER(alignment_assumption)
SK8_UBSAN_HANDLER(add_overflow)
SK8_UBSAN_HANDLER(sub_overflow)
SK8_UBSAN_HANDLER(mul_overflow)
SK8_UBSAN_HANDLER(negate_overflow)
SK8_UBSAN_HANDLER(divrem_overflow)
SK8_UBSAN_HANDLER(shift_out_of_bounds)
SK8_UBSAN_HANDLER(out_of_bounds)
SK8_UBSAN_HANDLER(local_out_of_bounds)
SK8_UBSAN_HANDLER(builtin_unreachable)
SK8_UBSAN_HANDLER(missing_return)
SK8_UBSAN_HANDLER(vla_bound_not_positive)
SK8_UBSAN_HANDLER(float_cast_overflow)
SK8_UBSAN_HANDLER(load_invalid_value)
SK8_UBSAN_HANDLER(invalid_builtin)
SK8_UBSAN_HANDLER(invalid_objc_cast)
SK8_UBSAN_HANDLER(function_type_mismatch)
SK8_UBSAN_HANDLER(implicit_conversion)
SK8_UBSAN_HANDLER(nonnull_arg)
SK8_UBSAN_HANDLER(nonnull_return)
SK8_UBSAN_HANDLER(nullability_arg)
SK8_UBSAN_HANDLER(nullability_return)
SK8_UBSAN_HANDLER(pointer_overflow)
SK8_UBSAN_HANDLER(cfi_check_fail)

#endif // SK8_UBSAN && _WIN32
