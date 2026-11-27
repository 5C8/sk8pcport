// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::CompressionBase and xcore::RefPackCompression: buffer compression through rw::core codecs.

#ifndef XCORE_IMPL_COMPRESS_H
#define XCORE_IMPL_COMPRESS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {
namespace codec {

class ICodec;
class IBufCodec;

} // namespace codec
} // namespace core
} // namespace rw

namespace xcore {

/// Base of the xcore buffer compressors: compresses a buffer through a deflating rw::core::codec
/// codec and decompresses through an inflating one, into a given buffer or a newly allocated one.
class CompressionBase
{
public:
    CompressionBase()
    {
    }

    virtual ~CompressionBase()
    {
    }

    virtual unsigned int GetMaxCompressionSize(unsigned int sourceBufferSize);

    virtual unsigned int PerformCompression(const void *sourceBuffer, unsigned int sourceBufferSize, rw::core::codec::ICodec &deflator, void *destBuffer, unsigned int destBufferSize);

    virtual unsigned int PerformDecompression(const void *sourceBuffer, rw::core::codec::IBufCodec &inflator, void *destBuffer);

    virtual unsigned int PerformDecompression(const void *sourceBuffer, rw::core::codec::IBufCodec &inflator, void **destBuffer);
};

/// A compressor using EA's RefPack format (rw::core::codec::RefpackDeflate, RefpackBuf).
class RefPackCompression : public CompressionBase
{
public:
    RefPackCompression()
    {
    }

    virtual ~RefPackCompression()
    {
    }

    unsigned int DecompressBuffer(const void *sourceBuffer, unsigned int sourceBufferSize, void *destBuffer);

    unsigned int DecompressBuffer(const void *sourceBuffer, unsigned int sourceBufferSize, void **destBuffer);

    unsigned int CompressBuffer(const void *sourceBuffer, unsigned int sourceBufferSize, void *destBuffer, unsigned int destBufferSize);
};

} // namespace xcore

#endif // XCORE_IMPL_COMPRESS_H
