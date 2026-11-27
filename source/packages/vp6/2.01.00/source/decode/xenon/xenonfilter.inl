// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 decoder's sub-pixel prediction filters on Xenon (VMX): the bilinear filter of an 8x8 block between a
/// reference pixel and its right, lower or diagonal neighbors, in floats. Included by criticalpath.c.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (the binary's __FILE__
/// names it; the asserts sit on the lines the binary passes; parameter names are Skate 2's). Map flags:
/// FilterBlock2dBil_FirstPass_Xenon and FilterBlock1dBilV_Xenon are out of line (`f`); FilterBlock2dBil_SecondPass_Xenon,
/// FilterBlock2dBil_Xenon and FilterBlock1dBilH_Xenon are inline and inlined into FilterBlock_Xenon (__forceinline);
/// FilterBlock_Xenon is inline but called (plain inline). PixelStep and OutputWidth are not read where the code
/// assumes them (horizontal step 1, width 8).
///
/// A filter is a VFLOAT_2 (BilinearFilters_V): the weights of the pixel and of its neighbor, out of 1. A row of 8
/// pixels is loaded unaligned (lvlx/lvrx), its bytes zero-extended to words (vPerm0 .. vPerm2 with vZero) and
/// converted to float; output = pixel * weight0 + 0.5 + neighbor * weight1, truncated.

#ifndef VP6_XENONFILTER_INL
#define VP6_XENONFILTER_INL

#include <assert.h>
#include <ppcintrinsics.h>
#include <vectorintrinsics.h>

#include "vp6/type_aliases.h"

/// The bilinear filters of the eight 1/8-pixel positions: the weights of the pixel and of its neighbor.
VFLOAT_2 BilinearFilters_V[8] =
{
    { 1.0f, 0.0f },
    { 0.875f, 0.125f },
    { 0.75f, 0.25f },
    { 0.625f, 0.375f },
    { 0.5f, 0.5f },
    { 0.375f, 0.625f },
    { 0.25f, 0.75f },
    { 0.125f, 0.875f }
};

/// 16 bytes from an address of any alignment.
#define LOAD_UNALIGNED(Ptr) \
    __vor(__lvlx(Ptr, 0), __lvrx(Ptr, 16))

/// Bytes 0-3, 4-7 and 8 of a vector zero-extended to words, as floats.
#define PIXELS_0_3(Bytes)   __vcfux(__vperm(vZero.mVec, Bytes, vPerm0.mVec), 0)
#define PIXELS_4_7(Bytes)   __vcfux(__vperm(vZero.mVec, Bytes, vPerm1.mVec), 0)
#define PIXELS_8(Bytes)     __vcfux(__vperm(vZero.mVec, Bytes, vPerm2.mVec), 0)

/// Pixel * Weight0 + 0.5 + Neighbor * Weight1 (four floats).
#define BILINEAR(Pixel, Neighbor, Weight0, Weight1) \
    __vmaddfp(Neighbor, Weight1, __vmaddfp(Pixel, Weight0, vHalf))












































































