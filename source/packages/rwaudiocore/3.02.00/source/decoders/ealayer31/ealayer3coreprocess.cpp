// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EALayer3Core decoding: MPEG layer 3 granules in EA's own framing (a one-byte header per granule, side
/// information packed per granule, no bit reservoir), decoded with the CMpegLayer3Base stages. The EA Layer 3
/// (3.1) decoder EaLayer31Dec runs one EALayer3Core per channel pair.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00), the function order from Skate
/// It's copy (ealayer3coreprocess.cpp lines 127 to 1222). The bit reader, side information and scale factor code is
/// the HELPER_ decoder's (decoders\ealayer30\helper_lbmpeg_ealayer3.cpp, ISO dist10), with the bit
/// register refilled up to 24 bits (CMpegBase::LoadBitRegister); DecodeHuffman reads the code tables 8 bits at a
/// time, per big-values region from the tables Decode loaded (mpLoadedTableSelect); Decode decodes one granule
/// of one or two channels into the caller's buffers. DecodeHuffman, Open and Decode sit in a later emission run
/// (0x83171758); their place here follows Skate It.

#include "rw/audio/core/private/mpeg.h"
#include "../../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Reads bits, allowing a count of 0.
  \param n  Number of bits, 0 to 24.
  \return   The bits, or 0 for n == 0.
*/
// 0x83152CE0
short EALayer3Core::GetBitsSafely(int n)
{
    if (n == 0)
    {
        return 0;
    }

    return (unsigned short)GetBits(n);
}

/**
  \brief Returns the read position in bits from the start of the frame data.
*/
// 0x83152D20
unsigned int EALayer3Core::GetBitPos()
{
    return 8 * (mBufPtr - mBufPtrBase) - mShiftRegBits;
}

/**
  \brief Moves the bit reader back.
  \param numBits  Number of bits to unread.
*/
// 0x83152D40
void EALayer3Core::RewindBits(int numBits)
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
  \brief Reads the side information of one granule of every channel.
  \param gr  Granule (0 or 1; LSF streams have one granule).
  \return    false if a window switching block has block type 0 (invalid), else true.
