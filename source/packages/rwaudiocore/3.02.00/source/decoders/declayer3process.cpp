// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Layer3Dec decoding: the bit reservoir (Bit_Reserve), the decode event, and the MPEG-1/2 layer 3 frame decoder
/// built on the CMpegLayer3Base stages (decoders\mpegcommon): side information from the frame, main data (scale
/// factors and Huffman values) from the bit reservoir.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name and the function order come from the Skate 2 PDB (rwaudiocore 4.04.00, declayer3process.cpp lines
/// 104 to 1506; Skate It agrees). The code is CODA's layer 3 decoder (9\extern\coda\cmn\lbmpeg_layer3.cpp, from ISO
/// dist10) in the mpegcommon lineage: DecodeHuffman scales by the global gain and raises values of 32 and more to the
/// power 4/3 in batches (SToPowerOf4over3), as EALayer3Core::DecodeHuffman does. The functions sit in three emission
/// runs of the unit (0x83149A90, 0x8316F200, 0x8317FB88).

#include "rw/audio/core/decoders/declayer3.h"
#include "rw/audio/core/samplebuffer.h"
#include "../cmn/ibase.h"
#include "../cmn/scalesamples.h"

namespace rw {
namespace audio {
namespace core {

/// Size of the bit reservoir ring buffer in bytes (Bit_Reserve::mBuffer).
enum
{
    kReservoirSize = 2048
};

/**
  \brief Empties the reservoir.
*/
// 0x83149A90
void Bit_Reserve::reset()
{
    mInPtr = 0;
    mOutPtr = 0;
    mCached = 0;
}

/**
  \brief Returns the read position in bits (not wrapped).
*/
// 0x83149AA8
unsigned int Bit_Reserve::hsstell() const
{
    return 8 * mOutPtr - mCached;
}

/**
  \brief Reads bits from the reservoir (most significant bit first).
  \param N  Number of bits, 0 to 32.
  \return   The bits, right-aligned.
*/
// 0x83149AC0
unsigned int Bit_Reserve::hgetbits(unsigned int N)
{
    unsigned int value = 0;

    while (N)
    {
        if (mCached == 0)
        {
            mCacheData = mBuffer[mOutPtr++ & (kReservoirSize - 1)] << 24;
            mCached = 8;
        }

        if (N < mCached)
        {
            mCached -= N;
            unsigned int data = mCacheData;
            mCacheData = data << N;
            return (data >> (32 - N)) | (value << N);
        }

        unsigned int cached = mCached;
        N -= cached;
        mCached = 0;
        value = (mCacheData >> (32 - cached)) | (value << cached);
    }

    return value;
}

/**
  \brief Reads one bit from the reservoir.
*/
// 0x83149B68
unsigned int Bit_Reserve::hget1bit()
{
    if (mCached == 0)
    {
        mCacheData = mBuffer[mOutPtr++ & (kReservoirSize - 1)] << 24;
        mCached = 8;
    }

    mCached--;
    unsigned int bit = mCacheData >> 31;
    mCacheData <<= 1;
    return bit;
}

/**
  \brief Appends one byte of main data.
  \param value  The byte.
*/
// 0x83149BC0
void Bit_Reserve::hputbuf(int value)
{
    mBuffer[mInPtr] = value;
    mInPtr = (mInPtr + 1) & (kReservoirSize - 1);
}

/**
  \brief Moves the read position back.
  \param numBits  Number of bits to unread.
*/
// 0x83149BE0
void Bit_Reserve::rewindNbits(int numBits)
{
    unsigned int bits = numBits + mCached;

    mCached = bits & 7;
    mOutPtr -= bits >> 3;
    if (mCached)
    {
        mCacheData = mBuffer[(mOutPtr - 1) & (kReservoirSize - 1)] << (32 - mCached);
    }
}

/**
  \brief Moves the read position back by whole bytes.
  \param numBytes  Number of bytes to unread.
*/
// 0x83149C30
void Bit_Reserve::rewindNbytes(int numBytes)
{
    mOutPtr -= numBytes;
    if (mCached)
    {
        mCacheData = mBuffer[(mOutPtr - 1) & (kReservoirSize - 1)] << (32 - mCached);
    }
}

/**
  \brief Decodes the next frame into the sample buffer (DecoderDesc::pDecodeEvent), starting the next request first
         when the current one is used up (a new feed restarts the bit reader and reopens the stream).
  \param pDecoder       The decoder instance (a Layer3Dec).
  \param pSampleBuffer  Receives the samples, scaled from the 16-bit range to [-1, 1).
  \param numSamples     Unused.
  \return               The samples decoded per channel, or 0 if the frame could not be decoded.
*/
// 0x8317FB88
int Layer3Dec::DecodeEvent(Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples)
{
    Layer3Dec *pThis = static_cast<Layer3Dec *>(pDecoder);

    if (pThis->mRemainingSamples <= 0)
    {
        RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();
        if (pRequestDesc->feedType == FEEDTYPE_NEW)
        {
            pThis->Reset();
        }

        pThis->mpEncodedSample = static_cast<unsigned char *>(pRequestDesc->pSrc);
        pThis->mRemainingSamples = pRequestDesc->numSamples;
        pThis->Open(pThis->mpEncodedSample, 0);
    }
    else
    {
        // Each frame carries its header: restart the bit reader at it.
        pThis->mBufPtr = pThis->mpEncodedSample;
        pThis->Reset();
        pThis->mBufPtrBase = pThis->mpEncodedSample;
    }

    if (pThis->Decode(pThis->mFrameBuf) < 0)
    {
        return 0;
    }

    for (unsigned int ch = 0; ch < pThis->GetChannels(); ++ch)
    {
        float *pOutput = pSampleBuffer->LockChannel(ch);
        MemCpy(pOutput, &pThis->mFrameBuf[pThis->mFrameSamples * ch], pThis->mFrameSamples * sizeof(float));
        ScaleSamples(pOutput, 1.0f / 32768.0f, pThis->mFrameSamples);
    }

    // The next frame follows this one's data and its 4-byte header.
    pThis->mpEncodedSample += pThis->cFrameSize + 4;
    pThis->mRemainingSamples -= pThis->mFrameSamples;
    return pThis->mFrameSamples;
}

/**
  \brief Opens the decoder on a stream of frames: parses the first header, clears the synthesis history and sets up
         the layer decoder.
  \param mybuf     First frame.
  \param fileSize  Unused.
  \return          CODA_OK, or CODAERR_NOT_READY if there is no data or no valid first header.
*/
// 0x8316F200
int Layer3Dec::Open(void *mybuf, int fileSize)
{
    if (mOpened)
    {
        Close();
    }

    mBufPtr = (unsigned char *)mybuf;
    mBufPtrBase = (unsigned char *)mybuf;
    mOpened = 1;

    if (mybuf == 0)
    {
        return CODAERR_NOT_READY;
    }

    if (GetHeader() != CODA_OK)
    {
        return CODAERR_NOT_READY;
    }

    ResetSynth();
    OpenLayer();
    Reset();
    return CODA_OK;
}

/**
  \brief Reads the side information of a frame (both granules for MPEG-1, one for LSF).
  \return  false if a window switching block has block type 0 (invalid), else true.
*/
// 0x83149C68
bool Layer3Dec::GetSideInfo()
{
    int ch;

    if (!mLSF)
    {
        mpTemp->sideInfo.mainDataBegin = GetBits(9);
        // private bits
        if (mChannels == 1)
        {
            GetBits(5);
        }
        else
        {
            GetBits(3);
        }

        for (ch = 0; ch < mChannels; ++ch)
        {
            mpTemp->sideInfo.ch[ch].scfsi[0] = GetBits(1);
            mpTemp->sideInfo.ch[ch].scfsi[1] = GetBits(1);
            mpTemp->sideInfo.ch[ch].scfsi[2] = GetBits(1);
            mpTemp->sideInfo.ch[ch].scfsi[3] = GetBits(1);
        }

        for (int gr = 0; gr < 2; ++gr)
        {
            for (ch = 0; ch < mChannels; ++ch)
            {
                GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];

                pGranuleInfo->part2And3Length = GetBits(12);
                pGranuleInfo->bigValues = GetBits(9);
                pGranuleInfo->globalGain = GetBits(8);
                pGranuleInfo->scaleFacCompress = GetBits(4);
                pGranuleInfo->windowSwitchingFlag = GetBits(1);
                if (pGranuleInfo->windowSwitchingFlag)
                {
                    pGranuleInfo->blockType = GetBits(2);
                    pGranuleInfo->mixedBlockFlag = GetBits(1);
                    pGranuleInfo->tableSelect[0] = GetBits(5);
                    pGranuleInfo->tableSelect[1] = GetBits(5);
                    pGranuleInfo->subBlockGain[0] = GetBits(3);
                    pGranuleInfo->subBlockGain[1] = GetBits(3);
                    pGranuleInfo->subBlockGain[2] = GetBits(3);

                    if (pGranuleInfo->blockType == 0)
                    {
                        return false;
                    }

                    // As dist10: region1_count = 20 - region0_count.
                    if (pGranuleInfo->blockType == BLOCKTYPE_SHORT && pGranuleInfo->mixedBlockFlag == 0)
                    {
                        pGranuleInfo->region0Count = 8;
                    }
                    else
                    {
                        pGranuleInfo->region0Count = 7;
                    }
                    pGranuleInfo->region1Count = 20 - pGranuleInfo->region0Count;
                }
                else
                {
                    pGranuleInfo->tableSelect[0] = GetBits(5);
                    pGranuleInfo->tableSelect[1] = GetBits(5);
                    pGranuleInfo->tableSelect[2] = GetBits(5);
                    pGranuleInfo->region0Count = GetBits(4);
                    pGranuleInfo->region1Count = GetBits(3);
                    pGranuleInfo->blockType = 0;
                    pGranuleInfo->mixedBlockFlag = 0;
                }

                pGranuleInfo->preFlag = GetBits(1);
                pGranuleInfo->scaleFacScale = GetBits(1);
                pGranuleInfo->count1TableSelect = GetBits(1);
            }
        }

        return true;
    }

