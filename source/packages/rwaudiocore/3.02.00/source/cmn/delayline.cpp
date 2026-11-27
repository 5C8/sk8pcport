// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DelayLine construction, allocation and resizing of the delay buffer (the processing is in
/// delaylineprocess.cpp, the members both use in delaylineshared.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB, and the names of the
/// locals are reconstructions.

#include "rw/audio/core/private/delayline.h"
#include "rw/audio/core/private/pbase.h"
#include "rw/audio/core/system.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/// The shortest maximum delay Init accepts beyond the read size, in samples.
enum
{
    MIN_DELAY_BEYOND_READ_SAMPLES = 255
};

/// Alignment of the delay buffer in bytes.
enum
{
    DELAY_BUFFER_ALIGNMENT = 128
};

// 0x83141DE8
DelayLine::DelayLine()
    : mpBuffer(0),
      mpFilter(0),
      mpLocalBuffer(0),
      mMaxDelaySamples(0),
      mMaxReadSize(0),
      mSize(0),
      mOverflowSize(0),
      mLocalBufferSize(0),
      mValidSamples(0),
      mWrittenSamples(0),
      mCurrDelaySamples(0),
      mLastDelaySamples(0),
      mChannels(0),
      mZeroIndex(0),
      mIsCrossFade(false)
{
}

// 0x8317E308
DelayLine::~DelayLine()
{
    Release();
}

/**
  \brief Allocates the delay buffer: numChannels rows of the maximum delay plus the read size, each rounded to
         whole BLOCK_SIZE_SAMPLES blocks.
  \param numChannels      Channels.
  \param maxDelaySamples  Longest delay in samples (raised to maxReadSize + MIN_DELAY_BEYOND_READ_SAMPLES).
  \param maxReadSize      Most samples one ApplyFilter call reads.
  \return                 false when the allocation failed (the delay line is left unchanged).
*/
// 0x8316C258
bool DelayLine::Init(int numChannels, int maxDelaySamples, int maxReadSize)
{
    int minDelaySamples = maxReadSize + MIN_DELAY_BEYOND_READ_SAMPLES;
    if (maxDelaySamples <= minDelaySamples)
        maxDelaySamples = minDelaySamples;

    int size = AlignUp(maxDelaySamples + 1, BLOCK_SIZE_SAMPLES) + AlignUp(maxReadSize - 1, BLOCK_SIZE_SAMPLES);
    float *pBuffer = 0;
    bool success = true;
    unsigned int totalBufferSize = size * numChannels * sizeof(float);
    if (maxDelaySamples != 0)
    {
        pBuffer = static_cast<float *>(
            System::GetInstance()->Alloc(totalBufferSize, "rw::audio::core::DelayLine::DelayBuffer", DELAY_BUFFER_ALIGNMENT));
        if (pBuffer == 0)
            success = false;
    }

    if (success)
    {
        mMaxDelaySamples = maxDelaySamples;
        mMaxReadSize = maxReadSize;
        mOverflowSize = 0;
        mZeroIndex = 0;
        mChannels = numChannels;
        mSize = size;
        mValidSamples = size;
        mpBuffer = pBuffer;
    }
    return success;
}

/**
  \brief Changes the maximum delay. A longer buffer is allocated only when the rows must grow: each row's written
         samples are copied to the end of the new row (before its overflow area), the overflow area to the row's
         start, and the zero-delay point restarts after the overflow area.
  \param maxDelaySamples  New longest delay in samples.
  \return                 false when a new buffer was needed and could not be allocated.
*/
// 0x8316C330
bool DelayLine::Resize(int maxDelaySamples)
{
    if (mpBuffer == 0)
        return Init(mChannels, maxDelaySamples, mMaxReadSize);

    int newSize = AlignUp(maxDelaySamples + 1, BLOCK_SIZE_SAMPLES) + mOverflowSize;
    unsigned int totalBufferSize = mChannels * newSize * sizeof(float);
    bool success = true;
    if (mSize < newSize)
    {
        float *pNewBuffer = static_cast<float *>(
            System::GetInstance()->Alloc(totalBufferSize, "rw::audio::core::DelayLine::DelayBuffer", DELAY_BUFFER_ALIGNMENT));
        if (pNewBuffer != 0)
        {
            for (int channel = 0; channel < mChannels; channel++)
            {
                float *pNewRow = pNewBuffer + channel * newSize;
                ChannelPointers srcBuffer;
                CalcChannelPointers(srcBuffer, channel, 0);
                float *pOldest = GetPointerToDelay(srcBuffer, mWrittenSamples);

                float *pNewOverflow = pNewRow + (newSize - mOverflowSize);
                float *pDst = pNewOverflow - mWrittenSamples;

                // The written samples may wrap around the end of the old row.
                int samplesToRowEnd = srcBuffer.pOverflow - pOldest;
                int firstSamples = mWrittenSamples < samplesToRowEnd ? mWrittenSamples : samplesToRowEnd;
                MemCpy(pDst, pOldest, firstSamples * sizeof(float));
                MemCpy(pDst + firstSamples, srcBuffer.pBegin, (mWrittenSamples - firstSamples) * sizeof(float));
                MemCpy(pNewRow, pNewOverflow, mOverflowSize * sizeof(float));
            }

            if (mpBuffer)
                System::GetInstance()->Free(mpBuffer);

            mpBuffer = pNewBuffer;
            mSize = newSize;
            mZeroIndex = mOverflowSize;
            mMaxDelaySamples = maxDelaySamples;
        }
        else
        {
            success = false;
        }
    }
    else
    {
        mMaxDelaySamples = maxDelaySamples;
    }
    return success;
}

/**
  \brief Frees the delay buffer and detaches the filter and the local buffer.
*/
// 0x8316C538
void DelayLine::Release()
{
    if (mpBuffer)
    {
        System::GetInstance()->Free(mpBuffer);
        mpBuffer = 0;
    }
    mpLocalBuffer = 0;
    mpFilter = 0;
    mMaxDelaySamples = 0;
}

} // namespace core
} // namespace audio
} // namespace rw
