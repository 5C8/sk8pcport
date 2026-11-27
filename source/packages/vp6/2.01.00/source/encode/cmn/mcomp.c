// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's motion estimation (On2's, as in VP3): the search site tables, the vertical variances of the
/// interlace decision, block error measures (variances, sums of absolute differences, at whole and fractional pixel
/// positions), the 3-step, exhaustive and diamond motion vector searches with the fractional pixel refinement, and
/// the macroblock and block searches that combine them.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter and local
/// names are Skate 2's where it has them, the others VP3's).

#include <stdlib.h>

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/decodemv.h"
#include "../../decode/cmn/vputil_if.h"
#include "mcomp.h"

/// Width and height of a block in pixels.
#define BLOCK_HEIGHT_WIDTH      8

/// Rows of a macroblock the vertical variances look at: 7 pairs (frame) or 7 steps of 2 lines (field).
#define MB_VARIANCE_ROWS        7

/// Every search starts with this error as the best so far (VP3's HUGE_ERROR).
#define HUGE_ERROR              (1 << 28)

/// A frame at least this wide searches a larger area (exhaustive search) or may start the step search at the
/// largest step.
#define LARGE_FRAME_WIDTH       480

/// Block prediction filtered to a fractional pixel position (GetInterErrQPel).
unsigned char FilteredBlock[256];

/// The sum of the best errors of all step and diamond searches, and the count of searches (statistics only).
unsigned int TotError;
unsigned int ErrCount;

/**
  \brief Builds the diamond search sites: per step, the 4 sites above, left, right and below at the step's length
         (16, 8, 4, 2, 1), and each site's offset in the frame buffer.
  \param cpi  The encoder instance.
*/
// 0x83CE16F8
void InitDSMotionCompensation(CP_INSTANCE *cpi)
{
    int i;
    int SearchSite = 0;
    int Len;
    int LineStepY = (INT32)cpi->pb.Configuration.YStride;

    Len = 16;

    cpi->DSMVSearchSteps = 0;
    while (Len > 0)
    {
        cpi->DSMVSearchSteps += 1;

        cpi->DSMVOffsetX[SearchSite] = 0;
        cpi->DSMVOffsetY[SearchSite++] = -Len;
        cpi->DSMVOffsetX[SearchSite] = -Len;
        cpi->DSMVOffsetY[SearchSite++] = 0;
        cpi->DSMVOffsetX[SearchSite] = Len;
        cpi->DSMVOffsetY[SearchSite++] = 0;
        cpi->DSMVOffsetX[SearchSite] = 0;
        cpi->DSMVOffsetY[SearchSite++] = Len;

        Len /= 2;
    }

    for (i = SearchSite - 1; i >= 0; i--)
        cpi->DSMVPixelOffsetY[i] = (cpi->DSMVOffsetY[i] * LineStepY) + cpi->DSMVOffsetX[i];
}

/**
  \brief The vertical activity of the current macroblock as a frame: the squared differences of each line with the
         next, over 14 line pairs.
  \param cpi  The encoder instance.
  \return     The sum of the squared differences.
*/
// 0x83CE17E8
unsigned int GetMBFrameVerticalVariance(CP_INSTANCE *cpi)
{
    unsigned int i;
    unsigned int j;
    int Stride = cpi->pb.Configuration.VideoFrameWidth;
    unsigned char *SrcPtr = cpi->yuv1ptr + cpi->pb.mbi.Source;
    unsigned int VarianceSum = 0;
    unsigned char *Ptr;

    for (i = 0; i < MB_VARIANCE_ROWS; i++)
    {
        Ptr = SrcPtr;
        for (j = 0; j < 16; j++)
        {
            VarianceSum += (Ptr[0] - Ptr[Stride]) * (Ptr[0] - Ptr[Stride]) +
                           (Ptr[Stride] - Ptr[2 * Stride]) * (Ptr[Stride] - Ptr[2 * Stride]);
            Ptr++;
        }
        SrcPtr += 2 * Stride;
    }

    return VarianceSum;
}

/**
  \brief The vertical activity of the current macroblock as two fields: the squared differences of each line with
         the line two below (the next line of its field).
  \param cpi  The encoder instance.
  \return     The sum of the squared differences.
*/
// 0x83CE18F0
unsigned int GetMBFieldVerticalVariance(CP_INSTANCE *cpi)
{
    unsigned int i;
    unsigned int j;
    int Stride = cpi->pb.Configuration.VideoFrameWidth;
    unsigned char *SrcPtr = cpi->yuv1ptr + cpi->pb.mbi.Source + 2 * Stride;
    unsigned int VarianceSum = 0;
    unsigned char *Ptr;

    // Each step compares lines 0 and 2, and 1 and 3, below the step's first line
    for (i = 0; i < MB_VARIANCE_ROWS; i++)
    {
        Ptr = SrcPtr;
        for (j = 0; j < 16; j++)
        {
            VarianceSum += (Ptr[-2 * Stride] - Ptr[0]) * (Ptr[-2 * Stride] - Ptr[0]) +
                           (Ptr[-Stride] - Ptr[Stride]) * (Ptr[-Stride] - Ptr[Stride]);
            Ptr++;
        }
        SrcPtr += 2 * Stride;
    }

    return VarianceSum;
}

/**
  \brief The two reference points of a motion vector: the whole-pixel position (the vector's whole part rounded
         toward zero) and, when the vector has a fractional part, the next pixel in its direction (on each axis).
  \param pbi            The decoder instance of the encoder (vector shift, mask and strides of the plane).
  \param BufferPointer  The block's position in the reference frame.
  \param ReconPtr1      Receives the whole-pixel reference point.
  \param ReconPtr2      Receives the second reference point (the same one without a fractional part).
  \param MV             The motion vector.
*/
// 0x83CE1A18
void GetReconReferencePoints(PB_INSTANCE *pbi, unsigned char *BufferPointer, unsigned char **ReconPtr1,
                             unsigned char **ReconPtr2, MOTION_VECTOR *MV)
{
    int x;
    int y;
    int FractionX;
    int FractionY;
    unsigned char *ReconPtr;

    // The whole-pixel part, rounded toward zero
    if (MV->x >= 0)
        x = MV->x >> pbi->mbi.MvShift;
    else
        x = -((-MV->x) >> pbi->mbi.MvShift);

    if (MV->y >= 0)
        y = MV->y >> pbi->mbi.MvShift;
    else
        y = -((-MV->y) >> pbi->mbi.MvShift);

    ReconPtr = BufferPointer + y * pbi->mbi.FrameReconStride + x;
    *ReconPtr1 = ReconPtr;
    *ReconPtr2 = ReconPtr;

    FractionX = MV->x & pbi->mbi.MvModMask;
    FractionY = MV->y & pbi->mbi.MvModMask;

    if (FractionX)
    {
        if (MV->x > 0)
            *ReconPtr2 = ReconPtr + 1;
        else
            *ReconPtr2 = ReconPtr - 1;
    }

    if (FractionY)
    {
        if (MV->y > 0)
            *ReconPtr2 += pbi->mbi.CurrentReconStride;
        else
            *ReconPtr2 -= pbi->mbi.CurrentReconStride;
    }
}