    mpTemp->sideInfo.mainDataBegin = GetBits(8);
    // private bits
    if (mChannels == 1)
    {
        GetBits(1);
    }
    else
    {
        GetBits(2);
    }

    for (ch = 0; ch < mChannels; ++ch)
    {
        GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][0];

        pGranuleInfo->part2And3Length = GetBits(12);
        pGranuleInfo->bigValues = GetBits(9);
        pGranuleInfo->globalGain = GetBits(8);
        pGranuleInfo->scaleFacCompress = GetBits(9);
        pGranuleInfo->windowSwitchingFlag = GetBits(1);
        if (pGranuleInfo->windowSwitchingFlag)
        {
            pGranuleInfo->blockType = GetBits(2);
            pGranuleInfo->mixedBlockFlag = GetBits(1);
            pGranuleInfo->tableSelect[0] = GetBits(5);
            pGranuleInfo->tableSelect[1] = GetBits(5);
            pGranuleInfo->subBlockGain[0] = GetBits(3);
            pGranuleInfo->subBlockGain[1] = GetBits(3);
            pGranuleInfo->subBlockGain[2] = GetBits(3);

            if (pGranuleInfo->blockType == 0)
            {
                return false;
            }

            if (pGranuleInfo->blockType == BLOCKTYPE_SHORT && pGranuleInfo->mixedBlockFlag == 0)
            {
                // region1Count is left as it was (binary behavior, kept).
                pGranuleInfo->region0Count = 8;
            }
            else
            {
                pGranuleInfo->region0Count = 7;
                pGranuleInfo->region1Count = 13;
            }
        }
        else
        {
            pGranuleInfo->tableSelect[0] = GetBits(5);
            pGranuleInfo->tableSelect[1] = GetBits(5);
            pGranuleInfo->tableSelect[2] = GetBits(5);
            pGranuleInfo->region0Count = GetBits(4);
            pGranuleInfo->region1Count = GetBits(3);
            pGranuleInfo->blockType = 0;
            pGranuleInfo->mixedBlockFlag = 0;
        }