/**
  \brief First pass of the 2D bilinear filter: filters rows of 8 pixels horizontally into floats.
  \param SrcPtr            The first source pixel.
  \param OutputPtr         The filtered rows: 8 floats each (16-byte aligned).
  \param SrcPixelsPerLine  The source stride (a multiple of 16).
  \param PixelStep         The neighbor's offset (1; not read).
  \param OutputHeight      Rows to filter.
  \param OutputWidth       Pixels per row (8; not read).
  \param Filter            The filter (a VFLOAT_2, 16-byte aligned).
*/
// 0x83CD88D8
void FilterBlock2dBil_FirstPass_Xenon(UINT8 *__restrict SrcPtr, INT32 *__restrict OutputPtr, UINT32 SrcPixelsPerLine,
                                      UINT32 PixelStep, UINT32 OutputHeight, UINT32 OutputWidth,
                                      INT32 *__restrict Filter)
{
    __vector4 *Output = (__vector4 *)OutputPtr;
    __vector4 Weight0;
    __vector4 Weight1;
    __vector4 Bytes;
    __vector4 Pixels0;
    __vector4 Pixels4;
    __vector4 Pixel8;
    UINT32 i;

    assert(((long)OutputPtr & (16-1)) == 0);
    assert(((long)Filter & (16-1)) == 0);

    // Every row has the same position in its 16-byte line.
    assert((SrcPixelsPerLine & (16-1)) == 0);

    Weight0 = __vspltw(*(__vector4 *)Filter, 0);
    Weight1 = __vspltw(*(__vector4 *)Filter, 1);

    for (i = 0; i < OutputHeight; i++)
    {
        Bytes = LOAD_UNALIGNED(SrcPtr);
        SrcPtr += SrcPixelsPerLine;

        Pixels0 = PIXELS_0_3(Bytes);
        Pixels4 = PIXELS_4_7(Bytes);
        Pixel8 = PIXELS_8(Bytes);

        // The neighbors are the pixels one word further: vsldoi by 4 bytes.
        Output[0] = __vrfiz(BILINEAR(Pixels0, __vsldoi(Pixels0, Pixels4, 4), Weight0, Weight1));
        Output[1] = __vrfiz(BILINEAR(Pixels4, __vsldoi(Pixels4, Pixel8, 4), Weight0, Weight1));
        Output += 2;
    }
}
















































































/**
  \brief Second pass of the 2D bilinear filter: filters the first pass's rows vertically into 16-bit pixels.
  \param SrcPtr            The first pass's rows (8 floats each, 16-byte aligned).
  \param OutputPtr         The filtered block: 8 UINT16 per row (16-byte aligned).
  \param SrcPixelsPerLine  The first pass's stride (8).
  \param PixelStep         The neighbor's offset (8: the next row).
  \param OutputHeight      Rows to filter.
  \param OutputWidth       Values per row (8; not read).
  \param Filter            The filter (a VFLOAT_2, 16-byte aligned).
*/
// 0x83CD8A10
__forceinline void FilterBlock2dBil_SecondPass_Xenon(INT32 *__restrict SrcPtr, UINT16 *__restrict OutputPtr,
                                                     UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                                                     UINT32 OutputHeight, UINT32 OutputWidth,
                                                     INT32 *__restrict Filter)
{
    __vector4 *Output = (__vector4 *)OutputPtr;
    __vector4 Weight0;
    __vector4 Weight1;
    __vector4 *Src;
    __vector4 *Neighbor;
    UINT32 i;

    assert(((long)SrcPtr & (16-1)) == 0);
    assert(((long)OutputPtr & (16-1)) == 0);
    assert(((long)Filter & (16-1)) == 0);

    Weight0 = __vspltw(*(__vector4 *)Filter, 0);
    Weight1 = __vspltw(*(__vector4 *)Filter, 1);

    for (i = 0; i < OutputHeight; i++)
    {
        Src = (__vector4 *)SrcPtr;
        Neighbor = (__vector4 *)(SrcPtr + PixelStep);
        SrcPtr += SrcPixelsPerLine;

        *Output++ = __vpkuwus(__vctuxs(BILINEAR(Src[0], Neighbor[0], Weight0, Weight1), 0),
                              __vctuxs(BILINEAR(Src[1], Neighbor[1], Weight0, Weight1), 0));
    }
}

/**
  \brief 2D bilinear filter of an 8x8 block: 9 rows horizontally, then vertically.
  \param SrcPtr            The first source pixel.
  \param OutputPtr         The filtered block: 8 UINT16 per row (16-byte aligned).
  \param SrcPixelsPerLine  The source stride (a multiple of 16).
  \param HFilter           The horizontal filter.
  \param VFilter           The vertical filter.
  \param TempBuffer        The first pass's rows: 9 x 8 floats (16-byte aligned).
*/
// 0x83CD8B28
__forceinline void FilterBlock2dBil_Xenon(UINT8 *__restrict SrcPtr, UINT16 *__restrict OutputPtr,
                                          UINT32 SrcPixelsPerLine, INT32 *__restrict HFilter,
                                          INT32 *__restrict VFilter, INT32 *__restrict TempBuffer)
{
    FilterBlock2dBil_FirstPass_Xenon(SrcPtr, TempBuffer, SrcPixelsPerLine, 1, 9, 8, HFilter);
    FilterBlock2dBil_SecondPass_Xenon(TempBuffer, OutputPtr, 8, 8, 8, 8, VFilter);
}









































































































