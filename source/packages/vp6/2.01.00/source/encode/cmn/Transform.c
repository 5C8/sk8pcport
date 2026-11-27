// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's prediction error of an 8x8 block, the forward transform's input: source minus prediction (one
/// reference block, the average of two, or 128 for intra), optionally with the source smoothed by a 3x3 filter where
/// that brings it closer to the prediction; and the test for an all-zero block.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter names are
/// Skate 2's where it has them; the filtered functions are not in Skate 2, their names are reconstructions). The
/// unfiltered functions follow VP3's SUB8 family, whose canvas update (old_ptr1, new_ptr1) VP6 no longer does.

#include <stdlib.h>

#include "../../decode/cmn/compdll.h"

/// Pixels per row and rows of a block.
#define BLOCK_HEIGHT_WIDTH      8

/// Source pixels this close to the prediction are taken as they are; others may be replaced by the filtered value.
#define FILTER_THRESHOLD        4

/// The 3x3 filter: nine weights (the row above, the pixel's row, the row below, each left to right), then the divisor.
#define FILTER_TAPS             9

/// The 3x3 filter applied to the source pixel at Ptr (rows Stride apart).
#define FILTER_3X3(Ptr, Stride, Filter)                                                                            \
    (((Ptr)[-(Stride) - 1] * (Filter)[0] + (Ptr)[-(Stride)] * (Filter)[1] + (Ptr)[-(Stride) + 1] * (Filter)[2] +   \
      (Ptr)[-1] * (Filter)[3] + (Ptr)[0] * (Filter)[4] + (Ptr)[1] * (Filter)[5] +                                \
      (Ptr)[(Stride) - 1] * (Filter)[6] + (Ptr)[(Stride)] * (Filter)[7] + (Ptr)[(Stride) + 1] * (Filter)[8]) /    \
     (Filter)[FILTER_TAPS])

/**
  \brief The prediction error of a block predicted from one reference block.
  \param FiltPtr      The source block.
  \param ReconPtr     The prediction.
  \param DctInputPtr  The 64 errors.
  \param old_ptr1     Unused.
  \param new_ptr1     Unused.
  \param SourceStride The source's row distance.
  \param ReconStride  The prediction's row distance.
*/
// 0x83CED088
void SUB8(unsigned char *FiltPtr, unsigned char *ReconPtr, short *DctInputPtr, unsigned char *old_ptr1,
          unsigned char *new_ptr1, int SourceStride, int ReconStride)
{
    int i;

    for (i = 0; i < BLOCK_HEIGHT_WIDTH; i++)
    {
        DctInputPtr[0] = (short)((int)FiltPtr[0] - (int)ReconPtr[0]);
        DctInputPtr[1] = (short)((int)FiltPtr[1] - (int)ReconPtr[1]);
        DctInputPtr[2] = (short)((int)FiltPtr[2] - (int)ReconPtr[2]);
        DctInputPtr[3] = (short)((int)FiltPtr[3] - (int)ReconPtr[3]);
        DctInputPtr[4] = (short)((int)FiltPtr[4] - (int)ReconPtr[4]);
        DctInputPtr[5] = (short)((int)FiltPtr[5] - (int)ReconPtr[5]);
        DctInputPtr[6] = (short)((int)FiltPtr[6] - (int)ReconPtr[6]);
        DctInputPtr[7] = (short)((int)FiltPtr[7] - (int)ReconPtr[7]);

        FiltPtr += SourceStride;
        ReconPtr += ReconStride;
        DctInputPtr += BLOCK_HEIGHT_WIDTH;
    }
}

/**
  \brief The prediction error of an intra block (the prediction is 128).
  \param FiltPtr      The source block.
  \param DctInputPtr  The 64 errors.
  \param old_ptr1     Unused.
  \param new_ptr1     Unused.
  \param SourceStride The source's row distance.
*/
// 0x83CED2C0
void SUB8_128(unsigned char *FiltPtr, short *DctInputPtr, unsigned char *old_ptr1, unsigned char *new_ptr1,
              int SourceStride)
{
    int i;

    for (i = 0; i < BLOCK_HEIGHT_WIDTH; i++)
    {
        DctInputPtr[0] = (short)((int)FiltPtr[0] - 128);
        DctInputPtr[1] = (short)((int)FiltPtr[1] - 128);
        DctInputPtr[2] = (short)((int)FiltPtr[2] - 128);
        DctInputPtr[3] = (short)((int)FiltPtr[3] - 128);
        DctInputPtr[4] = (short)((int)FiltPtr[4] - 128);
        DctInputPtr[5] = (short)((int)FiltPtr[5] - 128);
        DctInputPtr[6] = (short)((int)FiltPtr[6] - 128);
        DctInputPtr[7] = (short)((int)FiltPtr[7] - 128);

        FiltPtr += SourceStride;
        DctInputPtr += BLOCK_HEIGHT_WIDTH;
    }
}

