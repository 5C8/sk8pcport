// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CEALayer3, CODA's EA Layer 3 decoder: MPEG layer 3 granules in EA's own framing (a one-byte header per block,
/// side information packed per granule, no bit reservoir), decoded with the shared CMpegLayer3Base stages.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00), function and local names from
/// Skate It's copy (rwmovie 3.01.01, source\snd9\9\extern\coda\cmn\lbmpeg_ealayer3.cpp). The scale factor and Huffman
/// code follows the ISO dist10 layer 3 decoder. The constructor and destructor sit after eaxadecf.cpp in the
/// binary (0x8317CCB0) and DecodeMono, DecodeStereo and Decode in a later emission run (0x83168070); their place here
/// follows Skate It.

#include <string.h>
#include "codai.h"
#include "lbmpeg.h"

namespace Snd {

/**
  \brief Reads bits, allowing a count of 0.
  \param n  Number of bits, 0 to 24.
  \return   The bits, or 0 for n == 0.
*/
// 0x8312EF28
int CMpegBase::GetBitsSafely(int n)
{
    if (n == 0)
    {
        return 0;
    }

    return GetBits(n);
}

/**
  \brief Returns the read position in bits from the start of the frame data.
*/
// 0x8312EF40
unsigned int CMpegBase::GetBitPos()
{
    return 8 * (mBufPtr - mBufPtrBase) - mShiftRegBits;
}

/**
  \brief Moves the bit reader back.
  \param numBits  Number of bits to unread.
*/
// 0x8312EF60
void CMpegBase::RewindBits(int numBits)
{
    unsigned int bits = numBits + mShiftRegBits;

    mShiftRegBits = bits & 7;
    mBufPtr -= bits >> 3;

    // Reload the unread part of the current byte; on a byte boundary the old register contents stay (as in the binary).
    if (mShiftRegBits)
    {
        mShiftReg = mBufPtr[-1] << (32 - mShiftRegBits);
    }
}

/**
  \brief Constructs a closed decoder with no frame buffer.
*/
// 0x8317CCB0
CEALayer3::CEALayer3()
{
    mpDecodedFrame = 0;
}

/**
  \brief Frees the frame buffer.
*/
// 0x8317CCD8
CEALayer3::~CEALayer3()
{
    if (mpDecodedFrame)
    {
        CODADelete(mpDecodedFrame);
    }
}

/**
  \brief Reads the side information of one granule of every channel.
  \param gr  Granule (0 or 1; LSF streams have one granule).
  \return    false if a window switching block has block type 0 (invalid), else true.
*/
// 0x8312EFA0
bool CEALayer3::GetSideInfo(unsigned int gr)
{
    if (mLSF)
    {
        for (int ch = 0; ch < mChannels; ++ch)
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
            }

            pGranuleInfo->scaleFacScale = GetBits(1);
            pGranuleInfo->count1TableSelect = GetBits(1);
        }

