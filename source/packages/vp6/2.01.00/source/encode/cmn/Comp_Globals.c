// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's globals and instance management: the machine-specific function pointers and lookup tables,
/// library setup, creation and deletion of an encoder instance and of its frame- and fragment-sized buffers.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter names and
/// XSquaredTable are Skate 2's; the AbsX_LUT table's name is a reconstruction, Skate 2 has no such table).

#include <string.h>

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/duck_mem.h"

/// A pointer rounded up to the next 32-byte boundary (the used pointer inside each *Alloc block).
#define ALIGN32(p)      (((UINT32)(p) + 31) & ~31)

unsigned int (*GetSadHalfPixel)(unsigned char *SrcData, int SourceStride, unsigned char *RefDataPtr1,
                                unsigned char *RefDataPtr2, int ReconStride, unsigned int ErrorSoFar,
                                unsigned int BestSoFar);
void (*Sub8_128)(unsigned char *FiltPtr, short *DctInputPtr, unsigned char *old_ptr1, unsigned char *new_ptr1,
                 int SourceStride);
unsigned int (*FiltBlockBilGetSad)(unsigned char *SrcPtr, int SrcStride, unsigned char *ReconPtr1,
                                   unsigned char *ReconPtr2, int PixelsPerLine, int ModX, int ModY,
                                   unsigned int BestSoFar);
void (*Sub8)(unsigned char *FiltPtr, unsigned char *ReconPtr, short *DctInputPtr, unsigned char *old_ptr1,
             unsigned char *new_ptr1, int SourceStride, int ReconStride);
unsigned int (*GetSAD16)(unsigned char *NewDataPtr, int SourceStride, unsigned char *RefDataPtr, int ReconStride,
                         unsigned int ErrorSoFar, unsigned int BestSoFar);
unsigned int (*GetSadHalfPixel16)(unsigned char *SrcData, int SourceStride, unsigned char *RefDataPtr1,
                                  unsigned char *RefDataPtr2, int ReconStride, unsigned int ErrorSoFar,
                                  unsigned int BestSoFar);
static int XSquaredTable[511];
unsigned int (*GetIntraError)(unsigned char *DataPtr, int SourceStride);
unsigned int (*GetSAD)(unsigned char *NewDataPtr, int SourceStride, unsigned char *RefDataPtr, int ReconStride,
                       unsigned int ErrorSoFar, unsigned int BestSoFar);
unsigned int (*GetInterError)(unsigned char *NewDataPtr, int SourceStride, unsigned char *RefDataPtr1,
                              unsigned char *RefDataPtr2, int ReconStride);
int *XX_LUT;
void (*Sub8Av2)(unsigned char *FiltPtr, unsigned char *ReconPtr1, unsigned char *ReconPtr2, short *DctInputPtr,
                unsigned char *old_ptr1, unsigned char *new_ptr1, int SourceStride, int ReconStride);
static int AbsXTable[511];
int *AbsX_LUT;

/**
  \brief Frees the buffers sized by the block and macroblock counts (EAllocateFragmentInfo) and clears their
         pointers.
  \param cpi  The encoder instance.
*/
// 0x83CE1108
void EDeleteFragmentInfo(CP_INSTANCE *cpi)
{
    if (cpi->DCT_codesAlloc)
        duck_free(cpi->DCT_codesAlloc);
    if (cpi->DCTDataBufferAlloc)
        duck_free(cpi->DCTDataBufferAlloc);
    if (cpi->quantized_listAlloc)
        duck_free(cpi->quantized_listAlloc);
    if (cpi->MbBestErrAlloc)
        duck_free(cpi->MbBestErrAlloc);

    cpi->DCT_codesAlloc = 0;
    cpi->DCTDataBufferAlloc = 0;
    cpi->quantized_listAlloc = 0;
    cpi->MbBestErrAlloc = 0;
    cpi->DCT_codes = 0;
    cpi->DCTDataBuffer = 0;
    cpi->quantized_list = 0;
    cpi->MbBestErr = 0;
}

