// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 quantizer: the quantizer tables per quantizer index (AC and DC, luma and chroma: quantizer values, zero
/// bins, rounding), the dequantization tables of the decoder (integer and float, in token order) and the
/// quantization tables and quantizer of the encoder, and the creation and deletion of a QUANTIZER.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (the binary's __FILE__
/// names it quantize.c; it was compiled as C++). Names of the static tables, the static functions and the
/// parameters are Skate 2's (vp6 2.02.01, which has the same functions on lines that agree with the binary's asserts);
/// local names are Skate It's. The asserts sit on the lines the binary passes (730, 734, 739 and 740).

#include "vp6/type_aliases.h"

#include <assert.h>
#include <string.h>
#include <vectorintrinsics.h>     // __vupkhsh, __vupklsh, __vcfsx

#include "codec_common.h"
#include "duck_mem.h"
#include "quantize.h"

/// Number of coefficients the vector quantizer handles at once (QUANTIZER round, mult and zbin).
#define VECTOR_QUANT_WIDTH  8

/// AC quantizer value of each quantizer index (the frame header sends a 6-bit index), luma.
const unsigned int VP6_QThreshTable[64] =
{
     94,  92,  90,  88,  86,  82,  78,  74,  70,  66,  62,  58,  54,  53,  52,  51,
     50,  49,  48,  47,  46,  45,  44,  43,  42,  40,  39,  37,  36,  35,  34,  33,
     32,  31,  30,  29,  28,  27,  26,  25,  24,  23,  22,  21,  20,  19,  18,  17,
     16,  15,  14,  13,  12,  11,  10,   9,   8,   7,   6,   5,   4,   3,   2,   1
};

/// AC quantizer value of each quantizer index, chroma.
static const unsigned int VP6_UvQThreshTable[64] =
{
     94,  92,  90,  88,  86,  82,  78,  74,  70,  66,  62,  58,  54,  53,  52,  51,
     50,  49,  48,  47,  46,  45,  44,  43,  42,  40,  39,  37,  36,  35,  34,  33,
     32,  31,  30,  29,  28,  27,  26,  25,  24,  23,  22,  21,  20,  19,  18,  17,
     16,  15,  14,  13,  12,  11,  10,   9,   8,   7,   6,   5,   4,   3,   2,   1
};

/// AC zero bin of each quantizer index, luma: coefficients below it quantize to zero.
static const unsigned int VP6_ZBinTable[64] =
{
    330, 314, 298, 284, 264, 246, 228, 213, 201, 190, 178, 167, 156, 153, 149, 146,
    144, 141, 138, 135, 132, 130, 127, 124, 121, 115, 110, 104,  99,  96,  94,  90,
     85,  82,  79,  76,  74,  71,  69,  66,  63,  61,  58,  55,  53,  50,  47,  45,
     43,  40,  38,  36,  33,  31,  28,  24,  21,  18,  16,  13,  10,   7,   4,   2
};

/// AC zero bin of each quantizer index, chroma.
static const unsigned int VP6_UvZBinTable[64] =
{
    330, 314, 298, 284, 264, 246, 228, 213, 201, 190, 178, 167, 156, 153, 149, 146,
    144, 141, 138, 135, 132, 130, 127, 124, 121, 115, 110, 104,  99,  96,  94,  90,
     85,  82,  79,  76,  74,  71,  69,  66,  63,  61,  58,  55,  53,  50,  47,  45,
     43,  40,  38,  36,  33,  31,  28,  24,  21,  18,  16,  13,  10,   7,   4,   2
};

/// AC rounding of each quantizer index, luma: added to a coefficient's magnitude before quantizing.
static const unsigned int VP6_RTable[64] =
{
     48,  56,  64,  70,  78,  82,  86,  88,  91,  92,  94,  94,  99, 103, 102, 100,
     99,  97,  95,  93,  91,  89,  87,  85,  83,  79,  77,  73,  71,  69,  67,  65,
     64,  62,  60,  58,  56,  54,  52,  50,  48,  46,  44,  42,  40,  38,  36,  34,
     32,  30,  28,  26,  24,  22,  20,  18,  16,  14,  12,  10,   8,   6,   4,   2
};

