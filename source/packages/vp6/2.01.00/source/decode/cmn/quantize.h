// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 quantizer state (QUANTIZER) shared by the decoder's dequantization and the encoder's quantization.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (28 vp6
/// modules include it), the layout is Skate 2's (vp6 2.02.01); quantize.c's public data and functions are declared here (which header
/// declared them is UNPROVEN).

#ifndef VP6_QUANTIZE_H
#define VP6_QUANTIZE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"

/// Quantizer state of a coder (2188 bytes): the frame's quantizer index and value, the dequantization tables (integer
/// and float, intra and inter), and the encoder's quantization, rounding and zero-bin tables.
struct QUANTIZER
{
    unsigned int FrameQIndex;
    unsigned int ThisFrameQuantizerValue;
    unsigned int LastQuantizerValue;
    unsigned char quant_index[64];
    short *dequant_coeffs[2];
    float *dequant_coeffs_fp[2];
    short round[8];
    short mult[8];
    short zbin[8];
    int QuantCoeffs[2][64];
    int QuantRound[2][64];
    int ZeroBinSize[2][64];
    int ZlrZbinCorrections[2][64];
};

/// Quantizer value of each quantizer index (0x8253C8C8; the frame header sends a 6-bit index).
extern const unsigned int VP6_QThreshTable[64];
/// DC quantizer value of each quantizer index, luma.
extern const short VP6_DcQuant[64];
/// Which quantizer tables (0: luma, 1: chroma) each block of a macroblock uses.
extern const unsigned char VP6_QTableSelect[6];

extern void (*VP6_quantize)(QUANTIZER *qi, short *DCT_block, short *quantized_list, UINT8 bp);
extern void (*VP6_BuildQuantIndex)(QUANTIZER *qi);

void VP6_BuildQuantIndex_Generic(QUANTIZER *qi);
void VP6_init_dequantizer(QUANTIZER *qi);
void VP6_UpdateQ(QUANTIZER *qi);
void VP6_init_quantizer(QUANTIZER *qi);
void VP6_UpdateQC(QUANTIZER *qi);
void VP6_quantize_c(QUANTIZER *qi, short *DCT_block, short *quantized_list, UINT8 bp);
void VP6_DeleteQuantizer(QUANTIZER **qi);
QUANTIZER *VP6_CreateQuantizer(void);
void GetQuantizedCoeffsMSE_RD(short *DCT_block, short *quantized_list, short *dequant_coeffs, UINT32 *mse);

#endif // VP6_QUANTIZE_H
