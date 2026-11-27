// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Shared reconstruction helpers of the VP6 codec: block unpacking and differencing, the 4-tap and bilinear
/// motion compensation filters (16-bit output for the reconstruction, 8-bit output for the encoder's searches) and
/// the function pointers the machine-specific configuration installs.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (the binary's __FILE__
/// names it vputil.c; it was compiled as C++). Parameter names are Skate 2's (vp6 2.02.01) where it has the function,
/// local names Skate It's; the others are reconstructions. Functions start on the lines Skate 2 and Skate It give;
/// the assert sits on line 950, the line the binary passes.

#include "vp6/type_aliases.h"

#include <assert.h>

#include "pbdll.h"

/// Width and height of a block, in pixels.
#define BLOCK_HEIGHT_WIDTH  8

/// Fixed-point precision of the filter taps: the taps of a filter add up to 1 << FILTER_SHIFT.
#define FILTER_SHIFT        7
#define FILTER_ROUNDING     (1 << (FILTER_SHIFT - 1))

/// Bilinear filter taps per eighth-pixel offset (0 .. 7) of a motion vector: the weights of the pixel and of its
/// right or lower neighbour.
static int BilinearFilters[8][2] =
{
    { 128,   0 },
    { 112,  16 },
    {  96,  32 },
    {  80,  48 },
    {  64,  64 },
    {  48,  80 },
    {  32,  96 },
    {  16, 112 }
};

/// Encoder: 8-bit bilinear prediction of a block (FilterBlockBil_8_C on this platform).
void (*FilterBlockBil_8)(UINT8 *ReconPtr1, UINT8 *ReconPtr2, UINT8 *ReconRefPtr, UINT32 PixelsPerLine, INT32 ModX,
                         INT32 ModY);
/// Encoder: forward DCT of a block.
void (*fdct_short)(INT16 *InputData, INT16 *OutputData);
/// Restores the processor state after vector code (ClearSysState_C).
void (*ClearSysState)(void);
/// Encoder: difference between a source block and its prediction (SubtractBlock_C).
void (*SubtractBlock)(UINT8 *SrcBlock, INT16 *DestPtr, UINT32 LineStep);
/// Inverse DCT for each number of coded coefficients (0 .. 64) of a block.
void (*idctc[65])(INT16 *InputData, INT16 *QuantMatrix, INT16 *OutputData);




































































































/**
  \brief Restores the processor state after vector code: nothing to do in C.
*/
// 0x83CD0C38
void ClearSysState_C(void)
{
}


























































/**
  \brief Copies an 8x8 block of pixels into 16-bit samples.
  \param ReconPtr            The top left pixel of the block.
  \param ReconRefPtr         Receives the 64 samples, row by row.
  \param ReconPixelsPerLine  Stride of the pixels.
*/
// 0x83CD0C40
void UnpackBlock_C(UINT8 *ReconPtr, INT16 *ReconRefPtr, UINT32 ReconPixelsPerLine)
{
    UINT32 i;

    for (i = 0; i < BLOCK_HEIGHT_WIDTH; i++)
    {
        ReconRefPtr[0] = ReconPtr[0];
        ReconRefPtr[1] = ReconPtr[1];
        ReconRefPtr[2] = ReconPtr[2];
        ReconRefPtr[3] = ReconPtr[3];
        ReconRefPtr[4] = ReconPtr[4];
        ReconRefPtr[5] = ReconPtr[5];
        ReconRefPtr[6] = ReconPtr[6];
        ReconRefPtr[7] = ReconPtr[7];

        ReconPtr += ReconPixelsPerLine;
        ReconRefPtr += BLOCK_HEIGHT_WIDTH;
    }
}

















