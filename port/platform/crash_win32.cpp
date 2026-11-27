// crash_win32.cpp - crash handler on Windows (sk8pc/crash.h).
//
// SEH top-level filter + vectored handler for the exceptions an unhandled-exception filter never
// sees (stack overflow is reported from a guard thread so the dump can still be written), CRT
// purecall / invalid-parameter handlers, SIGABRT.  DbgHelp is loaded at run time: no link
// dependency, and a machine without it still gets the text report.
#include "sk8pc/crash.h"
#include "sk8pc/log.h"
#include "sk8pc/paths.h"

#if defined(_WIN32)

#include <windows.h>
#include <dbghelp.h>
#include <tlhelp32.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace sk8pc {

namespace {

char gDumpDir[520];
volatile LONG gCrashing = 0;

typedef BOOL(WINAPI* MiniDumpWriteDumpFn)(HANDLE, DWORD, HANDLE, MINIDUMP_TYPE,
                                          PMINIDUMP_EXCEPTION_INFORMATION,
                                          PMINIDUMP_USER_STREAM_INFORMATION,
                                          PMINIDUMP_CALLBACK_INFORMATION);
typedef BOOL(WINAPI* SymInitializeFn)(HANDLE, PCSTR, BOOL);
typedef DWORD(WINAPI* SymSetOptionsFn)(DWORD);
typedef BOOL(WINAPI* SymFromAddrFn)(HANDLE, DWORD64, PDWORD64, PSYMBOL_INFO);
typedef BOOL(WINAPI* SymGetLineFromAddr64Fn)(HANDLE, DWORD64, PDWORD, PIMAGEHLP_LINE64);
typedef BOOL(WINAPI* StackWalk64Fn)(DWORD, HANDLE, HANDLE, LPSTACKFRAME64, PVOID,
                                    PREAD_PROCESS_MEMORY_ROUTINE64,
                                    PFUNCTION_TABLE_ACCESS_ROUTINE64, PGET_MODULE_BASE_ROUTINE64,
                                    PTRANSLATE_ADDRESS_ROUTINE64);

struct DbgHelp
{
    bool loaded = false;
    bool symbols = false;
    MiniDumpWriteDumpFn MiniDumpWriteDump = nullptr;
    SymInitializeFn SymInitialize = nullptr;
    SymSetOptionsFn SymSetOptions = nullptr;
    SymFromAddrFn SymFromAddr = nullptr;
    SymGetLineFromAddr64Fn SymGetLineFromAddr64 = nullptr;
    StackWalk64Fn StackWalk64 = nullptr;
    PFUNCTION_TABLE_ACCESS_ROUTINE64 SymFunctionTableAccess64 = nullptr;
    PGET_MODULE_BASE_ROUTINE64 SymGetModuleBase64 = nullptr;
};

DbgHelp& Help()
{
    static DbgHelp h;
    if (!h.loaded)
    {
        h.loaded = true;
        HMODULE m = LoadLibraryW(L"dbghelp.dll");
        if (m)
        {
            h.MiniDumpWriteDump = (MiniDumpWriteDumpFn)GetProcAddress(m, "MiniDumpWriteDump");
            h.SymInitialize = (SymInitializeFn)GetProcAddress(m, "SymInitialize");
            h.SymSetOptions = (SymSetOptionsFn)GetProcAddress(m, "SymSetOptions");
            h.SymFromAddr = (SymFromAddrFn)GetProcAddress(m, "SymFromAddr");
            h.SymGetLineFromAddr64 = (SymGetLineFromAddr64Fn)GetProcAddress(m, "SymGetLineFromAddr64");
            h.StackWalk64 = (StackWalk64Fn)GetProcAddress(m, "StackWalk64");
            h.SymFunctionTableAccess64 =
                (PFUNCTION_TABLE_ACCESS_ROUTINE64)GetProcAddress(m, "SymFunctionTableAccess64");
            h.SymGetModuleBase64 = (PGET_MODULE_BASE_ROUTINE64)GetProcAddress(m, "SymGetModuleBase64");
        }
    }
    return h;
}

// DbgHelp is single-threaded: every symbol call holds this (recursive) lock. A crash handler waits for it
// at most 5 s (the thread holding it may be the one that crashed).
BOOL WINAPI InitSymCs(PINIT_ONCE, PVOID p, PVOID*)
{
    InitializeCriticalSection(static_cast<CRITICAL_SECTION*>(p));
    return TRUE;
}

CRITICAL_SECTION& SymCs()
{
    static CRITICAL_SECTION cs;
    static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
    InitOnceExecuteOnce(&once, InitSymCs, &cs, nullptr);
    return cs;
}

void InitSymbols();
void DescribeAddress(DWORD64 addr, char* out, size_t n);

// Loads the symbols off the game's threads (CrashInstall).
DWORD WINAPI PreloadSymbols(LPVOID)
{
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    char where[512];
    InitSymbols();
    DescribeAddress((DWORD64)(ULONG_PTR)&PreloadSymbols, where, sizeof(where));
    return 0;
}

struct SymGuard
{
    bool held = false;
    SymGuard()
    {
        const ULONGLONG deadline = GetTickCount64() + 5000;
        while (!(held = TryEnterCriticalSection(&SymCs()) != FALSE) && GetTickCount64() < deadline)
            Sleep(1);
    }
    ~SymGuard()
    {
        if (held)
            LeaveCriticalSection(&SymCs());
    }
};

void InitSymbols()
{
    SymGuard guard;
    DbgHelp& h = Help();
    if (h.symbols || !h.SymInitialize)
        return;
    if (h.SymSetOptions)
        h.SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES | SYMOPT_FAIL_CRITICAL_ERRORS);
    h.symbols = h.SymInitialize(GetCurrentProcess(), NULL, TRUE) != FALSE;
}

