// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder instance (CP_INSTANCE), its helper types, and the encoder's shared functions and function pointers.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it
/// (source\decode\cmn\compdll.h, listed by every vp6encode module but comp_config.cpp). The types are Skate 2's (vp6
/// 2.02.01); CP_INSTANCE starts with the PB_INSTANCE, which is 4 bytes smaller in this version, so CreateCPInstance
/// (0x83CE1388) allocates 47992 bytes, 8 fewer than Skate 2's 48000: every member up to RdOpt is 4 bytes lower
/// (Configuration 0x4BC0, QuickCompress 0x4C34, RdOpt 0x4C84) and every member from TotErrScore on, which is 8-byte
/// aligned, 8 bytes lower (FixedQ 0x4D10, MVChangeFactor 0x4D68, InterTripOutThresh 0x50DC, EstMvCostPtrX 0x9BB4,
/// nExperimentals 0x9CF0). Which header declared each function is UNPROVEN: the functions every module needs are
/// declared here, as their sources are rewritten.

#ifndef VP6_COMPDLL_H
#define VP6_COMPDLL_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdio.h>

#include "vp6/type_aliases.h"
#include "vp6/codec_common_interface.h"
#include "vp6/comp_interface.h"
#include "vp6/vp60_comp_interface.h"

#include "pbdll.h"
#include "preproc.h"

/// The scene-change pre-processor's instance (only a pointer in CP_INSTANCE; its type is not defined in either PDB).
struct PP_INSTANCE;

/// Rate targets of the encoder (28 bytes): target bandwidth, frame rate and the quantizer range in use.
struct CONFIG_TYPE2
{
    unsigned int TargetBandwidth;
    unsigned int OutputFrameRate;
    unsigned int FirstFrameQ;
    unsigned int BaseQ;
    unsigned int WorstQuality;
    unsigned int ActiveWorstQuality;
    unsigned int ActiveBestQuality;
};

/// A coded DCT token with its extra bits and the tokens of its left and above neighbors (16 bytes).
struct _TOKENEXTRA
{
    int Token;
    unsigned int Extra;
    int LastTokenL;
    int LastTokenA;
};

/// Saved DC prediction context of one block (48 bytes), restored when rate-distortion mode selection tries another
/// mode: the above and left block contexts with where they came from, and the last DC value.
struct MB_DC_CONTEXT
{
    BLOCK_CONTEXT *AbovePtr;
    BLOCK_CONTEXT Above;
    BLOCK_CONTEXT *LeftPtr;
    BLOCK_CONTEXT Left;
    short *LastDcPtr;
    short LastDc;
};

/// Motion vector statistics of a frame (28 bytes): count, sums, absolute sums and squared sums of the components.
struct MOTION_STATS
{
    unsigned int NumMvs;
    unsigned int SumAbsX;
    unsigned int SumAbsY;
    int SumX;
    int SumY;
    unsigned int SumXSq;
    unsigned int SumYSq;
};

/// Statistics of one frame (or their sum) gathered by the first pass of a two-pass encode (120 bytes).
struct FIRSTPASS_STATS
{
    double MotionSpeed;
    double VarianceX;
    double VarianceY;
    double PercentGolden;
    double PercentMotionY;
    double PercentMotion;
    double PercentNewMotion;
    unsigned int QValue;
    double MeanInterError;
    double MeanIntraError;
    double BitsPerMacroblock;
    double SqBitsPerMacroblock;
    double PSNR;
    int isGolden;
    int isKey;
    int count;
    int frame;
};

