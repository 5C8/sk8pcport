// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CMpegBase, the base of CODA's MPEG audio decoders: MPEG frame header parsing, frame stepping and the synthesis
/// filter history.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name and the split of the decoder over lbmpeg.cpp, lbmpeg_ealayer3.cpp, lbmpeg_layer3.cpp,
/// lbmpegpoly_c.cpp, mpeghufftables.cpp, mpegl3base.cpp and mpegl3decf.cpp come from the Skate 2 PDB module file list
/// (rwaudiocore 4.04.00) and fit the bulk unit's ALPHA emission order; function and local names follow Skate It's
/// copy of the same code (rwmovie 3.01.01, namespace rw::movie::Snd, source\snd9\9\extern\coda\cmn\lbmpeg.cpp), the
/// static tables' names Skate 2's module statics (tabsel_123). The header logic is mpg123's (decode_header).
/// ~CMpegBase and Open sit in a later emission run of the unit (0x83167EF0); their place here follows Skate It.

#include <string.h>
#include "codai.h"
#include "lbmpeg.h"

namespace Snd {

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

/// Sampling frequencies by sampling frequency index: MPEG-1, MPEG-2 (LSF), MPEG-2.5.
const unsigned short CMpegBase::sSampleRateTable[] = {
    44100, 48000, 32000, 22050, 24000, 16000, 11025, 12000, 8000
};

/**
  \brief Points the decoder at a new frame buffer without parsing it.
  \param buf  First frame.
*/
// 0x8312EA10
void CMpegBase::Seek(void *buf)
{
    mBufPtr = (unsigned char *)buf;
    mBufPtrBase = (unsigned char *)buf;
    mBufPtrNext = (unsigned char *)buf;
    mShiftReg = 0;
    mShiftRegBits = 0;
}

/**
  \brief Closes the decoder.
*/
// 0x83167EF0
CMpegBase::~CMpegBase()
{
    Close();
}

/**
  \brief Constructs a closed decoder.
*/
// 0x8312EA30
CMpegBase::CMpegBase()
{
    mOpened = 0;
    mHeader = 0;
}

/**
  \brief Allocates and clears the synthesis filter history of every channel (float path only).
*/
// 0x8312EA50
void CMpegBase::OpenSynth()
{
    if (MPEGuse_MMX == 0)
    {
        mpPolySynthHistoryF = (PolySynthHistoryF *)CODANew(mChannels * sizeof(PolySynthHistoryF));
        memset(mpPolySynthHistoryF, 0, mChannels * sizeof(PolySynthHistoryF));
    }
}

/**
  \brief Frees the synthesis filter history.
*/
// 0x8312EAC8
void CMpegBase::CloseSynth()
{
    CODADelete(mpPolySynthHistoryF);
}

/**
  \brief Parses a 32-bit MPEG audio frame header into the stream parameters and the frame size.
  \param hdr  The header, first byte in the top bits.
  \return     CODA_OK, or CODAERR_NOT_READY if it is no frame header or uses the free format bit rate.
*/
// 0x8312EAE0
int CMpegBase::ProcessHeader(unsigned int hdr)
{
    if ((hdr & 0xFFE00000) != 0xFFE00000)
    {
        return CODAERR_NOT_READY;
    }

    unsigned int bitRateIndex = (hdr >> 12) & 0xF;

    mVersion = (hdr & 0x80000) != 0;
    mBitRateIdx = bitRateIndex;
    mLayer = 4 - ((hdr >> 17) & 3);
    mPadding = (hdr & 0x200) != 0;
    mMode = (hdr >> 6) & 3;
    mErrorProt = (hdr & 0x10000) != 0;
    mModeExt = (hdr >> 4) & 3;
    mCopyright = (hdr & 8) != 0;
    mOriginal = (hdr & 4) != 0;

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
        mSampFreqIdx = sampleRateIndex + 6;
        sfreq = sampleRateIndex + 6;
    }
    else
    {
        mSampFreqIdx = sampleRateIndex + mLSF * 3;
        sfreq = sampleRateIndex + (mLSF ? 3 : 0);
    }

