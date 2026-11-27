// guardalloc_win32.cpp - page-guarded heap blocks (sk8pc/guardalloc.h).  Debug aid, off by default.
#include "sk8pc/guardalloc.h"
#include "sk8pc/log.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace sk8pc {

#if defined(_WIN32)

namespace {

const unsigned int kGuardAllocCheck = 0x6A4D6B47;   // "GkMj"
const size_t kPage = 4096;

enum Mode { kModeOff = 0, kModeOver = 1, kModeUnder = 2 };

struct State
{
    Mode mode;
    size_t minSize;
    size_t maxSize;
    char names[256];        // ';'-separated, lowercased
    size_t regionMB;

    char* base;             // reserved region (lazily, at the first guarded block)
    char* end;
    char* next;             // bump pointer: pages are never handed out twice
    bool reserveTried;
    bool fullLogged;
    unsigned long long blocks;
    unsigned long long frees;
};

State gState;
volatile LONG gInit = 0;      // 0 not read, 1 reading, 2 read
SRWLOCK gLock = SRWLOCK_INIT;

size_t EnvSize(const char* name, size_t fallback)
{
    char buf[64];
    const DWORD n = GetEnvironmentVariableA(name, buf, sizeof(buf));
    if (n == 0 || n >= sizeof(buf))
        return fallback;
    return (size_t)strtoul(buf, NULL, 0);
}

void ReadConfig()
{
    if (gInit == 2)
        return;
    if (InterlockedCompareExchange(&gInit, 1, 0) != 0)
    {
        while (gInit != 2)
            YieldProcessor();
        return;
    }

    char buf[64];
    const DWORD n = GetEnvironmentVariableA("SK8_GUARD_ALLOC", buf, sizeof(buf));
    gState.mode = kModeOff;
    if (n != 0 && n < sizeof(buf) && strcmp(buf, "0") != 0)
        gState.mode = (_stricmp(buf, "under") == 0) ? kModeUnder : kModeOver;

    gState.minSize = EnvSize("SK8_GUARD_ALLOC_MIN", 1);
    gState.maxSize = EnvSize("SK8_GUARD_ALLOC_MAX", 256 * 1024);
    gState.regionMB = EnvSize("SK8_GUARD_ALLOC_MB", 768);
    gState.names[0] = '\0';
    const DWORD nn = GetEnvironmentVariableA("SK8_GUARD_ALLOC_NAME", gState.names, sizeof(gState.names));
    if (nn >= sizeof(gState.names))
        gState.names[0] = '\0';
    for (char* c = gState.names; *c; ++c)
        if (*c >= 'A' && *c <= 'Z')
            *c = (char)(*c - 'A' + 'a');

    InterlockedExchange(&gInit, 2);
}

// Case-insensitive substring test.
bool Contains(const char* text, const char* needle, size_t needleLen)
{
    if (text == NULL || needleLen == 0)
        return false;
    for (; *text; ++text)
    {
        size_t i = 0;
        for (; i < needleLen; ++i)
        {
            char c = text[i];
            if (c == '\0')
                return false;
            if (c >= 'A' && c <= 'Z')
                c = (char)(c - 'A' + 'a');
            if (c != needle[i])
                break;
        }
        if (i == needleLen)
            return true;
    }
    return false;
}

bool NameMatches(const char* categoryName, const char* allocName)
{
    const char* p = gState.names;
    while (*p)
    {
        const char* e = strchr(p, ';');
        const size_t len = e ? (size_t)(e - p) : strlen(p);
        if (Contains(categoryName, p, len) || Contains(allocName, p, len))
            return true;
        if (e == NULL)
            break;
        p = e + 1;
    }
    return false;
}

// Reserves the region (the lock is held).
bool Reserve()
{
    if (gState.base != NULL)
        return true;
    if (gState.reserveTried)
        return false;
    gState.reserveTried = true;
    for (size_t mb = gState.regionMB; mb >= 16; mb /= 2)
    {
        void* p = VirtualAlloc(NULL, mb << 20, MEM_RESERVE, PAGE_NOACCESS);
        if (p != NULL)
        {
            gState.base = static_cast<char*>(p);
            gState.end = gState.base + (mb << 20);
            gState.next = gState.base;
            Logf("[guardalloc] SK8_GUARD_ALLOC=%s: %u MB reserved at %p..%p, requests %u..%u bytes%s%s\n",
                 gState.mode == kModeUnder ? "under" : "over", (unsigned)mb, gState.base, gState.end,
                 (unsigned)gState.minSize, (unsigned)gState.maxSize,
                 gState.names[0] ? ", names " : "", gState.names);
            return true;
        }
    }
    Log("[guardalloc] could not reserve a guard region; guarding is off\n");
    return false;
}

// The pages of a block: [first, last) (header page included).
void BlockPages(const void* p, size_t size, char** first, char** last)
{
    const uintptr_t a = reinterpret_cast<uintptr_t>(p);
    if (gState.mode == kModeUnder)
    {
        *first = reinterpret_cast<char*>((a & ~(kPage - 1)) - kPage);
        *last = reinterpret_cast<char*>((a + (size ? size : 1) + kPage - 1) & ~(kPage - 1));
    }
    else
    {
        *first = reinterpret_cast<char*>((a - kGuardAllocHeaderSize) & ~(kPage - 1));
        *last = reinterpret_cast<char*>((a + (size ? size : 1) + kPage - 1) & ~(kPage - 1));
    }
}

} // namespace