/**
  \brief Frees the buffers sized by the frame (EAllocateFrameInfo) and clears their pointers.
  \param cpi  The encoder instance.
*/
// 0x83CE11B0
void EDeleteFrameInfo(CP_INSTANCE *cpi)
{
    if (cpi->yuv0ptrAlloc)
        duck_free(cpi->yuv0ptrAlloc);
    cpi->yuv0ptrAlloc = 0;
    cpi->yuv0ptr = 0;

    if (cpi->yuv1ptrAlloc)
        duck_free(cpi->yuv1ptrAlloc);
    cpi->yuv1ptrAlloc = 0;
    cpi->yuv1ptr = 0;

    if (cpi->CoeffTokensAlloc)
        duck_free(cpi->CoeffTokensAlloc);
    cpi->CoeffTokensAlloc = 0;
    cpi->CoeffTokens = 0;

    if (cpi->OutputBuffer2Alloc)
        duck_free(cpi->OutputBuffer2Alloc);
    cpi->OutputBuffer2Alloc = 0;
    cpi->OutputBuffer2 = 0;
}

/**
  \brief Allocates the buffers sized by the reconstruction frame (luma plus both chroma planes): the two source
         frame copies, the token list (one token per pixel) and the second output buffer, each 32-byte aligned.
         Frees whatever was allocated when one allocation fails.
  \param cpi  The encoder instance.
  \return     TRUE on success, FALSE when out of memory.
*/
// 0x83CE1240
int EAllocateFrameInfo(CP_INSTANCE *cpi)
{
    unsigned int frameSize = cpi->pb.ReconYPlaneSize + 2 * cpi->pb.ReconUVPlaneSize;

    EDeleteFrameInfo(cpi);

    cpi->yuv0ptrAlloc = (unsigned char *)duck_malloc(frameSize + 32, DMEM_GENERAL);
    if (!cpi->yuv0ptrAlloc)
    {
        EDeleteFrameInfo(cpi);
        return FALSE;
    }
    cpi->yuv0ptr = (unsigned char *)ALIGN32(cpi->yuv0ptrAlloc);

    cpi->yuv1ptrAlloc = (unsigned char *)duck_malloc(frameSize + 32, DMEM_GENERAL);
    if (!cpi->yuv1ptrAlloc)
    {
        EDeleteFrameInfo(cpi);
        return FALSE;
    }
    cpi->yuv1ptr = (unsigned char *)ALIGN32(cpi->yuv1ptrAlloc);

    cpi->CoeffTokensAlloc = (_TOKENEXTRA *)duck_malloc((frameSize + 2) * sizeof(_TOKENEXTRA), DMEM_GENERAL);
    if (!cpi->CoeffTokensAlloc)
    {
        EDeleteFrameInfo(cpi);
        return FALSE;
    }
    cpi->CoeffTokens = (_TOKENEXTRA *)ALIGN32(cpi->CoeffTokensAlloc);

    cpi->OutputBuffer2Alloc = (unsigned char *)duck_malloc(frameSize + 32, DMEM_GENERAL);
    if (!cpi->OutputBuffer2Alloc)
    {
        EDeleteFrameInfo(cpi);
        return FALSE;
    }
    cpi->OutputBuffer2 = (unsigned char *)ALIGN32(cpi->OutputBuffer2Alloc);

    return TRUE;
}

/**
  \brief Deletes an encoder instance: its pre-processor buffers, the reconstruction decoder's temporary buffers and
         the instance itself; clears the caller's pointer.
  \param cpi  The caller's pointer to the instance (may point to NULL).
*/
// 0x83CE1330
void DeleteCPInstance(CP_INSTANCE **cpi)
{
    if (*cpi)
    {
        DeletePreProc(&(*cpi)->preproc);
        VP6_DeleteTmpBuffers(&(*cpi)->pb);
        duck_free(*cpi);
        *cpi = 0;
    }
}

