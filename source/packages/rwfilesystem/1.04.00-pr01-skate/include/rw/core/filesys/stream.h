// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::filesys::Stream, the streaming reader of the file system (queued file and memory
/// requests read through a buffer and parsed into chunks).

#ifndef RW_CORE_FILESYS_STREAM_H
#define RW_CORE_FILESYS_STREAM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "manager.h"
#include "rw/core/filesys/async.h"
#include "eathread/eathread_mutex.h"

namespace rw {
namespace core {
namespace filesys {

struct RequestStruct;
struct FilterStruct;
struct TapStruct;
struct ChunkStruct;

/// Stream: reads queued requests (files, opened files or memory) through one buffer on the device
/// thread and has a parse function split the data into chunks, which the owner takes with GetChunk
/// and gives back with ReleaseChunk. Taps (CreateTap) read the same data; filters select the chunks
/// a tap gets. Created by Create, freed by Destroy, in memory from the Manager's allocator.
class Stream
{
public:
    enum
    {
        BUFFERALIGN = 16,
    };

    enum State
    {
        STATE_IDLE = 0,
        STATE_RUNNING = 1,
        STATE_STOPPED = 2,
    };

    enum RequestState
    {
        REQUESTSTATE_FREE = 0,
        REQUESTSTATE_PENDING = 1,
        REQUESTSTATE_EXECUTING = 2,
        REQUESTSTATE_COMPLETED = 3,
        REQUESTSTATE_CANCELLED = 4,
    };

    enum PriorityLevel
    {
        STREAM_PRIORITYLOW = -1000,
        STREAM_PRIORITYHIGH = 1000,
    };

    typedef int RequestId;
    struct ChunkInfo
    {
        int reqId;
        unsigned int size;
        void *pData;
    };

    enum ParseReturnValue
    {
        PARSE_RETURN_MORE_DATA_NEEDED = 0,
        PARSE_RETURN_CHUNK = 1,
        PARSE_RETURN_CHUNK_END_REQ = 2,
    };

    typedef bool FILTERFUNC(void *, void *);
    typedef Stream::ParseReturnValue PARSEFUNC(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *);
    enum ParseStopReason
    {
        CONTINUE = 0,
        NEED_MORE_DATA = 1,
        END_CHUNK_FOUND = 2,
    };

private:
    unsigned int id;
    unsigned int flags;
    EA::Thread::Mutex mutex;
    RequestStruct *request;
    int requests;
    detail::ListSingle<FilterStruct> filter;
    detail::ListSingle<TapStruct> tap;
    detail::ListSingle<ChunkStruct> chunk;
    unsigned char *actualbufferstart;
    unsigned char *bufferstart;
    unsigned char *bufferend;
    volatile Stream::State state;
    int prioritylow;
    int priorityhigh;
    int greedylevel;
    bool greedystate;
    int bufferusage;
    unsigned char *datastart;
    unsigned char *datatail;
    unsigned char *dataend;
    RequestStruct *firstreq;
    RequestStruct *curreq;
    RequestStruct *lastreq;
    RequestStruct *freereq;
    Stream::ParseReturnValue (*parsefunc)(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *);
    void *parsecontext;
    char fname[256];
    Handle *fhandle;
    __int64 foffset;
    AsyncOp mAsyncOp;
    __int64 readsize;
    int readblocksize;
    unsigned __int64 filesize;

public:
    static Stream *Create(int requests, void *buffer, int bufsize, int readblocksize, Stream::ParseReturnValue (*parsefunc)(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *), void *parsecontext);

    void SetFilter(bool (*func)(void *, void *), void *context);

    void SetFilter(int tapnum, bool (*func)(void *, void *), void *context);

    void Destroy();

    void SetPriority(int prioritylow, int priorityhigh);

    void SetGreedyLevel(int greedylevel);

    void SetGreedyState();

    void SetNonGreedyState();

    Stream *CreateTap();

    int TapNum() const;

private:
    int QueueFile(const char *fname, Handle *fhandle, __int64 offset, Stream::ParseReturnValue (*parse)(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *), void *parsecontext);

public:
    int QueueFile(const char *fname, __int64 offset, Stream::ParseReturnValue (*parse)(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *), void *parsecontext);

    int QueueFile(const Handle *handle, __int64 offset, Stream::ParseReturnValue (*parse)(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *), void *parsecontext);

    int QueueMem(void *address, unsigned int length, Stream::ParseReturnValue (*parse)(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *), void *parsecontext);

    void CancelRequest(int requestid);

    void Kill();

    Stream::ChunkInfo *GetChunk();

    void ReleaseChunk(Stream::ChunkInfo *chunk);

    int Gettable(int requestid) const;

    int Gettable() const;

    Stream::State GetState() const;

    bool IsEndOfStream() const;

    int BufferSize() const;

    int BufferUsage() const;

    int TapRequestId() const;

    Stream::RequestState GetRequestState(int requestid) const;

    unsigned __int64 GetFileSize() const;

private:
    Stream(int numrequests, void *buffer, int bufsize, int read_size, Stream::ParseReturnValue (*parse)(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *), void *parsecontext);

    ~Stream();

    // 0x833D6C80 (Manager::Allocate inlined)
    static void *operator new(unsigned int size)
    {
        return Manager::Allocate(size);
    }

    // 0x833D6CB8 (Manager::Free inlined)
    static void operator delete(void *ptr)
    {
        Manager::Free(ptr);
    }

    Stream *GetStreamHeaderFromHandle(const Stream *tapstruct) const;

    void decbufferusage(int amount);

    RequestStruct *getfreerequest();

    void queuerequest(RequestStruct *req);

    RequestStruct *locaterequest(int requestid);

    void freerequest(RequestStruct *req);

    Stream::ParseStopReason parsechunks();

    static void opencallback(AsyncOp *op);

    static void closecallback(AsyncOp *op);

    static void filereadcallback(AsyncOp *op);

    void readcallback();

    void startnextrequest(int priority);

    void restartstream(int priority);
};

} // namespace filesys
} // namespace core
} // namespace rw

#endif // RW_CORE_FILESYS_STREAM_H
