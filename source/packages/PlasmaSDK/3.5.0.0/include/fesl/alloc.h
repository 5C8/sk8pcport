// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Allocator, the interface to the allocator all PlasmaSDK memory comes from, and the
/// DirtySock memory hooks (DirtyMemAlloc / DirtyMemFree) PlasmaSDK implements on top of it.

#ifndef FESL_ALLOC_H
#define FESL_ALLOC_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// The PlasmaSDK allocator: Init creates it (an AllocatorImplDebug in this build) on the
/// application's allocate function (size, allocation name, AllocationType) and free function (both
/// set, or neither), Instance returns it (NULL before Init) and Destroy frees it; the three
/// statics forward to AllocatorImpl, which implements the interface and counts the totals.
class Allocator
{
public:
    // 0x832575D0
    virtual ~Allocator()
    {
    }

    static Allocator *Instance();

    static void Init(void *(*fa)(unsigned int, const char *, unsigned int), void (*fd)(void *, unsigned int));

    static void Destroy();

    virtual void SetAllocator(void *(*)(unsigned int, const char *, unsigned int)) = 0;

    virtual void SetDeallocator(void (*)(void *, unsigned int)) = 0;

    virtual unsigned int GetTotalAlloc() = 0;

    virtual unsigned int GetTotalFreed() = 0;

    virtual void SetPS3ContainerAllocator(unsigned int (*)(unsigned int)) = 0;

    virtual void SetPS3ContainerDeallocator(void (*)(unsigned int)) = 0;
};

} // namespace Fesl

#ifdef __cplusplus
extern "C" {
#endif

// DirtySock's memory hooks, defined in alloc.cpp: they take the memory from the PlasmaSDK
// allocator (named after the DirtySock module), or from malloc / free before it is set up.
void *DirtyMemAlloc(int iSize, int iMemModule, int iMemGroup);

void DirtyMemFree(void *pMem, int iMemModule, int iMemGroup);

#ifdef __cplusplus
}
#endif

#endif // FESL_ALLOC_H
