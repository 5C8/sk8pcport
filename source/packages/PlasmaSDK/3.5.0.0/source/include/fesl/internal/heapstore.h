// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::HeapStore: class-level operator new/delete that put Fesl objects on the Fesl allocator.

#ifndef FESL_INTERNAL_HEAPSTORE_H
#define FESL_INTERNAL_HEAPSTORE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Base class (no data) whose operator new/delete allocate a Fesl object through the Fesl internal
/// allocator (AllocatorImpl::InternalInstance(), or malloc before one exists), under an allocation name
/// pushed for the call (newObject/newArray; derived classes pass their class name).
class HeapStore
{
public:
    static void *newObject(unsigned int size, const char *allocName);

    static void *newArray(unsigned int size, const char *allocName);

    // 0x83256E00
    static void *operator new(unsigned int size, void *p)
    {
        return p;
    }

    static void *operator new(unsigned int size);

    static void *operator new[](unsigned int size);

    static void operator delete(void *p, unsigned int size);

    static void operator delete[](void *p, unsigned int size);
};

} // namespace Fesl

#endif // FESL_INTERNAL_HEAPSTORE_H
