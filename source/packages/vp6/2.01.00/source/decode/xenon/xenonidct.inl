// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 decoder's inverse DCT on Xenon (VMX): On2's integer 8x8 IDCT (the VP3 transform of idctpart.c) on four rows
/// or columns at once, with dequantization into natural order, the full transform, the reduced one for blocks whose
/// only nonzero coefficients are the first 10 in zigzag order, and the DC-only case. Included by criticalpath.c.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (the binary's __FILE__
/// names it; the asserts sit on the lines the binary passes; names of the constants are Skate 2's, parameters
/// Skate 2's and VP3's). Every function is inline (map `f i`) and __forceinline: VP6_DecodeBlock inlines them all.
///
/// Layout of the 8x8 intermediate data (int, 16 vectors of 4): vector 2 * k + h holds element k of rows (or columns)
/// 4 * h .. 4 * h + 3, so one vector operation transforms four rows at once. The dequantization writes the
/// coefficients in that transposed order; after the first pass Matrix_Transpose turns the result around for the
/// second.

#ifndef VP6_XENONIDCT_INL
#define VP6_XENONIDCT_INL

#include <assert.h>
#include <ppcintrinsics.h>
#include <vectorintrinsics.h>

#include "vp6/type_aliases.h"

/// Zero (also prefetched by VP6_DecodeBlock before the 10-coefficient transform).
extern const Vector4Int vZero_IDCT = { 0, 0, 0, 0 };

// Rounding and shifts.
static const Vector4Int vConst15 = { 15, 15, 15, 15 };
static const Vector4Int vConst16 = { 16, 16, 16, 16 };
static const Vector4Int vConst4 = { 4, 4, 4, 4 };
static const Vector4Int vConst5 = { 5, 5, 5, 5 };
static const Vector4Int vIDCTAdjust = { 8, 8, 8, 8 };

// cos(k * pi / 16) * 65536, as idctpart.c's xCkS(8-k).
static const Vector4Int vC1S7 = { 64277, 64277, 64277, 64277 };
static const Vector4Int vC2S6 = { 60547, 60547, 60547, 60547 };
static const Vector4Int vC3S5 = { 54491, 54491, 54491, 54491 };
static const Vector4Int vC4S4 = { 46341, 46341, 46341, 46341 };
static const Vector4Int vC5S3 = { 36410, 36410, 36410, 36410 };
static const Vector4Int vC6S2 = { 25080, 25080, 25080, 25080 };
static const Vector4Int vC7S1 = { 12785, 12785, 12785, 12785 };

// vperm controls: words 0, 1 of a and b; words 2, 3 of a and b (a 4x4 transpose after vmrghw/vmrglw).
static const Vector4Int vPermIndex1 = { 0x00010203, 0x04050607, 0x10111213, 0x14151617 };
static const Vector4Int vPermIndex2 = { 0x08090A0B, 0x0C0D0E0F, 0x18191A1B, 0x1C1D1E1F };

