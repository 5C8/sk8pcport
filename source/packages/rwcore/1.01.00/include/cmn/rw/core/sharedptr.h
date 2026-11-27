// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Shared ptr header of rwcore (1.01.00\include\cmn\rw\core): A reference counted ptr for memory management.
/// The object pointed to is.
///
/// Recreated (files1): the PDB names it in the file lists of 53 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines). A newer version is in the references: Extra
/// AE Stuff\Code\fifa\systems\extern\rwcore\1.04.02\include\cmn\rw\core\sharedptr.h.

#ifndef RWCORE_CORE_SHAREDPTR_H
#define RWCORE_CORE_SHAREDPTR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/libstl.h"

class RwSharedRefCountImplBase;  // below: RwSharedRefCount only holds a pointer to it

/// RenderWare types.
class RwSharedRefCount
{
    RwSharedRefCountImplBase *m_impl;

public:
    RwSharedRefCount();

    ~RwSharedRefCount();

    unsigned int Count() const;

    unsigned int Unique() const;

    void Swap(RwSharedRefCount &);
};

class RwSharedRefCountImplBase
{
    unsigned int m_count;

public:
    RwSharedRefCountImplBase();

    virtual ~RwSharedRefCountImplBase();

    virtual void Dispose() = 0;

    void Destruct();

    unsigned int Count() const;

    unsigned int Unique() const;

    void Incr();

    void Decr();
};

#endif // RWCORE_CORE_SHAREDPTR_H
