// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Implementation of rw::core::codec::ZlibInflate, the zlib (1.1.3, xceedzip) decompressor codec.
/// The asserts pass __LINE__: the code sits on the binary's lines.

#include "rw/core/codec/zlib.h"

#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "rw/core/stdc/string.h"
#include <xceedzip/zlib.h>

namespace rw
{
namespace core
{
namespace codec
{

// Constructor simply calls the base class constructor.  Not needed, but let's be explicit
// 0x833F9418
ZlibInflate::ZlibInflate(EA::Allocator::ICoreAllocator *allocator)
    : ICodec(allocator, 0)
{
    ZlibInflate::Init(0);
}
// 0x833F9480
ZlibInflate::~ZlibInflate()
{
    ZlibInflate::End();
}

// 0x833F85A8
void *ZlibInflate::Zalloc(void *opaque, unsigned int items, unsigned int size)
{
    return static_cast<ZlibInflate *>(opaque)->mAllocator->Alloc(
        items * size, "zlib temp buffer", EA::Allocator::MEM_TEMP);
}

// 0x833F85D0
void ZlibInflate::Zfree(void *opaque, void *address)
{
    static_cast<ZlibInflate *>(opaque)->mAllocator->Free(address, 0);
}
// 0x833F85E8
void ZlibInflate::Init(unsigned int)
{
    if (mReady)
        return;

    ClearValues();

    mStream = static_cast<z_stream_s *>(mAllocator->Alloc(sizeof(*mStream),
        "rw::core::codec::ZlibInflate::mStream", EA::Allocator::MEM_TEMP));

    rw::core::stdc::MemClear(mStream, sizeof(*mStream));

    mStream->opaque = this;
    mStream->zalloc = Zalloc;
    mStream->zfree = Zfree;
    inflateInit(mStream);
    mReady = true;
}
// 0x833F86B0
void ZlibInflate::End()
{
    if (mReady)
    {
        inflateEnd(mStream);
        mAllocator->Free(mStream, 0);
        mStream = NULL;
        mReady = false;
    }
}
// 0x833F8718
ICodec::Status ZlibInflate::Exec(unsigned int flags)
{
    EA_ASSERT_MSG(mReady,
        "Error - codec not initialized - called Init first\n");

    mStream->next_in = const_cast<Bytef *>(static_cast<const Bytef *>(mInputBuffer));
    mStream->avail_in = static_cast<uInt>(mInputBytesAvailable);
    mStream->next_out = static_cast<Bytef *>(mOutputBuffer);
    mStream->avail_out = static_cast<uInt>(mOutputBytesAvailable);

    int zFlag = Z_NO_FLUSH;

    switch(flags)
    {
    case ICodec::NO_FLUSH:
        // use default
        break;

    case ICodec::FLUSH:
        zFlag = Z_SYNC_FLUSH;
        break;

    case ICodec::FINISH:
        zFlag = Z_FINISH;
        break;

    default:
        EA_FAIL_MSG("Invalid flags parameter");
        break;
    }

    int zRet = inflate(mStream, zFlag);

    ICodec::Status ret = ICodec::STREAM_OK;

    mInputBuffer = mStream->next_in;
    mInputBytesAvailable = mStream->avail_in;
    mOutputBuffer = mStream->next_out;
    mOutputBytesAvailable = mStream->avail_out;
    mOutputBytes = mStream->total_out;

    switch(zRet)
    {
    case Z_OK:
        break;

    case Z_STREAM_END:
        ret = codec::ICodec::STREAM_END;
        break;

    default:
        ret = codec::ICodec::STREAM_ERROR;
        break;
    }

    return ret;
}

} // namespace codec
} // namespace core
} // namespace rw