/// AC rounding of each quantizer index, chroma.
static const unsigned int VP6_UvRTable[64] =
{
     48,  56,  64,  70,  78,  82,  86,  88,  91,  92,  94,  94,  99, 103, 102, 100,
     99,  97,  95,  93,  91,  89,  87,  85,  83,  79,  77,  73,  71,  69,  67,  65,
     64,  62,  60,  58,  56,  54,  52,  50,  48,  46,  44,  42,  40,  38,  36,  34,
     32,  30,  28,  26,  24,  22,  20,  18,  16,  14,  12,  10,   8,   6,   4,   2
};

/// DC quantizer value of each quantizer index, luma.
const short VP6_DcQuant[64] =
{
     47,  47,  47,  47,  45,  43,  43,  43,  43,  43,  42,  41,  41,  40,  40,  40,
     40,  35,  35,  35,  35,  33,  33,  33,  33,  32,  32,  32,  27,  27,  26,  26,
     25,  25,  24,  24,  23,  23,  19,  19,  19,  19,  18,  18,  17,  16,  16,  16,
     16,  16,  15,  11,  11,  11,  10,  10,   9,   8,   7,   5,   3,   3,   2,   2
};

/// DC quantizer value of each quantizer index, chroma.
static const short VP6_UvDcQuant[64] =
{
     47,  47,  47,  47,  45,  43,  43,  43,  43,  43,  42,  41,  41,  40,  40,  40,
     40,  35,  35,  35,  35,  33,  33,  33,  33,  32,  32,  32,  27,  27,  26,  26,
     25,  25,  24,  24,  23,  23,  19,  19,  19,  19,  18,  18,  17,  16,  16,  16,
     16,  16,  15,  11,  11,  11,  10,  10,   9,   8,   7,   5,   3,   3,   2,   2
};

/// DC zero bin of each quantizer index, luma.
static const unsigned int VP6_DcZBinTable[64] =
{
    170, 162, 152, 150, 140, 130, 125, 121, 121, 118, 113, 111, 110, 108, 108, 106,
    105,  96,  93,  87,  86,  83,  83,  83,  83,  78,  78,  78,  66,  66,  63,  63,
     61,  61,  58,  58,  56,  56,  46,  46,  46,  46,  43,  43,  41,  38,  38,  38,
     38,  38,  35,  24,  24,  24,  23,  23,  20,  19,  16,  13,   6,   6,   4,   4
};

/// DC zero bin of each quantizer index, chroma.
static const unsigned int VP6_UvDcZBinTable[64] =
{
    170, 162, 152, 150, 140, 130, 125, 121, 121, 118, 113, 111, 110, 108, 108, 106,
    105,  96,  93,  87,  86,  83,  83,  83,  83,  78,  78,  78,  66,  66,  63,  63,
     61,  61,  58,  58,  56,  56,  46,  46,  46,  46,  43,  43,  41,  38,  38,  38,
     38,  38,  35,  24,  24,  24,  23,  23,  20,  19,  16,  13,   6,   6,   4,   4
};

/// DC rounding of each quantizer index, luma.
static const unsigned int VP6_DcRTable[64] =
{
     20,  28,  38,  40,  44,  46,  50,  50,  51,  57,  59,  61,  62,  64,  66,  67,
     67,  62,  63,  64,  64,  62,  62,  62,  62,  62,  62,  62,  54,  54,  52,  52,
     50,  50,  48,  48,  46,  46,  38,  38,  38,  38,  36,  36,  34,  32,  32,  32,
     32,  32,  30,  22,  22,  22,  20,  20,  18,  16,  14,  10,   6,   6,   4,   4
};

/// DC rounding of each quantizer index, chroma.
static const unsigned int VP6_UvDcRTable[64] =
{
     20,  30,  38,  40,  44,  46,  50,  50,  51,  57,  59,  61,  62,  64,  66,  67,
     67,  62,  63,  64,  64,  62,  62,  62,  62,  62,  62,  62,  54,  54,  52,  52,
     50,  50,  48,  48,  46,  46,  38,  38,  38,  38,  36,  36,  34,  32,  32,  32,
     32,  32,  30,  22,  22,  22,  20,  20,  18,  16,  14,  10,   6,   6,   4,   4
};

