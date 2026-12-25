// log.cpp - the PC log sink (sk8pc/log.h).
#include "sk8pc/log.h"
#include "sk8pc/paths.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>

#if defined(_WIN32) || defined(SK8_POSIX)
#include <windows.h>   // POSIX: the compat layer's (port/compat/win32)
#endif

namespace sk8pc {

namespace {

std::mutex& Lock()
{
    static std::mutex m;
    return m;
}

char gPath[520];
bool gStdout = false;
bool gAtLineStart = true;

#if defined(_WIN32)
HANDLE gFile = INVALID_HANDLE_VALUE;

typedef void(WINAPI* OutputDebugStringAFn)(LPCSTR);
typedef void(WINAPI* OutputDebugStringWFn)(LPCWSTR);
OutputDebugStringAFn gRealOutputDebugStringA = &::OutputDebugStringA;
OutputDebugStringWFn gRealOutputDebugStringW = &::OutputDebugStringW;
#else
FILE* gFile = NULL;
#endif

void WriteRaw(const char* text, size_t n)
{
    if (n == 0)
        return;
#if defined(_WIN32)
    if (gFile != INVALID_HANDLE_VALUE)
    {
        DWORD written = 0;
        WriteFile(gFile, text, (DWORD)n, &written, NULL);
    }
#else
    if (gFile)
    {
        fwrite(text, 1, n, gFile);
        fflush(gFile);
    }
#endif
    if (gStdout)
    {
        fwrite(text, 1, n, stdout);
        fflush(stdout);
    }
}

// Writes the message, prefixing each new line with the time since start (seconds) so a log
// shows where boot stalls.
void WriteMessage(const char* text)
{
    static const unsigned long long start = [] {
#if defined(_WIN32) || defined(SK8_POSIX)
        return (unsigned long long)GetTickCount64();
#else
        return 0ull;
#endif
    }();
    const char* p = text;
    while (*p)
    {
        if (gAtLineStart)
        {
            char stamp[32];
#if defined(_WIN32) || defined(SK8_POSIX)
            const unsigned long long ms = GetTickCount64() - start;
#else
            const unsigned long long ms = 0;
#endif
            int k = snprintf(stamp, sizeof(stamp), "%5llu.%03llu ", ms / 1000, ms % 1000);
            WriteRaw(stamp, (size_t)k);
            gAtLineStart = false;
        }
        const char* nl = strchr(p, '\n');
        if (!nl)
        {
            WriteRaw(p, strlen(p));
            break;
        }
        WriteRaw(p, (size_t)(nl - p + 1));
        gAtLineStart = true;
        p = nl + 1;
    }
}

#if defined(_WIN32)
void WINAPI HookOutputDebugStringA(LPCSTR text)
{
    if (!text)
        return;
    {
        std::lock_guard<std::mutex> lock(Lock());
        WriteMessage(text);
    }
    if (IsDebuggerPresent())
        gRealOutputDebugStringA(text);
}

void WINAPI HookOutputDebugStringW(LPCWSTR text)
{
    if (!text)
        return;
    char utf8[4096];
    int n = WideCharToMultiByte(CP_UTF8, 0, text, -1, utf8, sizeof(utf8) - 1, NULL, NULL);
    if (n <= 0)
        utf8[0] = 0;
    utf8[sizeof(utf8) - 1] = 0;
    {
        std::lock_guard<std::mutex> lock(Lock());
        WriteMessage(utf8);
    }
    if (IsDebuggerPresent())
        gRealOutputDebugStringW(text);
}

// Rewrites the import address table entries of one module that point at the given kernel32
// function (any DLL name: kernel32.dll or the api-ms-win-core-debug-* set).
void PatchImports(HMODULE module, const char* name, void* replacement)
{
    BYTE* base = (BYTE*)module;
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress)
        return;
    for (IMAGE_IMPORT_DESCRIPTOR* imp = (IMAGE_IMPORT_DESCRIPTOR*)(base + dir.VirtualAddress);
         imp->Name; ++imp)
    {
        if (!imp->OriginalFirstThunk)
            continue;
        IMAGE_THUNK_DATA* names = (IMAGE_THUNK_DATA*)(base + imp->OriginalFirstThunk);
        IMAGE_THUNK_DATA* funcs = (IMAGE_THUNK_DATA*)(base + imp->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++funcs)
        {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal))
                continue;
            IMAGE_IMPORT_BY_NAME* ibn = (IMAGE_IMPORT_BY_NAME*)(base + names->u1.AddressOfData);
            if (strcmp((const char*)ibn->Name, name) != 0)
                continue;
            DWORD old = 0;
            if (VirtualProtect(&funcs->u1.Function, sizeof(funcs->u1.Function), PAGE_READWRITE, &old))
            {
                funcs->u1.Function = (ULONG_PTR)replacement;
                VirtualProtect(&funcs->u1.Function, sizeof(funcs->u1.Function), old, &old);
            }
        }
    }
}
#endif

} // namespace