// Gathering the dequantized coefficients (16 vectors in zigzag order) into the transposed natural order: vector
// 2 * row + block of the output comes from one or two vperms (_1, _2); words 0, 1 of a and 2, 3 of b joins two
// partial gathers.
static const Vector4Int vPermCoeff_01_67 = { 0x00010203, 0x04050607, 0x18191A1B, 0x1C1D1E1F };
static const Vector4Int vPermCoeff_row0_block0_1 = { 0x00010203, 0x08090A0B, 0x0C0D0E0F, 0x14151617 };
static const Vector4Int vPermCoeff_row0_block1_1 = { 0x08090A0B, 0x10111213, 0x14151617, 0x00000000 };
static const Vector4Int vPermCoeff_row0_block1_2 = { 0x00010203, 0x04050607, 0x08090A0B, 0x1C1D1E1F };
static const Vector4Int vPermCoeff_row1_block0_1 = { 0x04050607, 0x00000000, 0x10111213, 0x1C1D1E1F };
static const Vector4Int vPermCoeff_row1_block0_2 = { 0x00010203, 0x10111213, 0x08090A0B, 0x0C0D0E0F };
static const Vector4Int vPermCoeff_row1_block1_1 = { 0x0C0D0E0F, 0x18191A1B, 0x00000000, 0x00000000 };
static const Vector4Int vPermCoeff_row1_block1_2 = { 0x00000000, 0x00000000, 0x08090A0B, 0x10111213 };
static const Vector4Int vPermCoeff_row2_block0_1 = { 0x04050607, 0x0C0D0E0F, 0x10111213, 0x00000000 };
static const Vector4Int vPermCoeff_row2_block0_2 = { 0x00010203, 0x04050607, 0x08090A0B, 0x18191A1B };
static const Vector4Int vPermCoeff_row2_block1_1 = { 0x0C0D0E0F, 0x14151617, 0x00000000, 0x00000000 };
static const Vector4Int vPermCoeff_row2_block1_2 = { 0x00000000, 0x00000000, 0x04050607, 0x10111213 };
static const Vector4Int vPermCoeff_row3_block0_1 = { 0x08090A0B, 0x14151617, 0x00000000, 0x00000000 };
static const Vector4Int vPermCoeff_row3_block0_2 = { 0x00000000, 0x00000000, 0x04050607, 0x10111213 };
static const Vector4Int vPermCoeff_row3_block1_1 = { 0x00010203, 0x18191A1B, 0x00000000, 0x00000000 };
static const Vector4Int vPermCoeff_row3_block1_2 = { 0x00000000, 0x00000000, 0x0C0D0E0F, 0x14151617 };
static const Vector4Int vPermCoeff_row4_block0_1 = { 0x08090A0B, 0x10111213, 0x00000000, 0x00000000 };
static const Vector4Int vPermCoeff_row4_block0_2 = { 0x00000000, 0x00000000, 0x04050607, 0x1C1D1E1F };
static const Vector4Int vPermCoeff_row4_block1_1 = { 0x0C0D0E0F, 0x18191A1B, 0x00000000, 0x00000000 };
static const Vector4Int vPermCoeff_row4_block1_2 = { 0x00000000, 0x00000000, 0x08090A0B, 0x14151617 };
static const Vector4Int vPermCoeff_row5_block0_1 = { 0x0C0D0E0F, 0x18191A1B, 0x00000000, 0x00000000 };
static const Vector4Int vPermCoeff_row5_block0_2 = { 0x00000000, 0x00000000, 0x08090A0B, 0x10111213 };
static const Vector4Int vPermCoeff_row5_block1_1 = { 0x04050607, 0x00000000, 0x10111213, 0x18191A1B };
static const Vector4Int vPermCoeff_row5_block1_2 = { 0x00010203, 0x1C1D1E1F, 0x08090A0B, 0x0C0D0E0F };
static const Vector4Int vPermCoeff_row6_block0_1 = { 0x0C0D0E0F, 0x14151617, 0x00000000, 0x00000000 };
static const Vector4Int vPermCoeff_row6_block0_2 = { 0x00000000, 0x00000000, 0x04050607, 0x10111213 };
static const Vector4Int vPermCoeff_row6_block1_1 = { 0x00010203, 0x0C0D0E0F, 0x1C1D1E1F, 0x00000000 };
static const Vector4Int vPermCoeff_row6_block1_2 = { 0x00010203, 0x04050607, 0x08090A0B, 0x18191A1B };
static const Vector4Int vPermCoeff_row7_block0_1 = { 0x00010203, 0x18191A1B, 0x1C1D1E1F, 0x00000000 };
static const Vector4Int vPermCoeff_row7_block0_2 = { 0x00010203, 0x04050607, 0x08090A0B, 0x14151617 };
static const Vector4Int vPermCoeff_row7_block1_1 = { 0x08090A0B, 0x10111213, 0x14151617, 0x1C1D1E1F };