/**
  \brief Subtracts a prediction from an 8x8 block of source pixels.
  \param SrcBlock  The top left pixel of the source block.
  \param DestPtr   The 64 prediction samples, row by row; receives the differences (source minus prediction).
  \param LineStep  Stride of the source pixels.
*/
// 0x83CD0CA0
void SubtractBlock_C(UINT8 *SrcBlock, INT16 *DestPtr, UINT32 LineStep)
{
    UINT32 i;

    for (i = 0; i < BLOCK_HEIGHT_WIDTH; i++)
    {
        DestPtr[0] = (INT16)(SrcBlock[0] - DestPtr[0]);
        DestPtr[1] = (INT16)(SrcBlock[1] - DestPtr[1]);
        DestPtr[2] = (INT16)(SrcBlock[2] - DestPtr[2]);
        DestPtr[3] = (INT16)(SrcBlock[3] - DestPtr[3]);
        DestPtr[4] = (INT16)(SrcBlock[4] - DestPtr[4]);
        DestPtr[5] = (INT16)(SrcBlock[5] - DestPtr[5]);
        DestPtr[6] = (INT16)(SrcBlock[6] - DestPtr[6]);
        DestPtr[7] = (INT16)(SrcBlock[7] - DestPtr[7]);

        SrcBlock += LineStep;
        DestPtr += BLOCK_HEIGHT_WIDTH;
    }
}





































































































/**
  \brief Initializes the module: the inverse DCT constants and the machine-specific function pointers.
*/
// 0x83CD0F00
void InitVPUtil(void)
{
    fillidctconstants();
    UtilMachineSpecificConfig();
}





































/**
  \brief Applies a 4-tap filter along one direction (horizontal for a pixel step of 1, vertical for a stride),
         clamping to 0 .. 255.
  \param SrcPtr            The first source pixel.
  \param OutputPtr         Receives OutputHeight rows of OutputWidth samples.
  \param SrcPixelsPerLine  Stride of the source pixels.
  \param PixelStep         Distance between the pixels the filter combines.
  \param OutputHeight      Number of rows.
  \param OutputWidth       Number of samples per row.
  \param Filter            The four taps, for the pixels at -1, 0, 1 and 2 steps.
*/
// 0x83CD0F28
void FilterBlock1d(UINT8 *SrcPtr, UINT16 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep, UINT32 OutputHeight,
                   UINT32 OutputWidth, INT32 *Filter)
{
    UINT32 i;
    UINT32 j;
    INT32 Temp;

    for (i = 0; i < OutputHeight; i++)
    {
        for (j = 0; j < OutputWidth; j++)
        {
            Temp = (int)SrcPtr[-(int)PixelStep] * Filter[0] +
                   (int)SrcPtr[0] * Filter[1] +
                   (int)SrcPtr[PixelStep] * Filter[2] +
                   (int)SrcPtr[2 * PixelStep] * Filter[3] +
                   FILTER_ROUNDING;
            Temp = Temp >> FILTER_SHIFT;

            if (Temp < 0)
                Temp = 0;
            else if (Temp > 255)
                Temp = 255;

            OutputPtr[j] = (UINT16)Temp;
            SrcPtr++;
        }

        SrcPtr += SrcPixelsPerLine - OutputWidth;
        OutputPtr += OutputWidth;
    }
}





























/**
  \brief First pass of the 2-D 4-tap filter: FilterBlock1d into 32-bit intermediate samples.
  \param SrcPtr            The first source pixel.
  \param OutputPtr         Receives OutputHeight rows of OutputWidth samples.
  \param SrcPixelsPerLine  Stride of the source pixels.
  \param PixelStep         Distance between the pixels the filter combines.
  \param OutputHeight      Number of rows.
  \param OutputWidth       Number of samples per row.
  \param Filter            The four taps.
*/
// 0x83CD0FF8
void FilterBlock2dFirstPass(UINT8 *SrcPtr, INT32 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                            UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter)
{
    UINT32 i;
    UINT32 j;
    INT32 Temp;

    for (i = 0; i < OutputHeight; i++)
    {
        for (j = 0; j < OutputWidth; j++)
        {
            Temp = (int)SrcPtr[-(int)PixelStep] * Filter[0] +
                   (int)SrcPtr[0] * Filter[1] +
                   (int)SrcPtr[PixelStep] * Filter[2] +
                   (int)SrcPtr[2 * PixelStep] * Filter[3] +
                   FILTER_ROUNDING;
            Temp = Temp >> FILTER_SHIFT;

            if (Temp < 0)
                Temp = 0;
            else if (Temp > 255)
                Temp = 255;

            OutputPtr[j] = Temp;
            SrcPtr++;
        }

        SrcPtr += SrcPixelsPerLine - OutputWidth;
        OutputPtr += OutputWidth;
    }
}





























