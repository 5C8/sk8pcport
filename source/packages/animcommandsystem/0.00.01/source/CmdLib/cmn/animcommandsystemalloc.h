// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Memory accounting of the animation command system: its allocations count bytes in use and peak.

#ifndef SOURCE_CMDLIB_CMN_ANIMCOMMANDSYSTEMALLOC_H
#define SOURCE_CMDLIB_CMN_ANIMCOMMANDSYSTEMALLOC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/memory.h"
#include "eathread/eathread_mutex.h"
#include "scaffold/core/memory/memcategories.h"

namespace AnimCmdSys {

/// Guards the memory counters (defined in animcommandsystem.cpp: the map has gMemMutex and the
/// non-inline AllocationAccounting once, in AnimCommandSystem_lib.obj; this header reaches game
/// sources through DataBuf.h).
extern EA::Thread::Mutex gMemMutex;

/// Counts bytes allocated or freed into the system's memory use and peak.
void AllocationAccounting(unsigned int bytes, bool add);

/// Returns the bytes the animation command system has allocated now.
unsigned int GetCurrMemory();

/**
  \brief Allocates bytes from the animation memory category, counted in the system's memory use.
  \param bytes  Bytes to allocate.
  \param name   Name of the block, for memory tracking.
  \return       The block, or NULL when bytes is 0.
*/
// 0x83786D70
inline void *Alloc(unsigned int bytes, const char *name)
{
    AllocationAccounting(bytes, true);
    if (bytes != 0)
        return operator new[](bytes, kMemCategory_Anim, name, EA::Allocator::MEM_PERM);
    return NULL;
}

/**
  \brief Frees a block from Alloc and takes its size off the system's memory use.
  \param ptr    The block (may be NULL).
  \param bytes  Its size, as given to Alloc.
  \param name   Its name (unused).
*/
// 0x83786DD8
inline void Free(void *ptr, unsigned int bytes, const char *name)
{
    AllocationAccounting(bytes, false);
    if (ptr != NULL && bytes != 0)
        operator delete[](ptr);
}

} // namespace AnimCmdSys

/// Declares the class-specific operator new and delete of an animation command system class (on
/// one line, as the PDB has them): blocks come from AnimCmdSys::Alloc and go back to
/// AnimCmdSys::Free under the given debug name. The placement forms are declared only.
#define ACS_CLASS_ALLOCATOR(name) \
    static void *operator new(unsigned int, void *); \
    static void *operator new(unsigned int bytes) { return AnimCmdSys::Alloc(bytes, name); } \
    static void operator delete(void *, void *); \
    static void operator delete(void *ptr, unsigned int bytes) { AnimCmdSys::Free(ptr, bytes, name); }

#endif // SOURCE_CMDLIB_CMN_ANIMCOMMANDSYSTEMALLOC_H
