// xmemory.cpp - Xbox memory API family on PC (declared in port/xdk_shim/xbox.h).
//
// XPhysicalAlloc*: the console returns physically contiguous, GPU-addressable memory.  Here it
// is ordinary committed virtual memory; the ranges are recorded so Sk8IsPhysicalAddress() can
// answer the question the console code asked with `ptr & 0x80000000` (lock-free for readers).
// XMemAlloc/XMemFree: heap or "physical" depending on the attribute word.
// XMemCpy*/XMemSet*: plain copies.
#include <xbox.h>
#include "sk8pc/stub.h"

#include <atomic>
#include <cstdlib>
#include <cstring>
#include <mutex>

#if !defined(_WIN32)
#include <sys/mman.h>
#endif

namespace
{
    // The game makes a handful of long-lived physical allocations (the XAllocator heaps,
    // RenderWare's contiguous allocator, stomp-detect blocks in debug set-ups).  The table is a
    // fixed array so that Sk8IsPhysicalAddress(), which the allocator asks on every free, reads
    // it without taking a lock: a slot is live while its size is nonzero.
    enum { kMaxRanges = 4096 };

    struct Range
    {
        std::atomic<uintptr_t> base;
        std::atomic<size_t>    size;      // size asked for; 0 = free slot
        size_t                 reserved;  // size obtained from the OS
        void*                  osBase;    // address returned by the OS (differs when over-aligned)
    };

    Range                gRanges[kMaxRanges];
    std::atomic<size_t>  gHighWater{ 0 };   // slots [0, gHighWater) may be live
    std::mutex           gLock;             // writers only

    size_t AlignmentFromSelector(ULONG_PTR ulAlignment)
    {
        // The XDK accepts 0 (4 KB default) or a byte count (power of two).
        size_t a = ulAlignment ? static_cast<size_t>(ulAlignment) : 4096;
        if (a < 4096)
            a = 4096;                       // page granular like the console
        return a;
    }

    void* OsAlloc(size_t bytes)
    {
#if defined(_WIN32)
        return VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
#else
        void* p = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        return p == MAP_FAILED ? nullptr : p;
#endif
    }

    void OsFree(void* p, size_t bytes)
    {
#if defined(_WIN32)
        (void)bytes;
        VirtualFree(p, 0, MEM_RELEASE);
#else
        munmap(p, bytes);
#endif
    }

    void* PhysicalAlloc(size_t size, size_t alignment)
    {
        if (size == 0)
            return nullptr;
        // Over-allocate when the alignment exceeds what the OS guarantees (64 KB on Windows,
        // one page elsewhere).
        const size_t osGranularity =
#if defined(_WIN32)
            65536;
#else
            4096;
#endif
        const size_t extra = alignment > osGranularity ? alignment : 0;
        const size_t reserved = size + extra;
        if (reserved < size)
            return nullptr;
        void* os = OsAlloc(reserved);
        if (!os)
            return nullptr;
        uintptr_t base = reinterpret_cast<uintptr_t>(os);
        if (extra)
            base = (base + alignment - 1) & ~(static_cast<uintptr_t>(alignment) - 1);

        std::lock_guard<std::mutex> guard(gLock);
        const size_t high = gHighWater.load(std::memory_order_relaxed);
        size_t slot = high;
        for (size_t i = 0; i < high; ++i)
        {
            if (gRanges[i].size.load(std::memory_order_relaxed) == 0)
            {
                slot = i;
                break;
            }
        }
        if (slot == kMaxRanges)
        {
            OsFree(os, reserved);
            SK8_STUB_MSG("physical range table full");
            return nullptr;
        }
        gRanges[slot].reserved = reserved;
        gRanges[slot].osBase = os;
        gRanges[slot].base.store(base, std::memory_order_relaxed);
        gRanges[slot].size.store(size, std::memory_order_release);
        if (slot == high)
            gHighWater.store(high + 1, std::memory_order_release);
        return reinterpret_cast<void*>(base);
    }

    // Returns the slot of the range that starts at p, or -1.  Caller holds gLock.
    ptrdiff_t FindBase(const void* p)
    {
        const uintptr_t a = reinterpret_cast<uintptr_t>(p);
        const size_t high = gHighWater.load(std::memory_order_relaxed);
        for (size_t i = 0; i < high; ++i)
            if (gRanges[i].size.load(std::memory_order_relaxed) != 0 &&
                gRanges[i].base.load(std::memory_order_relaxed) == a)
                return static_cast<ptrdiff_t>(i);
        return -1;
    }
}

extern "C" int Sk8IsPhysicalAddress(const void* p)
{
    const uintptr_t a = reinterpret_cast<uintptr_t>(p);
    const size_t high = gHighWater.load(std::memory_order_acquire);
    for (size_t i = 0; i < high; ++i)
    {
        const size_t size = gRanges[i].size.load(std::memory_order_acquire);
        if (size != 0 && a - gRanges[i].base.load(std::memory_order_relaxed) < size)
            return 1;
    }
    return 0;
}

