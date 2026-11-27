// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::codec::ZlibDeflate and ZlibInflate: the zlib (xceedzip zlib 1.1.3) compressor and
/// decompressor codecs.

#ifndef RW_CORE_CODEC_ZLIB_H
#define RW_CORE_CODEC_ZLIB_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/codec/icodec.h"

// zlib stream state (xceedzip/zlib.h); only pointed to here.
struct z_stream_s;

namespace rw {
namespace core {
namespace codec {

/// ICodec that compresses with zlib deflate; the level (0-9) is passed to deflateInit as the zlib
/// compression level.
class ZlibDeflate : public ICodec
{
    z_stream_s *mStream;

public:
    ZlibDeflate(EA::Allocator::ICoreAllocator *allocator, unsigned int level);

    virtual ~ZlibDeflate();

    virtual void Init(unsigned int level);

    virtual void End();

    virtual ICodec::Status Exec(unsigned int flags);

private:
    static void *Zalloc(void *opaque, unsigned int items, unsigned int size);

    static void Zfree(void *opaque, void *address);
};

/// ICodec that decompresses zlib streams; the Init level is ignored. zlib's inflate state and
/// 32 KB window are allocated through the codec's allocator.
class ZlibInflate : public ICodec
{
    z_stream_s *mStream;

public:
    ZlibInflate(EA::Allocator::ICoreAllocator *allocator);

    virtual ~ZlibInflate();

    virtual void Init(unsigned int level);

    virtual void End();

    virtual ICodec::Status Exec(unsigned int flags);

private:
    static void *Zalloc(void *opaque, unsigned int items, unsigned int size);

    static void Zfree(void *opaque, void *address);
};

} // namespace codec
} // namespace core
} // namespace rw

#endif // RW_CORE_CODEC_ZLIB_H