        return true;
    }

    // EA Layer 3 stores the scale factor selection with the second granule.
    if (gr == 1)
    {
        LoadBitRegister();
        for (int ch = 0; ch < mChannels; ++ch)
        {
            unsigned char *pScfsi = mpTemp->sideInfo.ch[ch].scfsi;

            pScfsi[0] = (mShiftReg & 0x80000000) != 0;
            pScfsi[1] = (mShiftReg & 0x40000000) != 0;
            pScfsi[2] = (mShiftReg & 0x20000000) != 0;
            pScfsi[3] = (mShiftReg & 0x10000000) != 0;
            mShiftRegBits -= 4;
            mShiftReg <<= 4;
        }
    }

    // The fields after part2_3_length are taken straight out of the bit register (at most 25 bits per load).
    for (int ch = 0; ch < mChannels; ++ch)
    {
        GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];

        pGranuleInfo->part2And3Length = GetBits(12);

        LoadBitRegister();
        pGranuleInfo->bigValues = mShiftReg >> 23;
        pGranuleInfo->globalGain = mShiftReg >> 15;
        pGranuleInfo->scaleFacCompress = (mShiftReg >> 11) & 0xF;
        pGranuleInfo->windowSwitchingFlag = (mShiftReg & 0x400) != 0;
        mShiftRegBits -= 22;
        mShiftReg <<= 22;

        LoadBitRegister();
        if (pGranuleInfo->windowSwitchingFlag)
        {
            unsigned int blockType = mShiftReg >> 30;

            pGranuleInfo->blockType = blockType;
            pGranuleInfo->mixedBlockFlag = (mShiftReg & 0x20000000) != 0;
            pGranuleInfo->tableSelect[0] = (mShiftReg >> 24) & 0x1F;
            pGranuleInfo->tableSelect[1] = (mShiftReg >> 19) & 0x1F;
            pGranuleInfo->subBlockGain[0] = (mShiftReg >> 16) & 7;
            pGranuleInfo->subBlockGain[1] = (mShiftReg >> 13) & 7;
            pGranuleInfo->subBlockGain[2] = (mShiftReg >> 10) & 7;

            if ((unsigned char)blockType == 0)
            {
                return false;
            }

            if ((unsigned char)blockType == BLOCKTYPE_SHORT && pGranuleInfo->mixedBlockFlag == 0)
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
            pGranuleInfo->tableSelect[0] = mShiftReg >> 27;
            pGranuleInfo->tableSelect[1] = (mShiftReg >> 22) & 0x1F;
            pGranuleInfo->tableSelect[2] = (mShiftReg >> 17) & 0x1F;
            pGranuleInfo->region0Count = (mShiftReg >> 13) & 0xF;
            pGranuleInfo->blockType = 0;
            pGranuleInfo->region1Count = (mShiftReg >> 10) & 7;
        }

        pGranuleInfo->preFlag = (mShiftReg & 0x200) != 0;
        pGranuleInfo->scaleFacScale = (mShiftReg & 0x100) != 0;
        pGranuleInfo->count1TableSelect = (mShiftReg & 0x80) != 0;
        mShiftReg <<= 25;
        mShiftRegBits -= 25;
    }

    return true;
}

