// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The forward DCT of the VP6 encoder (On2's integer 8x8 FDCT, as in VP3): rows, then columns, each product
/// rounded toward zero to 16 fraction bits; and the wrapper the encoder calls, which scales the input up and the
/// result down by 2.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter and local
/// names are Skate 2's, the others VP3's; the constant names are VP3's, their storage is this file's data
/// 0x844CF940).

#include "vp6/type_aliases.h"

#include "../../decode/cmn/dct.h"

// cos(k * pi / 16) * 65536 (C4S4 is cos(pi / 4) * 65536). Variables, not constants, in the binary.
static INT32 xC1S7 = 64277;
static INT32 xC2S6 = 60547;
static INT32 xC3S5 = 54491;
static INT32 xC4S4 = 46341;
static INT32 xC5S3 = 36410;
static INT32 xC6S2 = 25080;
static INT32 xC7S1 = 12785;

/// All ones when X is negative, else 0.
#define SIGNBITDUPPED(X)    ((signed)((X) & 0x80000000) >> 31)
/// Adds 0xFFFF to a negative X, so that the shift by 16 that follows rounds toward zero.
#define DOROUND(X)          ((SIGNBITDUPPED(X) & (0xffff)) + (X))

/**
  \brief Forward DCT of an 8x8 block: the rows into InterData, then the columns into the output.
  \param InputData   The 64 input values, row by row.
  \param OutputData  The 64 coefficients, in natural (row-major) order.
*/
// 0x83CEBA68
void fdct_short_C_orig(INT16 *InputData, INT16 *OutputData)
{
    int loop;

    INT32 is07, is12, is34, is56;
    INT32 is0734, is1256;
    INT32 id07, id12, id34, id56;

    INT32 irot_input_x, irot_input_y;
    INT32 icommon_product1;     // Re-used product (c4s4 * (s12 - s56))
    INT32 icommon_product2;     // Re-used product (c4s4 * (d12 + d56))

    INT32 temp1, temp2;         // intermediate variables of the rotations

    INT32 InterData[64];
    INT32 *ip = InterData;
    INT16 *op = OutputData;

    for (loop = 0; loop < 8; loop++)
    {
        // Pre-calculate some common sums and differences
        is07 = InputData[0] + InputData[7];
        is12 = InputData[1] + InputData[2];
        is34 = InputData[3] + InputData[4];
        is56 = InputData[5] + InputData[6];

        id07 = InputData[0] - InputData[7];
        id12 = InputData[1] - InputData[2];
        id34 = InputData[3] - InputData[4];
        id56 = InputData[5] - InputData[6];

        is0734 = is07 + is34;
        is1256 = is12 + is56;

        // Pre-calculate some common product terms
        icommon_product1 = xC4S4 * (is12 - is56);
        icommon_product1 = DOROUND(icommon_product1);
        icommon_product1 >>= 16;

        icommon_product2 = xC4S4 * (id12 + id56);
        icommon_product2 = DOROUND(icommon_product2);
        icommon_product2 >>= 16;

        ip[0] = (xC4S4 * (is0734 + is1256));
        ip[0] = DOROUND(ip[0]);
        ip[0] >>= 16;

        ip[4] = (xC4S4 * (is0734 - is1256));
        ip[4] = DOROUND(ip[4]);
        ip[4] >>= 16;

        // Define inputs to the rotation for outputs 2 and 6
        irot_input_x = id12 - id56;
        irot_input_y = is07 - is34;

        // Apply the rotation for outputs 2 and 6
        temp1 = xC6S2 * irot_input_x;
        temp1 = DOROUND(temp1);
        temp1 >>= 16;
        temp2 = xC2S6 * irot_input_y;
        temp2 = DOROUND(temp2);
        temp2 >>= 16;
        ip[2] = temp1 + temp2;

        temp1 = xC6S2 * irot_input_y;
        temp1 = DOROUND(temp1);
        temp1 >>= 16;
        temp2 = xC2S6 * irot_input_x;
        temp2 = DOROUND(temp2);
        temp2 >>= 16;
        ip[6] = temp1 - temp2;

        // Define inputs to the rotation for outputs 1 and 7
        irot_input_x = icommon_product1 + id07;
        irot_input_y = -(id34 + icommon_product2);

        // Apply the rotation for outputs 1 and 7
        temp1 = xC1S7 * irot_input_x;
        temp1 = DOROUND(temp1);
        temp1 >>= 16;
        temp2 = xC7S1 * irot_input_y;
        temp2 = DOROUND(temp2);
        temp2 >>= 16;
        ip[1] = temp1 - temp2;

        temp1 = xC7S1 * irot_input_x;
        temp1 = DOROUND(temp1);
        temp1 >>= 16;
        temp2 = xC1S7 * irot_input_y;
        temp2 = DOROUND(temp2);
        temp2 >>= 16;
        ip[7] = temp1 + temp2;

        // Define inputs to the rotation for outputs 3 and 5
        irot_input_x = id07 - icommon_product1;
        irot_input_y = id34 - icommon_product2;

        // Apply the rotation for outputs 3 and 5
        temp1 = xC3S5 * irot_input_x;
        temp1 = DOROUND(temp1);
        temp1 >>= 16;
        temp2 = xC5S3 * irot_input_y;
        temp2 = DOROUND(temp2);
        temp2 >>= 16;
        ip[3] = temp1 - temp2;

        temp1 = xC5S3 * irot_input_x;
        temp1 = DOROUND(temp1);
        temp1 >>= 16;
        temp2 = xC3S5 * irot_input_y;
        temp2 = DOROUND(temp2);
        temp2 >>= 16;
        ip[5] = temp1 + temp2;

        // Next row
        InputData += 8;
        ip += 8;
    }

    // The rows are transformed: now the columns
    ip = InterData;
    for (loop = 0; loop < 8; loop++)
    {
        // Pre-calculate some common sums and differences
        is07 = ip[0 * 8] + ip[7 * 8];
        is12 = ip[1 * 8] + ip[2 * 8];
        is34 = ip[3 * 8] + ip[4 * 8];
        is56 = ip[5 * 8] + ip[6 * 8];

        id07 = ip[0 * 8] - ip[7 * 8];
        id12 = ip[1 * 8] - ip[2 * 8];
        id34 = ip[3 * 8] - ip[4 * 8];
        id56 = ip[5 * 8] - ip[6 * 8];

        is0734 = is07 + is34;
        is1256 = is12 + is56;

        // Pre-calculate some common product terms
        icommon_product1 = xC4S4 * (is12 - is56);
        icommon_product2 = xC4S4 * (id12 + id56);
        icommon_product1 = DOROUND(icommon_product1);
        icommon_product2 = DOROUND(icommon_product2);
        icommon_product1 >>= 16;
        icommon_product2 >>= 16;

        temp1 = xC4S4 * (is0734 + is1256);
        temp2 = xC4S4 * (is0734 - is1256);
        temp1 = DOROUND(temp1);
        temp2 = DOROUND(temp2);
        temp1 >>= 16;
        temp2 >>= 16;
        op[0 * 8] = (INT16)temp1;
        op[4 * 8] = (INT16)temp2;

        // Define inputs to the rotation for outputs 2 and 6
        irot_input_x = id12 - id56;
        irot_input_y = is07 - is34;

        // Apply the rotation for outputs 2 and 6
        temp1 = xC6S2 * irot_input_x;
        temp1 = DOROUND(temp1);
        temp1 >>= 16;
        temp2 = xC2S6 * irot_input_y;
        temp2 = DOROUND(temp2);
        temp2 >>= 16;
        op[2 * 8] = (INT16)(temp1 + temp2);

        temp1 = xC6S2 * irot_input_y;
        temp1 = DOROUND(temp1);
        temp1 >>= 16;
        temp2 = xC2S6 * irot_input_x;
        temp2 = DOROUND(temp2);
        temp2 >>= 16;
        op[6 * 8] = (INT16)(temp1 - temp2);

        // Define inputs to the rotation for outputs 1 and 7
        irot_input_x = icommon_product1 + id07;
        irot_input_y = -(id34 + icommon_product2);

        // Apply the rotation for outputs 1 and 7
        temp1 = xC1S7 * irot_input_x;
        temp1 = DOROUND(temp1);
        temp1 >>= 16;
        temp2 = xC7S1 * irot_input_y;
        temp2 = DOROUND(temp2);
        temp2 >>= 16;
        op[1 * 8] = (INT16)(temp1 - temp2);

        temp1 = xC7S1 * irot_input_x;
        temp1 = DOROUND(temp1);
        temp1 >>= 16;
        temp2 = xC1S7 * irot_input_y;
        temp2 = DOROUND(temp2);
        temp2 >>= 16;
        op[7 * 8] = (INT16)(temp1 + temp2);

        // Define inputs to the rotation for outputs 3 and 5
        irot_input_x = id07 - icommon_product1;
        irot_input_y = id34 - icommon_product2;

        // Apply the rotation for outputs 3 and 5
        temp1 = xC3S5 * irot_input_x;
        temp1 = DOROUND(temp1);
        temp1 >>= 16;
        temp2 = xC5S3 * irot_input_y;
        temp2 = DOROUND(temp2);
        temp2 >>= 16;
        op[3 * 8] = (INT16)(temp1 - temp2);

        temp1 = xC5S3 * irot_input_x;
        temp1 = DOROUND(temp1);
        temp1 >>= 16;
        temp2 = xC3S5 * irot_input_y;
        temp2 = DOROUND(temp2);
        temp2 >>= 16;
        op[5 * 8] = (INT16)(temp1 + temp2);

        // Next column
        ip++;
        op++;
    }
}

/**
  \brief The encoder's forward DCT: transforms the block scaled up by 2 (one more bit of precision through the
         transform) and halves the coefficients (rounding toward zero). The input block is left doubled.
  \param DCTDataBuffer  The 64 input values, row by row (doubled in place).
  \param DCT_codes      The 64 coefficients, in natural order.
*/
// 0x83CEBED0
void fdct_short_C(INT16 *DCTDataBuffer, INT16 *DCT_codes)
{
    int i;

    for (i = 0; i < 64; i++)
        DCTDataBuffer[i] *= 2;

    fdct_short_C_orig(DCTDataBuffer, DCT_codes);

    // Halve each coefficient, rounding toward zero
    for (i = 0; i < 64; i++)
    {
        if (DCT_codes[i] >= 0)
            DCT_codes[i] = DCT_codes[i] >> 1;
        else
            DCT_codes[i] = (DCT_codes[i] + 1) >> 1;
    }
}