/// A VP6 encoder instance (47992 bytes): the reconstruction decoder (pb), the rate control and key/golden frame
/// state, the source and output buffers, the token and mode/motion vector statistics and cost estimates, the saved
/// macroblock contexts of rate-distortion mode selection, the two-pass state and the motion search functions.
struct CP_INSTANCE
{
    PB_INSTANCE pb;
    CONFIG_TYPE2 Configuration;
    YUV_BUFFER_CONFIG InputConfig;
    YUV_BUFFER_CONFIG YuvInputData;
    int SizeStep;
    int LastSizeStep;
    int QuickCompress;
    int GoldenFrameEnabled;
    int InterPrediction;
    int MotionCompensation;
    int AutoKeyFrameEnabled;
    int ForceKeyFrameEvery;
    int AutoKeyFrameThreshold;
    int LastKeyFrame;
    int MinimumDistanceToKeyFrame;
    int KeyFrameDataTargetOrig;
    int KeyFrameDataTarget;
    unsigned int KeyFrameFrequency;
    int DropFramesAllowed;
    int DropFrame;
    int DropCount;
    int MaxDropCount;
    int MaxConsecDroppedFrames;
    unsigned int QualitySetting;
    unsigned int PreProcFilterLevel;
    int AllowSpatialResampling;
    unsigned char RdOpt;
    double TotErrScore;
    unsigned int InterError;
    unsigned int LastInterError;
    unsigned int LastIntraError;
    unsigned int MVErrorPerBit;
    unsigned int ErrorPerBit;
    unsigned int IntraError;
    __int64 KeyFrameCount;
    __int64 TotKeyFrameBytes;
    unsigned int LastKeyFrameSize;
    unsigned int PriorKeyFrameSize[5];
    unsigned int PriorKeyFrameDistance[5];
    int FrameQuality[6];
    int DecoderErrorCode;
    int ThreshMapThreshold;
    int TotalMotionScore;
    __int64 TotalByteCount;
    int FixedQ;
    __int64 CurrentFrame;
    unsigned int LastFrameSize;
    unsigned int ThisFrameSize;
    int ThisIsFirstFrame;
    int ThisIsKeyFrame;
    int GfRecoveryFrame;
    unsigned int NiFrames;
    unsigned int NiTotQi;
    unsigned int NiAvQi;
    int MotionScore;
    unsigned int FirstSixthBoundary;
    unsigned int LastSixthBoundary;
    double BpbCorrectionFactor;
    double KeyFrameBpbCorrectionFactor;
    double GfuBpbCorrectionFactor;
    unsigned int MVChangeFactor;
    unsigned int FourMvChangeFactor;
    unsigned int ExhaustiveSearchThresh;
    unsigned int MinImprovementForFourMV;
    unsigned int FourMVThreshold;
    unsigned int IntraThresh;
    unsigned int MinErrorForMacroBlockMVSearch;
    unsigned int MinErrorForBlockMVSearch;
    unsigned int MinErrorForGoldenMVSearch;
    unsigned int FrameNzCount[64][2];
    unsigned char NewScanOrderBands[64];
    unsigned char *yuv0ptr;
    unsigned char *yuv0ptrAlloc;
    unsigned char *yuv1ptr;
    unsigned char *yuv1ptrAlloc;
    _TOKENEXTRA *CoeffTokens;
    _TOKENEXTRA *CoeffTokensAlloc;
    _TOKENEXTRA *CoeffTokenPtr;
    short LastDC[3];
    BOOL_CODER bc;
    BOOL_CODER bc2;
    unsigned char *DataOutputBuffer;
    unsigned char MBCodingMode;
    int MVPixelOffsetY[41];
    unsigned int InterTripOutThresh;
    int MVSearchSteps;
    int MVOffsetX[41];
    int MVOffsetY[41];
    signed char SubPixelXOffset[9];
    signed char SubPixelYOffset[9];
    short *quantized_list;
    short *quantized_listAlloc;
    MOTION_VECTOR MVector;
    short *DCT_codes;
    short *DCTDataBuffer;
    short *DCT_codesAlloc;
    short *DCTDataBufferAlloc;
    unsigned int MvMaxExtent;
    int byte_bit_offset;
    unsigned int NearestError[4];
    unsigned int NearError[4];
    unsigned int ZeroError[4];
    unsigned int BestError[4];
    unsigned int ErrorBins[128];
    PP_INSTANCE *pp;
    double TotPsnr;
    double MinPsnr;
    double MaxPsnr;
    double TotYPsnr;
    double MinYPsnr;
    double MaxYPsnr;
    double TotUPsnr;
    double MinUPsnr;
    double MaxUPsnr;
    double TotVPsnr;
    double MinVPsnr;
    double MaxVPsnr;
    unsigned int FrameDcTokenDist[2][12];
    unsigned int FrameAcTokenDist[3][2][6][12];
    unsigned int FrameDcTokenDist2[2][12];
    unsigned int FrameAcTokenDist2[3][2][6][12];
    unsigned int CumulativeFrameDcTokenDist[2][12];
    unsigned int CumulativeFrameAcTokenDist[3][2][6][12];
    unsigned char FirstFrameDcProbs[22];
    unsigned char FirstFrameAcProbs[396];
    unsigned int FrameZrlDist[2][64];
    unsigned int FrameZeroCount[2];
    unsigned char FrameZrlProbs[2][14];
    unsigned int FrameZrlBranchHits[2][14][2];
    unsigned int MBModeCount[4][11];
    unsigned int BModeCount[11];
    unsigned int CountModeSameAsLast[4][11];
    unsigned int CountModeDiffFrLast[4][11];
    unsigned int ModeCodeArray[4][11][11];
    unsigned char ModeLengthArray[4][11][11];
    unsigned int MBModeCostBoth[11];
    unsigned int MBModeCostNoNear[11];
    unsigned int MBModeCostNoNearest[11];
    unsigned int BModeCost[11];
    unsigned int MvBaselineDist[2][511];
    unsigned int FrameMvCount;
    unsigned int EstModeCost[2][10];
    unsigned int EstMVCost[2][511];
    unsigned int *EstMvCostPtrX;
    unsigned int *EstMvCostPtrY;
    unsigned char NewMvSignProbs[2];
    unsigned char NewIsMvShortProb[2];
    unsigned char NewMvShortProbs[2][7];
    unsigned char NewMvSizeProbs[2][8];
    unsigned int NewMvSignHits[2][2];
    unsigned int NewIsMvShortHits[2][2];
    unsigned int NewMvShortHits[2][7][2];
    unsigned int NewMvSizeHits[2][8][2];
    unsigned int nExperimentals;
    int Experimental[256];
    int PerFrameBandwidth;
    int InterFrameTarget;
    int ThisFrameTarget;
    int BufferedMode;
    int ErrorResilliantMode;
    int StartingBufferLevel;
    int BytesOffTarget;
    int OptimalBufferLevel;
    int BufferLevel;
    int MaxBufferLevel;
    int DropFramesWaterMark;
    int ResampleDownWaterMark;
    int ResampleUpWaterMark;
    int LastKeyFrameBufferLevel;
    int Speed;
    int CPUUsed;
    unsigned int ModeMvCostEstimate;
    unsigned int FrameNewMvCounter;
    unsigned int FrameModeCounter;
    unsigned int MvEpbCorrection;
    unsigned int LastFrameNewMvUsage;
    unsigned int *MbBestErr;
    unsigned int *MbBestErrAlloc;
    unsigned int EstDcTokenCosts[2][12];
    unsigned int EstAcTokenCosts[3][2][6][12];
    unsigned int EstZrlCosts[2][64];
    _MACROBLOCK_INFO CopyMbi;
    BLOCK_CONTEXT AboveCopyY[2];
    BLOCK_CONTEXT AboveCopyU;
    BLOCK_CONTEXT AboveCopyV;
    BLOCK_CONTEXT LeftYCopy[2];
    BLOCK_CONTEXT LeftUCopy;
    BLOCK_CONTEXT LeftVCopy;
    short LastDcYCopy[3];
    short LastDcUCopy[3];
    short LastDcVCopy[3];
    MB_DC_CONTEXT MbDcContexts[10][6];
    unsigned int avgPickModeTime;
    unsigned int avgEncodeTime;
    unsigned int avgPackVideoTime;
    unsigned int ForceHScale;
    unsigned int ForceHRatio;
    unsigned int ForceVScale;
    unsigned int ForceVRatio;
    int ForceInternalSize;
    PreProcInstance preproc;
    unsigned char *OutputBuffer2;
    unsigned char *OutputBuffer2Alloc;
    RAW_BUFFER RawBuffer;
    int CurrentDcZeroRun[2];
    _TOKENEXTRA *DcZeroRunStartPtr[2];
    int CurrentAc1EobRun[2];
    _TOKENEXTRA *Ac1EobRunStartPtr[2];
    unsigned int HuffCost;
    unsigned int CostShannon;
    int AllowScanOrderUpdates;
    int FrameRateInput;
    int FrameRateDropFrames;
    int FrameRateDropCount;
    unsigned int ModeDist[10];
    MOTION_STATS FrameMvStats;
    unsigned int FramesTillGfUpdateDue;
    int GfUpdateInterval;
    unsigned int GfuMotionSpeed;
    unsigned int GfuMotionComplexity;
    unsigned int GfuBoost;
    unsigned int GfUsage;
    int DSMVSearchSteps;
    int DSMVPixelOffsetY[41];
    int DSMVOffsetX[41];
    int DSMVOffsetY[41];
    int pass;
    FIRSTPASS_STATS fps;
    FIRSTPASS_STATS fpmss;
    FILE *fs;
    FILE *ss;
    int GoldenFrameBoost;
    int MbsSinceGolden;
    int OneGoldenFrame;
    int KFBoost;
    int InterBoostFreq;
    int InterBoost;
    int GoldenMbsSinceGolden;
    int GoldenMbsThisFrame;
    int InterErrorb;
    int FramesToKey;
    double FirstPassPSNR;
    int ActualTargetBitRate;
    int KFForced;
    int NextKFForced;
    int CalculatedWorstQ;
    int PassedInWorstQ;
    int DisableGolden;
    int VBMode;
    int EndUsage;
    int AutoWorstQ;
    unsigned int BestAllowedQ;
    int UnderShootPct;
    int MaxAllowedDatarate;
    int MaximumBufferSize;
    int TwoPassVBREnabled;
    int TwoPassVBRBias;
    int TwoPassVBRMaxSection;
    int TwoPassVBRMinSection;
    int Pass;
    double TotalBitsLeftInClip;
    double FramesYetToEncode;
    double TotalBitsPerMB;
    unsigned int (*FindMvViaSearch)(CP_INSTANCE *, CODING_MODE, unsigned char *, unsigned char *, MOTION_VECTOR *,
                                    unsigned char **, unsigned int);
    void (*FindBestHalfPixelMv)(CP_INSTANCE *, CODING_MODE, unsigned char *, unsigned char *, MOTION_VECTOR *,
                                unsigned int, unsigned int *, unsigned char);
    void (*FindBestQuarterPixelMv)(CP_INSTANCE *, CODING_MODE, unsigned char *, unsigned char *, MOTION_VECTOR *,
                                   unsigned int, unsigned int *, unsigned char);
};

