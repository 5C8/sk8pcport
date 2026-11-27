// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Types the VP6 decoder and encoder share: macroblock coding modes, motion vectors, the block contexts the token
/// decoder predicts from, and the per-macroblock state (_MACROBLOCK_INFO).
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (33 vp6
/// modules include it, encoder and decoder); the types are Skate 2's (vp6 2.02.01), whose PB_INSTANCE layout matches
/// the offsets this binary's decoder uses. Which of these types sat here rather than in pbdll.h or another header of
/// the chain is UNPROVEN.

#ifndef VP6_CODEC_COMMON_H
#define VP6_CODEC_COMMON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"

// Coefficient tokens: values 0 to 4, six value categories with extra bits, end of block (the On2 names of VP6's
// successor VP8, which kept them; the values are those the decoder's token trees produce).
#define ZERO_TOKEN              0
#define ONE_TOKEN               1
#define TWO_TOKEN               2
#define THREE_TOKEN             3
#define FOUR_TOKEN              4
#define DCT_VAL_CATEGORY1       5
#define DCT_VAL_CATEGORY2       6
#define DCT_VAL_CATEGORY3       7
#define DCT_VAL_CATEGORY4       8
#define DCT_VAL_CATEGORY5       9
#define DCT_VAL_CATEGORY6       10
#define DCT_EOB_TOKEN           11
#define MAX_ENTROPY_TOKENS      12

// Nodes of the coefficient token tree: index of each binary decision's probability. VP6 tests zero before end of
// block (VP8 swapped the first two).
#define ZERO_CONTEXT_NODE           0
#define EOB_CONTEXT_NODE            1
#define ONE_CONTEXT_NODE            2
#define LOW_VAL_CONTEXT_NODE        3
#define TWO_CONTEXT_NODE            4
#define THREE_CONTEXT_NODE          5
#define HIGH_LOW_CONTEXT_NODE       6
#define CAT_ONE_CONTEXT_NODE        7
#define CAT_THREEFOUR_CONTEXT_NODE  8
#define CAT_THREE_CONTEXT_NODE      9
#define CAT_FIVE_CONTEXT_NODE       10

#define BLOCK_SIZE              64  // coefficients of an 8x8 block
#define PREC_CASES              3   // classes of the preceding token: zero, one, larger
#define VP6_AC_BANDS            6   // coefficient bands of the AC probabilities
#define ZRL_BANDS               2   // zero-run probability sets: runs starting before and from position 6
#define ZERO_RUN_PROB_CASES     14  // probabilities of one zero-run tree
#define DC_TOKEN_CONTEXTS       3   // DC contexts: how many of the above and left blocks start with a nonzero token
#define CONTEXT_NODES           5   // DC tree nodes whose probability depends on that context
#define SCAN_ORDER_BANDS        16  // bands the frame header can assign coefficient positions to
#define BORDER_MBS              3   // macroblock rows and columns of border around the coded picture

// Offsets into PB_INSTANCE::DcProbs (per plane) and AcProbs (per plane, preceding token class and band).
#define DCProbOffset(Plane, Node) ((Plane) * (MAX_ENTROPY_TOKENS - 1) + (Node))
#define ACProbOffset(Plane, Prec, Band, Node) \
    ((Plane) * PREC_CASES * VP6_AC_BANDS * (MAX_ENTROPY_TOKENS - 1) + (Prec) * VP6_AC_BANDS * (MAX_ENTROPY_TOKENS - 1) + \
     (Band) * (MAX_ENTROPY_TOKENS - 1) + (Node))

/// How a macroblock is predicted: from the previous frame (no, a coded, the nearest or the near motion vector, or one
/// vector per luma block), intra, or from the golden frame.
enum CODING_MODE
{
    CODE_INTER_NO_MV = 0,
    CODE_INTRA = 1,
    CODE_INTER_PLUS_MV = 2,
    CODE_INTER_NEAREST_MV = 3,
    CODE_INTER_NEAR_MV = 4,
    CODE_USING_GOLDEN = 5,
    CODE_GOLDEN_MV = 6,
    CODE_INTER_FOURMV = 7,
    CODE_GOLD_NEAREST_MV = 8,
    CODE_GOLD_NEAR_MV = 9,
    DO_NOT_CODE = 16,
};

/// The six 8x8 blocks of a macroblock: four luma, then U and V.
enum BLOCK_POSITION
{
    TOP_LEFT_Y_BLOCK = 0,
    TOP_RIGHT_Y_BLOCK = 1,
    BOTTOM_LEFT_Y_BLOCK = 2,
    BOTTOM_RIGHT_Y_BLOCK = 3,
    U_BLOCK = 4,
    V_BLOCK = 5,
};

/// A motion vector (4 bytes).
struct MOTION_VECTOR
{
    short x;
    short y;
};

/// What the token decoder knows of a neighboring block (16 bytes): its first token, coding mode, reference frame and
/// DC value.
struct BLOCK_CONTEXT
{
    unsigned char Token;
    CODING_MODE Mode;
    unsigned short Frame;
    short Dc;
    unsigned char unused[3];
};

/// The block contexts of the current frame (112 bytes): the left neighbors of the current macroblock, the row of above
/// neighbors per plane (with their allocations) and the last DC value per plane and reference frame.
struct FRAME_CONTEXT
{
    BLOCK_CONTEXT LeftY[2];
    BLOCK_CONTEXT LeftU;
    BLOCK_CONTEXT LeftV;
    BLOCK_CONTEXT *AboveY;
    BLOCK_CONTEXT *AboveU;
    BLOCK_CONTEXT *AboveV;
    BLOCK_CONTEXT *AboveYAlloc;
    BLOCK_CONTEXT *AboveUAlloc;
    BLOCK_CONTEXT *AboveVAlloc;
    short LastDcY[4];
    short LastDcU[4];
    short LastDcV[4];
};

/// The macroblock being coded (200 bytes): coefficients, contexts, modes and motion vectors of its blocks, the
/// candidate (nearest/near) vectors, and its position and pointers in the source and reconstruction frames.
struct _MACROBLOCK_INFO
{
    short (*Coeffs)[64];
    BLOCK_CONTEXT *Above;
    BLOCK_CONTEXT *Left;
    short *LastDc;
    CODING_MODE Mode;
    CODING_MODE BlockMode[6];
    MOTION_VECTOR Mv[6];
    MOTION_VECTOR NearestInterMVect;
    MOTION_VECTOR NearInterMVect;
    int NearestMvIndex;
    MOTION_VECTOR NearestGoldMVect;
    MOTION_VECTOR NearGoldMVect;
    int NearestGMvIndex;
    unsigned int MBrow;
    unsigned int MBcol;
    BLOCK_POSITION bp;
    unsigned int Source;
    int CurrentSourceStride;
    int FrameSourceStride;
    unsigned int SourcePtr[6];
    unsigned int ReconPtr[6];
    unsigned int SourceY;
    unsigned int SourceX;
    unsigned int Recon;
    int CurrentReconStride;
    unsigned int Plane;
    int MvShift;
    int MvModMask;
    int FrameReconStride;
    int Interlaced;
};

/// Coding mode and motion vector of one 8x8 fragment (4 bytes of bit-fields).
struct FRAG_INFO
{
    unsigned int FragCodingMode : 4;
    int MVectorX : 8;
    int MVectorY : 8;
};

#endif // VP6_CODEC_COMMON_H