void DescribeAddress(DWORD64 addr, char* out, size_t n)
{
    SymGuard guard;
    HMODULE module = NULL;
    char modName[MAX_PATH] = "?";
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCWSTR)(ULONG_PTR)addr, &module) && module)
    {
        char path[MAX_PATH];
        if (GetModuleFileNameA(module, path, MAX_PATH))
        {
            const char* base = path;
            for (const char* p = path; *p; ++p)
                if (*p == '\\' || *p == '/')
                    base = p + 1;
            strncpy(modName, base, sizeof(modName) - 1);
        }
    }
    int k = snprintf(out, n, "%08llX %s+0x%llX", (unsigned long long)addr, modName,
                     (unsigned long long)(addr - (DWORD64)(ULONG_PTR)module));
    DbgHelp& h = Help();
    if (h.symbols && h.SymFromAddr && k > 0 && (size_t)k < n)
    {
        char buf[sizeof(SYMBOL_INFO) + 512];
        SYMBOL_INFO* sym = (SYMBOL_INFO*)buf;
        memset(buf, 0, sizeof(buf));
        sym->SizeOfStruct = sizeof(SYMBOL_INFO);
        sym->MaxNameLen = 511;
        DWORD64 disp = 0;
        if (h.SymFromAddr(GetCurrentProcess(), addr, &disp, sym))
        {
            k += snprintf(out + k, n - k, " %s+0x%llX", sym->Name, (unsigned long long)disp);
            IMAGEHLP_LINE64 line;
            memset(&line, 0, sizeof(line));
            line.SizeOfStruct = sizeof(line);
            DWORD ldisp = 0;
            if (h.SymGetLineFromAddr64 && (size_t)k < n &&
                h.SymGetLineFromAddr64(GetCurrentProcess(), addr, &ldisp, &line))
                snprintf(out + k, n - k, " (%s:%lu)", line.FileName, line.LineNumber);
        }
    }
}

