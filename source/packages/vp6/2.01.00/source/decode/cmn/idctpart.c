// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The inverse DCT of VP6 (On2's integer 8x8 IDCT, as in VP3): dequantization into natural order, the full
/// transform, a reduced one for blocks whose only nonzero coefficients are the first 10 in zigzag order, and the
/// DC-only case.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (local names are
/// Skate It's, which are VP3's; the encoder selects these functions in CMachineSpecificConfig).

#include "vp6/type_aliases.h"

#include <string.h>

#include "pbdll.h"
#include "dct.h"

// cos(k * pi / 16) * 65536 (C4S4 is cos(pi / 4) * 65536).
#define xC1S7   64277
#define xC2S6   60547
#define xC3S5   54491
#define xC4S4   46341
#define xC5S3   36410
#define xC6S2   25080
#define xC7S1   12785

/// Rounding added before the final shift by 4 of the column pass.
#define IdctAdjustBeforeShift   8

/// Block position (natural order) of each coefficient in zigzag order. dequant_slow and dequant_slow10 index
/// through it with constant indices, so the compiler folds every lookup, yet emits the table: the encoder's
/// idctpart.obj .rdata is exactly this unreferenced copy (fin6; Skate 2 names the static dequant_index).
static const UINT32 dequant_index[64] =
{
     0,  1,  8, 16,  9,  2,  3, 10, 17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
};

