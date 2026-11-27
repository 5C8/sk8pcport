// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MaskScalar: a scalar comparison result as a vector mask (all bits set for true, clear for false).

#ifndef RW_MATH_VPU_MASKSCALAR_H
#define RW_MATH_VPU_MASKSCALAR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"

namespace rw {
namespace math {
namespace vpu {

/// The result of a VecFloat comparison (CompLessThan and the others) held in one VMX register:
/// every bit of every element set for true, clear for false. Select picks a value with it.
class MaskScalar
{
public:
    typedef const MaskScalar &InParam;
public:
    __vector4 mV;

    MaskScalar(unsigned int);

    MaskScalar(bool);

    MaskScalar(const __vector4 &v);

#if !RW_MATH_VPU_IMPLICIT_COPY
    MaskScalar(const MaskScalar &v);
#endif

    MaskScalar();

    MaskScalar &operator=(const MaskScalar &v);

    bool GetBool() const;

    unsigned int ToUInt32() const;
};

} // namespace vpu
} // namespace math
} // namespace rw

// The inline functions, included at the end as in the reference.
#include "rw/math/vpu/detail/maskscalar_type_inline.h"

#endif // RW_MATH_VPU_MASKSCALAR_H
