// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::HttpFileDevice: the "http:" file system device, which reads files through DirtySDK
/// ProtoHttp, and the switch that aborts every HTTP read.

#include "nethttpfile.h"

#include "netconn.h"
#include "netfourcc.h"
#include "netmessages.h"  // HttpFileHandle (the generator put it there; see the queue note)
#include "protohttp.h"
#include "coreallocator/icoreallocator.h"
#include "EASTL/algorithm.h"
#include "rw/core/stdc/string.h"
#include "rw/core/timer/stopwatch.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "xcore/impl/thread.h"

#include <string.h>

// ProtoHttpStatus / NetConnStatus selectors.
static Sk8::Net::FourCC kBody('body');  // the body size the server announced (negative while unknown)
static Sk8::Net::FourCC kDone('done');  // nonzero once the transfer finished (or failed)
static Sk8::Net::FourCC kOpen('open');  // nonzero while the network connection is up

namespace Sk8 {
namespace Net {

/// Set to make every pending HTTP open and read give up (SetNetworkFileAbort).
volatile bool gAbortAllHttpOperations;

/**
  \brief Makes the "http:" device.
  \param allocator   Allocates the file handles.
  \param bufferSize  The ProtoHttp receive buffer size of each open file.
*/
// 0x82CC81C0
HttpFileDevice::HttpFileDevice(EA::Allocator::ICoreAllocator &allocator, unsigned int bufferSize)
: rw::core::filesys::DeviceDriver("http:")
, mAllocator(allocator)
, mBufferSize(bufferSize)
{
}

/**
  \brief Whether the device can be used.
  \return  True if the network connection is open.
*/
// 0x82CC8238
bool HttpFileDevice::Init()
{
    return NetConnStatus(kOpen, 0, NULL, 0) != 0;
}

/**
  \brief Opens a URL: starts the HTTP GET and waits until the body size is known, the transfer
         ends or HTTP operations are aborted.
  \param name               The URL; it must start with this device's name ("http:").
  \param oflags             Unused (the device is read-only).
  \param pParentFileHandle  Unused.
  \return                   The HttpFileHandle, or NULL if the URL is not ours, the GET failed,
                            the body is empty or the open was aborted.
*/
// 0x82CC8288
void *HttpFileDevice::Open(const char *name, unsigned int oflags, rw::core::filesys::Handle **pParentFileHandle)
{
    if (rw::core::stdc::StringnCompare(name, mDeviceName, strlen(mDeviceName)) == 0)
    {
#line 71
        XCORE_SPAM("HttpFileDevice: Open: Url %s\n", name);

        HttpFileHandle *handle = static_cast<HttpFileHandle *>(mAllocator.Alloc(sizeof(HttpFileHandle), "HttpFileHandle", 0, 4, 0));
        handle->mRef = ProtoHttpCreate(mBufferSize);
        handle->mPos = 0;
        handle->mSize = 0;
        rw::core::stdc::StringnCopy(handle->mUrl, name, sizeof(handle->mUrl));

        if (ProtoHttpGet(handle->mRef, name, 0) == 0)
        {
            int done;
            do
            {
                ProtoHttpUpdate(handle->mRef);
                const int bodySize = ProtoHttpStatus(handle->mRef, kBody, NULL, 0);
                handle->mSize = (bodySize > 0) ? bodySize : 0;
                done = ProtoHttpStatus(handle->mRef, kDone, NULL, 0);
                xcore::ThreadSleep(1);
            }
            while (handle->mSize == 0 && done == 0 && !gAbortAllHttpOperations);

            if (handle->mSize != 0 && !gAbortAllHttpOperations)
            {
                return handle;
            }
        }

        Close(handle);
    }

    return NULL;
}

/**
  \brief Closes a file: destroys its ProtoHttp request and frees the handle.
  \param h  The HttpFileHandle.
*/
// 0x82CC84B0
void HttpFileDevice::Close(void *h)
{
    HttpFileHandle *handle = static_cast<HttpFileHandle *>(h);
    ProtoHttpDestroy(handle->mRef);
    mAllocator.Free(handle, 0);
}

/**
  \brief Reads from the HTTP stream, waiting until the buffer is full, the transfer ends or HTTP
         operations are aborted; logs the throughput.
  \param h             The HttpFileHandle.
  \param buf           Receives the data.
  \param bufsize       The number of bytes wanted.
  \param ddParent      Unused.
  \param ddFileHandle  Unused.
  \return              The number of bytes read.
*/
// 0x82CD1DA8
unsigned int HttpFileDevice::Read(void *h, void *buf, unsigned int bufsize, rw::core::filesys::DeviceDriver *ddParent, void *ddFileHandle)
{
#line 125
    XCORE_ASSERT(h != NULL);
    HttpFileHandle *handle = static_cast<HttpFileHandle *>(h);

    xcore::StopWatch timer(rw::core::timer::Stopwatch::UnitsSeconds);
    timer.Restart();

#line 132
    XCORE_SPAM("HttpFileDevice: Read: Url: %s, Pos %d, Size %d\n", handle->mUrl, handle->mPos, bufsize);

    unsigned int bytesRead = 0;
    int done;
    do
    {
        ProtoHttpUpdate(handle->mRef);
        done = ProtoHttpStatus(handle->mRef, kDone, NULL, 0);
        const int received = ProtoHttpRecv(handle->mRef, static_cast<char *>(buf) + bytesRead, 0, bufsize - bytesRead);
        if (received > 0)
        {
            bytesRead += received;
            handle->mPos += received;
        }

        xcore::ThreadSleep(1);
    }
    while (bytesRead != bufsize && done == 0 && !gAbortAllHttpOperations);

    const float kiloBytesPerSecond = static_cast<float>(bytesRead) / timer.GetElapsedTimeFloat() / 1024.0f;
#line 161
    XCORE_SPAM("HttpFileDevice: Read: Bytes %d, Time %fs, Throughput %f KB/s\n", bytesRead, timer.GetElapsedTimeFloat(), kiloBytesPerSecond);

    return bytesRead;
}

/**
  \brief Moves the read position. HTTP streams only go forward: the bytes up to the new position
         are read and discarded.
  \param h             The HttpFileHandle.
  \param offset        The offset from whence.
  \param whence        A rw::core::filesys::DeviceDriver::SeekWhence.
  \param ddParent      Unused.
  \param ddFileHandle  Unused.
  \return              The new position.
*/
// 0x82CD1FE8
unsigned __int64 HttpFileDevice::Seek(void *h, unsigned __int64 offset, int whence, rw::core::filesys::DeviceDriver *ddParent, void *ddFileHandle)
{
#line 171
    XCORE_ASSERT(h != NULL);
    HttpFileHandle *handle = static_cast<HttpFileHandle *>(h);

#line 174
    XCORE_SPAM("HttpFileDevice: Seek: Url: %s, Pos %d, Offset %d\n", handle->mUrl, handle->mPos, offset);

    unsigned int newPos = handle->mPos;
    switch (whence)
    {
    case FSEEK_BEGIN:
        newPos = static_cast<unsigned int>(offset);
        break;

    case FSEEK_CURRENT:
        newPos += static_cast<unsigned int>(offset);
        break;

    case FSEEK_END:
#line 191
        XCORE_ASSERT(handle->mSize != 0);
        newPos = handle->mSize - static_cast<unsigned int>(offset);
        break;
    }

#line 196
    XCORE_ASSERT(newPos >= handle->mPos);

    // Read forward into a scratch buffer, a chunk at a time. Read already advances mPos; adding
    // the count again here is what the shipped code does.
    char dummy[4096];
    while (handle->mPos < newPos)
    {
        const unsigned int chunk = eastl::min_alt(sizeof(dummy), newPos - handle->mPos);
        const unsigned int bytesRead = Read(handle, dummy, chunk, NULL, NULL);
        if (bytesRead != chunk)
        {
            break;
        }

        handle->mPos += bytesRead;
    }

    return handle->mPos;
}

/**
  \brief The size of an open file.
  \param h  The HttpFileHandle.
  \return   The body size the server announced.
*/
// 0x82CC8520
unsigned __int64 HttpFileDevice::GetSize(void *h)
{
    return static_cast<HttpFileHandle *>(h)->mSize;
}

/**
  \brief Makes every pending HTTP open and read give up, or allows them again.
  \param abort  True to abort.
*/
// 0x82CC8530
void SetNetworkFileAbort(bool abort)
{
    gAbortAllHttpOperations = abort;
}

} // namespace Net
} // namespace Sk8