/**
  \brief Second pass of the 2-D 4-tap filter: filters the intermediate samples into 16-bit output.
  \param SrcPtr            The first intermediate sample.
  \param OutputPtr         Receives OutputHeight rows of OutputWidth samples.
  \param SrcPixelsPerLine  Stride of the intermediate samples.
  \param PixelStep         Distance between the samples the filter combines.
  \param OutputHeight      Number of rows.
  \param OutputWidth       Number of samples per row.
  \param Filter            The four taps.
*/
// 0x83CD10C8
void FilterBlock2dSecondPass(INT32 *SrcPtr, UINT16 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                             UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter)
{
    UINT32 i;
    UINT32 j;
    INT32 Temp;

    for (i = 0; i < OutputHeight; i++)
    {
        for (j = 0; j < OutputWidth; j++)
        {
            Temp = SrcPtr[-(int)PixelStep] * Filter[0] +
                   SrcPtr[0] * Filter[1] +
                   SrcPtr[PixelStep] * Filter[2] +
                   SrcPtr[2 * PixelStep] * Filter[3] +
                   FILTER_ROUNDING;
            Temp = Temp >> FILTER_SHIFT;

            if (Temp < 0)
                Temp = 0;
            else if (Temp > 255)
                Temp = 255;

            OutputPtr[j] = (UINT16)Temp;
            SrcPtr++;
        }

        SrcPtr += SrcPixelsPerLine - OutputWidth;
        OutputPtr += OutputWidth;
    }
}
























/**
  \brief Filters an 8x8 block with the 4-tap filter in both directions: horizontally into 11 rows (one above the
         block, two below, for the vertical taps), then vertically.
  \param SrcPtr            The top left pixel of the block.
  \param OutputPtr         Receives the 64 samples, row by row.
  \param SrcPixelsPerLine  Stride of the source pixels.
  \param HFilter           The horizontal taps.
  \param VFilter           The vertical taps.
*/
// 0x83CD1198
void FilterBlock2d(UINT8 *SrcPtr, UINT16 *OutputPtr, UINT32 SrcPixelsPerLine, INT32 *HFilter, INT32 *VFilter)
{
    INT32 Intermediate[(BLOCK_HEIGHT_WIDTH + 3) * BLOCK_HEIGHT_WIDTH];

    FilterBlock2dFirstPass(SrcPtr - SrcPixelsPerLine, Intermediate, SrcPixelsPerLine, 1, BLOCK_HEIGHT_WIDTH + 3,
                           BLOCK_HEIGHT_WIDTH, HFilter);
    FilterBlock2dSecondPass(Intermediate + BLOCK_HEIGHT_WIDTH, OutputPtr, BLOCK_HEIGHT_WIDTH, BLOCK_HEIGHT_WIDTH,
                            BLOCK_HEIGHT_WIDTH, BLOCK_HEIGHT_WIDTH, VFilter);
}

/**
  \brief Applies a bilinear filter along one direction into 16-bit samples.
  \param SrcPtr            The first source pixel.
  \param OutputPtr         Receives OutputHeight rows of OutputWidth samples.
  \param SrcPixelsPerLine  Stride of the source pixels.
  \param PixelStep         Distance to the second pixel the filter combines.
  \param OutputHeight      Number of rows.
  \param OutputWidth       Number of samples per row.
  \param Filter            The two taps.
*/
// 0x83CD1208
void FilterBlock1dBil(UINT8 *SrcPtr, UINT16 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                      UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter)
{
    UINT32 i;
    UINT32 j;

    for (i = 0; i < OutputHeight; i++)
    {
        for (j = 0; j < OutputWidth; j++)
        {
            // The taps are not negative, so the result needs no clamping.
            OutputPtr[j] = (UINT16)(((int)SrcPtr[0] * Filter[0] + (int)SrcPtr[PixelStep] * Filter[1] +
                                     FILTER_ROUNDING) >> FILTER_SHIFT);
            SrcPtr++;
        }

        SrcPtr += SrcPixelsPerLine - OutputWidth;
        OutputPtr += OutputWidth;
    }
}

