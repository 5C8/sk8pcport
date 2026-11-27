// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 decoder's per-macroblock path on Xenon in one translation unit: the token, mode and vector decoders, the
/// VMX reconstruction, prediction filters and inverse DCT, all included here so that VP6_DecodeBlock and
/// VP6_DecodeMacroBlock can inline them; plus the decoder's tables and vector constants.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (Skate 2's obj is
/// criticalpath.c.obj; the include order is the order the binary's code was emitted in; the names of the static
/// tables are Skate 2's). Which file defines the vector constants vHalf .. v15by32 is UNPROVEN (Skate 2's statics list
/// vPerm0 .. vPerm2 between vZero and vPerm_UI8UI16, so one file defines them all); vZero_IDCT and the IDCT constants
/// follow xenonfilter.inl's literals in .rdata, so they are xenonidct.inl's; vHalf .. v15by32 follow
/// xenonreconstruct.inl's literals, so they are defined after that file (fin6).

#include "vp6/type_aliases.h"

#include <ppcintrinsics.h>
#include <vectorintrinsics.h>

#include "../cmn/pbdll.h"

/// Four ints or a VMX vector (the vector constants are written as ints).
union Vector4Int
{
    int mInt[4];
    __vector4 mVec;
};

/// A pair of bilinear filter taps as floats, one vector apart (16 bytes).
__declspec(align(16)) struct VFLOAT_2
{
    float x[2];
};

/// The smallest value of each token (ZERO_TOKEN .. DCT_EOB_TOKEN); the category tokens add their extra bits.
const UINT32 VP6_HuffTokenMinVal[MAX_ENTROPY_TOKENS] = { 0, 1, 2, 3, 4, 5, 7, 11, 19, 35, 67, 0 };

/// Huffman band of each coefficient position (in scan order) for the AC trees: 0 for position 1, 1 for 2 to 4, 2 for
/// 5 to 10, 3 from 11 on (entry 0, the DC position, is unused).
static const int VP6_CoeffToHuffBand[BLOCK_SIZE + 1] =
{
    -1, 0, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3,
     3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
     3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
     3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
     3
};

/// The default scan band of each coefficient position (VP6_ConfigureEntropyDecoder), progressive frames.
const UINT8 DefaultNonInterlacedScanBands[BLOCK_SIZE] =
{
     0,  0,  1,  1,  1,  2,  2,  2,  2,  2,  2,  3,  3,  4,  4,  4,
     5,  5,  5,  5,  6,  6,  7,  7,  7,  7,  7,  8,  8,  9,  9,  9,
     9,  9,  9, 10, 10, 11, 11, 11, 11, 11, 11, 12, 12, 12, 12, 12,
    12, 13, 13, 13, 13, 13, 14, 14, 14, 14, 15, 15, 15, 15, 15, 15
};

/// The default scan band of each coefficient position, interlaced frames.
const UINT8 DefaultInterlacedScanBands[BLOCK_SIZE] =
{
     0,  1,  0,  1,  1,  2,  5,  3,  2,  2,  2,  2,  4,  7,  8, 10,
     9,  7,  5,  4,  2,  3,  5,  6,  8,  9, 11, 12, 13, 12, 11, 10,
     9,  7,  5,  4,  6,  7,  9, 11, 12, 12, 13, 13, 14, 12, 11,  9,
     7,  9, 11, 12, 14, 14, 14, 15, 13, 11, 13, 15, 15, 15, 15, 15
};

/// The reference frame of each coding mode: 0 intra, 1 the last frame, 2 the golden frame.
const int VP6_Mode2Frame[] = { 1, 0, 1, 1, 1, 2, 2, 1, 2, 2 };

/// Masks of the low n bits, n = 0 .. 32.
static const UINT32 loMaskTbl_VP60[33] =
{
    0x00000000, 0x00000001, 0x00000003, 0x00000007, 0x0000000F, 0x0000001F, 0x0000003F, 0x0000007F,
    0x000000FF, 0x000001FF, 0x000003FF, 0x000007FF, 0x00000FFF, 0x00001FFF, 0x00003FFF, 0x00007FFF,
    0x0000FFFF, 0x0001FFFF, 0x0003FFFF, 0x0007FFFF, 0x000FFFFF, 0x001FFFFF, 0x003FFFFF, 0x007FFFFF,
    0x00FFFFFF, 0x01FFFFFF, 0x03FFFFFF, 0x07FFFFFF, 0x0FFFFFFF, 0x1FFFFFFF, 0x3FFFFFFF, 0x7FFFFFFF,
    0xFFFFFFFF
};

// Constants of the reconstruction and the filters, defined before xenonfilter.inl below (fin6: the binary's
// .rdata has them after xenonreconstruct.inl's literals); xenonreconstruct.inl uses these three.
extern const Vector4Int vZero;
extern const Vector4Int vPerm_UI8UI16;
extern const Vector4Int v128;

// The decoder's copy of VP6_PredictFilteredBlock takes a __restrict buffer (its mangled name).
#define RECON_RESTRICT __restrict

// In the order the binary's code was emitted.
#include "../cmn/boolhuff.inl"
#include "../cmn/decodembs.inl"
#include "../cmn/decodemode.inl"
#include "../cmn/decodemv.inl"
#include "../cmn/recon.inl"
#include "xenonreconstruct.inl"
/// 0.5 (rounding of the filters).
extern const __vector4 vHalf = { 0.5f, 0.5f, 0.5f, 0.5f };

/// Zero (the bytes the vperms below zero-extend with).
extern const Vector4Int vZero = { 0, 0, 0, 0 };

// vperm(vZero, pixels, vPermN): bytes 0-3, 4-7 and 8 of the pixels zero-extended to words.
static const Vector4Int vPerm0 = { 0x10, 0x11, 0x12, 0x13 };
static const Vector4Int vPerm1 = { 0x14, 0x15, 0x16, 0x17 };
static const Vector4Int vPerm2 = { 0x18, 0, 0, 0 };

/// vperm(vZero, pixels, vPerm_UI8UI16): bytes 0-7 of the pixels zero-extended to halfwords.
extern const Vector4Int vPerm_UI8UI16 = { 0x00100011, 0x00120013, 0x00140015, 0x00160017 };

/// 128 in each halfword (the bias of intra blocks).
extern const Vector4Int v128 = { 0x00800080, 0x00800080, 0x00800080, 0x00800080 };

/// 15 / 32 (not used by the decoder's code).
extern const __vector4 v15by32 = { 0.46875f, 0.46875f, 0.46875f, 0.46875f };

#include "xenonfilter.inl"
#include "xenonidct.inl"