// Comp_Globals.c: the encoder's machine-specific function pointers and lookup tables.
extern unsigned int (*GetSAD)(unsigned char *NewDataPtr, int SourceStride, unsigned char *RefDataPtr, int ReconStride,
                              unsigned int ErrorSoFar, unsigned int BestSoFar);
extern unsigned int (*GetSAD16)(unsigned char *NewDataPtr, int SourceStride, unsigned char *RefDataPtr,
                                int ReconStride, unsigned int ErrorSoFar, unsigned int BestSoFar);
extern unsigned int (*GetSadHalfPixel)(unsigned char *SrcData, int SourceStride, unsigned char *RefDataPtr1,
                                       unsigned char *RefDataPtr2, int ReconStride, unsigned int ErrorSoFar,
                                       unsigned int BestSoFar);
extern unsigned int (*GetSadHalfPixel16)(unsigned char *SrcData, int SourceStride, unsigned char *RefDataPtr1,
                                         unsigned char *RefDataPtr2, int ReconStride, unsigned int ErrorSoFar,
                                         unsigned int BestSoFar);
extern unsigned int (*GetInterError)(unsigned char *NewDataPtr, int SourceStride, unsigned char *RefDataPtr1,
                                     unsigned char *RefDataPtr2, int ReconStride);
