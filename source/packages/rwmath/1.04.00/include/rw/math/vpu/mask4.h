// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Mask4: the result of a Vector4 comparison as a vector mask, one element per component.

#ifndef RW_MATH_VPU_MASK4_H
#define RW_MATH_VPU_MASK4_H

#if defined _MSC_VER
    #pragma once
#endif

#include "maskscalar.h"

namespace rw {
namespace math {
namespace vpu {

/// The result of a Vector4 comparison (CompLessThan and the others) held in one VMX register:
/// every bit of an element set where the comparison is true, clear where it is false. Select picks
/// values with it, element by element.
class Mask4
{
public:
    typedef const Mask4 &InParam;

public:
    __vector4 mV;

    Mask4(const MaskScalar &, const MaskScalar &, const MaskScalar &, const MaskScalar &);

    Mask4(unsigned int, unsigned int, unsigned int, unsigned int);

    Mask4(bool, bool, bool, bool);

    Mask4(const __vector4 &v);

#if !RW_MATH_VPU_IMPLICIT_COPY
    Mask4(const Mask4 &v);
#endif

    Mask4();

    Mask4 &operator=(const Mask4 &v);

    MaskScalar GetX() const;

    MaskScalar GetY() const;

    MaskScalar GetZ() const;

    MaskScalar GetW() const;

    void SetX(const MaskScalar &);

    void SetY(const MaskScalar &);

    void SetZ(const MaskScalar &);

    void SetW(const MaskScalar &);
};

} // namespace vpu
} // namespace math
} // namespace rw

// The inline functions, included at the end as in the reference.
#include "rw/math/vpu/detail/mask4_type_inline.h"

#endif // RW_MATH_VPU_MASK4_H
