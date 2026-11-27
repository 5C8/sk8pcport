// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CMpegBase frame handling: MPEG audio frame header parsing, frame stepping and the synthesis filter reset of the
/// MPEG layer 3 and EA Layer 3 (3.1) decoders.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00), the function order from Skate
/// It's copy (mpegprocess.cpp lines 64 to 235), the name of tabsel_123 from Skate 2's module statics. The code is the
/// HELPER_ decoder's (decoders\ealayer30\helper_lbmpeg.cpp) with the newer changes: ProcessHeader is not virtual,
/// ResetSynth clears the history the decode loop loaded, Close frees nothing (the destructor frees the history).
/// The tables are byte for byte the HELPER_ copies (.rdata 0x8227E3EC, 0x8227E400).

#include "rw/audio/core/private/mpegcommon.h"
#include "../../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Sampling frequencies by sampling frequency index: MPEG-1, MPEG-2 (LSF), MPEG-2.5.
const unsigned short CMpegBase::sSampleRateTable[] = {
    44100, 48000, 32000, 22050, 24000, 16000, 11025, 12000, 8000
};

/// Bit rates in kbit/s: [LSF][layer - 1][bit rate index] (index 0 is free format, 15 forbidden).
static const short tabsel_123[2][3][16] = {
    {
        {  0,  32,  64,  96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448,   0},
        {  0,  32,  48,  56,  64,  80,  96, 112, 128, 160, 192, 224, 256, 320, 384,   0},
        {  0,  32,  40,  48,  56,  64,  80,  96, 112, 128, 160, 192, 224, 256, 320,   0}
    },
    {
        {  0,  32,  48,  56,  64,  80,  96, 112, 128, 144, 160, 176, 192, 224, 256,   0},
        {  0,   8,  16,  24,  32,  40,  48,  56,  64,  80,  96, 112, 128, 144, 160,   0},
        {  0,   8,  16,  24,  32,  40,  48,  56,  64,  80,  96, 112, 128, 144, 160,   0}
    }
};

/**
  \brief Points the decoder at a new frame buffer without parsing it.
  \param buf  First frame.
*/
// 0x83159BC0
void CMpegBase::Seek(void *buf)
{
    mBufPtr = (unsigned char *)buf;
    mBufPtrBase = (unsigned char *)buf;
    mBufPtrNext = (unsigned char *)buf;
    mShiftReg = 0;
    mShiftRegBits = 0;
}

/**
  \brief Clears the synthesis filter history the decode loop loaded (mpLoadedPolySynthHistoryF).
*/
// 0x83159BE0
void CMpegBase::ResetSynth()
{
    if (mpLoadedPolySynthHistoryF)
    {
        MemSet(mpLoadedPolySynthHistoryF, 0, mChannels * sizeof(PolySynthHistoryF));
    }
}

