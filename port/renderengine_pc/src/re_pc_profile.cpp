// re_pc_profile.cpp: a sampling profiler for the render thread (debug aid for game bring-up).
//
//   RE_PC_PROFILE=<seconds>   sample the thread that presents every ~1 ms; every <seconds> print the
//                             top functions on stderr (exclusive = where the thread was, inclusive =
//                             functions with a return address on its stack), then start over.
//
// While the target is suspended the sampler only reads its context and copies the top of its stack
// (no allocation, no locks: the target may hold the heap lock). Return addresses are found by
// scanning that copy for values inside the module's code that follow a call instruction (frame
// pointers are omitted at -O2, so there is no chain to follow); this over-counts a little (stale
// return addresses left on the stack) but ranks the hot paths. Symbols come from the PDB through
// dbghelp, resolved when printing.

#include "re_pc_core.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbghelp.h>
#include <tlhelp32.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace re_pc {

namespace {

struct SymbolInfo
{
    SYMBOL_INFO info;
    char more[512];
};

typedef BOOL(WINAPI *SymInitializeFn)(HANDLE, PCSTR, BOOL);
typedef DWORD(WINAPI *SymSetOptionsFn)(DWORD);
typedef BOOL(WINAPI *SymFromAddrFn)(HANDLE, DWORD64, PDWORD64, PSYMBOL_INFO);

struct Profiler
{
    HANDLE target = nullptr;
    uintptr_t codeBegin = 0, codeEnd = 0;
    uint32_t intervalMs = 0;
    std::unordered_map<uintptr_t, uint32_t> exclusive;
    std::unordered_map<uintptr_t, uint32_t> inclusiveAddr;  // return address -> samples
    std::unordered_map<uint64_t, uint32_t> leafCaller;      // (ip << 32 | innermost return address in the exe) -> samples
    uint32_t samples = 0;
    SymFromAddrFn symFromAddr = nullptr;
    std::unordered_map<uintptr_t, std::string> names;  // address -> function (start address cached by name)
};

Profiler g_prof;
std::atomic<bool> g_started{false};

bool FollowsCall(uintptr_t ret)
{
    if (ret < g_prof.codeBegin + 8 || ret >= g_prof.codeEnd)
        return false;
    const uint8_t *p = reinterpret_cast<const uint8_t *>(ret);
    if (p[-5] == 0xE8)                                // call rel32
        return true;
    if (p[-2] == 0xFF && (p[-1] & 0x38) == 0x10)      // call r/m32 (register)
        return true;
    if (p[-3] == 0xFF && (p[-2] & 0x38) == 0x10)      // call [reg+disp8]
        return true;
    if (p[-6] == 0xFF && (p[-5] & 0x38) == 0x10)      // call [reg+disp32] / [disp32]
        return true;
    if (p[-7] == 0xFF && (p[-6] & 0x38) == 0x10)      // call [sib+disp32]
        return true;
    return false;
}

// "module!" prefix for addresses outside the executable (driver, d3d12, ntdll: their export names
// alone mislead).
std::string ModuleOf(uintptr_t a)
{
    if (a >= g_prof.codeBegin && a < g_prof.codeEnd)
        return std::string();
    HMODULE m = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(a), &m) ||
        m == nullptr)
        return "?!";
    char path[MAX_PATH];
    const DWORD n = GetModuleFileNameA(m, path, MAX_PATH);
    if (n == 0)
        return "?!";
    const char *base = path;
    for (const char *c = path; *c != 0; ++c)
        if (*c == '\\' || *c == '/')
            base = c + 1;
    return std::string(base) + "!";
}

std::string FunctionOf(uintptr_t a, uintptr_t *start)
{
    const std::string module = ModuleOf(a);
    SymbolInfo s;
    std::memset(&s, 0, sizeof(s));
    s.info.SizeOfStruct = sizeof(SYMBOL_INFO);
    s.info.MaxNameLen = sizeof(s.more);
    DWORD64 disp = 0;
    if (g_prof.symFromAddr != nullptr && g_prof.symFromAddr(GetCurrentProcess(), a, &disp, &s.info))
    {
        *start = static_cast<uintptr_t>(s.info.Address);
        return module + s.info.Name;
    }
    *start = a;
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%08X", static_cast<unsigned>(a));
    return module.empty() ? std::string(buf) : module;
}