/// Widening of the AC zero bin after a run of zero coefficients of each length, in percent of four times the
/// AC quantizer value.
static const int VP6_ZlrZbinCorrection[64] =
{
     -8,   0,   5,  10,  10,  10,  10,  10,  15,  15,  15,  15,  20,  20,  20,  20,
     20,  20,  20,  20,  20,  20,  20,  20,  20,  20,  20,  20,  20,  20,  20,  20,
     20,  20,  20,  20,  20,  20,  20,  20,  25,  25,  25,  25,  25,  25,  25,  25,
     25,  25,  25,  25,  25,  25,  25,  25,  30,  30,  30,  30,  30,  30,  30,  30
};

/// Block position (natural order) of each coefficient in token (zig-zag) order.
static const unsigned int dequant_index2[64] =
{
      0,   1,   8,  16,   9,   2,   3,  10,  17,  24,  32,  25,  18,  11,   4,   5,
     12,  19,  26,  33,  40,  48,  41,  34,  27,  20,  13,   6,   7,  14,  21,  28,
     35,  42,  49,  56,  57,  50,  43,  36,  29,  22,  15,  23,  30,  37,  44,  51,
     58,  59,  52,  45,  38,  31,  39,  46,  53,  60,  61,  54,  47,  55,  62,  63
};

/// Which quantizer tables (0: luma, 1: chroma) each block of a macroblock uses: four Y blocks, then U and V.
const unsigned char VP6_QTableSelect[6] = { 0, 0, 0, 0, 1, 1 };

/// The quantizer of the encoder (VP6_quantize_c; set by CMachineSpecificConfig).
void (*VP6_quantize)(QUANTIZER *qi, short *DCT_block, short *quantized_list, UINT8 bp);

/// Builds QUANTIZER::quant_index (VP6_BuildQuantIndex_Generic; set by VP6_DMachineSpecificConfig).
void (*VP6_BuildQuantIndex)(QUANTIZER *qi);

/*
    Coefficient orders.

    The tokens of a block code its coefficients in zig-zag order; dequant_index2[i] is the position in the 8x8
    block (natural order) of the i-th coefficient coded, and quant_index (VP6_BuildQuantIndex_Generic) the inverse:
    the token index of each block position. The dequantization factors (dequant_coeffs) are kept in token order,
    so the decoder multiplies each token's value by dequant_coeffs[i] before placing it at dequant_index2[i]. The
    encoder's tables (QuantCoeffs, QuantRound, ZeroBinSize) are in natural order and its quantized list in token
    order.

    Each table index 0 is the DC coefficient; all AC coefficients of a plane use the same values.
*/












































































































































/**
  \brief Builds the token index of each block position (quant_index) as the inverse of dequant_index2.
  \param qi  The quantizer.
*/
// 0x83CCF7B8
void VP6_BuildQuantIndex_Generic(QUANTIZER *qi)
{
    int i;

    for (i = 0; i < BLOCK_SIZE; i++)
        qi->quant_index[dequant_index2[i]] = (UINT8)i;
}




















/**
  \brief Builds the dequantization factors of the frame's quantizer index, in token order: four times the
         quantizer value of the AC and DC tables, luma then chroma, and their float copies for the vector code.
  \param qi  The quantizer.
*/
// 0x83CCF7F0
void VP6_init_dequantizer(QUANTIZER *qi)
{
    int i;

    for (i = 1; i < BLOCK_SIZE; i++)
        qi->dequant_coeffs[0][qi->quant_index[i]] = (short)(VP6_QThreshTable[qi->FrameQIndex] << 2);
    qi->dequant_coeffs[0][0] = (short)(VP6_DcQuant[qi->FrameQIndex] << 2);

    for (i = 1; i < BLOCK_SIZE; i++)
        qi->dequant_coeffs[1][qi->quant_index[i]] = (short)(VP6_UvQThreshTable[qi->FrameQIndex] << 2);
    qi->dequant_coeffs[1][0] = (short)(VP6_UvDcQuant[qi->FrameQIndex] << 2);

    // Float copies, eight factors at a time: each vector of eight shorts unpacks to two vectors of four floats.
    for (i = 0; i < BLOCK_SIZE / 8; i++)
    {
        __vector4 coeffs;

#if defined(EA_PLATFORM_XENON)
        coeffs = ((__vector4 *)qi->dequant_coeffs[0])[i];
#else
        // PC: the shorts' vector image has its halves swapped per word (port/compat/README.md).
        coeffs = sk8_vmx_halves(((__vector4 *)qi->dequant_coeffs[0])[i]);
#endif
        ((__vector4 *)qi->dequant_coeffs_fp[0])[2 * i] = __vcfsx(__vupkhsh(coeffs), 0);
        ((__vector4 *)qi->dequant_coeffs_fp[0])[2 * i + 1] = __vcfsx(__vupklsh(coeffs), 0);

#if defined(EA_PLATFORM_XENON)
        coeffs = ((__vector4 *)qi->dequant_coeffs[1])[i];
#else
        coeffs = sk8_vmx_halves(((__vector4 *)qi->dequant_coeffs[1])[i]);
#endif
        ((__vector4 *)qi->dequant_coeffs_fp[1])[2 * i] = __vcfsx(__vupkhsh(coeffs), 0);
        ((__vector4 *)qi->dequant_coeffs_fp[1])[2 * i + 1] = __vcfsx(__vupklsh(coeffs), 0);
    }
}
