/**
  \brief Horizontal bilinear filter of a block into 16-bit pixels.
  \param SrcPtr            The first source pixel.
  \param OutputPtr         The filtered block: 8 UINT16 per row (16-byte aligned).
  \param SrcPixelsPerLine  The source stride (a multiple of 16).
  \param PixelStep         The neighbor's offset (1; not read).
  \param OutputHeight      Rows to filter.
  \param OutputWidth       Pixels per row (8; not read).
  \param Filter            The filter (a VFLOAT_2, 16-byte aligned).
*/
// 0x83CD8C38
__forceinline void FilterBlock1dBilH_Xenon(UINT8 *__restrict SrcPtr, UINT16 *__restrict OutputPtr,
                                           UINT32 SrcPixelsPerLine, UINT32 PixelStep, UINT32 OutputHeight,
                                           UINT32 OutputWidth, INT32 *__restrict Filter)
{
    __vector4 *Output = (__vector4 *)OutputPtr;
    __vector4 Weight0;
    __vector4 Weight1;
    __vector4 Bytes;
    __vector4 Pixels0;
    __vector4 Pixels4;
    __vector4 Pixel8;
    UINT32 i;

    assert(((long)OutputPtr & (16-1)) == 0);
    assert(((long)Filter & (16-1)) == 0);

    // Every row has the same position in its 16-byte line.
    assert((SrcPixelsPerLine & (16-1)) == 0);

    Weight0 = __vspltw(*(__vector4 *)Filter, 0);
    Weight1 = __vspltw(*(__vector4 *)Filter, 1);

    for (i = 0; i < OutputHeight; i++)
    {
        Bytes = LOAD_UNALIGNED(SrcPtr);
        SrcPtr += SrcPixelsPerLine;

        Pixels0 = PIXELS_0_3(Bytes);
        Pixels4 = PIXELS_4_7(Bytes);
        Pixel8 = PIXELS_8(Bytes);

        *Output++ = __vpkuwus(__vctuxs(BILINEAR(Pixels0, __vsldoi(Pixels0, Pixels4, 4), Weight0, Weight1), 0),
                              __vctuxs(BILINEAR(Pixels4, __vsldoi(Pixels4, Pixel8, 4), Weight0, Weight1), 0));
    }
}















































































/**
  \brief Vertical bilinear filter of a block into 16-bit pixels.
  \param SrcPtr            The first source pixel.
  \param OutputPtr         The filtered block: 8 UINT16 per row (16-byte aligned).
  \param SrcPixelsPerLine  The source stride (a multiple of 16).
  \param PixelStep         The neighbor's offset (the stride: the next row).
  \param OutputHeight      Rows to filter.
  \param OutputWidth       Pixels per row (8; not read).
  \param Filter            The filter (a VFLOAT_2, 16-byte aligned).
*/
// 0x83CD8D80
void FilterBlock1dBilV_Xenon(UINT8 *__restrict SrcPtr, UINT16 *__restrict OutputPtr, UINT32 SrcPixelsPerLine,
                             UINT32 PixelStep, UINT32 OutputHeight, UINT32 OutputWidth, INT32 *__restrict Filter)
{
    __vector4 *Output = (__vector4 *)OutputPtr;
    UINT8 *NeighborPtr = SrcPtr + PixelStep;
    __vector4 Weight0;
    __vector4 Weight1;
    __vector4 Bytes;
    __vector4 NeighborBytes;
    UINT32 i;

    assert(((long)OutputPtr & (16-1)) == 0);
    assert(((long)Filter & (16-1)) == 0);

    // Every row has the same position in its 16-byte line.
    assert((SrcPixelsPerLine & (16-1)) == 0);

    Weight0 = __vspltw(*(__vector4 *)Filter, 0);
    Weight1 = __vspltw(*(__vector4 *)Filter, 1);

    for (i = 0; i < OutputHeight; i++)
    {
        Bytes = LOAD_UNALIGNED(SrcPtr);
        SrcPtr += SrcPixelsPerLine;
        NeighborBytes = LOAD_UNALIGNED(NeighborPtr);
        NeighborPtr += SrcPixelsPerLine;

        *Output++ = __vpkuwus(
            __vctuxs(BILINEAR(PIXELS_0_3(Bytes), PIXELS_0_3(NeighborBytes), Weight0, Weight1), 0),
            __vctuxs(BILINEAR(PIXELS_4_7(Bytes), PIXELS_4_7(NeighborBytes), Weight0, Weight1), 0));
    }
}








































































