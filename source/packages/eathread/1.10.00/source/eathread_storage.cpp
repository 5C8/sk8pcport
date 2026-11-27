// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Thread::ThreadLocalStorage on Windows TLS slots (TlsAlloc/TlsGetValue/TlsSetValue/TlsFree) and
/// its factory.

#include "eathread/eathread_storage.h"

#include "eathread/eathread.h"

#include <new>
#include <xtl.h>

namespace EA {
namespace Thread {

/**
  \brief Allocates the TLS slot that holds this object's per-thread value.
*/
// 0x831FE228
ThreadLocalStorage::ThreadLocalStorage()
: mTLSData(TlsAlloc())
{
    EAT_ASSERT(mTLSData != TLS_OUT_OF_INDEXES);
}

/**
  \brief Frees the TLS slot, if one was allocated.
*/
// 0x831FE270
ThreadLocalStorage::~ThreadLocalStorage()
{
    if (mTLSData != TLS_OUT_OF_INDEXES)
        TlsFree(mTLSData);
}

/**
  \brief Returns the calling thread's value (NULL if it never set one).
*/
// 0x831FE288
void *ThreadLocalStorage::GetValue()
{
    return TlsGetValue(mTLSData);
}

/**
  \brief Sets the calling thread's value.
  \param pData  The value.
  \return       Whether TlsSetValue succeeded.
*/
// 0x831FE290
bool ThreadLocalStorage::SetValue(const void *pData)
{
    if (TlsSetValue(mTLSData, (void *)pData))
        return true;
    return false;
}

/**
  \brief Allocates and constructs a ThreadLocalStorage.
  \return  The new object, or NULL if the allocation failed.
*/
// 0x831FE2C0
ThreadLocalStorage *ThreadLocalStorageFactory::CreateThreadLocalStorage()
{
    return new ThreadLocalStorage;
}

/**
  \brief Destroys and frees a ThreadLocalStorage made by CreateThreadLocalStorage.
  \param pThreadLocalStorage  The object, or NULL.
*/
// 0x831FFAD0
void ThreadLocalStorageFactory::DestroyThreadLocalStorage(ThreadLocalStorage *pThreadLocalStorage)
{
    delete pThreadLocalStorage;
}

/**
  \brief Returns the memory size ConstructThreadLocalStorage needs.
*/
// 0x831FE390
unsigned int ThreadLocalStorageFactory::GetThreadLocalStorageSize()
{
    return sizeof(ThreadLocalStorage);
}

/**
  \brief Constructs a ThreadLocalStorage in caller-provided memory.
  \param pMemory  At least GetThreadLocalStorageSize() bytes.
  \return         The object (at pMemory), or NULL if pMemory is NULL.
*/
// 0x831FE398
ThreadLocalStorage *ThreadLocalStorageFactory::ConstructThreadLocalStorage(void *pMemory)
{
    return new (pMemory) ThreadLocalStorage;
}

/**
  \brief Destroys a ThreadLocalStorage made by ConstructThreadLocalStorage without freeing its memory.
  \param pThreadLocalStorage  The object.
*/
// 0x831FE400
void ThreadLocalStorageFactory::DestructThreadLocalStorage(ThreadLocalStorage *pThreadLocalStorage)
{
    pThreadLocalStorage->~ThreadLocalStorage();
}

} // namespace Thread
} // namespace EA
