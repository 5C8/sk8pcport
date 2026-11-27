// re_pc_memlog.cpp: process memory logging for leak hunting (debug aid).
//
//   RE_PC_MEMLOG=<seconds>     every <seconds> (checked at present) print the process's private bytes,
//                              committed private / mapped memory, the process heaps' committed bytes, the
//                              port-side byte counters (sk8pc::MemCounter) and the renderer's cache sizes.
//   RE_PC_MEMLOG_WALK=1        also walk the process heaps: the block sizes whose bytes grew most since
//                              the last sample (a leak shows as one size growing steadily).
//   RE_PC_MEMLOG_DUMP=<size>   with WALK: the first words of a few blocks of that size.
//   RE_PC_MEMLOG_TRACE=<size>  hook HeapAlloc / RtlAllocateHeap in every module's import table and print
//                              the probable callers (code addresses on the stack) of allocations of that
//                              size, sampled; RE_PC_MEMLOG_TRACE_OWN=1 keeps only sk8.exe / d3d12 / dxgi
//                              frames. Found the DRED growth (2026-11): 132-byte blocks from
//                              ID3D12GraphicsCommandList::ResourceBarrier through D3D12Core.

#include "re_pc_core.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>

#include "rhi/rhi_util.h"
#include "sk8pc/crash.h"
#include "sk8pc/log.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace re_pc {

namespace {

namespace memtrace
{
typedef LPVOID(WINAPI *HeapAllocFn)(HANDLE, DWORD, SIZE_T);
HeapAllocFn realAlloc = nullptr;
size_t traceSize = 0;
std::atomic<uint32_t> seen{0};
thread_local bool inside = false;
struct Range
{
    uintptr_t begin, end;
};
std::vector<Range> code;
std::mutex mutex;
constexpr int kDepth = 14;
struct Key
{
    uintptr_t a[kDepth];
    bool operator==(const Key &o) const { return std::memcmp(a, o.a, sizeof(a)) == 0; }
};
struct KeyHash
{
    size_t operator()(const Key &k) const { return size_t(rhi::HashBytes(k.a, sizeof(k.a))); }
};
std::unordered_map<Key, uint32_t, KeyHash> stacks;

bool IsCode(uintptr_t v)
{
    for (const Range &r : code)
        if (v >= r.begin && v < r.end)
            return true;
    return false;
}

void Record()
{
    Key k = {};
    int n = 0;
    const uintptr_t *sp = reinterpret_cast<const uintptr_t *>(&k);
    const NT_TIB *tib = reinterpret_cast<const NT_TIB *>(NtCurrentTeb());
    const uintptr_t *top = static_cast<const uintptr_t *>(tib->StackBase);
    for (int i = 0; i < 8192 && sp + i < top && n < kDepth; ++i)
        if (IsCode(sp[i]))
            k.a[n++] = sp[i];
    std::lock_guard<std::mutex> lock(mutex);
    ++stacks[k];
}

LPVOID WINAPI Hook(HANDLE heap, DWORD flags, SIZE_T bytes)
{
    LPVOID p = realAlloc(heap, flags, bytes);
    if (bytes == traceSize && !inside && (seen.fetch_add(1) & 15) == 0)
    {
        inside = true;
        Record();
        inside = false;
    }
    return p;
}

void Install(size_t size)
{
    traceSize = size;
    HMODULE ntdll = GetModuleHandleA("ntdll.dll");
    HMODULE k32 = GetModuleHandleA("kernel32.dll");
    void *targets[2] = {reinterpret_cast<void *>(GetProcAddress(ntdll, "RtlAllocateHeap")),
                        reinterpret_cast<void *>(GetProcAddress(k32, "HeapAlloc"))};
    realAlloc = reinterpret_cast<HeapAllocFn>(targets[0]);
    HMODULE mods[512];
    DWORD needed = 0;
    K32EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &needed);
    const DWORD count = needed / sizeof(HMODULE);
    for (DWORD m = 0; m < count && m < 512; ++m)
    {
        MODULEINFO mi = {};
        K32GetModuleInformation(GetCurrentProcess(), mods[m], &mi, sizeof(mi));
        char name[MAX_PATH] = {};
        K32GetModuleBaseNameA(GetCurrentProcess(), mods[m], name, sizeof(name));
        // Callers worth naming: not the heap / CRT plumbing.
        static const bool ownOnly = std::getenv("RE_PC_MEMLOG_TRACE_OWN") != nullptr;
        const bool own = _stricmp(name, "sk8.exe") == 0 || _strnicmp(name, "d3d12", 5) == 0 || _stricmp(name, "dxgi.dll") == 0;
        if (ownOnly ? own : (_stricmp(name, "ntdll.dll") != 0 && _stricmp(name, "kernelbase.dll") != 0 && _stricmp(name, "kernel32.dll") != 0 &&
            _stricmp(name, "ucrtbase.dll") != 0))
            code.push_back(Range{reinterpret_cast<uintptr_t>(mi.lpBaseOfDll), reinterpret_cast<uintptr_t>(mi.lpBaseOfDll) + mi.SizeOfImage});
        const uint8_t *base = reinterpret_cast<const uint8_t *>(mods[m]);
        const IMAGE_DOS_HEADER *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
        const IMAGE_NT_HEADERS *nt = reinterpret_cast<const IMAGE_NT_HEADERS *>(base + dos->e_lfanew);
        const IMAGE_DATA_DIRECTORY &dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        if (dir.VirtualAddress == 0)
            continue;
        for (const IMAGE_IMPORT_DESCRIPTOR *d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR *>(base + dir.VirtualAddress); d->Name != 0; ++d)
        {
            for (void **thunk = reinterpret_cast<void **>(const_cast<uint8_t *>(base) + d->FirstThunk); *thunk != nullptr; ++thunk)
            {
                if (*thunk != targets[0] && *thunk != targets[1])
                    continue;
                DWORD old = 0;
                if (VirtualProtect(thunk, sizeof(void *), PAGE_READWRITE, &old))
                {
                    *thunk = reinterpret_cast<void *>(&Hook);
                    VirtualProtect(thunk, sizeof(void *), old, &old);
                }
            }
        }
    }
}

void Report()
{
    std::vector<std::pair<uint32_t, Key>> top;
    {
        std::lock_guard<std::mutex> lock(mutex);
        for (const auto &e : stacks)
            top.push_back({e.second, e.first});
    }
    std::sort(top.begin(), top.end(), [](const auto &x, const auto &y) { return x.first > y.first; });
    for (size_t i = 0; i < top.size() && i < 4; ++i)
    {
        std::fprintf(stderr, "re_pc mem: %zu B allocations, stack %zu: %u samples\n", traceSize, i, top[i].first);
        for (int d = 0; d < kDepth && top[i].second.a[d] != 0; ++d)
        {
            char text[512];
            sk8pc::CrashDescribeAddress(reinterpret_cast<const void *>(top[i].second.a[d]), text, sizeof(text));
            std::fprintf(stderr, "re_pc mem:     %s\n", text);
        }
    }
}
} // namespace memtrace

} // namespace