    mChannels = (mMode == 3) ? 1 : 2;
    Real_mSampFreq = mSampFreq = sSampleRateTable[mSampFreqIdx];

    if (bitRateIndex == 0)
    {
        return CODAERR_NOT_READY;
    }

    mBitRate = tabsel_123[mLSF][mLayer - 1][bitRateIndex];

    // cFrameSize is the frame size in bytes without the 4 header bytes.
    if (mLayer == 1)
    {
        cFrameSize = ((12000 * mBitRate / Real_mSampFreq + mPadding) << 2) - 4;
        return CODA_OK;
    }

    cFrameSize = 144000 * mBitRate / Real_mSampFreq;
    if (mLayer == 3 && mLSF)
    {
        cFrameSize >>= 1;
    }
    if (mPadding)
    {
        cFrameSize++;
    }
    cFrameSize -= 4;
    return CODA_OK;
}

/**
  \brief Parses the header of the next frame and steps the bit reader past it.
  \return  CODA_OK, or CODAERR_NOT_READY if no frame header follows.
*/
// 0x8312ED00
int CMpegBase::DecodeHeader()
{
    mShiftReg = 0;
    mShiftRegBits = 0;
    mBufPtr = mBufPtrNext;

    unsigned int hdr;
    if (mBufPtr)
    {
        hdr = (((((mBufPtr[0] << 8) | mBufPtr[1]) << 8) | mBufPtr[2]) << 8) | mBufPtr[3];
    }
    else
    {
        hdr = mHeader;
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
// 0x8312EDC0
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
  \brief Sets the decoded frame size and resets the synthesis buffer offsets.
  \return  CODA_OK.
*/
// 0x8312EE40
int CMpegBase::OpenLayer()
{
    // Bytes of 16-bit output per frame: 384 samples per channel for layer 1, 1152 for layers 2 and 3
    // (576 for LSF layer 3).
    if (mLayer == 1)
    {
        mFrameSize = 768 * mChannels;
    }
    else
    {
        mFrameSize = 2304 * mChannels;
        if (mLayer == 3 && mLSF)
        {
            mFrameSize >>= 1;
        }
    }

    mBandOffset[0] = 1;
    mBandOffset[1] = 1;
    return CODA_OK;
}

/**
  \brief Closes the layer decoder (nothing to free).
  \return  CODA_OK.
*/
// 0x8312EEA8
int CMpegBase::CloseLayer()
{
    return CODA_OK;
}

/// Static initializer that selects the float synthesis path (Skate It: lbmpeg.cpp:324-331).
class CMpegBase_DecodeMethod
{
public:
    // 0x8312EEB0
    CMpegBase_DecodeMethod()
    {
        MPEGuse_MMX = 0;
    }
};

int MPEGuse_MMX;

static CMpegBase_DecodeMethod CMpegBase_DecodeMethod_dummy;

/**
  \brief Opens the decoder on a buffer of frames: parses the first header and sets up the synthesis filter.
  \param mybuf     First frame.
  \param fileSize  Unused.
  \return          CODA_OK, or CODAERR_NOT_READY if there is no data or no valid first header.
*/
// 0x83167FB8
int CMpegBase::Open(void *mybuf, int fileSize)
{
    if (mOpened)
    {
        Close();
    }

    mBufPtrBase = (unsigned char *)mybuf;
    mBufPtr = (unsigned char *)mybuf;
    mOpened = 1;

    if (mybuf == 0 || GetHeader() != CODA_OK)
    {
        return CODAERR_NOT_READY;
    }

    OpenSynth();
    OpenLayer();
    Reset();
    return CODA_OK;
}

/**
  \brief Restarts reading at the current frame.
*/
// 0x8312EEC0
void CMpegBase::Reset()
{
    mBufPtrNext = mBufPtr;
    mShiftReg = 0;
    mShiftRegBits = 0;
}

/**
  \brief Closes the decoder and frees the synthesis filter history.
  \return  CODA_OK.
*/
// 0x8312EED8
int CMpegBase::Close()
{
    if (mOpened)
    {
        mHeader = 0;
        mOpened = 0;
        CloseSynth();
    }

    return CODA_OK;
}

} // namespace Snd