void LogStackFromContext(const CONTEXT* ctx)
{
    SymGuard guard;
    InitSymbols();
    DbgHelp& h = Help();
    if (!h.StackWalk64)
        return;
    CONTEXT c = *ctx;
    STACKFRAME64 frame;
    memset(&frame, 0, sizeof(frame));
#if defined(_M_IX86) || defined(__i386__)
    const DWORD machine = IMAGE_FILE_MACHINE_I386;
    frame.AddrPC.Offset = c.Eip;
    frame.AddrFrame.Offset = c.Ebp;
    frame.AddrStack.Offset = c.Esp;
#elif defined(_M_X64) || defined(__x86_64__)
    const DWORD machine = IMAGE_FILE_MACHINE_AMD64;
    frame.AddrPC.Offset = c.Rip;
    frame.AddrFrame.Offset = c.Rbp;
    frame.AddrStack.Offset = c.Rsp;
#else
    return;
#endif
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrFrame.Mode = AddrModeFlat;
    frame.AddrStack.Mode = AddrModeFlat;
    for (int i = 0; i < 48; ++i)
    {
        if (!h.StackWalk64(machine, GetCurrentProcess(), GetCurrentThread(), &frame, &c, NULL,
                           h.SymFunctionTableAccess64, h.SymGetModuleBase64, NULL))
            break;
        if (!frame.AddrPC.Offset)
            break;
        char line[1024];
        DescribeAddress(frame.AddrPC.Offset, line, sizeof(line));
        Logf("[crash]   #%02d %s\n", i, line);
    }
}

void CurrentThreadName(char* out, size_t n)
{
    out[0] = 0;
    typedef HRESULT(WINAPI * GetThreadDescriptionFn)(HANDLE, PWSTR*);
    static GetThreadDescriptionFn get =
        (GetThreadDescriptionFn)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetThreadDescription");
    PWSTR name = NULL;
    if (get && SUCCEEDED(get(GetCurrentThread(), &name)) && name)
    {
        WideCharToMultiByte(CP_UTF8, 0, name, -1, out, (int)n, NULL, NULL);
        LocalFree(name);
    }
}

void WriteDump(EXCEPTION_POINTERS* info, const char* tag = NULL)
{
    DbgHelp& h = Help();
    if (!gDumpDir[0] || !h.MiniDumpWriteDump)
        return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    char path[600];
    snprintf(path, sizeof(path), "%s\\sk8_%04d%02d%02d_%02d%02d%02d_%lu%s%s.dmp", gDumpDir, t.wYear,
             t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, GetCurrentProcessId(), tag ? "_" : "", tag ? tag : "");
    CreateParentDirectories(path);
    wchar_t wide[600];
    if (!Utf8ToWide(path, wide, 600))
        return;
    HANDLE file = CreateFileW(wide, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
    {
        Logf("[crash] cannot create %s (error %lu)\n", path, GetLastError());
        return;
    }
    MINIDUMP_EXCEPTION_INFORMATION mei;
    mei.ThreadId = GetCurrentThreadId();
    mei.ExceptionPointers = info;
    mei.ClientPointers = FALSE;
    const MINIDUMP_TYPE type = (MINIDUMP_TYPE)(MiniDumpWithIndirectlyReferencedMemory |
                                               MiniDumpWithDataSegs | MiniDumpWithThreadInfo |
                                               MiniDumpWithUnloadedModules);
    BOOL ok = h.MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file, type,
                                  info ? &mei : NULL, NULL, NULL);
    CloseHandle(file);
    Logf(ok ? "%s minidump: %s\n" : "%s minidump FAILED: %s\n", tag ? "[hang]" : "[crash]", path);
}

const char* ExceptionName(DWORD code)
{
    switch (code)
    {
        case EXCEPTION_ACCESS_VIOLATION: return "access violation";
        case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: return "array bounds exceeded";
        case EXCEPTION_BREAKPOINT: return "breakpoint";
        case EXCEPTION_DATATYPE_MISALIGNMENT: return "datatype misalignment";
        case EXCEPTION_FLT_DIVIDE_BY_ZERO: return "float divide by zero";
        case EXCEPTION_FLT_INVALID_OPERATION: return "float invalid operation";
        case EXCEPTION_ILLEGAL_INSTRUCTION: return "illegal instruction";
        case EXCEPTION_IN_PAGE_ERROR: return "in-page error";
        case EXCEPTION_INT_DIVIDE_BY_ZERO: return "integer divide by zero";
        case EXCEPTION_PRIV_INSTRUCTION: return "privileged instruction";
        case EXCEPTION_STACK_OVERFLOW: return "stack overflow";
        case 0xC0000409: return "stack buffer overrun / fast fail";
        case 0xE06D7363: return "C++ exception";
        default: return "exception";
    }
}

