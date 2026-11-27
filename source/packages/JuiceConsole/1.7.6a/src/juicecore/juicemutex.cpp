// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceMutex: the Xenon critical section Juice locks around its shared buffers.

#include "juicecore/juicemutex.h"
#include "juicecore/juicedebugsystem.h"

#include <string.h>
#include <xtl.h>

namespace Juice {

/// Whether a JuiceMutex has a live critical section (between Create and Destroy).
enum MUTEX_STATE
{
    ALLOCATED,
    DEALLOCATED
};

/// What a JuiceMutex keeps in its mBuf: the state word, then the critical section.
struct MutexSignature
{
    MUTEX_STATE status;
    CRITICAL_SECTION cs;
};

/**
  \brief Clears the buffer and marks the mutex as not created yet.
*/
// 0x83715870
JuiceMutex::JuiceMutex()
{
    memset(mBuf, 0, sizeof(mBuf));
    mIsLocked = false;

    MutexSignature *m = reinterpret_cast<MutexSignature *>(mBuf);
    m->status = DEALLOCATED;
}

/**
  \brief Initializes the critical section; breaks if the mutex was already created.
*/
// 0x837158C8
void JuiceMutex::Create()
{
    mIsLocked = false;

    MutexSignature *m = reinterpret_cast<MutexSignature *>(mBuf);
    JUICE_ASSERT(m->status != ALLOCATED); // Mutex already created

    InitializeCriticalSection(&m->cs);
    m->status = ALLOCATED;
}

/**
  \brief Marks the mutex as not created; breaks if it was not created.
*/
// 0x83715928
void JuiceMutex::Destroy()
{
    MutexSignature *m = reinterpret_cast<MutexSignature *>(mBuf);
    JUICE_ASSERT(m->status == ALLOCATED); // Mutex has not been created

    // Nothing to release: on Xenon DeleteCriticalSection (RtlDeleteCriticalSection) is a no-op.
    m->status = DEALLOCATED;
}

/**
  \brief Enters the critical section; breaks if the mutex was not created.
*/
// 0x83715970
void JuiceMutex::Lock()
{
    // Set before the critical section is entered, so it says "locked or waiting for the lock".
    mIsLocked = true;

    MutexSignature *m = reinterpret_cast<MutexSignature *>(mBuf);
    JUICE_ASSERT(m->status == ALLOCATED); // Mutex has not been created

    EnterCriticalSection(&m->cs);
}

/**
  \brief Leaves the critical section; breaks if the mutex was not created.
*/
// 0x837159C8
void JuiceMutex::Unlock()
{
    mIsLocked = false;

    // The PDB scopes m to an inner block in this function.
    {
        MutexSignature *m = reinterpret_cast<MutexSignature *>(mBuf);
        JUICE_ASSERT(m->status == ALLOCATED); // Mutex has not been created

        LeaveCriticalSection(&m->cs);
    }
}

} // namespace Juice