/**
  \brief Reads the MPEG-1 scale factors of one granule and channel.
  \param ch  Channel.
  \param gr  Granule.
*/
// 0x8312F488
void CEALayer3::GetScaleFactors(int ch, int gr)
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
            // Mixed: 8 long bands, then short bands 3 to 11.
            for (sfb = 0; sfb < 8; ++sfb)
            {
                pScaleFactors->longBlock[sfb] = GetBitsSafely(length0);
            }
            for (sfb = 3; sfb < 6; ++sfb)
            {
                for (window = 0; window < 3; ++window)
                {
                    pScaleFactors->shortBlock[window][sfb] = GetBitsSafely(length0);
                }
            }
            for (sfb = 6; sfb < 12; ++sfb)
            {
                for (window = 0; window < 3; ++window)
                {
                    pScaleFactors->shortBlock[window][sfb] = GetBitsSafely(length1);
                }
            }
        }
        else
        {
            for (sfb = 0; sfb < 6; ++sfb)
            {
                for (window = 0; window < 3; ++window)
                {
                    pScaleFactors->shortBlock[window][sfb] = GetBitsSafely(length0);
                }
            }
            for (sfb = 6; sfb < 12; ++sfb)
            {
                for (window = 0; window < 3; ++window)
                {
                    pScaleFactors->shortBlock[window][sfb] = GetBitsSafely(length1);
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
    const unsigned char *pScfsi = mpTemp->sideInfo.ch[ch].scfsi;

    if (pScfsi[0] == 0 || gr == 0)
    {
        for (sfb = 0; sfb < 6; ++sfb)
        {
            pScaleFactors->longBlock[sfb] = GetBitsSafely(length0);
        }
    }
    if (pScfsi[1] == 0 || gr == 0)
    {
        for (sfb = 6; sfb < 11; ++sfb)
        {
            pScaleFactors->longBlock[sfb] = GetBitsSafely(length0);
        }
    }
    if (pScfsi[2] == 0 || gr == 0)
    {
        for (sfb = 11; sfb < 16; ++sfb)
        {
            pScaleFactors->longBlock[sfb] = GetBitsSafely(length1);
        }
    }
    if (pScfsi[3] == 0 || gr == 0)
    {
        for (sfb = 16; sfb < 21; ++sfb)
        {
            pScaleFactors->longBlock[sfb] = GetBitsSafely(length1);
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
// 0x8312FE20
void CEALayer3::GetLsfScaleData(int ch, int gr, unsigned char scaleFacBuf[])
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
            scaleFacBuf[m] = GetBitsSafely(new_slen[i]);
            ++m;
        }
    }
}

/**
  \brief Reads the MPEG-2 (LSF) scale factors of one granule and channel.
  \param ch  Channel.
  \param gr  Granule.
*/
// 0x83130178
void CEALayer3::GetLsfScaleFactors(int ch, int gr)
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
  \brief Huffman-decodes and scales the spectral values of one granule and channel by the global gain.
  \param ch           Channel.
  \param gr           Granule.
  \param output       Receives the 576 values (the rest after the coded part are cleared).
  \param part2_start  Bit position where the granule's scale factors started.
*/
// 0x83130308
void CEALayer3::DecodeHuffman(int ch, int gr, float output[], int part2_start)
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
        const HuffTable *pTable = &sHuffTables[tableSelect];

        if (pTable->pEntries == 0)
        {
            output[i] = 0.0f;
            output[i + 1] = 0.0f;
            continue;
        }

        // Walk the code tree: a negative entry is a node (the 1 branch is -entry further on), the leaf holds x in the
        // high and y in the low nibble.
        LoadBitRegister();
        const short *pEntry = pTable->pEntries;
        short index;
        for (index = *pEntry; index < 0; index = *pEntry)
        {
            ++pEntry;
            if ((int)mShiftReg < 0)
            {
                pEntry -= index;
            }
            mShiftRegBits--;
            mShiftReg <<= 1;
        }

        int x = index >> 4;
        int y = index & 0xF;

        if (x == 15 && linearBits)
        {
            x = GetBits(linearBits) + 15;
        }
        if (x)
        {
            if ((int)mShiftReg < 0)
            {
                output[i] = sToPowerOf4over3[x] * negativeGlobalGain;
            }
            else
            {
                output[i] = sToPowerOf4over3[x] * globalGain;
            }
            mShiftRegBits--;
            mShiftReg <<= 1;
        }
        else
        {
            output[i] = 0.0f;
        }

        if (y == 15 && linearBits)
        {
            y = GetBits(linearBits) + 15;
        }
        if (y)
        {
            if ((int)mShiftReg < 0)
            {
                output[i + 1] = sToPowerOf4over3[y] * negativeGlobalGain;
            }
            else
            {
                output[i + 1] = sToPowerOf4over3[y] * globalGain;
            }
            mShiftRegBits--;
            mShiftReg <<= 1;
        }
        else
        {
            output[i + 1] = 0.0f;
        }
    }

    // count1 region: quadruples of -1/0/+1 until the granule's bits are used up.
    const HuffCountTable *pCountTable = &sHuffCountTables[pGranuleInfo->count1TableSelect];
    int num_bits = GetBitPos();

    while (num_bits < part2_3_end)
    {
        if (i >= 576)
        {
            break;
        }

        LoadBitRegister();
        const HuffEntry *pCountEntry = &pCountTable->pEntries[mShiftReg >> pCountTable->maxCodeShifter];
        mShiftRegBits -= pCountEntry->length;
        mShiftReg <<= pCountEntry->length;

        if (pCountEntry->value & 8)
        {
            output[i] = ((int)mShiftReg >= 0) ? globalGain : negativeGlobalGain;
            mShiftRegBits--;
            mShiftReg <<= 1;
        }
        else
        {
            output[i] = 0.0f;
        }

        if (pCountEntry->value & 4)
        {
            output[i + 1] = ((int)mShiftReg >= 0) ? globalGain : negativeGlobalGain;
            mShiftRegBits--;
            mShiftReg <<= 1;
        }
        else
        {
            output[i + 1] = 0.0f;
        }

        if (pCountEntry->value & 2)
        {
            output[i + 2] = ((int)mShiftReg >= 0) ? globalGain : negativeGlobalGain;
            mShiftRegBits--;
            mShiftReg <<= 1;
        }
        else
        {
            output[i + 2] = 0.0f;
        }

        if (pCountEntry->value & 1)
        {
            output[i + 3] = ((int)mShiftReg >= 0) ? globalGain : negativeGlobalGain;
            mShiftRegBits--;
            mShiftReg <<= 1;
        }
        else
        {
            output[i + 3] = 0.0f;
        }

        i += 4;
        num_bits = GetBitPos();
    }

    // A quadruple that ran past the granule's end was stuffing: unread it.
    if (num_bits > part2_3_end)
    {
        RewindBits(num_bits - part2_3_end);
        i -= 4;
    }

    num_bits = GetBitPos();
    if (num_bits < part2_3_end)
    {
        GetBits(part2_3_end - num_bits);
    }

    if (i < 576)
    {
        memset(&output[i], 0, (576 - i) * sizeof(float));
    }
}