bool GuardAllocEnabled()
{
    ReadConfig();
    return gState.mode != kModeOff;
}

bool GuardAllocWants(size_t size, const char* categoryName, const char* allocName)
{
    ReadConfig();
    if (gState.mode == kModeOff)
        return false;
    if (size < gState.minSize || size > gState.maxSize)
        return false;
    if (gState.names[0] != '\0' && !NameMatches(categoryName, allocName))
        return false;
    return true;
}

void* GuardAlloc(size_t size, size_t align, unsigned int category, unsigned int flags)
{
    if (align < 16)
        align = 16;
    const size_t span = size ? size : 1;

    // Pages for the header and the block, and one never-committed page after them (over), or a
    // read-only header page in front of the block (under).
    size_t dataPages, totalPages, baseAlign;
    if (gState.mode == kModeUnder)
    {
        dataPages = (span + kPage - 1) / kPage;
        totalPages = 1 + dataPages + 1;          // header page, block, gap page before the next block's header
        baseAlign = align > kPage ? align : kPage;
    }
    else
    {
        dataPages = (span + (align - 1) + kGuardAllocHeaderSize + kPage - 1) / kPage;
        totalPages = dataPages + 1;
        baseAlign = kPage;
    }

    char* start;
    AcquireSRWLockExclusive(&gLock);
    if (!Reserve())
    {
        ReleaseSRWLockExclusive(&gLock);
        return NULL;
    }
    char* cursor = gState.next;
    if (gState.mode == kModeUnder)
    {
        // The block (one page in) must be aligned.
        uintptr_t blockAt = (reinterpret_cast<uintptr_t>(cursor) + kPage + baseAlign - 1) & ~(baseAlign - 1);
        cursor = reinterpret_cast<char*>(blockAt - kPage);
    }
    if (cursor + totalPages * kPage > gState.end || cursor + totalPages * kPage < cursor)
    {
        if (!gState.fullLogged)
        {
            gState.fullLogged = true;
            Logf("[guardalloc] region used up after %llu blocks (%llu freed); further blocks are not guarded\n",
                 gState.blocks, gState.frees);
        }
        ReleaseSRWLockExclusive(&gLock);
        return NULL;
    }
    start = cursor;
    gState.next = cursor + totalPages * kPage;
    ++gState.blocks;
    ReleaseSRWLockExclusive(&gLock);

    char* block;
    if (gState.mode == kModeUnder)
    {
        if (VirtualAlloc(start, (1 + dataPages) * kPage, MEM_COMMIT, PAGE_READWRITE) == NULL)
            return NULL;
        block = start + kPage;
    }
    else
    {
        if (VirtualAlloc(start, dataPages * kPage, MEM_COMMIT, PAGE_READWRITE) == NULL)
            return NULL;
        char* pagesEnd = start + dataPages * kPage;
        block = reinterpret_cast<char*>(reinterpret_cast<uintptr_t>(pagesEnd - span) & ~(align - 1));
    }

    GuardAllocHeader* header = reinterpret_cast<GuardAllocHeader*>(block - kGuardAllocHeaderSize);
    header->check = kGuardAllocCheck;
    header->size = (unsigned int)size;
    header->category = category;
    header->flags = flags;

    if (gState.mode == kModeUnder)
    {
        DWORD old;
        VirtualProtect(start, kPage, PAGE_READONLY, &old);
    }
    return block;
}

bool GuardAllocOwns(const void* p)
{
    // base / end are written once (under the lock) and never change afterwards.
    const char* c = static_cast<const char*>(p);
    return gState.base != NULL && c >= gState.base && c < gState.end;
}

const GuardAllocHeader* GuardAllocGetHeader(const void* p)
{
    return reinterpret_cast<const GuardAllocHeader*>(static_cast<const char*>(p) - kGuardAllocHeaderSize);
}

void GuardFree(void* p)
{
    // A block freed before reads a decommitted header here: the fault names the second free.
    const GuardAllocHeader* header = GuardAllocGetHeader(p);
    if (header->check != kGuardAllocCheck)
    {
        Logf("[guardalloc] free of %p: bad header check %08X (not a block start?)\n", p, header->check);
        __debugbreak();
        return;
    }
    char* first;
    char* last;
    BlockPages(p, header->size, &first, &last);
    VirtualFree(first, (size_t)(last - first), MEM_DECOMMIT);
    InterlockedIncrement64(reinterpret_cast<volatile LONGLONG*>(&gState.frees));
}

#else // !_WIN32

bool GuardAllocEnabled() { return false; }
bool GuardAllocWants(size_t, const char*, const char*) { return false; }
void* GuardAlloc(size_t, size_t, unsigned int, unsigned int) { return NULL; }
bool GuardAllocOwns(const void*) { return false; }
const GuardAllocHeader* GuardAllocGetHeader(const void* p) { return reinterpret_cast<const GuardAllocHeader*>(static_cast<const char*>(p) - kGuardAllocHeaderSize); }
void GuardFree(void*) {}

#endif

} // namespace sk8pc