/**
  \brief Dequantizes the 64 coefficients of a block and stores them in natural (row-major) order.
  \param dequant_coeffs  The dequantization factors, in zigzag order.
  \param quantized_list  The quantized coefficients, in zigzag order.
  \param DCT_block       The dequantized coefficients, in natural order.
*/
// 0x83CEBFE0
void dequant_slow(INT16 *dequant_coeffs, INT16 *quantized_list, INT32 *DCT_block)
{
    // The zigzag scan written out in full (the loop expanded for speed, as in VP3).
    DCT_block[dequant_index[0]] = dequant_coeffs[0] * quantized_list[0];
    DCT_block[dequant_index[1]] = dequant_coeffs[1] * quantized_list[1];
    DCT_block[dequant_index[2]] = dequant_coeffs[2] * quantized_list[2];
    DCT_block[dequant_index[3]] = dequant_coeffs[3] * quantized_list[3];
    DCT_block[dequant_index[4]] = dequant_coeffs[4] * quantized_list[4];
    DCT_block[dequant_index[5]] = dequant_coeffs[5] * quantized_list[5];
    DCT_block[dequant_index[6]] = dequant_coeffs[6] * quantized_list[6];
    DCT_block[dequant_index[7]] = dequant_coeffs[7] * quantized_list[7];
    DCT_block[dequant_index[8]] = dequant_coeffs[8] * quantized_list[8];
    DCT_block[dequant_index[9]] = dequant_coeffs[9] * quantized_list[9];
    DCT_block[dequant_index[10]] = dequant_coeffs[10] * quantized_list[10];
    DCT_block[dequant_index[11]] = dequant_coeffs[11] * quantized_list[11];
    DCT_block[dequant_index[12]] = dequant_coeffs[12] * quantized_list[12];
    DCT_block[dequant_index[13]] = dequant_coeffs[13] * quantized_list[13];
    DCT_block[dequant_index[14]] = dequant_coeffs[14] * quantized_list[14];
    DCT_block[dequant_index[15]] = dequant_coeffs[15] * quantized_list[15];
    DCT_block[dequant_index[16]] = dequant_coeffs[16] * quantized_list[16];
    DCT_block[dequant_index[17]] = dequant_coeffs[17] * quantized_list[17];
    DCT_block[dequant_index[18]] = dequant_coeffs[18] * quantized_list[18];
    DCT_block[dequant_index[19]] = dequant_coeffs[19] * quantized_list[19];
    DCT_block[dequant_index[20]] = dequant_coeffs[20] * quantized_list[20];
    DCT_block[dequant_index[21]] = dequant_coeffs[21] * quantized_list[21];
    DCT_block[dequant_index[22]] = dequant_coeffs[22] * quantized_list[22];
    DCT_block[dequant_index[23]] = dequant_coeffs[23] * quantized_list[23];
    DCT_block[dequant_index[24]] = dequant_coeffs[24] * quantized_list[24];
    DCT_block[dequant_index[25]] = dequant_coeffs[25] * quantized_list[25];
    DCT_block[dequant_index[26]] = dequant_coeffs[26] * quantized_list[26];
    DCT_block[dequant_index[27]] = dequant_coeffs[27] * quantized_list[27];
    DCT_block[dequant_index[28]] = dequant_coeffs[28] * quantized_list[28];
    DCT_block[dequant_index[29]] = dequant_coeffs[29] * quantized_list[29];
    DCT_block[dequant_index[30]] = dequant_coeffs[30] * quantized_list[30];
    DCT_block[dequant_index[31]] = dequant_coeffs[31] * quantized_list[31];
    DCT_block[dequant_index[32]] = dequant_coeffs[32] * quantized_list[32];
    DCT_block[dequant_index[33]] = dequant_coeffs[33] * quantized_list[33];
    DCT_block[dequant_index[34]] = dequant_coeffs[34] * quantized_list[34];
    DCT_block[dequant_index[35]] = dequant_coeffs[35] * quantized_list[35];
    DCT_block[dequant_index[36]] = dequant_coeffs[36] * quantized_list[36];
    DCT_block[dequant_index[37]] = dequant_coeffs[37] * quantized_list[37];
    DCT_block[dequant_index[38]] = dequant_coeffs[38] * quantized_list[38];
    DCT_block[dequant_index[39]] = dequant_coeffs[39] * quantized_list[39];
    DCT_block[dequant_index[40]] = dequant_coeffs[40] * quantized_list[40];
    DCT_block[dequant_index[41]] = dequant_coeffs[41] * quantized_list[41];
    DCT_block[dequant_index[42]] = dequant_coeffs[42] * quantized_list[42];
    DCT_block[dequant_index[43]] = dequant_coeffs[43] * quantized_list[43];
    DCT_block[dequant_index[44]] = dequant_coeffs[44] * quantized_list[44];
    DCT_block[dequant_index[45]] = dequant_coeffs[45] * quantized_list[45];
    DCT_block[dequant_index[46]] = dequant_coeffs[46] * quantized_list[46];
    DCT_block[dequant_index[47]] = dequant_coeffs[47] * quantized_list[47];
    DCT_block[dequant_index[48]] = dequant_coeffs[48] * quantized_list[48];
    DCT_block[dequant_index[49]] = dequant_coeffs[49] * quantized_list[49];
    DCT_block[dequant_index[50]] = dequant_coeffs[50] * quantized_list[50];
    DCT_block[dequant_index[51]] = dequant_coeffs[51] * quantized_list[51];
    DCT_block[dequant_index[52]] = dequant_coeffs[52] * quantized_list[52];
    DCT_block[dequant_index[53]] = dequant_coeffs[53] * quantized_list[53];
    DCT_block[dequant_index[54]] = dequant_coeffs[54] * quantized_list[54];
    DCT_block[dequant_index[55]] = dequant_coeffs[55] * quantized_list[55];
    DCT_block[dequant_index[56]] = dequant_coeffs[56] * quantized_list[56];
    DCT_block[dequant_index[57]] = dequant_coeffs[57] * quantized_list[57];
    DCT_block[dequant_index[58]] = dequant_coeffs[58] * quantized_list[58];
    DCT_block[dequant_index[59]] = dequant_coeffs[59] * quantized_list[59];
    DCT_block[dequant_index[60]] = dequant_coeffs[60] * quantized_list[60];
    DCT_block[dequant_index[61]] = dequant_coeffs[61] * quantized_list[61];
    DCT_block[dequant_index[62]] = dequant_coeffs[62] * quantized_list[62];
    DCT_block[dequant_index[63]] = dequant_coeffs[63] * quantized_list[63];
}

