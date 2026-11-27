// sk8pc/guardalloc.h - debug aid: page-guarded heap blocks (SK8_GUARD_ALLOC).  Off by default.
//
// With SK8_GUARD_ALLOC set, the allocators that call in here (xcore's XAllocator heap memory: the
// small block allocator and the category heaps, i.e. every game `new`, EASTL and ICoreAllocator
// allocation) give each block pages of its own, cut from one reserved region that is never
// reused:
//   SK8_GUARD_ALLOC=1 | over   the block ends at the end of its pages; the next page is never
//                              committed, so a write (or read) past the end faults at once
//   SK8_GUARD_ALLOC=under      the block starts at a page start; the page before it is read-only
//                              (it holds the block header), so a write before the start faults
// A free decommits the block's pages (header included): any later access through a stale pointer,
// and a second free, faults at the culprit instruction, and the crash handler's report names it.
// Filters (all optional; a block that does not pass takes the normal path):
//   SK8_GUARD_ALLOC_MIN=<bytes>   smallest request guarded (default 1)
//   SK8_GUARD_ALLOC_MAX=<bytes>   largest request guarded (default 262144)
//   SK8_GUARD_ALLOC_NAME=<text>   only requests whose category or allocation name contains text
//                                 (case-insensitive; several separated by ';')
//   SK8_GUARD_ALLOC_MB=<n>        size of the reserved region (default 768; halved until the
//                                 reservation succeeds).  When it is used up, blocks take the
//                                 normal path again (logged once).
// The 32-bit address space is the limit: each guarded block costs its pages plus one, so use the
// filters for long runs.
#ifndef SK8PC_GUARDALLOC_H
#define SK8PC_GUARDALLOC_H

#include <stddef.h>

namespace sk8pc {

// Bytes in front of every guarded block: the last 8 are the IHeap header xcore reads
// (category id, flags), the first 8 the guard allocator's own (check value, size).
enum { kGuardAllocHeaderSize = 16 };

struct GuardAllocHeader
{
    unsigned int check;      // kGuardAllocCheck while the block is live
    unsigned int size;       // bytes asked for
    unsigned int category;   // xcore IHeap::tMemHeader::mCategoryID
    unsigned int flags;      // xcore IHeap::tMemHeader::mFlags
};

// Whether SK8_GUARD_ALLOC is on (read once).
bool GuardAllocEnabled();

// Whether a request of this size and these names passes the filters (and the mode is on).
bool GuardAllocWants(size_t size, const char* categoryName, const char* allocName);

// A guarded block of size bytes aligned to align (a power of two), with its header filled in;
// NULL when the region is used up or the commit failed (the caller takes its normal path).
void* GuardAlloc(size_t size, size_t align, unsigned int category, unsigned int flags);

// Whether p lies in the guard region (a guarded block, live or freed).
bool GuardAllocOwns(const void* p);

// The header of a guarded block (faults when the block was freed).
const GuardAllocHeader* GuardAllocGetHeader(const void* p);

// Frees a guarded block: checks the header, decommits its pages (never reused).
void GuardFree(void* p);

} // namespace sk8pc

#endif // SK8PC_GUARDALLOC_H
