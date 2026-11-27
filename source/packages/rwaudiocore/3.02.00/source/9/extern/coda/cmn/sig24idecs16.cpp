// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CSign24IntDecS16, CODA's decoder of signed 24-bit little-endian integer PCM (WAVE) to 16-bit samples: Feed
/// hands it interleaved source data, Decode splits it into one buffer per channel.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB (Decode at sig24idecs16.cpp:62). Skate 2 puts Feed and SetState at
/// usign8idecs16.cpp lines, but those are /OPT:ICF folds of the identical members of all the integer decoders;
/// here every member of the class sits in one address run in the bulk unit's ALPHA order, so it is in this file.
/// Local names are reconstructions.

#include "codai.h"
#include "lbmpeg.h"

namespace Snd {

/**
  \brief Allocates a decoder through the CODA allocation hook.
*/
// 0x831399D0
void *CSign24IntDecS16::operator new(unsigned int size)
{
    return CODANew(size);
}

/**
  \brief Frees a decoder through the CODA free hook.
*/
// 0x831399E0
void CSign24IntDecS16::operator delete(void *pMemory)
{
    CODADelete(pMemory);
}

/**
  \brief Constructs a mono decoder with no input.
*/
// 0x831399F0
CSign24IntDecS16::CSign24IntDecS16()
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
// 0x83139A28
int CSign24IntDecS16::Feed(void *pSampleData, int sampleDataSize, int numSamples)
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
  \brief Decodes up to numSamples frames: each channel's sample is cut to its top 16 bits in its own buffer.
  \param pDstBuf     One buffer per channel.
  \param numSamples  Frames wanted.
  \return            Frames decoded.
*/
// 0x83139A60
int CSign24IntDecS16::Decode(short *pDstBuf[], int numSamples)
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
            // Little-endian source: the last two bytes are the top 16 bits.
            *mpDst = (mpSrc[2] << 8) | mpSrc[1];
            mpSrc += 3;
        }
    }

    mRemainingSamples -= numSamples;
    return numSamples;
}

/**
  \brief Returns the decoder's state: its channel count.
*/
// 0x83139B20
int CSign24IntDecS16::GetState()
{
    return mChannels;
}

/**
  \brief Restores the decoder's state: its channel count.
  \param pchannel  The channel count.
*/
// 0x83139B30
void CSign24IntDecS16::SetState(short *pchannel)
{
    mChannels = *pchannel;
}

} // namespace Snd