/**
  \brief The inter error of a block at a fractional pixel position: filters the prediction (bilinear, into
         FilteredBlock) and measures it.
  \param pbi          The decoder instance of the encoder.
  \param NewDataPtr   The source block.
  \param SourceStride The source line length.
  \param RefDataPtr1  The first reference point (GetReconReferencePoints).
  \param RefDataPtr2  The second reference point.
  \param ReconStride  The reference line length.
  \param MV           The motion vector (its fractional part selects the filter).
  \return             The error (GetInterError).
*/
// 0x83CE1B00
unsigned int GetInterErrQPel(PB_INSTANCE *pbi, unsigned char *NewDataPtr, int SourceStride,
                             unsigned char *RefDataPtr1, unsigned char *RefDataPtr2, int ReconStride,
                             MOTION_VECTOR *MV)
{
    FilterBlockBil_8(RefDataPtr1, RefDataPtr2, FilteredBlock, ReconStride, (MV->x & pbi->mbi.MvModMask) * 2,
                     (MV->y & pbi->mbi.MvModMask) * 2);

    return GetInterError(NewDataPtr, SourceStride, FilteredBlock, FilteredBlock, BLOCK_HEIGHT_WIDTH);
}

/**
  \brief The inter error of a block predicted with a motion vector (whole, half or fractional pixel).
  \param pbi          The decoder instance of the encoder.
  \param NewDataPtr   The source block.
  \param RefDataPtr1  The block's position in the reference frame.
  \param MV           The motion vector.
  \return             The error.
*/
// 0x83CE1B90
unsigned int GetInterError2(PB_INSTANCE *pbi, unsigned char *NewDataPtr, unsigned char *RefDataPtr1,
                            MOTION_VECTOR *MV)
{
    unsigned char *ReconDataPtr1;
    unsigned char *ReconDataPtr2;

    GetReconReferencePoints(pbi, RefDataPtr1, &ReconDataPtr1, &ReconDataPtr2, MV);

    if ((MV->x & pbi->mbi.MvModMask) || (MV->y & pbi->mbi.MvModMask))
    {
        return GetInterErrQPel(pbi, NewDataPtr, pbi->mbi.CurrentSourceStride, ReconDataPtr1, ReconDataPtr2,
                               pbi->mbi.CurrentReconStride, MV);
    }

    return GetInterError(NewDataPtr, pbi->mbi.CurrentSourceStride, ReconDataPtr1, ReconDataPtr2,
                         pbi->mbi.CurrentReconStride);
}

/**
  \brief The inter error of a block against a prediction: 64 times the sum of the squared differences less the
         square of their sum (the population variance of the differences, times 64 squared). The prediction is
         the average of the two reference points when they differ (half pixel).
  \param NewDataPtr   The source block.
  \param SourceStride The source line length.
  \param RefDataPtr1  The first reference point.
  \param RefDataPtr2  The second reference point.
  \param ReconStride  The reference line length.
  \return             The error.
*/
// 0x83CE1C50
unsigned int GetInterErr(unsigned char *NewDataPtr, int SourceStride, unsigned char *RefDataPtr1,
                         unsigned char *RefDataPtr2, int ReconStride)
{
    unsigned int i;
    int XSum = 0;
    int XXSum = 0;
    int DiffVal;
    int AbsRefOffset = abs((int)(RefDataPtr1 - RefDataPtr2));

    // The interpolation depends on the offset of the second reference point
    if (AbsRefOffset == 0)
    {
        for (i = 0; i < BLOCK_HEIGHT_WIDTH; i++)
        {
            DiffVal = (int)NewDataPtr[0] - (int)RefDataPtr1[0];
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[1] - (int)RefDataPtr1[1];
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[2] - (int)RefDataPtr1[2];
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[3] - (int)RefDataPtr1[3];
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[4] - (int)RefDataPtr1[4];
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[5] - (int)RefDataPtr1[5];
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[6] - (int)RefDataPtr1[6];
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[7] - (int)RefDataPtr1[7];
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            NewDataPtr += SourceStride;
            RefDataPtr1 += ReconStride;
        }
    }
    else
    {
        for (i = 0; i < BLOCK_HEIGHT_WIDTH; i++)
        {
            DiffVal = (int)NewDataPtr[0] - (((int)RefDataPtr1[0] + (int)RefDataPtr2[0]) / 2);
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[1] - (((int)RefDataPtr1[1] + (int)RefDataPtr2[1]) / 2);
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[2] - (((int)RefDataPtr1[2] + (int)RefDataPtr2[2]) / 2);
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[3] - (((int)RefDataPtr1[3] + (int)RefDataPtr2[3]) / 2);
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[4] - (((int)RefDataPtr1[4] + (int)RefDataPtr2[4]) / 2);
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[5] - (((int)RefDataPtr1[5] + (int)RefDataPtr2[5]) / 2);
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[6] - (((int)RefDataPtr1[6] + (int)RefDataPtr2[6]) / 2);
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            DiffVal = (int)NewDataPtr[7] - (((int)RefDataPtr1[7] + (int)RefDataPtr2[7]) / 2);
            XSum += DiffVal;
            XXSum += XX_LUT[DiffVal];

            NewDataPtr += SourceStride;
            RefDataPtr1 += ReconStride;
            RefDataPtr2 += ReconStride;
        }
    }

    // The population variance as the mismatch metric
    return (XXSum << 6) - XSum * XSum;
}

