// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::StreamPool, a pool of file streams shared by the audio core's stream players.

#ifndef RW_AUDIO_CORE_STREAMPOOL_H
#define RW_AUDIO_CORE_STREAMPOOL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"
#include "rw/audio/core/system.h"
#include "rw/core/filesys/stream.h"

namespace rw {
namespace audio {
namespace core {

class System;

/// Pool of rw::core::filesys streams shared by stream players (SndPlayer1, the Path stream tracks, the game's speech
/// and ambience objects), created per GUID by CreateInstance and found by GetInstance (sInstanceList).
/// AcquireStream returns the stream the caller's context already holds, else a free one, else steals the
/// lowest-priority stream (the oldest of equal priority) if its priority is below the caller's and below 100, after
/// calling its owner's stream-lost callback. Release queues ReleaseHandler as a system command, which unlinks the
/// pool, notifies the owners and adds the timer client RwacTimerClient; that waits until every stream is idle, then
/// destroys the streams, removes itself and frees the pool.
class StreamPool
{
public:
    typedef void *StreamHandle;

    /// One stream of the pool and its current owner (callback, context, priority, time of acquisition).
    struct StreamDesc
    {
        double timeStamp;
        float priority;
        void (*pStreamLostCallback)(void *);
        void *pStreamLostContext;
        rw::core::filesys::Stream *pRwCoreStream;
        short refCount;
        unsigned char allocated;
        char pad;
    };

private:
    System *mpSystem;
    StreamPool::StreamDesc *mpStreamDesc;
    TimerClient mTimerClient;
    EA::Allocator::ICoreAllocator *mpAllocator;
    unsigned int mGuid;
    unsigned char mNumStreams;
    ListDNode mListNode;
    static ListDStack sInstanceList;

public:
    static StreamPool *CreateInstance(unsigned int guid, int numStreams, int bufferBytes, int maxRequests, System *pRwAudioCoreSystem, EA::Allocator::ICoreAllocator *pAllocator, int readBlockSize);

    void Release();

    static StreamPool *GetInstance(unsigned int guid);

    StreamHandle AcquireStream(float priority, void (*pStreamLostCallback)(void *pContext), void *pContext);

    // 0x83128610
    void SetStreamPriority(StreamHandle streamHandle, float priority)
    {
        static_cast<StreamDesc *>(streamHandle)->priority = priority;
    }

    void ReleaseStream(StreamHandle streamHandle);

    // 0x83128618
    rw::core::filesys::Stream *GetRwCoreStream(StreamHandle streamHandle)
    {
        return static_cast<StreamDesc *>(streamHandle)->pRwCoreStream;
    }

private:
    static void RwacTimerClient(void *pContext, float timeToNextCall);

    ~StreamPool();

    static int ReleaseHandler(Command *pCommand);

    // 0x83128620
    StreamPool::StreamDesc *AllocateStream(StreamPool::StreamDesc *pStreamDesc, float priority, void (*pStreamLostCallback)(void *pContext), void *pStreamLostContext)
    {
        pStreamDesc->allocated = true;
        pStreamDesc->refCount++;
        pStreamDesc->priority = priority;
        pStreamDesc->pStreamLostCallback = pStreamLostCallback;
        pStreamDesc->pStreamLostContext = pStreamLostContext;
        pStreamDesc->timeStamp = mpSystem->GetTime();
        return pStreamDesc;
    }
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_STREAMPOOL_H
