// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CUnSign8IntDecS16, CODA's decoder of unsigned 8-bit integer PCM (WAVE) to 16-bit samples: Feed
/// hands it interleaved source data, Decode splits it into one buffer per channel.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB (Decode at usign8idecs16.cpp:67). Skate 2 also puts the identical Feed and SetState
/// of the other integer decoders here (/OPT:ICF folds); in this binary each class is one address run with its Decode.
/// Local names are reconstructions.

#include "codai.h"
#include "lbmpeg.h"

namespace Snd {

/**
  \brief Allocates a decoder through the CODA allocation hook.
*/
// 0x83139C98
void *CUnSign8IntDecS16::operator new(unsigned int size)
{
    return CODANew(size);
}

/**
  \brief Frees a decoder through the CODA free hook.
*/
// 0x83139CA8
void CUnSign8IntDecS16::operator delete(void *pMemory)
{
    CODADelete(pMemory);
}

/**
  \brief Constructs a mono decoder with no input.
*/
// 0x83139CB8
CUnSign8IntDecS16::CUnSign8IntDecS16()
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
// 0x83139CF0
int CUnSign8IntDecS16::Feed(void *pSampleData, int sampleDataSize, int numSamples)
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
  \brief Decodes up to numSamples frames: each channel's sample is made signed and scaled to 16 bits in its own buffer.
  \param pDstBuf     One buffer per channel.
  \param numSamples  Frames wanted.
  \return            Frames decoded.
*/
// 0x83139D28
int CUnSign8IntDecS16::Decode(short *pDstBuf[], int numSamples)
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
            // Unsigned source: remove the 0x80 offset.
            *mpDst = (short)((*mpSrc - 0x80) << 8);
            mpSrc++;
        }
    }

    mRemainingSamples -= numSamples;
    return numSamples;
}

/**
  \brief Returns the decoder's state: its channel count.
*/
// 0x83139DE8
int CUnSign8IntDecS16::GetState()
{
    return mChannels;
}

/**
  \brief Restores the decoder's state: its channel count.
  \param pchannel  The channel count.
*/
// 0x83139DF8
void CUnSign8IntDecS16::SetState(short *pchannel)
{
    mChannels = *pchannel;
}

} // namespace Snd
