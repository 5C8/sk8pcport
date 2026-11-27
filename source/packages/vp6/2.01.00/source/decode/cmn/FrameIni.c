// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Frame initialization of the VP6 decoder: the frame geometry derived from the picture size (plane sizes, fragment
/// and macroblock counts, strides, the offsets of the neighbouring macroblocks) and the allocation of the buffers that
/// depend on it (coefficients, block contexts, per-macroblock modes and motion vectors, the three frame buffers).
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (the binary's __FILE__
/// names it FrameIni.c; local names are Skate It's; the assert sits on line 152, the line the binary passes).

#include "vp6/type_aliases.h"

#include <assert.h>

#include "pbdll.h"
#include "duck_mem.h"

/// Width of the border around the luma plane, in pixels, on each side together (BORDER_MBS macroblocks per side).
#define STRIDE_EXTRA    (2 * BORDER_MBS * 16)

/// Rounds an address up to the next multiple of 32 bytes.
#define ALIGN32(p)      (((UINT32)(p) + 31) & ~31)

/// The neighbouring macroblocks whose motion vectors predict a macroblock's vector, nearest first, as (row, column)
/// offsets from it; VP6_InitFrameDetails turns them into offsets in the macroblock arrays (mvNearOffset).
static const int NearMacroBlocks[12][2] =
{
    { -1,  0 }, {  0, -1 }, { -1, -1 }, { -1,  1 },
    { -2,  0 }, {  0, -2 }, { -1, -2 }, { -2, -1 },
    { -2,  1 }, { -1,  2 }, { -2, -2 }, { -2,  2 }
};

/*
    Frame geometry and buffers set up here.

    Source planes (4:2:0, no border), for a picture of W x H pixels (multiples of 8):
        YPlaneSize          W * H                       UVPlaneSize     YPlaneSize / 4
        YDataOffset         0                           UDataOffset     YPlaneSize
        VDataOffset         YPlaneSize + UVPlaneSize

    Fragments are 8x8 luma blocks:
        HFragments          W / 8                       VFragments      H / 8
        YPlaneFragments     HFragments * VFragments     UVPlaneFragments    YPlaneFragments / 4
        UnitFragments       YPlaneFragments * 3 / 2 (all three planes)

    Reconstruction planes (the three frame buffers) carry a border of BORDER_MBS macroblocks (48 luma pixels) on
    every side, so that motion vectors may point outside the picture (UpdateUMVBorder fills it):
        YStride             W + 96                      UVStride        YStride / 2
        ReconYPlaneSize     YStride * (H + 96)          ReconUVPlaneSize    ReconYPlaneSize / 4
        ReconYDataOffset    0                           ReconUDataOffset    ReconYPlaneSize
        ReconVDataOffset    ReconYPlaneSize + ReconUVPlaneSize
    The offsets are those of the planes inside a buffer; the frame geometry instance (ChangeFrameInfoConfiguration)
    adds the border to reach the first visible pixel. Each frame buffer is ReconYPlaneSize + 2 * ReconUVPlaneSize
    bytes plus one luma row, 128-byte aligned.

    Macroblocks (16x16 luma) form a grid that also covers the border:
        MBRows              ceil(H / 16) + 2 * BORDER_MBS
        MBCols              ceil(W / 16) + 2 * BORDER_MBS
        MacroBlocks         MBRows * MBCols
    so the macroblocks above and to the left of the picture exist and need no special case; mvNearOffset holds the
    array offsets (row * MBCols + column) of the 12 candidate macroblocks of NearMacroBlocks.

    Fragment buffers (VP6_AllocateFragmentInfo):
        mbi.Coeffs          6 blocks of 64 coefficients, 128-byte aligned
        fc.AboveY/U/V       block contexts of the row above, HFragments + 10 (Y) and HFragments / 2 + 10 (U, V)
        predictionMode      one byte per macroblock
        MBMotionVector      one vector per macroblock
        MBInterlaced        one byte per macroblock (encoder only)
        FragInfo            one entry per fragment of all planes (encoder only)
    Each of these is a separate allocation, the used pointer 32-byte aligned inside it (the *Alloc member keeps the
    allocation for duck_free).

    The function order follows Skate 2's frameini.cpp (VP6_DeleteFragmentInfo on line 65, VP6_AllocateFragmentInfo
    on line 136, VP6_DeleteFrameInfo on line 225, VP6_AllocateFrameInfo on line 284, VP6_InitFrameDetails on line
    366); only the assert's line is laid out as in the binary.
*/



/**
  \brief Frees the buffers that depend on the number of fragments and macroblocks (VP6_AllocateFragmentInfo) and
         clears their pointers. The macroblock interlacing flags and the fragment information exist only when the
         instance belongs to the encoder.
  \param pbi  The decoder instance.
*/
// 0x83CCF1A8
void VP6_DeleteFragmentInfo(PB_INSTANCE *pbi)
{
    if (pbi->mbi.Coeffs)
        duck_freeAlign(pbi->mbi.Coeffs);
    pbi->mbi.Coeffs = 0;

    if (pbi->fc.AboveYAlloc)
        duck_free(pbi->fc.AboveYAlloc);
    pbi->fc.AboveYAlloc = 0;
    pbi->fc.AboveY = 0;

    if (pbi->fc.AboveUAlloc)
        duck_free(pbi->fc.AboveUAlloc);
    pbi->fc.AboveUAlloc = 0;
    pbi->fc.AboveU = 0;

    if (pbi->fc.AboveVAlloc)
        duck_free(pbi->fc.AboveVAlloc);
    pbi->fc.AboveVAlloc = 0;
    pbi->fc.AboveV = 0;

    if (pbi->MBMotionVectorAlloc)
        duck_free(pbi->MBMotionVectorAlloc);
    pbi->MBMotionVectorAlloc = 0;
    pbi->MBMotionVector = 0;

    if (pbi->predictionModeAlloc)
        duck_free(pbi->predictionModeAlloc);
    pbi->predictionModeAlloc = 0;
    pbi->predictionMode = 0;

    if (pbi->UsingEncoder)
    {
        if (pbi->MBInterlacedAlloc)
            duck_free(pbi->MBInterlacedAlloc);
        pbi->MBInterlacedAlloc = 0;
        pbi->MBInterlaced = 0;

        if (pbi->FragInfoAlloc)
            duck_free(pbi->FragInfoAlloc);
        pbi->FragInfoAlloc = 0;
        pbi->FragInfo = 0;
    }
}

/**
  \brief Allocates the buffers that depend on the number of fragments and macroblocks: the coefficients of one
         macroblock's six blocks (128-byte aligned), the above contexts of each plane (one per fragment column plus
         a margin), the prediction mode and motion vector of every macroblock and, for the encoder, the macroblock
         interlacing flags and the fragment information. The context and macroblock arrays are 32-byte aligned
         inside their allocations. Frees the previous buffers first; on failure frees all of them.
  \param pbi  The decoder instance (HFragments, UnitFragments and MacroBlocks set).
  \return     1 when every buffer was allocated, 0 otherwise.
*/
// 0x83CCF2A8
int VP6_AllocateFragmentInfo(PB_INSTANCE *pbi)
{
    VP6_DeleteFragmentInfo(pbi);

    // The six 8x8 blocks of a macroblock.
    pbi->mbi.Coeffs = (short (*)[64])duck_mallocAlign(6 * 64 * sizeof(short), 128, DMEM_GENERAL);
    if (!pbi->mbi.Coeffs)
    {
        VP6_DeleteFragmentInfo(pbi);
        return 0;
    }
    assert(((long)pbi->mbi.Coeffs & (128-1)) == 0);

    // Above contexts: one per fragment column, plus 10 to cover the 32-byte alignment and the border.
    pbi->fc.AboveYAlloc = (BLOCK_CONTEXT *)duck_malloc((pbi->HFragments + 10) * sizeof(BLOCK_CONTEXT), DMEM_GENERAL);
    if (!pbi->fc.AboveYAlloc)
    {
        VP6_DeleteFragmentInfo(pbi);
        return 0;
    }
    pbi->fc.AboveY = (BLOCK_CONTEXT *)ALIGN32(pbi->fc.AboveYAlloc);

    pbi->fc.AboveUAlloc = (BLOCK_CONTEXT *)duck_malloc(((pbi->HFragments >> 1) + 10) * sizeof(BLOCK_CONTEXT),
                                                       DMEM_GENERAL);
    if (!pbi->fc.AboveUAlloc)
    {
        VP6_DeleteFragmentInfo(pbi);
        return 0;
    }
    pbi->fc.AboveU = (BLOCK_CONTEXT *)ALIGN32(pbi->fc.AboveUAlloc);

    pbi->fc.AboveVAlloc = (BLOCK_CONTEXT *)duck_malloc(((pbi->HFragments >> 1) + 10) * sizeof(BLOCK_CONTEXT),
                                                       DMEM_GENERAL);
    if (!pbi->fc.AboveVAlloc)
    {
        VP6_DeleteFragmentInfo(pbi);
        return 0;
    }
    pbi->fc.AboveV = (BLOCK_CONTEXT *)ALIGN32(pbi->fc.AboveVAlloc);

    // Per macroblock: the prediction mode and the motion vector.
    pbi->predictionModeAlloc = (char *)duck_malloc(pbi->MacroBlocks + 32, DMEM_GENERAL);
    if (!pbi->predictionModeAlloc)
    {
        VP6_DeleteFragmentInfo(pbi);
        return 0;
    }
    pbi->predictionMode = (char *)ALIGN32(pbi->predictionModeAlloc);

    pbi->MBMotionVectorAlloc = (MOTION_VECTOR *)duck_malloc((pbi->MacroBlocks + 8) * sizeof(MOTION_VECTOR),
                                                            DMEM_GENERAL);
    if (!pbi->MBMotionVectorAlloc)
    {
        VP6_DeleteFragmentInfo(pbi);
        return 0;
    }
    pbi->MBMotionVector = (MOTION_VECTOR *)ALIGN32(pbi->MBMotionVectorAlloc);

    if (pbi->UsingEncoder)
    {
        pbi->MBInterlacedAlloc = (char *)duck_malloc(pbi->MacroBlocks + 32, DMEM_GENERAL);
        if (!pbi->MBInterlacedAlloc)
        {
        VP6_DeleteFragmentInfo(pbi);
        return 0;
    }
        pbi->MBInterlaced = (char *)ALIGN32(pbi->MBInterlacedAlloc);

        pbi->FragInfoAlloc = (FRAG_INFO *)duck_malloc((pbi->UnitFragments + 8) * sizeof(FRAG_INFO), DMEM_GENERAL);
        if (!pbi->FragInfoAlloc)
        {
        VP6_DeleteFragmentInfo(pbi);
        return 0;
    }
        pbi->FragInfo = (FRAG_INFO *)ALIGN32(pbi->FragInfoAlloc);
    }

    return 1;
}

/**
  \brief Frees the three frame buffers (this frame's reconstruction, the golden frame, the last frame) and clears
         their pointers.
  \param pbi  The decoder instance.
*/
// 0x83CCF478
void VP6_DeleteFrameInfo(PB_INSTANCE *pbi)
{
    if (pbi->ThisFrameReconAlloc)
        duck_freeAlign(pbi->ThisFrameReconAlloc);
    if (pbi->GoldenFrameAlloc)
        duck_freeAlign(pbi->GoldenFrameAlloc);
    if (pbi->LastFrameReconAlloc)
        duck_freeAlign(pbi->LastFrameReconAlloc);

    pbi->ThisFrameReconAlloc = 0;
    pbi->GoldenFrameAlloc = 0;
    pbi->LastFrameReconAlloc = 0;

    pbi->ThisFrameRecon = 0;
    pbi->GoldenFrame = 0;
    pbi->LastFrameRecon = 0;
}

/**
  \brief Allocates the three frame buffers, 128-byte aligned, each FrameSize bytes plus one luma row. Frees the
         previous buffers first; on failure frees all of them.
  \param pbi        The decoder instance (Configuration.YStride set).
  \param FrameSize  Size of a frame with its borders: the luma plane and both chroma planes.
  \return           1 when the buffers were allocated, 0 otherwise.
*/
// 0x83CCF4F0
int VP6_AllocateFrameInfo(PB_INSTANCE *pbi, unsigned int FrameSize)
{
    VP6_DeleteFrameInfo(pbi);

    pbi->ThisFrameReconAlloc = (unsigned char *)duck_mallocAlign(FrameSize + pbi->Configuration.YStride, 128,
                                                                 DMEM_GENERAL);
    if (!pbi->ThisFrameReconAlloc)
    {
        VP6_DeleteFrameInfo(pbi);
        return 0;
    }
    pbi->ThisFrameRecon = pbi->ThisFrameReconAlloc;

    pbi->GoldenFrameAlloc = (unsigned char *)duck_mallocAlign(FrameSize + pbi->Configuration.YStride, 128,
                                                              DMEM_GENERAL);
    if (!pbi->GoldenFrameAlloc)
    {
        VP6_DeleteFrameInfo(pbi);
        return 0;
    }
    pbi->GoldenFrame = pbi->GoldenFrameAlloc;

    pbi->LastFrameReconAlloc = (unsigned char *)duck_mallocAlign(FrameSize + pbi->Configuration.YStride, 128,
                                                                 DMEM_GENERAL);
    if (!pbi->LastFrameReconAlloc)
    {
        VP6_DeleteFrameInfo(pbi);
        return 0;
    }
    pbi->LastFrameRecon = pbi->LastFrameReconAlloc;

    return 1;
}

/**
  \brief Derives the frame geometry from the picture size in Configuration (VideoFrameWidth/Height): plane sizes
         and offsets of the source and the bordered reconstruction, fragment and macroblock counts (the macroblock
         grid includes BORDER_MBS macroblocks of border on each side), the strides, and the offsets of the
         neighbouring macroblocks used for motion vector prediction. Then updates the frame geometry instance and
         reallocates the fragment and frame buffers.
  \param pbi  The decoder instance.
  \return     1 on success, 0 when an allocation failed (the instance then has no fragment or frame buffers).
*/
// 0x83CCF5B8
int VP6_InitFrameDetails(PB_INSTANCE *pbi)
{
    UINT32 i;
    int FrameSize;

    // The source planes (4:2:0).
    pbi->YPlaneSize = pbi->Configuration.VideoFrameWidth * pbi->Configuration.VideoFrameHeight;
    pbi->UVPlaneSize = pbi->YPlaneSize / 4;

    pbi->HFragments = pbi->Configuration.VideoFrameWidth / 8;
    pbi->VFragments = pbi->Configuration.VideoFrameHeight / 8;
    pbi->UnitFragments = ((pbi->VFragments * pbi->HFragments) * 3) / 2;
    pbi->YPlaneFragments = pbi->HFragments * pbi->VFragments;
    pbi->UVPlaneFragments = pbi->YPlaneFragments / 4;

    // The reconstruction buffers have a border of BORDER_MBS macroblocks around each plane.
    pbi->Configuration.YStride = pbi->Configuration.VideoFrameWidth + STRIDE_EXTRA;
    pbi->Configuration.UVStride = pbi->Configuration.YStride / 2;
    pbi->ReconYPlaneSize = pbi->Configuration.YStride * (pbi->Configuration.VideoFrameHeight + STRIDE_EXTRA);
    pbi->ReconUVPlaneSize = pbi->ReconYPlaneSize / 4;
    FrameSize = pbi->ReconYPlaneSize + 2 * pbi->ReconUVPlaneSize;

    pbi->YDataOffset = 0;
    pbi->UDataOffset = pbi->YPlaneSize;
    pbi->VDataOffset = pbi->YPlaneSize + pbi->UVPlaneSize;
    pbi->ReconYDataOffset = 0;
    pbi->ReconUDataOffset = pbi->ReconYPlaneSize;
    pbi->ReconVDataOffset = pbi->ReconYPlaneSize + pbi->ReconUVPlaneSize;

    // Macroblock grid: the picture rounded up to whole macroblocks, plus the border on both sides.
    pbi->MBRows = (pbi->Configuration.VideoFrameHeight / 16) + ((pbi->Configuration.VideoFrameHeight & 0xF) ? 1 : 0)
                + 2 * BORDER_MBS;
    pbi->MBCols = (pbi->Configuration.VideoFrameWidth / 16) + ((pbi->Configuration.VideoFrameWidth & 0xF) ? 1 : 0)
                + 2 * BORDER_MBS;
    pbi->MacroBlocks = pbi->MBRows * pbi->MBCols;

    // Offsets of the candidate macroblocks for motion vector prediction in the row-major macroblock arrays.
    for (i = 0; i < 12; i++)
        pbi->mvNearOffset[i] = NearMacroBlocks[i][0] * pbi->MBCols + NearMacroBlocks[i][1];

    ChangeFrameInfoConfiguration(pbi->frameinfo, &pbi->Configuration);

    if (!VP6_AllocateFragmentInfo(pbi))
        return 0;

    if (!VP6_AllocateFrameInfo(pbi, FrameSize))
    {
        VP6_DeleteFragmentInfo(pbi);
        return 0;
    }

    return 1;
}