void Report(EXCEPTION_POINTERS* info, const char* what)
{
    char thread[128];
    CurrentThreadName(thread, sizeof(thread));
    InitSymbols();
    if (info && info->ExceptionRecord)
    {
        const EXCEPTION_RECORD* r = info->ExceptionRecord;
        char where[1024];
        DescribeAddress((DWORD64)(ULONG_PTR)r->ExceptionAddress, where, sizeof(where));
        Logf("\n[crash] %s: 0x%08lX (%s) at %s, thread %lu \"%s\"\n", what, r->ExceptionCode,
             ExceptionName(r->ExceptionCode), where, GetCurrentThreadId(), thread);
        if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2)
            Logf("[crash] %s of address %p\n",
                 r->ExceptionInformation[0] == 0 ? "read" : r->ExceptionInformation[0] == 8 ? "execute" : "write",
                 (void*)r->ExceptionInformation[1]);
        if (info->ContextRecord)
        {
            LogStackFromContext(info->ContextRecord);
#if defined(_M_IX86) || defined(__i386__)
            // The game has no frame pointers: also list the code addresses on the stack (probable
            // callers; the unwinder loses frames through leaf / tail-called functions).
            const HMODULE exe = GetModuleHandleW(NULL);
            const IMAGE_NT_HEADERS* nt = (const IMAGE_NT_HEADERS*)((const char*)exe + ((const IMAGE_DOS_HEADER*)exe)->e_lfanew);
            const ULONG_PTR lo = (ULONG_PTR)exe + nt->OptionalHeader.BaseOfCode;
            const ULONG_PTR hi = lo + nt->OptionalHeader.SizeOfCode;
            const ULONG_PTR* sp = (const ULONG_PTR*)info->ContextRecord->Esp;
            NT_TIB* tib = (NT_TIB*)NtCurrentTeb();
            int shown = 0;
            for (int k = 0; k < 1024 && shown < 16 && (const void*)(sp + k) < tib->StackBase; ++k)
            {
                if (sp[k] < lo || sp[k] >= hi)
                    continue;
                DescribeAddress((DWORD64)sp[k], where, sizeof(where));
                Logf("[crash]     ? %s\n", where);
                ++shown;
            }
#endif
        }
    }
    else
    {
        Logf("\n[crash] %s, thread %lu \"%s\"\n", what, GetCurrentThreadId(), thread);
        CONTEXT c;
        RtlCaptureContext(&c);
        LogStackFromContext(&c);
    }
}

LONG WINAPI UnhandledFilter(EXCEPTION_POINTERS* info)
{
    if (InterlockedExchange(&gCrashing, 1) != 0)
    {
        // A second thread crashed while the first writes its report: let it wait.
        Sleep(INFINITE);
    }
    Report(info, "unhandled exception");
    WriteDump(info);
    Log("[crash] process ends\n");
    LogClose();
    TerminateProcess(GetCurrentProcess(), info && info->ExceptionRecord ? info->ExceptionRecord->ExceptionCode : 3);
    return EXCEPTION_EXECUTE_HANDLER;
}

// A fatal condition without an exception record: raise one so the dump has a context.
void FatalNoException(const char* what)
{
    if (InterlockedExchange(&gCrashing, 1) != 0)
        Sleep(INFINITE);
    Report(NULL, what);
    __try
    {
        RaiseException(0xE0000001, EXCEPTION_NONCONTINUABLE, 0, NULL);
    }
    __except (WriteDump(GetExceptionInformation()), EXCEPTION_EXECUTE_HANDLER)
    {
    }
    Log("[crash] process ends\n");
    LogClose();
    TerminateProcess(GetCurrentProcess(), 3);
}

void __cdecl PureCall()
{
    FatalNoException("pure virtual function call");
}

void __cdecl InvalidParameter(const wchar_t* expr, const wchar_t* func, const wchar_t* file,
                              unsigned int line, uintptr_t)
{
    char e[256] = "", f[256] = "", fl[260] = "";
    if (expr)
        WideCharToMultiByte(CP_UTF8, 0, expr, -1, e, sizeof(e), NULL, NULL);
    if (func)
        WideCharToMultiByte(CP_UTF8, 0, func, -1, f, sizeof(f), NULL, NULL);
    if (file)
        WideCharToMultiByte(CP_UTF8, 0, file, -1, fl, sizeof(fl), NULL, NULL);
    Logf("[crash] CRT invalid parameter: %s in %s (%s:%u)\n", e, f, fl, line);
    FatalNoException("CRT invalid parameter");
}

