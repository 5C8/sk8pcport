// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Thread::ThreadFactory: creates and destroys Thread objects (the Thread code is in
/// pc/eathread_thread_pc.cpp).

#include "eathread/eathread_thread.h"

#include "eathread/eathread_thread.h"

#include <new>

// The Xbox 360 (Windows) implementation; EAThread compiles each platform implementation as part
// of its common source.
#include "pc/eathread_thread_pc.cpp"

namespace EA {
namespace Thread {

/**
  \brief Allocates and constructs a Thread object (no thread is started).
  \return  The new object, or NULL if the allocation failed.
*/
// 0x831FE7F8
Thread *ThreadFactory::CreateThread()
{
    return new Thread;
}

/**
  \brief Destroys and frees a Thread object made by CreateThread; the thread itself keeps running.
  \param pThread  The object, or NULL.
*/
// 0x832024A8
void ThreadFactory::DestroyThread(Thread *pThread)
{
    delete pThread;
}

/**
  \brief Returns the memory size ConstructThread needs.
*/
// 0x831FE840
unsigned int ThreadFactory::GetThreadSize()
{
    return sizeof(Thread);
}

/**
  \brief Constructs a Thread object in caller-provided memory (no thread is started).
  \param pMemory  At least GetThreadSize() bytes.
  \return         The object (at pMemory), or NULL if pMemory is NULL.
*/
// 0x831FE848
Thread *ThreadFactory::ConstructThread(void *pMemory)
{
    return new (pMemory) Thread;
}

/**
  \brief Destroys a Thread object made by ConstructThread without freeing its memory.
  \param pThread  The object.
*/
// 0x83202518
void ThreadFactory::DestructThread(Thread *pThread)
{
    pThread->~Thread();
}

} // namespace Thread
} // namespace EA