/// Dequantizes four coefficients: words of quantized and dequant factors multiplied as floats.
#define IDCT_DEQUANT(quantized, factors) \
    __vctsxs(__vmulfp(__vcfsx((quantized), 0), (factors)), 0)





















/**
  \brief Dequantizes the 64 coefficients of a block (zigzag order) into the transposed natural order of the
         intermediate data (see the file comment).
  \param dequant_coeffs  The dequantization factors, in zigzag order.
  \param quantized_list  The quantized coefficients, in zigzag order.
  \param DCT_block       The dequantized coefficients (int, 16 vectors).
*/
// 0x83CD9248
__forceinline void dequant_slow_Xenon(float *__restrict dequant_coeffs, INT16 *__restrict quantized_list,
                                      int *__restrict DCT_block)
{
    __vector4 *factors = (__vector4 *)dequant_coeffs;
    __vector4 *quantized = (__vector4 *)quantized_list;
    __vector4 *out = (__vector4 *)DCT_block;
    __vector4 in;
    __vector4 q0, q1, q2, q3, q4, q5, q6, q7, q8, q9, q10, q11, q12, q13, q14, q15;

    __dcbz128(0, DCT_block);
    __dcbz128(128, DCT_block);

    assert(((long)dequant_coeffs & (128-1)) == 0);
    assert(((long)quantized_list & (128-1)) == 0);
    assert(((long)DCT_block & (128-1)) == 0);

    // qN: coefficients 4 * N .. 4 * N + 3 in zigzag order.
    in = quantized[0];
    q0 = IDCT_DEQUANT(__vupkhsh(in), factors[0]);
    q1 = IDCT_DEQUANT(__vupklsh(in), factors[1]);
    in = quantized[1];
    q2 = IDCT_DEQUANT(__vupkhsh(in), factors[2]);
    q3 = IDCT_DEQUANT(__vupklsh(in), factors[3]);
    in = quantized[2];
    q4 = IDCT_DEQUANT(__vupkhsh(in), factors[4]);
    q5 = IDCT_DEQUANT(__vupklsh(in), factors[5]);
    in = quantized[3];
    q6 = IDCT_DEQUANT(__vupkhsh(in), factors[6]);
    q7 = IDCT_DEQUANT(__vupklsh(in), factors[7]);
    in = quantized[4];
    q8 = IDCT_DEQUANT(__vupkhsh(in), factors[8]);
    q9 = IDCT_DEQUANT(__vupklsh(in), factors[9]);
    in = quantized[5];
    q10 = IDCT_DEQUANT(__vupkhsh(in), factors[10]);
    q11 = IDCT_DEQUANT(__vupklsh(in), factors[11]);
    in = quantized[6];
    q12 = IDCT_DEQUANT(__vupkhsh(in), factors[12]);
    q13 = IDCT_DEQUANT(__vupklsh(in), factors[13]);
    in = quantized[7];
    q14 = IDCT_DEQUANT(__vupkhsh(in), factors[14]);
    q15 = IDCT_DEQUANT(__vupklsh(in), factors[15]);

    out[0] = __vperm(q0, q2, vPermCoeff_row0_block0_1.mVec);
    out[1] = __vperm(__vperm(q2, q5, vPermCoeff_row0_block1_1.mVec), q8, vPermCoeff_row0_block1_2.mVec);
    out[2] = __vperm(__vperm(q0, q2, vPermCoeff_row1_block0_1.mVec), q1, vPermCoeff_row1_block0_2.mVec);
    out[3] = __vperm(__vperm(q4, q5, vPermCoeff_row1_block1_1.mVec), __vperm(q8, q9, vPermCoeff_row1_block1_2.mVec),
                     vPermCoeff_01_67.mVec);
    out[4] = __vperm(__vperm(q1, q3, vPermCoeff_row2_block0_1.mVec), q4, vPermCoeff_row2_block0_2.mVec);
    out[5] = __vperm(__vperm(q5, q8, vPermCoeff_row2_block1_1.mVec), __vperm(q9, q12, vPermCoeff_row2_block1_2.mVec),
                     vPermCoeff_01_67.mVec);
    out[6] = __vperm(__vperm(q1, q3, vPermCoeff_row3_block0_1.mVec), __vperm(q4, q6, vPermCoeff_row3_block0_2.mVec),
                     vPermCoeff_01_67.mVec);
    out[7] = __vperm(__vperm(q8, q9, vPermCoeff_row3_block1_1.mVec), __vperm(q11, q12, vPermCoeff_row3_block1_2.mVec),
                     vPermCoeff_01_67.mVec);
    out[8] = __vperm(__vperm(q3, q4, vPermCoeff_row4_block0_1.mVec), __vperm(q6, q7, vPermCoeff_row4_block0_2.mVec),
                     vPermCoeff_01_67.mVec);
    out[9] = __vperm(__vperm(q9, q11, vPermCoeff_row4_block1_1.mVec), __vperm(q12, q14, vPermCoeff_row4_block1_2.mVec),
                     vPermCoeff_01_67.mVec);
    out[10] = __vperm(__vperm(q3, q6, vPermCoeff_row5_block0_1.mVec), __vperm(q7, q10, vPermCoeff_row5_block0_2.mVec),
                      vPermCoeff_01_67.mVec);
    out[11] = __vperm(__vperm(q11, q14, vPermCoeff_row5_block1_1.mVec), q12, vPermCoeff_row5_block1_2.mVec);
    out[12] = __vperm(__vperm(q6, q7, vPermCoeff_row6_block0_1.mVec), __vperm(q10, q11, vPermCoeff_row6_block0_2.mVec),
                      vPermCoeff_01_67.mVec);
    out[13] = __vperm(__vperm(q13, q14, vPermCoeff_row6_block1_1.mVec), q15, vPermCoeff_row6_block1_2.mVec);
    out[14] = __vperm(__vperm(q7, q10, vPermCoeff_row7_block0_1.mVec), q13, vPermCoeff_row7_block0_2.mVec);
    out[15] = __vperm(q13, q15, vPermCoeff_row7_block1_1.mVec);
}