        pGranuleInfo->scaleFacScale = GetBits(1);
        pGranuleInfo->count1TableSelect = GetBits(1);
    }

    return true;
}

/**
  \brief Reads the MPEG-1 scale factors of one granule and channel from the bit reservoir.
  \param ch  Channel.
  \param gr  Granule.
*/
// 0x8314A850
void Layer3Dec::GetScaleFactors(unsigned int ch, unsigned int gr)
{
    Layer3ScaleFactors *pScaleFactors = &mScaleFactors[ch];
    GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];
    int length0 = slen[0][pGranuleInfo->scaleFacCompress];
    int length1 = slen[1][pGranuleInfo->scaleFacCompress];
    int sfb;
    int window;

    if (pGranuleInfo->windowSwitchingFlag && pGranuleInfo->blockType == BLOCKTYPE_SHORT)
    {
        if (pGranuleInfo->mixedBlockFlag)
        {
            // Mixed: 8 long bands, then short bands 3 to 11 (lengths looked up per read, as in dist10).
            for (sfb = 0; sfb < 8; ++sfb)
            {
                pScaleFactors->longBlock[sfb] = br.hgetbits(slen[0][pGranuleInfo->scaleFacCompress]);
            }
            for (sfb = 3; sfb < 6; ++sfb)
            {
                for (window = 0; window < 3; ++window)
                {
                    pScaleFactors->shortBlock[window][sfb] = br.hgetbits(slen[0][pGranuleInfo->scaleFacCompress]);
                }
            }
            for (sfb = 6; sfb < 12; ++sfb)
            {
                for (window = 0; window < 3; ++window)
                {
                    pScaleFactors->shortBlock[window][sfb] = br.hgetbits(slen[1][pGranuleInfo->scaleFacCompress]);
                }
            }

            for (window = 0; window < 3; ++window)
            {
                pScaleFactors->shortBlock[window][12] = 0;
            }
            return;
        }
        else
        {
            // The band 12 clear is written per branch: the binary repeats it in each.
            for (sfb = 0; sfb < 6; ++sfb)
            {
                for (window = 0; window < 3; ++window)
                {
                    pScaleFactors->shortBlock[window][sfb] = br.hgetbits(length0);
                }
            }
            for (sfb = 6; sfb < 12; ++sfb)
            {
                for (window = 0; window < 3; ++window)
                {
                    pScaleFactors->shortBlock[window][sfb] = br.hgetbits(length1);
                }
            }

            for (window = 0; window < 3; ++window)
            {
                pScaleFactors->shortBlock[window][12] = 0;
            }
            return;
        }
    }