/**
  \brief The prediction error of a block predicted from the average of two reference blocks (a half pixel vector).
  \param FiltPtr      The source block.
  \param ReconPtr1    The first prediction.
  \param ReconPtr2    The second prediction.
  \param DctInputPtr  The 64 errors.
  \param old_ptr1     Unused.
  \param new_ptr1     Unused.
  \param SourceStride The source's row distance.
  \param ReconStride  The predictions' row distance.
*/
// 0x83CED340
void SUB8AV2(unsigned char *FiltPtr, unsigned char *ReconPtr1, unsigned char *ReconPtr2, short *DctInputPtr,
             unsigned char *old_ptr1, unsigned char *new_ptr1, int SourceStride, int ReconStride)
{
    int i;

    for (i = 0; i < BLOCK_HEIGHT_WIDTH; i++)
    {
        DctInputPtr[0] = (short)((int)FiltPtr[0] - (((int)ReconPtr1[0] + (int)ReconPtr2[0]) / 2));
        DctInputPtr[1] = (short)((int)FiltPtr[1] - (((int)ReconPtr1[1] + (int)ReconPtr2[1]) / 2));
        DctInputPtr[2] = (short)((int)FiltPtr[2] - (((int)ReconPtr1[2] + (int)ReconPtr2[2]) / 2));
        DctInputPtr[3] = (short)((int)FiltPtr[3] - (((int)ReconPtr1[3] + (int)ReconPtr2[3]) / 2));
        DctInputPtr[4] = (short)((int)FiltPtr[4] - (((int)ReconPtr1[4] + (int)ReconPtr2[4]) / 2));
        DctInputPtr[5] = (short)((int)FiltPtr[5] - (((int)ReconPtr1[5] + (int)ReconPtr2[5]) / 2));
        DctInputPtr[6] = (short)((int)FiltPtr[6] - (((int)ReconPtr1[6] + (int)ReconPtr2[6]) / 2));
        DctInputPtr[7] = (short)((int)FiltPtr[7] - (((int)ReconPtr1[7] + (int)ReconPtr2[7]) / 2));

        FiltPtr += SourceStride;
        ReconPtr1 += ReconStride;
        ReconPtr2 += ReconStride;
        DctInputPtr += BLOCK_HEIGHT_WIDTH;
    }
}

/**
  \brief Tests whether a block's 64 coefficients are all zero.
  \param DctData  The coefficients.
  \return         1 when all are zero, else 0.
*/
// 0x83CED470
int AllZeroDctData(short *DctData)
{
    UINT32 i;

    for (i = 0; i < 64; i++)
    {
        if (DctData[i] != 0)
            return 0;
    }

    return 1;
}

/**
  \brief The prediction error of a block, with each source pixel that differs from the prediction by more than
         FILTER_THRESHOLD replaced by its 3x3 filtered value when that brings it closer (by more than the threshold).
  \param FiltPtr      The source block (the filter reads one pixel around it).
  \param ReconPtr     The prediction.
  \param DctInputPtr  The 64 errors.
  \param SourceStride The source's row distance.
  \param ReconStride  The prediction's row distance.
  \param Filter       The filter's nine weights and divisor.
*/
// 0x83CED4A8
void Sub8Filtered(unsigned char *FiltPtr, unsigned char *ReconPtr, short *DctInputPtr, int SourceStride,
                  int ReconStride, int *Filter)
{
    int i;
    int j;
    int Diff;
    int FilteredDiff;

    for (i = 0; i < BLOCK_HEIGHT_WIDTH; i++)
    {
        for (j = 0; j < BLOCK_HEIGHT_WIDTH; j++)
        {
            Diff = abs(FiltPtr[j] - ReconPtr[j]);
            if (Diff > FILTER_THRESHOLD)
            {
                FilteredDiff = FILTER_3X3(&FiltPtr[j], SourceStride, Filter) - ReconPtr[j];
                if (abs(FilteredDiff) + FILTER_THRESHOLD < Diff)
                    DctInputPtr[j] = (short)FilteredDiff;
                else
                    DctInputPtr[j] = (short)(FiltPtr[j] - ReconPtr[j]);
            }
            else
            {
                DctInputPtr[j] = (short)(FiltPtr[j] - ReconPtr[j]);
            }
        }

        FiltPtr += SourceStride;
        ReconPtr += ReconStride;
        DctInputPtr += BLOCK_HEIGHT_WIDTH;
    }
}

/**
  \brief The prediction error of an intra block with the source 3x3 filtered (the prediction is 128).
  \param FiltPtr      The source block (the filter reads one pixel around it).
  \param DctInputPtr  The 64 errors.
  \param SourceStride The source's row distance.
  \param Filter       The filter's nine weights and divisor.
*/
// 0x83CED950
void Sub8_128Filtered(unsigned char *FiltPtr, short *DctInputPtr, int SourceStride, int *Filter)
{
    int i;
    int j;

    for (i = 0; i < BLOCK_HEIGHT_WIDTH; i++)
    {
        for (j = 0; j < BLOCK_HEIGHT_WIDTH; j++)
            DctInputPtr[j] = (short)(FILTER_3X3(&FiltPtr[j], SourceStride, Filter) - 128);

        FiltPtr += SourceStride;
        DctInputPtr += BLOCK_HEIGHT_WIDTH;
    }
}