/// Transposes the 4x4 block of words in vectors 0, 2, 4, 6 of src into vectors 0, 2, 4, 6 of dst (an 8x8 matrix of
/// int is 16 vectors, two per row).
#define TRANSPOSE_4X4(src, dst)                                                     {                                                                                   __vector4 t0 = __vmrghw((src)[0], (src)[2]);                                    __vector4 t1 = __vmrglw((src)[0], (src)[2]);                                    __vector4 t2 = __vmrghw((src)[4], (src)[6]);                                    __vector4 t3 = __vmrglw((src)[4], (src)[6]);                                    (dst)[0] = __vperm(t0, t2, vPermIndex1.mVec);                                   (dst)[2] = __vperm(t0, t2, vPermIndex2.mVec);                                   (dst)[4] = __vperm(t1, t3, vPermIndex1.mVec);                                   (dst)[6] = __vperm(t1, t3, vPermIndex2.mVec);                               }

/**
  \brief Transposes an 8x8 matrix of int (16 vectors, two per row).
  \param src  The matrix.
  \param dst  Its transpose (another buffer).
*/
// 0x83CD9748
__forceinline void Matrix_Transpose(int *__restrict src, int *__restrict dst)
{
    __vector4 *in = (__vector4 *)src;
    __vector4 *out = (__vector4 *)dst;

    TRANSPOSE_4X4(in, out);             // rows 0-3, columns 0-3
    TRANSPOSE_4X4(in + 1, out + 8);     // rows 0-3, columns 4-7 into rows 4-7, columns 0-3
    TRANSPOSE_4X4(in + 8, out + 1);     // rows 4-7, columns 0-3 into rows 0-3, columns 4-7
    TRANSPOSE_4X4(in + 9, out + 9);     // rows 4-7, columns 4-7
}