/**
  \brief Rebuilds the decoder's dequantization tables when the frame's quantizer differs from the last one built.
  \param qi  The quantizer.
*/
// 0x83CCF9B8
void VP6_UpdateQ(QUANTIZER *qi)
{
    if (VP6_QThreshTable[qi->FrameQIndex] == qi->LastQuantizerValue)
        return;

    qi->LastQuantizerValue = qi->ThisFrameQuantizerValue;
    VP6_BuildQuantIndex(qi);
    VP6_init_dequantizer(qi);
}




























/**
  \brief Builds the encoder's quantization tables of the frame's quantizer index: per plane and coefficient the
         reciprocal of the dequantization factor (16.16 fixed point, rounded), the rounding and the zero bin; the
         vector quantizer's copies of the luma AC values; and the zero bin corrections per zero run.
  \param qi  The quantizer.
*/
// 0x83CCFA20
void VP6_init_quantizer(QUANTIZER *qi)
{
    UINT32 i;
    int j;

    // Luma.
    qi->QuantCoeffs[0][0] = (int)((1.0 / (double)(VP6_DcQuant[qi->FrameQIndex] << 2)) * 65536.0 + 0.5);
    qi->QuantRound[0][0] = VP6_DcRTable[qi->FrameQIndex];
    qi->ZeroBinSize[0][0] = VP6_DcZBinTable[qi->FrameQIndex];
    for (i = 1; i < BLOCK_SIZE; i++)
    {
        qi->QuantCoeffs[0][i] = (int)((1.0 / (double)(VP6_QThreshTable[qi->FrameQIndex] << 2)) * 65536.0 + 0.5);
        qi->QuantRound[0][i] = VP6_RTable[qi->FrameQIndex];
        qi->ZeroBinSize[0][i] = VP6_ZBinTable[qi->FrameQIndex];
    }

    // Chroma.
    qi->QuantCoeffs[1][0] = (int)((1.0 / (double)(VP6_UvDcQuant[qi->FrameQIndex] << 2)) * 65536.0 + 0.5);
    qi->QuantRound[1][0] = VP6_UvDcRTable[qi->FrameQIndex];
    qi->ZeroBinSize[1][0] = VP6_UvDcZBinTable[qi->FrameQIndex];
    for (i = 1; i < BLOCK_SIZE; i++)
    {
        qi->QuantCoeffs[1][i] = (int)((1.0 / (double)(VP6_UvQThreshTable[qi->FrameQIndex] << 2)) * 65536.0 + 0.5);
        qi->QuantRound[1][i] = VP6_UvRTable[qi->FrameQIndex];
        qi->ZeroBinSize[1][i] = VP6_UvZBinTable[qi->FrameQIndex];
    }

    // The vector quantizer works on luma AC coefficients only.
    for (i = 0; i < VECTOR_QUANT_WIDTH; i++)
    {
        qi->round[i] = (short)qi->QuantRound[0][1];
        qi->mult[i] = (short)qi->QuantCoeffs[0][1];
        qi->zbin[i] = (short)(qi->ZeroBinSize[0][1] - 1);
    }

    // The zero bin grows with the number of zero coefficients before the one quantized (percent of 4 * quantizer).
    for (j = 0; j < BLOCK_SIZE; j++)
    {
        qi->ZlrZbinCorrections[0][j] = VP6_ZlrZbinCorrection[j] * (int)VP6_QThreshTable[qi->FrameQIndex] * 4 / 100;
        qi->ZlrZbinCorrections[1][j] = VP6_ZlrZbinCorrection[j] * (int)VP6_UvQThreshTable[qi->FrameQIndex] * 4 / 100;
    }
}

























































