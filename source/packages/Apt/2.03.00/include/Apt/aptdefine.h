// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The public macros of Apt (shared by the library and the code that uses it).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary and the Apt 3.02.02
/// AptDefine.h; it holds only the macros the rebuilt sources need so far.

#ifndef APT_APTDEFINE_H
#define APT_APTDEFINE_H

#if defined _MSC_VER
    #pragma once
#endif

// APT_ACCESS_INTERNAL: the access of members only Apt itself uses. Apt.lib was compiled with
// APTLIBRARY defined, so in the library these members are public (the binary's symbols for
// AptInteger::Destroy, ClearPool, DeleteThis and ForceDelete are public), while the game's
// modules saw them protected (as the Skate 1 PDB lists them).
#if defined(APTLIBRARY)
    #define APT_ACCESS_INTERNAL public
#else
    #define APT_ACCESS_INTERNAL protected
#endif

/// The pool manager of Apt's non-garbage-collected allocations (defined in the library; Apt 3.02.02 declares it
/// here too).
extern class DOGMA_PoolManager *gpNonGCPoolManager;

/// The pool manager of Apt's garbage-collected values (defined in the library; declared here in Apt 3.02.02).
extern class AptValueGC_PoolManager *gpGCPoolManager;

/// The array allocators of the non-GC pool: the block keeps its size in front of the array, which
/// AptNonGCFreeSavedSize passes back to the pool (Apt.cpp and DogmaAllocator.cpp; Apt 3.02.02 declares them here).
void *AptNonGCAllocSaveSize(unsigned int nSize);
void AptNonGCFreeSavedSize(void *p);

/// The condition of an assert on a code path that must not run (APT_ASSERT(NOT_REACHED)).
#define NOT_REACHED 0

#endif // APT_APTDEFINE_H