/// (x * c) >> 16 on four words: c and x converted to float for the multiply (VMX has no 32-bit integer multiply).
#define IDCT_MUL(c, x) \
    __vsraw(__vctsxs(__vmulfp(__vcfsx((c).mVec, 0), __vcfsx((x), 0)), 0), vConst16.mVec)

/// One pass of the 8-point IDCT (idctpart.c's IDctSlow loop body) on vectors h, h + 2, ..., h + 14 of ip, four
/// rows or columns at once, written to the same vectors of op; the second pass (Final) rounds and shifts by 4.
#define IDCT_PASS(ip, op, h, Final)                                             \
    {                                                                           \
        __vector4 _A, _B, _C, _D, _Ad, _Bd, _Cd, _Dd, _E, _F, _G, _H;           \
        __vector4 _Ed, _Gd, _Add, _Bdd, _Fd, _Hd;                               \
                                                                                \
        _A = __vaddsws(IDCT_MUL(vC1S7, ip[h + 2]), IDCT_MUL(vC7S1, ip[h + 14]));    \
        _B = __vsubsws(IDCT_MUL(vC7S1, ip[h + 2]), IDCT_MUL(vC1S7, ip[h + 14]));    \
        _C = __vaddsws(IDCT_MUL(vC3S5, ip[h + 6]), IDCT_MUL(vC5S3, ip[h + 10]));    \
        _D = __vsubsws(IDCT_MUL(vC3S5, ip[h + 10]), IDCT_MUL(vC5S3, ip[h + 6]));    \
                                                                                \
        _Ad = IDCT_MUL(vC4S4, __vsubsws(_A, _C));                               \
        _Bd = IDCT_MUL(vC4S4, __vsubsws(_B, _D));                               \
        _Cd = __vaddsws(_A, _C);                                                \
        _Dd = __vaddsws(_B, _D);                                                \
                                                                                \
        _E = IDCT_MUL(vC4S4, __vaddsws(ip[h + 0], ip[h + 8]));                  \
        _F = IDCT_MUL(vC4S4, __vsubsws(ip[h + 0], ip[h + 8]));                  \
        _G = __vaddsws(IDCT_MUL(vC2S6, ip[h + 4]), IDCT_MUL(vC6S2, ip[h + 12]));    \
        _H = __vsubsws(IDCT_MUL(vC6S2, ip[h + 4]), IDCT_MUL(vC2S6, ip[h + 12]));    \
                                                                                \
        _Ed = __vsubsws(_E, _G);                                                \
        _Gd = __vaddsws(_E, _G);                                                \
        _Add = __vaddsws(_F, _Ad);                                              \
        _Bdd = __vsubsws(_Bd, _H);                                              \
        _Fd = __vsubsws(_F, _Ad);                                               \
        _Hd = __vaddsws(_Bd, _H);                                               \
                                                                                \
        IDCT_STORE(op, h, Final);                                               \
    }