/**
  \brief The sum of absolute differences of a block against a reference block, stopping after the first line that
         takes it over BestSoFar.
  \param NewDataPtr   The source block.
  \param SourceStride The source line length.
  \param RefDataPtr   The reference block.
  \param ReconStride  The reference line length.
  \param ErrorSoFar   The sum to add to.
  \param BestSoFar    The best sum so far.
  \return             The sum (only a lower bound when it is over BestSoFar).
*/
// 0x83CE1F10
unsigned int GetSumAbsDiffs(unsigned char *NewDataPtr, int SourceStride, unsigned char *RefDataPtr, int ReconStride,
                            unsigned int ErrorSoFar, unsigned int BestSoFar)
{
    unsigned int i;
    unsigned int DiffVal = ErrorSoFar;

    for (i = 0; i < BLOCK_HEIGHT_WIDTH; i++)
    {
        DiffVal += AbsX_LUT[NewDataPtr[0] - RefDataPtr[0]] + AbsX_LUT[NewDataPtr[1] - RefDataPtr[1]] +
                   AbsX_LUT[NewDataPtr[2] - RefDataPtr[2]] + AbsX_LUT[NewDataPtr[3] - RefDataPtr[3]] +
                   AbsX_LUT[NewDataPtr[4] - RefDataPtr[4]] + AbsX_LUT[NewDataPtr[5] - RefDataPtr[5]] +
                   AbsX_LUT[NewDataPtr[6] - RefDataPtr[6]] + AbsX_LUT[NewDataPtr[7] - RefDataPtr[7]];

        if (DiffVal > BestSoFar)
            break;

        NewDataPtr += SourceStride;
        RefDataPtr += ReconStride;
    }

    return DiffVal;
}

/**
  \brief The sum of absolute differences of a block against the average of two reference blocks (half pixel),
         stopping after the first line that takes it over BestSoFar.
  \param SrcData      The source block.
  \param SourceStride The source line length.
  \param RefDataPtr1  The first reference block.
  \param RefDataPtr2  The second reference block.
  \param ReconStride  The reference line length.
  \param ErrorSoFar   The sum to add to.
  \param BestSoFar    The best sum so far.
  \return             The sum.
*/
// 0x83CE2280
unsigned int GetHalfPixelSumAbsDiffs(unsigned char *SrcData, int SourceStride, unsigned char *RefDataPtr1,
                                     unsigned char *RefDataPtr2, int ReconStride, unsigned int ErrorSoFar,
                                     unsigned int BestSoFar)
{
    unsigned int i;
    unsigned int DiffVal = ErrorSoFar;

    for (i = 0; i < BLOCK_HEIGHT_WIDTH; i++)
    {
        DiffVal += AbsX_LUT[SrcData[0] - ((RefDataPtr1[0] + RefDataPtr2[0]) / 2)] +
                   AbsX_LUT[SrcData[1] - ((RefDataPtr1[1] + RefDataPtr2[1]) / 2)] +
                   AbsX_LUT[SrcData[2] - ((RefDataPtr1[2] + RefDataPtr2[2]) / 2)] +
                   AbsX_LUT[SrcData[3] - ((RefDataPtr1[3] + RefDataPtr2[3]) / 2)] +
                   AbsX_LUT[SrcData[4] - ((RefDataPtr1[4] + RefDataPtr2[4]) / 2)] +
                   AbsX_LUT[SrcData[5] - ((RefDataPtr1[5] + RefDataPtr2[5]) / 2)] +
                   AbsX_LUT[SrcData[6] - ((RefDataPtr1[6] + RefDataPtr2[6]) / 2)] +
                   AbsX_LUT[SrcData[7] - ((RefDataPtr1[7] + RefDataPtr2[7]) / 2)];

        if (DiffVal > BestSoFar)
            break;

        SrcData += SourceStride;
        RefDataPtr1 += ReconStride;
        RefDataPtr2 += ReconStride;
    }

    return DiffVal;
}

/**
  \brief The intra error of a block: 64 times the sum of the squared pixels less the square of their sum (the
         population variance, times 64 squared).
  \param DataPtr       The block.
  \param SourceStride  The line length.
  \return              The error.
*/
// 0x83CE2400
unsigned int GetIntraErrorC(unsigned char *DataPtr, int SourceStride)
{
    unsigned int i;
    int XSum = 0;
    int XXSum = 0;
    unsigned char *DiffPtr;

    DiffPtr = DataPtr;
    for (i = 0; i < BLOCK_HEIGHT_WIDTH; i++)
    {
        XSum += DiffPtr[0] + DiffPtr[1] + DiffPtr[2] + DiffPtr[3] + DiffPtr[4] + DiffPtr[5] + DiffPtr[6] +
                DiffPtr[7];
        XXSum += XX_LUT[DiffPtr[0]] + XX_LUT[DiffPtr[1]] + XX_LUT[DiffPtr[2]] + XX_LUT[DiffPtr[3]] +
                 XX_LUT[DiffPtr[4]] + XX_LUT[DiffPtr[5]] + XX_LUT[DiffPtr[6]] + XX_LUT[DiffPtr[7]];

        DiffPtr += SourceStride;
    }

    return (XXSum << 6) - XSum * XSum;
}

/**
  \brief The sum of absolute differences of a 16x16 macroblock (its four blocks with GetSAD, never stopping early).
  \param SrcPtr       The source macroblock.
  \param SourceStride The source line length.
  \param RefPtr       The reference macroblock.
  \param ReconStride  The reference line length.
  \param ErrorSoFar   Not used.
  \param BestSoFar    Not used.
  \return             The sum.
*/
// 0x83CE26D0
unsigned int GetSumAbsDiffs16(unsigned char *SrcPtr, int SourceStride, unsigned char *RefPtr, int ReconStride,
                              unsigned int ErrorSoFar, unsigned int BestSoFar)
{
    unsigned int Error;

    (void)ErrorSoFar;
    (void)BestSoFar;

    Error = GetSAD(SrcPtr, SourceStride, RefPtr, ReconStride, 0, HUGE_ERROR);
    Error = GetSAD(SrcPtr + 8, SourceStride, RefPtr + 8, ReconStride, Error, HUGE_ERROR);
    Error = GetSAD(SrcPtr + 8 * SourceStride, SourceStride, RefPtr + 8 * ReconStride, ReconStride, Error,
                   HUGE_ERROR);
    Error = GetSAD(SrcPtr + 8 * SourceStride + 8, SourceStride, RefPtr + 8 * ReconStride + 8, ReconStride, Error,
                   HUGE_ERROR);

    return Error;
}

