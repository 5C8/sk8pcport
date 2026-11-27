// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Thread::MutexFactory: creates and destroys Mutexes (the Mutex code is in pc/eathread_mutex_pc.cpp).

#include "eathread/eathread_mutex.h"

#include "eathread/eathread.h"

#include <new>

// The Xbox 360 (Windows) implementation; EAThread compiles each platform implementation as part
// of its common source.
#include "pc/eathread_mutex_pc.cpp"

namespace EA {
namespace Thread {

/**
  \brief Allocates and constructs a mutex with default parameters.
  \return  The new mutex, or NULL if the allocation failed.
*/
// 0x831FF5A0
Mutex *MutexFactory::CreateMutex()
{
    return new Mutex;
}

/**
  \brief Destroys and frees a mutex made by CreateMutex.
  \param pMutex  The mutex, or NULL.
*/
// 0x831FF628
void MutexFactory::DestroyMutex(Mutex *pMutex)
{
    delete pMutex;
}

/**
  \brief Returns the memory size ConstructMutex needs.
*/
// 0x831FDC28
size_t MutexFactory::GetMutexSize()
{
    return sizeof(Mutex);
}

/**
  \brief Constructs a mutex with default parameters in caller-provided memory.
  \param pMemory  At least GetMutexSize() bytes.
  \return         The mutex (at pMemory), or NULL if pMemory is NULL.
*/
// 0x831FF678
Mutex *MutexFactory::ConstructMutex(void *pMemory)
{
    return new (pMemory) Mutex;
}

/**
  \brief Destroys a mutex made by ConstructMutex without freeing its memory.
  \param pMutex  The mutex.
*/
// 0x831FDC30
void MutexFactory::DestructMutex(Mutex *pMutex)
{
    pMutex->~Mutex();
}

} // namespace Thread
} // namespace EA
