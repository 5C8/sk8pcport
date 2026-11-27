// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's motion estimation (mcomp.c): block error measures (sums of absolute differences, inter and
/// intra errors, variances) and the motion vector searches.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it
/// (source\encode\cmn\mcomp.h, listed by mcomp.cpp, CSystemDependant.cpp, PickModes.cpp and vfwcomp_if.cpp);
/// parameter names are Skate 2's. It declares mcomp.c's data and functions (that it held all of them is UNPROVEN).

#ifndef VP6_MCOMP_H
#define VP6_MCOMP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "../../decode/cmn/compdll.h"

extern unsigned char FilteredBlock[256];
extern unsigned int TotError;
extern unsigned int ErrCount;

void InitDSMotionCompensation(CP_INSTANCE *cpi);
unsigned int GetMBFrameVerticalVariance(CP_INSTANCE *cpi);
unsigned int GetMBFieldVerticalVariance(CP_INSTANCE *cpi);
void GetReconReferencePoints(PB_INSTANCE *pbi, unsigned char *BufferPointer, unsigned char **ReconPtr1,
                             unsigned char **ReconPtr2, MOTION_VECTOR *MV);
unsigned int GetInterErrQPel(PB_INSTANCE *pbi, unsigned char *NewDataPtr, int SourceStride,
                             unsigned char *RefDataPtr1, unsigned char *RefDataPtr2, int ReconStride,
                             MOTION_VECTOR *MV);
unsigned int GetInterError2(PB_INSTANCE *pbi, unsigned char *NewDataPtr, unsigned char *RefDataPtr1,
                            MOTION_VECTOR *MV);
unsigned int GetInterErr(unsigned char *NewDataPtr, int SourceStride, unsigned char *RefDataPtr1,
                         unsigned char *RefDataPtr2, int ReconStride);
unsigned int GetSumAbsDiffs(unsigned char *NewDataPtr, int SourceStride, unsigned char *RefDataPtr, int ReconStride,
                            unsigned int ErrorSoFar, unsigned int BestSoFar);
unsigned int GetHalfPixelSumAbsDiffs(unsigned char *SrcData, int SourceStride, unsigned char *RefDataPtr1,
                                     unsigned char *RefDataPtr2, int ReconStride, unsigned int ErrorSoFar,
                                     unsigned int BestSoFar);
unsigned int GetIntraErrorC(unsigned char *DataPtr, int SourceStride);
unsigned int GetSumAbsDiffs16(unsigned char *SrcPtr, int SourceStride, unsigned char *RefPtr, int ReconStride,
                              unsigned int ErrorSoFar, unsigned int BestSoFar);
unsigned int GetHalfPixelSumAbsDiffs16(unsigned char *SrcPtr, int SourceStride, unsigned char *RefPtr1,
                                       unsigned char *RefPtr2, int ReconStride, unsigned int ErrorSoFar,
                                       unsigned int BestSoFar);
unsigned int GetMBIntraError(CP_INSTANCE *cpi);
unsigned int GetMBInterError(CP_INSTANCE *cpi, unsigned char *SrcPtr, unsigned char *RefPtr, MOTION_VECTOR *MV,
                             unsigned int *BlockError);
unsigned int FindMvVia3StepSearch(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *SrcPtr, unsigned char *RefPtr,
                                  MOTION_VECTOR *MV, unsigned char **BestBlockPtr, unsigned int BlockSize);
unsigned int FindMvViaExhaustSearch(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *SrcPtr, unsigned char *RefPtr,
                                    MOTION_VECTOR *MV, unsigned char **BestBlockPtr, unsigned int BlockSize);
void FindBestFractionalPixelStep(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *SrcPtr, unsigned char *RefPtr,
                                 MOTION_VECTOR *MV, unsigned int BlockSize, unsigned int *MinError,
                                 unsigned char BitShift);
unsigned int GetMBMVInterError(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *RefFramePtr, MOTION_VECTOR *MV,
                               unsigned int *TempErrors);
unsigned int GetMBMVExhaustiveSearch(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *RefFramePtr,
                                     MOTION_VECTOR *MV, unsigned int *TempErrors);
unsigned int GetBMVExhaustiveSearch(CP_INSTANCE *cpi, unsigned char *RefFramePtr, MOTION_VECTOR *MV);
unsigned int GetBMVSearch(CP_INSTANCE *cpi, unsigned char *RefFramePtr, MOTION_VECTOR *MV);
unsigned int FindMvViaDiamondSearch(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *SrcPtr, unsigned char *RefPtr,
                                    MOTION_VECTOR *MV, unsigned char **BestBlockPtr, unsigned int BlockSize);
void SkipFractionalPixelStep(CP_INSTANCE *cpi, CODING_MODE Mode, unsigned char *SrcPtr, unsigned char *RefPtr,
                             MOTION_VECTOR *MV, unsigned int BlockSize, unsigned int *MinError,
                             unsigned char BitShift);
unsigned int FiltBlockBilGetSad_C(unsigned char *SrcPtr, int SrcStride, unsigned char *ReconPtr1,
                                  unsigned char *ReconPtr2, int PixelsPerLine, int ModX, int ModY,
                                  unsigned int BestSoFar);
void InitMotionCompensation(CP_INSTANCE *cpi);

#endif // VP6_MCOMP_H
