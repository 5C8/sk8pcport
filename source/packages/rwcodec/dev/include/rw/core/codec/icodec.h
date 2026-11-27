// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::codec::ICodec and IBufCodec: the interfaces of the RenderWare compression codecs
/// (refpack and zlib streams, whole-buffer decompressors).

#ifndef RW_CORE_CODEC_ICODEC_H
#define RW_CORE_CODEC_ICODEC_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator

namespace Jobs {

class Job;

} // namespace Jobs
} // namespace EA

namespace rw {
namespace core {
namespace codec {

/// A decompressor that works on whole buffers: the compressed data in, the decompressed data out.
class IBufCodec
{
public:
    virtual unsigned int Decompress(void *, const void *) = 0;

    virtual unsigned int GetDecompressedSize(const void *) = 0;

    // 0x833D3148
    IBufCodec()
    {
    }

    // 0x833D3158
    virtual ~IBufCodec()
    {
    }
};

/**
  \brief A streaming compressor or decompressor (abstract): data is fed with SetInputBuffer, room
         for the output given with SetOutputBuffer, and Exec processes as much as both allow.
*/
class ICodec
{
public:
    /// What Exec returns.
    enum Status
    {
        STREAM_OK = 0,
        STREAM_END = 1,
        STREAM_ERROR = 2,
    };

    /// Compression levels (Init takes any level from 0 to 9).
    enum DeflateInitFlags
    {
        DEFLATE_NONE = 0,
        DEFLATE_BEST_SPEED = 1,
        DEFLATE_BEST_SIZE = 9,
    };

    /// Decompression hints for Init.
    enum InflateInitFlags
    {
        INFLATE_TEMP_BUFFER_NOT_NEEDED = 0,
    };

    /// Flags of Exec (compression only).
    enum ExecFlags
    {
        NO_FLUSH = 0,
        FLUSH = 1,
        FINISH = 2,
    };

protected:
    EA::Allocator::ICoreAllocator *mAllocator;
    bool mReady;
    unsigned int mLevel;
    unsigned int mInputBytesAvailable;
    unsigned int mOutputBytesAvailable;
    unsigned __int64 mOutputBytes;
    const void *mInputBuffer;
    void *mOutputBuffer;

public:
    virtual ~ICodec();

    void SetOutputBuffer(void *out, unsigned int OuputBufSize);

    void SetInputBuffer(const void *in, unsigned int InputBufSize);

    // 0x833D3130
    unsigned int GetInputBytesAvailable() const
    {
        return mInputBytesAvailable;
    }

    // 0x833D3138
    unsigned int GetOutputBytesAvailable() const
    {
        return mOutputBytesAvailable;
    }

    // 0x833D3140
    unsigned __int64 GetTotalOut() const
    {
        return mOutputBytes;
    }

    void Reset();

    virtual void Init(unsigned int) = 0;

    virtual void End() = 0;

    virtual ICodec::Status Exec(unsigned int) = 0;

    // 0x833F7060
    virtual void SetJob(EA::Jobs::Job *, unsigned int)
    {
    }

protected:
    ICodec(EA::Allocator::ICoreAllocator *allocator, unsigned int level);

    void ClearValues();
};

/// Refpack compressor settings for one compression level: quick mode and search window size.
struct LevelToQMap
{
    int Quick;
    int WindowSize;
};

} // namespace codec
} // namespace core
} // namespace rw

#endif // RW_CORE_CODEC_ICODEC_H