/**
  \brief Inverse DCT of an 8x8 block: dequantizes it, transforms the rows (skipping all-zero rows) and then the
         columns, rounding the result by 1/16.
  \param InputData    The quantized coefficients, in zigzag order.
  \param QuantMatrix  The dequantization factors, in zigzag order.
  \param OutputData   The 64 reconstructed values (row-major).
*/
// 0x83CEC5E8
void IDctSlow(INT16 *InputData, INT16 *QuantMatrix, INT16 *OutputData)
{
    INT32 IntermediateData[64];
    INT32 *ip = IntermediateData;
    INT16 *op = OutputData;

    INT32 _A, _B, _C, _D, _Ad, _Bd, _Cd, _Dd, _E, _F, _G, _H;
    INT32 _Ed, _Gd, _Add, _Bdd, _Fd, _Hd;
    INT32 t1, t2;

    int loop;

    dequant_slow(QuantMatrix, InputData, IntermediateData);

    // Inverse DCT on the rows.
    for (loop = 0; loop < 8; loop++)
    {
        // Only rows with a nonzero value (a bitwise or is faster than ||).
        if (ip[0] | ip[1] | ip[2] | ip[3] | ip[4] | ip[5] | ip[6] | ip[7])
        {
            t1 = (xC1S7 * ip[1]);
            t2 = (xC7S1 * ip[7]);
            t1 >>= 16;
            t2 >>= 16;
            _A = t1 + t2;

            t1 = (xC7S1 * ip[1]);
            t2 = (xC1S7 * ip[7]);
            t1 >>= 16;
            t2 >>= 16;
            _B = t1 - t2;

            t1 = (xC3S5 * ip[3]);
            t2 = (xC5S3 * ip[5]);
            t1 >>= 16;
            t2 >>= 16;
            _C = t1 + t2;

            t1 = (xC3S5 * ip[5]);
            t2 = (xC5S3 * ip[3]);
            t1 >>= 16;
            t2 >>= 16;
            _D = t1 - t2;

            t1 = (xC4S4 * (_A - _C));
            t1 >>= 16;
            _Ad = t1;

            t1 = (xC4S4 * (_B - _D));
            t1 >>= 16;
            _Bd = t1;

            _Cd = _A + _C;
            _Dd = _B + _D;

            t1 = (xC4S4 * (ip[0] + ip[4]));
            t1 >>= 16;
            _E = t1;

            t1 = (xC4S4 * (ip[0] - ip[4]));
            t1 >>= 16;
            _F = t1;

            t1 = (xC2S6 * ip[2]);
            t2 = (xC6S2 * ip[6]);
            t1 >>= 16;
            t2 >>= 16;
            _G = t1 + t2;

            t1 = (xC6S2 * ip[2]);
            t2 = (xC2S6 * ip[6]);
            t1 >>= 16;
            t2 >>= 16;
            _H = t1 - t2;

            _Ed = _E - _G;
            _Gd = _E + _G;

            _Add = _F + _Ad;
            _Bdd = _Bd - _H;

            _Fd = _F - _Ad;
            _Hd = _Bd + _H;

            // The final sequence of operations overwrites the inputs.
            ip[0] = (INT16)(_Gd + _Cd);
            ip[7] = (INT16)(_Gd - _Cd);

            ip[1] = (INT16)(_Add + _Hd);
            ip[2] = (INT16)(_Add - _Hd);

            ip[3] = (INT16)(_Ed + _Dd);
            ip[4] = (INT16)(_Ed - _Dd);

            ip[5] = (INT16)(_Fd + _Bdd);
            ip[6] = (INT16)(_Fd - _Bdd);
        }

        ip += 8;    // next row
    }

    ip = IntermediateData;

    // Inverse DCT on the columns.
    for (loop = 0; loop < 8; loop++)
    {
        if (ip[0 * 8] | ip[1 * 8] | ip[2 * 8] | ip[3 * 8] | ip[4 * 8] | ip[5 * 8] | ip[6 * 8] | ip[7 * 8])
        {
            t1 = (xC1S7 * ip[1 * 8]);
            t2 = (xC7S1 * ip[7 * 8]);
            t1 >>= 16;
            t2 >>= 16;
            _A = t1 + t2;

            t1 = (xC7S1 * ip[1 * 8]);
            t2 = (xC1S7 * ip[7 * 8]);
            t1 >>= 16;
            t2 >>= 16;
            _B = t1 - t2;

            t1 = (xC3S5 * ip[3 * 8]);
            t2 = (xC5S3 * ip[5 * 8]);
            t1 >>= 16;
            t2 >>= 16;
            _C = t1 + t2;

            t1 = (xC3S5 * ip[5 * 8]);
            t2 = (xC5S3 * ip[3 * 8]);
            t1 >>= 16;
            t2 >>= 16;
            _D = t1 - t2;

            t1 = (xC4S4 * (_A - _C));
            t1 >>= 16;
            _Ad = t1;

            t1 = (xC4S4 * (_B - _D));
            t1 >>= 16;
            _Bd = t1;

            _Cd = _A + _C;
            _Dd = _B + _D;

            t1 = (xC4S4 * (ip[0 * 8] + ip[4 * 8]));
            t1 >>= 16;
            _E = t1;

            t1 = (xC4S4 * (ip[0 * 8] - ip[4 * 8]));
            t1 >>= 16;
            _F = t1;

            t1 = (xC2S6 * ip[2 * 8]);
            t2 = (xC6S2 * ip[6 * 8]);
            t1 >>= 16;
            t2 >>= 16;
            _G = t1 + t2;

            t1 = (xC6S2 * ip[2 * 8]);
            t2 = (xC2S6 * ip[6 * 8]);
            t1 >>= 16;
            t2 >>= 16;
            _H = t1 - t2;

            _Ed = _E - _G;
            _Gd = _E + _G;

            _Add = _F + _Ad;
            _Bdd = _Bd - _H;

            _Fd = _F - _Ad;
            _Hd = _Bd + _H;

            // Round before the final shift.
            _Gd += IdctAdjustBeforeShift;
            _Add += IdctAdjustBeforeShift;
            _Ed += IdctAdjustBeforeShift;
            _Fd += IdctAdjustBeforeShift;

            op[0 * 8] = (INT16)((_Gd + _Cd) >> 4);
            op[7 * 8] = (INT16)((_Gd - _Cd) >> 4);

            op[1 * 8] = (INT16)((_Add + _Hd) >> 4);
            op[2 * 8] = (INT16)((_Add - _Hd) >> 4);

            op[3 * 8] = (INT16)((_Ed + _Dd) >> 4);
            op[4 * 8] = (INT16)((_Ed - _Dd) >> 4);

            op[5 * 8] = (INT16)((_Fd + _Bdd) >> 4);
            op[6 * 8] = (INT16)((_Fd - _Bdd) >> 4);
        }
        else
        {
            op[0 * 8] = 0;
            op[7 * 8] = 0;
            op[1 * 8] = 0;
            op[2 * 8] = 0;
            op[3 * 8] = 0;
            op[4 * 8] = 0;
            op[5 * 8] = 0;
            op[6 * 8] = 0;
        }

        ip++;   // next column
        op++;
    }
}

