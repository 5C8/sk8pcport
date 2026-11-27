// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 block reconstruction: the prediction of a block from a motion vector (whole-pixel copy or sub-pixel
/// filter), and the reconstruction of a decoded block from its prediction (reference frame, filtered, or none for
/// intra blocks) and its inverse-transformed residual. Included by criticalpath.c (decoder) and encodembs.c (encoder).
/// The vp6 libraries shipped without debug info, so this file was rebuilt from the binary (Skate It's lines, local
/// names Skate It's). Both functions are inline (map `f i`); VP6_ReconstructBlock is __forceinline (VP6_DecodeBlock
/// inlines it), VP6_PredictFilteredBlock plain inline (only its out-of-line copies exist). The decoder's copy of
/// VP6_PredictFilteredBlock takes a __restrict buffer, the encoder's a plain one (two symbols): RECON_RESTRICT.

#ifndef VP6_RECON_INL
#define VP6_RECON_INL

#include <ppcintrinsics.h>

#include "vp6/type_aliases.h"

#include "pbdll.h"

/// __restrict in the decoder (criticalpath.c defines it before including this file), nothing in the encoder.
#ifndef RECON_RESTRICT
    #define RECON_RESTRICT
#endif

// Defined in xenonreconstruct.inl and xenonfilter.inl, which criticalpath.c includes after this file.
inline void ScalarReconInter_Xenon(UINT8 *__restrict ReconPtr, UINT8 *__restrict RefPtr, INT16 *__restrict ChangePtr,
                                   UINT32 LineStep);
void ScalarReconIntra_Xenon(UINT8 *__restrict ReconPtr, UINT16 *__restrict ChangePtr, UINT32 LineStep);
inline void ReconBlock_Xenon(INT16 *__restrict SrcBlock, INT16 *__restrict ReconRefPtr, UINT8 *__restrict DestBlock,
                             UINT32 LineStep);
inline void FilterBlock_Xenon(UINT8 *__restrict ReconPtr1, UINT8 *__restrict ReconPtr2,
                              UINT16 *__restrict ReconRefPtr, UINT32 PixelsPerLine, INT32 ModX, INT32 ModY,
                              INT32 UseBicubic, INT32 *__restrict TempBufferPtr);

/// Touches the 8 rows of a block of the reference frame (dcbt) before reading it.
#define RECON_PREFETCH_8_ROWS(Ptr, Stride)     \
    {                                           \
        __dcbt(0, Ptr);                         \
        __dcbt(Stride, Ptr);                    \
        __dcbt(2 * (Stride), Ptr);              \
        __dcbt(3 * (Stride), Ptr);              \
        __dcbt(4 * (Stride), Ptr);              \
        __dcbt(5 * (Stride), Ptr);              \
        __dcbt(6 * (Stride), Ptr);              \
        __dcbt(7 * (Stride), Ptr);              \
    }




























































































































































































































































