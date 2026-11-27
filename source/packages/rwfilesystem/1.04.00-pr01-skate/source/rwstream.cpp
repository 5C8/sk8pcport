// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements rw::core::filesys::Stream, the chunk streamer: requests (files or memory) are read
/// into a circular buffer, parsed into chunks and handed out per output tap. The functions sit on
/// the lines the binary passes as __LINE__ (#line).

#include "rw/core/filesys/stream.h"

#include "private_rwhandle.h"
#include "rw/core/filesys/manager.h"
#include "rw/core/filesys/detail/list_inlines.h"
#include "rw/core/filesys/directory.h"   // GetSize
#include "eaassert/eaassert.h"

#include <stddef.h>
#include <string.h>

// Request ID counter, used to generate a unique request ID for each request. A request ID holds
// the index of the request in the lower 8 bits and an integer value in the upper 24 bits. By
// incrementing this integer each time a request is generated, a unique identifier is created.
// Since the variable is global, identifiers are not duplicated in different streams, making it
// impossible to confuse them.
static int requestidcounter;

/// Default alignment of the file offsets the streamer reads from.
#ifndef RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT
#define RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT 4
#endif

// Limit on the number of requests of a stream.
#define MAX_REQUESTS 256

namespace rw {
namespace core {
namespace filesys {

// Signature used to validate a stream handle ('STRM').
const unsigned int STREAM_ID = ((static_cast<unsigned int>('S') << 24) | (static_cast<unsigned int>('T') << 16) |
                                (static_cast<unsigned int>('R') << 8) | static_cast<unsigned int>('M'));

// Masks off all but the least significant bits of Stream::BUFFERALIGN.
const int DATAALIGNMASK = Stream::BUFFERALIGN - 1;

/// Internal Stream::flags.
enum StreamInternalFlags
{
    /// The file handle belongs to the caller (QueueFile with a handle), not to the stream.
    STREAM_FLAG_USER_FILE_HANDLE = 0x01
};

class Handle;
class ScatterLoadFile;

/// State of a stream chunk: gettable when first queued, received while the user holds it, released
/// when it can go back on the free queue.
enum ChunkStatus
{
    GETTABLE = 0,
    RECEIVED = 1,
    RELEASED = 2,
};

/// ChunkStruct: one chunk of streamed data (its ChunkInfo), its status and the tap it belongs to.
struct ChunkStruct : public detail::ListNodeS
{
    Stream::ChunkInfo ci;
    ChunkStatus status;
    int tapnum;

    ChunkStruct(int id, int tap, unsigned int size, void *pData);

    ~ChunkStruct();

    static void *operator new(unsigned int size);

    static void operator delete(void *ptr);
};

/// FilterStruct: a stream filter: func decides, with context, whether a chunk goes to tap tapnum.
struct FilterStruct : public detail::ListNodeS
{
    bool (*func)(void *, void *);
    void *context;
    int tapnum;

    FilterStruct(bool (*func)(void *, void *), void *context, int tap);

    ~FilterStruct();

    static void *operator new(unsigned int size);

    static void operator delete(void *ptr);
};

/// Source of a stream request: chunks read from a file or from memory.
enum ReadType
{
    FILEREAD = 0,
    MEMREAD = 1,
};

/// RequestStruct: one queued stream request (file name or memory address, state, parse callback);
/// requests form a doubly linked queue.
struct RequestStruct
{
    int id;
    Stream::RequestState state;
    RequestStruct *prev;
    RequestStruct *next;
    ReadType type;
    char fname[256];
    Handle *fhandle;
    unsigned char *address;
    __int64 parm;
    unsigned char *datastart;
    bool endoffile;
    Stream::ParseReturnValue (*parsefunc)(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *);
    void *parsecontext;
    int gettable;
};

// ScatterLoadFilePrivate is defined in rwscatterload.cpp, as in the rwfilesystem reference.

/// TapStruct: one tap (output) of a stream: the amount of gettable data and the first gettable chunk.
struct TapStruct : public detail::ListNodeS
{
    Stream *stream;
    int tapnum;
    int gettable;
    ChunkStruct *gettablechunk;

    TapStruct(Stream *strm, int num);

    ~TapStruct();

    static void *operator new(unsigned int size);