extern unsigned int (*GetIntraError)(unsigned char *DataPtr, int SourceStride);
extern void (*Sub8)(unsigned char *FiltPtr, unsigned char *ReconPtr, short *DctInputPtr, unsigned char *old_ptr1,
                    unsigned char *new_ptr1, int SourceStride, int ReconStride);
extern void (*Sub8_128)(unsigned char *FiltPtr, short *DctInputPtr, unsigned char *old_ptr1, unsigned char *new_ptr1,
                        int SourceStride);
extern void (*Sub8Av2)(unsigned char *FiltPtr, unsigned char *ReconPtr1, unsigned char *ReconPtr2, short *DctInputPtr,
                       unsigned char *old_ptr1, unsigned char *new_ptr1, int SourceStride, int ReconStride);
extern unsigned int (*FiltBlockBilGetSad)(unsigned char *SrcPtr, int SrcStride, unsigned char *ReconPtr1,
                                          unsigned char *ReconPtr2, int PixelsPerLine, int ModX, int ModY,
                                          unsigned int BestSoFar);
extern int *XX_LUT;     // XX_LUT[i] = i * i for -255 <= i <= 255
extern int *AbsX_LUT;   // AbsX_LUT[i] = |i| for -255 <= i <= 255

// CSystemDependant.c: the macroblock variance and block reconstruction error functions.
extern unsigned int (*GetMBFrameVertVar)(CP_INSTANCE *cpi);
extern unsigned int (*GetMBFieldVertVar)(CP_INSTANCE *cpi);
extern unsigned int (*GetBlockReconErr)(CP_INSTANCE *cpi);