/**
  \brief Dequantizes the first coefficients of a block (zigzag order) into natural order for IDct10: clears the first
         four rows, which the first 10 coefficients reach, and stores 11 coefficients (the eleventh, at the start of
         the fifth row, is outside the cleared rows and not read by IDct10).
  \param dequant_coeffs  The dequantization factors, in zigzag order.
  \param quantized_list  The quantized coefficients, in zigzag order.
  \param DCT_block       The dequantized coefficients, in natural order.
*/
// 0x83CEC988
void dequant_slow10(INT16 *dequant_coeffs, INT16 *quantized_list, INT32 *DCT_block)
{
    memset((void *)DCT_block, 0, 128);

    DCT_block[dequant_index[0]] = dequant_coeffs[0] * quantized_list[0];
    DCT_block[dequant_index[1]] = dequant_coeffs[1] * quantized_list[1];
    DCT_block[dequant_index[2]] = dequant_coeffs[2] * quantized_list[2];
    DCT_block[dequant_index[3]] = dequant_coeffs[3] * quantized_list[3];
    DCT_block[dequant_index[4]] = dequant_coeffs[4] * quantized_list[4];
    DCT_block[dequant_index[5]] = dequant_coeffs[5] * quantized_list[5];
    DCT_block[dequant_index[6]] = dequant_coeffs[6] * quantized_list[6];
    DCT_block[dequant_index[7]] = dequant_coeffs[7] * quantized_list[7];
    DCT_block[dequant_index[8]] = dequant_coeffs[8] * quantized_list[8];
    DCT_block[dequant_index[9]] = dequant_coeffs[9] * quantized_list[9];
    DCT_block[dequant_index[10]] = dequant_coeffs[10] * quantized_list[10];
}

