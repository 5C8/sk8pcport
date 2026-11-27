// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::StreamPool: the pools of file streams the audio core's stream players share, one per GUID.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB and the Skate It DWARF,
/// the parameter names come from the Skate 2 PDB and those of the other locals are reconstructions.

#include <float.h>
#include "rw/audio/core/streampool.h"
#include "rw/audio/core/system.h"
#include "rw/core/filesys/stream.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Streams of this priority or above are never stolen (AcquireStream).
#define STREAMPOOL_UNSTEALABLE_PRIORITY 100.0f

ListDStack StreamPool::sInstanceList;

/**
  \brief Timer client of a released pool: waits until every stream is idle, then destroys the streams, removes
         itself from the timer manager and frees the pool.
  \param pContext  The pool.
*/
// 0x8318A980
void StreamPool::RwacTimerClient(void *pContext, float)
{
    StreamPool *pThis = static_cast<StreamPool *>(pContext);

    for (int i = 0; i < pThis->mNumStreams; ++i)
    {
        if (pThis->mpStreamDesc[i].pRwCoreStream->GetState() != rw::core::filesys::Stream::STATE_IDLE)
            return;
    }

    for (int i = 0; i < pThis->mNumStreams; ++i)
        pThis->mpStreamDesc[i].pRwCoreStream->Destroy();

    pThis->mpSystem->RemoveTimerClient(&pThis->mTimerClient);

    // Release took a reference on the system to keep it alive until now.
    pThis->mpSystem->DecRef();
    pThis->mpSystem->Delete(pThis, pThis->mpAllocator);
}

/**
  \brief Creates a pool of streams, each with its own read buffer; the pool, its stream descriptors and the buffers
         share one allocation.
  \param guid               The pool's GUID (GetInstance finds it by it).
  \param numStreams         Number of streams.
  \param bufferBytes        Size of each stream's buffer.
  \param maxRequests        Requests each stream can queue (the streams get three more).
  \param pSystem            The audio system.
  \param pAllocator         Allocator of the pool; NULL for the system's.
  \param readBlockSize      Unused (the streams read in their default block size).
  \return                   The pool, NULL when out of memory.
*/
// 0x8317EDE0
StreamPool *StreamPool::CreateInstance(unsigned int guid, int numStreams, int bufferBytes, int maxRequests, System *pSystem, EA::Allocator::ICoreAllocator *pAllocator, int readBlockSize)
{
    (void)readBlockSize;

    maxRequests += 2;

    unsigned int size = sizeof(StreamPool);
    LinearAllocAddSize(size, numStreams * sizeof(StreamDesc), 8);
    LinearAllocAddSize(size, numStreams * bufferBytes, 16);

    StreamPool *pThis;
    pSystem->New2(&pThis, 0, size, 16, pAllocator);
    if (!pThis)
        return 0;

    unsigned int cursor = reinterpret_cast<unsigned int>(pThis) + sizeof(StreamPool);
    LinearAlloc(pThis->mpStreamDesc, cursor, numStreams * sizeof(StreamDesc), 8);
    pThis->mpAllocator = pAllocator;
    char *pStreamBufferMem;
    LinearAlloc(pStreamBufferMem, cursor, 0, 16);
    pThis->mpSystem = pSystem;
    pThis->mNumStreams = static_cast<unsigned char>(numStreams);
    pThis->mGuid = guid;

    for (int i = 0; i < numStreams; ++i)
    {
        pThis->mpStreamDesc[i].allocated = false;
        pThis->mpStreamDesc[i].refCount = 0;
        pThis->mpStreamDesc[i].pRwCoreStream = rw::core::filesys::Stream::Create(maxRequests + 1, pStreamBufferMem, bufferBytes, 0, 0, 0);
        pStreamBufferMem += bufferBytes;
    }

    sInstanceList.Push(&pThis->mListNode);
    return pThis;
}

/**
  \brief Finds the pool of a GUID.
  \param guid  The GUID.
  \return      The pool, NULL when there is none.
*/
// 0x83148030
StreamPool *StreamPool::GetInstance(unsigned int guid)
{
    for (ListDNode *pNode = sInstanceList.GetHead(); pNode; pNode = pNode->GetNext())
    {
        StreamPool *pStreamPool = pNode ? reinterpret_cast<StreamPool *>(reinterpret_cast<char *>(pNode) - offsetof(StreamPool, mListNode)) : 0;
        if (pStreamPool->mGuid == guid)
            return pStreamPool;
    }
    return 0;
}