/**
  \brief Parses a 32-bit MPEG audio frame header into the stream parameters and the frame size.
  \param hdr  The header, first byte in the top bits.
  \return     Samples per channel of the frame (384, 1152, or 576 for LSF layer 3), or CODAERR_NOT_READY if it is no
              frame header, uses a reserved layer or bit rate, or the free format bit rate.
*/
// 0x83159C10
int CMpegBase::ProcessHeader(unsigned int hdr)
{
    if ((hdr & 0xFFE00000) != 0xFFE00000)
    {
        return CODAERR_NOT_READY;
    }

    unsigned int bitRateIndex = (hdr >> 12) & 0xF;

    mErrorProt = (hdr & 0x10000) != 0;
    mVersion = (hdr & 0x80000) != 0;
    mLayer = 4 - ((hdr >> 17) & 3);
    mBitRateIdx = bitRateIndex;
    mPadding = (hdr & 0x200) != 0;
    mMode = (hdr >> 6) & 3;
    mModeExt = (hdr >> 4) & 3;
    mCopyright = (hdr & 8) != 0;
    mOriginal = (hdr & 4) != 0;

    if (mLayer == 4 || bitRateIndex == 15)
    {
        return CODAERR_NOT_READY;
    }

    if (hdr & 0x100000)
    {
        mLSF = mVersion == 0;
        mMPEG25 = 0;
    }
    else
    {
        // MPEG-2.5 (the extension of MPEG-2 to 8-12 kHz) is always LSF.
        mLSF = 1;
        mMPEG25 = 1;
    }

    unsigned int sampleRateIndex = (hdr >> 10) & 3;
    if (mMPEG25)
    {
        // sfreq is left as it was: sfBandIndex has no MPEG-2.5 rows (binary behavior, kept).
        mSampFreqIdx = sampleRateIndex + 6;
    }
    else
    {
        // sfBandIndex lists the LSF rates first.
        mSampFreqIdx = sampleRateIndex + mLSF * 3;
        sfreq = sampleRateIndex + (mLSF ? 0 : 3);
    }

    mChannels = (mMode == 3) ? 1 : 2;
    Real_mSampFreq = mSampFreq = sSampleRateTable[mSampFreqIdx];

    if (bitRateIndex == 0)
    {
        return CODAERR_NOT_READY;
    }

    mBitRate = tabsel_123[mLSF][mLayer - 1][bitRateIndex];

    // cFrameSize is the frame size in bytes without the 4 header bytes.
    int frameSamples;
    if (mLayer == 1)
    {
        frameSamples = 384;
        cFrameSize = (12000 * mBitRate / Real_mSampFreq + mPadding) << 2;
    }
    else
    {
        frameSamples = 1152;
        cFrameSize = 144000 * mBitRate / Real_mSampFreq;
        if (mLayer == 3 && mLSF)
        {
            frameSamples = 576;
            cFrameSize >>= 1;
        }
        if (mPadding)
        {
            cFrameSize++;
        }
    }

    cFrameSize -= 4;
    return frameSamples;
}

/**
  \brief Parses the header of the next frame and steps the bit reader past it.
  \return  CODA_OK, or CODAERR_NOT_READY if no frame header follows.
*/
// 0x83159E50
int CMpegBase::DecodeHeader()
{
    mShiftReg = 0;
    mShiftRegBits = 0;
    mBufPtr = mBufPtrNext;

    unsigned int hdr;
    if (mBufPtr == 0)
    {
        hdr = mHeader;
    }
    else
    {
        hdr = (((((mBufPtr[0] << 8) | mBufPtr[1]) << 8) | mBufPtr[2]) << 8) | mBufPtr[3];
    }

    int result = ProcessHeader(hdr);
    if (result == CODAERR_NOT_READY)
    {
        return result;
    }

    mBufPtr += 4;
    mBufPtrNext = mBufPtr + cFrameSize;
    return CODA_OK;
}

/**
  \brief Parses the header at the read position (or the stored header when there is no data).
  \return  CODA_OK, or CODAERR_NOT_READY.
*/
// 0x83159F08
int CMpegBase::GetHeader()
{
    unsigned int hdr;
    if (mBufPtr == 0)
    {
        hdr = mHeader;
    }
    else
    {
        hdr = (((((mBufPtr[0] << 8) | mBufPtr[1]) << 8) | mBufPtr[2]) << 8) | mBufPtr[3];
    }

    return (ProcessHeader(hdr) == CODAERR_NOT_READY) ? CODAERR_NOT_READY : CODA_OK;
}

/**
  \brief Restarts reading at the current frame.
*/
// 0x83159F78
void CMpegBase::Reset()
{
    mBufPtrNext = mBufPtr;
    mShiftReg = 0;
    mShiftRegBits = 0;
}

/**
  \brief Marks the decoder closed (the synthesis filter history stays allocated).
  \return  CODA_OK.
*/
// 0x83159F90
int CMpegBase::Close()
{
    if (mOpened)
    {
        mHeader = 0;
        mOpened = 0;
    }

    return CODA_OK;
}

} // namespace core
} // namespace audio
} // namespace rw
