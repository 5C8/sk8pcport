// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Mask3: the result of a Vector3 comparison as a vector mask, one element per component.

#ifndef RW_MATH_VPU_MASK3_H
#define RW_MATH_VPU_MASK3_H

#if defined _MSC_VER
    #pragma once
#endif

#include "maskscalar.h"

namespace rw {
namespace math {
namespace vpu {

/// The result of a Vector3 comparison (CompLessThan and the others) held in one VMX register:
/// every bit of the x, y, z elements set where the comparison is true, clear where it is false
/// (w undefined). Select picks values with it, element by element.
class Mask3
{
public:
    typedef const Mask3 &InParam;

public:
    __vector4 mV;

    Mask3(const MaskScalar &, const MaskScalar &, const MaskScalar &);

    Mask3(unsigned int, unsigned int, unsigned int);

    Mask3(bool, bool, bool);

    Mask3(const __vector4 &v);

#if !RW_MATH_VPU_IMPLICIT_COPY
    Mask3(const Mask3 &v);
#endif

    Mask3();

    Mask3 &operator=(const Mask3 &v);

    MaskScalar GetX() const;

    MaskScalar GetY() const;

    MaskScalar GetZ() const;

    void SetX(const MaskScalar &);

    void SetY(const MaskScalar &);

    void SetZ(const MaskScalar &);
};

} // namespace vpu
} // namespace math
} // namespace rw

// The inline functions, included at the end as in the reference.
#include "rw/math/vpu/detail/mask3_type_inline.h"

#endif // RW_MATH_VPU_MASK3_H