/**
  \brief Predicts a block from the reference frame its macroblock's mode names (the last or the golden frame) at its
         motion vector: a copy when the vector is whole-pixel, else the bilinear filter between the pixel at the
         rounded-down vector and its neighbor in the vector's direction.
  \param pbi        The decoder instance (the current macroblock: mode, vectors, position, vector precision).
  \param OutputPtr  The 64 predicted values.
  \param bp         Which block of the macroblock.
*/
// 0x83CD6720 (decoder), 0x83CF2C38 (encoder)
__forceinline void VP6_PredictFilteredBlock(PB_INSTANCE *pbi, INT16 *RECON_RESTRICT OutputPtr, BLOCK_POSITION bp)
{
    UINT8 *SrcPtr;
    UINT8 *TempPtr1;
    UINT8 *TempPtr2;
    INT32 ModX;
    INT32 ModY;
    UINT32 Stride;
    INT32 MvShift = pbi->mbi.MvShift;
    INT32 MvModMask = pbi->mbi.MvModMask;
    INT32 mx;
    INT32 my;
    INT32 diff;

    SrcPtr = pbi->LastFrameRecon;
    if (VP6_Mode2Frame[pbi->mbi.Mode] == 2)
        SrcPtr = pbi->GoldenFrame;

    // The whole-pixel part of the vector (rounded towards zero) and the fraction.
    Stride = pbi->mbi.FrameReconStride;
    mx = pbi->mbi.Mv[bp].x;
    my = pbi->mbi.Mv[bp].y;
    ModX = mx & MvModMask;
    ModY = my & MvModMask;
    SrcPtr += ((my + ((my >> 31) & MvModMask)) >> MvShift) * Stride + ((mx + ((mx >> 31) & MvModMask)) >> MvShift) +
              pbi->mbi.Recon;

    // The offset of the second filter tap: one pixel (or row) in the direction of each fractional component.
    diff = 0;
    if (ModX)
        diff = (pbi->mbi.Mv[bp].x > 0) * 2 - 1;
    if (ModY)
        diff += ((pbi->mbi.Mv[bp].y > 0) * 2 - 1) * Stride;

    if (diff)
    {
        // Luma vectors are in quarter pixels, the filters in eighths.
        if (bp < 4)
        {
            ModX <<= 1;
            ModY <<= 1;
        }

        if (diff > 0)
        {
            TempPtr1 = SrcPtr;
            TempPtr2 = SrcPtr + diff;
        }
        else
        {
            TempPtr1 = SrcPtr + diff;
            TempPtr2 = SrcPtr;
        }

        __dcbt(0, TempPtr1);
        __dcbt(Stride, TempPtr1);
        __dcbt(2 * Stride, TempPtr1);
        __dcbt(3 * Stride, TempPtr1);
        __dcbt(16, TempPtr1);
        __dcbt(Stride + 16, TempPtr1);
        __dcbt(2 * Stride + 16, TempPtr1);
        __dcbt(3 * Stride + 16, TempPtr1);

        FilterBlock_Xenon(TempPtr1, TempPtr2, (UINT16 *)OutputPtr, Stride, ModX, ModY, 0, pbi->tempAlignedBuffer);
    }
    else
    {
        UnpackBlock_C(SrcPtr, OutputPtr, Stride);
    }
}






























































































































































































































/**
  \brief Reconstructs a decoded block into the current frame: its residual (PB_INSTANCE::ReconDataBuffer) plus the
         prediction of its macroblock's mode (the last or golden frame unmoved, the filtered motion-compensated
         prediction, or none for intra blocks).
  \param pbi  The decoder instance (the current macroblock).
  \param bp   Which block of the macroblock.
*/
// 0x83CD68C0
__forceinline void VP6_ReconstructBlock(PB_INSTANCE *pbi, BLOCK_POSITION bp)
{
    UINT8 *RefPtr;

    if (pbi->mbi.Mode == CODE_INTER_NO_MV)
    {
        RefPtr = pbi->LastFrameRecon + pbi->mbi.Recon;
        RECON_PREFETCH_8_ROWS(RefPtr, pbi->mbi.CurrentReconStride);
        ScalarReconInter_Xenon(pbi->ThisFrameRecon + pbi->mbi.Recon, pbi->LastFrameRecon + pbi->mbi.Recon,
                               pbi->ReconDataBuffer, pbi->mbi.CurrentReconStride);
    }
    else if (VP6_ModeUsesMC[pbi->mbi.Mode])
    {
        VP6_PredictFilteredBlock(pbi, pbi->TmpDataBuffer, bp);
        ReconBlock_Xenon(pbi->TmpDataBuffer, pbi->ReconDataBuffer, pbi->ThisFrameRecon + pbi->mbi.Recon,
                         pbi->mbi.CurrentReconStride);
    }
    else if (pbi->mbi.Mode == CODE_USING_GOLDEN)
    {
        RefPtr = pbi->GoldenFrame + pbi->mbi.Recon;
        RECON_PREFETCH_8_ROWS(RefPtr, pbi->mbi.CurrentReconStride);
        ScalarReconInter_Xenon(pbi->ThisFrameRecon + pbi->mbi.Recon, pbi->GoldenFrame + pbi->mbi.Recon,
                               pbi->ReconDataBuffer, pbi->mbi.CurrentReconStride);
    }
    else
    {
        ScalarReconIntra_Xenon(pbi->ThisFrameRecon + pbi->mbi.Recon, (UINT16 *)pbi->ReconDataBuffer,
                               pbi->mbi.CurrentReconStride);
    }
}

#endif // VP6_RECON_INL
