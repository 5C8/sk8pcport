// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lookup tables of the RGB to YUV conversion of the VP6 encoder (defined in lutbl.cpp, used by ARGB32ToYV12).
/// The rwmovie library shipped without debug info, so this header was rebuilt from the binary (Skate 2, rwmovie
/// 3.01.01, lists it next to lutbl.cpp; the declarations follow the symbols ?YRMult@@3PAHA ...).

#ifndef RWMOVIE_VP6_ENCODER_LUTBL_H
#define RWMOVIE_VP6_ENCODER_LUTBL_H

#if defined _MSC_VER
    #pragma once
#endif

// Each table maps a colour component 0..255 to its term of a Y, U or V sum in 17.15 fixed point.
extern int YRMult[256];
extern int YGMult[256];
extern int YBMult[256];
extern int URMult[256];
extern int UGMult[256];
extern int UBVRMult[256];
extern int VGMult[256];
extern int VBMult[256];

#endif // RWMOVIE_VP6_ENCODER_LUTBL_H