/**
  \brief Creates an encoder instance with the default rate targets, quantizer range and motion search thresholds.
  \return  The instance, or NULL when out of memory.
*/
// 0x83CE1388
CP_INSTANCE *CreateCPInstance(void)
{
    int i;
    CP_INSTANCE *cpi = (CP_INSTANCE *)duck_malloc(sizeof(CP_INSTANCE), DMEM_GENERAL);

    if (!cpi)
        return 0;

    memset(cpi, 0, sizeof(CP_INSTANCE));

    if (!VP6_AllocateTmpBuffers(&cpi->pb))
    {
        DeleteCPInstance(&cpi);
        return 0;
    }

    cpi->Configuration.BaseQ = 32;
    cpi->Configuration.FirstFrameQ = 32;
    cpi->Configuration.WorstQuality = 32;
    cpi->Configuration.ActiveWorstQuality = 8;
    cpi->Configuration.ActiveBestQuality = 60;
    cpi->Configuration.OutputFrameRate = 30;
    cpi->Configuration.TargetBandwidth = 102400;

    cpi->MVChangeFactor = 14;
    cpi->FourMvChangeFactor = 8;
    cpi->ExhaustiveSearchThresh = 2500;
    cpi->MinImprovementForFourMV = 100;
    cpi->FourMVThreshold = 10000;
    cpi->IntraThresh = 25;
    cpi->InterTripOutThresh = 5000;

    cpi->BpbCorrectionFactor = 1.0;
    cpi->KeyFrameBpbCorrectionFactor = 1.0;

    cpi->GoldenFrameEnabled = 1;
    cpi->InterPrediction = 1;
    cpi->MotionCompensation = 1;
    cpi->ThreshMapThreshold = 5;
    cpi->QuickCompress = 1;
    cpi->RdOpt = 0;
    cpi->PreProcFilterLevel = 4;
    cpi->FixedQ = -1;   // no fixed quantizer

    cpi->pb.idct = idctc;
    memset(cpi->pb.DcProbs, 0, sizeof(cpi->pb.DcProbs));
    memset(cpi->pb.AcProbs, 0, sizeof(cpi->pb.AcProbs));

    cpi->nExperimentals = 0;
    for (i = 0; i < 256; i++)
        cpi->Experimental[i] = 0;

    // The motion vector cost tables are indexed by component value, -255 to 255.
    cpi->EstMvCostPtrX = &cpi->EstMVCost[0][255];
    cpi->EstMvCostPtrY = &cpi->EstMVCost[1][255];

    cpi->pb.UsingEncoder = 1;

    return cpi;
}

/**
  \brief Sets the encoder library up: the decoder library, the machine-specific functions, the |x| and x * x lookup
         tables (indexed -255 to 255) and the DCT value tokens.
*/
// 0x83CE1528
void VPEInitLibrary(void)
{
    int i;

    VP6_VPInitLibrary();
    CMachineSpecificConfig();

    AbsX_LUT = &AbsXTable[255];
    for (i = -255; i <= 255; i++)
        AbsX_LUT[i] = (i < 0) ? -i : i;

    XX_LUT = &XSquaredTable[255];
    for (i = -255; i <= 255; i++)
        XX_LUT[i] = i * i;

    FillValueTokens();
}

/**
  \brief Shuts the encoder library down (the decoder library's part).
*/
// 0x83CE15D8
void VPEDeInitLibrary(void)
{
    VP6_VPDeInitLibrary();
}

/**
  \brief Allocates the buffers sized by the block and macroblock counts: the DCT input and output blocks, the
         quantized block (64 coefficients each) and the best error per macroblock, each 32-byte aligned.
  \param cpi  The encoder instance.
  \return     TRUE on success, FALSE when out of memory.
*/
// 0x83CE15E0
int EAllocateFragmentInfo(CP_INSTANCE *cpi)
{
    EDeleteFragmentInfo(cpi);

    cpi->DCT_codesAlloc = (short *)duck_malloc(64 * sizeof(short) + 32, DMEM_GENERAL);
    if (!cpi->DCT_codesAlloc)
    {
        EDeleteFragmentInfo(cpi);
        return FALSE;
    }
    cpi->DCT_codes = (short *)ALIGN32(cpi->DCT_codesAlloc);

    cpi->quantized_listAlloc = (short *)duck_malloc(64 * sizeof(short) + 32, DMEM_GENERAL);
    if (!cpi->quantized_listAlloc)
    {
        EDeleteFragmentInfo(cpi);
        return FALSE;
    }
    cpi->quantized_list = (short *)ALIGN32(cpi->quantized_listAlloc);

    cpi->DCTDataBufferAlloc = (short *)duck_malloc(64 * sizeof(short) + 32, DMEM_GENERAL);
    if (!cpi->DCTDataBufferAlloc)
    {
        EDeleteFragmentInfo(cpi);
        return FALSE;
    }
    cpi->DCTDataBuffer = (short *)ALIGN32(cpi->DCTDataBufferAlloc);

    cpi->MbBestErrAlloc = (unsigned int *)duck_malloc(cpi->pb.MacroBlocks * sizeof(unsigned int) + 32, DMEM_GENERAL);
    if (!cpi->MbBestErrAlloc)
    {
        // Binary bug, kept: frees the frame buffers instead of the fragment buffers allocated above.
        EDeleteFrameInfo(cpi);
        return FALSE;
    }
    cpi->MbBestErr = (unsigned int *)ALIGN32(cpi->MbBestErrAlloc);

    return TRUE;
}