// Comp_Globals.c
void EDeleteFragmentInfo(CP_INSTANCE *cpi);
void EDeleteFrameInfo(CP_INSTANCE *cpi);
int EAllocateFrameInfo(CP_INSTANCE *cpi);
void DeleteCPInstance(CP_INSTANCE **cpi);
CP_INSTANCE *CreateCPInstance(void);
int EAllocateFragmentInfo(CP_INSTANCE *cpi);

// CSystemDependant.c
void CMachineSpecificConfig(void);

// Transform.c
void SUB8(unsigned char *FiltPtr, unsigned char *ReconPtr, short *DctInputPtr, unsigned char *old_ptr1,
          unsigned char *new_ptr1, int SourceStride, int ReconStride);
void SUB8_128(unsigned char *FiltPtr, short *DctInputPtr, unsigned char *old_ptr1, unsigned char *new_ptr1,
              int SourceStride);
void SUB8AV2(unsigned char *FiltPtr, unsigned char *ReconPtr1, unsigned char *ReconPtr2, short *DctInputPtr,
             unsigned char *old_ptr1, unsigned char *new_ptr1, int SourceStride, int ReconStride);
int AllZeroDctData(short *DctData);
void Sub8Filtered(unsigned char *FiltPtr, unsigned char *ReconPtr, short *DctInputPtr, int SourceStride,
                  int ReconStride, int *Filter);
void Sub8_128Filtered(unsigned char *FiltPtr, short *DctInputPtr, int SourceStride, int *Filter);

// Tokenize.c
void FillValueTokens(void);
UINT32 TokenizeFrag(CP_INSTANCE *cpi, INT16 *RawData, UINT32 Plane, BLOCK_CONTEXT *Above, BLOCK_CONTEXT *Left);
UINT8 TokenizeFrag_RD(CP_INSTANCE *cpi, INT16 *RawData, UINT32 Plane, UINT32 *Rate);

// encodembs.c
void PredictBlock(CP_INSTANCE *cpi, BLOCK_POSITION bp, UINT32 MBrow, UINT32 MBcol);
void PredictDCE(CP_INSTANCE *cpi, BLOCK_POSITION bp, INT16 *LastDC, BLOCK_CONTEXT *Above, BLOCK_CONTEXT *Left);
void EncodeBlock(CP_INSTANCE *cpi, UINT32 MBrow, UINT32 MBcol, BLOCK_POSITION bp, UINT32 Block);
void EncodeMacroBlock(CP_INSTANCE *cpi, UINT32 MBrow, UINT32 MBcol);
void EncodeFrameMbs(CP_INSTANCE *cpi);

// PickModes.c
unsigned int ComputeBlockReconError(CP_INSTANCE *cpi);
unsigned int PickIntra(CP_INSTANCE *cpi);
unsigned int PickModes(CP_INSTANCE *cpi, UINT32 *InterError, UINT32 *IntraError);

// vfwcomp.c
double CalcPSNR(CP_INSTANCE *cpi);
void SetupKeyFrame(CP_INSTANCE *cpi);
void AdjustKeyFrameContext(CP_INSTANCE *cpi);
void ResizeFrameTo(CP_INSTANCE *cpi, int hscale, int hratio, int vscale, int vratio);
void ResizeFrame(CP_INSTANCE *cpi);
void PredictScanOrder(CP_INSTANCE *cpi);
void UpdateFrame(CP_INSTANCE *cpi);
void CompressFirstFrame(CP_INSTANCE *cpi);
void CompressKeyFrame(CP_INSTANCE *cpi);
void CompressFrame(CP_INSTANCE *cpi, UINT32 FrameNumber);

// vfwcomp_if.c
void ChangeEncoderSize(CP_INSTANCE *cpi, UINT32 Width, UINT32 Height);
void CopyOrResize(CP_INSTANCE *cpi, int ResetPreproc);

// PackVideo.c
void AddBitsToBuffer(BOOL_CODER *bc, UINT32 data, UINT32 bits);
void PackCodedVideo(CP_INSTANCE *cpi);

// encode.c
UINT32 VP6_ShannonCost(CP_INSTANCE *cpi);
UINT32 EncodeData(CP_INSTANCE *cpi);

#endif // VP6_COMPDLL_H
