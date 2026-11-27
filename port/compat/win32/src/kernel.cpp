// kernel.cpp - Win32 time, memory, errors, debugging, modules, environment and string conversion on POSIX
// (port/compat/win32, docs/linux_port.md).
#include "handles.h"

#include <dlfcn.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/sysinfo.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include <map>

namespace sk8w {

static thread_local DWORD tLastError = 0;

DWORD ErrnoToWin32(int e)
{
    switch (e)
    {
        case 0: return ERROR_SUCCESS;
        case ENOENT: return ERROR_FILE_NOT_FOUND;
        case ENOTDIR: return ERROR_PATH_NOT_FOUND;
        case EACCES:
        case EPERM:
        case EROFS: return ERROR_ACCESS_DENIED;
        case EEXIST: return ERROR_ALREADY_EXISTS;
        case EBADF: return ERROR_INVALID_HANDLE;
        case ENOMEM: return ERROR_NOT_ENOUGH_MEMORY;
        case EINVAL: return ERROR_INVALID_PARAMETER;
        case ENOSPC: return ERROR_DISK_FULL;
        case EMFILE:
        case ENFILE: return ERROR_TOO_MANY_OPEN_FILES;
        case ENOTEMPTY: return ERROR_DIR_NOT_EMPTY;
        case ENAMETOOLONG: return ERROR_FILENAME_EXCED_RANGE;
        case EBUSY: return ERROR_BUSY;
        case EIO: return ERROR_GEN_FAILURE;
        case EISDIR: return ERROR_ACCESS_DENIED;
        default: return ERROR_GEN_FAILURE;
    }
}

void SetErrnoError(int e)
{
    tLastError = ErrnoToWin32(e);
}

String WideToUtf8(const wchar_t* w)
{
    String out;
    if (!w)
        return out;
    for (size_t i = 0; w[i]; ++i)
    {
        unsigned c = (unsigned short)w[i];
        if (c >= 0xD800 && c <= 0xDBFF && w[i + 1] >= 0xDC00 && (unsigned short)w[i + 1] <= 0xDFFF)
        {
            c = 0x10000 + ((c - 0xD800) << 10) + ((unsigned short)w[i + 1] - 0xDC00);
            ++i;
        }
        if (c < 0x80)
            out += (char)c;
        else if (c < 0x800)
        {
            out += (char)(0xC0 | (c >> 6));
            out += (char)(0x80 | (c & 0x3F));
        }
        else if (c < 0x10000)
        {
            out += (char)(0xE0 | (c >> 12));
            out += (char)(0x80 | ((c >> 6) & 0x3F));
            out += (char)(0x80 | (c & 0x3F));
        }
        else
        {
            out += (char)(0xF0 | (c >> 18));
            out += (char)(0x80 | ((c >> 12) & 0x3F));
            out += (char)(0x80 | ((c >> 6) & 0x3F));
            out += (char)(0x80 | (c & 0x3F));
        }
    }
    return out;
}

U16String Utf8ToWide(const char* s)
{
    U16String out;
    if (!s)
        return out;
    const unsigned char* p = (const unsigned char*)s;
    while (*p)
    {
        unsigned c = *p++;
        int extra = 0;
        if (c >= 0xF0 && c < 0xF8) { c &= 7; extra = 3; }
        else if (c >= 0xE0) { c &= 15; extra = 2; }
        else if (c >= 0xC0) { c &= 31; extra = 1; }
        else if (c >= 0x80) { c = 0xFFFD; }
        for (int i = 0; i < extra && (*p & 0xC0) == 0x80; ++i)
            c = (c << 6) | (*p++ & 0x3F);
        if (c >= 0x10000)
        {
            c -= 0x10000;
            out += (char16_t)(0xD800 + (c >> 10));
            out += (char16_t)(0xDC00 + (c & 0x3FF));
        }
        else
            out += (char16_t)c;
    }
    return out;
}

}  // namespace sk8w

using namespace sk8w;

extern "C" size_t sk8w_exe_path(char* out, size_t size);   // misc.cpp

// Debug output and hooks the platform layer installs (port/platform: the log, the crash handler).
extern "C" void (*sk8w_debug_output_hook)(const char* text) = nullptr;