/**
  \brief The half pixel sum of absolute differences of a 16x16 macroblock (its four blocks with GetSadHalfPixel,
         never stopping early).
  \param SrcPtr       The source macroblock.
  \param SourceStride The source line length.
  \param RefPtr1      The first reference macroblock.
  \param RefPtr2      The second reference macroblock.
  \param ReconStride  The reference line length.
  \param ErrorSoFar   Not used.
  \param BestSoFar    Not used.
  \return             The sum.
*/
// 0x83CE2788
unsigned int GetHalfPixelSumAbsDiffs16(unsigned char *SrcPtr, int SourceStride, unsigned char *RefPtr1,
                                       unsigned char *RefPtr2, int ReconStride, unsigned int ErrorSoFar,
                                       unsigned int BestSoFar)
{
    unsigned int Error;

    (void)ErrorSoFar;
    (void)BestSoFar;

    Error = GetSadHalfPixel(SrcPtr, SourceStride, RefPtr1, RefPtr2, ReconStride, 0, HUGE_ERROR);
    Error = GetSadHalfPixel(SrcPtr + 8, SourceStride, RefPtr1 + 8, RefPtr2 + 8, ReconStride, Error, HUGE_ERROR);
    Error = GetSadHalfPixel(SrcPtr + 8 * SourceStride, SourceStride, RefPtr1 + 8 * ReconStride,
                            RefPtr2 + 8 * ReconStride, ReconStride, Error, HUGE_ERROR);
    Error = GetSadHalfPixel(SrcPtr + 8 * SourceStride + 8, SourceStride, RefPtr1 + 8 * ReconStride + 8,
                            RefPtr2 + 8 * ReconStride + 8, ReconStride, Error, HUGE_ERROR);

    return Error;
}

/**
  \brief The intra error of the current macroblock: the sum of its four luma blocks' intra errors.
  \param cpi  The encoder instance.
  \return     The error.
*/
// 0x83CE2858
unsigned int GetMBIntraError(CP_INSTANCE *cpi)
{
    unsigned int i;
    unsigned int IntraError = 0;

    for (i = 0; i < 4; i++)
        IntraError += GetIntraError(cpi->yuv1ptr + cpi->pb.mbi.SourcePtr[i], cpi->pb.mbi.CurrentSourceStride);

    return IntraError;
}

/**
  \brief The inter error of the current macroblock with one motion vector: the errors of its four luma blocks.
  \param cpi         The encoder instance.
  \param SrcPtr      The source frame.
  \param RefPtr      The reference frame.
  \param MV          The motion vector.
  \param BlockError  Receives the four blocks' errors.
  \return            Their sum.
*/
// 0x83CE28B8
unsigned int GetMBInterError(CP_INSTANCE *cpi, unsigned char *SrcPtr, unsigned char *RefPtr, MOTION_VECTOR *MV,
                             unsigned int *BlockError)
{
    unsigned int i;

    for (i = 0; i < 4; i++)
    {
        BlockError[i] = GetInterError2(&cpi->pb, SrcPtr + cpi->pb.mbi.SourcePtr[i], RefPtr + cpi->pb.mbi.ReconPtr[i],
                                       MV);
    }

    return BlockError[0] + BlockError[1] + BlockError[2] + BlockError[3];
}

/**
  \brief Whole-pixel step search: from the block's position, each step tries the 8 sites around the best position
         so far at the step's length and moves to the best; the error includes the vector's cost against the
         nearest vector. The first step depends on how far the nearest vector is (a large frame with a far one
         starts at the longest step).
  \param cpi           The encoder instance.
  \param Mode          CODE_INTER_PLUS_MV (previous frame) or CODE_GOLDEN_MV (golden frame).
  \param SrcPtr        The source block or macroblock.
  \param RefPtr        Its position in the reference frame.
  \param MV            Receives the best vector (quarter pixel units).
  \param BestBlockPtr  Receives the best position in the reference frame.
  \param BlockSize     8 for a block, 16 for a macroblock.
  \return              The best error.
*/
// 0x83CE2940
unsigned int FindMvVia3StepSearch(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *SrcPtr, unsigned char *RefPtr,
                                  MOTION_VECTOR *MV, unsigned char **BestBlockPtr, unsigned int BlockSize)
{
    int step;
    int i;
    int SearchSite;
    int MvOffsetX = 0;
    int MvOffsetY = 0;
    int SourceStride;
    int ReconStride;
    unsigned int Error;
    unsigned int MinError;
    unsigned int MvCost;
    int BestX;
    int BestY;
    unsigned char *CandidateBlockPtr;
    unsigned int (*GetSadFn)(unsigned char *, int, unsigned char *, int, unsigned int, unsigned int);

    // The vector is coded against the nearest vector when that is an adjacent macroblock's
    if (Mode == CODE_INTER_PLUS_MV)
    {
        if (cpi->pb.mbi.NearestMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            MvOffsetX = cpi->pb.mbi.NearestInterMVect.x;
            MvOffsetY = cpi->pb.mbi.NearestInterMVect.y;
        }
    }
    else
    {
        if (cpi->pb.mbi.NearestGMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            MvOffsetX = cpi->pb.mbi.NearestGoldMVect.x;
            MvOffsetY = cpi->pb.mbi.NearestGoldMVect.y;
        }
    }

    if (BlockSize == 8)
    {
        SourceStride = cpi->pb.mbi.CurrentSourceStride;
        ReconStride = cpi->pb.mbi.CurrentReconStride;
        GetSadFn = GetSAD;
    }
    else
    {
        ReconStride = cpi->pb.Configuration.YStride;
        SourceStride = cpi->pb.Configuration.VideoFrameWidth;
        GetSadFn = GetSAD16;
    }

    // The error at the block's own position
    MinError = GetSadFn(SrcPtr, SourceStride, RefPtr, ReconStride, 0, HUGE_ERROR);
    *BestBlockPtr = RefPtr;
    MV->x = 0;
    MV->y = 0;
    BestX = 0;
    BestY = 0;

    if (cpi->pb.Configuration.VideoFrameWidth < LARGE_FRAME_WIDTH ||
        (MvOffsetX > -48 && MvOffsetX < 48 && MvOffsetY < 48 && MvOffsetY > -48))
    {
        if (MvOffsetX < -15 || MvOffsetX > 15 || MvOffsetY < -15 || MvOffsetY > 15)
            step = 1;
        else
            step = 2;
    }
    else
    {
        step = 0;
    }

    SearchSite = step * 8;
    for (; step < cpi->MVSearchSteps; step++)
    {
        for (i = 0; i < 8; i++)
        {
            CandidateBlockPtr = RefPtr + cpi->MVPixelOffsetY[SearchSite];
            Error = GetSadFn(SrcPtr, SourceStride, CandidateBlockPtr, ReconStride, 0, MinError);

            MvCost = cpi->EstMvCostPtrY[(short)(((MV->y + cpi->MVOffsetY[SearchSite]) << 2) - MvOffsetY)] +
                     cpi->EstMvCostPtrX[(short)(((MV->x + cpi->MVOffsetX[SearchSite]) << 2) - MvOffsetX)];
            Error += MvCost >> 2;
            Error += (MvCost * Error) >> 14;

            if (Error < MinError)
            {
                *BestBlockPtr = CandidateBlockPtr;
                MinError = Error;
                BestX = MV->x + cpi->MVOffsetX[SearchSite];
                BestY = MV->y + cpi->MVOffsetY[SearchSite];
            }
            SearchSite++;
        }

        // Move to the best site of this step
        RefPtr = *BestBlockPtr;
        MV->x = (short)BestX;
        MV->y = (short)BestY;
    }

    // Whole pixels to quarter pixels
    MV->x *= 4;
    MV->y *= 4;

    TotError += MinError;
    ErrCount++;

    return MinError;
}

