// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Thread::FutexFactory: creates and destroys Futexes (the Futex itself is inline in its header).

#include "eathread/eathread_futex.h"

#include "eathread/eathread_futex.h"

#include <new>

namespace EA {
namespace Thread {

/**
  \brief Allocates and constructs a futex.
  \return  The new futex, or NULL if the allocation failed.
*/
// 0x831FDA38
Futex *FutexFactory::CreateFutex()
{
    return new Futex;
}

/**
  \brief Destroys and frees a futex made by CreateFutex.
  \param pFutex  The futex, or NULL.
*/
// 0x831FF370
void FutexFactory::DestroyFutex(Futex *pFutex)
{
    delete pFutex;
}

/**
  \brief Returns the memory size ConstructFutex needs.
*/
// 0x831FDAD0
size_t FutexFactory::GetFutexSize()
{
    return sizeof(Futex);
}

/**
  \brief Constructs a futex in caller-provided memory.
  \param pMemory  At least GetFutexSize() bytes.
  \return         The futex (at pMemory), or NULL if pMemory is NULL.
*/
// 0x831FDAD8
Futex *FutexFactory::ConstructFutex(void *pMemory)
{
    return new (pMemory) Futex;
}

/**
  \brief Destroys a futex made by ConstructFutex without freeing its memory.
  \param pFutex  The futex.
*/
// 0x831FDB28
void FutexFactory::DestructFutex(Futex *pFutex)
{
    pFutex->~Futex();
}

} // namespace Thread
} // namespace EA