extern "C" LPVOID WINAPI XPhysicalAlloc(SIZE_T dwSize, ULONG_PTR /*ulPhysicalAddress*/,
                                        ULONG_PTR ulAlignment, DWORD /*flProtect*/)
{
    // The requested physical address (MAXULONG_PTR = anywhere) and the protection
    // (write-combine, large pages) have no meaning on PC.
    return PhysicalAlloc(dwSize, AlignmentFromSelector(ulAlignment));
}

extern "C" LPVOID WINAPI XPhysicalAllocEx(SIZE_T dwSize, ULONG_PTR /*ulLowestAcceptableAddress*/,
                                          ULONG_PTR /*ulHighestAcceptableAddress*/,
                                          ULONG_PTR ulAlignment, DWORD /*flProtect*/)
{
    return PhysicalAlloc(dwSize, AlignmentFromSelector(ulAlignment));
}

extern "C" VOID WINAPI XPhysicalFree(LPVOID lpAddress)
{
    if (!lpAddress)
        return;
    void* os;
    size_t reserved;
    {
        std::lock_guard<std::mutex> guard(gLock);
        const ptrdiff_t i = FindBase(lpAddress);
        if (i < 0)
            return;
        os = gRanges[i].osBase;
        reserved = gRanges[i].reserved;
        gRanges[i].size.store(0, std::memory_order_release);
    }
    OsFree(os, reserved);
}

extern "C" SIZE_T WINAPI XPhysicalSize(LPVOID lpAddress)
{
    std::lock_guard<std::mutex> guard(gLock);
    const ptrdiff_t i = FindBase(lpAddress);
    return i < 0 ? 0 : gRanges[i].size.load(std::memory_order_relaxed);
}

extern "C" VOID WINAPI XPhysicalProtect(LPVOID /*lpAddress*/, SIZE_T /*dwSize*/, DWORD /*flNewProtect*/)
{
    // Console use: switching GPU memory between write-combined and cached.  Nothing to do.
}

extern "C" LPVOID WINAPI XMemAlloc(SIZE_T dwSize, DWORD dwAllocAttributes)
{
    const bool physical = (dwAllocAttributes >> 31) != 0;
    const bool zero = ((dwAllocAttributes >> 30) & 1) != 0;
    const unsigned alignSel = (dwAllocAttributes >> 24) & 0xF;
    if (physical)
    {
        // Fresh OS pages are already zero.
        return PhysicalAlloc(dwSize, alignSel ? (static_cast<size_t>(1) << alignSel) : 4096);
    }
    size_t alignment = alignSel ? (static_cast<size_t>(1) << alignSel) : 16;
    if (alignment < 16)
        alignment = 16;
#if defined(_WIN32)
    void* p = _aligned_malloc(dwSize ? dwSize : 1, alignment);
#else
    void* p = nullptr;
    if (posix_memalign(&p, alignment, dwSize ? dwSize : 1) != 0)
        p = nullptr;
#endif
    if (p && zero)
        std::memset(p, 0, dwSize);
    return p;
}

extern "C" VOID WINAPI XMemFree(PVOID pAddress, DWORD dwAllocAttributes)
{
    if (!pAddress)
        return;
    if ((dwAllocAttributes >> 31) != 0)
    {
        XPhysicalFree(pAddress);
        return;
    }
#if defined(_WIN32)
    _aligned_free(pAddress);
#else
    std::free(pAddress);
#endif
}

extern "C" SIZE_T WINAPI XMemSize(PVOID pAddress, DWORD dwAllocAttributes)
{
    if ((dwAllocAttributes >> 31) != 0)
        return XPhysicalSize(pAddress);
#if defined(_WIN32)
    const unsigned alignSel = (dwAllocAttributes >> 24) & 0xF;
    size_t alignment = alignSel ? (static_cast<size_t>(1) << alignSel) : 16;
    if (alignment < 16)
        alignment = 16;
    return pAddress ? _aligned_msize(pAddress, alignment, 0) : 0;
#else
    SK8_STUB_MSG("heap block size is not tracked on this host");
    return 0;
#endif
}

extern "C" PVOID WINAPI XMemCpy(PVOID dest, const VOID* src, SIZE_T count)
{
    return std::memcpy(dest, src, count);
}

extern "C" PVOID WINAPI XMemCpyStreaming(PVOID dest, const VOID* src, SIZE_T count)
{
    return std::memcpy(dest, src, count);
}

extern "C" PVOID WINAPI XMemCpyStreaming_Cached(PVOID dest, const VOID* src, SIZE_T count)
{
    return std::memcpy(dest, src, count);
}

extern "C" PVOID WINAPI XMemCpyStreaming_WriteCombined(PVOID dest, const VOID* src, SIZE_T count)
{
    return std::memcpy(dest, src, count);
}

extern "C" PVOID WINAPI XMemSet(PVOID dest, INT c, SIZE_T count)
{
    return std::memset(dest, c, count);
}

extern "C" PVOID WINAPI XMemSet128(PVOID dest, INT c, SIZE_T count)
{
    return std::memset(dest, c, count);
}
