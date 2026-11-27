// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Math std header of scaffold (dev\scaffold\core\math).
///
/// Recreated (files1): the PDB names it in the file lists of 17 modules (ai_lib.obj, be_lib.obj, ...), but no
/// function or line record of the binary comes from it, so no code from it survives. Its other declarations
/// are unknown (the PDB keeps no type source lines).

#ifndef SCAFFOLD_MATH_MATHSTD_H
#define SCAFFOLD_MATH_MATHSTD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"

/// Scaffold's math namespace; game asserts spell the rwmath constants through it (Math::PI). The PDB has no
/// Math::PI constant or data: the units read their own rw::math::fpu::PI header copy, so this is a
/// using-declaration (the compiler emits no constant for it). Math::Abs (extendednodedata.cpp asserts) and
/// Math::MagnitudeSquared (compressedtypes.cpp asserts) are no procedure of the Skate 1, Skate 2 or Skate It
/// PDBs and the binary has no Math:: symbol for them: the code is rwmath's (fabs; the vpu MagnitudeSquared
/// inlines), so they are using-declarations too.
namespace Math {
using rw::math::fpu::PI;
using rw::math::fpu::Abs;
using rw::math::vpu::MagnitudeSquared;
} // namespace Math

#endif // SCAFFOLD_MATH_MATHSTD_H