/**
  \brief Bilinear prediction of an 8x8 block between two reference pixels: horizontal, vertical or diagonal by
         their distance, at the fractional position (ModX, ModY in eighths).
  \param ReconPtr1      The first pixel (the upper or left one).
  \param ReconPtr2      Its neighbor (right, below, or diagonally below).
  \param ReconRefPtr    The predicted block: 8 UINT16 per row (16-byte aligned).
  \param PixelsPerLine  The reference frame's stride.
  \param ModX           Horizontal fraction (eighths).
  \param ModY           Vertical fraction (eighths).
  \param UseBicubic     Must be 0 (no bicubic filter on Xenon).
  \param TempBufferPtr  Work buffer of the 2D filter (16-byte aligned).
*/
// 0x83CD8EC0
inline void FilterBlock_Xenon(UINT8 *__restrict ReconPtr1, UINT8 *__restrict ReconPtr2,
                              UINT16 *__restrict ReconRefPtr, UINT32 PixelsPerLine, INT32 ModX, INT32 ModY,
                              INT32 UseBicubic, INT32 *__restrict TempBufferPtr)
{
    int diff;

    assert(UseBicubic == 0);















    diff = ReconPtr2 - ReconPtr1;
    assert(diff > 0);

    // The caller touched rows 0-3; rows 4-7 here (and row 8 below when the filter reads it).
    __dcbt(4 * PixelsPerLine, ReconPtr1);
    __dcbt(5 * PixelsPerLine, ReconPtr1);
    __dcbt(6 * PixelsPerLine, ReconPtr1);
    __dcbt(7 * PixelsPerLine, ReconPtr1);
    __dcbt(4 * PixelsPerLine + 16, ReconPtr1);
    __dcbt(5 * PixelsPerLine + 16, ReconPtr1);
    __dcbt(6 * PixelsPerLine + 16, ReconPtr1);
    __dcbt(7 * PixelsPerLine + 16, ReconPtr1);

    if (diff == 1)
    {
        // Horizontal only.
        FilterBlock1dBilH_Xenon(ReconPtr1, ReconRefPtr, PixelsPerLine, 1, 8, 8, (INT32 *)&BilinearFilters_V[ModX]);
    }
    else
    {
        __dcbt(8 * PixelsPerLine, ReconPtr1);
        __dcbt(8 * PixelsPerLine + 16, ReconPtr1);

        if (diff == (int)PixelsPerLine)
        {
            // Vertical only.
            FilterBlock1dBilV_Xenon(ReconPtr1, ReconRefPtr, PixelsPerLine, PixelsPerLine, 8, 8,
                                    (INT32 *)&BilinearFilters_V[ModY]);
        }
        else
        {
            // Diagonal: the 2D filter starts at the upper left pixel of the square.
            if (diff == (int)(PixelsPerLine - 1))
                ReconPtr1--;
            else




























































                assert(diff == (int)(PixelsPerLine + 1));

            FilterBlock2dBil_Xenon(ReconPtr1, ReconRefPtr, PixelsPerLine, (INT32 *)&BilinearFilters_V[ModX],
                                   (INT32 *)&BilinearFilters_V[ModY], TempBufferPtr);
        }
    }
}

#endif // VP6_XENONFILTER_INL
