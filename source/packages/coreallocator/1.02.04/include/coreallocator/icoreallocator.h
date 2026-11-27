// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICoreAllocator (declared in icoreallocator_interface.h) and the operator new that allocates from
/// the default allocator.
///
/// The binary never calls that operator new (its one copy, 0x82907258, has no callers and no inlined
/// copies). Where it is visible, new ("Name", flags) resolves to it rather than to the
/// xcore::MemCategoryID overload, so headers that only need the class include
/// icoreallocator_interface.h.

#ifndef COREALLOCATOR_ICOREALLOCATOR_H
#define COREALLOCATOR_ICOREALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "coreallocator/icoreallocator_interface.h"

/// Allocates size bytes from the default allocator.
// 0x82907258
inline void *operator new(unsigned int size, const char *name, unsigned int flags)
{
    return EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(size, name, flags);
}

#endif // COREALLOCATOR_ICOREALLOCATOR_H