/// The second half of a pass, shared with IDct10_Xenon: rounds and shifts when Final, then writes the 8 outputs.
#define IDCT_STORE(op, h, Final)                                                \
    if (Final)                                                                  \
    {                                                                           \
        _Gd = __vaddsws(_Gd, vIDCTAdjust.mVec);                                 \
        _Add = __vaddsws(_Add, vIDCTAdjust.mVec);                               \
        _Ed = __vaddsws(_Ed, vIDCTAdjust.mVec);                                 \
        _Fd = __vaddsws(_Fd, vIDCTAdjust.mVec);                                 \
                                                                                \
        op[h + 0] = __vsraw(__vaddsws(_Gd, _Cd), vConst4.mVec);                 \
        op[h + 14] = __vsraw(__vsubsws(_Gd, _Cd), vConst4.mVec);                \
        op[h + 2] = __vsraw(__vaddsws(_Add, _Hd), vConst4.mVec);                \
        op[h + 4] = __vsraw(__vsubsws(_Add, _Hd), vConst4.mVec);                \
        op[h + 6] = __vsraw(__vaddsws(_Ed, _Dd), vConst4.mVec);                 \
        op[h + 8] = __vsraw(__vsubsws(_Ed, _Dd), vConst4.mVec);                 \
        op[h + 10] = __vsraw(__vaddsws(_Fd, _Bdd), vConst4.mVec);               \
        op[h + 12] = __vsraw(__vsubsws(_Fd, _Bdd), vConst4.mVec);               \
    }                                                                           \
    else                                                                        \
    {                                                                           \
        op[h + 0] = __vaddsws(_Gd, _Cd);                                        \
        op[h + 14] = __vsubsws(_Gd, _Cd);                                       \
        op[h + 2] = __vaddsws(_Add, _Hd);                                       \
        op[h + 4] = __vsubsws(_Add, _Hd);                                       \
        op[h + 6] = __vaddsws(_Ed, _Dd);                                        \
        op[h + 8] = __vsubsws(_Ed, _Dd);                                        \
        op[h + 10] = __vaddsws(_Fd, _Bdd);                                      \
        op[h + 12] = __vsubsws(_Fd, _Bdd);                                      \
    }









































/**
  \brief Inverse DCT of a block: dequantization, the transform of the rows, a transpose, the transform of the
         columns with rounding, packed to 16 bits.
  \param InputData    The quantized coefficients, in zigzag order.
  \param QuantMatrix  The dequantization factors, in zigzag order.
  \param OutputData   The 64 reconstructed values.
  \param ip           Intermediate data: 128 ints, 128-byte aligned (PB_INSTANCE::tempAlignedBuffer).
*/
// 0x83CD9970
__forceinline void IDctSlow_Xenon(INT16 *__restrict InputData, float *__restrict QuantMatrix,
                                  INT16 *__restrict OutputData, int *__restrict ip)
{
    __vector4 *rows = (__vector4 *)ip;
    __vector4 *columns = (__vector4 *)(ip + 64);
    __vector4 *op = (__vector4 *)OutputData;

    assert(((long)InputData & (16-1)) == 0);
    assert(((long)QuantMatrix & (16-1)) == 0);
    assert(((long)OutputData & (16-1)) == 0);
    assert(((long)ip & (128-1)) == 0);

    dequant_slow_Xenon(QuantMatrix, InputData, ip);

    // Rows 0-3, then 4-7.
    IDCT_PASS(rows, rows, 0, 0);
    IDCT_PASS(rows, rows, 1, 0);

    Matrix_Transpose(ip, ip + 64);

    // Columns 0-3, then 4-7, rounded.
    IDCT_PASS(columns, columns, 0, 1);
    IDCT_PASS(columns, columns, 1, 1);

    op[0] = __vpkswss(columns[0], columns[1]);
    op[1] = __vpkswss(columns[2], columns[3]);
    op[2] = __vpkswss(columns[4], columns[5]);
    op[3] = __vpkswss(columns[6], columns[7]);
    op[4] = __vpkswss(columns[8], columns[9]);
    op[5] = __vpkswss(columns[10], columns[11]);
    op[6] = __vpkswss(columns[12], columns[13]);
    op[7] = __vpkswss(columns[14], columns[15]);
}