    // Long blocks: a band group whose scfsi bit is set reuses granule 0's scale factors.
    if (mpTemp->sideInfo.ch[ch].scfsi[0] == 0 || gr == 0)
    {
        for (sfb = 0; sfb < 6; ++sfb)
        {
            pScaleFactors->longBlock[sfb] = br.hgetbits(length0);
        }
    }
    if (mpTemp->sideInfo.ch[ch].scfsi[1] == 0 || gr == 0)
    {
        for (sfb = 6; sfb < 11; ++sfb)
        {
            pScaleFactors->longBlock[sfb] = br.hgetbits(length0);
        }
    }
    if (mpTemp->sideInfo.ch[ch].scfsi[2] == 0 || gr == 0)
    {
        for (sfb = 11; sfb < 16; ++sfb)
        {
            pScaleFactors->longBlock[sfb] = br.hgetbits(length1);
        }
    }
    if (mpTemp->sideInfo.ch[ch].scfsi[3] == 0 || gr == 0)
    {
        for (sfb = 16; sfb < 21; ++sfb)
        {
            pScaleFactors->longBlock[sfb] = br.hgetbits(length1);
        }
    }

    pScaleFactors->longBlock[21] = 0;
    pScaleFactors->longBlock[22] = 0;
}

/**
  \brief Reads the MPEG-2 (LSF) scale factor data of one granule and channel into a flat buffer.
  \param ch           Channel.
  \param gr           Granule.
  \param scaleFacBuf  Receives the scale factors in band order (45 entries cleared).
*/
// 0x8314AED0
void Layer3Dec::GetLsfScaleData(int ch, int gr, unsigned char scaleFacBuf[])
{
    GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];
    unsigned int scalefac_comp = pGranuleInfo->scaleFacCompress;
    unsigned int mode_ext = mModeExt;
    unsigned int new_slen[4] = { 0, 0, 0, 0 };
    int blocktypenumber;
    int blocknumber = 0;

    if (pGranuleInfo->blockType == BLOCKTYPE_SHORT)
    {
        if (pGranuleInfo->mixedBlockFlag == 0)
        {
            blocktypenumber = 1;
        }
        else
        {
            blocktypenumber = (pGranuleInfo->mixedBlockFlag == 1) ? 2 : 0;
        }
    }
    else
    {
        blocktypenumber = 0;
    }

    // With intensity stereo the right channel codes its scale factors differently. A scalefac_compress beyond the
    // ranges leaves new_slen at 0 (dist10 leaves it unset).
    if (!((mode_ext == 1 || mode_ext == 3) && ch == 1))
    {
        if (scalefac_comp < 400)
        {
            new_slen[0] = (scalefac_comp >> 4) / 5;
            new_slen[1] = (scalefac_comp >> 4) % 5;
            new_slen[2] = (scalefac_comp & 0xF) >> 2;
            new_slen[3] = scalefac_comp & 3;
            pGranuleInfo->preFlag = 0;
            blocknumber = 0;
        }
        else if (scalefac_comp < 500)
        {
            scalefac_comp -= 400;
            new_slen[0] = (scalefac_comp >> 2) / 5;
            new_slen[1] = (scalefac_comp >> 2) % 5;
            new_slen[2] = scalefac_comp & 3;
            new_slen[3] = 0;
            pGranuleInfo->preFlag = 0;
            blocknumber = 1;
        }
        else if (scalefac_comp < 512)
        {
            scalefac_comp -= 500;
            new_slen[0] = scalefac_comp / 3;
            new_slen[1] = scalefac_comp % 3;
            new_slen[2] = 0;
            new_slen[3] = 0;
            pGranuleInfo->preFlag = 1;
            blocknumber = 2;
        }
    }

    if ((mode_ext == 1 || mode_ext == 3) && ch == 1)
    {
        unsigned int int_scalefac_comp = scalefac_comp >> 1;

        if (int_scalefac_comp < 180)
        {
            new_slen[0] = int_scalefac_comp / 36;
            new_slen[1] = (int_scalefac_comp % 36) / 6;
            new_slen[2] = (int_scalefac_comp % 36) % 6;
            new_slen[3] = 0;
            pGranuleInfo->preFlag = 0;
            blocknumber = 3;
        }
        else if (int_scalefac_comp < 244)
        {
            int_scalefac_comp -= 180;
            new_slen[0] = (int_scalefac_comp & 63) >> 4;
            new_slen[1] = (int_scalefac_comp & 15) >> 2;
            new_slen[2] = int_scalefac_comp & 3;
            new_slen[3] = 0;
            pGranuleInfo->preFlag = 0;
            blocknumber = 4;
        }
        else if (int_scalefac_comp < 255)
        {
            int_scalefac_comp -= 244;
            new_slen[0] = int_scalefac_comp / 3;
            new_slen[1] = int_scalefac_comp % 3;
            new_slen[2] = 0;
            new_slen[3] = 0;
            pGranuleInfo->preFlag = 0;
            blocknumber = 5;
        }
    }

    unsigned int x;
    for (x = 0; x < 45; ++x)
    {
        scaleFacBuf[x] = 0;
    }

    int m = 0;
    for (unsigned int i = 0; i < 4; ++i)
    {
        for (unsigned int j = 0; j < sNumSfbBlock[blocknumber][blocktypenumber][i]; ++j)
        {
            scaleFacBuf[m] = (new_slen[i] == 0) ? 0 : br.hgetbits(new_slen[i]);
            ++m;
        }
    }
}

