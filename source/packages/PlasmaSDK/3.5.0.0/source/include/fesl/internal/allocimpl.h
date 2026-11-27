// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AllocatorImpl, the implementation behind the PlasmaSDK allocator interface (the singleton
/// that takes all memory from the application's functions), and AllocNamePusher, which names the
/// allocations made in its scope.

#ifndef FESL_INTERNAL_ALLOCIMPL_H
#define FESL_INTERNAL_ALLOCIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/alloc.h"

#include <stddef.h>

namespace Fesl {

/// What a Plasma allocation is for (default, large inbound packet, temporary, transaction);
/// AllocatorImpl hands it on to the application's allocate and free functions.
enum AllocationType
{
    ALLOCATION_TYPE_DEFAULT = 0,
    ALLOCATION_TYPE_LARGE_INBOUND_PACKET = 1,
    ALLOCATION_TYPE_TEMPORARY_USE = 2,
    ALLOCATION_TYPE_TRANSACTION = 3,
};

/// The allocator singleton (gInstance) behind Allocator: Alloc and Free call the application's
/// functions (mAllocator with the current allocation name, mDeallocator), which Allocator::Init
/// gives it; the allocation names come from the derived class (AllocatorImplDebug).
class AllocatorImpl : private Allocator
{
    friend class Allocator;         // Allocator::Init and Destroy forward to the protected Init and Destroy.
    friend class AllocNamePusher;   // Pushes and pops the allocation names.
    friend class HeapStore;         // newObject and newArray read the current allocation name.

protected:
    static AllocatorImpl *gInstance;
    void *(*mAllocator)(unsigned int, const char *, unsigned int);
    void (*mDeallocator)(void *, unsigned int);

public:
    // 0x832672C0
    static Allocator *InstanceNoCheck()
    {
        return AllocatorImpl::gInstance;
    }

    static AllocatorImpl *InternalInstance();

    virtual void *Alloc(unsigned int size, AllocationType at);

    virtual void Free(void *ptr, AllocationType at);

protected:
    AllocatorImpl(void *(*fa)(unsigned int, const char *, unsigned int), void (*fd)(void *, unsigned int));

    static void Init(void *(*fa)(unsigned int, const char *, unsigned int), void (*fd)(void *, unsigned int));

    static void Destroy();

    virtual void SetAllocator(void *(*fa)(unsigned int, const char *, unsigned int));

    virtual void SetDeallocator(void (*fd)(void *, unsigned int));

    virtual unsigned int GetTotalAlloc();

    virtual unsigned int GetTotalFreed();

    virtual void SetPS3ContainerAllocator(unsigned int (*fa)(unsigned int));

    virtual void SetPS3ContainerDeallocator(void (*fd)(unsigned int));

    virtual void PushMemName(const char *) = 0;

    virtual void PopMemName() = 0;

    virtual const char *GetCurrentMemName() = 0;
};

/// Names the allocations made while it exists: pushes the name onto the allocator's name stack
/// when constructed and pops it when destroyed (neither happens before the allocator exists).
class AllocNamePusher
{
public:
    // 0x83257738
    AllocNamePusher(const char *name)
    {
        if (AllocatorImpl::InternalInstance() != NULL)
            AllocatorImpl::InternalInstance()->PushMemName(name);
    }

    // 0x832577B8
    virtual ~AllocNamePusher()
    {
        if (AllocatorImpl::InternalInstance() != NULL)
            AllocatorImpl::InternalInstance()->PopMemName();
    }
};

} // namespace Fesl

#endif // FESL_INTERNAL_ALLOCIMPL_H