/// One pass of the IDCT for blocks with only the first 10 coefficients (idctpart.c's IDct10 loop body): elements 4
/// to 7 of each row or column are zero.
#define IDCT10_PASS(ip, op, h, Final)                                           \
    {                                                                           \
        __vector4 _A, _B, _C, _D, _Ad, _Bd, _Cd, _Dd, _E, _F, _G, _H;           \
        __vector4 _Ed, _Gd, _Add, _Bdd, _Fd, _Hd;                               \
                                                                                \
        _A = IDCT_MUL(vC1S7, ip[h + 2]);                                        \
        _B = IDCT_MUL(vC7S1, ip[h + 2]);                                        \
        _C = IDCT_MUL(vC3S5, ip[h + 6]);                                        \
        _D = IDCT_MUL(vC5S3, ip[h + 6]);    /* minus idctpart.c's _D */         \
                                                                                \
        _Ad = IDCT_MUL(vC4S4, __vsubsws(_A, _C));                               \
        _Bd = IDCT_MUL(vC4S4, __vaddsws(_B, _D));                               \
        _Cd = __vaddsws(_A, _C);                                                \
        _Dd = __vsubsws(_B, _D);                                                \
                                                                                \
        _E = IDCT_MUL(vC4S4, ip[h + 0]);                                        \
        _F = _E;                                                                \
        _G = IDCT_MUL(vC2S6, ip[h + 4]);                                        \
        _H = IDCT_MUL(vC6S2, ip[h + 4]);                                        \
                                                                                \
        _Ed = __vsubsws(_E, _G);                                                \
        _Gd = __vaddsws(_E, _G);                                                \
        _Add = __vaddsws(_F, _Ad);                                              \
        _Bdd = __vsubsws(_Bd, _H);                                              \
        _Fd = __vsubsws(_F, _Ad);                                               \
        _Hd = __vaddsws(_Bd, _H);                                               \
                                                                                \
        IDCT_STORE(op, h, Final);                                               \
    }






































































































































































/**
  \brief Dequantizes the first 12 coefficients of a block (zigzag order) into the transposed natural order of the
         intermediate data, rows 0-3, columns 0-3 only (the first 10 coefficients lie there). The words the gathers
         leave over in vectors 4 and 6 are not cleared: they repeat the top byte of coefficient 4.
  \param dequant_coeffs  The dequantization factors, in zigzag order.
  \param quantized_list  The quantized coefficients, in zigzag order.
  \param DCT_block       The dequantized coefficients (int, 16 vectors).
*/
// 0x83CDA8C0
__forceinline void dequant_10_Xenon(float *__restrict dequant_coeffs, INT16 *__restrict quantized_list,
                                    int *__restrict DCT_block)
{
    __vector4 *factors = (__vector4 *)dequant_coeffs;
    __vector4 *quantized = (__vector4 *)quantized_list;
    __vector4 *out = (__vector4 *)DCT_block;
    __vector4 q0, q1, q2;

    __dcbz128(0, DCT_block);
    __dcbz128(128, DCT_block);

    assert(((long)dequant_coeffs & (128-1)) == 0);
    assert(((long)quantized_list & (128-1)) == 0);
    assert(((long)DCT_block & (128-1)) == 0);

    q0 = IDCT_DEQUANT(__vupkhsh(quantized[0]), factors[0]);
    q1 = IDCT_DEQUANT(__vupklsh(quantized[0]), factors[1]);
    q2 = IDCT_DEQUANT(__vupkhsh(quantized[1]), factors[2]);

    out[4] = __vperm(q1, vZero_IDCT.mVec, vPermCoeff_row2_block0_1.mVec);
    out[6] = __vperm(q1, vZero_IDCT.mVec, vPermCoeff_row3_block0_1.mVec);
    out[0] = __vperm(q0, q2, vPermCoeff_row0_block0_1.mVec);
    out[2] = __vperm(__vperm(q0, q2, vPermCoeff_row1_block0_1.mVec), q1, vPermCoeff_row1_block0_2.mVec);
}