/**
  \brief First pass of the 2-D bilinear filter: FilterBlock1dBil into 32-bit intermediate samples.
  \param SrcPtr            The first source pixel.
  \param OutputPtr         Receives OutputHeight rows of OutputWidth samples.
  \param SrcPixelsPerLine  Stride of the source pixels.
  \param PixelStep         Distance to the second pixel the filter combines.
  \param OutputHeight      Number of rows.
  \param OutputWidth       Number of samples per row.
  \param Filter            The two taps.
*/
// 0x83CD1288
void FilterBlock2dBil_FirstPass(UINT8 *SrcPtr, INT32 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                                UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter)
{
    UINT32 i;
    UINT32 j;

    for (i = 0; i < OutputHeight; i++)
    {
        for (j = 0; j < OutputWidth; j++)
        {
            OutputPtr[j] = ((int)SrcPtr[0] * Filter[0] + (int)SrcPtr[PixelStep] * Filter[1] + FILTER_ROUNDING) >>
                           FILTER_SHIFT;
            SrcPtr++;
        }

        SrcPtr += SrcPixelsPerLine - OutputWidth;
        OutputPtr += OutputWidth;
    }
}

/**
  \brief Second pass of the 2-D bilinear filter: filters the intermediate samples into 16-bit output.
  \param SrcPtr            The first intermediate sample.
  \param OutputPtr         Receives OutputHeight rows of OutputWidth samples.
  \param SrcPixelsPerLine  Stride of the intermediate samples.
  \param PixelStep         Distance to the second sample the filter combines.
  \param OutputHeight      Number of rows.
  \param OutputWidth       Number of samples per row.
  \param Filter            The two taps.
*/
// 0x83CD1308
void FilterBlock2dBil_SecondPass(INT32 *SrcPtr, UINT16 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                                 UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter)
{
    UINT32 i;
    UINT32 j;

    for (i = 0; i < OutputHeight; i++)
    {
        for (j = 0; j < OutputWidth; j++)
        {
            OutputPtr[j] = (UINT16)((SrcPtr[0] * Filter[0] + SrcPtr[PixelStep] * Filter[1] + FILTER_ROUNDING) >>
                                    FILTER_SHIFT);
            SrcPtr++;
        }

        SrcPtr += SrcPixelsPerLine - OutputWidth;
        OutputPtr += OutputWidth;
    }
}

/**
  \brief Filters an 8x8 block with the bilinear filter in both directions: horizontally into 9 rows (one below the
         block, for the vertical taps), then vertically.
  \param SrcPtr            The top left pixel of the block.
  \param OutputPtr         Receives the 64 samples, row by row.
  \param SrcPixelsPerLine  Stride of the source pixels.
  \param HFilter           The horizontal taps.
  \param VFilter           The vertical taps.
*/
// 0x83CD1390
void FilterBlock2dBil(UINT8 *SrcPtr, UINT16 *OutputPtr, UINT32 SrcPixelsPerLine, INT32 *HFilter, INT32 *VFilter)
{
    INT32 Intermediate[(BLOCK_HEIGHT_WIDTH + 3) * BLOCK_HEIGHT_WIDTH];   // sized as FilterBlock2d's (the frame shows it)

    FilterBlock2dBil_FirstPass(SrcPtr, Intermediate, SrcPixelsPerLine, 1, BLOCK_HEIGHT_WIDTH + 1, BLOCK_HEIGHT_WIDTH,
                               HFilter);
    FilterBlock2dBil_SecondPass(Intermediate, OutputPtr, BLOCK_HEIGHT_WIDTH, BLOCK_HEIGHT_WIDTH, BLOCK_HEIGHT_WIDTH,
                                BLOCK_HEIGHT_WIDTH, VFilter);
}





















































































































