#if defined(_WIN32)
// The previous run's log is kept as <name>_<yyyymmdd>_<hhmmss><ext> (its last write time) so every crash
// dump keeps its log; the oldest of those beyond kKeptLogs are deleted.
static void RotateLog(const wchar_t* path)
{
    const int kKeptLogs = 10;
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &fa) || (fa.nFileSizeLow == 0 && fa.nFileSizeHigh == 0))
        return;
    std::wstring p(path);
    const size_t slash = p.find_last_of(L"\/");
    const size_t dot = p.find_last_of(L'.');
    const bool hasExt = dot != std::wstring::npos && (slash == std::wstring::npos || dot > slash);
    const std::wstring stem = hasExt ? p.substr(0, dot) : p;
    const std::wstring ext = hasExt ? p.substr(dot) : L"";
    FILETIME local;
    SYSTEMTIME st;
    FileTimeToLocalFileTime(&fa.ftLastWriteTime, &local);
    FileTimeToSystemTime(&local, &st);
    wchar_t suffix[40];
    swprintf(suffix, 40, L"_%04u%02u%02u_%02u%02u%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    MoveFileExW(path, (stem + suffix + ext).c_str(), MOVEFILE_REPLACE_EXISTING);

    // Keep the newest kKeptLogs rotated logs (the names sort by time).
    std::vector<std::wstring> rotated;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((stem + L"_????????_??????" + ext).c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE)
    {
        do
            rotated.push_back(fd.cFileName);
        while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    std::sort(rotated.begin(), rotated.end());
    const std::wstring dir = slash != std::wstring::npos ? p.substr(0, slash + 1) : L"";
    for (size_t i = 0; i + kKeptLogs < rotated.size(); ++i)
        DeleteFileW((dir + rotated[i]).c_str());
}
#endif

bool LogOpen(const char* path, bool mirrorToStdout)
{
    std::lock_guard<std::mutex> lock(Lock());
    gStdout = mirrorToStdout;
    gPath[0] = 0;
    if (!path || !path[0])
        return true;
    CreateParentDirectories(path);
#if defined(_WIN32)
    wchar_t wide[520];
    if (!Utf8ToWide(path, wide, 520))
        return false;
    RotateLog(wide);
    gFile = CreateFileW(wide, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                        NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (gFile == INVALID_HANDLE_VALUE)
        return false;
#else
    gFile = fopen(path, "wb");
    if (!gFile)
        return false;
#endif
    strncpy(gPath, path, sizeof(gPath) - 1);
    return true;
}

bool ScriptTrace()
{
    static const bool on = getenv("SK8_TRACE_SCRIPTS") != NULL;
    return on;
}

void LogClose()
{
    std::lock_guard<std::mutex> lock(Lock());
#if defined(_WIN32)
    if (gFile != INVALID_HANDLE_VALUE)
    {
        FlushFileBuffers(gFile);
        CloseHandle(gFile);
        gFile = INVALID_HANDLE_VALUE;
    }
#else
    if (gFile)
        fclose(gFile);
    gFile = NULL;
#endif
}

void LogCaptureDebugOutput()
{
#if defined(_WIN32)
    // Only the executable imports: every game library is linked into it statically.
    HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    if (kernel)
    {
        if (FARPROC a = GetProcAddress(kernel, "OutputDebugStringA"))
            gRealOutputDebugStringA = (OutputDebugStringAFn)a;
        if (FARPROC w = GetProcAddress(kernel, "OutputDebugStringW"))
            gRealOutputDebugStringW = (OutputDebugStringWFn)w;
    }
    HMODULE exe = GetModuleHandleW(NULL);
    PatchImports(exe, "OutputDebugStringA", (void*)&HookOutputDebugStringA);
    PatchImports(exe, "OutputDebugStringW", (void*)&HookOutputDebugStringW);
#endif
}

void Log(const char* text)
{
    if (!text)
        return;
    {
        std::lock_guard<std::mutex> lock(Lock());
        WriteMessage(text);
    }
#if defined(_WIN32)
    if (IsDebuggerPresent())
        gRealOutputDebugStringA(text);
#endif
}

void LogV(const char* format, va_list args)
{
    char buf[4096];
    vsnprintf(buf, sizeof(buf), format, args);
    buf[sizeof(buf) - 1] = 0;
    Log(buf);
}

void Logf(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    LogV(format, args);
    va_end(args);
}

const char* LogPath()
{
    return gPath;
}

static std::atomic<long> gMemCounters[kMemCounterCount];

void MemCounterAdd(MemCounter counter, long delta)
{
    gMemCounters[counter].fetch_add(delta, std::memory_order_relaxed);
}

long MemCounterGet(MemCounter counter)
{
    return gMemCounters[counter].load(std::memory_order_relaxed);
}

} // namespace sk8pc