/**
  \brief Reads the MPEG-2 (LSF) scale factors of one granule and channel.
  \param ch  Channel.
  \param gr  Granule.
*/
// 0x8314B1F0
void Layer3Dec::GetLsfScaleFactors(int ch, int gr)
{
    Layer3ScaleFactors *pScaleFactors = &mScaleFactors[ch];
    GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];
    unsigned char scaleFacBuf[54];
    unsigned int m = 0;
    unsigned int sfb;
    unsigned int window;

    GetLsfScaleData(ch, gr, scaleFacBuf);

    if (pGranuleInfo->windowSwitchingFlag && pGranuleInfo->blockType == BLOCKTYPE_SHORT)
    {
        if (pGranuleInfo->mixedBlockFlag)
        {
            for (sfb = 0; sfb < 8; ++sfb)
            {
                pScaleFactors->longBlock[sfb] = scaleFacBuf[m++];
            }
            for (sfb = 3; sfb < 12; ++sfb)
            {
                for (window = 0; window < 3; ++window)
                {
                    pScaleFactors->shortBlock[window][sfb] = scaleFacBuf[m++];
                }
            }

            for (window = 0; window < 3; ++window)
            {
                pScaleFactors->shortBlock[window][12] = 0;
            }
        }
        else
        {
            // The band 12 clear is written per branch: the binary repeats it in each.
            for (sfb = 0; sfb < 12; ++sfb)
            {
                for (window = 0; window < 3; ++window)
                {
                    pScaleFactors->shortBlock[window][sfb] = scaleFacBuf[m++];
                }
            }

            for (window = 0; window < 3; ++window)
            {
                pScaleFactors->shortBlock[window][12] = 0;
            }
        }
    }
    else
    {
        for (sfb = 0; sfb < 21; ++sfb)
        {
            pScaleFactors->longBlock[sfb] = scaleFacBuf[sfb];
        }
        pScaleFactors->longBlock[21] = 0;
        pScaleFactors->longBlock[22] = 0;
    }
}