extern "C" {

// ---- errors --------------------------------------------------------------------------------------------
DWORD WINAPI GetLastError(void)
{
    return tLastError;
}
VOID WINAPI SetLastError(DWORD e)
{
    tLastError = e;
}
DWORD WINAPI FormatMessageA(DWORD flags, LPCVOID, DWORD id, DWORD, LPSTR buf, DWORD size, va_list*)
{
    char text[64];
    snprintf(text, sizeof(text), "Win32 error %lu", (unsigned long)id);
    size_t n = strlen(text);
    if (flags & FORMAT_MESSAGE_ALLOCATE_BUFFER)
    {
        char* p = (char*)malloc(n + 1);
        memcpy(p, text, n + 1);
        *(char**)buf = p;
        return (DWORD)n;
    }
    if (!buf || size == 0)
        return 0;
    strncpy(buf, text, size - 1);
    buf[size - 1] = 0;
    return (DWORD)strlen(buf);
}
HLOCAL WINAPI LocalFree(HLOCAL h)
{
    free(h);
    return NULL;
}
HLOCAL WINAPI LocalAlloc(UINT flags, SIZE_T n)
{
    return (flags & LMEM_ZEROINIT) ? calloc(1, n ? n : 1) : malloc(n ? n : 1);
}

// ---- debugging -----------------------------------------------------------------------------------------
VOID WINAPI OutputDebugStringA(LPCSTR s)
{
    if (s && sk8w_debug_output_hook)
        sk8w_debug_output_hook(s);
}
VOID WINAPI OutputDebugStringW(LPCWSTR s)
{
    if (s && sk8w_debug_output_hook)
        sk8w_debug_output_hook(WideToUtf8(s).c_str());
}
BOOL WINAPI IsDebuggerPresent(void)
{
    // TracerPid in /proc/self/status
    FILE* f = fopen("/proc/self/status", "r");
    if (!f)
        return FALSE;
    char line[256];
    BOOL r = FALSE;
    while (fgets(line, sizeof(line), f))
        if (!strncmp(line, "TracerPid:", 10))
        {
            r = atoi(line + 10) != 0;
            break;
        }
    fclose(f);
    return r;
}
VOID WINAPI DebugBreak(void)
{
    // int3: the platform crash handler's SIGTRAP handler logs it and continues, as the Windows build's vectored
    // breakpoint handler does without a debugger (docs/boot_log.md, blocker 1).
    __builtin_debugtrap();
}
VOID WINAPI RaiseException(DWORD code, DWORD flags, DWORD nargs, const ULONG_PTR* args)
{
    if (code == 0x406D1388 && nargs >= 3 && args)   // MS_VC_EXCEPTION: name a thread for the debugger
    {
        struct ThreadNameInfo
        {
            DWORD type;
            LPCSTR name;
            DWORD threadId;
            DWORD flags;
        };
        const ThreadNameInfo* info = (const ThreadNameInfo*)args;
        if (info->type == 0x1000)
            NameThread(info->threadId, info->name);
        return;
    }
    char msg[96];
    snprintf(msg, sizeof(msg), "[sk8w] RaiseException(0x%08lx, flags %lu): aborting\n", (unsigned long)code,
             (unsigned long)flags);
    OutputDebugStringA(msg);
    fputs(msg, stderr);
    abort();
}
static LPTOP_LEVEL_EXCEPTION_FILTER gFilter = nullptr;
LPTOP_LEVEL_EXCEPTION_FILTER WINAPI SetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER f)
{
    LPTOP_LEVEL_EXCEPTION_FILTER old = gFilter;
    gFilter = f;
    return old;
}
PVOID WINAPI AddVectoredExceptionHandler(ULONG, PVECTORED_EXCEPTION_HANDLER h)
{
    return (PVOID)h;
}
ULONG WINAPI RemoveVectoredExceptionHandler(PVOID)
{
    return 1;
}
WORD WINAPI RtlCaptureStackBackTrace(DWORD skip, DWORD count, PVOID* trace, PDWORD hash)
{
    // Frame-pointer walk of the calling thread (the tree is built with frame pointers on i386).
    void** fp = (void**)__builtin_frame_address(0);
    DWORD n = 0, i = 0;
    ULONG_PTR low, high;
    GetCurrentThreadStackLimits(&low, &high);
    while (fp && (ULONG_PTR)fp >= low && (ULONG_PTR)fp < high && n < count)
    {
        void* ret = fp[1];
        if (!ret)
            break;
        if (i++ >= skip)
            trace[n++] = ret;
        void** next = (void**)fp[0];
        if (next <= fp)
            break;
        fp = next;
    }
    if (hash)
    {
        DWORD h = 0;
        for (DWORD k = 0; k < n; ++k)
            h = h * 31 + (DWORD)(ULONG_PTR)trace[k];
        *hash = h;
    }
    return (WORD)n;
}
int WINAPI MessageBoxA(HWND, LPCSTR text, LPCSTR caption, UINT)
{
    fprintf(stderr, "[%s] %s\n", caption ? caption : "", text ? text : "");
    return IDOK;
}