/**
  \brief Gets a stream for a context: the one the context holds already (one more reference), else a free one,
         else the lowest-priority stream (the oldest of equal priority) when its priority is below the caller's
         and below STREAMPOOL_UNSTEALABLE_PRIORITY; its owner is told by its stream-lost callback first.
  \param priority             The caller's priority.
  \param pStreamLostCallback  Called with pStreamLostContext when the stream is stolen.
  \param pStreamLostContext   The caller's context.
  \return                     The stream, NULL when none is available.
*/
// 0x83148078
StreamPool::StreamHandle StreamPool::AcquireStream(float priority, void (*pStreamLostCallback)(void *pContext), void *pStreamLostContext)
{
    for (int i = 0; i < mNumStreams; ++i)
    {
        StreamDesc *pStreamDesc = &mpStreamDesc[i];
        if (pStreamDesc->allocated && pStreamDesc->pStreamLostContext && pStreamDesc->pStreamLostContext == pStreamLostContext)
        {
            pStreamDesc->refCount++;
            return pStreamDesc;
        }
    }

    for (int i = 0; i < mNumStreams; ++i)
    {
        StreamDesc *pStreamDesc = &mpStreamDesc[i];
        if (!pStreamDesc->allocated)
            return AllocateStream(pStreamDesc, priority, pStreamLostCallback, pStreamLostContext);
    }

    float lowestPriority = priority;
    StreamDesc *pStreamDescCandidate = 0;
    double oldestTimeStamp = DBL_MAX;

    for (int i = 0; i < mNumStreams; ++i)
    {
        StreamDesc *pStreamDesc = &mpStreamDesc[i];
        if (pStreamDesc->priority < lowestPriority)
        {
            pStreamDescCandidate = pStreamDesc;
            lowestPriority = pStreamDesc->priority;
            oldestTimeStamp = pStreamDesc->timeStamp;
        }
        else if (pStreamDesc->priority == lowestPriority && pStreamDesc->timeStamp < oldestTimeStamp)
        {
            oldestTimeStamp = pStreamDesc->timeStamp;
            pStreamDescCandidate = pStreamDesc;
        }
    }

    if (lowestPriority < priority && lowestPriority < STREAMPOOL_UNSTEALABLE_PRIORITY)
    {
        pStreamDescCandidate->pStreamLostCallback(pStreamDescCandidate->pStreamLostContext);
        return AllocateStream(pStreamDescCandidate, priority, pStreamLostCallback, pStreamLostContext);
    }

    return 0;
}

/**
  \brief Drops a reference to a stream; the last one stops the stream and frees it for the pool.
  \param streamHandle  The stream (AcquireStream).
*/
// 0x83148360
void StreamPool::ReleaseStream(StreamHandle streamHandle)
{
    StreamDesc *pStreamDesc = static_cast<StreamDesc *>(streamHandle);

    if (--pStreamDesc->refCount == 0)
    {
        pStreamDesc->pRwCoreStream->Kill();
        pStreamDesc->allocated = false;
    }
}

/**
  \brief Releases the pool: queues ReleaseHandler for the mixer thread.
*/
// 0x83194C58
void StreamPool::Release()
{
    mpSystem->SetHandler(ReleaseHandler, this);
}

/**
  \brief Command handler of Release, run by the mixer thread: takes the pool out of the pool list, tells the owner
         of every stream in use that it is lost, and registers RwacTimerClient, which frees the pool once its
         streams are idle (holding a reference on the system until then).
  \param pCommand  The command.
  \return          Size of the command.
*/
// 0x83192730
int StreamPool::ReleaseHandler(Command *pCommand)
{
    StreamPool *pThis = static_cast<StreamPool *>(pCommand->pObject);

    sInstanceList.Remove(&pThis->mListNode);

    for (int i = 0; i < pThis->mNumStreams; ++i)
    {
        StreamDesc *pStreamDesc = &pThis->mpStreamDesc[i];
        if (pStreamDesc->allocated)
            pStreamDesc->pStreamLostCallback(pStreamDesc->pStreamLostContext);
    }

    pThis->mpSystem->Lock();
    pThis->mTimerClient.SetContext(pThis);
    pThis->mTimerClient.SetCallback(RwacTimerClient);
    pThis->mpSystem->AddTimerClient(&pThis->mTimerClient, TimerClient::STAGE_BEFORE_PROCESS);
    pThis->mpSystem->Unlock();

    pThis->mpSystem->AddRef();
    return sizeof(Command);
}

} // namespace core
} // namespace audio
} // namespace rw