/**
  \brief Huffman-decodes and requantizes the spectral values of one granule and channel, scaled by the global gain,
         reading from the bit reservoir.
  \param ch           Channel.
  \param gr           Granule.
  \param output       Receives the 576 values (the rest after the coded part are cleared).
  \param part2_start  Reservoir bit position where the granule's scale factors started.
*/
// 0x8316F2B8
void Layer3Dec::DecodeHuffman(int ch, int gr, float output[], int part2_start)
{
    // Quantized values below 32 are raised to the power 4/3 from a table; bigger ones wait here (output position,
    // value) and SToPowerOf4over3 computes them 32 at a time.
    short SToPowerOf4over3Index[32];
    short SToPowerOf4over3Input[32];
    float SToPowerOf4over3Results[32];
    int SToPowerOf4over3Count = 0;
    int k;

    GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];
    int part2_3_end = part2_start + pGranuleInfo->part2And3Length;
    int region1Start;
    int region2Start;

    if (pGranuleInfo->windowSwitchingFlag && pGranuleInfo->blockType == BLOCKTYPE_SHORT)
    {
        region1Start = 36;
        region2Start = 576;
    }
    else
    {
        region1Start = sfBandIndex[sfreq].l[pGranuleInfo->region0Count + 1];
        region2Start = sfBandIndex[sfreq].l[pGranuleInfo->region0Count + pGranuleInfo->region1Count + 2];
    }

    // 2^((global_gain - 210) / 4); gTwoToNegativeQuarterPower[i] is 2^((45 - i) / 4).
    short outIndex = 0;
    int bigValues = pGranuleInfo->bigValues * 2;
    float globalGain = gTwoToNegativeQuarterPower[255 - pGranuleInfo->globalGain];
    float negativeGlobalGain = -globalGain;

    for (int i = 0; i < bigValues; i += 2, outIndex += 2)
    {
        int tableSelect;
        if (i < region1Start)
        {
            tableSelect = pGranuleInfo->tableSelect[0];
        }
        else if (i < region2Start)
        {
            tableSelect = pGranuleInfo->tableSelect[1];
        }
        else
        {
            tableSelect = pGranuleInfo->tableSelect[2];
        }

        int linearBits = sHuffTableLinearBits[tableSelect];
        const short *pEntry = mHuffTables[tableSelect].pEntries;

        if (pEntry)
        {
            // Walk the code tree a bit at a time: a negative entry is the offset of the subtree for a 1 bit.
            short index;
            for (index = *pEntry; index < 0; index = *pEntry)
            {
                ++pEntry;
                if (br.hget1bit())
                {
                    pEntry -= index;
                }
            }

            int x = index >> 4;
            int y = index & 0xF;
            float *pOutput = &output[outIndex];

            // An escape value 15 is followed by linbits more bits.
            if (x == 15 && linearBits)
            {
                x = br.hgetbits(linearBits) + 15;
            }
            if (x)
            {
                if (br.hget1bit())
                {
                    pOutput[0] = negativeGlobalGain;
                }
                else
                {
                    pOutput[0] = globalGain;
                }

                if (x < 32)
                {
                    pOutput[0] *= sToPowerOf4over3Coefficients0To31[x];
                }
                else
                {
                    SToPowerOf4over3Index[SToPowerOf4over3Count] = outIndex;
                    SToPowerOf4over3Input[SToPowerOf4over3Count] = x;
                    SToPowerOf4over3Count++;
                    if (SToPowerOf4over3Count >= 32)
                    {
                        SToPowerOf4over3(SToPowerOf4over3Count, SToPowerOf4over3Input, SToPowerOf4over3Results);
                        for (k = 0; k < SToPowerOf4over3Count; ++k)
                        {
                            output[SToPowerOf4over3Index[k]] *= SToPowerOf4over3Results[k];
                        }
                        SToPowerOf4over3Count = 0;
                    }
                }
            }
            else
            {
                pOutput[0] = 0.0f;
            }

            if (y == 15 && linearBits)
            {
                y = br.hgetbits(linearBits) + 15;
            }
            if (y)
            {
                if (br.hget1bit())
                {
                    pOutput[1] = negativeGlobalGain;
                }
                else
                {
                    pOutput[1] = globalGain;
                }

                if (y < 32)
                {
                    pOutput[1] *= sToPowerOf4over3Coefficients0To31[y];
                }
                else
                {
                    SToPowerOf4over3Index[SToPowerOf4over3Count] = outIndex + 1;
                    SToPowerOf4over3Input[SToPowerOf4over3Count] = y;
                    SToPowerOf4over3Count++;
                    if (SToPowerOf4over3Count >= 32)
                    {
                        SToPowerOf4over3(SToPowerOf4over3Count, SToPowerOf4over3Input, SToPowerOf4over3Results);
                        for (k = 0; k < SToPowerOf4over3Count; ++k)
                        {
                            output[SToPowerOf4over3Index[k]] *= SToPowerOf4over3Results[k];
                        }
                        SToPowerOf4over3Count = 0;
                    }
                }
            }
            else
            {
                pOutput[1] = 0.0f;
            }
        }
        else
        {
            // No code table: the pair is zero.
            output[outIndex] = 0.0f;
            output[outIndex + 1] = 0.0f;
        }
    }

    // The values still waiting (SToPowerOf4over3 is called even with none).
    SToPowerOf4over3(SToPowerOf4over3Count, SToPowerOf4over3Input, SToPowerOf4over3Results);
    for (k = 0; k < SToPowerOf4over3Count; ++k)
    {
        output[SToPowerOf4over3Index[k]] *= SToPowerOf4over3Results[k];
    }

    // count1 region: read the longest code, then give back the bits the code did not use.
    const HuffCountTable *pCountTable = &sHuffCountTables[pGranuleInfo->count1TableSelect];
    int num_bits = br.hsstell();

    while (num_bits < part2_3_end)
    {
        if (outIndex >= 576)
        {
            break;
        }

        const HuffEntry *pCountEntry = &pCountTable->pEntries[br.hgetbits(pCountTable->maxCodeBits)];
        br.rewindNbits(pCountTable->maxCodeBits - pCountEntry->length);

        if (pCountEntry->value & 8)
        {
            output[outIndex] = br.hget1bit() ? negativeGlobalGain : globalGain;
        }
        else
        {
            output[outIndex] = 0.0f;
        }

        if (pCountEntry->value & 4)
        {
            output[outIndex + 1] = br.hget1bit() ? negativeGlobalGain : globalGain;
        }
        else
        {
            output[outIndex + 1] = 0.0f;
        }

        if (pCountEntry->value & 2)
        {
            output[outIndex + 2] = br.hget1bit() ? negativeGlobalGain : globalGain;
        }
        else
        {
            output[outIndex + 2] = 0.0f;
        }

        if (pCountEntry->value & 1)
        {
            output[outIndex + 3] = br.hget1bit() ? negativeGlobalGain : globalGain;
        }
        else
        {
            output[outIndex + 3] = 0.0f;
        }

        outIndex += 4;
        num_bits = br.hsstell();
    }

    // A quadruple that ran past the granule's end was stuffing: unread it.
    if (num_bits > part2_3_end)
    {
        br.rewindNbits(num_bits - part2_3_end);
        outIndex -= 4;
    }

    num_bits = br.hsstell();
    if (num_bits < part2_3_end)
    {
        br.hgetbits(part2_3_end - num_bits);
    }

    if (outIndex < 576)
    {
        MemSet(&output[outIndex], 0, (576 - outIndex) * sizeof(float));
    }
}

