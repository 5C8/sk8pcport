// PC twin of decode/xenon/criticalpath.c (Skate 1 PC port; prototype: port/video/vp6_pc).
//
// decode/cmn holds the whole decoder except its per-macroblock critical path: criticalpath.c includes the cmn
// .inl files (token, mode and vector decoding, prediction) together with three VMX files (xenonreconstruct.inl,
// xenonfilter.inl, xenonidct.inl). Here the same cmn .inl files are included and the *_Xenon functions they call
// are the portable C ones: the On2 integer IDCTs of cmn/idctpart.c, the bilinear filters of cmn/vputil.c, and
// saturating reconstruction written out below. The tables are criticalpath.c's (Skate 2 names). Decoded 60 frames
// of Attract_english_ntsc.vp6 bit-exact against FFmpeg's VP6 decoder (docs/audio_video_plan.md section 6).
// decode/xenon's DSystemDependant.c and uoptsystemdependant.c are portable and compile as they are.
// Compiled as C++ like the rest of vp6 (sk8_c_as_cxx); <ppcintrinsics.h> is port/compat (__dcbt is a no-op).
#include "vp6/type_aliases.h"

#include <ppcintrinsics.h>

#include "../cmn/pbdll.h"

const UINT32 VP6_HuffTokenMinVal[MAX_ENTROPY_TOKENS] = { 0, 1, 2, 3, 4, 5, 7, 11, 19, 35, 67, 0 };

static const int VP6_CoeffToHuffBand[BLOCK_SIZE + 1] =
{
    -1, 0, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3,
     3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
     3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
     3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
     3
};

const UINT8 DefaultNonInterlacedScanBands[BLOCK_SIZE] =
{
     0,  0,  1,  1,  1,  2,  2,  2,  2,  2,  2,  3,  3,  4,  4,  4,
     5,  5,  5,  5,  6,  6,  7,  7,  7,  7,  7,  8,  8,  9,  9,  9,
     9,  9,  9, 10, 10, 11, 11, 11, 11, 11, 11, 12, 12, 12, 12, 12,
    12, 13, 13, 13, 13, 13, 14, 14, 14, 14, 15, 15, 15, 15, 15, 15
};

const UINT8 DefaultInterlacedScanBands[BLOCK_SIZE] =
{
     0,  1,  0,  1,  1,  2,  5,  3,  2,  2,  2,  2,  4,  7,  8, 10,
     9,  7,  5,  4,  2,  3,  5,  6,  8,  9, 11, 12, 13, 12, 11, 10,
     9,  7,  5,  4,  6,  7,  9, 11, 12, 12, 13, 13, 14, 12, 11,  9,
     7,  9, 11, 12, 14, 14, 14, 15, 13, 11, 13, 15, 15, 15, 15, 15
};

const int VP6_Mode2Frame[] = { 1, 0, 1, 1, 1, 2, 2, 1, 2, 2 };

static const UINT32 loMaskTbl_VP60[33] =
{
    0x00000000, 0x00000001, 0x00000003, 0x00000007, 0x0000000F, 0x0000001F, 0x0000003F, 0x0000007F,
    0x000000FF, 0x000001FF, 0x000003FF, 0x000007FF, 0x00000FFF, 0x00001FFF, 0x00003FFF, 0x00007FFF,
    0x0000FFFF, 0x0001FFFF, 0x0003FFFF, 0x0007FFFF, 0x000FFFFF, 0x001FFFFF, 0x003FFFFF, 0x007FFFFF,
    0x00FFFFFF, 0x01FFFFFF, 0x03FFFFFF, 0x07FFFFFF, 0x0FFFFFFF, 0x1FFFFFFF, 0x3FFFFFFF, 0x7FFFFFFF,
    0xFFFFFFFF
};

#define RECON_RESTRICT __restrict

#include "../cmn/boolhuff.inl"
#include "../cmn/decodembs.inl"
#include "../cmn/decodemode.inl"
#include "../cmn/decodemv.inl"
#include "../cmn/recon.inl"

// ---- portable bodies of the functions the .inl files declare -----------------------------------------------

// cmn/idctpart.c and cmn/vputil.c (C linkage-less C++ functions of the same library)
void IDctSlow(INT16 *InputData, INT16 *QuantMatrix, INT16 *OutputData);
void IDct10(INT16 *InputData, INT16 *QuantMatrix, INT16 *OutputData);
void IDct1(INT16 *InputData, INT16 *QuantMatrix, INT16 *OutputData);
void FilterBlock_C(UINT8 *ReconPtr1, UINT8 *ReconPtr2, UINT16 *ReconRefPtr, UINT32 PixelsPerLine, INT32 ModX,
                   INT32 ModY, BOOL UseBicubic);

static inline UINT8 sat8(int v) { return static_cast<UINT8>(v < 0 ? 0 : (v > 255 ? 255 : v)); }