/**
  \brief Parses the one-byte EA Layer 3 block header.
  \param hdr  The header byte: version (bits 6-7), sampling frequency (4-5), mode (2-3), mode extension (0-1).
  \return     CODA_OK.
*/
// 0x83130880
int CEALayer3::ProcessHeader(unsigned int hdr)
{
    unsigned int idbits = (hdr >> 6) & 3;
    unsigned int sampratebits = (hdr >> 4) & 3;

    mModeExt = hdr & 3;
    mLayer = 3;
    mMode = (hdr >> 2) & 3;
    // Version bits as in the MPEG header: 0 = MPEG-2.5, 2 = MPEG-2, 3 = MPEG-1.
    mMPEG25 = idbits == 0;
    mLSF = idbits != 3;
    mVersion = (hdr & 0x40) != 0;

    if (mMPEG25)
    {
        mSampFreqIdx = sampratebits + 6;
        sfreq = sampratebits + 6;
    }
    else
    {
        mSampFreqIdx = sampratebits + mLSF * 3;
        sfreq = sampratebits + (mLSF ? 3 : 0);
    }

    mChannels = (mMode == 3) ? 1 : 2;
    Real_mSampFreq = mSampFreq = sSampleRateTable[mSampFreqIdx];
    return CODA_OK;
}

/**
  \brief Opens the decoder on a stream of EA Layer 3 blocks: parses the first header, sets up the synthesis filter
         and allocates the frame buffer.
  \param mybuf     First block.
  \param fileSize  Unused.
  \return          CODA_OK, or the header's error.
*/
// 0x83130950
int CEALayer3::Open(void *mybuf, int fileSize)
{
    if (mOpened)
    {
        Close();
    }

    mBufPtrBase = (unsigned char *)mybuf;
    mBufPtr = (unsigned char *)mybuf;
    mOpened = 1;

    int result = ProcessHeader(*(unsigned char *)mybuf);
    if (result == CODAERR_NOT_READY)
    {
        return result;
    }

    OpenSynth();

    if (mpDecodedFrame == 0)
    {
        mFrameSize = 2304 * mChannels;
        mpDecodedFrame = (float *)CODANew(mFrameSize);
    }

    mBandOffset[0] = 1;
    mBandOffset[1] = 1;
    Reset();
    return CODA_OK;
}