void __cdecl AbortSignal(int)
{
    FatalNoException("abort()");
}

// ---------------------------------------------------------------------------------------------
// Game asserts without a debugger.  xcore / EA asserts end in DebugBreak() (the console build
// stops in the attached debugger).  On PC with no debugger the breakpoint is reported (address,
// stack for the first few hits of each site) and execution continues after the int3, as a
// debugger's "go" would; with a debugger attached Windows hands it the break as usual.  Installed
// as a vectored handler from a library-level static initializer so asserts in the game's own
// dynamic initializers (before main) are covered; those are logged once the log is open.
// ---------------------------------------------------------------------------------------------

struct BreakSite
{
    ULONG_PTR address;
    ULONG_PTR caller;   // return address on the stack at the break (the assert's site for DebugBreak())
    LONG hits;
};
enum { kMaxBreakSites = 256, kStacksPerSite = 2 };
BreakSite gBreakSites[kMaxBreakSites];
volatile LONG gBreakSiteCount = 0;
volatile LONG gLogReady = 0;

LONG WINAPI BreakpointHandler(EXCEPTION_POINTERS* info)
{
    if (!info || !info->ExceptionRecord || info->ExceptionRecord->ExceptionCode != EXCEPTION_BREAKPOINT ||
        IsDebuggerPresent())
        return EXCEPTION_CONTINUE_SEARCH;
    const ULONG_PTR at = (ULONG_PTR)info->ExceptionRecord->ExceptionAddress;
    // DebugBreak() is one function for every assert: the site is its return address.
    ULONG_PTR caller = 0;
#if defined(_M_IX86) || defined(__i386__)
    if (info->ContextRecord)
        caller = *(const ULONG_PTR*)info->ContextRecord->Esp;
#endif
    const ULONG_PTR site = caller ? caller : at;
    LONG hits = 0;
    LONG n = gBreakSiteCount;
    int i = 0;
    for (; i < n && i < kMaxBreakSites; ++i)
        if (gBreakSites[i].caller == site)
            break;
    if (i == n && n < kMaxBreakSites)
    {
        i = InterlockedIncrement(&gBreakSiteCount) - 1;
        if (i < kMaxBreakSites)
        {
            gBreakSites[i].address = at;
            gBreakSites[i].caller = site;
        }
    }
    if (i < kMaxBreakSites)
        hits = InterlockedIncrement(&gBreakSites[i].hits);
    if (gLogReady && hits <= kStacksPerSite)
    {
        char where[1024];
        InitSymbols();
        DescribeAddress((DWORD64)site, where, sizeof(where));
        Logf("[assert] DebugBreak (game assert) without a debugger at %s, hit %ld; continuing\n", where, hits);
#if defined(_M_IX86) || defined(__i386__)
        // The game is built without frame pointers: list the words on the stack that point into
        // the executable's code (probable return addresses, the callers of the assert).
        if (info->ContextRecord)
        {
            const HMODULE exe = GetModuleHandleW(NULL);
            const IMAGE_NT_HEADERS* nt = (const IMAGE_NT_HEADERS*)((const char*)exe + ((const IMAGE_DOS_HEADER*)exe)->e_lfanew);
            const ULONG_PTR lo = (ULONG_PTR)exe + nt->OptionalHeader.BaseOfCode;
            const ULONG_PTR hi = lo + nt->OptionalHeader.SizeOfCode;
            const ULONG_PTR* sp = (const ULONG_PTR*)info->ContextRecord->Esp + 1;
            NT_TIB* tib = (NT_TIB*)NtCurrentTeb();
            int shown = 0;
            for (int k = 0; k < 512 && shown < 10 && (const void*)(sp + k) < tib->StackBase; ++k)
            {
                if (sp[k] < lo || sp[k] >= hi)
                    continue;
                DescribeAddress((DWORD64)sp[k], where, sizeof(where));
                Logf("[assert]   ? %s\n", where);
                ++shown;
            }
        }
#endif
    }
#if defined(_M_IX86) || defined(__i386__)
    // The exception address is the int3 itself: continue after it.
    if (info->ContextRecord && info->ContextRecord->Eip == (DWORD)at && *(const unsigned char*)at == 0xCC)
        info->ContextRecord->Eip += 1;
#elif defined(_M_X64) || defined(__x86_64__)
    if (info->ContextRecord && info->ContextRecord->Rip == (DWORD64)at && *(const unsigned char*)at == 0xCC)
        info->ContextRecord->Rip += 1;
#endif
    return EXCEPTION_CONTINUE_EXECUTION;
}

