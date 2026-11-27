// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Vertex component converters of the skinning code: each packs vectors of floats into a vertex
/// format and unpacks them again (11:11:10 normalized, half floats, normalized fixed point).

#ifndef ANIMCMD_VECTORCONVERTUTILITIES_H
#define ANIMCMD_VECTORCONVERTUTILITIES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animcmd/vectorutilities_xenon.h"

/// Converts between three float vectors (x, y, z of four vertices) and the 11:11:10 normalized
/// format (one word per vertex), with the packing and unpacking constants made once.
/// PC: the constants (vec_fp_constants_norm_11_11_10) describe DEC3N 10:10:10, the PC packed normal.
struct vec_converter_11_11_10
{
    __vector4 pack_shifts;
    __vector4 pack_masks;
    __vector4 unpack_shifts;
    __vector4 unpack_rshifts;
    __vector4 unpack_masks;
    __vector4 pack_scales;
    __vector4 pack_offsets;
    __vector4 unpack_scales;
    __vector4 unpack_offsets;

    // 0x82EEAFE8
    vec_converter_11_11_10()
    {
        vec_pack_fp_constants_norm_11_11_10(pack_shifts, pack_masks, pack_scales, pack_offsets);
        vec_unpack_fp_constants_norm_11_11_10(unpack_shifts, unpack_rshifts, unpack_masks, unpack_scales, unpack_offsets);
    }

    // 0x82EEB118
    __vector4 pack(__vector4 x, __vector4 y, __vector4 z) const
    {
        return vec_pack_fp_s32(x, y, z, pack_shifts, pack_masks, pack_scales, pack_offsets);
    }

    __vector4 pack(__vector4, __vector4, __vector4, __vector4) const;

    // 0x82EEB1D8
    void unpack(__vector4 p, __vector4 &x, __vector4 &y, __vector4 &z) const
    {
        vec_unpack_fp_s32(p, x, y, z, unpack_shifts, unpack_rshifts, unpack_masks, unpack_scales, unpack_offsets);
    }

    void unpack(__vector4, __vector4 &, __vector4 &, __vector4 &, __vector4 &) const;
};

/// Converts between two float vectors and four-component half floats (two vertices per vector).
struct vec_converter_half
{
    __vector4 v0;

    // 0x82EEB2B8
    vec_converter_half()
    {
        v0 = __vspltisw(0);
    }

    // 0x82EEB2C8
    __vector4 pack(__vector4 x, __vector4 y) const
    {
        // x's halves go to the high 64 bits, y's to the low 64 bits.
        __vector4 result = __vpkd3d(v0, x, VPACK_FLOAT16_4, VPACK_64HI, 2);
        return __vpkd3d(result, y, VPACK_FLOAT16_4, VPACK_64LO, 0);
    }

    // 0x82EEB2E8
    __vector4 unpack(__vector4 p) const
    {
        // vpkuwum gathers the low halfword of each word for vupkd3d.
        return __vupkd3d(__vpkuwum(p, p), VPACK_FLOAT16_4);
    }
};

/// Converts between two float vectors (-1 to 1) and eight normalized 16-bit fixed-point values.
struct vec_converter_normfixed
{
    __vector4 v0;

    // 0x82EEB300
    vec_converter_normfixed()
    {
        v0 = __vspltisw(0);
    }

    // 0x82EEB310
    __vector4 pack(__vector4 x, __vector4 y) const
    {
        __vector4 shift = __vspltisw(-16);  // vsrw shifts by the low 5 bits: 16
        return __vpkuwum(__vsrw(__vctsxs(x, 31), shift), __vsrw(__vctsxs(y, 31), shift));
    }

    // 0x82EEB338
    __vector4 unpack(__vector4 p) const
    {
        // (p << 16) | p, read as signed 1.31 fixed point.
        return __vcfsx(__vor(__vslw(p, __vspltisw(-16)), p), 31);
    }
};

#endif // ANIMCMD_VECTORCONVERTUTILITIES_H
