// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Thread::SemaphoreFactory: creates and destroys Semaphores (the Semaphore code is in
/// pc/eathread_semaphore_pc.cpp).

#include "eathread/eathread_semaphore.h"

#include <new>

// The Xbox 360 (Windows) implementation; EAThread compiles each platform implementation as part
// of its common source.
#include "pc/eathread_semaphore_pc.cpp"

namespace EA {
namespace Thread {

/**
  \brief Allocates and constructs a semaphore with default parameters (initial count 0, intra-process).
  \return  The new semaphore, or NULL if the allocation failed.
*/
// 0x831FF990
Semaphore *SemaphoreFactory::CreateSemaphore()
{
    return new Semaphore;
}

/**
  \brief Destroys and frees a semaphore made by CreateSemaphore.
  \param pSemaphore  The semaphore, or NULL.
*/
// 0x831FFA10
void SemaphoreFactory::DestroySemaphore(Semaphore *pSemaphore)
{
    delete pSemaphore;
}

/**
  \brief Returns the memory size ConstructSemaphore needs.
*/
// 0x831FE208
unsigned int SemaphoreFactory::GetSemaphoreSize()
{
    return sizeof(Semaphore);
}

/**
  \brief Constructs a semaphore with default parameters in caller-provided memory.
  \param pMemory  At least GetSemaphoreSize() bytes.
  \return         The semaphore (at pMemory), or NULL if pMemory is NULL.
*/
// 0x831FFA58
Semaphore *SemaphoreFactory::ConstructSemaphore(void *pMemory)
{
    return new (pMemory) Semaphore;
}

/**
  \brief Destroys a semaphore made by ConstructSemaphore without freeing its memory.
  \param pSemaphore  The semaphore.
*/
// 0x831FE210
void SemaphoreFactory::DestructSemaphore(Semaphore *pSemaphore)
{
    pSemaphore->~Semaphore();
}

} // namespace Thread
} // namespace EA