void Report()
{
    std::unordered_map<std::string, uint32_t> excl, incl;
    for (const auto &e : g_prof.exclusive)
    {
        uintptr_t s;
        excl[FunctionOf(e.first, &s)] += e.second;
    }
    for (const auto &e : g_prof.inclusiveAddr)
    {
        uintptr_t s;
        incl[FunctionOf(e.first, &s)] += e.second;
    }
    auto top = [](const std::unordered_map<std::string, uint32_t> &m, const char *what, uint32_t total) {
        std::vector<std::pair<uint32_t, std::string>> v;
        for (const auto &e : m)
            v.emplace_back(e.second, e.first);
        std::sort(v.begin(), v.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
        std::fprintf(stderr, "re_pc profile: %s (%u samples)\n", what, total);
        for (size_t i = 0; i < v.size() && i < 40; ++i)
            std::fprintf(stderr, "  %5.1f%%  %s\n", 100.0 * v[i].first / std::max(1u, total), v[i].second.c_str());
    };
    top(excl, "exclusive", g_prof.samples);
    // Exclusive by module, and leaf <- innermost caller in the executable (who calls memcmp / the driver).
    std::unordered_map<std::string, uint32_t> modules, callers;
    for (const auto &e : g_prof.exclusive)
    {
        const std::string m = ModuleOf(e.first);
        modules[m.empty() ? std::string("sk8 (executable)") : m] += e.second;
    }
    for (const auto &e : g_prof.leafCaller)
    {
        uintptr_t s;
        const uintptr_t ip = static_cast<uintptr_t>(e.first >> 32), ret = static_cast<uintptr_t>(e.first & 0xFFFFFFFFu);
        std::string leaf = FunctionOf(ip, &s);
        callers[leaf + "  <-  " + (ret != 0 ? FunctionOf(ret, &s) : std::string("?"))] += e.second;
    }
    top(modules, "exclusive by module", g_prof.samples);
    // RE_PC_PROFILE_ADDRS=<n>: the n hottest exclusive addresses in the executable as RVAs (llvm-symbolizer
    // --obj=sk8.exe <image base + rva> gives the source line).
    static const int addrs = std::getenv("RE_PC_PROFILE_ADDRS") != nullptr ? std::atoi(std::getenv("RE_PC_PROFILE_ADDRS")) : 0;
    if (addrs > 0)
    {
        const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        std::vector<std::pair<uint32_t, uintptr_t>> v;
        for (const auto &e : g_prof.exclusive)
            if (e.first >= g_prof.codeBegin && e.first < g_prof.codeEnd)
                v.emplace_back(e.second, e.first);
        std::sort(v.begin(), v.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
        std::fprintf(stderr, "re_pc profile: hottest addresses (rva)\n");
        for (size_t i = 0; i < v.size() && i < static_cast<size_t>(addrs); ++i)
        {
            uintptr_t s;
            const std::string f = FunctionOf(v[i].second, &s);
            std::fprintf(stderr, "  %5.2f%%  rva 0x%08X  %s+0x%X\n", 100.0 * v[i].first / std::max(1u, g_prof.samples),
                         static_cast<unsigned>(v[i].second - base), f.c_str(), static_cast<unsigned>(v[i].second - s));
        }
    }
    top(callers, "exclusive leaf <- innermost caller", g_prof.samples);
    top(incl, "inclusive (return addresses on the stack)", g_prof.samples);
}

DWORD WINAPI SamplerThread(void *)
{
    static uint8_t stackCopy[64 * 1024];
    std::vector<uintptr_t> seen;
    seen.reserve(256);
    DWORD last = GetTickCount();
    for (;;)
    {
        Sleep(1);
        if (SuspendThread(g_prof.target) == static_cast<DWORD>(-1))
            return 0;
        CONTEXT c;
        std::memset(&c, 0, sizeof(c));
        c.ContextFlags = CONTEXT_CONTROL;
        size_t copied = 0;
        uintptr_t ip = 0;
        if (GetThreadContext(g_prof.target, &c))
        {
#if defined(_M_IX86) || defined(__i386__)
            ip = c.Eip;
            const uintptr_t sp = c.Esp;
#else
            ip = static_cast<uintptr_t>(c.Rip);
            const uintptr_t sp = static_cast<uintptr_t>(c.Rsp);
#endif
            // Copy the top of the stack while the thread stands still (stops at the stack's end).
            MEMORY_BASIC_INFORMATION mbi;
            if (VirtualQuery(reinterpret_cast<void *>(sp), &mbi, sizeof(mbi)) != 0)
            {
                const uintptr_t end = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
                copied = std::min<size_t>(sizeof(stackCopy), end - sp);
                std::memcpy(stackCopy, reinterpret_cast<void *>(sp), copied);
            }
        }
        ResumeThread(g_prof.target);
        if (ip == 0)
            continue;

        ++g_prof.samples;
        ++g_prof.exclusive[ip];
        seen.clear();
        const uintptr_t *words = reinterpret_cast<const uintptr_t *>(stackCopy);
        for (size_t i = 0; i < copied / sizeof(uintptr_t) && seen.size() < 200; ++i)
        {
            const uintptr_t v = words[i];
            if (FollowsCall(v) && std::find(seen.begin(), seen.end(), v) == seen.end())
                seen.push_back(v);
        }
        for (uintptr_t v : seen)
            ++g_prof.inclusiveAddr[v];
        ++g_prof.leafCaller[(static_cast<uint64_t>(ip) << 32) | (seen.empty() ? 0u : static_cast<uint32_t>(seen[0]))];

        if (GetTickCount() - last >= g_prof.intervalMs)
        {
            Report();
            g_prof.exclusive.clear();
            g_prof.inclusiveAddr.clear();
            g_prof.leafCaller.clear();
            g_prof.samples = 0;
            last = GetTickCount();
        }
    }
}

} // namespace

void ProfileRenderThreadIfRequested()
{
    if (g_started.load(std::memory_order_relaxed))
        return;
    g_started = true;
    const char *env = std::getenv("RE_PC_PROFILE");
    if (env == nullptr || std::atoi(env) <= 0)
        return;
    g_prof.intervalMs = static_cast<uint32_t>(std::atoi(env)) * 1000u;

    HMODULE exe = GetModuleHandleW(nullptr);
    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(exe);
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS *>(reinterpret_cast<const uint8_t *>(exe) + dos->e_lfanew);
    g_prof.codeBegin = reinterpret_cast<uintptr_t>(exe) + nt->OptionalHeader.BaseOfCode;
    g_prof.codeEnd = g_prof.codeBegin + nt->OptionalHeader.SizeOfCode;

    HMODULE dbghelp = LoadLibraryW(L"dbghelp.dll");
    if (dbghelp != nullptr)
    {
        auto symSetOptions = reinterpret_cast<SymSetOptionsFn>(GetProcAddress(dbghelp, "SymSetOptions"));
        auto symInitialize = reinterpret_cast<SymInitializeFn>(GetProcAddress(dbghelp, "SymInitialize"));
        g_prof.symFromAddr = reinterpret_cast<SymFromAddrFn>(GetProcAddress(dbghelp, "SymFromAddr"));
        if (symSetOptions != nullptr)
            symSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
        // The crash handler may have initialised dbghelp for this process already; a second call fails
        // harmlessly.
        if (symInitialize != nullptr)
            symInitialize(GetCurrentProcess(), nullptr, TRUE);
    }

    // RE_PC_PROFILE_TARGET=main: the process's first thread (the game's main loop) instead of the render thread.
    const char *which = std::getenv("RE_PC_PROFILE_TARGET");
    DWORD targetId = GetCurrentThreadId();
    if (which != nullptr && std::strcmp(which, "main") == 0)
    {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        THREADENTRY32 te;
        te.dwSize = sizeof(te);
        ULONGLONG earliest = ~0ull;
        for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te))
        {
            if (te.th32OwnerProcessID != GetCurrentProcessId())
                continue;
            HANDLE th = OpenThread(THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
            FILETIME created, exited, kernel, user;
            if (th != nullptr && GetThreadTimes(th, &created, &exited, &kernel, &user))
            {
                const ULONGLONG c = (static_cast<ULONGLONG>(created.dwHighDateTime) << 32) | created.dwLowDateTime;
                if (c < earliest)
                {
                    earliest = c;
                    targetId = te.th32ThreadID;
                }
            }
            if (th != nullptr)
                CloseHandle(th);
        }
        CloseHandle(snap);
    }
    g_prof.target = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, targetId);
    HANDLE t = CreateThread(nullptr, 0, SamplerThread, nullptr, 0, nullptr);
    if (t != nullptr)
    {
        SetThreadPriority(t, THREAD_PRIORITY_HIGHEST);
        CloseHandle(t);
    }
    std::fprintf(stderr, "re_pc: profiling the render thread, report every %u s\n", g_prof.intervalMs / 1000u);
}

} // namespace re_pc

#else
namespace re_pc {
void ProfileRenderThreadIfRequested() {}
} // namespace re_pc
#endif