/**
  \brief Decodes one frame: header, side information, its main data into the bit reservoir, then every granule
         (scale factors, Huffman values, requantization, joint stereo, reordering, alias reduction, the hybrid filter
         bank and the polyphase synthesis).
  \param pOutputSamples  Receives the samples per channel (channel 1 from pOutputSamples + 1152).
  \return                CODA_OK, or CODAERR_NOT_READY if there is no frame header or the reservoir lacks the frame's
                         main data (stream start).
*/
// 0x8316FD30
int Layer3Dec::Decode(float *pOutputSamples)
{
    // The decode stages' work buffers (the intensity stereo data through mpIs_pos, mpIs_rat_io, mpK).
    struct TempMemory
    {
        unsigned int is_pos[576];
        float k[2][576];
        float is_rat_io[576];
        float temp2304Bytes[3][576];
    } tempMemory;
    Layer3Temp layer3Temp;
    float *pChannelOutput[2];

    pChannelOutput[0] = pOutputSamples;
    mpTemp = &layer3Temp;
    pChannelOutput[1] = pOutputSamples + 1152;

    if (DecodeHeader() != CODA_OK)
    {
        return CODAERR_NOT_READY;
    }

    if (mErrorProt == 0)
    {
        GetBits(16); // CRC
    }

    GetSideInfo();

    int sideInfoSize;
    if (!mLSF)
    {
        sideInfoSize = 17;
        if (mMode != 3)
        {
            sideInfoSize = 32;
        }
    }
    else
    {
        sideInfoSize = 9;
        if (mMode != 3)
        {
            sideInfoSize = 17;
        }
    }

    int mainDataSize = cFrameSize - (mErrorProt ? 0 : 2) - sideInfoSize;
    int i;
    for (i = 0; i < mainDataSize; ++i)
    {
        br.hputbuf(GetBits(8));
    }

    int main_data_end = br.hsstell() >> 3;
    unsigned int flush = br.hsstell() & 7;
    if (flush)
    {
        br.hgetbits(8 - flush);
        main_data_end++;
    }

    int bytes_to_discard = mFrameStart - mpTemp->sideInfo.mainDataBegin - main_data_end;
    mFrameStart += mainDataSize;
    if (bytes_to_discard < 0)
    {
        return CODAERR_NOT_READY;
    }

    // Keep the positions inside the ring buffer.
    if (main_data_end > kReservoirSize)
    {
        mFrameStart -= kReservoirSize;
        br.rewindNbytes(kReservoirSize);
    }

    for (; bytes_to_discard > 0; --bytes_to_discard)
    {
        br.hgetbits(8);
    }

    for (unsigned int gr = 0; gr < max_gr; ++gr)
    {
        // p2304Bytes[0] and [1] are the channels' buffers, p2304Bytes[2] the free one; the stages swap them around.
        float *p2304Bytes[3];
        p2304Bytes[0] = tempMemory.temp2304Bytes[0];
        p2304Bytes[1] = tempMemory.temp2304Bytes[1];
        p2304Bytes[2] = tempMemory.temp2304Bytes[2];
        mpLoadedTwoToNegativeQuarterPower = mpTwoToNegativeQuarterPower;

        unsigned int ch;
        for (ch = 0; ch < mChannels; ++ch)
        {
            int part2_start = br.hsstell();
            if (mVersion == 1)
            {
                GetScaleFactors(ch, gr);
            }
            else
            {
                GetLsfScaleFactors(ch, gr);
            }

            sHuffCountTables[0].pEntries = gHuffTableCount0;
            sHuffCountTables[0].maxCodeBits = 6;
            sHuffCountTables[0].maxCodeShifter = 26;
            sHuffCountTables[1].pEntries = gHuffTableCount1;
            sHuffCountTables[1].maxCodeBits = 4;
            sHuffCountTables[1].maxCodeShifter = 28;

            DecodeHuffman(ch, gr, p2304Bytes[ch], part2_start);
            Dequantize(ch, gr, p2304Bytes[ch]);
        }

        if (mChannels == 2)
        {
            mpIs_pos = tempMemory.is_pos;
            mpIs_rat_io = tempMemory.is_rat_io;
            mpK = &tempMemory.k;
            Stereo(gr, (float (*)[32][18])tempMemory.temp2304Bytes[0]);
        }

        for (ch = 0; ch < mChannels; ++ch)
        {
            GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];

            // After this the channel's samples are in p2304Bytes[2] and p2304Bytes[ch] is free for the next stage.
            if (pGranuleInfo->windowSwitchingFlag && pGranuleInfo->blockType == BLOCKTYPE_SHORT)
            {
                Reorder(ch, gr, p2304Bytes[ch], p2304Bytes[2]);
            }
            else
            {
                float *pSwap = p2304Bytes[ch];
                p2304Bytes[ch] = p2304Bytes[2];
                p2304Bytes[2] = pSwap;
            }

            AntiAlias(ch, gr, p2304Bytes[2]);
            ReorderForVectoring(p2304Bytes[2], (float (*)[18][4])p2304Bytes[ch]);
            mpLoadedPrevBlockX4 = mpPrevBlockX4;
            Hybrid(ch, gr, (float (*)[18][4])p2304Bytes[ch]);
            mpLoadedPolySynthHistoryF = mpPolySynthHistoryF;
            FrequencyInversionX4((float (*)[18][4])p2304Bytes[ch]);
            ReorderForFPolySynth((float (*)[18][4])p2304Bytes[ch], (float (*)[32])p2304Bytes[2]);

            float *pFrac = p2304Bytes[2];
            for (i = 0; i < 18; ++i)
            {
                PolySynth(ch, pChannelOutput[ch], pFrac);
                pChannelOutput[ch] += 32;
                pFrac += 32;
            }
        }
    }

    return CODA_OK;
}

/**
  \brief Sets up the layer decoder: frame size, synthesis offsets, the granule count and an empty bit reservoir.
  \return  CODA_OK.
*/
// 0x8314B390
int Layer3Dec::OpenLayer()
{
    mFrameSamples = 1152;
    if (mLSF)
    {
        mFrameSamples = 576;
    }

    mBandOffset[0] = 1;
    mBandOffset[1] = 1;
    max_gr = mLSF ? 1 : 2;
    mFrameStart = 0;
    br.reset();
    return CODA_OK;
}

} // namespace core
} // namespace audio
} // namespace rw