// ---- time ----------------------------------------------------------------------------------------------
// The performance counter ticks at 10 MHz (100 ns), as on current Windows.
BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER* c)
{
    c->QuadPart = NowNs() / 100;
    return TRUE;
}
BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER* f)
{
    f->QuadPart = 10000000;
    return TRUE;
}
ULONGLONG WINAPI GetTickCount64(void)
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);   // since boot, as Windows' tick count
    return (ULONGLONG)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}
DWORD WINAPI GetTickCount(void)
{
    return (DWORD)GetTickCount64();
}
DWORD WINAPI timeGetTime(void)
{
    return (DWORD)GetTickCount64();
}
UINT WINAPI timeBeginPeriod(UINT)
{
    return 0;
}
UINT WINAPI timeEndPeriod(UINT)
{
    return 0;
}

static const long long kEpochDiff = 116444736000000000LL;   // 1601 -> 1970 in 100 ns

static void UnixToFileTime(long long sec, long nsec, LPFILETIME ft)
{
    unsigned long long v = (unsigned long long)(sec * 10000000LL + nsec / 100 + kEpochDiff);
    ft->dwLowDateTime = (DWORD)v;
    ft->dwHighDateTime = (DWORD)(v >> 32);
}
static void TmToSystemTime(const struct tm& t, int ms, LPSYSTEMTIME st)
{
    st->wYear = (WORD)(t.tm_year + 1900);
    st->wMonth = (WORD)(t.tm_mon + 1);
    st->wDayOfWeek = (WORD)t.tm_wday;
    st->wDay = (WORD)t.tm_mday;
    st->wHour = (WORD)t.tm_hour;
    st->wMinute = (WORD)t.tm_min;
    st->wSecond = (WORD)t.tm_sec;
    st->wMilliseconds = (WORD)ms;
}
VOID WINAPI GetSystemTimeAsFileTime(LPFILETIME ft)
{
    timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    UnixToFileTime(ts.tv_sec, ts.tv_nsec, ft);
}
VOID WINAPI GetSystemTimePreciseAsFileTime(LPFILETIME ft)
{
    GetSystemTimeAsFileTime(ft);
}
VOID WINAPI GetSystemTime(LPSYSTEMTIME st)
{
    timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    time_t s = ts.tv_sec;
    struct tm t;
    gmtime_r(&s, &t);
    TmToSystemTime(t, (int)(ts.tv_nsec / 1000000), st);
}
VOID WINAPI GetLocalTime(LPSYSTEMTIME st)
{
    timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    time_t s = ts.tv_sec;
    struct tm t;
    localtime_r(&s, &t);
    TmToSystemTime(t, (int)(ts.tv_nsec / 1000000), st);
}
BOOL WINAPI FileTimeToSystemTime(const FILETIME* ft, LPSYSTEMTIME st)
{
    long long v = (long long)(((unsigned long long)ft->dwHighDateTime << 32) | ft->dwLowDateTime) - kEpochDiff;
    long long sec = v / 10000000LL;
    int ms = (int)((v % 10000000LL) / 10000);
    if (ms < 0)
    {
        ms += 1000;
        sec--;
    }
    time_t s = (time_t)sec;
    struct tm t;
    if (!gmtime_r(&s, &t))
        return FALSE;
    TmToSystemTime(t, ms, st);
    return TRUE;
}
BOOL WINAPI SystemTimeToFileTime(const SYSTEMTIME* st, LPFILETIME ft)
{
    struct tm t = {};
    t.tm_year = st->wYear - 1900;
    t.tm_mon = st->wMonth - 1;
    t.tm_mday = st->wDay;
    t.tm_hour = st->wHour;
    t.tm_min = st->wMinute;
    t.tm_sec = st->wSecond;
    UnixToFileTime((long long)timegm(&t), st->wMilliseconds * 1000000L, ft);
    return TRUE;
}
BOOL WINAPI FileTimeToLocalFileTime(const FILETIME* in, LPFILETIME out)
{
    long long v = (long long)(((unsigned long long)in->dwHighDateTime << 32) | in->dwLowDateTime);
    time_t s = (time_t)((v - kEpochDiff) / 10000000LL);
    struct tm t;
    localtime_r(&s, &t);
    v += (long long)t.tm_gmtoff * 10000000LL;
    out->dwLowDateTime = (DWORD)v;
    out->dwHighDateTime = (DWORD)((unsigned long long)v >> 32);
    return TRUE;
}
BOOL WINAPI LocalFileTimeToFileTime(const FILETIME* in, LPFILETIME out)
{
    long long v = (long long)(((unsigned long long)in->dwHighDateTime << 32) | in->dwLowDateTime);
    time_t s = (time_t)((v - kEpochDiff) / 10000000LL);
    struct tm t;
    localtime_r(&s, &t);
    v -= (long long)t.tm_gmtoff * 10000000LL;
    out->dwLowDateTime = (DWORD)v;
    out->dwHighDateTime = (DWORD)((unsigned long long)v >> 32);
    return TRUE;
}
LONG WINAPI CompareFileTime(const FILETIME* a, const FILETIME* b)
{
    unsigned long long x = ((unsigned long long)a->dwHighDateTime << 32) | a->dwLowDateTime;
    unsigned long long y = ((unsigned long long)b->dwHighDateTime << 32) | b->dwLowDateTime;
    return x < y ? -1 : x > y ? 1 : 0;
}