/**
  \brief Exhaustive whole-pixel search over a 31x31 area (63x63 in a frame at least LARGE_FRAME_WIDTH wide)
         centered on the block's position; the error includes the vector's cost against the nearest vector.
  \param cpi           The encoder instance.
  \param Mode          CODE_INTER_PLUS_MV (previous frame) or CODE_GOLDEN_MV (golden frame).
  \param SrcPtr        The source block or macroblock.
  \param RefPtr        Its position in the reference frame.
  \param MV            Receives the best vector (quarter pixel units).
  \param BestBlockPtr  Receives the best position in the reference frame.
  \param BlockSize     8 for a block, 16 for a macroblock.
  \return              The best error.
*/
// 0x83CE2BE0
unsigned int FindMvViaExhaustSearch(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *SrcPtr, unsigned char *RefPtr,
                                    MOTION_VECTOR *MV, unsigned char **BestBlockPtr, unsigned int BlockSize)
{
    int i;
    int j;
    int MvOffsetX = 0;
    int MvOffsetY = 0;
    int MvMaxExtent;
    int HalfExtent;
    int SourceStride;
    int ReconStride;
    unsigned int Error;
    unsigned int MinError = HUGE_ERROR;
    unsigned int MvCost;
    short x;
    short y;
    unsigned char *RowPtr;
    unsigned char *CandidateBlockPtr;
    unsigned int (*GetSadFn)(unsigned char *, int, unsigned char *, int, unsigned int, unsigned int);

    if (Mode == CODE_INTER_PLUS_MV)
    {
        if (cpi->pb.mbi.NearestMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            MvOffsetX = cpi->pb.mbi.NearestInterMVect.x;
            MvOffsetY = cpi->pb.mbi.NearestInterMVect.y;
        }
    }
    else
    {
        if (cpi->pb.mbi.NearestGMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            MvOffsetX = cpi->pb.mbi.NearestGoldMVect.x;
            MvOffsetY = cpi->pb.mbi.NearestGoldMVect.y;
        }
    }

    if (cpi->pb.Configuration.VideoFrameWidth < LARGE_FRAME_WIDTH)
        MvMaxExtent = 31;
    else
        MvMaxExtent = 63;

    if (BlockSize == 8)
    {
        SourceStride = cpi->pb.mbi.CurrentSourceStride;
        ReconStride = cpi->pb.mbi.CurrentReconStride;
        GetSadFn = GetSAD;
    }
    else
    {
        SourceStride = cpi->pb.Configuration.VideoFrameWidth;
        ReconStride = cpi->pb.Configuration.YStride;
        GetSadFn = GetSAD16;
    }

    // From the top left corner of the area (its rows are always YStride apart)
    HalfExtent = MvMaxExtent / 2;
    RowPtr = RefPtr - (cpi->pb.Configuration.YStride + 1) * HalfExtent;
    y = (short)(-HalfExtent * 4);
    for (i = 0; i < MvMaxExtent; i++)
    {
        CandidateBlockPtr = RowPtr;
        x = (short)(-HalfExtent * 4);
        for (j = 0; j < MvMaxExtent; j++)
        {
            Error = GetSadFn(SrcPtr, SourceStride, CandidateBlockPtr, ReconStride, 0, HUGE_ERROR);

            MvCost = cpi->EstMvCostPtrX[(short)(x - MvOffsetX)] + cpi->EstMvCostPtrY[(short)(y - MvOffsetY)];
            Error += MvCost >> 2;
            Error += (MvCost * Error) >> 14;

            if (Error < MinError)
            {
                MinError = Error;
                *BestBlockPtr = CandidateBlockPtr;
                MV->x = x;
                MV->y = y;
            }

            CandidateBlockPtr++;
            x += 4;
        }

        y += 4;
        RowPtr += cpi->pb.Configuration.YStride;
    }

    return MinError;
}

