// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 decoder instance (PB_INSTANCE) and the parameter blocks of its decode jobs.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (27 vp6
/// modules include it, encoder and decoder) and Skate It puts inline functions in it. The types are Skate 2's (vp6
/// 2.02.01) except that this version has no firstFrameSemaphoresHavePosted: VP6_CreatePBInstance (0x83CCEFA8)
/// allocates 19392 bytes, 4 fewer than Skate 2's 19396, and VP6_StartDecoder stores the semaphores and their memory
/// one word earlier (0x4BAC..0x4BB8); the members before (MBRows 0x20C, Configuration 0x1B0, UseHuffman 0x2B7C,
/// CurrentDcRunLen 0x4780, FrameType 0x4B8A, useJOB 0x4B8C ...) are at Skate 2's offsets. The functions declared here
/// in the original are added as their sources are rewritten (so far decodembs.c, decodembs.inl, DFrameR.c, FrameIni.c,
/// pb_globals.c and criticalpath.c data; which header declared them is UNPROVEN; postproc_if.h is included because every Skate 2
/// module that lists pbdll.h also lists it). Every Skate 1 vp6 module emits EAThread's kTimeoutNone
/// (0xFFFFFFFF, e.g. 0x8253D9F0 before decodembs.obj's data), so the original chain included eathread.h, as
/// Skate 2's does (eathread_semaphore.h, eathread_thread.h); this header only forward-declares the types.

#ifndef VP6_PBDLL_H
#define VP6_PBDLL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"
#include "vp6/vfw_pb_interface.h"

#include "Huffman.h"
#include "boolhuff.h"
#include "codec_common.h"
#include "postp.h"
#include "postproc_if.h"
#include "quantize.h"
#include "rawbuffer.h"
#include "vputil_if.h"

namespace EA {
namespace Jobs {

class Job;

} // namespace Jobs

namespace Thread {

class Semaphore;

} // namespace Thread
} // namespace EA

/// Byte reader of the frame header (16 bytes).
struct FRAME_HEADER
{
    unsigned char *buffer;
    unsigned int value;
    int bits_available;
    unsigned int pos;
};

/// Parameters of the job that calls the user's decode callback for a frame (32 bytes).
struct DecodeCallBackJobParams
{
    unsigned __int64 frameNumber;
    void (*decodeCallback)(int, char *, int, int, void *, void *, void *);
    void *cbUserData1;
    void *cbUserData2;
    void *cbUserData3;
    PB_INSTANCE *pbi;
    char pad[4];
};

/// Parameters of the job that decodes a frame (24 bytes).
struct DecodeJobParams
{
    PB_INSTANCE *pbi;
    char *inputChunk;
    unsigned int inputChunkSize;
    unsigned int frameNumber;
    unsigned int imageWidth;
    unsigned int imageHeight;
};

