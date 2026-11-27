// (c) Electronic Arts. All Rights Reserved.

/// \file
/// csiscore's private header: the library's global state, its abort-message hook and ClassData.
/// csiscore.lib shipped without debug info, so this file was rebuilt from the binary (name: Skate 2
/// csis.cpp file list and DecRefInline's __FILE__; ClassData: Skate 2 PDB layout; globals: Skate 1
/// map, csis.obj and setuib.obj). DecRefInline's abort sits on the line the binary passes.

#ifndef CSIS_CSISI_H
#define CSIS_CSISI_H

#if defined _MSC_VER
    #pragma once
#endif

#include "csis/csis.h"
#include "coreallocator/icoreallocator_interface.h"
#include "../extern/slinklist.h"

namespace CsisDef { struct FunctionDesc; }

namespace Csis {

// Library state (csis.obj; gUnmatchedInterface is setuib.obj's).
extern void (*gAbortMessage)(const char *message);
extern unsigned long gMutexOwner;
extern volatile int gMutexLocks;
extern void *gMutexHandle;
extern bool gIsAllocSet;
extern bool gIsInited;
extern EA::Allocator::ICoreAllocator *gpCoreAllocator;
extern CListDStack gSystems;
extern UnmatchedInterface gUnmatchedInterface;

/// Formats a message (printf-style) with its source file and line and passes it to gAbortMessage.
void AbortMessage(const char *file, int line, char *format, ...);

/// Instance record of a Csis class (description, ref/release counts, update and destroy subscribers).
class ClassData
{
    CsisDef::FunctionDesc *mpClassDesc;
    int mRefCount;
    int mReleaseCount;
    CListDStack mUpdateClients;
    CListDStack mDestroyClients;

    void SendParameters(Parameter *pParameters);

    // 0x831248C0
    void AddRefInline()
    {
        mRefCount++;
    }

    // 0x83125A90
    void DecRefInline()
    {
        mRefCount--;
        if (mRefCount < 0)
            AbortMessage(__FILE__, __LINE__, "Csis::Class::DecRefInline - REFCOUNT < 0 (%i).", mRefCount);
        if (mRefCount == 0 && gpCoreAllocator)
            gpCoreAllocator->Free(this, 0);
    }

    // Csis::Class is the public face of a ClassData (Class pointers are ClassData pointers).
    friend class Class;
};

/// The abort-message hook gAbortMessage starts with (and gets back from SetAbortMessage(NULL)):
/// prints the message.
void DefaultAbortMessage(const char *message);

} // namespace Csis

#endif // CSIS_CSISI_H