/**
  \brief Rebuilds the encoder's quantization tables and the dequantization tables when the frame's quantizer
         differs from the last one built.
  \param qi  The quantizer.
*/
// 0x83CD0450
void VP6_UpdateQC(QUANTIZER *qi)
{
    if (VP6_QThreshTable[qi->FrameQIndex] == qi->LastQuantizerValue)
        return;

    qi->LastQuantizerValue = qi->ThisFrameQuantizerValue;
    VP6_BuildQuantIndex_Generic(qi);
    VP6_init_quantizer(qi);
    VP6_init_dequantizer(qi);
}




















/**
  \brief Quantizes a block of DCT coefficients into token order. A coefficient inside the zero bin (widened by
         the zero bin correction of the current zero run) becomes zero; any other is rounded away from zero and
         multiplied by the reciprocal of its dequantization factor.
  \param qi              The quantizer.
  \param DCT_block       The 64 coefficients, in natural order.
  \param quantized_list  Receives the 64 quantized coefficients, in token order.
  \param bp              The block's position in the macroblock (0 .. 3: Y, 4: U, 5: V).
*/
// 0x83CD04D0
void VP6_quantize_c(QUANTIZER *qi, short *DCT_block, short *quantized_list, UINT8 bp)
{
    UINT32 i;
    int val;
    int zbin;
    int pos;
    UINT8 zeroRun = 0;
    int *QuantRoundPtr = qi->QuantRound[VP6_QTableSelect[bp]];
    int *QuantCoeffsPtr = qi->QuantCoeffs[VP6_QTableSelect[bp]];
    int *ZBinPtr = qi->ZeroBinSize[VP6_QTableSelect[bp]];
    int *ZlrZbinCorrectionsPtr = qi->ZlrZbinCorrections[VP6_QTableSelect[bp]];

    memset((void *)quantized_list, 0, BLOCK_SIZE * sizeof(short));

    // The DC coefficient has no zero bin correction.
    val = DCT_block[0];
    if (val >= ZBinPtr[0])
        quantized_list[0] = (short)(((val + QuantRoundPtr[0]) * QuantCoeffsPtr[0]) >> 16);
    else if (val <= -ZBinPtr[0])
        quantized_list[0] = (short)(((val - QuantRoundPtr[0]) * QuantCoeffsPtr[0] + 0xFFFF) >> 16);
    else
        zeroRun = 1;

    for (i = 1; i < BLOCK_SIZE; i++)
    {
        pos = dequant_index2[i];
        val = DCT_block[pos];
        zbin = ZBinPtr[pos] + ZlrZbinCorrectionsPtr[zeroRun];
        if (val >= zbin)
        {
            quantized_list[i] = (short)(((val + QuantRoundPtr[pos]) * QuantCoeffsPtr[pos]) >> 16);
            zeroRun = 0;
        }
        else if (val <= -zbin)
        {
            quantized_list[i] = (short)(((val - QuantRoundPtr[pos]) * QuantCoeffsPtr[pos] + 0xFFFF) >> 16);
            zeroRun = 0;
        }
        else
        {
            zeroRun++;
        }
    }
}























/**
  \brief Frees the dequantization tables (AllocateQuantizerBuffers) and clears their pointers.
  \param qi  The quantizer.
*/
// 0x83CD0758
static void DeleteQuantizerBuffers(QUANTIZER *qi)
{
    if (qi->dequant_coeffs[0])
        duck_freeAlign(qi->dequant_coeffs[0]);
    qi->dequant_coeffs[0] = 0;

    if (qi->dequant_coeffs[1])
        duck_freeAlign(qi->dequant_coeffs[1]);
    qi->dequant_coeffs[1] = 0;

    if (qi->dequant_coeffs_fp[0])
        duck_freeAlign(qi->dequant_coeffs_fp[0]);
    qi->dequant_coeffs_fp[0] = 0;

    if (qi->dequant_coeffs_fp[1])
        duck_freeAlign(qi->dequant_coeffs_fp[1]);
    qi->dequant_coeffs_fp[1] = 0;
}

















