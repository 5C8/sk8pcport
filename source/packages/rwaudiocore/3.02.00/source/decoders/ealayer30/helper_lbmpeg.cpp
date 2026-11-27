// (c) Electronic Arts. All Rights Reserved.

/// \file
/// HELPER_CMpegBase, the base of the EA Layer 3 (3.0) decoder plug-in's copy of the CODA MPEG decoder: MPEG frame
/// header parsing, frame stepping and the synthesis filter history.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00), the function order from Skate
/// It's copy (helper_lbmpeg.cpp lines), the static tables' names from Skate 2's module statics (HELPER_tabsel_123,
/// HELPER_dummy). The code is Snd::CMpegBase's (9\extern\coda\cmn\lbmpeg.cpp) with the newer changes: memory from
/// the System allocator, ProcessHeader rejects layer 4 and bit rate index 15 and returns the frame's samples per
/// channel, OpenLayer sets mFrameSamples. ~HELPER_CMpegBase and Open sit in a later emission run of the unit
/// (0x831706E0); their place here follows Skate It.

#include "rw/audio/core/private/mpeg_ealayer30.h"
#include "rw/audio/core/system.h"
#include "../../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Bit rates in kbit/s: [LSF][layer - 1][bit rate index] (index 0 is free format, 15 forbidden).
static const short HELPER_tabsel_123[2][3][16] = {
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
const unsigned short HELPER_CMpegBase::sSampleRateTable[] = {
    44100, 48000, 32000, 22050, 24000, 16000, 11025, 12000, 8000
};

/**
  \brief Points the decoder at a new frame buffer without parsing it.
  \param buf  First frame.
*/
// 0x8314BBC0
void HELPER_CMpegBase::Seek(void *buf)
{
    mBufPtr = (unsigned char *)buf;
    mBufPtrBase = (unsigned char *)buf;
    mBufPtrNext = (unsigned char *)buf;
    mShiftReg = 0;
    mShiftRegBits = 0;
}

/**
  \brief Closes the decoder if it is open.
*/
// 0x831706E0
HELPER_CMpegBase::~HELPER_CMpegBase()
{
    if (mOpened)
    {
        Close();
    }
}

/**
  \brief Constructs a closed decoder.
*/
// 0x8314BBE0
HELPER_CMpegBase::HELPER_CMpegBase()
{
    mOpened = 0;
    mHeader = 0;
}

/**
  \brief Allocates and clears the synthesis filter history of every channel (float path only).
  \return  0, or -1 if the allocation failed.
*/
// 0x8314BC00
int HELPER_CMpegBase::OpenSynth()
{
    if (HELPER_MPEGuse_MMX == 0)
    {
        mpPolySynthHistoryF = static_cast<PolySynthHistoryF *>(
            System::GetInstance()->Alloc(mChannels * sizeof(PolySynthHistoryF), "PolySynthHistoryF"));
        if (mpPolySynthHistoryF == 0)
        {
            return -1;
        }
        MemSet(mpPolySynthHistoryF, 0, mChannels * sizeof(PolySynthHistoryF));
    }

    return 0;
}

/**
  \brief Frees the synthesis filter history.
*/
// 0x8314BCB8
void HELPER_CMpegBase::CloseSynth()
{
    if (mpPolySynthHistoryF)
    {
        System::GetInstance()->Free(mpPolySynthHistoryF);
    }
}

/**
  \brief Parses a 32-bit MPEG audio frame header into the stream parameters and the frame size.
  \param hdr  The header, first byte in the top bits.
  \return     Samples per channel of the frame (384, 1152, or 576 for LSF layer 3), or HELPER_CODAERR_NOT_READY if
              it is no frame header, uses a reserved layer or bit rate, or the free format bit rate.
*/
// 0x8314BCE8
int HELPER_CMpegBase::ProcessHeader(unsigned int hdr)
{
    if ((hdr & 0xFFE00000) != 0xFFE00000)
    {
        return HELPER_CODAERR_NOT_READY;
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
        return HELPER_CODAERR_NOT_READY;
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
        return HELPER_CODAERR_NOT_READY;
    }

    mBitRate = HELPER_tabsel_123[mLSF][mLayer - 1][bitRateIndex];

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
  \return  HELPER_CODA_OK, or HELPER_CODAERR_NOT_READY if no frame header follows.
*/
// 0x8314BF28
int HELPER_CMpegBase::DecodeHeader()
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
    if (result == HELPER_CODAERR_NOT_READY)
    {
        return result;
    }

    mBufPtr += 4;
    mBufPtrNext = mBufPtr + cFrameSize;
    return HELPER_CODA_OK;
}

/**
  \brief Parses the header at the read position (or the stored header when there is no data).
  \return  HELPER_CODA_OK, or HELPER_CODAERR_NOT_READY.
*/
// 0x8314BFE8
int HELPER_CMpegBase::GetHeader()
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

    return (ProcessHeader(hdr) == HELPER_CODAERR_NOT_READY) ? HELPER_CODAERR_NOT_READY : HELPER_CODA_OK;
}