// ---- virtual memory --------------------------------------------------------------------------------------
// Reservations are 64 KB aligned (Win32's allocation granularity: code may rely on it) and remembered, so
// MEM_RELEASE (size 0) and VirtualQuery know their extent.
static std::mutex gVmLock;
#define gRegions (Persistent<Map<ULONG_PTR, SIZE_T>>())   // base -> reserved size

static int ProtOf(DWORD p)
{
    switch (p & 0xff)
    {
        case PAGE_NOACCESS: return PROT_NONE;
        case PAGE_READONLY: return PROT_READ;
        case PAGE_READWRITE:
        case PAGE_WRITECOPY: return PROT_READ | PROT_WRITE;
        case PAGE_EXECUTE: return PROT_EXEC;
        case PAGE_EXECUTE_READ: return PROT_READ | PROT_EXEC;
        default: return PROT_READ | PROT_WRITE | PROT_EXEC;
    }
}

static const std::pair<const ULONG_PTR, SIZE_T>* RegionOf(ULONG_PTR a)
{
    auto it = gRegions.upper_bound(a);
    if (it == gRegions.begin())
        return nullptr;
    --it;
    return a < it->first + it->second ? &*it : nullptr;
}

LPVOID WINAPI VirtualAlloc(LPVOID addr, SIZE_T size, DWORD type, DWORD protect)
{
    if (size == 0)
    {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    const SIZE_T page = 4096;
    if (addr && !(type & MEM_RESERVE))
    {
        // commit inside an existing reservation
        ULONG_PTR a = (ULONG_PTR)addr & ~(page - 1);
        SIZE_T n = (((ULONG_PTR)addr + size + page - 1) & ~(page - 1)) - a;
        if (mprotect((void*)a, n, ProtOf(protect)) != 0)
        {
            SetErrnoError(errno);
            return NULL;
        }
        return (LPVOID)a;
    }
    const SIZE_T gran = 65536;
    SIZE_T n = (size + gran - 1) & ~(gran - 1);
    const int prot = (type & MEM_COMMIT) ? ProtOf(protect) : PROT_NONE;
    void* p;
    if (addr)
    {
        p = mmap(addr, n, prot, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE | MAP_NORESERVE, -1, 0);
        if (p == MAP_FAILED || p != addr)
        {
            if (p != MAP_FAILED)
                munmap(p, n);
            SetLastError(ERROR_INVALID_ADDRESS);
            return NULL;
        }
    }
    else
    {
        // over-reserve, then trim to a 64 KB boundary
        void* raw = mmap(nullptr, n + gran, prot, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        if (raw == MAP_FAILED)
        {
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
            return NULL;
        }
        ULONG_PTR r = (ULONG_PTR)raw;
        ULONG_PTR aligned = (r + gran - 1) & ~(gran - 1);
        if (aligned > r)
            munmap(raw, aligned - r);
        ULONG_PTR end = r + n + gran;
        if (end > aligned + n)
            munmap((void*)(aligned + n), end - (aligned + n));
        p = (void*)aligned;
    }
    std::lock_guard<std::mutex> l(gVmLock);
    gRegions[(ULONG_PTR)p] = n;
    return p;
}

BOOL WINAPI VirtualFree(LPVOID addr, SIZE_T size, DWORD type)
{
    if (type & MEM_RELEASE)
    {
        SIZE_T n;
        {
            std::lock_guard<std::mutex> l(gVmLock);
            auto it = gRegions.find((ULONG_PTR)addr);
            if (it == gRegions.end())
            {
                SetLastError(ERROR_INVALID_PARAMETER);
                return FALSE;
            }
            n = it->second;
            gRegions.erase(it);
        }
        return munmap(addr, n) == 0;
    }
    if (type & MEM_DECOMMIT)
    {
        ULONG_PTR a = (ULONG_PTR)addr & ~(ULONG_PTR)4095;
        SIZE_T n = size;
        if (n == 0)
        {
            std::lock_guard<std::mutex> l(gVmLock);
            auto r = RegionOf(a);
            if (!r)
                return FALSE;
            n = r->first + r->second - a;
        }
        n = (((ULONG_PTR)addr + n + 4095) & ~(ULONG_PTR)4095) - a;
        mmap((void*)a, n, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED | MAP_NORESERVE, -1, 0);
        return TRUE;
    }
    return FALSE;
}

BOOL WINAPI VirtualProtect(LPVOID addr, SIZE_T size, DWORD prot, PDWORD old)
{
    if (old)
        *old = PAGE_READWRITE;
    ULONG_PTR a = (ULONG_PTR)addr & ~(ULONG_PTR)4095;
    SIZE_T n = (((ULONG_PTR)addr + size + 4095) & ~(ULONG_PTR)4095) - a;
    if (mprotect((void*)a, n, ProtOf(prot)) != 0)
    {
        SetErrnoError(errno);
        return FALSE;
    }
    return TRUE;
}

SIZE_T WINAPI VirtualQuery(LPCVOID addr, PMEMORY_BASIC_INFORMATION mbi, SIZE_T len)
{
    if (len < sizeof(*mbi))
        return 0;
    memset(mbi, 0, sizeof(*mbi));
    ULONG_PTR a = (ULONG_PTR)addr & ~(ULONG_PTR)4095;
    std::lock_guard<std::mutex> l(gVmLock);
    auto r = RegionOf(a);
    mbi->BaseAddress = (PVOID)a;
    if (r)
    {
        mbi->AllocationBase = (PVOID)r->first;
        mbi->RegionSize = r->first + r->second - a;
        mbi->State = MEM_COMMIT;
        mbi->Protect = mbi->AllocationProtect = PAGE_READWRITE;
        mbi->Type = MEM_PRIVATE;
    }
    else
    {
        mbi->AllocationBase = (PVOID)a;
        mbi->RegionSize = 4096;
        mbi->State = MEM_COMMIT;   // memory not from VirtualAlloc (heap, stacks, images): treat as committed
        mbi->Protect = mbi->AllocationProtect = PAGE_READWRITE;
        mbi->Type = MEM_PRIVATE;
    }
    return sizeof(*mbi);
}

// ---- heaps -----------------------------------------------------------------------------------------------
HANDLE WINAPI GetProcessHeap(void)
{
    return (HANDLE)(ULONG_PTR)0x48454150;   // "HEAP": a marker; the heaps are malloc
}
HANDLE WINAPI HeapCreate(DWORD, SIZE_T, SIZE_T)
{
    return GetProcessHeap();
}
BOOL WINAPI HeapDestroy(HANDLE)
{
    return TRUE;
}
LPVOID WINAPI HeapAlloc(HANDLE, DWORD flags, SIZE_T n)
{
    return (flags & HEAP_ZERO_MEMORY) ? calloc(1, n ? n : 1) : malloc(n ? n : 1);
}
LPVOID WINAPI HeapReAlloc(HANDLE, DWORD, LPVOID p, SIZE_T n)
{
    return realloc(p, n ? n : 1);
}
BOOL WINAPI HeapFree(HANDLE, DWORD, LPVOID p)
{
    free(p);
    return TRUE;
}
SIZE_T WINAPI HeapSize(HANDLE, DWORD, LPCVOID p);
HGLOBAL WINAPI GlobalAlloc(UINT flags, SIZE_T n)
{
    return (flags & GMEM_ZEROINIT) ? calloc(1, n ? n : 1) : malloc(n ? n : 1);
}
HGLOBAL WINAPI GlobalFree(HGLOBAL p)
{
    free(p);
    return NULL;
}
LPVOID WINAPI GlobalLock(HGLOBAL p)
{
    return p;
}
BOOL WINAPI GlobalUnlock(HGLOBAL)
{
    return TRUE;
}
BOOL WINAPI GlobalMemoryStatusEx(LPMEMORYSTATUSEX m)
{
    struct sysinfo si;
    sysinfo(&si);
    const unsigned long long unit = si.mem_unit ? si.mem_unit : 1;
    m->dwMemoryLoad = si.totalram ? (DWORD)(100 - (si.freeram * 100) / si.totalram) : 0;
    m->ullTotalPhys = si.totalram * unit;
    m->ullAvailPhys = (si.freeram + si.bufferram) * unit;
    m->ullTotalPageFile = (si.totalram + si.totalswap) * unit;
    m->ullAvailPageFile = (si.freeram + si.freeswap) * unit;
    m->ullTotalVirtual = 0xFFFE0000ULL;   // a 32-bit process on a 64-bit kernel: 4 GB
    m->ullAvailVirtual = 0xC0000000ULL;
    m->ullAvailExtendedVirtual = 0;
    return TRUE;
}
VOID WINAPI GlobalMemoryStatus(LPMEMORYSTATUS m)
{
    MEMORYSTATUSEX x;
    x.dwLength = sizeof(x);
    GlobalMemoryStatusEx(&x);
    auto clamp = [](unsigned long long v) { return (SIZE_T)(v > 0xFFFFFFFFULL ? 0xFFFFFFFFULL : v); };
    m->dwMemoryLoad = x.dwMemoryLoad;
    m->dwTotalPhys = clamp(x.ullTotalPhys);
    m->dwAvailPhys = clamp(x.ullAvailPhys);
    m->dwTotalPageFile = clamp(x.ullTotalPageFile);
    m->dwAvailPageFile = clamp(x.ullAvailPageFile);
    m->dwTotalVirtual = clamp(x.ullTotalVirtual);
    m->dwAvailVirtual = clamp(x.ullAvailVirtual);
}
BOOL WINAPI IsBadReadPtr(const VOID* p, UINT_PTR n)
{
    return p == nullptr && n != 0;
}
BOOL WINAPI IsBadWritePtr(LPVOID p, UINT_PTR n)
{
    return p == nullptr && n != 0;
}

// ---- modules ---------------------------------------------------------------------------------------------
// Known Windows system DLLs get a marker handle; GetProcAddress answers the few entry points the tree looks
// up dynamically from this layer. Other names are dlopen'ed (".dll" -> ".so", next to the executable first).
static const ULONG_PTR kSystemModule = 0x4B524E4C;   // "KRNL"

static bool IsSystemDll(const char* name)
{
    static const char* kNames[] = {"kernel32", "kernelbase", "ntdll", "user32", "ws2_32", "winmm", "xinput"};
    for (const char* k : kNames)
        if (!strncasecmp(name, k, strlen(k)))
            return true;
    return false;
}

HMODULE WINAPI LoadLibraryExA(LPCSTR name, HANDLE, DWORD)
{
    if (!name)
        return NULL;
    const char* base = strrchr(name, '\\');
    base = base ? base + 1 : name;
    if (const char* s = strrchr(base, '/'))
        base = s + 1;
    if (IsSystemDll(base))
        return (HMODULE)kSystemModule;
    String so(base);
    size_t dot = so.rfind('.');
    if (dot != String::npos && !strcasecmp(so.c_str() + dot, ".dll"))
        so = so.substr(0, dot) + ".so";
    char exe[4096];
    ssize_t n = (ssize_t)sk8w_exe_path(exe, sizeof(exe));
    void* h = nullptr;
    if (n > 0)
    {
        String dir(exe);
        dir = dir.substr(0, dir.rfind('/') + 1);
        h = dlopen((dir + so).c_str(), RTLD_NOW | RTLD_LOCAL);
    }
    if (!h)
        h = dlopen(so.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!h)
        SetLastError(ERROR_MOD_NOT_FOUND);
    return (HMODULE)h;
}
HMODULE WINAPI LoadLibraryA(LPCSTR name)
{
    return LoadLibraryExA(name, NULL, 0);
}
HMODULE WINAPI LoadLibraryW(LPCWSTR name)
{
    return LoadLibraryExA(WideToUtf8(name).c_str(), NULL, 0);
}
HMODULE WINAPI LoadLibraryExW(LPCWSTR name, HANDLE f, DWORD flags)
{
    return LoadLibraryExA(WideToUtf8(name).c_str(), f, flags);
}
BOOL WINAPI FreeLibrary(HMODULE h)
{
    if ((ULONG_PTR)h == kSystemModule || !h)
        return TRUE;
    return dlclose(h) == 0;
}
FARPROC WINAPI GetProcAddress(HMODULE h, LPCSTR name)
{
    if (!name || ((ULONG_PTR)name >> 16) == 0)
        return NULL;   // ordinals: none
    if ((ULONG_PTR)h == kSystemModule)
    {
        if (!strcmp(name, "SetThreadDescription"))
            return (FARPROC)&SetThreadDescription;
        if (!strcmp(name, "GetCurrentThreadStackLimits"))
            return (FARPROC)&GetCurrentThreadStackLimits;
        if (!strcmp(name, "InitializeCriticalSectionEx"))
            return (FARPROC)&InitializeCriticalSectionEx;
        if (!strcmp(name, "GetTickCount64"))
            return (FARPROC)&GetTickCount64;
        return NULL;
    }
    if (!h)
        h = (HMODULE)RTLD_DEFAULT;
    return (FARPROC)dlsym(h, name);
}
HMODULE WINAPI GetModuleHandleA(LPCSTR name)
{
    if (!name)
        return (HMODULE)dlopen(nullptr, RTLD_NOW);
    return IsSystemDll(name) ? (HMODULE)kSystemModule : NULL;
}
HMODULE WINAPI GetModuleHandleW(LPCWSTR name)
{
    return name ? GetModuleHandleA(WideToUtf8(name).c_str()) : GetModuleHandleA(nullptr);
}
DWORD WINAPI GetModuleFileNameA(HMODULE, LPSTR buf, DWORD size)
{
    char exe[4096];
    ssize_t n = (ssize_t)sk8w_exe_path(exe, sizeof(exe));
    if (n <= 0 || size == 0)
        return 0;
    strncpy(buf, exe, size - 1);
    buf[size - 1] = 0;
    return (DWORD)strlen(buf);
}
DWORD WINAPI GetModuleFileNameW(HMODULE m, LPWSTR buf, DWORD size)
{
    char tmp[4096];
    if (!GetModuleFileNameA(m, tmp, sizeof(tmp)) || size == 0)
        return 0;
    U16String w = Utf8ToWide(tmp);
    size_t n = w.size() < size - 1 ? w.size() : size - 1;
    memcpy(buf, w.data(), n * sizeof(wchar_t));
    buf[n] = 0;
    return (DWORD)n;
}
LPSTR WINAPI GetCommandLineA(void)
{
    static String line;
    static std::once_flag once;
    std::call_once(once, [] {
        FILE* f = fopen("/proc/self/cmdline", "rb");
        if (!f)
            return;
        String arg;
        int c;
        auto flush = [&] {
            if (!line.empty())
                line += ' ';
            if (arg.find(' ') != String::npos || arg.empty())
                line += '"' + arg + '"';
            else
                line += arg;
            arg.clear();
        };
        while ((c = fgetc(f)) != EOF)
        {
            if (c == 0)
                flush();
            else
                arg += (char)c;
        }
        if (!arg.empty())
            flush();
        fclose(f);
    });
    return (LPSTR)line.c_str();
}
DWORD WINAPI GetEnvironmentVariableA(LPCSTR name, LPSTR buf, DWORD size)
{
    const char* v = getenv(name);
    if (!v)
    {
        SetLastError(ERROR_ENVVAR_NOT_FOUND);
        return 0;
    }
    DWORD n = (DWORD)strlen(v);
    if (!buf || size <= n)
        return n + 1;
    memcpy(buf, v, n + 1);
    return n;
}
BOOL WINAPI SetEnvironmentVariableA(LPCSTR name, LPCSTR value)
{
    return (value ? setenv(name, value, 1) : unsetenv(name)) == 0;
}
DWORD WINAPI GetComputerNameA(LPSTR buf, LPDWORD size)
{
    char h[256];
    if (gethostname(h, sizeof(h)) != 0)
        strcpy(h, "linux");
    h[sizeof(h) - 1] = 0;
    DWORD n = (DWORD)strlen(h);
    if (n + 1 > *size)
    {
        *size = n + 1;
        return FALSE;
    }
    memcpy(buf, h, n + 1);
    *size = n;
    return TRUE;
}

// ---- string conversion -------------------------------------------------------------------------------------
// CP_UTF8 is UTF-8; CP_ACP / CP_OEMCP are taken as Latin-1 (the game's own texts are ASCII).
int WINAPI MultiByteToWideChar(UINT cp, DWORD, LPCCH s, int n, LPWSTR out, int outn)
{
    String in = n < 0 ? String(s) : String(s, (size_t)n);
    U16String w;
    if (cp == CP_UTF8)
        w = Utf8ToWide(in.c_str());
    else
        for (unsigned char c : in)
            w += (char16_t)c;
    size_t len = w.size() + (n < 0 ? 1 : 0);   // n < 0 counts the terminator
    if (outn == 0)
        return (int)len;
    if ((int)len > outn)
    {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return 0;
    }
    memcpy(out, w.c_str(), len * sizeof(wchar_t));
    return (int)len;
}
int WINAPI WideCharToMultiByte(UINT cp, DWORD, LPCWCH s, int n, LPSTR out, int outn, LPCCH, LPBOOL used)
{
    U16String in;
    for (int i = 0; n < 0 ? s[i] != 0 : i < n; ++i)
        in += (char16_t)s[i];
    String o;
    if (used)
        *used = FALSE;
    if (cp == CP_UTF8)
        o = WideToUtf8((const wchar_t*)in.c_str());
    else
        for (char16_t c : in)
        {
            unsigned u = (unsigned short)c;
            if (u > 0xFF)
            {
                u = '?';
                if (used)
                    *used = TRUE;
            }
            o += (char)u;
        }
    size_t len = o.size() + (n < 0 ? 1 : 0);
    if (outn == 0)
        return (int)len;
    if ((int)len > outn)
    {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return 0;
    }
    memcpy(out, o.c_str(), len);
    return (int)len;
}
int WINAPI lstrlenA(LPCSTR s)
{
    return s ? (int)strlen(s) : 0;
}
int WINAPI lstrlenW(LPCWSTR s)
{
    int n = 0;
    if (s)
        while (s[n])
            ++n;
    return n;
}
LPSTR WINAPI lstrcpyA(LPSTR a, LPCSTR b)
{
    return strcpy(a, b);
}
LPSTR WINAPI lstrcpynA(LPSTR a, LPCSTR b, int n)
{
    if (n <= 0)
        return a;
    strncpy(a, b, (size_t)n - 1);
    a[n - 1] = 0;
    return a;
}
LPSTR WINAPI lstrcatA(LPSTR a, LPCSTR b)
{
    return strcat(a, b);
}
int WINAPI lstrcmpA(LPCSTR a, LPCSTR b)
{
    return strcmp(a, b);
}
int WINAPI lstrcmpiA(LPCSTR a, LPCSTR b)
{
    return strcasecmp(a, b);
}
int WINAPI wvsprintfA(LPSTR buf, LPCSTR fmt, va_list a)
{
    return vsprintf(buf, fmt, a);
}
int WINAPIV wsprintfA(LPSTR buf, LPCSTR fmt, ...)
{
    va_list a;
    va_start(a, fmt);
    int r = vsprintf(buf, fmt, a);
    va_end(a);
    return r;
}

}  // extern "C"