/**
  \brief Decodes one granule of a mono block into 576 samples.
  \param pOutputSamples  Receives the samples.
  \return                CODA_OK.
*/
// 0x83168070
int CEALayer3::DecodeMono(float *pOutputSamples)
{
    struct TempMemory
    {
        int temp2304Bytes[2][576];
    } tempMemory;
    Layer3Temp layer3Temp;

    float *pFrac = (float *)tempMemory.temp2304Bytes[0];
    void *pTemp = tempMemory.temp2304Bytes[1];

    mpTemp = &layer3Temp;

    unsigned int gr = GetBits(1);
    GetSideInfo(gr);

    int part2_start = GetBitPos();
    if (mVersion == 1)
    {
        GetScaleFactors(0, gr);
    }
    else
    {
        GetLsfScaleFactors(0, gr);
    }

    DecodeHuffman(0, gr, (float *)tempMemory.temp2304Bytes[0], part2_start);
    Dequantize(0, gr, (float *)tempMemory.temp2304Bytes[0]);

    GranuleInfo *pGranuleInfo = &mGranuleInfo[0][gr];
    if (pGranuleInfo->windowSwitchingFlag && pGranuleInfo->blockType == BLOCKTYPE_SHORT)
    {
        Reorder(0, gr, (float *)tempMemory.temp2304Bytes[0], (float *)tempMemory.temp2304Bytes[1]);
        pFrac = (float *)tempMemory.temp2304Bytes[1];
        pTemp = tempMemory.temp2304Bytes[0];
    }

    AntiAlias(0, gr, pFrac);
    ReorderForVectoring(pFrac, (float (*)[18][4])pTemp);
    Hybrid(0, gr, (float (*)[18][4])pTemp);
    FrequencyInversionX4((float (*)[18][4])pTemp);

    if (MPEGuse_MMX == 0)
    {
        ReorderForFPolySynth((float (*)[18][4])pTemp, (float (*)[32])pFrac);
        for (int i = 0; i < 18; ++i)
        {
            PolySynth(0, pOutputSamples, pFrac);
            pOutputSamples += 32;
            pFrac += 32;
        }
    }

    // Skip to the next byte: the block ends there.
    unsigned int flush = GetBitPos() & 7;
    if (flush)
    {
        GetBits(8 - flush);
    }

    cFrameSize = GetBitPos() >> 3;
    return CODA_OK;
}

/**
  \brief Decodes one granule of a stereo block into 576 samples per channel (channel 1 after channel 0).
  \param pOutputSamples  Receives the samples.
  \return                CODA_OK.
*/
// 0x83168230
int CEALayer3::DecodeStereo(float *pOutputSamples)
{
    struct TempMemory
    {
        int temp2304Bytes[3][576];
    } tempMemory;
    Layer3Temp layer3Temp;

    // p2304Bytes[0] and [1] are the channels' buffers, p2304Bytes[2] the free one; the stages swap them around.
    float *p2304Bytes[3];
    p2304Bytes[0] = (float *)tempMemory.temp2304Bytes[0];
    p2304Bytes[1] = (float *)tempMemory.temp2304Bytes[1];
    p2304Bytes[2] = (float *)tempMemory.temp2304Bytes[2];

    mpTemp = &layer3Temp;

    unsigned int gr = GetBits(1);
    GetSideInfo(gr);

    unsigned int ch;
    for (ch = 0; ch < mChannels; ++ch)
    {
        int part2_start = GetBitPos();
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

    Stereo(gr, (float (*)[32][18])tempMemory.temp2304Bytes[0]);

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
        Hybrid(ch, gr, (float (*)[18][4])p2304Bytes[ch]);
        FrequencyInversionX4((float (*)[18][4])p2304Bytes[ch]);

        if (MPEGuse_MMX == 0)
        {
            ReorderForFPolySynth((float (*)[18][4])p2304Bytes[ch], (float (*)[32])p2304Bytes[2]);
            float *pFrac = p2304Bytes[2];
            for (int i = 0; i < 18; ++i)
            {
                PolySynth(ch, pOutputSamples, pFrac);
                pOutputSamples += 32;
                pFrac += 32;
            }
        }
    }

    unsigned int flush = GetBitPos() & 7;
    if (flush)
    {
        GetBits(8 - flush);
    }

    cFrameSize = GetBitPos() >> 3;
    return CODA_OK;
}

/**
  \brief Decodes the block at the read position into mpDecodedFrame; cFrameSize receives its size in bytes.
  \return  CODA_OK.
*/
// 0x83168480
int CEALayer3::Decode()
{
    mBufPtrBase = mBufPtr;
    ProcessHeader(GetBits(8));

    int ret;
    if (mChannels == 1)
    {
        ret = DecodeMono(mpDecodedFrame);
    }
    else
    {
        ret = DecodeStereo(mpDecodedFrame);
    }

    return ret;
}

} // namespace Snd
