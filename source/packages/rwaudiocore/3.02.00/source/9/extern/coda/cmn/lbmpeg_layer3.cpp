// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CMpegLayer3, CODA's MPEG-1/2/2.5 layer 3 decoder, and its bit reservoir (Bit_Reserve).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00); Skate It's copy of the decoder
/// has no CMpegLayer3, so names follow the EA Layer 3 twins in lbmpeg_ealayer3.cpp and the ISO dist10 layer 3
/// decoder this code derives from (Bit_Reserve's hgetbits/hputbuf/rewindNbits, main_data_begin handling).
/// Decode_Layer3 and Decode sit in a later emission run of the unit (0x831684F8); their place here is UNPROVEN.

#include <string.h>
#include "codai.h"
#include "lbmpeg.h"

namespace Snd {

/// Size of the bit reservoir ring buffer in bytes.
enum
{
    kReservoirSize = 2048
};

/**
  \brief Empties the reservoir.
*/
// 0x83130A20
void Bit_Reserve::reset()
{
    mInPtr = 0;
    mOutPtr = 0;
    mCached = 0;
}

/**
  \brief Returns the read position in bits (not wrapped).
*/
// 0x83130A38
unsigned int Bit_Reserve::hsstell() const
{
    return 8 * mOutPtr - mCached;
}

/**
  \brief Reads bits from the reservoir (most significant bit first).
  \param N  Number of bits, 0 to 32.
  \return   The bits, right-aligned.
*/
// 0x83130A50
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
// 0x83130AF8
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
// 0x83130B50
void Bit_Reserve::hputbuf(int value)
{
    mBuffer[mInPtr] = value;
    mInPtr = (mInPtr + 1) & (kReservoirSize - 1);
}

/**
  \brief Moves the read position back.
  \param numBits  Number of bits to unread.
*/
// 0x83130B70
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
// 0x83130BC0
void Bit_Reserve::rewindNbytes(int numBytes)
{
    mOutPtr -= numBytes;
    if (mCached)
    {
        mCacheData = mBuffer[(mOutPtr - 1) & (kReservoirSize - 1)] << (32 - mCached);
    }
}

/**
  \brief Reads the side information of a frame (both granules for MPEG-1, one for LSF).
  \return  false if a window switching block has block type 0 (invalid), else true.
*/
// 0x83130BF8
bool CMpegLayer3::GetSideInfo()
{
    Layer3SideInfo *pSideInfo = &mpTemp->sideInfo;
    int ch;

    if (mLSF)
    {
        pSideInfo->mainDataBegin = GetBits(8);
        GetBits((mChannels == 1) ? 1 : 2); // private bits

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

    pSideInfo->mainDataBegin = GetBits(9);
    GetBits((mChannels == 1) ? 5 : 3); // private bits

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

                if (pGranuleInfo->blockType == BLOCKTYPE_SHORT && pGranuleInfo->mixedBlockFlag == 0)
                {
                    pGranuleInfo->region0Count = 8;
                    pGranuleInfo->region1Count = 12;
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

            pGranuleInfo->preFlag = GetBits(1);
            pGranuleInfo->scaleFacScale = GetBits(1);
            pGranuleInfo->count1TableSelect = GetBits(1);
        }
    }

    return true;
}

/**
  \brief Reads the MPEG-1 scale factors of one granule and channel from the bit reservoir.
  \param ch  Channel.
  \param gr  Granule.
*/
// 0x831317D0
void CMpegLayer3::GetScaleFactors(unsigned int ch, unsigned int gr)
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
        }
        else
        {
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
        }

        for (window = 0; window < 3; ++window)
        {
            pScaleFactors->shortBlock[window][12] = 0;
        }
        return;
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
// 0x83131E50
void CMpegLayer3::GetLsfScaleData(int ch, int gr, unsigned char scaleFacBuf[])
{
    GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];
    unsigned int scalefac_comp = pGranuleInfo->scaleFacCompress;
    unsigned int mode_ext = mModeExt;
    unsigned int new_slen[4];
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
    // ranges leaves new_slen unset (as in dist10).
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
// 0x83132160
void CMpegLayer3::GetLsfScaleFactors(int ch, int gr)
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
        }
        else
        {
            for (sfb = 0; sfb < 12; ++sfb)
            {
                for (window = 0; window < 3; ++window)
                {
                    pScaleFactors->shortBlock[window][sfb] = scaleFacBuf[m++];
                }
            }
        }

        for (window = 0; window < 3; ++window)
        {
            pScaleFactors->shortBlock[window][12] = 0;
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
  \brief Huffman-decodes and scales the spectral values of one granule and channel by the global gain, reading
         from the bit reservoir.
  \param ch           Channel.
  \param gr           Granule.
  \param output       Receives the 576 values (the rest after the coded part are cleared).
  \param part2_start  Reservoir bit position where the granule's scale factors started.
*/
// 0x83132300
void CMpegLayer3::DecodeHuffman(int ch, int gr, float output[], int part2_start)
{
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

    // 2^((global_gain - 210) / 4); sTwoToNegativeQuarterPower[i] is 2^((45 - i) / 4).
    int bigValues = pGranuleInfo->bigValues * 2;
    float globalGain = sTwoToNegativeQuarterPower[255 - pGranuleInfo->globalGain];
    float negativeGlobalGain = -globalGain;
    int i = 0;

    for (; i < bigValues; i += 2)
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
        const short *pEntry = sHuffTables[tableSelect].pEntries;

        if (pEntry == 0)
        {
            output[i] = 0.0f;
            output[i + 1] = 0.0f;
            continue;
        }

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

        if (x == 15 && linearBits)
        {
            x = br.hgetbits(linearBits) + 15;
        }
        if (x)
        {
            if (br.hget1bit())
            {
                output[i] = sToPowerOf4over3[x] * negativeGlobalGain;
            }
            else
            {
                output[i] = sToPowerOf4over3[x] * globalGain;
            }
        }
        else
        {
            output[i] = 0.0f;
        }

        if (y == 15 && linearBits)
        {
            y = br.hgetbits(linearBits) + 15;
        }
        if (y)
        {
            if (br.hget1bit())
            {
                output[i + 1] = sToPowerOf4over3[y] * negativeGlobalGain;
            }
            else
            {
                output[i + 1] = sToPowerOf4over3[y] * globalGain;
            }
        }
        else
        {
            output[i + 1] = 0.0f;
        }
    }

    // count1 region: read the longest code, then give back the bits the code did not use.
    const HuffCountTable *pCountTable = &sHuffCountTables[pGranuleInfo->count1TableSelect];
    int num_bits = br.hsstell();

    while (num_bits < part2_3_end)
    {
        if (i >= 576)
        {
            break;
        }

        const HuffEntry *pCountEntry = &pCountTable->pEntries[br.hgetbits(pCountTable->maxCodeBits)];
        br.rewindNbits(pCountTable->maxCodeBits - pCountEntry->length);

        if (pCountEntry->value & 8)
        {
            output[i] = br.hget1bit() ? negativeGlobalGain : globalGain;
        }
        else
        {
            output[i] = 0.0f;
        }

        if (pCountEntry->value & 4)
        {
            output[i + 1] = br.hget1bit() ? negativeGlobalGain : globalGain;
        }
        else
        {
            output[i + 1] = 0.0f;
        }

        if (pCountEntry->value & 2)
        {
            output[i + 2] = br.hget1bit() ? negativeGlobalGain : globalGain;
        }
        else
        {
            output[i + 2] = 0.0f;
        }

        if (pCountEntry->value & 1)
        {
            output[i + 3] = br.hget1bit() ? negativeGlobalGain : globalGain;
        }
        else
        {
            output[i + 3] = 0.0f;
        }

        i += 4;
        num_bits = br.hsstell();
    }

    // A quadruple that ran past the granule's end was stuffing: unread it.
    if (num_bits > part2_3_end)
    {
        br.rewindNbits(num_bits - part2_3_end);
        i -= 4;
    }

    num_bits = br.hsstell();
    if (num_bits < part2_3_end)
    {
        br.hgetbits(part2_3_end - num_bits);
    }

    if (i < 576)
    {
        memset(&output[i], 0, (576 - i) * sizeof(float));
    }
}