/**
  \brief Inverse DCT of an 8x8 block whose only nonzero coefficients are the first 10 in zigzag order: they lie in
         the first four rows and columns, so only those rows are transformed and the column pass uses the first
         four values of each column.
  \param InputData    The quantized coefficients, in zigzag order.
  \param QuantMatrix  The dequantization factors, in zigzag order.
  \param OutputData   The 64 reconstructed values (row-major).
*/
// 0x83CECAC0
void IDct10(INT16 *InputData, INT16 *QuantMatrix, INT16 *OutputData)
{
    INT32 IntermediateData[64];
    INT32 *ip = IntermediateData;
    INT16 *op = OutputData;

    INT32 _A, _B, _C, _D, _Ad, _Bd, _Cd, _Dd, _E, _F, _G, _H;
    INT32 _Ed, _Gd, _Add, _Bdd, _Fd, _Hd;
    INT32 t1, t2;

    int loop;

    dequant_slow10(QuantMatrix, InputData, IntermediateData);

    // Inverse DCT on the first four rows.
    for (loop = 0; loop < 4; loop++)
    {
        if (ip[0] | ip[1] | ip[2] | ip[3])
        {
            t1 = (xC1S7 * ip[1]);
            t1 >>= 16;
            _A = t1;

            t1 = (xC7S1 * ip[1]);
            t1 >>= 16;
            _B = t1;

            t1 = (xC3S5 * ip[3]);
            t1 >>= 16;
            _C = t1;

            t2 = (xC5S3 * ip[3]);
            t2 >>= 16;
            _D = -t2;

            t1 = (xC4S4 * (_A - _C));
            t1 >>= 16;
            _Ad = t1;

            t1 = (xC4S4 * (_B - _D));
            t1 >>= 16;
            _Bd = t1;

            _Cd = _A + _C;
            _Dd = _B + _D;

            t1 = (xC4S4 * ip[0]);
            t1 >>= 16;
            _E = t1;
            _F = t1;

            t1 = (xC2S6 * ip[2]);
            t1 >>= 16;
            _G = t1;

            t1 = (xC6S2 * ip[2]);
            t1 >>= 16;
            _H = t1;

            _Ed = _E - _G;
            _Gd = _E + _G;

            _Add = _F + _Ad;
            _Bdd = _Bd - _H;

            _Fd = _F - _Ad;
            _Hd = _Bd + _H;

            // The final sequence of operations overwrites the inputs.
            ip[0] = (INT16)(_Gd + _Cd);
            ip[7] = (INT16)(_Gd - _Cd);

            ip[1] = (INT16)(_Add + _Hd);
            ip[2] = (INT16)(_Add - _Hd);

            ip[3] = (INT16)(_Ed + _Dd);
            ip[4] = (INT16)(_Ed - _Dd);

            ip[5] = (INT16)(_Fd + _Bdd);
            ip[6] = (INT16)(_Fd - _Bdd);
        }

        ip += 8;    // next row
    }

    ip = IntermediateData;

    // Inverse DCT on the columns.
    for (loop = 0; loop < 8; loop++)
    {
        if (ip[0 * 8] | ip[1 * 8] | ip[2 * 8] | ip[3 * 8])
        {
            t1 = (xC1S7 * ip[1 * 8]);
            t1 >>= 16;
            _A = t1;

            t1 = (xC7S1 * ip[1 * 8]);
            t1 >>= 16;
            _B = t1;

            t1 = (xC3S5 * ip[3 * 8]);
            t1 >>= 16;
            _C = t1;

            t2 = (xC5S3 * ip[3 * 8]);
            t2 >>= 16;
            _D = -t2;

            t1 = (xC4S4 * (_A - _C));
            t1 >>= 16;
            _Ad = t1;

            t1 = (xC4S4 * (_B - _D));
            t1 >>= 16;
            _Bd = t1;

            _Cd = _A + _C;
            _Dd = _B + _D;

            t1 = (xC4S4 * ip[0 * 8]);
            t1 >>= 16;
            _E = t1;
            _F = t1;

            t1 = (xC2S6 * ip[2 * 8]);
            t1 >>= 16;
            _G = t1;

            t1 = (xC6S2 * ip[2 * 8]);
            t1 >>= 16;
            _H = t1;

            _Ed = _E - _G;
            _Gd = _E + _G;

            _Add = _F + _Ad;
            _Bdd = _Bd - _H;

            _Fd = _F - _Ad;
            _Hd = _Bd + _H;

            // Round before the final shift.
            _Gd += IdctAdjustBeforeShift;
            _Add += IdctAdjustBeforeShift;
            _Ed += IdctAdjustBeforeShift;
            _Fd += IdctAdjustBeforeShift;

            op[0 * 8] = (INT16)((_Gd + _Cd) >> 4);
            op[7 * 8] = (INT16)((_Gd - _Cd) >> 4);

            op[1 * 8] = (INT16)((_Add + _Hd) >> 4);
            op[2 * 8] = (INT16)((_Add - _Hd) >> 4);

            op[3 * 8] = (INT16)((_Ed + _Dd) >> 4);
            op[4 * 8] = (INT16)((_Ed - _Dd) >> 4);

            op[5 * 8] = (INT16)((_Fd + _Bdd) >> 4);
            op[6 * 8] = (INT16)((_Fd - _Bdd) >> 4);
        }
        else
        {
            op[0 * 8] = 0;
            op[7 * 8] = 0;
            op[1 * 8] = 0;
            op[2 * 8] = 0;
            op[3 * 8] = 0;
            op[4 * 8] = 0;
            op[5 * 8] = 0;
            op[6 * 8] = 0;
        }

        ip++;   // next column
        op++;
    }
}

/**
  \brief Inverse DCT of a block with only a DC coefficient: every output value is the dequantized DC, rounded by
         1/32.
  \param InputData    The quantized coefficients (only the first is used).
  \param QuantMatrix  The dequantization factors (only the first is used).
  \param OutputData   The 64 reconstructed values.
*/
// 0x83CED048
void IDct1(INT16 *InputData, INT16 *QuantMatrix, INT16 *OutputData)
{
    int loop;
    INT16 OutD;

    OutD = (INT16)((INT32)(InputData[0] * QuantMatrix[0] + 15) >> 5);

    for (loop = 0; loop < 64; loop++)
        OutputData[loop] = OutD;
}