/**
  \brief Allocates the dequantization tables (integer and float, luma and chroma), 128-byte aligned.
  \param qi  The quantizer.
  \return    TRUE, or FALSE when an integer table could not be allocated (the float tables are not checked).
*/
// 0x83CD07E0
static int AllocateQuantizerBuffers(QUANTIZER *qi)
{
    // Start without tables: a quantizer whose tables were allocated before
    // gets new ones.

    DeleteQuantizerBuffers(qi);

    // The decoder's vector code reads all four tables, so each is aligned to
    // 128 bytes (a cache line). A failed allocation of an integer table frees
    // what was allocated; the float tables are not checked. The tables hold
    // the dequantization factors of the frame's quantizer in token order
    // (VP6_init_dequantizer), luma then chroma.
    qi->dequant_coeffs[0] = (short *)duck_mallocAlign(BLOCK_SIZE * sizeof(short), 128, DMEM_GENERAL);
    if (!qi->dequant_coeffs[0]) { DeleteQuantizerBuffers(qi); return FALSE; }
    assert(((long)qi->dequant_coeffs[0] & (128-1)) == 0);

    qi->dequant_coeffs[1] = (short *)duck_mallocAlign(BLOCK_SIZE * sizeof(short), 128, DMEM_GENERAL);
    if (!qi->dequant_coeffs[1]) { DeleteQuantizerBuffers(qi); return FALSE; }
    assert(((long)qi->dequant_coeffs[1] & (128-1)) == 0);

    // Float copies of the two tables.
    qi->dequant_coeffs_fp[0] = (float *)duck_mallocAlign(BLOCK_SIZE * sizeof(float), 128, DMEM_GENERAL);
    qi->dequant_coeffs_fp[1] = (float *)duck_mallocAlign(BLOCK_SIZE * sizeof(float), 128, DMEM_GENERAL);
    assert(((long)qi->dequant_coeffs_fp[0] & (128-1)) == 0);
    assert(((long)qi->dequant_coeffs_fp[1] & (128-1)) == 0);

    return TRUE;
}

/**
  \brief Deletes a quantizer (VP6_CreateQuantizer) and clears the caller's pointer.
  \param qi  The caller's pointer to the quantizer; nothing happens when it is null.
*/
// 0x83CD0910
void VP6_DeleteQuantizer(QUANTIZER **qi)
{
    if (*qi)
    {
        DeleteQuantizerBuffers(*qi);
        duck_free(*qi);
        *qi = 0;
    }
}

/**
  \brief Creates a quantizer with its dequantization tables; the tables are built later (VP6_UpdateQ, VP6_UpdateQC).
  \return  The quantizer, or null when an allocation failed.
*/
// 0x83CD0958
QUANTIZER *VP6_CreateQuantizer(void)
{
    QUANTIZER *qi;

    qi = (QUANTIZER *)duck_malloc(sizeof(QUANTIZER), DMEM_GENERAL);
    if (!qi)
        return 0;

    memset((void *)qi, 0, sizeof(QUANTIZER));

    if (!AllocateQuantizerBuffers(qi))
    {
        DeleteQuantizerBuffers(qi);
        duck_free(qi);
        qi = 0;
    }

    return qi;
}

/**
  \brief Measures the error of a quantized block: the sum of the squared differences between each dequantized
         coefficient and the original one, times four.
  \param DCT_block       The original coefficients, in natural order.
  \param quantized_list  The quantized coefficients, in token order.
  \param dequant_coeffs  The dequantization factors, in token order.
  \param mse             Receives the error.
*/
// 0x83CD09E0
void GetQuantizedCoeffsMSE_RD(short *DCT_block, short *quantized_list, short *dequant_coeffs, UINT32 *mse)
{
    int i;
    int error;
    int sum = 0;

    for (i = 0; i < BLOCK_SIZE; i++)
    {
        error = dequant_coeffs[i] * quantized_list[i] - DCT_block[dequant_index2[i]];
        sum += error * error;
    }

    *mse = sum << 2;
}