/// A VP6 decoder instance (19392 bytes): the macroblock and frame contexts, the bitstream readers (boolean coders for
/// the two partitions, the Huffman bit reader), the frame geometry and buffers, the scan order, the probability
/// models and Huffman tables, and the job and semaphore state of the threaded (job) decoder.
struct PB_INSTANCE
{
    _MACROBLOCK_INFO mbi;
    FRAME_CONTEXT fc;
    QUANTIZER *quantizer;
    unsigned int Buff2Offset;
    FRAME_HEADER Header;
    int CodedBlockIndex;
    unsigned char *DataOutputInPtr;
    FRAG_INFO *FragInfo;
    FRAG_INFO *FragInfoAlloc;
    BOOL_CODER br;
    BOOL_CODER br2;
    _BITREADER br3;
    FRAMEINFO_INSTANCE *frameinfo;
    CONFIG_TYPE Configuration;
    unsigned int PostProcessingLevel;
    unsigned int YPlaneSize;
    unsigned int UVPlaneSize;
    unsigned int VFragments;
    unsigned int HFragments;
    unsigned int UnitFragments;
    unsigned int YPlaneFragments;
    unsigned int UVPlaneFragments;
    unsigned int ReconYPlaneSize;
    unsigned int ReconUVPlaneSize;
    unsigned int YDataOffset;
    unsigned int UDataOffset;
    unsigned int VDataOffset;
    unsigned int ReconYDataOffset;
    unsigned int ReconUDataOffset;
    unsigned int ReconVDataOffset;
    CODING_MODE LastMode;
    unsigned int MacroBlocks;
    unsigned int MBRows;
    unsigned int MBCols;
    unsigned char *ThisFrameReconAlloc;
    unsigned char *GoldenFrameAlloc;
    unsigned char *LastFrameReconAlloc;
    unsigned char *ThisFrameRecon;
    unsigned char *GoldenFrame;
    unsigned char *LastFrameRecon;
    unsigned char *OtherFrameRecon;
    short *quantized_list;
    unsigned char FragCoefEOB;
    short *ReconDataBuffer;
    short *TmpReconBuffer;
    short *TmpDataBuffer;
    void (**idct)(short *, short *, short *);
    unsigned char MergedScanOrder[64];
    unsigned char ModifiedScanOrder[64];
    unsigned char EobOffsetTable[64];
    unsigned char ScanBands[64];
    unsigned int mvNearOffset[16];
    int MultiStream;
    int RefreshGoldenFrame;
    int probInterlaced;
    unsigned char ZeroRunProbs[2][14];
    char *predictionMode;
    char *predictionModeAlloc;
    MOTION_VECTOR *MBMotionVector;
    MOTION_VECTOR *MBMotionVectorAlloc;
    unsigned char PredictionFilterMode;
    unsigned char PredictionFilterMvSizeThresh;
    unsigned int PredictionFilterVarThresh;
    unsigned int DcHuffCode[2][12];
    _huffnode DcHuffTree[2][12];
    unsigned int DcHuffProbs[2][12];
    unsigned char DcHuffLength[2][12];
    unsigned int AcHuffCode[3][2][6][12];
    _huffnode AcHuffTree[3][2][6][12];
    unsigned int AcHuffProbs[3][2][6][12];
    unsigned char AcHuffLength[3][2][6][12];
    unsigned int ZeroHuffCode[2][14];
    _huffnode ZeroHuffTree[2][14];
    unsigned int ZeroHuffProbs[2][14];
    unsigned char ZeroHuffLength[2][14];
    int UseHuffman;
    unsigned short DcHuffLUT[2][64];
    unsigned short AcHuffLUT[3][2][6][64];
    unsigned short ZeroHuffLUT[2][64];
    _DcUnpackLut DcUnpackLUT[2][256];
    int CurrentDcRunLen[2];
    int CurrentAc1RunLen[2];
    unsigned char MBModeProb[11];
    unsigned char BModeProb[11];
    unsigned char Inter00Prob;
    unsigned int AvgFrameQIndex;
    int testMode;
    char *MBInterlacedAlloc;
    char *MBInterlaced;
    RAW_BUFFER HuffBuffer;
    unsigned char MvSignProbs[2];
    unsigned char IsMvShortProb[2];
    unsigned char MvShortProbs[2][7];
    unsigned char MvSizeProbs[2][8];
    unsigned char probXmitted[4][2][10];
    unsigned char probModeSame[4][10];
    unsigned char probMode[4][10][9];
    unsigned char DcProbs[22];
    unsigned char AcProbs[396];
    unsigned char DcNodeContexts[2][3][5];
    unsigned char FrameType;
    int useJOB;
    void *jobScheduler;
    int jobAffinity;
    int curJobIndex;
    int UsingEncoder;
    EA::Jobs::Job *jobs;
    DecodeCallBackJobParams *decodeCallbakJobParams;
    DecodeJobParams *decodeJobParams;
    EA::Thread::Semaphore *pDecDoneSemaphore;
    EA::Thread::Semaphore *pCallbackDoneSemaphore;
    void *pDecDoneSemaphoreMem;
    void *pCallbackDoneSemaphoreMem;
    int *tempAlignedBuffer;
};

// decodembs.c: the token decoder setup and the frame's macroblock loop.
extern UINT32 *pMBrow;
extern const int VP6_CoeffToBand[BLOCK_SIZE];

