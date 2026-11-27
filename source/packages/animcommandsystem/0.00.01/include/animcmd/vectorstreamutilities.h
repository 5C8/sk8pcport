// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Vector streams: transforming indexed vectors through a matrix, four at a time, and storing them
/// through a "put" functor that converts them (float4, half4 or packed 11:11:10).

#ifndef ANIMCMD_VECTORSTREAMUTILITIES_H
#define ANIMCMD_VECTORSTREAMUTILITIES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animcmd/vectorutilities_xenon.h"

/// Put functor that stores four vectors as packed 11:11:10 normalized words, one word per destination;
/// holds the packing constants.
struct vec_put_11_11_10_quartet
{
    __vector4 shifts;
    __vector4 masks;
    __vector4 scales;
    __vector4 offsets;

    // 0x82F486F0
    vec_put_11_11_10_quartet()
    {
        vec_pack_fp_constants_norm_11_11_10(shifts, masks, scales, offsets);
    }

    // 0x82F48768
    void operator()(unsigned int count, __vector4 src0, __vector4 src1, __vector4 src2, __vector4 src3, void *dst0, void *dst1, void *dst2, void *dst3)
    {
        // Bit field i of every word comes from srci (vec_pack_fp_s32 packs element-wise); word i goes
        // to dsti.
        __vector4 packed = vec_pack_fp_s32(src0, src1, src2, src3, shifts, masks, scales, offsets);
        vec_put_word(packed, 0, dst0, 0);
        vec_put_word(packed, 1, dst1, 0);
        vec_put_word(packed, 2, dst2, 0);
        vec_put_word(packed, 3, dst3, 0);
    }
};

/// Put functor that stores four vectors as they are (16 bytes each).
struct vec_put_float4_quartet
{
    __vector4 zero;

    // 0x82F485F8
    vec_put_float4_quartet()
    {
        zero = __vspltisw(0);
    }

    // 0x82F48608
    void operator()(unsigned int count, __vector4 src0, __vector4 src1, __vector4 src2, __vector4 src3, void *dst0, void *dst1, void *dst2, void *dst3)
    {
        vec_put_qword(src0, 0, dst0, 0);
        vec_put_qword(src1, 1, dst1, 0);
        vec_put_qword(src2, 2, dst2, 0);
        vec_put_qword(src3, 3, dst3, 0);
    }
};

/// Put functor that stores four vectors as four half floats each (8 bytes per destination).
struct vec_put_half4_quartet
{
    __vector4 zero;

    // 0x82F48628
    vec_put_half4_quartet()
    {
        zero = __vspltisw(0);
    }

    // 0x82F48638
    void operator()(unsigned int count, __vector4 src0, __vector4 src1, __vector4 src2, __vector4 src3, void *dst0, void *dst1, void *dst2, void *dst3)
    {
        // Two vectors per register: the first to the high doubleword, the second to the low one. The
        // two inserts write all four words, so the starting value does not matter (the binary leaves
        // the first register uninitialized and starts the second from zero).
        __vector4 packed01 = __vpkd3d(zero, src0, VPACK_FLOAT16_4, VPACK_64HI, 2);
        __vector4 packed23 = __vpkd3d(zero, src2, VPACK_FLOAT16_4, VPACK_64HI, 2);
        packed01 = __vpkd3d(packed01, src1, VPACK_FLOAT16_4, VPACK_64LO, 0);
        packed23 = __vpkd3d(packed23, src3, VPACK_FLOAT16_4, VPACK_64LO, 0);
#if !defined(EA_PLATFORM_XENON)
        // PC: half4 vertex elements are four little-endian uint16 (swap unit 2,
        // docs/design_render_pc.md 2.3); the word image holds each pair high half first.
        packed01 = sk8_vmx_halves(packed01);
        packed23 = sk8_vmx_halves(packed23);
#endif
        vec_put_dword(packed01, 0, dst0, 0);
        vec_put_dword(packed01, 1, dst1, 0);
        vec_put_dword(packed23, 0, dst2, 0);
        vec_put_dword(packed23, 1, dst3, 0);
    }
};