/**
  \brief Predicts an 8x8 block at a fractional position between two reference blocks with the bilinear filter,
         into 16-bit samples. The two pointers are the reference blocks at the vector rounded towards and away from
         zero; their distance tells the direction of the fraction (horizontal, vertical, or both).
  \param ReconPtr1      One reference block.
  \param ReconPtr2      The other reference block.
  \param ReconRefPtr    Receives the 64 samples, row by row.
  \param PixelsPerLine  Stride of the reference frame.
  \param ModX           Horizontal eighth-pixel fraction of the vector (0 .. 7).
  \param ModY           Vertical eighth-pixel fraction of the vector (0 .. 7).
  \param UseBicubic     Must be FALSE: this version has the bilinear filter only.
*/
// 0x83CD1610
void FilterBlock_C(UINT8 *ReconPtr1, UINT8 *ReconPtr2, UINT16 *ReconRefPtr, UINT32 PixelsPerLine, INT32 ModX,
                   INT32 ModY, BOOL UseBicubic)
{
    int diff;

    // Make ReconPtr1 the block above or to the left.
    diff = (int)(ReconPtr2 - ReconPtr1);
    if (diff < 0)
    {
        UINT8 *temp = ReconPtr1;
        ReconPtr1 = ReconPtr2;
        ReconPtr2 = temp;
        diff = (int)(ReconPtr2 - ReconPtr1);
    }

    assert(!UseBicubic);

    if (diff == 1)
    {
        // Horizontal fraction only.
        FilterBlock1dBil(ReconPtr1, ReconRefPtr, PixelsPerLine, 1, BLOCK_HEIGHT_WIDTH, BLOCK_HEIGHT_WIDTH,
                         BilinearFilters[ModX]);
    }
    else if (diff == (int)PixelsPerLine)
    {
        // Vertical fraction only.
        FilterBlock1dBil(ReconPtr1, ReconRefPtr, PixelsPerLine, PixelsPerLine, BLOCK_HEIGHT_WIDTH,
                         BLOCK_HEIGHT_WIDTH, BilinearFilters[ModY]);
    }
    else if (diff == (int)(PixelsPerLine - 1))
    {
        // Both: ReconPtr1 is the block above and to the right.
        FilterBlock2dBil(ReconPtr1 - 1, ReconRefPtr, PixelsPerLine, BilinearFilters[ModX], BilinearFilters[ModY]);
    }
    else if (diff == (int)(PixelsPerLine + 1))
    {
        // Both: ReconPtr1 is the block above and to the left.
        FilterBlock2dBil(ReconPtr1, ReconRefPtr, PixelsPerLine, BilinearFilters[ModX], BilinearFilters[ModY]);
    }
}

/**
  \brief Applies a bilinear filter along one direction into 8-bit pixels.
  \param SrcPtr            The first source pixel.
  \param OutputPtr         Receives OutputHeight rows of OutputWidth pixels.
  \param SrcPixelsPerLine  Stride of the source pixels.
  \param PixelStep         Distance to the second pixel the filter combines.
  \param OutputHeight      Number of rows.
  \param OutputWidth       Number of pixels per row.
  \param Filter            The two taps.
*/
// 0x83CD19E0
void FilterBlock1dBil_8(UINT8 *SrcPtr, UINT8 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                        UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter)
{
    UINT32 i;
    UINT32 j;

    for (i = 0; i < OutputHeight; i++)
    {
        for (j = 0; j < OutputWidth; j++)
        {
            OutputPtr[j] = (UINT8)(((int)SrcPtr[0] * Filter[0] + (int)SrcPtr[PixelStep] * Filter[1] +
                                    FILTER_ROUNDING) >> FILTER_SHIFT);
            SrcPtr++;
        }

        SrcPtr += SrcPixelsPerLine - OutputWidth;
        OutputPtr += OutputWidth;
    }
}

/**
  \brief Second pass of the 2-D bilinear filter into 8-bit pixels.
  \param SrcPtr            The first intermediate sample.
  \param OutputPtr         Receives OutputHeight rows of OutputWidth pixels.
  \param SrcPixelsPerLine  Stride of the intermediate samples.
  \param PixelStep         Distance to the second sample the filter combines.
  \param OutputHeight      Number of rows.
  \param OutputWidth       Number of pixels per row.
  \param Filter            The two taps.
*/
// 0x83CD1A58
void FilterBlock2dBil_SecondPass_8(INT32 *SrcPtr, UINT8 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                                   UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter)
{
    UINT32 i;
    UINT32 j;

    for (i = 0; i < OutputHeight; i++)
    {
        for (j = 0; j < OutputWidth; j++)
        {
            OutputPtr[j] = (UINT8)((SrcPtr[0] * Filter[0] + SrcPtr[PixelStep] * Filter[1] + FILTER_ROUNDING) >>
                                   FILTER_SHIFT);
            SrcPtr++;
        }

        SrcPtr += SrcPixelsPerLine - OutputWidth;
        OutputPtr += OutputWidth;
    }
}






















































































