// The Xenon IDCTs take the float copy of the dequantizer (dequant_coeffs_fp, built from dequant_coeffs by
// VP6_UpdateQ); its values are whole numbers, so the integer table is recovered exactly.
static inline void quant_from_fp(const float *fq, INT16 *q)
{
    for (int i = 0; i < 64; i++)
        q[i] = static_cast<INT16>(fq[i]);
}

__forceinline void IDctSlow_Xenon(INT16 *__restrict InputData, float *__restrict QuantMatrix,
                                  INT16 *__restrict OutputData, int *__restrict ip)
{
    (void)ip;
    INT16 q[64];
    quant_from_fp(QuantMatrix, q);
    IDctSlow(InputData, q, OutputData);
}

__forceinline void IDct10_Xenon(INT16 *__restrict InputData, float *__restrict QuantMatrix,
                                INT16 *__restrict OutputData, int *__restrict ip)
{
    (void)ip;
    INT16 q[64];
    quant_from_fp(QuantMatrix, q);
    IDct10(InputData, q, OutputData);
}

__forceinline void IDct1_Xenon(INT16 *__restrict InputData, INT16 *QuantMatrix, INT16 *__restrict OutputData)
{
    IDct1(InputData, QuantMatrix, OutputData);
}

inline void ScalarReconInter_Xenon(UINT8 *__restrict ReconPtr, UINT8 *__restrict RefPtr, INT16 *__restrict ChangePtr,
                                   UINT32 LineStep)
{
    for (int y = 0; y < 8; y++, ReconPtr += LineStep, RefPtr += LineStep, ChangePtr += 8)
        for (int x = 0; x < 8; x++)
            ReconPtr[x] = sat8(RefPtr[x] + ChangePtr[x]);
}

void ScalarReconIntra_Xenon(UINT8 *__restrict ReconPtr, UINT16 *__restrict ChangePtr, UINT32 LineStep)
{
    const INT16 *c = reinterpret_cast<const INT16 *>(ChangePtr);
    for (int y = 0; y < 8; y++, ReconPtr += LineStep, c += 8)
        for (int x = 0; x < 8; x++)
            ReconPtr[x] = sat8(c[x] + 128);
}

inline void ReconBlock_Xenon(INT16 *__restrict SrcBlock, INT16 *__restrict ReconRefPtr, UINT8 *__restrict DestBlock,
                             UINT32 LineStep)
{
    for (int y = 0; y < 8; y++, DestBlock += LineStep, SrcBlock += 8, ReconRefPtr += 8)
        for (int x = 0; x < 8; x++)
            DestBlock[x] = sat8(SrcBlock[x] + ReconRefPtr[x]);
}

inline void FilterBlock_Xenon(UINT8 *__restrict ReconPtr1, UINT8 *__restrict ReconPtr2,
                              UINT16 *__restrict ReconRefPtr, UINT32 PixelsPerLine, INT32 ModX, INT32 ModY,
                              INT32 UseBicubic, INT32 *__restrict TempBufferPtr)
{
    (void)TempBufferPtr;
    FilterBlock_C(ReconPtr1, ReconPtr2, ReconRefPtr, PixelsPerLine, ModX, ModY, UseBicubic);
}

// xenonidct.inl's zero vector: decodembs.inl prefetches it.
union Vector4Int
{
    int mInt[4];
    __vector4 mVec;
};
extern const Vector4Int vZero_IDCT = { { 0, 0, 0, 0 } };

// boolhuff.inl's decoders are __forceinline but decodemode.c / pbdll.h call them out of line (the console
// binary has out-of-line copies): odr-use them here so their COMDAT copies are emitted.
int (*volatile g_vp6KeepDecodeBool)(BOOL_CODER *, int) = &VP6_DecodeBool;
int (*volatile g_vp6KeepDecodeBool128)(BOOL_CODER *) = &VP6_DecodeBool128;
// The encoder (encodembs.c, PickModes.c) sees only recon.inl's inline declarations of the reconstruction and
// filter helpers and calls the decoder's out-of-line copies (map: `f i` in criticalpath.obj): odr-use them here
// too so their COMDAT copies are emitted.
void (*volatile g_vp6KeepScalarReconInter)(UINT8 *__restrict, UINT8 *__restrict, INT16 *__restrict, UINT32) =
    &ScalarReconInter_Xenon;
void (*volatile g_vp6KeepReconBlock)(INT16 *__restrict, INT16 *__restrict, UINT8 *__restrict, UINT32) =
    &ReconBlock_Xenon;
void (*volatile g_vp6KeepFilterBlock)(UINT8 *__restrict, UINT8 *__restrict, UINT16 *__restrict, UINT32, INT32, INT32,
                                      INT32, INT32 *__restrict) = &FilterBlock_Xenon;
void (*volatile g_vp6KeepReconstructBlock)(PB_INSTANCE *, BLOCK_POSITION) = &VP6_ReconstructBlock;