struct BreakpointHandlerInstaller
{
    BreakpointHandlerInstaller() { AddVectoredExceptionHandler(0, BreakpointHandler); }
};

} // namespace

#pragma warning(disable : 4073)
#pragma init_seg(lib)
static BreakpointHandlerInstaller gBreakpointHandlerInstaller;

void CrashInstall(const char* dumpDir)
{
    gLogReady = 1;
    {
        const LONG n = gBreakSiteCount < kMaxBreakSites ? gBreakSiteCount : kMaxBreakSites;
        for (LONG i = 0; i < n; ++i)
        {
            char where[1024];
            InitSymbols();
            DescribeAddress((DWORD64)(gBreakSites[i].caller ? gBreakSites[i].caller : gBreakSites[i].address), where, sizeof(where));
            Logf("[assert] before the log opened: DebugBreak at %s (%ld hits)\n", where, gBreakSites[i].hits);
        }
    }
    gDumpDir[0] = 0;
    if (dumpDir)
    {
        strncpy(gDumpDir, dumpDir, sizeof(gDumpDir) - 1);
        gDumpDir[sizeof(gDumpDir) - 1] = 0;
    }
    Help();   // load DbgHelp now, not inside a crashed process
    // The symbols (and the executable's PDB when it is there) are loaded by a background thread now: the
    // first game assert used to load them on the thread that hit it, a 1.2-2.7 s freeze when an audio
    // assert fired on the render thread in game (docs/perf_profile.md round 4). SK8_SYMBOL_PRELOAD=0: off.
    {
        char v[8] = "";
        const DWORD len = GetEnvironmentVariableA("SK8_SYMBOL_PRELOAD", v, sizeof(v));
        if (len == 0 || v[0] != '0')
        {
            HANDLE t = CreateThread(NULL, 0, PreloadSymbols, NULL, 0, NULL);
            if (t)
                CloseHandle(t);
        }
    }
    SetUnhandledExceptionFilter(UnhandledFilter);
    _set_purecall_handler(PureCall);
    _set_invalid_parameter_handler(InvalidParameter);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    signal(SIGABRT, AbortSignal);
    // Room for the handler when the stack overflows.
    ULONG guarantee = 64 * 1024;
    SetThreadStackGuarantee(&guarantee);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
}

void CrashLogStack(const char* what)
{
    Report(NULL, what);
}

void CrashDescribeAddress(const void* address, char* out, unsigned outSize)
{
    InitSymbols();
    DescribeAddress((DWORD64)(ULONG_PTR)address, out, outSize);
}