/**
  \brief Filters an 8x8 block with the bilinear filter in both directions into 8-bit pixels.
  \param SrcPtr            The top left pixel of the block.
  \param OutputPtr         Receives the 64 pixels, row by row.
  \param SrcPixelsPerLine  Stride of the source pixels.
  \param HFilter           The horizontal taps.
  \param VFilter           The vertical taps.
*/
// 0x83CD1AD8
void FilterBlock2dBil_8(UINT8 *SrcPtr, UINT8 *OutputPtr, UINT32 SrcPixelsPerLine, INT32 *HFilter, INT32 *VFilter)
{
    INT32 Intermediate[(BLOCK_HEIGHT_WIDTH + 3) * BLOCK_HEIGHT_WIDTH];   // sized as FilterBlock2d's (the frame shows it)

    FilterBlock2dBil_FirstPass(SrcPtr, Intermediate, SrcPixelsPerLine, 1, BLOCK_HEIGHT_WIDTH + 1, BLOCK_HEIGHT_WIDTH,
                               HFilter);
    FilterBlock2dBil_SecondPass_8(Intermediate, OutputPtr, BLOCK_HEIGHT_WIDTH, BLOCK_HEIGHT_WIDTH, BLOCK_HEIGHT_WIDTH,
                                  BLOCK_HEIGHT_WIDTH, VFilter);
}



























/**
  \brief Predicts an 8x8 block at a fractional position between two reference blocks with the bilinear filter,
         into 8-bit pixels (FilterBlock_C for the encoder's searches).
  \param ReconPtr1      One reference block.
  \param ReconPtr2      The other reference block.
  \param ReconRefPtr    Receives the 64 pixels, row by row.
  \param PixelsPerLine  Stride of the reference frame.
  \param ModX           Horizontal eighth-pixel fraction of the vector (0 .. 7).
  \param ModY           Vertical eighth-pixel fraction of the vector (0 .. 7).
*/
// 0x83CD1D58
void FilterBlockBil_8_C(UINT8 *ReconPtr1, UINT8 *ReconPtr2, UINT8 *ReconRefPtr, UINT32 PixelsPerLine, INT32 ModX,
                        INT32 ModY)
{
    int diff;

    // Make ReconPtr1 the block above or to the left.
    diff = (int)(ReconPtr2 - ReconPtr1);
    if (diff < 0)
    {
        UINT8 *temp = ReconPtr1;
        ReconPtr1 = ReconPtr2;
        ReconPtr2 = temp;
        diff = (int)(ReconPtr2 - ReconPtr1);
    }

    if (diff == 1)
    {
        FilterBlock1dBil_8(ReconPtr1, ReconRefPtr, PixelsPerLine, 1, BLOCK_HEIGHT_WIDTH, BLOCK_HEIGHT_WIDTH,
                           BilinearFilters[ModX]);
    }
    else if (diff == (int)PixelsPerLine)
    {
        FilterBlock1dBil_8(ReconPtr1, ReconRefPtr, PixelsPerLine, PixelsPerLine, BLOCK_HEIGHT_WIDTH,
                           BLOCK_HEIGHT_WIDTH, BilinearFilters[ModY]);
    }
    else if (diff == (int)(PixelsPerLine - 1))
    {
        FilterBlock2dBil_8(ReconPtr1 - 1, ReconRefPtr, PixelsPerLine, BilinearFilters[ModX], BilinearFilters[ModY]);
    }
    else if (diff == (int)(PixelsPerLine + 1))
    {
        FilterBlock2dBil_8(ReconPtr1, ReconRefPtr, PixelsPerLine, BilinearFilters[ModX], BilinearFilters[ModY]);
    }
}
