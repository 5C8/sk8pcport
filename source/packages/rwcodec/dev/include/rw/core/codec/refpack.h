// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Header file of rw::core::codec::RefpackDeflate, RefpackInflate and RefpackBuf: the Refpack
/// compressor, the streamed Refpack decompressor and the whole-buffer Refpack decompressor.

#ifndef RW_CORE_CODEC_REFPACK_H
#define RW_CORE_CODEC_REFPACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "job_manager/entry_point.h"
#include "rw/core/codec/icodec.h"

namespace rw {
namespace core {
namespace codec {

/**
  \brief Refpack compressor (ICodec). Exec compresses the input buffer into the output buffer in
         one call of Compress; SetJob sets up a job that runs Compress instead, through the job
         entry point sRefPackJobEntryPoint.
*/
class RefpackDeflate : public ICodec
{
    typedef unsigned __int64 gint_t;
    typedef unsigned int hash_t;

public:
    /// Holder of the compressor's job entry point: constructing it builds the EntryPoint of a
    /// local job function and names it "RefPack" (the static sRefPackJobEntryPoint, at static
    /// initialization).
    class RefPackEntryPointWrapper
    {
        EA::Jobs::EntryPoint mJobEntryPoint;

    public:
        // 0x833F7118
        RefPackEntryPointWrapper(void (*localjob)(unsigned int, unsigned int, unsigned int, unsigned int))
        : mJobEntryPoint(localjob)
        {
            mJobEntryPoint.SetName("RefPack");
        }

        RefPackEntryPointWrapper(EA::Jobs::JobEnvironment environment, const void *code, int codeSize);

        // 0x833F7158
        EA::Jobs::EntryPoint GetEntryPoint()
        {
            return mJobEntryPoint;
        }
    };

private:
    static RefpackDeflate::RefPackEntryPointWrapper sRefPackJobEntryPoint;
    unsigned int mWindowSize;
    void *mWindowBuf;
    unsigned char pad0[8];  // pad class size to a multiple of 16 bytes

public:
    RefpackDeflate(EA::Allocator::ICoreAllocator *allocator, unsigned int level);

    virtual ~RefpackDeflate();

    virtual void Init(unsigned int level);

    virtual void End();

    virtual ICodec::Status Exec(unsigned int flags);

private:
    void AllocateWindowBuffer(unsigned int flags);

    virtual void SetJob(EA::Jobs::Job *job, unsigned int flags);

    static unsigned __int64 MatchLength(unsigned char *s, unsigned char *d, unsigned __int64 maxmatch);

    static unsigned int GetHash(const unsigned char *cptr);

    static void Compress(unsigned int param0, unsigned int param1, unsigned int param2, unsigned int param3);
};

/**
  \brief Refpack decompressor for data streams (ICodec): Exec may be called repeatedly with more
         compressed input or more room for output until the decompression is complete.
*/
class RefpackInflate : public ICodec
{
public:
    /// State of the stream decompressor between calls of Exec.
    enum DecompressState
    {
        GET_TYPE = 0,
        GET_LENGTH = 1,
        GET_CONTROL_BYTE = 2,
        TEST_CONTROL_BYTE = 3,
        GET_CONTROL_BYTES = 4,
        GET_SHORT_RUN_BYTES = 5,
        GET_LONG_RUN_BYTES = 6,
        GET_VERY_LONG_RUN_BYTES = 7,
        GET_SHORT_REF_BYTES = 8,
        GET_LONG_REF_BYTES = 9,
        GET_VERY_LONG_REF_BYTES = 10,
        COPY_LITERAL = 11,
        COPY_REFERENCE = 12,
        SETUPFLUSH = 13,
        FLUSHWINDOW = 14,
    };

private:
    const unsigned char *mNextIn;
    unsigned char *mNextOut;
    RefpackInflate::DecompressState mState;
    RefpackInflate::DecompressState mNextState;
    int mBytesNeeded;
    int mOriginalLength;
    unsigned int mRunLength;
    unsigned int mControl;
    unsigned char *mRefPtr;
    unsigned char *mRefWindowBase;
    unsigned char *mRefWindowPtr;
    __int64 mNumBytesDecompressed;
    int mWindowSize;
    ICodec::Status mStatus;

public:
    RefpackInflate(EA::Allocator::ICoreAllocator *allocator);

    virtual ~RefpackInflate();

    virtual void Init(unsigned int level);

    virtual void End();

    virtual ICodec::Status Exec(unsigned int flags);

private:
    ICodec::Status Decompress();
};

/**
  \brief Refpack source buffer to destination buffer (non-streamed) decompressor (IBufCodec): the
         whole compressed buffer must be in memory when Decompress is called. The decompressed
         size is stored in the first bytes of the compressed data (GetDecompressedSize).
*/
class RefpackBuf : public IBufCodec
{
public:
    virtual unsigned int Decompress(void *outputBuf, const void *inputBuf);

    virtual unsigned int GetDecompressedSize(const void *inputBuf);
};

} // namespace codec
} // namespace core
} // namespace rw

#endif // RW_CORE_CODEC_REFPACK_H