/**
  \brief Fractional pixel refinement: tries the 8 positions around the vector at the step 1 << BitShift (quarter
         pixel units: 2 for half pixels, 1 for quarter pixels) with bilinear filtering, and moves the vector to the
         best one if it beats MinError.
  \param cpi        The encoder instance.
  \param Mode       CODE_INTER_PLUS_MV (previous frame) or CODE_GOLDEN_MV (golden frame).
  \param SrcPtr     The source block or macroblock.
  \param RefPtr     Its position in the reference frame.
  \param MV         The vector, moved to the best position.
  \param BlockSize  8 for a block, 16 for a macroblock (four blocks).
  \param MinError   The best error, updated.
  \param BitShift   Log2 of the step.
*/
// 0x83CE2DB0
void FindBestFractionalPixelStep(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *SrcPtr, unsigned char *RefPtr,
                                 MOTION_VECTOR *MV, unsigned int BlockSize, unsigned int *MinError,
                                 unsigned char BitShift)
{
    unsigned char BestOffset = 0;
    int MvOffsetY = 0;
    int MvOffsetX = 0;
    int SourceStride;
    int ReconStride;
    unsigned int NumBlocks;
    int LineStep;
    int SourceLineStep;
    unsigned int i;
    unsigned int j;
    int ModX;
    int ModY;
    unsigned int Error;
    unsigned int MvCost;
    MOTION_VECTOR TmpVector;
    unsigned char *RefDataPtr1;
    unsigned char *RefDataPtr2;
    int BlockOffset[4];
    unsigned char *SourceBlock[4];

    if (Mode == CODE_INTER_PLUS_MV)
    {
        if (cpi->pb.mbi.NearestMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            MvOffsetX = cpi->pb.mbi.NearestInterMVect.x;
            MvOffsetY = cpi->pb.mbi.NearestInterMVect.y;
        }
    }
    else
    {
        if (cpi->pb.mbi.NearestGMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            MvOffsetX = cpi->pb.mbi.NearestGoldMVect.x;
            MvOffsetY = cpi->pb.mbi.NearestGoldMVect.y;
        }
    }

    SourceStride = cpi->pb.mbi.CurrentSourceStride;
    ReconStride = cpi->pb.mbi.CurrentReconStride;

    // A macroblock is measured as its four blocks: their source positions, and the steps from one block's
    // reference position to the next (the lower blocks start one line down in an interlaced macroblock)
    if (BlockSize == 8)
    {
        NumBlocks = 1;
    }
    else
    {
        LineStep = cpi->pb.Configuration.YStride;
        NumBlocks = 4;
        SourceLineStep = cpi->pb.Configuration.VideoFrameWidth;
        SourceBlock[1] = SrcPtr + 8;
        if (cpi->pb.mbi.Interlaced != 1)
        {
            SourceLineStep *= 8;
            LineStep *= 8;
        }
        SourceBlock[2] = SrcPtr + SourceLineStep;
        BlockOffset[2] = LineStep - 8;
        SourceBlock[3] = SrcPtr + SourceLineStep + 8;
        BlockOffset[3] = 8;
        BlockOffset[1] = 8;
    }
    SourceBlock[0] = SrcPtr;
    BlockOffset[0] = 0;

    for (i = 1; i < 9; i++)
    {
        TmpVector.x = (short)(MV->x + (cpi->SubPixelXOffset[i] << BitShift));
        TmpVector.y = (short)(MV->y + (cpi->SubPixelYOffset[i] << BitShift));

        GetReconReferencePoints(&cpi->pb, RefPtr, &RefDataPtr1, &RefDataPtr2, &TmpVector);

        ModX = (TmpVector.x & cpi->pb.mbi.MvModMask) * 2;
        ModY = (TmpVector.y & cpi->pb.mbi.MvModMask) * 2;

        Error = 0;
        for (j = 0; j < NumBlocks; j++)
        {
            RefDataPtr1 += BlockOffset[j];
            RefDataPtr2 += BlockOffset[j];
            Error += FiltBlockBilGetSad(SourceBlock[j], SourceStride, RefDataPtr1, RefDataPtr2, ReconStride, ModX,
                                        ModY, HUGE_ERROR);
        }

        MvCost = cpi->EstMvCostPtrX[(short)(TmpVector.x - MvOffsetX)] +
                 cpi->EstMvCostPtrY[(short)(TmpVector.y - MvOffsetY)];
        Error += MvCost >> 2;
        Error += (MvCost * Error) >> 14;

        if (Error < *MinError)
        {
            *MinError = Error;
            BestOffset = (unsigned char)i;
        }
    }

    MV->x += cpi->SubPixelXOffset[BestOffset] << BitShift;
    MV->y += cpi->SubPixelYOffset[BestOffset] << BitShift;
}

/**
  \brief Searches the current macroblock's vector into a reference frame with the selected searches (whole pixel,
         then half and quarter pixel while the error is not 0) and returns its inter error.
  \param cpi          The encoder instance.
  \param Mode         CODE_INTER_PLUS_MV (previous frame) or CODE_GOLDEN_MV (golden frame).
  \param RefFramePtr  The reference frame.
  \param MV           Receives the vector.
  \param TempErrors   Receives the four luma blocks' errors.
  \return             The macroblock's inter error.
*/
// 0x83CE3068
unsigned int GetMBMVInterError(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *RefFramePtr, MOTION_VECTOR *MV,
                               unsigned int *TempErrors)
{
    unsigned char *RefPtr = RefFramePtr + cpi->pb.mbi.Recon;
    unsigned char *SrcPtr = cpi->yuv1ptr + cpi->pb.mbi.Source;
    unsigned char *BestBlockPtr = 0;
    unsigned int MinError;

    MinError = cpi->FindMvViaSearch(cpi, Mode, SrcPtr, RefPtr, MV, &BestBlockPtr, 16);
    if (MinError)
    {
        cpi->FindBestHalfPixelMv(cpi, Mode, SrcPtr, RefPtr, MV, 16, &MinError, 1);
        if (MinError)
            cpi->FindBestQuarterPixelMv(cpi, Mode, SrcPtr, RefPtr, MV, 16, &MinError, 0);
    }

    ClearSysState();

    return GetMBInterError(cpi, cpi->yuv1ptr, RefFramePtr, MV, TempErrors);
}

/**
  \brief As GetMBMVInterError, with the exhaustive whole-pixel search.
  \param cpi          The encoder instance.
  \param Mode         CODE_INTER_PLUS_MV (previous frame) or CODE_GOLDEN_MV (golden frame).
  \param RefFramePtr  The reference frame.
  \param MV           Receives the vector.
  \param TempErrors   Receives the four luma blocks' errors.
  \return             The macroblock's inter error.
*/
// 0x83CE3180
unsigned int GetMBMVExhaustiveSearch(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *RefFramePtr,
                                     MOTION_VECTOR *MV, unsigned int *TempErrors)
{
    unsigned char *RefPtr = RefFramePtr + cpi->pb.mbi.Recon;
    unsigned char *SrcPtr = cpi->yuv1ptr + cpi->pb.mbi.Source;
    unsigned char *BestBlockPtr;
    unsigned int MinError;

    MinError = FindMvViaExhaustSearch(cpi, Mode, SrcPtr, RefPtr, MV, &BestBlockPtr, 16);
    if (MinError)
    {
        cpi->FindBestHalfPixelMv(cpi, Mode, SrcPtr, RefPtr, MV, 16, &MinError, 1);
        if (MinError)
            cpi->FindBestQuarterPixelMv(cpi, Mode, SrcPtr, RefPtr, MV, 16, &MinError, 0);
    }

    ClearSysState();

    return GetMBInterError(cpi, cpi->yuv1ptr, RefFramePtr, MV, TempErrors);
}

