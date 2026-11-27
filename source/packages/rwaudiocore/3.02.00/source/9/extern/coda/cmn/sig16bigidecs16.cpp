// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CSign16BigIntDecS16, CODA's decoder of signed 16-bit big-endian integer PCM (AIFF) to 16-bit samples: Feed
/// hands it interleaved source data, Decode splits it into one buffer per channel.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB (Decode at sig16bigidecs16.cpp:62). Skate 2 puts Feed and SetState at
/// usign8idecs16.cpp lines, but those are /OPT:ICF folds of the identical members of all the integer decoders;
/// here every member of the class sits in one address run in the bulk unit's ALPHA order, so it is in this file.
/// Local names are reconstructions.

#include "codai.h"
#include "lbmpeg.h"

namespace Snd {

/**
  \brief Allocates a decoder through the CODA allocation hook.
*/
// 0x83139598
void *CSign16BigIntDecS16::operator new(unsigned int size)
{
    return CODANew(size);
}

/**
  \brief Frees a decoder through the CODA free hook.
*/
// 0x831395A8
void CSign16BigIntDecS16::operator delete(void *pMemory)
{
    CODADelete(pMemory);
}

/**
  \brief Constructs a mono decoder with no input.
*/
// 0x831395B8
CSign16BigIntDecS16::CSign16BigIntDecS16()
{
    mRemainingSamples = 0;
    mSampleDataSize = 0;
    mChannels = 1;
}

/**
  \brief Hands the decoder interleaved source samples.
  \param pSampleData     The samples.
  \param sampleDataSize  Size of the data in bytes.
  \param numSamples      Samples (frames) to decode from it.
  \return                CODA_OK; CODAERR_NOT_READY without data or while the previous data is not decoded.
*/
// 0x831395F0
int CSign16BigIntDecS16::Feed(void *pSampleData, int sampleDataSize, int numSamples)
{
    if (!pSampleData)
    {
        return CODAERR_NOT_READY;
    }
    if (mRemainingSamples)
    {
        return CODAERR_NOT_READY;
    }

    mRemainingSamples = numSamples;
    mSampleDataSize = sampleDataSize;
    mpSrc = (unsigned char *)pSampleData;
    return CODA_OK;
}

/**
  \brief Decodes up to numSamples frames: each channel's sample goes to its own buffer (the data is already in
         the target's big-endian order).
  \param pDstBuf     One buffer per channel.
  \param numSamples  Frames wanted.
  \return            Frames decoded.
*/
// 0x83139628
int CSign16BigIntDecS16::Decode(short *pDstBuf[], int numSamples)
{
    if (mRemainingSamples == 0)
    {
        return 0;
    }
    if (numSamples >= mRemainingSamples)
    {
        numSamples = mRemainingSamples;
    }

    for (int frame = 0; frame < numSamples; frame++)
    {
        for (short channel = 0; channel < mChannels; channel++)
        {
            mpDst = pDstBuf[channel] + frame;
            *mpDst = *(short *)mpSrc;
            mpSrc += sizeof(short);
        }
    }

    mRemainingSamples -= numSamples;
    return numSamples;
}

/**
  \brief Returns the decoder's state: its channel count.
*/
// 0x831396D8
int CSign16BigIntDecS16::GetState()
{
    return mChannels;
}

/**
  \brief Restores the decoder's state: its channel count.
  \param pchannel  The channel count.
*/
// 0x831396E8
void CSign16BigIntDecS16::SetState(short *pchannel)
{
    mChannels = *pchannel;
}

} // namespace Snd