/**
  \brief Sets up the layer decoder: frame size, synthesis offsets, and for layer 3 the granule count and an empty
         bit reservoir.
  \return  CODA_OK.
*/
// 0x83132978
int CMpegLayer3::OpenLayer()
{
    int result = CMpegBase::OpenLayer();

    if (mLayer == 3)
    {
        mFrameStart = 0;
        max_gr = mLSF ? 1 : 2;
        br.reset();
    }

    return result;
}

/**
  \brief Decodes one layer 3 frame: moves its main data into the bit reservoir, then decodes every granule.
  \param pOutputSamples  Receives 1152 samples per channel (channel 1 from pOutputSamples + 1152).
  \return                CODA_OK, or CODAERR_NOT_READY if the reservoir lacks the frame's main data (stream start).
*/
// 0x831684F8
int CMpegLayer3::Decode_Layer3(float *pOutputSamples)
{
    struct TempMemory
    {
        int temp2304Bytes[3][576];
    } tempMemory;
    Layer3Temp layer3Temp;
    float *pChannelOutput[2];

    pChannelOutput[0] = pOutputSamples;
    pChannelOutput[1] = pOutputSamples + 1152;
    mpTemp = &layer3Temp;

    if (mErrorProt == 0)
    {
        GetBits(16); // CRC
    }

    GetSideInfo();

    int sideInfoSize;
    if (mLSF)
    {
        sideInfoSize = (mMode == 3) ? 9 : 17;
    }
    else
    {
        sideInfoSize = (mMode == 3) ? 17 : 32;
    }

    int mainDataSize = cFrameSize - (mErrorProt ? 0 : 2) - sideInfoSize;
    int i;
    for (i = mainDataSize; i > 0; --i)
    {
        br.hputbuf(GetBits(8));
    }

    unsigned int main_data_end = br.hsstell() >> 3;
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
    if (main_data_end > 2048)
    {
        mFrameStart -= 2048;
        br.rewindNbytes(2048);
    }

    for (; bytes_to_discard > 0; --bytes_to_discard)
    {
        br.hgetbits(8);
    }

    for (int gr = 0; gr < max_gr; ++gr)
    {
        float *p2304Bytes[2];
        p2304Bytes[0] = (float *)tempMemory.temp2304Bytes[0];
        p2304Bytes[1] = (float *)tempMemory.temp2304Bytes[1];
        float *pTemp = (float *)tempMemory.temp2304Bytes[2];

        int ch;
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

            DecodeHuffman(ch, gr, p2304Bytes[ch], part2_start);
            Dequantize(ch, gr, p2304Bytes[ch]);
        }

        if (mChannels == 2)
        {
            Stereo(gr, (float (*)[32][18])tempMemory.temp2304Bytes[0]);
        }

        for (ch = 0; ch < mChannels; ++ch)
        {
            GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];

            // After this the channel's samples are in pTemp and p2304Bytes[ch] is free for the next stage.
            if (pGranuleInfo->windowSwitchingFlag && pGranuleInfo->blockType == BLOCKTYPE_SHORT)
            {
                Reorder(ch, gr, p2304Bytes[ch], pTemp);
            }
            else
            {
                float *pSwap = p2304Bytes[ch];
                p2304Bytes[ch] = pTemp;
                pTemp = pSwap;
            }

            AntiAlias(ch, gr, pTemp);
            ReorderForVectoring(pTemp, (float (*)[18][4])p2304Bytes[ch]);
            Hybrid(ch, gr, (float (*)[18][4])p2304Bytes[ch]);
            FrequencyInversionX4((float (*)[18][4])p2304Bytes[ch]);

            if (MPEGuse_MMX == 0)
            {
                ReorderForFPolySynth((float (*)[18][4])p2304Bytes[ch], (float (*)[32])pTemp);
                float *pFrac = pTemp;
                for (i = 0; i < 18; ++i)
                {
                    PolySynth(ch, pChannelOutput[ch], pFrac);
                    pChannelOutput[ch] += 32;
                    pFrac += 32;
                }
            }
        }
    }

    return CODA_OK;
}

/**
  \brief Decodes the next frame.
  \param pOutputSamples  Receives 1152 samples per channel.
  \return                CODA_OK, or CODAERR_NOT_READY (no frame header, a layer other than 3, or missing main data).
*/
// 0x831688B0
int CMpegLayer3::Decode(float *pOutputSamples)
{
    int result = CODAERR_NOT_READY;

    if (DecodeHeader() != CODA_OK)
    {
        return CODAERR_NOT_READY;
    }

    if (mLayer == 3)
    {
        result = Decode_Layer3(pOutputSamples);
    }

    return result;
}

} // namespace Snd