/**
  \brief Transforms count vectors through a matrix and stores them through a put functor, four at a
         time: vector i is read from src + srcidx[i] * srcstride, transformed as a point (x * row 0 +
         y * row 1 + z * row 2 + row 3) and stored at dst + i * dststride.
  \param count      Number of vectors.
  \param srcidx     Index of each vector in the source stream.
  \param mat        The matrix: four 16-byte rows.
  \param src        Source stream (16-byte aligned vectors).
  \param srcstride  Bytes between source vectors.
  \param dst        Destination stream.
  \param dststride  Bytes between destination elements.
  \param functor    Converts and stores four vectors (a vec_put_*_quartet).
*/
// 0x82F4A1B8: vec_transformconvertquadwordstream_srcindexed<vec_put_float4_quartet, unsigned short>
// 0x82F4A460: vec_transformconvertquadwordstream_srcindexed<vec_put_half4_quartet, unsigned short>
// 0x82F4A8E0: vec_transformconvertquadwordstream_srcindexed<ROPA::vec_put_short4_clamped_quartet, unsigned short>
// 0x82F4AE90: vec_transformconvertquadwordstream_srcindexed<vec_put_11_11_10_quartet, unsigned short>
template <typename Functor, typename IndexType>
void vec_transformconvertquadwordstream_srcindexed(unsigned int count, IndexType *srcidx, void *mat, void *src, unsigned int srcstride, void *dst, unsigned int dststride, Functor functor)
{
    __dcbt(0, srcidx);
    const __vector4 *rows = (const __vector4 *)mat;
    __vector4 xrow = rows[0];
    __vector4 yrow = rows[1];
    __vector4 zrow = rows[2];
    __vector4 wrow = rows[3];
    const char *srcbytes = (const char *)src;
    char *dstbytes = (char *)dst;

    unsigned int quads = count >> 2;
    for (unsigned int quad = 0; quad < quads; ++quad)
    {
        __dcbt(128, srcidx);
        __vector4 v0 = vec_transform_point(*(const __vector4 *)(srcbytes + *srcidx++ * srcstride), xrow, yrow, zrow, wrow);
        __vector4 v1 = vec_transform_point(*(const __vector4 *)(srcbytes + *srcidx++ * srcstride), xrow, yrow, zrow, wrow);
        __vector4 v2 = vec_transform_point(*(const __vector4 *)(srcbytes + *srcidx++ * srcstride), xrow, yrow, zrow, wrow);
        __vector4 v3 = vec_transform_point(*(const __vector4 *)(srcbytes + *srcidx++ * srcstride), xrow, yrow, zrow, wrow);
        char *dst0 = dstbytes;
        dstbytes += dststride;
        char *dst1 = dstbytes;
        dstbytes += dststride;
        char *dst2 = dstbytes;
        dstbytes += dststride;
        char *dst3 = dstbytes;
        dstbytes += dststride;
        functor(4, v0, v1, v2, v3, dst0, dst1, dst2, dst3);
    }

    // The last one to three vectors, without branches: an element that does not exist takes the
    // first element's index and destination (and the fourth always repeats the first).
    // _CountLeadingZeros(x) >> 5 is 1 only for x == 0. mask1 is all ones when a second element
    // exists; mask2, meant to be all ones when a third exists, is built with && and so is 1 for three
    // elements (the binary's code, kept: the third element's index and destination then mix bits of
    // the first's).
    unsigned int remaining = count - quads * 4;
    if (remaining != 0)
    {
        unsigned int mask1 = (_CountLeadingZeros(remaining - 1) >> 5) - 1;
        unsigned int mask2 = ((_CountLeadingZeros(remaining - 2) >> 5) - 1) && mask1;
        unsigned int index0 = srcidx[0];
        unsigned int index1 = (srcidx[1] & mask1) | (index0 & ~mask1);
        unsigned int index2 = (srcidx[2] & mask2) | (index0 & ~mask2);
        __vector4 v0 = vec_transform_point(*(const __vector4 *)(srcbytes + index0 * srcstride), xrow, yrow, zrow, wrow);
        __vector4 v1 = vec_transform_point(*(const __vector4 *)(srcbytes + index1 * srcstride), xrow, yrow, zrow, wrow);
        __vector4 v2 = vec_transform_point(*(const __vector4 *)(srcbytes + index2 * srcstride), xrow, yrow, zrow, wrow);
        char *next1 = dstbytes + dststride;
        char *next2 = next1 + dststride;
        char *dst1 = (char *)(((unsigned int)next1 & mask1) | ((unsigned int)dstbytes & ~mask1));
        char *dst2 = (char *)(((unsigned int)next2 & mask2) | ((unsigned int)dstbytes & ~mask2));
        functor(remaining, v0, v1, v2, v0, dstbytes, dst1, dst2, dstbytes);
    }
}

#include <xtl.h>  // __vector4

/// game types.
struct vec_put_short4_quartet
{
    __vector4 zero;

    vec_put_short4_quartet();

    void operator()(unsigned int, __vector4, __vector4, __vector4, __vector4, void *, void *, void *, void *);
};

#endif // ANIMCMD_VECTORSTREAMUTILITIES_H
