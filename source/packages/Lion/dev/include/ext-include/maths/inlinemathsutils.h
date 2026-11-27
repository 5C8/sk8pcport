// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Small inline maths helpers of Lion: the larger/smaller of two floats or ints.
/// The Lion library shipped without debug information: the Skate 1 PDB module file lists name this header
/// (render_lib, entity_lib, livingworldentity_lib) without its contents. The four helpers the binary has
/// as inline (COMDAT) functions with no other known home are placed here (UNPROVEN); the platform part,
/// xenon/inlinemathsutils.h, is included below.

#ifndef EXT_INCLUDE_MATHS_INLINEMATHSUTILS_H
#define EXT_INCLUDE_MATHS_INLINEMATHSUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/maths/xenon/inlinemathsutils.h"

// The larger of two floats (map: inline; the copy is in ParticleWaveForm.obj).
// 0x831D45C8
inline float fmax2(float aA, float aB)
{
    return (aA > aB) ? aA : aB;
}

// The smaller of two floats (map: inline; the copy is in ParticleWaveForm.obj).
// 0x831D45D8
inline float fmin2(float aA, float aB)
{
    return (aA < aB) ? aA : aB;
}

// The smaller of two ints (map: inline; the copy is in LionConvert.obj).
// 0x831CD600
inline int imin(int aA, int aB)
{
    return (aA < aB) ? aA : aB;
}

// The larger of two ints (map: inline; the copy is in ParticleBehaviour.obj, never called there).
// 0x831E4730
inline int imax(int aA, int aB)
{
    return (aA > aB) ? aA : aB;
}

#endif // EXT_INCLUDE_MATHS_INLINEMATHSUTILS_H