void BuildScanOrder(PB_INSTANCE *pbi, UINT8 *ScanBands);
void BoolTreeToHuffCodes(UINT8 *BoolTreeProbs, UINT32 *HuffProbs);
void ZerosBoolTreeToHuffCodes(UINT8 *BoolTreeProbs, UINT32 *HuffProbs);
void ConvertBoolTrees(PB_INSTANCE *pbi);
void VP6_ConfigureEntropyDecoder(PB_INSTANCE *pbi, UINT8 FrameType);
void VP6_ResetLeftContext(PB_INSTANCE *pbi);
void VP6_ResetAboveContext(PB_INSTANCE *pbi);
void VP6_UpdateContext(PB_INSTANCE *pbi, BLOCK_CONTEXT *c, BLOCK_POSITION bp);
void VP6_UpdateContextA(PB_INSTANCE *pbi, BLOCK_CONTEXT *c, BLOCK_POSITION bp);
UINT8 VP6_ReadTokensPredictA(PB_INSTANCE *pbi, INT16 *CoeffData, UINT32 Plane, BLOCK_CONTEXT *Above,
                             BLOCK_CONTEXT *Left);
void VP6_DecodeFrameMbs(PB_INSTANCE *pbi);

// DFrameR.c: the frame header reader.
void InitHeaderBuffer(FRAME_HEADER *Header, unsigned char *Buffer);
UINT32 ReadHeaderBits(FRAME_HEADER *Header, UINT32 BitsRequired);
int VP6_LoadFrame(PB_INSTANCE *pbi);
void VP6_SetFrameType(PB_INSTANCE *pbi, UINT8 FrType);
UINT8 VP6_GetFrameType(PB_INSTANCE *pbi);

// FrameIni.c: allocation of the per-frame buffers and the frame geometry.
void VP6_DeleteFragmentInfo(PB_INSTANCE *pbi);
int VP6_AllocateFragmentInfo(PB_INSTANCE *pbi);
void VP6_DeleteFrameInfo(PB_INSTANCE *pbi);
int VP6_AllocateFrameInfo(PB_INSTANCE *pbi, unsigned int FrameSize);
int VP6_InitFrameDetails(PB_INSTANCE *pbi);

// pb_globals.c: creation and deletion of the decoder instance.
void VP6_DeleteTmpBuffers(PB_INSTANCE *pbi);
int VP6_AllocateTmpBuffers(PB_INSTANCE *pbi);
void VP6_DeletePBInstance(PB_INSTANCE **pbi);
PB_INSTANCE *VP6_CreatePBInstance(void);
extern const int VP6_ModeUsesMC[];   // per CODING_MODE: 1 when the mode predicts from a motion vector

// DSystemDependant.c: selects the machine-specific functions; warnings (ignored).
void VP6_DMachineSpecificConfig(void);
void VP6_IssueWarning(char *WarningString);

// decodembs.inl, compiled into criticalpath.c (out of line there: map `f`).
int nDecodeBool(BOOL_CODER *br, int probability);
void VP6_PredictDC(PB_INSTANCE *pbi, BLOCK_POSITION bp, INT16 *LastDC, BLOCK_CONTEXT *Above, BLOCK_CONTEXT *Left);
void VP6_DecodeMacroBlock(PB_INSTANCE *pbi, UINT32 MBrow, UINT32 MBcol);

// criticalpath.c: the reference frame of each coding mode, the smallest value of each token and the default scan
// bands.
extern const int VP6_Mode2Frame[];
extern const UINT32 VP6_HuffTokenMinVal[MAX_ENTROPY_TOKENS];
extern const UINT8 DefaultNonInterlacedScanBands[BLOCK_SIZE];
extern const UINT8 DefaultInterlacedScanBands[BLOCK_SIZE];

/**
  \brief Reads an unsigned value of bits bits, most significant first, each with probability 1/2.
  \param br    The boolean decoder.
  \param bits  Number of bits.
  \return      The value.
*/
// 0x83CD23A8 (the copy in decodembs.obj; it has no public symbol, so static here)
static int VP6_bitread(BOOL_CODER *br, int bits)
{
    int z = 0;
    while (--bits >= 0)
        z |= VP6_DecodeBool128(br) << bits;
    return z;
}

#endif // VP6_PBDLL_H