bool MemLogDue()
{
    static const int every = std::getenv("RE_PC_MEMLOG") != nullptr ? std::atoi(std::getenv("RE_PC_MEMLOG")) : 0;
    if (every <= 0)
        return false;
    static uint64_t next = 0;
    const uint64_t now = GetTickCount64();
    if (now < next)
        return false;
    next = now + uint64_t(every) * 1000;
    return true;
}

void MemLogProcess(uint32_t frame)
{
    const uint64_t now = GetTickCount64();
    PROCESS_MEMORY_COUNTERS_EX pmc = {};
    pmc.cb = sizeof(pmc);
    K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&pmc), sizeof(pmc));
    // Committed private memory by region kind: heaps (process heaps' segments) vs the rest.
    HANDLE heaps[64];
    const DWORD nHeaps = GetProcessHeaps(64, heaps);
    SIZE_T heapCommit = 0;
    for (DWORD i = 0; i < nHeaps && i < 64; ++i)
    {
        HEAP_SUMMARY hs = {};
        hs.cb = sizeof(hs);
        if (HeapSummary(heaps[i], 0, &hs))
            heapCommit += hs.cbCommitted;
    }
    SIZE_T priv = 0, privRegions = 0, mapped = 0;
    MEMORY_BASIC_INFORMATION mbi;
    for (const char *p = nullptr; VirtualQuery(p, &mbi, sizeof(mbi)) == sizeof(mbi); p = static_cast<const char *>(mbi.BaseAddress) + mbi.RegionSize)
    {
        if (mbi.State == MEM_COMMIT && mbi.Type == MEM_PRIVATE)
        {
            priv += mbi.RegionSize;
            ++privRegions;
        }
        else if (mbi.State == MEM_COMMIT && mbi.Type == MEM_MAPPED)
            mapped += mbi.RegionSize;
        if (static_cast<const char *>(mbi.BaseAddress) + mbi.RegionSize < static_cast<const char *>(mbi.BaseAddress))
            break;
    }
    // RE_PC_MEMLOG_WALK=1: busy heap blocks by size, the sizes whose bytes grew most since the last sample.
    static const bool walkHeaps = std::getenv("RE_PC_MEMLOG_WALK") != nullptr && std::atoi(std::getenv("RE_PC_MEMLOG_WALK")) != 0;
    if (walkHeaps)
    {
        static std::unordered_map<size_t, size_t> previous;
        std::unordered_map<size_t, size_t> counts;
        // Nothing may allocate while a heap is locked (another thread holding the CRT heap could be waiting
        // for this one: a deadlock that froze a soak), so block sizes go into storage reserved beforehand.
        static std::vector<size_t> sizes;
        static std::vector<const void *> dumpBlocks;
        static const size_t dumpSize = std::getenv("RE_PC_MEMLOG_DUMP") != nullptr ? size_t(std::atol(std::getenv("RE_PC_MEMLOG_DUMP"))) : 0;
        for (DWORD i = 0; i < nHeaps && i < 64; ++i)
        {
            for (;;)
            {
                sizes.clear();
                dumpBlocks.clear();
                if (sizes.capacity() < (1u << 20))
                    sizes.reserve(1u << 20);
                dumpBlocks.reserve(8);
                if (!HeapLock(heaps[i]))
                    break;
                PROCESS_HEAP_ENTRY e = {};
                bool full = false;
                while (HeapWalk(heaps[i], &e))
                {
                    if ((e.wFlags & PROCESS_HEAP_ENTRY_BUSY) == 0)
                        continue;
                    if (sizes.size() == sizes.capacity())
                    {
                        full = true;
                        break;
                    }
                    sizes.push_back(e.cbData);
                    if (dumpSize != 0 && e.cbData == dumpSize && dumpBlocks.size() < dumpBlocks.capacity() && sizes.size() % 4096 == 1)
                        dumpBlocks.push_back(e.lpData);
                }
                HeapUnlock(heaps[i]);
                if (!full)
                    break;
                sizes.reserve(sizes.capacity() * 2);
            }
            for (size_t n : sizes)
                ++counts[n];
            for (const void *b : dumpBlocks)
            {
                const uint32_t *w = static_cast<const uint32_t *>(b);
                std::fprintf(stderr, "re_pc mem: block %p:", b);
                for (size_t k = 0; k < dumpSize / 4 && k < 40; ++k)
                    std::fprintf(stderr, " %08X", w[k]);
                std::fprintf(stderr, "\n");
            }
        }
        std::vector<std::pair<long long, size_t>> grew;
        for (const auto &c : counts)
        {
            auto it = previous.find(c.first);
            const long long d = (long long)c.second - (it != previous.end() ? (long long)it->second : 0);
            if (d != 0)
                grew.push_back({d * (long long)c.first, c.first});
        }
        for (const auto &p : previous)
            if (counts.find(p.first) == counts.end())
                grew.push_back({-(long long)p.second * (long long)p.first, p.first});
        std::sort(grew.begin(), grew.end(), [](const auto &x, const auto &y) { return x.first > y.first; });
        if (!previous.empty())
        {
            std::fprintf(stderr, "re_pc mem: heap growth by block size:");
            for (size_t i = 0; i < grew.size() && i < 12; ++i)
                std::fprintf(stderr, " %zu B x%+lld (%+lld KB, now %zu)", grew[i].second, grew[i].first / (long long)grew[i].second,
                             grew[i].first >> 10, counts[grew[i].second]);
            std::fprintf(stderr, "\n");
        }
        previous.swap(counts);
    }
    {
        static const size_t traceSize = std::getenv("RE_PC_MEMLOG_TRACE") != nullptr ? size_t(std::atol(std::getenv("RE_PC_MEMLOG_TRACE"))) : 0;
        static bool installed = false;
        if (traceSize != 0 && !installed)
        {
            installed = true;
            memtrace::Install(traceSize);
        }
        else if (traceSize != 0)
            memtrace::Report();
    }
    std::fprintf(stderr,
                 "re_pc mem: t %llu s frame %u: private %llu KB (committed private %llu KB in %llu regions, mapped %llu KB, "
                 "heaps %llu KB in %lu) | xma fifos %ld KB\n",
                 (unsigned long long)(now / 1000), frame, (unsigned long long)(pmc.PrivateUsage >> 10),
                 (unsigned long long)(priv >> 10), (unsigned long long)privRegions, (unsigned long long)(mapped >> 10),
                 (unsigned long long)(heapCommit >> 10), (unsigned long)nHeaps, sk8pc::MemCounterGet(sk8pc::kMemXmaFifo) >> 10);
}

} // namespace re_pc

#else

namespace re_pc {
bool MemLogDue() { return false; }
void MemLogProcess(uint32_t) {}
} // namespace re_pc

#endif