namespace {

// A suspended thread's stack is copied into this buffer: nothing allocates or takes a lock while the
// thread is suspended (it may hold the heap, DbgHelp's or the log's lock); the walk then reads the copy.
enum { kStackCopyBytes = 256 * 1024 };
unsigned char gStackCopy[kStackCopyBytes];
ULONG_PTR gStackCopyBase = 0;
SIZE_T gStackCopyLen = 0;

BOOL CALLBACK ReadCopiedStack(HANDLE process, DWORD64 base, PVOID buffer, DWORD size, LPDWORD read)
{
    // A 32-bit DbgHelp may hand addresses above 2 GB sign-extended: compare in pointer width, without
    // overflow.
    const ULONG_PTR a = (ULONG_PTR)base;
    if (a >= gStackCopyBase && a - gStackCopyBase <= gStackCopyLen && size <= gStackCopyLen - (a - gStackCopyBase))
    {
        memcpy(buffer, gStackCopy + (a - gStackCopyBase), size);
        if (read)
            *read = size;
        return TRUE;
    }
    SIZE_T got = 0;
    const BOOL ok = ReadProcessMemory(process, (LPCVOID)a, buffer, size, &got);
    if (read)
        *read = (DWORD)got;
    return ok && got == size;
}

// Copies as much of the stack from sp up as is readable (page by page) into gStackCopy.
void CopyStack(ULONG_PTR sp)
{
    gStackCopyBase = sp;
    gStackCopyLen = 0;
    while (gStackCopyLen < kStackCopyBytes)
    {
        const SIZE_T pageLeft = 4096 - ((sp + gStackCopyLen) & 4095);
        const SIZE_T want = pageLeft < kStackCopyBytes - gStackCopyLen ? pageLeft : kStackCopyBytes - gStackCopyLen;
        SIZE_T got = 0;
        if (!ReadProcessMemory(GetCurrentProcess(), (const void*)(sp + gStackCopyLen), gStackCopy + gStackCopyLen, want,
                               &got) ||
            got == 0)
            break;
        gStackCopyLen += got;
    }
}

volatile LONG gDumpAllBusy = 0;   // CrashDumpAllThreads runs (one at a time)

} // namespace

void CrashDumpAllThreads(const char* why)
{
    if (gCrashing || InterlockedExchange(&gDumpAllBusy, 1) != 0)
        return;
    InitSymbols();
    Logf("\n[hang] %s: all threads (stack walk, then code addresses found on the stack)\n", why);
    const DWORD self = GetCurrentThreadId();
    const DWORD pid = GetCurrentProcessId();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE)
    {
        InterlockedExchange(&gDumpAllBusy, 0);
        return;
    }
    const HMODULE exe = GetModuleHandleW(NULL);
    const IMAGE_NT_HEADERS* nt = (const IMAGE_NT_HEADERS*)((const char*)exe + ((const IMAGE_DOS_HEADER*)exe)->e_lfanew);
    const ULONG_PTR lo = (ULONG_PTR)exe + nt->OptionalHeader.BaseOfCode;
    const ULONG_PTR hi = lo + nt->OptionalHeader.SizeOfCode;
    typedef HRESULT(WINAPI * GetThreadDescriptionFn)(HANDLE, PWSTR*);
    static GetThreadDescriptionFn get =
        (GetThreadDescriptionFn)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetThreadDescription");
    THREADENTRY32 te;
    te.dwSize = sizeof(te);
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te))
    {
        if (te.th32OwnerProcessID != pid || te.th32ThreadID == self)
            continue;
        HANDLE th = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
        if (!th)
            continue;
        char name[128] = "";
        PWSTR wname = NULL;
        if (get && SUCCEEDED(get(th, &wname)) && wname)
        {
            WideCharToMultiByte(CP_UTF8, 0, wname, -1, name, sizeof(name), NULL, NULL);
            LocalFree(wname);
        }
        // Suspended only for GetThreadContext and the stack copy.
        CONTEXT c;
        memset(&c, 0, sizeof(c));
        c.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
        bool have = false;
        if (SuspendThread(th) != (DWORD)-1)
        {
            if (GetThreadContext(th, &c))
            {
                have = true;
#if defined(_M_IX86) || defined(__i386__)
                CopyStack(c.Esp);
#else
                CopyStack((ULONG_PTR)c.Rsp);
#endif
            }
            ResumeThread(th);
        }
        if (have)
        {
#if defined(_M_IX86) || defined(__i386__)
            const ULONG_PTR ip = c.Eip;
#else
            const ULONG_PTR ip = (ULONG_PTR)c.Rip;
#endif
            char where[1024];
            DescribeAddress((DWORD64)ip, where, sizeof(where));
            Logf("[hang] thread %lu \"%s\" at %s\n", te.th32ThreadID, name, where);
            {
                SymGuard guard;
                DbgHelp& h = Help();
                if (h.StackWalk64)
                {
                    STACKFRAME64 frame;
                    memset(&frame, 0, sizeof(frame));
#if defined(_M_IX86) || defined(__i386__)
                    const DWORD machine = IMAGE_FILE_MACHINE_I386;
                    frame.AddrPC.Offset = c.Eip;
                    frame.AddrFrame.Offset = c.Ebp;
                    frame.AddrStack.Offset = c.Esp;
#else
                    const DWORD machine = IMAGE_FILE_MACHINE_AMD64;
                    frame.AddrPC.Offset = c.Rip;
                    frame.AddrFrame.Offset = c.Rbp;
                    frame.AddrStack.Offset = c.Rsp;
#endif
                    frame.AddrPC.Mode = AddrModeFlat;
                    frame.AddrFrame.Mode = AddrModeFlat;
                    frame.AddrStack.Mode = AddrModeFlat;
                    CONTEXT wc = c;
                    for (int i = 0; i < 32; ++i)
                    {
                        if (!h.StackWalk64(machine, GetCurrentProcess(), th, &frame, &wc, ReadCopiedStack,
                                           h.SymFunctionTableAccess64, h.SymGetModuleBase64, NULL) ||
                            !frame.AddrPC.Offset)
                            break;
                        if (i == 0)
                            continue;   // the instruction pointer, logged above
                        DescribeAddress(frame.AddrPC.Offset, where, sizeof(where));
                        Logf("[hang]   #%02d %s\n", i, where);
                    }
                }
            }
            // No frame pointers in the game: also the code addresses on the stack (probable callers).
            int shown = 0;
            for (SIZE_T k = 0; k + sizeof(ULONG_PTR) <= gStackCopyLen && shown < 24; k += sizeof(ULONG_PTR))
            {
                ULONG_PTR w;
                memcpy(&w, gStackCopy + k, sizeof(w));
                if (w < lo || w >= hi)
                    continue;
                DescribeAddress((DWORD64)w, where, sizeof(where));
                Logf("[hang]     ? %s\n", where);
                ++shown;
            }
        }
        CloseHandle(th);
    }
    CloseHandle(snap);
    InterlockedExchange(&gDumpAllBusy, 0);
}