/**
  \brief Sets the samples per frame and resets the synthesis buffer offsets.
  \return  HELPER_CODA_OK.
*/
// 0x8314C068
int HELPER_CMpegBase::OpenLayer()
{
    mFrameSamples = 1152;
    if (mLSF)
    {
        mFrameSamples = 576;
    }

    mBandOffset[0] = 1;
    mBandOffset[1] = 1;
    return HELPER_CODA_OK;
}

/**
  \brief Closes the layer decoder (nothing to free).
  \return  HELPER_CODA_OK.
*/
// 0x8314C0A0
int HELPER_CMpegBase::CloseLayer()
{
    return HELPER_CODA_OK;
}

/// Static initializer that selects the float synthesis path (Skate It: helper_lbmpeg.cpp:346).
class HELPER_CMpegBase_DecodeMethod
{
public:
    // 0x8314C0A8
    HELPER_CMpegBase_DecodeMethod()
    {
        HELPER_MPEGuse_MMX = 0;
    }
};

int HELPER_MPEGuse_MMX;

static HELPER_CMpegBase_DecodeMethod HELPER_dummy;

/**
  \brief Opens the decoder on a buffer of frames: parses the first header and sets up the synthesis filter.
  \param mybuf     First frame.
  \param fileSize  Unused.
  \return          HELPER_CODA_OK, or HELPER_CODAERR_NOT_READY if there is no data, no valid first header or no
                   memory for the synthesis filter.
*/
// 0x83170768
int HELPER_CMpegBase::Open(void *mybuf, int fileSize)
{
    if (mOpened)
    {
        Close();
    }

    mBufPtrBase = (unsigned char *)mybuf;
    mBufPtr = (unsigned char *)mybuf;
    mOpened = 1;

    if (mybuf == 0)
    {
        return HELPER_CODAERR_NOT_READY;
    }
    if (GetHeader() != HELPER_CODA_OK)
    {
        return HELPER_CODAERR_NOT_READY;
    }
    if (OpenSynth() < 0)
    {
        return HELPER_CODAERR_NOT_READY;
    }

    OpenLayer();
    Reset();
    return HELPER_CODA_OK;
}

/**
  \brief Restarts reading at the current frame.
*/
// 0x8314C0B8
void HELPER_CMpegBase::Reset()
{
    mBufPtrNext = mBufPtr;
    mShiftReg = 0;
    mShiftRegBits = 0;
}

/**
  \brief Closes the decoder and frees the synthesis filter history.
  \return  HELPER_CODA_OK.
*/
// 0x8314C0D0
int HELPER_CMpegBase::Close()
{
    if (mOpened)
    {
        mHeader = 0;
        mOpened = 0;
        CloseSynth();
    }

    return HELPER_CODA_OK;
}

} // namespace core
} // namespace audio
} // namespace rw
