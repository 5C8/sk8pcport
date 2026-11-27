// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 decoder's per-macroblock path: the out-of-line boolean decoder, DC prediction, the decoding of one block
/// (tokens, DC prediction, contexts, inverse transform, reconstruction) and of one macroblock (interlace flag, mode
/// and vectors, the six blocks). Included by criticalpath.c (as ..\cmn\decodembs.inl: the binary's assert __FILE__).
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (local names are
/// Skate It's). nDecodeBool, VP6_PredictDC, VP6_DecodeBlock and VP6_DecodeMacroBlock are out of line in
/// criticalpath.obj (map `f`); the asserts sit on the lines the binary passes (930, 1129). The Huffman bit readers
/// (macros here), VP6_ExtractTokenN and ReadHuffTokensPredictA start on Skate It's lines of this file (219 .. 544):
/// the binary emits ReadHuffTokensPredictA (map `f i`) and VP6_ExtractTokenN (static) right after VP6_PredictDC, then
/// the MemClear helpers, before decodemode.inl's functions.

#ifndef VP6_DECODEMBS_INL
#define VP6_DECODEMBS_INL

#include <assert.h>
#include <ppcintrinsics.h>

#include "vp6/type_aliases.h"

#include "pbdll.h"
#include "boolhuff.inl"
#include "decodemode.h"
#include "decodemv.h"

union Vector4Int;

// Defined further down criticalpath.c's include chain (xenonidct.inl, recon.inl); VP6_DecodeBlock inlines them all.
extern const Vector4Int vZero_IDCT;
__forceinline void IDctSlow_Xenon(INT16 *__restrict InputData, float *__restrict QuantMatrix,
                                  INT16 *__restrict OutputData, int *__restrict ip);
__forceinline void IDct10_Xenon(INT16 *__restrict InputData, float *__restrict QuantMatrix,
                                INT16 *__restrict OutputData, int *__restrict ip);
__forceinline void IDct1_Xenon(INT16 *__restrict InputData, INT16 *QuantMatrix, INT16 *__restrict OutputData);
__forceinline void VP6_ReconstructBlock(PB_INSTANCE *pbi, BLOCK_POSITION bp);

/// Frame type of a key frame (PB_INSTANCE::FrameType): every macroblock is intra.
#define BASE_FRAME              0

/**
  \brief Decodes one bit: VP6_DecodeBool's out-of-line twin, for the callers that are not worth inlining it into
         (the interlace flag, the token decoder of decodembs.c, the frame header probabilities).
  \param br           The decoder.
  \param probability  Probability of a 0, out of 256.
  \return             The bit.
*/
// 0x83CD4278
int nDecodeBool(BOOL_CODER *br, int probability)
{
    unsigned int bit = 0;
    unsigned int split;
    unsigned int bigsplit;
    int count = br->count;
    unsigned int range = br->range;
    unsigned int value = br->value;

    split = 1 + (((range - 1) * probability) >> 8);
    bigsplit = split << 24;

    if (value >= bigsplit)
    {
        range = range - split;
        value = value - bigsplit;
        bit = 1;
    }
    else
    {
        range = split;
    }

    // Renormalize: shift the interval back up to at least 128, refilling value a byte at a time.
    while (range < 0x80)
    {
        range += range;
        value += value;

        if (!--count)
        {
            count = 8;
            value |= br->buffer[br->pos];
            br->pos++;
        }
    }

    br->count = count;
    br->value = value;
    br->range = range;
    return bit;
}

/**
  \brief Predicts a block's DC value from the neighbors (left, above) predicted from the same reference frame: their
         average, the one that is, or else the last DC value of that frame; adds the prediction to the decoded
         difference and records the result as the frame's last DC value.
  \param pbi     The decoder instance (the current macroblock's mode and coefficients).
  \param bp      Which block of the macroblock.
  \param LastDC  The plane's last DC value per reference frame.
  \param Above   The block's above context.
  \param Left    The block's left context.
*/
// 0x83CD4310
void VP6_PredictDC(PB_INSTANCE *pbi, BLOCK_POSITION bp, INT16 *LastDC, BLOCK_CONTEXT *Above, BLOCK_CONTEXT *Left)
{
    UINT8 Frame = (UINT8)VP6_Mode2Frame[pbi->mbi.Mode];
    UINT8 Count = 0;
    INT32 Avg = 0;

    if (Frame == Left->Frame)
    {
        Count = 1;
        Avg = Left->Dc;
    }

    if (Frame == Above->Frame)
    {
        Avg += Above->Dc;
        Count++;
    }

    if (Count == 0)
        Avg = LastDC[Frame];

    if (Count == 2)
        Avg = (Avg + ((Avg & 0x8000) != 0)) >> 1;   // halves the 16-bit sum, rounding toward zero

    pbi->mbi.Coeffs[bp][0] += Avg;
    LastDC[Frame] = pbi->mbi.Coeffs[bp][0];
}

// loMaskTbl_VP60 and VP6_CoeffToHuffBand, the tables of the readers below, are criticalpath.c's.

/// Bits of the AC and zero-run lookup tables (VP6_BuildHuffLookupTable) and of the DC unpack table.
#define HUFF_LUT_BITS           6
#define DC_UNPACK_LUT_BITS      8

/// Reloads the bit reader's remainder with the next 32 bits of the partition, most significant byte first.
#define BITREADER_LOAD(br) \
    (((((((br)->position[0] << 8) + (br)->position[1]) << 8) + (br)->position[2]) << 8) + (br)->position[3])

// The bit readers of the Huffman-coded partition (Skate It's bitread, bitreadonly, bitShift and bitread1, lines
// 219-311 of its copy) are macros here: every other inline function of criticalpath.obj has an out-of-line copy in the
// binary, these have none.

/// Reads Bits bits (0 .. 32) of the Huffman-coded partition into Value, most significant first.
#define BITREAD(br, Bits, Value)                                                \
    {                                                                           \
        int BitsLeft = (Bits);                                                  \
        UINT32 z = 0;                                                           \
                                                                                \
        (br)->remainder &= loMaskTbl_VP60[(br)->bitsinremainder];               \
        BitsLeft -= (br)->bitsinremainder;                                      \
        if (BitsLeft > 0)                                                       \
        {                                                                       \
            z = (br)->remainder << BitsLeft;                                    \
            (br)->remainder = BITREADER_LOAD(br);                               \
            (br)->position += 4;                                                \
            BitsLeft -= 32;                                                     \
        }                                                                       \
        (br)->bitsinremainder = -BitsLeft;                                      \
        (Value) = z | ((br)->remainder >> (br)->bitsinremainder);               \
    }

/// Peeks at the next Bits bits (up to 8) of the Huffman-coded partition without consuming them; with too few bits
/// left in the remainder the next (still unread) byte is appended.
#define BITREADONLY(br, Bits, Value)                                            \
    {                                                                           \
        UINT32 Peek = (br)->remainder & ((1 << (br)->bitsinremainder) - 1);        \
                                                                                \
        if ((unsigned long)(br)->bitsinremainder >= (unsigned long)(Bits))      \
        {                                                                       \
            (Value) = Peek >> ((br)->bitsinremainder - (Bits));                    \
        }                                                                       \
        else                                                                    \
        {                                                                       \
            Peek = (Peek << 8) | *(br)->position;                                     \
            (Value) = Peek >> ((br)->bitsinremainder + 8 - (Bits));                \
        }                                                                       \
    }

/// Consumes Bits bits of the Huffman-coded partition (after BITREADONLY).
#define BITSHIFT(br, Bits)                                                      \
    {                                                                           \
        (br)->bitsinremainder -= (Bits);                                        \
        if ((br)->bitsinremainder < 0)                                          \
        {                                                                       \
            (br)->remainder = BITREADER_LOAD(br);                               \
            (br)->bitsinremainder += 32;                                        \
            (br)->position += 4;                                                \
        }                                                                       \
    }

/// Reads one bit of the Huffman-coded partition into Value.
#define BITREAD1(br, Value)                                                     \
    {                                                                           \
        if ((br)->bitsinremainder)                                              \
        {                                                                       \
            (br)->bitsinremainder--;                                            \
            (Value) = ((br)->remainder >> (br)->bitsinremainder) & 1;           \
        }                                                                       \
        else                                                                    \
        {                                                                       \
            (br)->remainder = BITREADER_LOAD(br);                               \
            (br)->bitsinremainder = 31;                                         \
            (br)->position += 4;                                                \
            (Value) = (br)->remainder >> 31;                                    \
        }                                                                       \
    }


















































































































































































































































/**
  \brief Decodes one token of the Huffman-coded partition: the lookup table gives the token of a code of up to 6
         bits, or the tree node to continue from bit by bit.
  \param br   The bit reader.
  \param hn   The tree.
  \param hlt  The tree's lookup table (VP6_BuildHuffLookupTable).
  \return     The token.
*/
// 0x83CD43C8 (Skate It name)
static __forceinline UINT32 VP6_ExtractTokenN(_BITREADER *br, _huffnode *hn, UINT16 *hlt)
{
    _tokenorptr torp;
    UINT16 *htptr;
    UINT32 x;

    // An entry is the code length << 12 | token or node << 1 | 1 for a token.
    htptr = hlt;
    BITREADONLY(br, HUFF_LUT_BITS, x);
    htptr += x;
    BITSHIFT(br, *htptr >> 12);
    if (*htptr & 1)
        return (*htptr >> 1) & 0x1F;

    torp.value = (*htptr >> 1) & 0x1F;
    do
    {
        BITREAD1(br, x);
        if (x)
            torp = hn[torp.value].rightunion.right;
        else
            torp = hn[torp.value].leftunion.left;
    } while (!torp.selector);
    return torp.value;
}














































/**
  \brief Decodes the tokens of one block from the Huffman-coded partition into its coefficients (in scan order, so
         through PB_INSTANCE::MergedScanOrder): the DC token (8 bits at a time through the DC unpack table where it
         fits), then the AC tokens with the trees of the preceding token's class and the position's band, zero runs
         with the zero-run trees. A zero DC token or an end of block at the first AC position starts a run of blocks
         of the plane that have the same (CurrentDcRunLen, CurrentAc1RunLen); those are skipped without reading.
  \param pbi        The decoder instance.
  \param CoeffData  The block's coefficients (cleared).
  \param Plane      0 for luma, 1 for chroma.
  \return           The block's end-of-block position (PB_INSTANCE::EobOffsetTable of the last coded position).
*/
// 0x83CD4550
__forceinline UINT8 ReadHuffTokensPredictA(PB_INSTANCE *pbi, INT16 *__restrict CoeffData, UINT32 Plane)
{
    _BITREADER *br = &pbi->br3;
    UINT32 SignBit;
    UINT32 Prec;
    INT32 EncodedCoeffs = 1;
    INT32 token;
    INT32 value;
    UINT32 val;
    UINT32 Band;
    UINT32 ZrlBand;
    UINT32 ZrlToken;

    // DC.
    if (pbi->CurrentDcRunLen[Plane] > 0)
    {
        // Inside a run of blocks whose DC token is zero.
        pbi->CurrentDcRunLen[Plane]--;
        Prec = 0;
    }
    else
    {
        _DcUnpackLut *dcLut;

        BITREADONLY(br, DC_UNPACK_LUT_BITS, val);
        dcLut = &pbi->DcUnpackLUT[Plane][val];

        if (dcLut->NumBitsToConsume)
        {
            // Token, extra bits, sign or run all within the next 8 bits.
            BITSHIFT(br, dcLut->NumBitsToConsume);
            if (dcLut->DctEobToken)
                return pbi->EobOffsetTable[0];

            pbi->CurrentDcRunLen[Plane] = dcLut->CurrentDcRunLen;
            Prec = dcLut->Prec;
            CoeffData[0] = dcLut->Coeff;
        }
        else
        {
            token = VP6_ExtractTokenN(br, pbi->DcHuffTree[Plane], pbi->DcHuffLUT[Plane]);
            value = VP6_HuffTokenMinVal[token];

            if (token == DCT_EOB_TOKEN)
                return pbi->EobOffsetTable[0];

            if (token == ZERO_TOKEN)
            {
                // The run of zero DC tokens this one starts (VP6_BuildDCUnpackLookupTable has the code).
                BITREAD(br, 2, val);
                val += 1;
                if (val == 3)
                {
                    BITREAD(br, 2, val);
                    val += 3;
                }
                else if (val == 4)
                {
                    BITREAD1(br, val);
                    if (val)
                    {
                        BITREAD(br, 6, val);
                        val += 11;
                    }
                    else
                    {
                        BITREAD(br, 2, val);
                        val += 7;
                    }
                }
                pbi->CurrentDcRunLen[Plane] = val - 1;
                Prec = 0;
            }
            else
            {
                if (token > FOUR_TOKEN)
                {
                    if (token <= DCT_VAL_CATEGORY5)
                    {
                        BITREAD(br, token - 4, val);
                        value += val;
                    }
                    else
                    {
                        BITREAD(br, 11, val);
                        value += val;
                    }
                }

                BITREAD1(br, SignBit);
                CoeffData[0] = (INT16)((value ^ -(INT32)SignBit) + SignBit);
                Prec = (value > 1) ? 2 : 1;
            }
        }
    }

    // AC.
    if (pbi->CurrentAc1RunLen[Plane] > 0)
    {
        // Inside a run of blocks that end after the DC coefficient.
        pbi->CurrentAc1RunLen[Plane]--;
        return pbi->EobOffsetTable[EncodedCoeffs - 1];
    }

    do
    {
        Band = VP6_CoeffToHuffBand[EncodedCoeffs];
        token = VP6_ExtractTokenN(br, pbi->AcHuffTree[Prec][Plane][Band], pbi->AcHuffLUT[Prec][Plane][Band]);
        value = VP6_HuffTokenMinVal[token];

        if (token == ZERO_TOKEN)
        {
            // A run of zero coefficients: 1 to 8, or 9 to 72 with 6 more bits.
            ZrlBand = (EncodedCoeffs >= 6);
            ZrlToken = VP6_ExtractTokenN(br, pbi->ZeroHuffTree[ZrlBand], pbi->ZeroHuffLUT[ZrlBand]);
            if (ZrlToken < 8)
                EncodedCoeffs += ZrlToken;
            else
            {
                BITREAD(br, 6, val);
                EncodedCoeffs += val + 8;
            }
            Prec = 0;
            EncodedCoeffs++;
        }
        else if (token == DCT_EOB_TOKEN)
        {
            if (EncodedCoeffs == 1)
            {
                // An end of block at the first AC position starts a run of such blocks.
                BITREAD(br, 2, val);
                val += 1;
                if (val == 3)
                {
                    BITREAD(br, 2, val);
                    val += 3;
                }
                else if (val == 4)
                {
                    BITREAD1(br, val);
                    if (val)
                    {
                        BITREAD(br, 6, val);
                        val += 11;
                    }
                    else
                    {
                        BITREAD(br, 2, val);
                        val += 7;
                    }
                }
                pbi->CurrentAc1RunLen[Plane] = val - 1;
            }
            break;
        }
        else
        {
            if (token > FOUR_TOKEN)
            {
                if (token <= DCT_VAL_CATEGORY5)
                {
                    BITREAD(br, token - 4, val);
                    value += val;
                }
                else
                {
                    BITREAD(br, 11, val);
                    value += val;
                }
            }

            BITREAD1(br, SignBit);
            CoeffData[pbi->MergedScanOrder[EncodedCoeffs]] = (INT16)((value ^ -(INT32)SignBit) + SignBit);
            Prec = (value > 1) ? 2 : 1;
            EncodedCoeffs++;
        }
    } while (EncodedCoeffs < BLOCK_SIZE);

    return pbi->EobOffsetTable[EncodedCoeffs - 1];
}

/**
  \brief Clears 8 bytes (8-byte aligned).
  \param p  The bytes.
*/
// 0x83CD5458
__forceinline void MemClear8(void *p)
{
    *(UINT64 *)p = 0;
}

/**
  \brief Clears 16 bytes (8-byte aligned).
  \param p  The bytes.
*/
// 0x83CD5468
__forceinline void MemClear16(void *p)
{
    ((UINT64 *)p)[0] = 0;
    ((UINT64 *)p)[1] = 0;
}

/**
  \brief Clears a 128-byte cache block (128-byte aligned) with dcbz128.
  \param p  The block.
*/
// 0x83CD5478 (out of line: map `f`; still inlined by the compiler at /Ox)
void MemClear128(void *p)
{
    __dcbz128(0, p);
}
















































































































































/**
  \brief Decodes one block: its tokens (Huffman or boolean coded), the DC prediction and the neighbor contexts, the
         inverse transform of the dequantized coefficients into PB_INSTANCE::ReconDataBuffer (the cheaper transforms
         when only the first coefficients can be nonzero), clearing the coefficients for the next block, then the
         reconstruction from the prediction.
  \param pbi    The decoder instance (the current macroblock).
  \param MBrow  Macroblock row (unused).
  \param MBcol  Macroblock column (unused).
  \param bp     Which block of the macroblock.
*/
// 0x83CDB1C8
void VP6_DecodeBlock(PB_INSTANCE *pbi, UINT32 MBrow, UINT32 MBcol, BLOCK_POSITION bp)
{
    int EOBPos;
    _MACROBLOCK_INFO *mbi = &pbi->mbi;

    // The token models take the plane as 0 (luma) or 1 (chroma).
    if (pbi->UseHuffman)
        EOBPos = ReadHuffTokensPredictA(pbi, mbi->Coeffs[bp], (mbi->Plane != 0));
    else
        EOBPos = VP6_ReadTokensPredictA(pbi, mbi->Coeffs[bp], (mbi->Plane != 0), mbi->Above, mbi->Left);

    VP6_PredictDC(pbi, bp, mbi->LastDc, mbi->Above, mbi->Left);

    // Both neighbor contexts take this block's mode, DC value and reference frame.
    mbi->Left->Mode = mbi->BlockMode[bp];
    mbi->Above->Mode = mbi->Left->Mode;
    mbi->Left->Dc = mbi->Coeffs[bp][0];
    mbi->Above->Dc = mbi->Left->Dc;
    mbi->Left->Frame = (UINT16)VP6_Mode2Frame[mbi->Mode];
    mbi->Above->Frame = mbi->Left->Frame;

    assert(((long)mbi->Coeffs[bp] & (128-1)) == 0);

    // EOBPos is one past the last coded coefficient (in scan order): a DC-only block, the first ten positions, or the
    // full transform. Each clears what it used of the coefficients for the next block.
    if (EOBPos <= 1)
    {
        IDct1_Xenon(mbi->Coeffs[bp], pbi->quantizer->dequant_coeffs[VP6_QTableSelect[bp]], pbi->ReconDataBuffer);
        mbi->Coeffs[bp][0] = 0;
    }
    else if (EOBPos <= 10)
    {
        __dcbt(0, &vZero_IDCT);
        IDct10_Xenon(mbi->Coeffs[bp], pbi->quantizer->dequant_coeffs_fp[VP6_QTableSelect[bp]],
                     pbi->ReconDataBuffer, pbi->tempAlignedBuffer);

        // Rows 0 to 3 hold the first ten positions of every scan order; row 4 only position 32.
        MemClear16(&mbi->Coeffs[bp][0]);
        MemClear8(&mbi->Coeffs[bp][8]);
        MemClear8(&mbi->Coeffs[bp][16]);
        MemClear8(&mbi->Coeffs[bp][24]);
        mbi->Coeffs[bp][32] = 0;
    }
    else
    {
        IDctSlow_Xenon(mbi->Coeffs[bp], pbi->quantizer->dequant_coeffs_fp[VP6_QTableSelect[bp]],
                       pbi->ReconDataBuffer, pbi->tempAlignedBuffer);
        MemClear128(mbi->Coeffs[bp]);
    }

    VP6_ReconstructBlock(pbi, bp);
}



























































































































/**
  \brief Decodes one macroblock: its interlace flag, its mode and motion vectors (intra in a key frame), then its
         four luma and two chroma blocks, setting up for each the contexts, reconstruction position and vector
         precision.
  \param pbi    The decoder instance.
  \param MBrow  Macroblock row.
  \param MBcol  Macroblock column.
*/
// 0x83CDE048
void VP6_DecodeMacroBlock(PB_INSTANCE *pbi, UINT32 MBrow, UINT32 MBcol)
{
    UINT32 MBPointer;
    UINT32 NextBlock;
    UINT8 prob;

    if (pbi->Configuration.Interlaced)
    {
        // Past the first columns the probability leans towards the last macroblock's choice.
        prob = (UINT8)pbi->probInterlaced;
        if (MBcol > 3)
        {
            if (pbi->mbi.Interlaced)
                prob = prob - (prob >> 1);
            else
                prob = prob + ((256 - prob) >> 1);
        }
        pbi->mbi.Interlaced = nDecodeBool(&pbi->br, prob);
    }
    else
        pbi->mbi.Interlaced = 0;

    if (pbi->FrameType == BASE_FRAME)
        pbi->mbi.Mode = CODE_INTRA;
    else
        VP6_decodeModeAndMotionVector(pbi, MBrow, MBcol);

    // An interlaced macroblock's blocks take every other row: the reconstruction steps two frame rows per block row
    // and the bottom blocks start one row down instead of eight (not supported by this build).
    if (pbi->mbi.Interlaced == 0)
    {
        pbi->mbi.CurrentReconStride = pbi->Configuration.YStride;
        NextBlock = 8;
    }
    else
    {
        assert(pbi->mbi.Interlaced == 0);
        pbi->mbi.CurrentReconStride = pbi->Configuration.YStride * 2;
        NextBlock = 1;
    }

    // Luma: 16x16 pixels, vectors in quarter pixels.
    pbi->mbi.FrameReconStride = pbi->Configuration.YStride;
    pbi->mbi.Plane = 0;
    pbi->mbi.SourceY = MBrow * 16;
    pbi->mbi.LastDc = pbi->fc.LastDcY;
    MBPointer = pbi->mbi.SourceY * pbi->Configuration.YStride + pbi->ReconYDataOffset + MBcol * 16;
    pbi->mbi.SourceX = MBcol * 16;
    pbi->mbi.Recon = MBPointer;
    pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2];
    pbi->mbi.Left = &pbi->fc.LeftY[0];
    pbi->mbi.MvShift = 2;
    pbi->mbi.MvModMask = 3;
    VP6_DecodeBlock(pbi, MBrow, MBcol, TOP_LEFT_Y_BLOCK);

    pbi->mbi.Left = &pbi->fc.LeftY[0];
    pbi->mbi.Recon += 8;
    pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 1];
    pbi->mbi.SourceX += 8;
    VP6_DecodeBlock(pbi, MBrow, MBcol, TOP_RIGHT_Y_BLOCK);

    pbi->mbi.Left = &pbi->fc.LeftY[1];
    pbi->mbi.Recon = MBPointer + NextBlock * pbi->Configuration.YStride;
    pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2];
    pbi->mbi.SourceX -= 8;
    pbi->mbi.SourceY += NextBlock;
    VP6_DecodeBlock(pbi, MBrow, MBcol, BOTTOM_LEFT_Y_BLOCK);

    pbi->mbi.Left = &pbi->fc.LeftY[1];
    pbi->mbi.Recon += 8;
    pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 1];
    pbi->mbi.SourceX += 8;
    VP6_DecodeBlock(pbi, MBrow, MBcol, BOTTOM_RIGHT_Y_BLOCK);

    // Chroma: 8x8 pixels, vectors in eighth pixels.
    pbi->mbi.SourceY = MBrow * 8;
    pbi->mbi.MvShift = 3;
    pbi->mbi.MvModMask = 7;
    pbi->mbi.Plane = 1;
    pbi->mbi.Left = &pbi->fc.LeftU;
    pbi->mbi.Above = &pbi->fc.AboveU[MBcol];
    pbi->mbi.LastDc = pbi->fc.LastDcU;
    pbi->mbi.SourceX = MBcol * 8;
    pbi->mbi.FrameReconStride = pbi->Configuration.UVStride;
    pbi->mbi.CurrentReconStride = pbi->Configuration.UVStride;
    pbi->mbi.Recon = pbi->mbi.SourceY * pbi->Configuration.UVStride + pbi->ReconUDataOffset + pbi->mbi.SourceX;
    VP6_DecodeBlock(pbi, MBrow, MBcol, U_BLOCK);

    pbi->mbi.Left = &pbi->fc.LeftV;
    pbi->mbi.LastDc = pbi->fc.LastDcV;
    pbi->mbi.Plane = 2;
    pbi->mbi.Above = &pbi->fc.AboveV[MBcol];
    pbi->mbi.Recon = pbi->mbi.SourceY * pbi->Configuration.UVStride + pbi->ReconVDataOffset + pbi->mbi.SourceX;
    VP6_DecodeBlock(pbi, MBrow, MBcol, V_BLOCK);
}

#endif // VP6_DECODEMBS_INL