/**
  \brief Transposes the left half (columns 0-3) of an 8x8 matrix of int into the top half of another: all that is
         nonzero after the first pass of the 10-coefficient IDCT.
  \param src  The matrix.
  \param dst  Its transpose (rows 0-3).
*/
// 0x83CDA800
__forceinline void Matrix_Transpose_IDCT10(int *__restrict src, int *__restrict dst)
{
    __vector4 *in = (__vector4 *)src;
    __vector4 *out = (__vector4 *)dst;

    TRANSPOSE_4X4(in, out);             // rows 0-3, columns 0-3
    TRANSPOSE_4X4(in + 8, out + 1);     // rows 4-7, columns 0-3 into rows 0-3, columns 4-7
}































/**
  \brief Inverse DCT of a block whose only nonzero coefficients are the first 10 in zigzag order (rows 0-3, columns
         0-3): dequantization, the transform of rows 0-3, a transpose, the transform of the columns with rounding,
         packed to 16 bits.
  \param InputData    The quantized coefficients, in zigzag order.
  \param QuantMatrix  The dequantization factors, in zigzag order.
  \param OutputData   The 64 reconstructed values.
  \param ip           Intermediate data: 128 ints, 128-byte aligned (PB_INSTANCE::tempAlignedBuffer).
*/
// 0x83CDAA08
__forceinline void IDct10_Xenon(INT16 *__restrict InputData, float *__restrict QuantMatrix,
                                INT16 *__restrict OutputData, int *__restrict ip)
{
    __vector4 *rows = (__vector4 *)ip;
    __vector4 *columns = (__vector4 *)(ip + 64);
    __vector4 *op = (__vector4 *)OutputData;

    assert(((long)InputData & (16-1)) == 0);
    assert(((long)QuantMatrix & (16-1)) == 0);
    assert(((long)OutputData & (16-1)) == 0);

    dequant_10_Xenon(QuantMatrix, InputData, ip);

    IDCT10_PASS(rows, rows, 0, 0);

    Matrix_Transpose_IDCT10(ip, ip + 64);

    IDCT10_PASS(columns, columns, 0, 1);
    IDCT10_PASS(columns, columns, 1, 1);

    op[0] = __vpkswss(columns[0], columns[1]);
    op[1] = __vpkswss(columns[2], columns[3]);
    op[2] = __vpkswss(columns[4], columns[5]);
    op[3] = __vpkswss(columns[6], columns[7]);
    op[4] = __vpkswss(columns[8], columns[9]);
    op[5] = __vpkswss(columns[10], columns[11]);
    op[6] = __vpkswss(columns[12], columns[13]);
    op[7] = __vpkswss(columns[14], columns[15]);
}



































































































































/**
  \brief Inverse DCT of a block with only a DC coefficient: every output value is the dequantized DC, rounded by
         1/32.
  \param InputData    The quantized coefficients (only the first is used).
  \param QuantMatrix  The dequantization factors (only the first is used).
  \param OutputData   The 64 reconstructed values.
*/
// 0x83CDB0E0
__forceinline void IDct1_Xenon(INT16 *__restrict InputData, INT16 *QuantMatrix, INT16 *__restrict OutputData)
{
    __vector4 *op = (__vector4 *)OutputData;
    __vector4 dc;

    assert(((long)InputData & (128-1)) == 0);
    assert(((long)OutputData & (128-1)) == 0);

    dc = __vmulfp(__vcfsx(__vupkhsh(*(__vector4 *)InputData), 0), __vcfsx(__vupkhsh(*(__vector4 *)QuantMatrix), 0));
    dc = __vsraw(__vaddsws(__vctsxs(dc, 0), vConst15.mVec), vConst5.mVec);
    dc = __vspltw(dc, 0);
    dc = __vpkswss(dc, dc);

    op[0] = dc;
    op[1] = dc;
    op[2] = dc;
    op[3] = dc;
    op[4] = dc;
    op[5] = dc;
    op[6] = dc;
    op[7] = dc;
}

#endif // VP6_XENONIDCT_INL
