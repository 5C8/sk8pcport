// (c) Electronic Arts. All Rights Reserved.

/// \file
/// VMX constants of the Xbox 360 physics code (rwphysics_base 5.01.00\include\native\xbox2\rw\physics): select
/// masks, vperm swizzle/permute/combine controls, identity rows, sign bits, the normal tolerance, one half and
/// the friction filter.
///
/// The PDB names this header in the file lists of 7 modules, but no function or line record comes from it.
/// Every constant has internal linkage (no map symbol). The compiler emits such a constant only in a unit where
/// a parsed (non-template) function body names it, in the order of the definitions here (fin6, _tests\fin6_t1.cpp).
/// So each physics unit has its own copy of the ten constants the shared inlines of simulation.h, driveframes.h,
/// rigidbodymethods.h and contactmethods.h name (rwp_Select_X1Y1Z1W0, rwp_Swizzle_Z0X0Y0W0/Y0Z0X0W0/Z0Z1X1W0/
/// Y0Y1Z1W0, rwp_Identity_Row0/2, rwp_Negative_Zero, rwp_Tolerance_Normal, rwp_One_Half; 8 full copies), and only
/// BB_runtime.rwpcore.obj, whose solver sources name the other 14, has all 24: its block 0x82342010-0x82342190
/// gives the order below (fin6: the two sets interleave there, so they were one list in this header).

#ifndef RWPHYSICS_BASE_PHYSICS_XENONCONSTANTS_H
#define RWPHYSICS_BASE_PHYSICS_XENONCONSTANTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include <vectorintrinsics.h>

/// vsel masks: lanes marked 1 come from the second operand, lanes marked 0 from the first.
__declspec(align(16)) const unsigned int rwp_Select_X1Y0Z0W0[4] = { 0xffffffffu, 0u, 0u, 0u };
__declspec(align(16)) const unsigned int rwp_Select_X1Y1Z1W0[4] = { 0xffffffffu, 0xffffffffu, 0xffffffffu };

/// vperm controls: each name lists the source lane of the result's x, y, z, w (0: first operand, 1: second).
/// Z0X0Y0W0 and Y0Z0X0W0 rotate x, y, z left and right (the cross products of the physics VMX code);
/// Z0Z1X1W0 and Y0Y1Z1W0 take the third and second rows of the world inverse inertia from m_Ifull and m_Isplt.
__declspec(align(16)) const unsigned int rwp_Swizzle_Z0X0Y0W0[4] = { 0x8090a0bu, 0x10203u, 0x4050607u, 0xc0d0e0fu };
__declspec(align(16)) const unsigned int rwp_Swizzle_Y0Z0X0W0[4] = { 0x4050607u, 0x8090a0bu, 0x10203u, 0xc0d0e0fu };
__declspec(align(16)) const unsigned int rwp_Swizzle_X0Y0Z0X0[4] = { 0x00010203u, 0x04050607u, 0x08090a0bu, 0x00010203u };
__declspec(align(16)) const unsigned int rwp_Swizzle_Z0Z1X1W0[4] = { 0x8090a0bu, 0x18191a1bu, 0x10111213u, 0xc0d0e0fu };
__declspec(align(16)) const unsigned int rwp_Swizzle_Y0Y1Z1W0[4] = { 0x4050607u, 0x14151617u, 0x18191a1bu, 0xc0d0e0fu };
__declspec(align(16)) const unsigned int rwp_Swizzle_Z0W0Y1X1[4] = { 0x08090a0bu, 0x0c0d0e0fu, 0x14151617u, 0x10111213u };
__declspec(align(16)) const unsigned int rwp_Swizzle_X0Y0Z1X1[4] = { 0x00010203u, 0x04050607u, 0x18191a1bu, 0x10111213u };
__declspec(align(16)) const unsigned int rwp_Permute_X0Y0X1Y1[4] = { 0x00010203u, 0x04050607u, 0x10111213u, 0x14151617u };
__declspec(align(16)) const unsigned int rwp_Combine_X0X0X0X1[4] = { 0x00010203u, 0x00010203u, 0x00010203u, 0x10111213u };
__declspec(align(16)) const unsigned int rwp_Combine_Y0Y0Y0Y1[4] = { 0x04050607u, 0x04050607u, 0x04050607u, 0x14151617u };
__declspec(align(16)) const unsigned int rwp_Combine_Z0Z0Z0Z1[4] = { 0x08090a0bu, 0x08090a0bu, 0x08090a0bu, 0x18191a1bu };
__declspec(align(16)) const unsigned int rwp_Combine_X1X0X0X1[4] = { 0x10111213u, 0x00010203u, 0x00010203u, 0x10111213u };
__declspec(align(16)) const unsigned int rwp_Combine_X0Y0Z0X1[4] = { 0x00010203u, 0x04050607u, 0x08090a0bu, 0x10111213u };
__declspec(align(16)) const unsigned int rwp_Combine_X0Y0Z0Y1[4] = { 0x00010203u, 0x04050607u, 0x08090a0bu, 0x14151617u };
__declspec(align(16)) const unsigned int rwp_Combine_X0Y0Z0Z1[4] = { 0x00010203u, 0x04050607u, 0x08090a0bu, 0x18191a1bu };
__declspec(align(16)) const unsigned int rwp_Transpo_Z0W0W1W1[4] = { 0x08090a0bu, 0x0c0d0e0fu, 0x1c1d1e1fu, 0x1c1d1e1fu };

/// Contact frame setup: the x and z axes, the sign bits (-0.0f), ...
const __vector4 rwp_Identity_Row0 = { 1.0f, 0.0f, 0.0f, 0.0f };
const __vector4 rwp_Identity_Row2 = { 0.0f, 0.0f, 1.0f, 0.0f };
__declspec(align(16)) const unsigned int rwp_Negative_Zero[4] = { 0x80000000u, 0x80000000u, 0x80000000u, 0x80000000u };

/// Friction filter: FLT_MAX in x and w, zero in y and z.
__declspec(align(16)) const unsigned int rwp_Friction_Filters[4] = { 0x7f7fffffu, 0u, 0u, 0x7f7fffffu };

/// ... the smallest squared length of a usable tangent, and one half.
const __vector4 rwp_Tolerance_Normal = { 9.99999975e-05f, 9.99999975e-05f, 9.99999975e-05f, 9.99999975e-05f };
const __vector4 rwp_One_Half = { 0.5f, 0.5f, 0.5f, 0.5f };

#endif // RWPHYSICS_BASE_PHYSICS_XENONCONSTANTS_H
