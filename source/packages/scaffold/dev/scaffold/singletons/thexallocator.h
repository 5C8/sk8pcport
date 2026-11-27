// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The xcore allocator singleton: TheXAllocator, the SingletonHolder of xcore::XAllocator in static
/// memory.
///
/// Recreated from the PDB module file lists (the generator did not write it; 59 modules list it):
/// every module built without the game's precompiled header that lists it also lists
/// util/singletonholder.h and xcore's allocator (through xcore/xcore.h).

#ifndef SCAFFOLD_SINGLETONS_THEXALLOCATOR_H
#define SCAFFOLD_SINGLETONS_THEXALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/singletonholder.h"
#include "xcore/xcore.h"

/// The xcore allocator singleton (made on first use by Instance(), in static memory).
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

#endif // SCAFFOLD_SINGLETONS_THEXALLOCATOR_H
