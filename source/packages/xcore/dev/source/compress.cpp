// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore buffer compression: RefPack compression and decompression through the rw::core codecs.

#include "rw/core/codec/icodec.h"
#include "rw/core/codec/refpack.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/resource/resourceallocatorregistry.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/compress.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"

namespace xcore {

/// Alignment of the buffers DecompressBuffer allocates.
enum { kDecompressBufferAlignment = 128 };

// The functions sit on the lines they have in the original compress.cpp (#line: the opening brace
// on the PDB's line), so that the asserts and the print pass the binary's __LINE__ values.

/**
  \brief Decompresses a RefPack buffer into a newly allocated buffer.
  \param sourceBuffer      The compressed data.
  \param sourceBufferSize  Unused (the RefPack header holds the sizes).
  \param destBuffer        Meant to receive the new buffer (see PerformDecompression).
  \return                  The decompressed size.
*/
#line 13
// 0x839175C0
unsigned int RefPackCompression::DecompressBuffer(const void *sourceBuffer, unsigned int sourceBufferSize, void **destBuffer)
{
    rw::core::codec::RefpackBuf refpackBuf;

    return PerformDecompression(sourceBuffer, refpackBuf, destBuffer);
}

/**
  \brief Decompresses a RefPack buffer into the given buffer.
  \param sourceBuffer      The compressed data.
  \param sourceBufferSize  Unused (the RefPack header holds the sizes).
  \param destBuffer        Room for the decompressed data.
  \return                  The decompressed size.
*/
#line 25
// 0x83912B00
unsigned int RefPackCompression::DecompressBuffer(const void *sourceBuffer, unsigned int sourceBufferSize, void *destBuffer)
{
    rw::core::codec::RefpackBuf refpackBuf;

    return PerformDecompression(sourceBuffer, refpackBuf, destBuffer);
}

/**
  \brief Compresses a buffer with RefPack (level 1), allocating through the default resource allocator.
  \param sourceBuffer      The data.
  \param sourceBufferSize  Its size.
  \param destBuffer        Room for the compressed data (GetMaxCompressionSize bytes are enough).
  \param destBufferSize    Size of destBuffer.
  \return                  The compressed size.
*/
#line 36
// 0x83912B40
unsigned int RefPackCompression::CompressBuffer(const void *sourceBuffer, unsigned int sourceBufferSize, void *destBuffer, unsigned int destBufferSize)
{
    rw::core::codec::RefpackDeflate refpackDef(&rw::ResourceAllocatorRegistry::GetDefaultAllocator(), 1);

    return PerformCompression(sourceBuffer, sourceBufferSize, refpackDef, destBuffer, destBufferSize);
}

/**
  \brief Returns the size a compressed buffer can reach: 120% of the source size.
  \param sourceBufferSize  Size of the data to compress.
*/
#line 45
// 0x83912BB8
unsigned int CompressionBase::GetMaxCompressionSize(unsigned int sourceBufferSize)
{
    return (unsigned int)(sourceBufferSize * 1.2f);
}

/**
  \brief Compresses a buffer with a deflating codec in one pass and ends the codec.
  \param sourceBuffer      The data.
  \param sourceBufferSize  Its size.
  \param deflator          The compressing codec.
  \param destBuffer        Room for the compressed data.
  \param destBufferSize    Size of destBuffer.
  \return                  The compressed size.
*/
#line 55
// 0x83912BF0
unsigned int CompressionBase::PerformCompression(const void *sourceBuffer, unsigned int sourceBufferSize, rw::core::codec::ICodec &deflator, void *destBuffer, unsigned int destBufferSize)
{
    deflator.SetInputBuffer(sourceBuffer, sourceBufferSize);
    deflator.SetOutputBuffer(destBuffer, destBufferSize);

    XCORE_ASSERT(deflator.Exec( rw::core::codec::ICodec::FINISH ) == rw::core::codec::ICodec::STREAM_END);

    unsigned int compressedSize = (unsigned int)deflator.GetTotalOut();

    XCORE_PRINT("Compression", "File compressed from %d bytes to %d bytes\n", sourceBufferSize, compressedSize);

    deflator.End();

    return compressedSize;
}

/**
  \brief Decompresses a buffer with a buffer codec into the given buffer.
  \param sourceBuffer  The compressed data.
  \param inflator      The decompressing codec.
  \param destBuffer    Room for the decompressed data.
  \return              The decompressed size.
*/
#line 75
// 0x83912CB0
unsigned int CompressionBase::PerformDecompression(const void *sourceBuffer, rw::core::codec::IBufCodec &inflator, void *destBuffer)
{
    return inflator.Decompress(destBuffer, sourceBuffer);
}

/**
  \brief Decompresses a buffer with a buffer codec into a newly allocated buffer (128-byte aligned,
         default memory category).
  \param sourceBuffer  The compressed data.
  \param inflator      The decompressing codec.
  \param destBuffer    Meant to receive the new buffer: the original never stores it there (the
                       buffer is lost to the caller; kept as the binary has it).
  \return              The decompressed size.
*/
#line 83
// 0x83912CD0
unsigned int CompressionBase::PerformDecompression(const void *sourceBuffer, rw::core::codec::IBufCodec &inflator, void **destBuffer)
{
    unsigned int decompressAllocSize = inflator.GetDecompressedSize(sourceBuffer);

    void *decompressBuffer = new (kMemCategoryID_Default, "DecompressBuffer", EA::Allocator::MEM_PERM, kDecompressBufferAlignment, 0) char[decompressAllocSize];
    unsigned int decompressSize = inflator.Decompress(decompressBuffer, sourceBuffer);
    XCORE_ASSERT(decompressAllocSize == decompressSize);

    return decompressSize;
}

} // namespace xcore