    static void operator delete(void *ptr);
};

// 0x833D6CE0
/**
  \brief Makes a gettable chunk of a request for a tap.
  \param id     The request the chunk belongs to.
  \param tap    The tap number (1 origin).
  \param size   The chunk size in bytes.
  \param pData  The chunk data in the stream buffer.
*/
#line 54
ChunkStruct::ChunkStruct(int id, int tap, unsigned int size, void *pData) : status(GETTABLE), tapnum(tap)
{
    // (ListNodeS clears the link)

    ci.reqId = id; ci.size = size; ci.pData = pData;
}

// 0x833D6D00
#line 60
ChunkStruct::~ChunkStruct() { next = NULL; }

// 0x833D6D10
#line 62
void *ChunkStruct::operator new(unsigned int size) { return Manager::Allocate(size); }
// 0x833D6D48
#line 63
void ChunkStruct::operator delete(void *ptr) { Manager::Free(ptr); }

// 0x833D6D70
/**
  \brief Makes a tap of a stream.
  \param strm  The stream.
  \param num   The number of taps the stream already has (the new tap's number is num + 1).
*/
#line 75
TapStruct::TapStruct(Stream *strm, int num) : stream(strm), tapnum(num + 1), gettable(0), gettablechunk(NULL)
{
}

// 0x833D6D90
#line 78
TapStruct::~TapStruct()
{
    stream = NULL;
    gettablechunk = NULL; next = NULL;
}

// 0x833D6DA8
#line 84
void *TapStruct::operator new(unsigned int size) { return Manager::Allocate(size); }
// 0x833D6DE0
#line 85
void TapStruct::operator delete(void *ptr) { Manager::Free(ptr); }

// 0x833D6E08
/**
  \brief Makes a filter of a stream.
  \param _func     Decides, with _context, whether a chunk goes to the tap.
  \param _context  Context parameter passed to _func.
  \param tap       The destination tap number (1 origin).
*/
#line 97
FilterStruct::FilterStruct(bool (*_func)(void *, void *), void *_context, int tap) : func(_func), context(_context), tapnum(tap)
{
}

// 0x833D6E20
#line 100
FilterStruct::~FilterStruct()
{
    context = NULL; next = NULL;
}

// 0x833D6E30
#line 104
void *FilterStruct::operator new(unsigned int size) { return Manager::Allocate(size); }
// 0x833D6E68
#line 105
void FilterStruct::operator delete(void *ptr) { Manager::Free(ptr); }

// 0x833D6E90
/**
  \brief The parsing function used when the user passes none: cuts the data into 2 KB chunks.
  \param datasize   Bytes of parsable data.
  \param blocksize  Receives the chunk size.
  \return           PARSE_RETURN_CHUNK, or PARSE_RETURN_MORE_DATA_NEEDED below 2 KB of data.
*/
#line 147
static Stream::ParseReturnValue stream_default_parser(void *,
    unsigned int datasize,
    Stream::RequestId,
    void *,
    Stream::FILTERFUNC *,
    void *,
    unsigned int *blocksize)
{
    const unsigned int DEFAULT_DATA_SIZE = 2*1024;

    if (datasize >= DEFAULT_DATA_SIZE)
    {
        *blocksize = DEFAULT_DATA_SIZE;
        return Stream::PARSE_RETURN_CHUNK;
    }

    return Stream::PARSE_RETURN_MORE_DATA_NEEDED;
}

// 0x833D6EB0
/**
  \brief Validates a stream handle (a tap) and locates its stream.
  \param tapstruct  The handle: a TapStruct.
  \return           The stream.
*/
#line 169
Stream *Stream::GetStreamHeaderFromHandle(const Stream *tapstruct) const
{
    EA_ASSERT_MSG(tapstruct != 0, "Invalid handle");

    //lint -e{826} suspicious pointer-to-pointer conversion
    Stream *strm = reinterpret_cast<const TapStruct *>(tapstruct)->stream;
    EA_ASSERT_MSG(strm->id == STREAM_ID, "Invalid stream handle");

    return strm;
}

// 0x833D6F88
/**
  \brief Determines whether a pointer lies between a start and an end pointer of the circular
         buffer (the interval may wrap; the end is not part of it, start == end is empty).
  \return  True if ptr is in [startptr, endptr).
*/
#line 183
static bool inbetween(
    const unsigned char *startptr,
    const unsigned char *endptr,
    const unsigned char *ptr)
{
    if (startptr <= endptr)
        return (ptr >= startptr) && (ptr < endptr);
    else
        return (ptr >= startptr) || (ptr < endptr);
}

// 0x833DD488
/**
  \brief Decrements the buffer usage by an amount; when that crosses the greedy threshold, greedy
         mode is enabled and a pending file operation is boosted to the high priority.
  \param amount  The bytes no longer in use.
*/
#line 199
void Stream::decbufferusage(int amount)
{
    int             oldbufferusage;
    int             bufferusage;
    int             greedylevel;

    this->mutex.Lock();
    oldbufferusage = this->bufferusage;
    bufferusage = oldbufferusage - amount;
    this->bufferusage = bufferusage;
    this->mutex.Unlock();

    greedylevel = this->greedylevel;
    if ((oldbufferusage >= greedylevel) && (bufferusage < greedylevel))
    {
        this->greedystate = true;
        if (this->state == Stream::STATE_RUNNING)
            this->mAsyncOp.SetPriority(this->priorityhigh);
    }
}

// 0x833D6FD0
/**
  \brief Takes a request off the free list and gives it a unique request ID (never 0, which
         means no request).
  \return  The request, or NULL if none is free.
*/
#line 227
RequestStruct *Stream::getfreerequest()
{
    RequestStruct   *req;

    this->mutex.Lock();

    if (this->freereq == NULL)
    {
        req = NULL;
    }
    else
    {
        req = this->freereq;
        this->freereq = req->next;

        requestidcounter += 256;
        if (requestidcounter == 0) requestidcounter = 256;
        req->id = (req->id & 0xff) | requestidcounter;
    }

    this->mutex.Unlock();

    return req;
}

// 0x833D7060
/**
  \brief Appends a request to the request queue and places it in the pending state.
  \param req  The request.
*/
#line 255
void Stream::queuerequest(RequestStruct *req)
{
    req->state = Stream::REQUESTSTATE_PENDING;
    req->next = NULL;

    this->mutex.Lock();

    if (this->lastreq == NULL)  // queue empty
    {
        req->prev = NULL;
        this->firstreq = req;
        this->curreq = req;
        this->lastreq = req;
    }
    else
    {
        req->prev = this->lastreq;
        this->lastreq->next = req;
        this->lastreq = req;
    }

    this->mutex.Unlock();
}

// 0x833D70E8
/**
  \brief Locates a request of the request queue by its ID.
  \param requestid  The request ID.
  \return           The request, or NULL if it is not in the queue.
*/
#line 282
RequestStruct *Stream::locaterequest(Stream::RequestId requestid)
{
    RequestStruct   *req;
    int             index;

    // Extract the index from the request ID to locate the request.
    index = requestid & 0xff;
    if (index >= this->requests) return NULL;
    req = &this->request[index];

    // Make sure the request ID matches and the request is not
    // in the free list.
    if (requestid != req->id) return NULL;
    if (req->state == Stream::REQUESTSTATE_FREE) return NULL;

    return req;
}

// 0x833D7130
/**
  \brief Removes a request from the request queue and puts it on the free list. The caller holds
         the lock.
  \param req  The request.
*/
#line 305
void Stream::freerequest(RequestStruct *req)
{
    EA_ASSERT(req->state != REQUESTSTATE_FREE);

    if (req == this->firstreq) this->firstreq = req->next;
    else req->prev->next = req->next;

    if (req == this->lastreq) this->lastreq = req->prev;
    else req->next->prev = req->prev;

    if (req == this->curreq)
    {
        if (req->next == NULL) this->curreq = req->prev;
        else this->curreq = req->next;
    }

    req->state = Stream::REQUESTSTATE_FREE;
    req->next = this->freereq;
    this->freereq = req;
}

// 0x833DB848
/**
  \brief Parses as many chunks in the tail end of the data buffer as possible, stopping when it
         cannot parse another chunk; the next call continues from the current tail pointer.

  Runs on the file callback thread and on the thread where chunks are released. If the user
  cancels the current request, the request state changes to cancelled and the tail pointer stops
  advancing immediately.

  \return  Why parsing stopped.
*/
#line 337
Stream::ParseStopReason Stream::parsechunks()
{
    RequestStruct * req;
    TapStruct *     tap;
    ChunkStruct *   chunk;
    unsigned int    chunksize;
    int             tapnum = 1;
    int             oldbufferusage;
    int             bufferusage;
    int             greedylevel;
    Stream::ParseReturnValue ret = Stream::PARSE_RETURN_MORE_DATA_NEEDED;
    ParseStopReason stopreason = CONTINUE;











    // if datatail is ahead of dataend, don't do any parsing.
    if (this->datatail >= this->dataend)
        stopreason = NEED_MORE_DATA;

    req = this->curreq;

    // Loop until the tail pointer catches up to the end pointer
    // or the user cancels the request
    while ((stopreason == CONTINUE) && (req->state != Stream::REQUESTSTATE_CANCELLED))
    {
        chunksize = 0;
        detail::ListSingleIterator<FilterStruct> filterItr;
        for (filterItr = this->filter.Begin(); *filterItr != NULL; ++filterItr)
        {
            // The first filter whose parse finds a chunk (or the end of the request) decides
            // the tap the chunk goes to.

            ret = req->parsefunc(this->datatail, static_cast<unsigned int>(this->dataend - this->datatail), req->id, req->parsecontext, (*filterItr)->func, (*filterItr)->context, &chunksize);

            if (ret != Stream::PARSE_RETURN_MORE_DATA_NEEDED)
            {
                if (ret == Stream::PARSE_RETURN_CHUNK)
                {
                    // make sure the returned chunk size is reasonable.

                    EA_ASSERT_MSG(chunksize != 0, "Error - returned chunk size is 0.  Must be at least 1 byte.");
                }


                EA_ASSERT_MSG(chunksize <= static_cast<unsigned int>(this->dataend - this->datatail), "Error - returned chunk size is larger than the amount of parsable data.");

                tapnum = (*filterItr)->tapnum;
                break;  // for loop.
            }
        }

        // if there wasn't enough data to get the next
        // complete chunk then break out of the loop.
        if (ret == Stream::PARSE_RETURN_MORE_DATA_NEEDED)
        {
            if (this->curreq->endoffile)
            {
                // if the users' parser does not or cannot detect the end-of-stream condition,
                // and the end of the file has been reached, all the remaining data is put into
                // a single chunk and output on tap 1.

                tapnum = 1;
                chunksize = static_cast<unsigned int>(this->dataend - this->datatail);
                ret = Stream::PARSE_RETURN_CHUNK_END_REQ;

                // If the chunksize is 0, return at this point (no 0-sized chunks on the queue).
                if (chunksize == 0)
                    return END_CHUNK_FOUND;
            }
            else
            {
                // even if bufferusage is 0 here, it could be that the just-released chunk will
                // allow the tail to be moved around to the start of the buffer and the streamer
                // can continue.
                stopreason = NEED_MORE_DATA;
                break;
            }
        }

        this->mutex.Lock();

        // Make the chunk gettable (unless request canceled).
        // If nothing is currently gettable on this tap,
        // the get pointer must be set.
        if (req->state == Stream::REQUESTSTATE_CANCELLED)
        {
            // Exit if canceled.
            this->mutex.Unlock();
            stopreason = NEED_MORE_DATA;
            break;
        }

        chunk = new ChunkStruct(req->id, tapnum, chunksize, this->datatail);
        this->chunk.Append(chunk);

        tap = this->tap.GetNode(tapnum - 1);

        tap->gettable += static_cast<int>(chunksize); req->gettable += static_cast<int>(chunksize);
        EA_ASSERT(tap->gettable >= 0);
        EA_ASSERT(req->gettable >= 0);

        if (tap->gettable == static_cast<int>(chunksize))
        {
            tap->gettablechunk = chunk;
        }

        // Check the tap's gettable amount against its gettable chunks.
        {
            int tmp_gettable(0);
            ChunkStruct *cs = tap->gettablechunk;

            if (cs != NULL)
            {
                EA_ASSERT(cs->status == GETTABLE);
            }

            while (cs != NULL)
            {
                if (cs->status == GETTABLE && cs->tapnum == tap->tapnum)
                {
                    tmp_gettable += cs->ci.size;
                }
                cs = static_cast<ChunkStruct *>(cs->next);
            }

            EA_ASSERT(tap->gettable == tmp_gettable);
        }












        this->datatail += chunksize;

        // Increment the buffer usage value and switch off greedy
        // mode if the greedy threshold was crossed.
        oldbufferusage = this->bufferusage;
        bufferusage = oldbufferusage + static_cast<int>(chunksize);
        this->bufferusage = bufferusage;
        greedylevel = this->greedylevel;
        if ((oldbufferusage < greedylevel) && (bufferusage >= greedylevel))
            this->greedystate = false;

        // mark the chunk as gettable so Stream::GetChunk can return it.
        chunk->status = GETTABLE;
        this->mutex.Unlock();

        if (ret == Stream::PARSE_RETURN_CHUNK_END_REQ)
            stopreason = END_CHUNK_FOUND;

        // (the binary always has this check)
        else if (this->datatail > this->dataend)
        {
            EA_FAIL_MSG("this->datatail has somehow gotten ahead of this->dataend in the parser");
        }
    }


    return stopreason;
}

// 0x833D9688
/**
  \brief File open callback: called when the open issued by startnextrequest or closecallback is
         done. A file that was not found frees its request and moves on to the next one.
  \param op  The operation (its context is the stream).
*/
#line 519
void Stream::opencallback(AsyncOp *op)
{
    Stream *strm = static_cast<Stream *>(op->GetContext());

    strm->fhandle = op->GetResultHandle();

    if (strm->fhandle == 0)
    {
        // the file was not found.  Move on to the next request.
        strm->mutex.Lock();

        // invalidate the file name so that if the next file happens to
        // have the same (meaning it won't be found either), startnextrequest
        // will still attempt to open it and we'll get back here.

        strm->fname[0] = '\0';
        if (strm->state == STATE_RUNNING)
            strm->state = STATE_IDLE;

        // Free the request.  This is necessary because otherwise you
        // may run out of request structures and yet have no active streams
        strm->freerequest(strm->curreq);

        strm->mutex.Unlock();

        // go on to the next request
        if (strm->greedystate) strm->startnextrequest(strm->priorityhigh);
        else strm->startnextrequest(strm->prioritylow);
    }
    else
    {

        strm->flags &= ~STREAM_FLAG_USER_FILE_HANDLE;
        strm->filesize = GetSize(strm->fhandle);
        // File handle is valid, so start reading the new request
        strm->restartstream(strm->priorityhigh);
    }
}

// 0x833DE508
/**
  \brief File close callback: called when the close issued by startnextrequest is done. Opens
         the file of the current request, or starts reading the caller's file handle.
  \param op  The operation (its context is the stream).
*/
#line 562
void Stream::closecallback(AsyncOp *op)
{
    Stream    *strm = static_cast<Stream *>(op->GetContext());

    if (strm->curreq->fhandle == NULL)
    {
        // Open the new stream file.

        strm->mAsyncOp.Open(strm->fname, AsyncOp::FOPEN_READONLY, &opencallback, strm, strm->priorityhigh);
    }
    else
    {
        strm->flags |= STREAM_FLAG_USER_FILE_HANDLE;
        strm->fhandle = strm->curreq->fhandle;
        strm->filesize = GetSize(strm->fhandle);

        // File handle is valid, so start reading the new request
        strm->restartstream(strm->priorityhigh);
    }
}

// 0x833DF048
/**
  \brief Handles a completed read: advances the buffer pointers, parses the new data and then
         continues the request, starts the next one, or (buffer full) leaves the stream stopped.
*/
#line 583
void Stream::readcallback()
{
    RequestStruct   *req;
    __int64         bytesread;
    __int64         skipbytes(0);

    req = this->curreq;
    // The read left bytesread bytes at dataend. File reads start at an aligned file offset
    // (restartstream rounds foffset down to RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT), so the
    // skipbytes bytes before foffset are not data of the request: datatail skips them.









    // Determine bytes read and detect end of file.
    if (req->type == MEMREAD)
    {
        bytesread = this->readsize;
        req->endoffile = ((this->foffset + bytesread) >= req->parm);
    }
    else
    {
        bytesread = static_cast<int>(this->mAsyncOp.GetResultSize());
        req->endoffile = (bytesread < this->readsize);
        skipbytes = this->foffset & (RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT-1);
    }

    // Advance pointers.

    this->foffset += (bytesread-skipbytes);
    this->dataend += bytesread;
    this->datatail += skipbytes;
    // Parse chunks in the tail end of the data buffer.
    ParseStopReason stopreason = parsechunks();

    // If the current request was canceled, proceed to the next request.
    if (req->state == Stream::REQUESTSTATE_CANCELLED)
    {
        startnextrequest(this->priorityhigh);
        return;
    }

    if ((stopreason == END_CHUNK_FOUND) || req->endoffile)
    {
        // If an end of file condition was detected, mark the request as
        // completed and proceed to the next request.
        // Don't mark a canceled request as completed. We have to be
        // careful because the cancel can occur at any time.
        // Any unparsed data at the end of the current request is ignored.


        this->mutex.Lock();
        if (req->state != Stream::REQUESTSTATE_CANCELLED)
            req->state = Stream::REQUESTSTATE_COMPLETED;
        this->mutex.Unlock();

        startnextrequest(this->priorityhigh);
    }
    else if (stopreason == NEED_MORE_DATA)
    {
        // Continue reading the current request.
        restartstream(this->priorityhigh-1);
    }

    else
    {
        EA_FAIL_MSG("illegal value from parsechunks");
    }

}

// 0x833DF1E8
/**
  \brief File read callback: called when the read issued by restartstream is done (restartstream
         calls readcallback directly for memory reads).
  \param op  The operation (its context is the stream).
*/
#line 665
void Stream::filereadcallback(AsyncOp *op)
{
    static_cast<Stream *>(op->GetContext())->readcallback();
}

// 0x833DE5A0
/**
  \brief Starts executing the next pending request of the request queue, or places the stream in
         the idle state if none is pending. Opens (and first closes) files as needed.
  \param priority  The priority of the file operations.
*/
#line 673
void Stream::startnextrequest(int priority)
{
    RequestStruct   *req = NULL;
    bool nopendingrequest;

    this->mutex.Lock();

    // Find the next request to execute: the current one if it is still pending, else the one
    // after it. When there is none, the stream goes idle.









    if (this->curreq == NULL)
        nopendingrequest = 1;
    else if (this->curreq->state == Stream::REQUESTSTATE_PENDING)
        nopendingrequest = 0;
    else if (this->curreq->next == NULL)
        nopendingrequest = 1;
    else
    {

        this->curreq = this->curreq->next;
        nopendingrequest = 0;
    }

    if (nopendingrequest)
        this->state = Stream::STATE_IDLE;
    else
    {
        // round up datatail to the next alignment boundary
        // TODO: check that this doesn't cause datatail to go past datastart,
        // which might cause problems later on.
        this->datatail = reinterpret_cast<unsigned char *>((reinterpret_cast<unsigned int>(this->datatail) + Stream::BUFFERALIGN - 1) & ~(Stream::BUFFERALIGN - 1));
        req = this->curreq;
        req->datastart = this->datatail;
        req->state = Stream::REQUESTSTATE_EXECUTING;
        req->endoffile = 0;
    }


    this->mutex.Unlock();

    if (nopendingrequest) return;

    EA_ASSERT_MSG(req != NULL, "Internal Streamer Error - req is NULL, but nopendingrequest is false");

    // Delete any junk from the previous request
    // in the tail end of the data buffer.
    this->dataend = this->datatail;

    if (req->type == MEMREAD)
    {
        this->foffset = 0;
        //lint -e{571}


        this->filesize = static_cast<unsigned __int64>(req->parm);
    }
    else
    {
        // If the file name has changed, close the old file and open
        // the new one before reading (runs on the callback thread).
        // A request with the caller's file handle reads that handle.



        this->foffset = req->parm;



        if (req->fhandle != NULL)
        {
            this->fname[0] = '\0';
            if ((this->fhandle == NULL) || (this->flags & STREAM_FLAG_USER_FILE_HANDLE) == STREAM_FLAG_USER_FILE_HANDLE)
            {
                // We don't need to close the existing handle, (if any)
                this->flags |= STREAM_FLAG_USER_FILE_HANDLE;
                this->fhandle = req->fhandle;
                this->filesize = GetSize(this->fhandle);
            }
            else
            {
                // The streamer owns its file handle: close it first (closecallback continues).
                this->mAsyncOp.Close(this->fhandle, closecallback, this, priority);
                return;
            }
        }
        else
        {
            // the new request may need to be opened first.
            if (strcmp(req->fname, this->fname) != 0)
            {
                strcpy(this->fname, req->fname);


                if ((this->fhandle == NULL) || ((this->flags & STREAM_FLAG_USER_FILE_HANDLE) == STREAM_FLAG_USER_FILE_HANDLE))
                {
                    // nothing to close, skip directly to open

                    this->mAsyncOp.Open(this->fname, AsyncOp::FOPEN_READONLY, opencallback, this, priority);
                }
                else
                {
                    // The streamer owns this file handle, so it must be closed before
                    // this request's file can be opened.
                    this->mAsyncOp.Close(this->fhandle, closecallback, this, priority);
                }
                return;
            }
        }
    }

    // Start reading the new request.

    restartstream(priority);
}

// 0x833D7230
/**
  \brief Rounds a 64-bit value down to a multiple of a power of 2.
  \param p          The value.
  \param alignment  The alignment (a power of 2).
  \return           The rounded value.
*/
#line 805
unsigned __int64 UInt64AlignDown(unsigned __int64 p, unsigned __int64 alignment)
{
    return p & ~(alignment - 1);
}

// 0x833DF1F0
/**
  \brief Attempts to read some more data into the stream buffer.

  The streamer runs in a big loop which starts when this function issues an async read: the read
  callback processes the data and calls this function again, until the buffer fills up and the
  streamer stops, or the request completes. When a request completes, the streamer starts the
  next request or goes idle if none is pending. A stopped stream is restarted when a chunk is
  released; an idle stream is restarted when a new request is queued.

  \param priority  The priority of the read.
*/
#line 810
void Stream::restartstream(int priority)
{
    RequestStruct *req;
    const unsigned char *reqend;
    int largestread;
    int tailsize;
















    // Advance the start pointer past any released chunks to free-up space
    // in the circular buffer.
    this->mutex.Lock();

    ChunkStruct *chunk = this->chunk.GetHead();
    while (chunk != NULL)
    {
        if ((chunk->status == GETTABLE) || (chunk->status == RECEIVED))
        {
            this->datastart = static_cast<unsigned char *>(chunk->ci.pData);
            break;
        }

        this->chunk.Pop();

        if (this->chunk.GetHead() == NULL)
        {
            // If this is the last chunk in the list, update the datastart pointer
            unsigned char *start = static_cast<unsigned char *>(chunk->ci.pData) + chunk->ci.size;

            //lint -e{923}
            this->datastart = reinterpret_cast<unsigned char *>(reinterpret_cast<unsigned int>(start) & ~DATAALIGNMASK);
        }

        delete chunk;

        chunk = this->chunk.GetHead();
    }

    // Free any requests that are now entirely behind the start pointer.
    for (;;)
    {
        req = this->firstreq;
        if (req->next == NULL) break;
        if (req->next->state == Stream::REQUESTSTATE_PENDING) break;
        reqend = req->next->datastart;
        if (inbetween(this->datastart, this->dataend, reqend-1)) break;
        freerequest(req);
    }

    this->mutex.Unlock();

    // Determine the largest possible read into the circular buffer.
    if (this->datastart > this->dataend)
    {
        // Data wraps: we can read to datastart-1.
        largestread = static_cast<int>((this->datastart - this->dataend) - (Stream::BUFFERALIGN + 1));
    }
    else
    {
        // Data does not wrap: we can read to the end of the buffer
        largestread = static_cast<int>((this->bufferend - this->dataend) - Stream::BUFFERALIGN);

        // If we can't read a full block, attempt to move the tail end
        // of the buffer to the start of the buffer.
        if (largestread < this->readblocksize)
        {
            // If there isn't enough room, stop the stream.
            tailsize = static_cast<int>(this->dataend - this->datatail);

            if (((this->datastart - this->bufferstart) - (Stream::BUFFERALIGN + 1)) >= tailsize)
            {
                // Move the tail back to the start of the buffer.
                // set bufferstart so that the next read will be aligned to a
                // Stream::BUFFERALIGN offset

                if (((tailsize % Stream::BUFFERALIGN) == 0) || (this->curreq->type == MEMREAD))
                {
                    this->bufferstart = this->actualbufferstart;
                }
                else
                {
                    //lint -e{961} operator precedence

                    this->bufferstart = this->actualbufferstart + Stream::BUFFERALIGN - (tailsize % Stream::BUFFERALIGN);
                }


                memcpy(this->bufferstart, this->datatail, static_cast<unsigned int>(tailsize));

                this->datatail = this->bufferstart;
                this->dataend = this->datatail + tailsize;

                // Now recompute the largest read.

                largestread = static_cast<int>((this->datastart - this->dataend) - (Stream::BUFFERALIGN + 1));
            }
        }
    }

    // If we can't read a full block, stop the stream.

    if (largestread < this->readblocksize)
    {
        // if there is no more data to be released, and we still don't have
        // room to read more data, we're deadlocked.  Alert the user with a
        // nice abort message.  The casual reader might think it odd that
        // this situation could occur: how can the stream buffer be empty and
        // there is still not enough room to read another block?  Well, it's
        // because the next read must to dataend, and it could be that there
        // is some room at the start of the buffer, but if dataend is pointing
        // near the end of the stream buffer, there wouldn't be enough room
        // to read another block.  How about moving the tail back around to
        // the start of the stream buffer?  We already tried that above and
        // found that the tail size (all the unparsed data) wouldn't fit in
        // the space available between the start of the stream buffer and
        // datatail (the start of the unparsed data).  So we're stuck.  Can't
        // read to dataend and can't move datatail (and dataend) back to the
        // start of the buffer.  The only thing we can do is tell the user
        // to increase stream buffer size.
        //
        // To prevent this situation, the stream buffer size needs to be a
        // minimum of:
        // 2 * (largest chunk in the stream) +
        // 1 * (read block size) +
        // 256 bytes (for alignment purposes)
        if (!this->bufferusage)
        {
            EA_FAIL_MSG("The streamer is deadlocked.  There is no more data waiting to be released and there is still not enough room to read in another block of data to the end of the previously-read data.  Make the stream buffer larger.");
        }

        this->state = Stream::STATE_STOPPED;
        return;
    }

    req = this->curreq;

    if (req->type == MEMREAD)
    {
        // For memory reads, read as much as possible (without going past the
        // end of the source) and explicitly call the read callback function.
        // The calls will recurse until the buffer fills up or the request
        // completes.

        if ((this->foffset + largestread) > req->parm)
            this->readsize = req->parm - this->foffset;
        else this->readsize = largestread;


        memcpy(this->dataend, req->address, static_cast<unsigned int>(this->readsize));
        req->address += this->readsize;

        readcallback();
    }
    else
    {
        // For file reads, read one block at a time, from the file offset rounded down to the
        // read alignment (readcallback skips the bytes before foffset).










        this->readsize = this->readblocksize;
        EA_ASSERT_MSG((reinterpret_cast<intptr_t>(this->dataend) % Stream::BUFFERALIGN) == 0, "Misaligned read");





        this->mAsyncOp.Read(this->fhandle, this->dataend, UInt64AlignDown(static_cast<unsigned __int64>(this->foffset), RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT), static_cast<unsigned __int64>(this->readsize), filereadcallback, this, priority);
    }
}

// 0x833D9758
/**
  \brief Stream constructor: sets up the circular buffer, the request array (all requests on the
         free list) and the dummy tap and filter. Used by Create.
*/
#line 1003
Stream::Stream(int numrequests, void *buffer, int bufsize,
    int read_size, Stream::PARSEFUNC *parse, void *_parsecontext) :
    id(STREAM_ID), flags(0), mutex(), request(), requests(numrequests), filter(), tap(), chunk(), mAsyncOp()
{

    request = static_cast<RequestStruct *>(Manager::Allocate(static_cast<unsigned int>(requests) * sizeof(RequestStruct)));



    actualbufferstart = static_cast<unsigned char *>(buffer);
    bufferstart = actualbufferstart;
    bufferend = bufferstart + bufsize;
    state = Stream::STATE_IDLE;
    prioritylow = Stream::STREAM_PRIORITYLOW;
    priorityhigh = Stream::STREAM_PRIORITYHIGH;
    greedylevel = 0;
    greedystate = 0;
    bufferusage = 0;
    datastart = bufferstart;
    datatail = bufferstart;
    dataend = bufferstart;
    firstreq = NULL;
    curreq = NULL;
    lastreq = NULL;
    freereq = &request[0];
    parsefunc = (parse != NULL) ? parse : stream_default_parser;
    parsecontext = _parsecontext;

    memset(fname, 0, FILESYS_MAX_PATH);
    fhandle = NULL;

    readblocksize = read_size;

    if (readblocksize == 0)
    {
        // calculate a reasonable read block size: there must be room for
        // a minimum of 3 read blocks, and we want the readblocksize to be
        // an even multiple of 2K, so divide the buffer size by 6 and round
        // up to the next 2K boundary (larger reads mean fewer seeks, smaller
        // ones waste less of the buffer: 6 blocks is the trade-off).



        readblocksize = ((bufsize / 6) + 2047) & ~2047;
    }

    // Make sure there is room for at least three blocks
    EA_ASSERT_MSG((bufsize / readblocksize) >= 3, "Buffer is too small");

    for (int i = 0; i < requests; ++i)
    {
        RequestStruct *req = &request[i];
        req->id = i;
        req->state = Stream::REQUESTSTATE_FREE;
        req->next = &request[i+1];
        req->gettable = 0;
    }
    request[requests-1].next = NULL;

    // make dummy tap & filter structures.  If the
    // user sets a new filter, it'll replace this dummy
    // one.  Any filters set after the first one will
    // be appended to the filter list.

    tap.Append(new TapStruct(this, 0));
    filter.Append(new FilterStruct(NULL, NULL, 1));
}

// 0x833D9B20
/**
  \brief Stream destructor: deletes the chunks, filters and taps and frees the request array.
*/
#line 1070
Stream::~Stream()
{
    // delete all chunkstructs owned by the stream
    ChunkStruct *cs = chunk.Pop();
    while (cs != NULL)
    {

        EA_ASSERT_MSG(cs->status == RELEASED, "Internal error");
        delete cs;
        cs = chunk.Pop();
    }

    FilterStruct *fs = filter.Pop();
    while (fs != NULL)
    {
        delete fs;
        fs = filter.Pop();
    }

    TapStruct *ts = tap.Pop();
    while (ts != NULL)
    {
        delete ts;
        ts = tap.Pop();
    }

    // Free the request array.
    Manager::Free(request);
    request = NULL;

    actualbufferstart = NULL;
    bufferstart = NULL;
    bufferend = NULL;
    datastart = NULL;
    datatail = NULL;
    dataend = NULL;
    firstreq = NULL;
    curreq = NULL;
    lastreq = NULL;
    freereq = NULL;
    parsecontext = NULL;
    fhandle = NULL;
}

// 0x833D9E90
/**
  \brief Creates a new stream using the specified buffer.

  The stream buffer must be aligned to Stream::BUFFERALIGN bytes and be at least 6 KB; to avoid a
  deadlock it must hold 2 x the largest chunk plus 1 x the read block size plus 256 bytes. A
  request is not freed until all of its chunks as well as chunks from previous requests have been
  released, so at least two requests are needed. When the stream is no longer required, it must
  be destroyed using Stream::Destroy.

  \param requests       Maximum number of queued requests (2 to 255).
  \param buffer         Circular buffer location.
  \param bufsize        Size of the circular buffer in bytes.
  \param readblocksize  Size of a read block (0: calculated from the buffer size).
  \param parsefunc      Parsing function (NULL: a default parser making 2 KB chunks).
  \param parsecontext   Parse function context parameter.
  \return               The handle of the first output tap.
*/
#line 1169
Stream *Stream::Create(
    int requests,
    void *buffer,
    int bufsize,
    int readblocksize,
    PARSEFUNC *parsefunc,
    void *parsecontext
    )
{
    //lint -e{923}  cast from pointer to int







    EA_ASSERT_MSG((reinterpret_cast<intptr_t>(buffer) & (Stream::BUFFERALIGN-1)) == 0, "Stream buffer must be aligned to Stream::BUFFERALIGN bytes");

    EA_ASSERT_MSG(bufsize >= (6*1024), "Stream buffer must be at least 6K in size");

    EA_ASSERT_MSG((2 <= requests) && (requests < MAX_REQUESTS), "Number of requests must be between 2 and 255");

    // Fill the buffer with a pattern (stale data is easy to recognize).
    memset(buffer, 0x55, bufsize);



    Stream *strm = new Stream(requests, buffer, bufsize, readblocksize, parsefunc, parsecontext);

    // What the heck is going on here?  The design of the streamer calls
    // for multiple entry points into the object (refer to CreateTap).  Reads
    // may be initiated from any tap so every tap that belongs to a stream
    // must have a pointer to it.  Therefore what we are returning is an
    // object that contains a pointer to the actual stream object.  If we
    // wanted to make the streamer truly object-oriented in the future,
    // we need to have GetChunk and many other stream functions take an
    // index into what tap they are to use in addition to the stream object.








    return reinterpret_cast<Stream *>(strm->tap.GetHead());
}

// 0x833DA010
/**
  \brief Sets the filter of a tap (deprecated: use SetFilter(FILTERFUNC *, void *) on the tap).
  \param tapnum   The tap number (1 origin).
  \param func     Function to call for this filter.
  \param context  Context parameter passed through to func.
*/
#line 1221
void Stream::SetFilter(
    int tapnum,
    FILTERFUNC *func,
    void *context
    )
{
    Stream *strm = GetStreamHeaderFromHandle(this);
    FilterStruct *filt;

    EA_ASSERT_MSG((1 <= tapnum) && (tapnum <= static_cast<int>(strm->tap.GetCount())), "invalid tap number");

    EA_ASSERT_MSG(strm->state == Stream::STATE_IDLE, "stream must be idle to set a filter");



    if (strm->filter.GetHead()->func == NULL)
    {
        // if the first filter function is NULL (the constructor's dummy filter), replace it
        // with this new one: it is taken off the list, set and appended again.
        filt = strm->filter.Pop();
        filt->func = func;
        filt->context = context;
        filt->tapnum = tapnum;
    }
    else
    {
        filt = new FilterStruct(func, context, tapnum);
    }

    strm->filter.Append(filt);
}

// 0x833DA1C8
/**
  \brief Sets which chunks a filter captures for this tap. The stream parsing function is called
         for each filter; the first filter which recognizes the data takes the chunk to its tap.
         The last filter must be NULL so that it captures all remaining chunks. Filters can only
         be set while the stream is idle.
  \param func     Function to call for this filter.
  \param context  Context parameter passed through to func.
*/
#line 1267
void Stream::SetFilter(
    FILTERFUNC *func,
    void *context
    )
{
    Stream *strm = GetStreamHeaderFromHandle(this);
    FilterStruct *filt;

    EA_ASSERT_MSG(strm->state == Stream::STATE_IDLE, "stream must be idle to set a filter");


    int tapnum = reinterpret_cast<TapStruct *>(this)->tapnum;

    if (strm->filter.GetHead()->func == NULL)
    {
        // if the first filter function is NULL, replace it with
        // this new one.
        filt = strm->filter.Pop();
        filt->func = func;
        filt->context = context;
        filt->tapnum = tapnum;
    }
    else
    {
        filt = new FilterStruct(func, context, tapnum);
    }

    strm->filter.Append(filt);
}

// 0x833DE810
/**
  \brief Destroys a stream so that its storage can be reclaimed. It is safe to destroy a stream at
         any time: the stream is killed first, and this waits for it to stop running and for its
         own file to be closed.
*/
#line 1304
void Stream::Destroy()
{
    Stream *strm = GetStreamHeaderFromHandle(this);





    Kill();

    // Block until the stream is stopped or idle
    while (strm->state == STATE_RUNNING)
    {
        EA::Thread::ThreadSleep();
    }

    strm->id = 0;

    if ((strm->fhandle != 0) && ((strm->flags & STREAM_FLAG_USER_FILE_HANDLE) == 0))
    {
        // Do a blocking close here.  We cannot return from Destroy
        // until all resources allocated by the stream have been
        // released.
        strm->mAsyncOp.Close(strm->fhandle, NULL, NULL, 0);
        strm->mAsyncOp.GetStatus(EA::Thread::kTimeoutNone);
    }

    delete strm;
}

// 0x833D7370
/**
  \brief Sets the priorities of the stream's file operations: low normally, high in greedy mode.
  \param prioritylow   The normal priority.
  \param priorityhigh  The greedy priority.
*/
#line 1353
void Stream::SetPriority(int prioritylow, int priorityhigh)
{
    Stream *strm = GetStreamHeaderFromHandle(this);


    EA_ASSERT_MSG(prioritylow <= priorityhigh, "prioritylow is a higher priority than priorityhigh.");

    strm->prioritylow = prioritylow;
    strm->priorityhigh = priorityhigh;
}

// 0x833DE8D8
/**
  \brief Sets the buffer usage level at which the stream switches to and from greedy mode (to it
         when the usage crosses the level going down, out of it going up). Setting the level may
         change the greedy state at once.
  \param greedylevel  Threshold level for the mode switch (bytes).
*/
#line 1393
void Stream::SetGreedyLevel(int greedylevel)
{
    Stream *strm = GetStreamHeaderFromHandle(this);

    int oldgreedylevel = strm->greedylevel;
    int bufferusage = strm->bufferusage;
    strm->greedylevel = greedylevel;
    bool oldside = (bufferusage < oldgreedylevel);
    bool newside = (bufferusage < greedylevel);

    //lint -e{731} boolean argument to equal/not equal
    if (oldside != newside)
    {
        if (newside)
        {
            SetGreedyState();
        }
        else
        {
            SetNonGreedyState();
        }
    }
}

// 0x833DD500
/**
  \brief Enables greedy mode explicitly (normally SetGreedyLevel controls it) and boosts a pending
         read to the high priority.
*/
#line 1424
void Stream::SetGreedyState()
{
    Stream *strm = GetStreamHeaderFromHandle(this);

    strm->greedystate = 1;



    // Boost any pending request to the high priority level
    // when greedy mode is enabled.
    if (strm->state == STATE_RUNNING)
        strm->mAsyncOp.SetPriority(strm->priorityhigh);
}

// 0x833D73E8
/**
  \brief Disables greedy mode explicitly.
*/
#line 1443
void Stream::SetNonGreedyState()
{
    Stream *strm = GetStreamHeaderFromHandle(this);

    strm->greedystate = 0;
}

// 0x833DA398
/**
  \brief Creates another output tap of the stream.
  \return  The handle of the new tap.
*/
#line 1461
Stream *Stream::CreateTap()
{
    Stream *strm = GetStreamHeaderFromHandle(this);

    TapStruct *tap = new TapStruct(strm, static_cast<int>(strm->tap.GetCount()));

    strm->tap.Append(tap);

    return reinterpret_cast<Stream *>(tap);
}

// 0x833D7418
/**
  \brief Returns the number of this tap (deprecated).
*/
#line 1476
int Stream::TapNum() const
{
    return reinterpret_cast<const TapStruct *>(this)->tapnum;
}

// 0x833DF580
/**
  \brief Queues a request to read chunks from a file. The request starts executing as soon as the
         previously queued request terminates (at the end of the file, or when a chunk matching
         the end chunk ID is read).
  \param fname         The file name.
  \param offset        Offset to start reading from in the file.
  \param parse         Parse function for this request (NULL: the stream's).
  \param parsecontext  Context parameter for the parse function.
  \return              A request ID that identifies the request, or 0 if no request is free.
*/
#line 1506
Stream::RequestId Stream::QueueFile(
    const char *fname,
    __int64 offset,
    PARSEFUNC *parse,
    void *parsecontext
    )
{
    return QueueFile(fname, NULL, offset, parse, parsecontext);
}

// 0x833DE9A0
/**
  \brief Private helper of the QueueFile functions: fills in a free request and queues it, then
         restarts the stream if it was idle.
  \param fname         The file name ("" when fhandle is given).
  \param fhandle       The caller's file handle, or NULL.
  \param offset        Offset to start reading from in the file.
  \param parse         Parse function for this request (NULL: the stream's).
  \param parsecontext  Context parameter for the parse function (NULL: the stream's).
  \return              The request ID, or 0 if no request is free.
*/
#line 1518
Stream::RequestId Stream::QueueFile(
    const char *fname,
    Handle *fhandle,
    __int64 offset,
    PARSEFUNC *parse,
    void *parsecontext
    )
{
    Stream *strm = GetStreamHeaderFromHandle(this);

    // Locate a free request.
    RequestStruct *req = strm->getfreerequest();
    if (req == NULL) return 0;









    req->type = FILEREAD;
    strncpy(req->fname, fname, FILESYS_MAX_PATH-1);
    req->fname[FILESYS_MAX_PATH-1] = 0;
    req->fhandle = fhandle;
    req->parm = offset;
    req->parsefunc = (parse != NULL) ? parse : strm->parsefunc;
    req->parsecontext = (parsecontext != NULL) ? parsecontext : strm->parsecontext;
    strm->queuerequest(req);

    // If the stream is idle, restart it at the appropriate priority level.
    strm->mutex.Lock();
    State streamstate = strm->state;
    if (streamstate == STATE_IDLE) strm->state = STATE_RUNNING;
    strm->mutex.Unlock();

    if (streamstate == STATE_IDLE)
    {
        if (strm->greedystate) strm->startnextrequest(strm->priorityhigh);
        else strm->startnextrequest(strm->prioritylow);
    }

    return req->id;
}

// 0x833DEAA8
/**
  \brief Queues a request to read chunks from a file handle. The caller opens and closes the
         handle (the streamer does not), and keeps it open until the request has completed.
  \param handle        Handle to read from.
  \param offset        Offset to start reading from in the file.
  \param parse         Parse function for this request (NULL: the stream's).
  \param parsecontext  Context parameter for the parse function.
  \return              A request ID that identifies the request, or 0 if no request is free.
*/
#line 1585
Stream::RequestId Stream::QueueFile(
    const Handle *handle,
    __int64 offset,
    PARSEFUNC *parse,
    void *parsecontext
    )
{
    // cast away the constness of the handle so the member can be shared with a
    // non-const file handle that is owned by the stream.  We promise not to
    // modify the handle if it was passed in through this API.
    return QueueFile("", const_cast<Handle *>(handle), offset, parse, parsecontext);
}

// 0x833DEAC8
/**
  \brief Queues a request to read chunks from memory. The request terminates when length bytes
         are read or a chunk matching the end chunk ID is read; set length properly, or the
         streamer reads past the end of the source buffer.
  \param address       Address to start reading from.
  \param length        Length of the buffer.
  \param parse         Parse function for this request (NULL: the stream's).
  \param parsecontext  Context parameter for the parse function.
  \return              A request ID that identifies the request, or 0 if no request is free.
*/
#line 1621
Stream::RequestId Stream::QueueMem(
    void *address,
    unsigned int length,
    PARSEFUNC *parse,
    void *parsecontext
    )
{
    Stream *strm = GetStreamHeaderFromHandle(this);

    // Locate a free request.
    RequestStruct *req = strm->getfreerequest();
    if (req == NULL) return 0;


    EA_ASSERT_MSG(length != 0, "Must pass a valid stream length");







    // Fill in the request and queue it.
    req->type = MEMREAD;
    req->address = static_cast<unsigned char *>(address);
    req->parm = static_cast<int>(length);
    req->parsefunc = (parse != NULL) ? parse : strm->parsefunc;
    req->parsecontext = (parsecontext != NULL) ? parsecontext : strm->parsecontext;
    strm->queuerequest(req);

    // If the stream is idle, restart it.
    // The priority level is irrelevant for memory streams.
    strm->mutex.Lock();
    State streamstate = strm->state;
    if (streamstate == STATE_IDLE) strm->state = STATE_RUNNING;
    strm->mutex.Unlock();
    if (streamstate == STATE_IDLE) strm->startnextrequest(0);

    return req->id;
}

// 0x833DD548
/**
  \brief Cancels a queued request. A pending request is removed from the queue and freed; a
         completed or executing one is marked cancelled and its chunks that were not received are
         released (received chunks must be released as usual). Cancelling the executing request
         stops its reading and starts the next pending one. Cancelling a cancelled or freed
         request has no effect.
  \param requestid  ID of the request to cancel.
*/
#line 1680
void Stream::CancelRequest(RequestId requestid)
{
    Stream *strm = GetStreamHeaderFromHandle(this);
    TapStruct *tap = NULL;






    strm->mutex.Lock();

    RequestStruct *req = strm->locaterequest(requestid);

    if ((req == NULL) || (req->state == REQUESTSTATE_CANCELLED))
    {
        // Nothing to do.
    }
    else if (req->state == REQUESTSTATE_PENDING)
    {
        // Free the request and exit.
        strm->freerequest(req);
    }
    else  // completed or executing
    {
        // Place the request in the cancelled state.
        req->state = REQUESTSTATE_CANCELLED;

        // go through the chunk queue and release any chunks for this request
        bool ChunkGotten = false;

        ChunkStruct *chunk = strm->chunk.GetHead();

        while (chunk != NULL)
        {

            if ((chunk->ci.reqId == req->id) && (chunk->status == GETTABLE))
            {
                ChunkGotten = true;
                tap = strm->tap.GetNode(chunk->tapnum - 1);

                EA_ASSERT_MSG(tap != NULL, "Illegal tap index number");
                tap->gettable -= static_cast<int>(chunk->ci.size);
                EA_ASSERT(tap->gettable >= 0);
                strm->decbufferusage(static_cast<int>(chunk->ci.size));
                chunk->status = RELEASED;
            }

            //lint -e{1939} down cast detected
            chunk = static_cast<ChunkStruct *>(chunk->next);
        }

        if (ChunkGotten)
        {
            // If one or more chunks were taken off the get queue,
            // set each taps gettable chunk pointer to point to the next
            // gettable chunk
            detail::ListSingleIterator<TapStruct> TapItr;
            for (TapItr = strm->tap.Begin(); *TapItr != NULL; ++TapItr)
            {
                tap = *TapItr;

                if (tap->gettable > 0)
                {
                    if (tap->gettablechunk->status != GETTABLE)
                    {
                        int chunktap = tap->tapnum;
                        ChunkStruct *nextchunk = strm->chunk.GetHead();

                        // Iterate over the chunk queue until the next chunk is
                        // going to this tap and is gettable.

                        while ((nextchunk->tapnum != chunktap) || (nextchunk->status != GETTABLE))
                        {
                            //lint -e{1939} down cast detected
                            nextchunk = static_cast<ChunkStruct *>(nextchunk->next);

                            EA_ASSERT_MSG(nextchunk != NULL, "internal streamer error");
                        }

                        tap->gettablechunk = nextchunk;
                    }
                }
                else
                {
                    // There is no data at this tap.
                    tap->gettablechunk = NULL;
                }
            }
        }
    }

    // Check the gettable amount of the last tap touched against its gettable chunks.
    if (tap != NULL)
    {
        int tmp_gettable(0);
        ChunkStruct *cs = tap->gettablechunk;

        if (cs != NULL)
        {
            EA_ASSERT(cs->status == GETTABLE);
        }

        while (cs != NULL)
        {
            if (cs->status == GETTABLE)
            {
                tmp_gettable += cs->ci.size;
            }
            cs = static_cast<ChunkStruct *>(cs->next);
        }

        EA_ASSERT(tap->gettable == tmp_gettable);
    }


    strm->mutex.Unlock();
}

// 0x833DD880
/**
  \brief Cancels all requests of the stream and releases all chunks, including those that have
         been received but not released: the stream returns to the state it had after Create.
         Returns at once, so the stream may run for a short time before going idle.
*/
#line 1810
void Stream::Kill()
{
    volatile Stream *strm = GetStreamHeaderFromHandle(this);





    const RequestStruct *req = strm->lastreq;
    if (req == NULL) return;

    // Remove all pending requests and cancel the executing request.
    // When this is done, all remaining requests will be completed
    // or canceled.


    while ((req->state == REQUESTSTATE_PENDING) || (req->state == REQUESTSTATE_EXECUTING))
    {
        CancelRequest(req->id);
        req = strm->lastreq;
    }

    // Return all requests except the current one (which the streamer may
    // still be processing) to the free list. Make sure the current request
    // is in the canceled state.
    while (strm->firstreq != strm->curreq)
        const_cast<Stream *>(strm)->freerequest(strm->firstreq);

    strm->curreq->state = REQUESTSTATE_CANCELLED;

    // Release all chunks.


    detail::ListSingleIterator<TapStruct> TapItr;
    for (TapItr = const_cast<Stream *>(strm)->tap.Begin(); *TapItr != NULL; ++TapItr)
    {
        (*TapItr)->gettable = 0;
    }

    const_cast<Stream *>(strm)->decbufferusage(strm->bufferusage);

    const_cast<Stream *>(strm)->mutex.Lock();
    ChunkStruct *chunk = const_cast<Stream *>(strm)->chunk.GetHead();
    while (chunk != NULL)
    {
        // Mark every chunk as released.
        chunk->status = RELEASED;
        //lint -e{1939} down cast detected
        chunk = static_cast<ChunkStruct *>(chunk->next);
    }

    // A stopped stream must go idle.
    if (strm->state == STATE_STOPPED)
        strm->state = STATE_IDLE;
    const_cast<Stream *>(strm)->mutex.Unlock();
}

// 0x833D7420
/**
  \brief Gets the next chunk that the filters directed to this tap. When the chunk is no longer
         needed, it must be released with ReleaseChunk so that its space can be reused (only once
         all chunks read before it, of every tap, are released too).
  \return  The chunk, or NULL if no data is gettable at this tap.
*/
#line 1883
Stream::ChunkInfo *Stream::GetChunk()
{
    TapStruct       *tap = reinterpret_cast<TapStruct *>(this);

    Stream *strm = GetStreamHeaderFromHandle(this);

    strm->mutex.Lock();
    if (tap->gettable == 0)
    {
        strm->mutex.Unlock();
        return NULL;
    }

    ChunkStruct *chunk = tap->gettablechunk;

    EA_ASSERT_MSG(chunk != 0, "Stream claims there is gettable data, but the chunkqueue is empty");



    // mark the the chunk as being user-controlled.
    chunk->status = RECEIVED;
    int chunksize = static_cast<int>(chunk->ci.size);

    int gettable = tap->gettable - chunksize;
    tap->gettable = gettable;
    EA_ASSERT(tap->gettable >= 0);

    Stream::ChunkInfo *ci = &chunk->ci;   // modify the amount of data available for this request
    strm->request[chunk->ci.reqId & 0xff].gettable -= chunksize;
    EA_ASSERT(strm->request[chunk->ci.reqId & 0xff].gettable >= 0);

    // If there is still some gettable data, find it.
    if (gettable > 0)
    {
        int chunktap = tap->tapnum;
        //lint -e{1939} down cast detected
        ChunkStruct *nextchunk = static_cast<ChunkStruct *>(chunk->next);

        EA_ASSERT_MSG(nextchunk != NULL, "internal streamer error");
        while ((nextchunk->tapnum != chunktap) || (nextchunk->status != GETTABLE))
        {
            //lint -e{1939} down cast detected
            nextchunk = static_cast<ChunkStruct *>(nextchunk->next);

            EA_ASSERT_MSG(nextchunk != NULL, "internal streamer error");
        }

        tap->gettablechunk = nextchunk;
    }
    else
    {
        tap->gettablechunk = NULL;
    }












    // Check the tap's gettable amount against its gettable chunks.
    {
        int tmp_gettable(0);
        ChunkStruct *cs = tap->gettablechunk;

        if (cs != NULL)
        {
            EA_ASSERT(cs->status == GETTABLE);
        }

        while (cs != NULL)
        {
            if (cs->status == GETTABLE && cs->tapnum == tap->tapnum)
            {
                tmp_gettable += cs->ci.size;
            }
            cs = static_cast<ChunkStruct *>(cs->next);
        }

        EA_ASSERT(tap->gettable == tmp_gettable);
    }



    // Note that we return an internal reference here.  When we want to go
    // back to a ChunkStruct, we'll need to make sure the pointers line up

    strm->mutex.Unlock();
    return ci;
}

// 0x833DF598
/**
  \brief Releases a chunk obtained with GetChunk so that its space can be reused, and restarts a
         stopped stream.
  \param _chunk  The chunk.
*/
#line 1986
void Stream::ReleaseChunk(ChunkInfo *_chunk)
{
    State           streamstate;

    // The ChunkStruct starts one pointer (its list link) before the ChunkInfo the user has a
    // handle on, so subtract that from the ChunkInfo to get back to the ChunkStruct.



    ChunkStruct     *chunk = reinterpret_cast<ChunkStruct *>(reinterpret_cast<char *>(_chunk) - sizeof(void *));



    Stream *strm = GetStreamHeaderFromHandle(this);










    EA_ASSERT_MSG((strm->actualbufferstart <= chunk->ci.pData) && (chunk->ci.pData < strm->bufferend), "chunk does not belong to specified stream");

    EA_ASSERT_MSG(chunk->status == RECEIVED, "chunk has already been released");

    strm->mutex.Lock();

    // Mark the chunk as released. The streamer will free-up the space.
    chunk->status = RELEASED;


    // Give the space back.

    strm->decbufferusage(static_cast<int>(chunk->ci.size));

    // If the stream is stopped, restart it at the appropriate priority level.
    streamstate = strm->state;
    if (streamstate == STATE_STOPPED)
        strm->state = STATE_RUNNING;
    strm->mutex.Unlock();

    if (streamstate == STATE_STOPPED)
    {
        if (strm->greedystate) strm->restartstream(strm->priorityhigh);
        else strm->restartstream(strm->prioritylow);
    }
}

// 0x833D7758
/**
  \brief Returns the amount of data gettable from this tap: it increases as the stream is read and
         decreases as chunks are received.
*/
#line 2045
int Stream::Gettable() const
{
    return reinterpret_cast<const TapStruct *>(this)->gettable;
}

// 0x833D7760
/**
  \brief Returns the amount of data gettable from a request.
  \param requestid  The request ID.
  \return           The bytes, or 0 if the request does not exist.
*/
#line 2061
int Stream::Gettable(RequestId requestid) const
{
    Stream *strm = GetStreamHeaderFromHandle(this);
    RequestStruct *req = strm->locaterequest(requestid);

    if (req != NULL)
        return req->gettable;
    else
        return 0;
}

// 0x833D77E8
/**
  \brief Returns the state of the stream: idle when there is nothing to read, running while a
         request is read, stopped while the buffer is full.
*/
#line 2083
Stream::State Stream::GetState() const
{
    return GetStreamHeaderFromHandle(this)->state;
}

// 0x833D7810
/**
  \brief Determines whether the end of stream has been reached at this tap: the stream is idle and
         no data is gettable at the tap (other taps may still have data).
*/
#line 2099
bool Stream::IsEndOfStream() const
{
    const TapStruct *tap = reinterpret_cast<const TapStruct *>(this);
    const Stream *strm = GetStreamHeaderFromHandle(this);

    return (strm->state == STATE_IDLE) && (tap->gettable == 0);
}

// 0x833D7868
/**
  \brief Returns the size of the circular buffer of the stream in bytes.
*/
#line 2116
int Stream::BufferSize() const
{
    const Stream *strm = GetStreamHeaderFromHandle(this);

    return static_cast<int>(strm->bufferend - strm->actualbufferstart);
}

// 0x833D7898
/**
  \brief Returns how much of the stream's data buffer is in use: the data read minus the data
         released.
*/
#line 2136
int Stream::BufferUsage() const
{
    return GetStreamHeaderFromHandle(this)->bufferusage;
}

// 0x833D78C0
/**
  \brief Determines the request the next chunk of this tap comes from (walks the request queue).
  \return  The request ID, or 0 if no data is gettable at the tap.
*/
#line 2154
Stream::RequestId Stream::TapRequestId() const
{
    const TapStruct *tap = reinterpret_cast<const TapStruct *>(this);
    Stream *strm = GetStreamHeaderFromHandle(this);

    if (tap->gettable == 0)
        return 0;

    strm->mutex.Lock();


    const unsigned char *getptr = static_cast<unsigned char *>(tap->gettablechunk->ci.pData);
    const RequestStruct *req = strm->firstreq;
    const unsigned char *reqstart = strm->datastart;
    for (;;)
    {
        if (req->next == NULL) break;
        if (req->next->state == REQUESTSTATE_PENDING) break;
        const unsigned char *reqend = req->next->datastart;
        if (inbetween(reqstart, reqend, getptr)) break;
        reqstart = reqend;
        req = req->next;
    }

    strm->mutex.Unlock();

    return req->id;
}

// 0x833D79A8
/**
  \brief Returns the state of a request: pending when queued, executing while read, completed
         when done, cancelled; a request not in the queue is reported free.
  \param requestid  The request ID.
*/
#line 2198
Stream::RequestState Stream::GetRequestState(RequestId requestid) const
{
    Stream *strm = GetStreamHeaderFromHandle(this);

    const RequestStruct *req = strm->locaterequest(requestid);

    if (req == NULL)
        return REQUESTSTATE_FREE;

    return req->state;
}

// 0x833D7A18
/**
  \brief Returns the size of the file of the current request in bytes.
*/
#line 2217
unsigned __int64 Stream::GetFileSize() const
{
    return GetStreamHeaderFromHandle(this)->filesize;
}

} // namespace filesys
} // namespace core
} // namespace rw