/**
  \brief Searches the current block's vector into the previous frame (exhaustive whole-pixel search, then half and
         quarter pixel) and returns its inter error.
  \param cpi          The encoder instance.
  \param RefFramePtr  The reference frame.
  \param MV           Receives the vector.
  \return             The block's inter error.
*/
// 0x83CE3280
unsigned int GetBMVExhaustiveSearch(CP_INSTANCE *cpi, unsigned char *RefFramePtr, MOTION_VECTOR *MV)
{
    unsigned char *SrcPtr = cpi->yuv1ptr + cpi->pb.mbi.Source;
    unsigned char *RefPtr = RefFramePtr + cpi->pb.mbi.Recon;
    unsigned char *BestBlockPtr;
    unsigned int MinError;

    MinError = FindMvViaExhaustSearch(cpi, CODE_INTER_PLUS_MV, SrcPtr, RefPtr, MV, &BestBlockPtr, 8);
    if (MinError)
    {
        cpi->FindBestHalfPixelMv(cpi, CODE_INTER_PLUS_MV, SrcPtr, RefPtr, MV, 8, &MinError, 1);
        if (MinError)
            cpi->FindBestQuarterPixelMv(cpi, CODE_INTER_PLUS_MV, SrcPtr, RefPtr, MV, 8, &MinError, 0);
    }

    return GetInterError2(&cpi->pb, SrcPtr, RefPtr, MV);
}

/**
  \brief Searches the current block's vector into the previous frame with the selected searches and returns its
         inter error.
  \param cpi          The encoder instance.
  \param RefFramePtr  The reference frame.
  \param MV           Receives the vector.
  \return             The block's inter error.
*/
// 0x83CE3360
unsigned int GetBMVSearch(CP_INSTANCE *cpi, unsigned char *RefFramePtr, MOTION_VECTOR *MV)
{
    unsigned char *SrcPtr = cpi->yuv1ptr + cpi->pb.mbi.Source;
    unsigned char *RefPtr = RefFramePtr + cpi->pb.mbi.Recon;
    unsigned char *BestBlockPtr = 0;
    unsigned int MinError;

    MinError = cpi->FindMvViaSearch(cpi, CODE_INTER_PLUS_MV, SrcPtr, RefPtr, MV, &BestBlockPtr, 8);
    if (MinError)
    {
        cpi->FindBestHalfPixelMv(cpi, CODE_INTER_PLUS_MV, SrcPtr, RefPtr, MV, 8, &MinError, 1);
        if (MinError)
            cpi->FindBestQuarterPixelMv(cpi, CODE_INTER_PLUS_MV, SrcPtr, RefPtr, MV, 8, &MinError, 0);
    }

    return GetInterError2(&cpi->pb, SrcPtr, RefPtr, MV);
}

/**
  \brief Whole-pixel diamond search: as FindMvVia3StepSearch, with the 4 diamond sites of each step
         (InitDSMotionCompensation).
  \param cpi           The encoder instance.
  \param Mode          CODE_INTER_PLUS_MV (previous frame) or CODE_GOLDEN_MV (golden frame).
  \param SrcPtr        The source block or macroblock.
  \param RefPtr        Its position in the reference frame.
  \param MV            Receives the best vector (quarter pixel units).
  \param BestBlockPtr  Receives the best position in the reference frame.
  \param BlockSize     8 for a block, 16 for a macroblock.
  \return              The best error.
*/
// 0x83CE3458
unsigned int FindMvViaDiamondSearch(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *SrcPtr, unsigned char *RefPtr,
                                    MOTION_VECTOR *MV, unsigned char **BestBlockPtr, unsigned int BlockSize)
{
    int step;
    int i;
    int SearchSite;
    int MvOffsetX = 0;
    int MvOffsetY = 0;
    int SourceStride;
    int ReconStride;
    unsigned int Error;
    unsigned int MinError;
    unsigned int MvCost;
    int BestX;
    int BestY;
    unsigned char *CandidateBlockPtr;
    unsigned int (*GetSadFn)(unsigned char *, int, unsigned char *, int, unsigned int, unsigned int);

    if (Mode == CODE_INTER_PLUS_MV)
    {
        if (cpi->pb.mbi.NearestMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            MvOffsetX = cpi->pb.mbi.NearestInterMVect.x;
            MvOffsetY = cpi->pb.mbi.NearestInterMVect.y;
        }
    }
    else
    {
        if (cpi->pb.mbi.NearestGMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            MvOffsetX = cpi->pb.mbi.NearestGoldMVect.x;
            MvOffsetY = cpi->pb.mbi.NearestGoldMVect.y;
        }
    }

    if (BlockSize == 8)
    {
        SourceStride = cpi->pb.mbi.CurrentSourceStride;
        ReconStride = cpi->pb.mbi.CurrentReconStride;
        GetSadFn = GetSAD;
    }
    else
    {
        ReconStride = cpi->pb.Configuration.YStride;
        SourceStride = cpi->pb.Configuration.VideoFrameWidth;
        GetSadFn = GetSAD16;
    }

    MinError = GetSadFn(SrcPtr, SourceStride, RefPtr, ReconStride, 0, HUGE_ERROR);
    *BestBlockPtr = RefPtr;
    MV->x = 0;
    MV->y = 0;
    BestX = 0;
    BestY = 0;

    if (cpi->pb.Configuration.VideoFrameWidth < LARGE_FRAME_WIDTH ||
        (MvOffsetX > -48 && MvOffsetX < 48 && MvOffsetY < 48 && MvOffsetY > -48))
    {
        if (MvOffsetX < -15 || MvOffsetX > 15 || MvOffsetY < -15 || MvOffsetY > 15)
            step = 1;
        else
            step = 2;
    }
    else
    {
        step = 0;
    }

    SearchSite = step * 4;
    for (; step < cpi->DSMVSearchSteps; step++)
    {
        for (i = 0; i < 4; i++)
        {
            CandidateBlockPtr = RefPtr + cpi->DSMVPixelOffsetY[SearchSite];
            Error = GetSadFn(SrcPtr, SourceStride, CandidateBlockPtr, ReconStride, 0, MinError);

            // Binary bug, kept: the vector cost is that of the 3-step search's site (MVOffsetX/Y), not of the
            // diamond site tried.
            MvCost = cpi->EstMvCostPtrY[(short)(((cpi->MVOffsetY[SearchSite] + MV->y) << 2) - MvOffsetY)] +
                     cpi->EstMvCostPtrX[(short)(((MV->x + cpi->MVOffsetX[SearchSite]) << 2) - MvOffsetX)];
            Error += MvCost >> 2;
            Error += (MvCost * Error) >> 14;

            if (Error < MinError)
            {
                *BestBlockPtr = CandidateBlockPtr;
                MinError = Error;
                BestX = cpi->DSMVOffsetX[SearchSite] + MV->x;
                BestY = cpi->DSMVOffsetY[SearchSite] + MV->y;
            }
            SearchSite++;
        }

        RefPtr = *BestBlockPtr;
        MV->x = (short)BestX;
        MV->y = (short)BestY;
    }

    MV->x *= 4;
    MV->y *= 4;

    TotError += MinError;
    ErrCount++;

    return MinError;
}