void CrashWriteDump(const char* why)
{
    static volatile LONG busy = 0;
    if (gCrashing || InterlockedExchange(&busy, 1) != 0)
        return;
    Logf("[hang] writing a minidump of every thread (%s)\n", why);
    // A context for this thread from a raised exception; MiniDumpWriteDump suspends the other threads
    // and records their contexts and stacks.
    __try
    {
        RaiseException(0xE0000002, 0, 0, NULL);
    }
    __except (WriteDump(GetExceptionInformation(), "hang"), EXCEPTION_EXECUTE_HANDLER)
    {
    }
    InterlockedExchange(&busy, 0);
}

namespace {

DWORD WINAPI HangReportThread(LPVOID param)
{
    const char* why = static_cast<const char*>(param);
    // The report must never take the game down: a fault while reading another thread's stack is
    // logged and the dump is still written.
    __try
    {
        CrashDumpAllThreads(why);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        Log("[hang] the thread list faulted; writing the minidump\n");
        InterlockedExchange(&gDumpAllBusy, 0);
    }
    CrashWriteDump(why);
    return 0;
}

} // namespace

void CrashReportHang(const char* why, unsigned timeoutMs)
{
    static char reason[256];
    static volatile LONG busy = 0;
    if (gCrashing || InterlockedExchange(&busy, 1) != 0)
        return;
    strncpy(reason, why ? why : "hang", sizeof(reason) - 1);
    reason[sizeof(reason) - 1] = 0;
    HANDLE t = CreateThread(NULL, 256 * 1024, HangReportThread, reason, 0, NULL);
    if (t)
    {
        if (WaitForSingleObject(t, timeoutMs) != WAIT_OBJECT_0)
            Logf("[hang] the hang report did not finish within %u ms\n", timeoutMs);
        CloseHandle(t);
    }
    InterlockedExchange(&busy, 0);
}

void CrashHandleException(void* exceptionPointers)
{
    UnhandledFilter(static_cast<EXCEPTION_POINTERS*>(exceptionPointers));
}

void HardExit(int code)
{
    Logf("[sk8pc] hard exit (%d)\n", code);
    LogClose();
    TerminateProcess(GetCurrentProcess(), (UINT)code);
}

} // namespace sk8pc

#endif // _WIN32 (POSIX: crash_posix.cpp)