*/
// 0x83152D80
bool EALayer3Core::GetSideInfo(unsigned int gr)
{
    if (!mLSF)
    {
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

/**
  \brief Reads the MPEG-1 scale factors of one granule and channel.
  \param ch  Channel.
  \param gr  Granule.
*/
// 0x83153270
void EALayer3Core::GetScaleFactors(int ch, int gr)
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
// 0x83153CF8
void EALayer3Core::GetLsfScaleData(int ch, int gr, unsigned char scaleFacBuf[])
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
// 0x83154068
void EALayer3Core::GetLsfScaleFactors(int ch, int gr)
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
  \brief Huffman-decodes and requantizes the spectral values of one granule and channel, scaled by the global gain.
  \param ch           Channel.
  \param gr           Granule.
  \param output       Receives the 576 values (the rest after the coded part are cleared).
  \param part2_start  Bit position where the granule's scale factors started.
*/
// 0x83171758
void EALayer3Core::DecodeHuffman(int ch, int gr, float output[], int part2_start)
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

    // The big-values part in three regions, each with its own code table (Decode loaded them into
    // mpLoadedTableSelect).
    short outIndex = 0;
    int bigValues = pGranuleInfo->bigValues * 2;
    int regionEnd[3];
    regionEnd[0] = (region1Start < bigValues) ? region1Start : bigValues;
    regionEnd[1] = (region2Start < bigValues) ? region2Start : bigValues;
    regionEnd[2] = bigValues;

    // 2^((global_gain - 210) / 4); gTwoToNegativeQuarterPower[i] is 2^((45 - i) / 4).
    float globalGain = mpLoadedTwoToNegativeQuarterPower[255 - pGranuleInfo->globalGain];
    float negativeGlobalGain = -globalGain;

    for (int region = 0; region < 3; ++region)
    {
        const short *pTable = mpLoadedTableSelect[region];
        int linearBits = sHuffTableLinearBits[pGranuleInfo->tableSelect[region]];

        if (pTable)
        {
            for (; outIndex < regionEnd[region]; outIndex += 2)
            {
                // Refill the bit register, but never with bytes past the end of the granule's bits.
                int bitPos = GetBitPos();
                while (mShiftRegBits <= 24)
                {
                    if (mShiftRegBits + bitPos >= part2_3_end)
                    {
                        break;
                    }
                    mShiftReg |= *mBufPtr++ << (24 - mShiftRegBits);
                    mShiftRegBits += 8;
                }

                // The next 8 bits pick a leaf (code length and value) or the subtree of a longer code.
                short entry = pTable[mShiftReg >> 24];
                int value;
                if (entry >= 0)
                {
                    value = entry & 0xFF;
                    short codeLength = entry >> 8;
                    mShiftRegBits -= codeLength;
                    mShiftReg <<= codeLength;
                }
                else
                {
                    mShiftReg <<= 8;
                    mShiftRegBits -= 8;

                    const short *pEntry = pTable - entry;
                    for (value = *pEntry; value < 0; value = *pEntry)
                    {
                        ++pEntry;
                        if ((int)mShiftReg < 0)
                        {
                            pEntry -= value;
                        }
                        mShiftRegBits--;
                        mShiftReg <<= 1;
                    }
                }

                int x = value >> 4;
                int y = value & 0xF;
                float *pOutput = &output[outIndex];

                // An escape value 15 is followed by linbits more bits (read without a refill).
                if (x == 15 && linearBits)
                {
                    x = (mShiftReg >> (32 - linearBits)) + 15;
                    mShiftRegBits -= linearBits;
                    mShiftReg <<= linearBits;
                }
                if (x)
                {
                    if ((int)mShiftReg < 0)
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
                    mShiftRegBits--;
                    mShiftReg <<= 1;
                }
                else
                {
                    pOutput[0] = 0.0f;
                }

                // Refill again (against the bit position of the pair's start).
                while (mShiftRegBits <= 24)
                {
                    if (mShiftRegBits + bitPos >= part2_3_end)
                    {
                        break;
                    }
                    mShiftReg |= *mBufPtr++ << (24 - mShiftRegBits);
                    mShiftRegBits += 8;
                }

                if (y == 15 && linearBits)
                {
                    y = (mShiftReg >> (32 - linearBits)) + 15;
                    mShiftRegBits -= linearBits;
                    mShiftReg <<= linearBits;
                }
                if (y)
                {
                    if ((int)mShiftReg < 0)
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
                    mShiftRegBits--;
                    mShiftReg <<= 1;
                }
                else
                {
                    pOutput[1] = 0.0f;
                }
            }
        }
        else
        {
            // No code table: the region is all zeros.
            MemSet(&output[outIndex], 0, (regionEnd[region] - outIndex) * sizeof(float));
            outIndex = regionEnd[region];
        }
    }

    // The values still waiting (SToPowerOf4over3 is called even with none).
    SToPowerOf4over3(SToPowerOf4over3Count, SToPowerOf4over3Input, SToPowerOf4over3Results);
    for (k = 0; k < SToPowerOf4over3Count; ++k)
    {
        output[SToPowerOf4over3Index[k]] *= SToPowerOf4over3Results[k];
    }

    // count1 region: quadruples of -1/0/+1 until the granule's bits are used up.
    const HuffCountTable *pCountTable = &sHuffCountTables[pGranuleInfo->count1TableSelect];
    int num_bits = GetBitPos();

    while (num_bits < part2_3_end)
    {
        if (outIndex >= 576)
        {
            break;
        }

        while (mShiftRegBits <= 24)
        {
            if (mShiftRegBits + num_bits >= part2_3_end)
            {
                break;
            }
            mShiftReg |= *mBufPtr++ << (24 - mShiftRegBits);
            mShiftRegBits += 8;
        }

        const HuffEntry *pCountEntry = &pCountTable->pEntries[mShiftReg >> pCountTable->maxCodeShifter];
        mShiftRegBits -= pCountEntry->length;
        mShiftReg <<= pCountEntry->length;

        if (pCountEntry->value & 8)
        {
            if ((int)mShiftReg < 0)
            {
                output[outIndex] = negativeGlobalGain;
            }
            else
            {
                output[outIndex] = globalGain;
            }
            mShiftRegBits--;
            mShiftReg <<= 1;
        }
        else
        {
            output[outIndex] = 0.0f;
        }

        if (pCountEntry->value & 4)
        {
            if ((int)mShiftReg < 0)
            {
                output[outIndex + 1] = negativeGlobalGain;
            }
            else
            {
                output[outIndex + 1] = globalGain;
            }
            mShiftRegBits--;
            mShiftReg <<= 1;
        }
        else
        {
            output[outIndex + 1] = 0.0f;
        }

        if (pCountEntry->value & 2)
        {
            if ((int)mShiftReg < 0)
            {
                output[outIndex + 2] = negativeGlobalGain;
            }
            else
            {
                output[outIndex + 2] = globalGain;
            }
            mShiftRegBits--;
            mShiftReg <<= 1;
        }
        else
        {
            output[outIndex + 2] = 0.0f;
        }

        if (pCountEntry->value & 1)
        {
            if ((int)mShiftReg < 0)
            {
                output[outIndex + 3] = negativeGlobalGain;
            }
            else
            {
                output[outIndex + 3] = globalGain;
            }
            mShiftRegBits--;
            mShiftReg <<= 1;
        }
        else
        {
            output[outIndex + 3] = 0.0f;
        }

        outIndex += 4;
        num_bits = GetBitPos();
    }

    // A quadruple that ran past the granule's end was stuffing: unread it.
    if (num_bits > part2_3_end)
    {
        RewindBits(num_bits - part2_3_end);
        outIndex -= 4;
    }

    num_bits = GetBitPos();
    if (num_bits < part2_3_end)
    {
        GetBits(part2_3_end - num_bits);
    }

    if (outIndex < 576)
    {
        MemSet(&output[outIndex], 0, (576 - outIndex) * sizeof(float));
    }
}

/**
  \brief Parses the one-byte EA Layer 3 block header.
  \param hdr  The header byte: version (bits 6-7), sampling frequency (4-5), mode (2-3), mode extension (0-1).
  \return     CODA_OK.
*/
// 0x83154208
int EALayer3Core::ProcessEALayer3Header(unsigned int hdr)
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
        // sfreq is left as it was: sfBandIndex has no MPEG-2.5 rows (binary behavior, kept).
        mSampFreqIdx = sampratebits + 6;
    }
    else
    {
        // sfBandIndex lists the LSF rates first.
        mSampFreqIdx = sampratebits + mLSF * 3;
        sfreq = sampratebits + (mLSF ? 0 : 3);
    }

    mChannels = (mMode == 3) ? 1 : 2;
    Real_mSampFreq = mSampFreq = sSampleRateTable[mSampFreqIdx];
    return CODA_OK;
}