/**
  \brief The fractional pixel refinement when it is switched off: does nothing.
  \param cpi        The encoder instance.
  \param Mode       Not used.
  \param SrcPtr     Not used.
  \param RefPtr     Not used.
  \param MV         Not used.
  \param BlockSize  Not used.
  \param MinError   Not used.
  \param BitShift   Not used.
*/
// 0x83CE3700
void SkipFractionalPixelStep(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *SrcPtr, unsigned char *RefPtr,
                             MOTION_VECTOR *MV, unsigned int BlockSize, unsigned int *MinError,
                             unsigned char BitShift)
{
    (void)cpi;
    (void)Mode;
    (void)SrcPtr;
    (void)RefPtr;
    (void)MV;
    (void)BlockSize;
    (void)MinError;
    (void)BitShift;
}

/**
  \brief The sum of absolute differences of a block against its bilinear filtered prediction.
  \param SrcPtr         The source block.
  \param SrcStride      The source line length.
  \param ReconPtr1      The first reference point.
  \param ReconPtr2      The second reference point.
  \param PixelsPerLine  The reference line length.
  \param ModX           The horizontal filter position.
  \param ModY           The vertical filter position.
  \param BestSoFar      The best sum so far (GetSAD stops past it).
  \return               The sum.
*/
// 0x83CE3708
unsigned int FiltBlockBilGetSad_C(unsigned char *SrcPtr, int SrcStride, unsigned char *ReconPtr1,
                                  unsigned char *ReconPtr2, int PixelsPerLine, int ModX, int ModY,
                                  unsigned int BestSoFar)
{
    unsigned char FilteredBlock[256];

    FilterBlockBil_8(ReconPtr1, ReconPtr2, FilteredBlock, PixelsPerLine, ModX, ModY);

    return GetSAD(SrcPtr, SrcStride, FilteredBlock, BLOCK_HEIGHT_WIDTH, 0, BestSoFar);
}

/**
  \brief Builds the 3-step search sites (per step the 8 sites around the center at the step's length: 16, 8, 4, 2,
         1) with their frame buffer offsets, the fractional pixel refinement's 9 positions, the diamond search
         sites, and selects the default searches (3-step, then fractional steps).
  \param cpi  The encoder instance.
*/
// 0x83CE3778
void InitMotionCompensation(CP_INSTANCE *cpi)
{
    int i;
    int SearchSite = 0;
    int Len;
    int LineStepY = (INT32)cpi->pb.Configuration.YStride;

    Len = 16;

    // The center, then the 8 neighbors of the fractional refinement
    cpi->SubPixelXOffset[0] = 0;
    cpi->SubPixelXOffset[1] = 0;
    cpi->SubPixelXOffset[2] = -1;
    cpi->SubPixelXOffset[3] = 1;
    cpi->SubPixelXOffset[4] = 0;
    cpi->SubPixelXOffset[5] = -1;
    cpi->SubPixelXOffset[6] = 1;
    cpi->SubPixelXOffset[7] = -1;
    cpi->SubPixelXOffset[8] = 1;

    cpi->SubPixelYOffset[0] = 0;
    cpi->SubPixelYOffset[1] = -1;
    cpi->SubPixelYOffset[2] = 0;
    cpi->SubPixelYOffset[3] = 0;
    cpi->SubPixelYOffset[4] = 1;
    cpi->SubPixelYOffset[5] = -1;
    cpi->SubPixelYOffset[6] = -1;
    cpi->SubPixelYOffset[7] = 1;
    cpi->SubPixelYOffset[8] = 1;

    cpi->MVSearchSteps = 0;
    while (Len > 0)
    {
        cpi->MVSearchSteps += 1;

        cpi->MVOffsetX[SearchSite] = -Len;
        cpi->MVOffsetY[SearchSite++] = -Len;
        cpi->MVOffsetX[SearchSite] = 0;
        cpi->MVOffsetY[SearchSite++] = -Len;
        cpi->MVOffsetX[SearchSite] = Len;
        cpi->MVOffsetY[SearchSite++] = -Len;
        cpi->MVOffsetX[SearchSite] = -Len;
        cpi->MVOffsetY[SearchSite++] = 0;
        cpi->MVOffsetX[SearchSite] = Len;
        cpi->MVOffsetY[SearchSite++] = 0;
        cpi->MVOffsetX[SearchSite] = -Len;
        cpi->MVOffsetY[SearchSite++] = Len;
        cpi->MVOffsetX[SearchSite] = 0;
        cpi->MVOffsetY[SearchSite++] = Len;
        cpi->MVOffsetX[SearchSite] = Len;
        cpi->MVOffsetY[SearchSite++] = Len;

        Len /= 2;
    }

    for (i = SearchSite - 1; i >= 0; i--)
        cpi->MVPixelOffsetY[i] = (cpi->MVOffsetY[i] * LineStepY) + cpi->MVOffsetX[i];

    InitDSMotionCompensation(cpi);

    cpi->FindMvViaSearch = FindMvVia3StepSearch;
    cpi->FindBestHalfPixelMv = FindBestFractionalPixelStep;
    cpi->FindBestQuarterPixelMv = FindBestFractionalPixelStep;
}
