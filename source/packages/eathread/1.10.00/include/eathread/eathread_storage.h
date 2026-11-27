// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Thread::ThreadLocalStorage, one thread-local pointer per object (a Windows TLS slot), and its
/// factory (code in eathread_storage.cpp).
///
/// Declarations moved here by strip60 from source/eathread_storage.h: the PDB file lists name this
/// header (BB_runtime.cpp.Bk1cCsAJDfdg2uPsz4fvg.obj), no Skate 1 module lists the source/ one.

#ifndef EATHREAD_EATHREAD_STORAGE_H
#define EATHREAD_EATHREAD_STORAGE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Thread {

/// A pointer-sized value each thread sees its own copy of: mTLSData is the TLS slot index.
class ThreadLocalStorage
{
protected:
    unsigned int mTLSData;

public:
    ThreadLocalStorage();

    ~ThreadLocalStorage();

    void *GetValue();

    bool SetValue(const void *pData);

    void *GetPlatformData();
};

/// Creates and destroys ThreadLocalStorage objects, in memory of their own or in memory the caller
/// gives.
class ThreadLocalStorageFactory
{
public:
    static ThreadLocalStorage *CreateThreadLocalStorage();

    static void DestroyThreadLocalStorage(ThreadLocalStorage *pThreadLocalStorage);

    static unsigned int GetThreadLocalStorageSize();

    static ThreadLocalStorage *ConstructThreadLocalStorage(void *pMemory);

    static void DestructThreadLocalStorage(ThreadLocalStorage *pThreadLocalStorage);
};

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_STORAGE_H