/**
  \brief Opens the decoder on a stream of EA Layer 3 granules (the synthesis and hybrid histories were allocated by
         the constructor).
  \param mybuf     First granule.
  \param fileSize  Unused.
  \return          CODA_OK.
*/
// 0x83172208
int EALayer3Core::Open(void *mybuf, int fileSize)
{
    if (mOpened)
    {
        Close();
    }

    mBufPtrBase = (unsigned char *)mybuf;
    mBufPtr = (unsigned char *)mybuf;
    mOpened = 1;

    // CMpegBase's MPEG header parser on the first data byte: it never finds a frame sync there and changes nothing
    // (binary behavior, kept; Decode parses each granule's EA header with ProcessEALayer3Header).
    ProcessHeader(*mBufPtr);

    // Clear the synthesis history before the first granule (Decode).
    mResetSynthRequired = 1;
    mFrameSamples = 576;
    mBandOffset[0] = 1;
    mBandOffset[1] = 1;
    Reset();
    return CODA_OK;
}

/**
  \brief Decodes the granule at the read position: one-byte EA header, granule number bit, side information, then
         for each channel scale factors, Huffman values, requantization, (joint stereo,) reordering, alias reduction,
         the hybrid filter bank and the polyphase synthesis into 576 samples. cFrameSize receives the granule's size
         in bytes.
  \param ppOutputSamples  Receives the samples of each channel (one or two).
  \return                 CODA_OK.
*/
// 0x83172280
int EALayer3Core::Decode(float **ppOutputSamples)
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

    mBufPtrBase = mBufPtr;
    ProcessEALayer3Header(GetBits(8));

    // p2304Bytes[0] and [1] are the channels' buffers, p2304Bytes[2] the free one; the stages swap them around.
    mpTemp = &layer3Temp;

    float *p2304Bytes[3];
    p2304Bytes[0] = tempMemory.temp2304Bytes[0];
    p2304Bytes[1] = tempMemory.temp2304Bytes[1];
    p2304Bytes[2] = tempMemory.temp2304Bytes[2];

    float *pOutputSamples[2];
    pOutputSamples[0] = ppOutputSamples[0];
    pOutputSamples[1] = ppOutputSamples[1];

    unsigned int gr = GetBits(1);
    GetSideInfo(gr);
    mpLoadedTwoToNegativeQuarterPower = mpTwoToNegativeQuarterPower;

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

        // The code tables of the big-values regions (two regions with window switching).
        GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];
        int numRegions = pGranuleInfo->windowSwitchingFlag ? 2 : 3;
        for (int region = 0; region < numRegions; ++region)
        {
            mpLoadedTableSelect[region] = mHuffTables[pGranuleInfo->tableSelect[region]].pEntries;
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

    if (mChannels > 1)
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
        if (mResetSynthRequired)
        {
            ResetSynth();
            mResetSynthRequired = 0;
        }

        FrequencyInversionX4((float (*)[18][4])p2304Bytes[ch]);
        ReorderForFPolySynth((float (*)[18][4])p2304Bytes[ch], (float (*)[32])p2304Bytes[2]);

        float *pFrac = p2304Bytes[2];
        for (int i = 0; i < 18; ++i)
        {
            PolySynth(ch, pOutputSamples[ch], pFrac);
            pOutputSamples[ch] += 32;
            pFrac += 32;
        }
    }

    // Skip to the next byte boundary: the next granule starts there.
    unsigned int flush = GetBitPos() & 7;
    if (flush)
    {
        GetBits(8 - flush);
    }

    cFrameSize = GetBitPos() >> 3;
    return CODA_OK;
}

} // namespace core
} // namespace audio
} // namespace rw
