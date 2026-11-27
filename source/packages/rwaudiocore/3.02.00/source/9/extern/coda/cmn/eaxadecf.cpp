// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CODA's EA-XA decoder (CEAXABLKDecf): EA's 4-bit ADPCM, decoded in blocks of 28 samples into float samples for the
/// SND9 mixer's xa unpack filters.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file, function, parameter and local names are the Skate 2 PDB's (rwaudiocore 4.04.00
/// source\9\extern\coda\cmn\eaxadecf.cpp: process_raw_block, decodexac, Decode; the tables Snd::xafilterf and
/// Snd::xatablef are globals in the map). The class members other than Decode were emitted in an earlier run of the
/// bulk unit than the decoder functions; their place in the file is UNPROVEN.

#include "codai.h"

namespace Snd {

enum
{
    XA_BLOCKSAMPLES = 28,   ///< Samples of one EA-XA block (one header byte, 14 bytes of nibbles).
    XA_BLOCKDATA = 14,      ///< Bytes of nibbles after a block's header byte.
    XA_PCMMARKER = 0xEE     ///< First byte of a block that holds raw 16-bit samples.
};

/// The two predictor coefficients of each of the four EA-XA filters: [0][filter] weights the last sample,
/// [1][filter] the one before.
float xafilterf[2][4] = {
    { 0.0f, 0.9375f, 1.796875f, 1.53125f },
    { 0.0f, 0.0f, -0.8125f, -0.859375f }
};

/// The decoded value of each nibble at each of the shifts a block header can give (the 4-bit signed nibble scaled to
/// 16 bits, then shifted right); shifts 13-15 decode to silence.
float xatablef[16][16] = {
    { 0.0f, 4096.0f, 8192.0f, 12288.0f, 16384.0f, 20480.0f, 24576.0f, 28672.0f,
      -32768.0f, -28672.0f, -24576.0f, -20480.0f, -16384.0f, -12288.0f, -8192.0f, -4096.0f },
    { 0.0f, 2048.0f, 4096.0f, 6144.0f, 8192.0f, 10240.0f, 12288.0f, 14336.0f,
      -16384.0f, -14336.0f, -12288.0f, -10240.0f, -8192.0f, -6144.0f, -4096.0f, -2048.0f },
    { 0.0f, 1024.0f, 2048.0f, 3072.0f, 4096.0f, 5120.0f, 6144.0f, 7168.0f,
      -8192.0f, -7168.0f, -6144.0f, -5120.0f, -4096.0f, -3072.0f, -2048.0f, -1024.0f },
    { 0.0f, 512.0f, 1024.0f, 1536.0f, 2048.0f, 2560.0f, 3072.0f, 3584.0f,
      -4096.0f, -3584.0f, -3072.0f, -2560.0f, -2048.0f, -1536.0f, -1024.0f, -512.0f },
    { 0.0f, 256.0f, 512.0f, 768.0f, 1024.0f, 1280.0f, 1536.0f, 1792.0f,
      -2048.0f, -1792.0f, -1536.0f, -1280.0f, -1024.0f, -768.0f, -512.0f, -256.0f },
    { 0.0f, 128.0f, 256.0f, 384.0f, 512.0f, 640.0f, 768.0f, 896.0f,
      -1024.0f, -896.0f, -768.0f, -640.0f, -512.0f, -384.0f, -256.0f, -128.0f },
    { 0.0f, 64.0f, 128.0f, 192.0f, 256.0f, 320.0f, 384.0f, 448.0f,
      -512.0f, -448.0f, -384.0f, -320.0f, -256.0f, -192.0f, -128.0f, -64.0f },
    { 0.0f, 32.0f, 64.0f, 96.0f, 128.0f, 160.0f, 192.0f, 224.0f,
      -256.0f, -224.0f, -192.0f, -160.0f, -128.0f, -96.0f, -64.0f, -32.0f },
    { 0.0f, 16.0f, 32.0f, 48.0f, 64.0f, 80.0f, 96.0f, 112.0f,
      -128.0f, -112.0f, -96.0f, -80.0f, -64.0f, -48.0f, -32.0f, -16.0f },
    { 0.0f, 8.0f, 16.0f, 24.0f, 32.0f, 40.0f, 48.0f, 56.0f,
      -64.0f, -56.0f, -48.0f, -40.0f, -32.0f, -24.0f, -16.0f, -8.0f },
    { 0.0f, 4.0f, 8.0f, 12.0f, 16.0f, 20.0f, 24.0f, 28.0f,
      -32.0f, -28.0f, -24.0f, -20.0f, -16.0f, -12.0f, -8.0f, -4.0f },
    { 0.0f, 2.0f, 4.0f, 6.0f, 8.0f, 10.0f, 12.0f, 14.0f,
      -16.0f, -14.0f, -12.0f, -10.0f, -8.0f, -6.0f, -4.0f, -2.0f },
    { 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f,
      -8.0f, -7.0f, -6.0f, -5.0f, -4.0f, -3.0f, -2.0f, -1.0f }
};

/**
  \brief Allocates a decoder through CODA's allocation hook.
  \param size  Bytes to allocate.
  \return      The memory.
*/
// 0x8312E960
void *CEAXABLKDecf::operator new(unsigned int size)
{
    return CODANew(size);
}

/**
  \brief Frees a decoder through CODA's free hook.
  \param pMemory  The decoder's memory.
*/
// 0x8312E970
void CEAXABLKDecf::operator delete(void *pMemory)
{
    CODADelete(pMemory);
}

/**
  \brief Decodes a block of raw samples, if the packet's next block is one: the marker, the two history samples, then
         28 samples, all big-endian 16-bit.
  \param pxap  The decode request; its source and destination advance past the block.
*/
// 0x8317C3C0
void process_raw_block(MXAPACKETF *pxap)
{
    short temp;
    if (*pxap->psrc == XA_PCMMARKER)
    {
        pxap->psrc++;
        pxap->psrc += 2;
        ((unsigned char *)&temp)[0] = pxap->psrc[-2];
        ((unsigned char *)&temp)[1] = pxap->psrc[-1];
        pxap->sample1 = (float)temp;
        pxap->psrc += 2;
        ((unsigned char *)&temp)[0] = pxap->psrc[-2];
        ((unsigned char *)&temp)[1] = pxap->psrc[-1];
        pxap->sample2 = (float)temp;
        for (int i = 0; i < XA_BLOCKSAMPLES; i++)
        {
            ((unsigned char *)&temp)[0] = pxap->psrc[0];
            ((unsigned char *)&temp)[1] = pxap->psrc[1];
            *pxap->pdst = (float)temp;
            pxap->psrc += 2;
            pxap->pdst++;
        }
    }
}

/**
  \brief Decodes whole blocks: each one's header byte picks the filter (high nibble) and the shift (low nibble), then
         every nibble is the residual of a second-order prediction from the two previous samples.
  \param xap  The decode request: numframes (decremented by 28 per block), the two history samples (updated),
              source and destination (advanced). The destination must have room for the two history samples before
              it.
*/
// 0x8317C638
void decodexac(MXAPACKETF *xap)
{
    unsigned char *psrc = xap->psrc;
    xap->pdst[-2] = xap->sample2;
    xap->pdst[-1] = xap->sample1;
    for (; xap->numframes > 0; psrc = xap->psrc)
    {
        if (*psrc == XA_PCMMARKER)
        {
            process_raw_block(xap);
            xap->numframes -= XA_BLOCKSAMPLES;
        }
        else
        {
            int filter = *xap->psrc >> 4;
            xap->numframes -= XA_BLOCKSAMPLES;
            int shift = *xap->psrc & 0x0F;
            float coef1 = xafilterf[0][filter];
            float coef2 = xafilterf[1][filter];
            xap->psrc++;
            for (int i = 0; i < XA_BLOCKDATA; i++)
            {
                unsigned int nibbles = xap->psrc[i];
                xap->pdst[0] = xatablef[shift][nibbles >> 4] + xap->pdst[-2] * coef2 + xap->pdst[-1] * coef1;
                xap->pdst[1] = xatablef[shift][nibbles & 0x0F] + xap->pdst[-1] * coef2 + xap->pdst[0] * coef1;
                xap->pdst += 2;
            }
            xap->psrc += XA_BLOCKDATA;
            xap->sample2 = xap->pdst[-2];
            xap->sample1 = xap->pdst[-1];
        }
    }
}

/**
  \brief Constructs an empty decoder.
*/
// 0x8312E980
CEAXABLKDecf::CEAXABLKDecf()
{
    xap.sample1 = 0.0f;
    xav.sampledatasize = 0;
    xap.sample2 = 0.0f;
    xav.numsamples = 0;
    xav.residual = 0;
}

/**
  \brief Hands the decoder a sample's data.
  \param pSampleData     The sample data.
  \param sampleDataSize  Its size in bytes.
  \param numSamples      Samples it holds.
  \return                0, or -1 without data or while the last data is not used up.
*/
// 0x8312E9A8
int CEAXABLKDecf::Feed(void *pSampleData, int sampleDataSize, int numSamples)
{
    if (!pSampleData)
    {
        return -1;
    }
    if (xav.numsamples)
    {
        return -1;
    }

    xav.numsamples = numSamples;
    xav.sampledatasize = sampleDataSize;
    xap.psrc = (unsigned char *)pSampleData;
    return 0;
}

/**
  \brief Decodes samples into one float buffer: first what is left of the last partly used block, then whole
         blocks, then one more block into the decoder's own buffer, of which the part wanted is copied out and the
         rest kept for the next call.
  \param pDstBuf     The destination buffer (one channel).
  \param numSamples  Samples wanted.
  \return            Samples decoded.
*/
// 0x8317C9E0
int CEAXABLKDecf::Decode(float *pDstBuf[], int numSamples)
{
    int decoded = 0;
    xap.pdst = pDstBuf[0];
    if (!xav.numsamples)
    {
        return 0;
    }
    if (numSamples >= xav.numsamples)
    {
        numSamples = xav.numsamples;
    }

    if (xav.residual)
    {
        int count = xav.residual;
        if (xav.residual > numSamples)
        {
            count = numSamples;
        }
        for (int i = 0; i < count; i++)
        {
            *xap.pdst++ = *xav.presidue++;
        }
        numSamples -= count;
        decoded = count;
        xav.numsamples -= count;
        xav.residual -= count;
    }

    xap.numframes = numSamples / XA_BLOCKSAMPLES * XA_BLOCKSAMPLES;
    int rest = numSamples - xap.numframes;
    int blockSamples = xap.numframes;
    if (blockSamples > 0)
    {
        decodexac(&xap);
        decoded += blockSamples;
        xav.numsamples -= blockSamples;
    }

    if (rest > 0)
    {
        // Decode one more block behind the history samples in xablock, copy out what is wanted and keep the rest.
        float *pDst = xap.pdst;
        xap.numframes = rest;
        xap.pdst = &xav.xablock[2];
        decodexac(&xap);
        xav.numsamples -= rest;
        xav.residual = -xap.numframes;
        xav.presidue = xap.pdst + xap.numframes;
        xap.pdst -= XA_BLOCKSAMPLES;
        for (int i = 0; i < rest; i++)
        {
            pDst[i] = xap.pdst[i];
        }
        decoded += rest;
    }

    if (xav.numsamples <= 0)
    {
        xav.residual = 0;
    }
    return decoded;
}

/**
  \brief Saves the decoder's history samples.
  \return  The state.
*/
// 0x8312E9E0
XAFSTATE CEAXABLKDecf::GetState()
{
    XAFSTATE state;
    state.sample1 = xap.sample1;
    state.sample2 = xap.sample2;
    return state;
}

/**
  \brief Restores history samples saved by GetState.
  \param pState  The state.
*/
// 0x8312E9F8
void CEAXABLKDecf::SetState(XAFSTATE *pState)
{
    xap.sample1 = pState->sample1;
    xap.sample2 = pState->sample2;
}

} // namespace Snd
