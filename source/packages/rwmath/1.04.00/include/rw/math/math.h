// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The whole math library: the random number generator, the FPU (scalar) and VPU (vector unit)
/// types and their operations.
///
/// Not in the generated tree; recreated because the PDB module file lists name it (e.g.
/// rwcfeatureintersection.obj). In the reference (rwmath 1.02 and later) it includes random.h,
/// fpu.h, vpu.h and, from this version on, vpl.h (half.h and optimal.h came later: no module list
/// names them). The tree has no fpu.h, vpu.h or vpl.h (nor most of the per-type headers they
/// include, e.g. the vpu *_operation.h files, which only included their detail/*_inline.h
/// files), so this header includes the tree's rwmath headers directly, in the reference's
/// fpu.h/vpu.h order. vpl (vec/mem/float operations) is not in the tree and nothing in the binary
/// needs it.
///
/// Including this header makes a unit emit the fpu constants the parsed rwmath inline functions
/// name (rw/math/fpu/constants.h): rwcfeatureintersection.obj's literal block has 15 of them.

#ifndef RW_MATH_MATH_H
#define RW_MATH_MATH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/random.h"

// fpu.h
#include "rw/math/fpu/vector3.h"
#include "rw/math/fpu/vector4.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/fpu/trig.h"
#include "rw/math/fpu/vector3_operation.h"
#include "rw/math/fpu/vector4_operation.h"

// vpu.h
#include "rw/math/vpu/maskscalar.h"
#include "rw/math/vpu/mask3.h"
#include "rw/math/vpu/mask4.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector3plus.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/quatpos.h"
#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/matrix44affinepacked.h"
#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "rw/math/vpu/detail/maskscalar_operation_inline.h"
#include "rw/math/vpu/detail/mask3_operation_inline.h"
#include "rw/math/vpu/detail/mask4_operation_inline.h"
#include "rw/math/vpu/detail/vector2_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/quatpos_operation_inline.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "rw/math/vpu/detail/matrix44_operation_inline.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"

#endif // RW_MATH_MATH_H
