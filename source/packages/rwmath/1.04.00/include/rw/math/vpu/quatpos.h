// (c) Electronic Arts. All Rights Reserved.

/// \file
/// QuatPos: a rigid transform held as a rotation quaternion and a translation, each in an
/// intrinsic vector register.

#ifndef RW_MATH_VPU_QUATPOS_H
#define RW_MATH_VPU_QUATPOS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"

namespace rw {
namespace math {
namespace vpu {

class VecFloat;
class VecFloatRefIndex;

/// A rotation (quat) followed by a translation (pos); the vpu counterpart of a 4x4 rigid transform.
class QuatPos
{
public:
    enum
    {
        IsAligned = 1,
    };

    typedef const QuatPos &InParam;
    typedef QuatPos &OutParam;
    typedef QuatPos &InOutParam;
    Quaternion quat;
    Vector3 pos;

    QuatPos(const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &);

    QuatPos(const VecFloat &, const VecFloat &, const VecFloat &, const VecFloat &, const VecFloat &, const VecFloat &, const VecFloat &);

    QuatPos(const float *);

    QuatPos(float, float, float, float, float, float, float);

    QuatPos(const __vector4 &, const __vector4 &);

    QuatPos(const Quaternion &q, const Vector3 &p);

#if !RW_MATH_VPU_IMPLICIT_COPY
    QuatPos(const QuatPos &rhs);
#endif

    QuatPos();

    QuatPos &operator=(const QuatPos &q);

    void Set(const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &);

    void Set(const VecFloat &, const VecFloat &, const VecFloat &, const VecFloat &, const VecFloat &, const VecFloat &, const VecFloat &);

    void Set(float, float, float, float, float, float, float);

    void SetQuaternion(const Quaternion &q);

    void SetPos(const Vector3 &v);

    void SetZero();

    void SetIdentity();

    const Quaternion &GetQuaternion() const;

    Quaternion &GetQuaternion();

    const Vector3 &GetPos() const;

    Vector3 &GetPos();

    // Member templates (the PDB member list leaves them out; no instance in the binary).
    template <VectorAxis QUAT_XSRC_INDEX, VectorAxis QUAT_YSRC_INDEX, VectorAxis QUAT_ZSRC_INDEX, VectorAxis QUAT_WSRC_INDEX,
              VectorAxis POS_XSRC_INDEX, VectorAxis POS_YSRC_INDEX, VectorAxis POS_ZSRC_INDEX>
    QuatPos(VecFloatRef<QUAT_XSRC_INDEX> quatX, VecFloatRef<QUAT_YSRC_INDEX> quatY, VecFloatRef<QUAT_ZSRC_INDEX> quatZ,
            VecFloatRef<QUAT_WSRC_INDEX> quatW, VecFloatRef<POS_XSRC_INDEX> posX, VecFloatRef<POS_YSRC_INDEX> posY,
            VecFloatRef<POS_ZSRC_INDEX> posZ);

    template <VectorAxis QUAT_XSRC_INDEX, VectorAxis QUAT_YSRC_INDEX, VectorAxis QUAT_ZSRC_INDEX, VectorAxis QUAT_WSRC_INDEX,
              VectorAxis POS_XSRC_INDEX, VectorAxis POS_YSRC_INDEX, VectorAxis POS_ZSRC_INDEX>
    void Set(VecFloatRef<QUAT_XSRC_INDEX> quatX, VecFloatRef<QUAT_YSRC_INDEX> quatY, VecFloatRef<QUAT_ZSRC_INDEX> quatZ,
             VecFloatRef<QUAT_WSRC_INDEX> quatW, VecFloatRef<POS_XSRC_INDEX> posX, VecFloatRef<POS_YSRC_INDEX> posY,
             VecFloatRef<POS_ZSRC_INDEX> posZ);
};

} // namespace vpu
} // namespace math
} // namespace rw

// The inline functions, included at the end as in the reference.
#include "rw/math/vpu/detail/quatpos_type_inline.h"

#endif // RW_MATH_VPU_QUATPOS_H
