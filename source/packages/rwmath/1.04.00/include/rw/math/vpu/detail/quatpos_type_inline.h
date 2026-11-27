// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The inline members of rw::math::vpu::QuatPos: construction, assignment and access to the
/// rotation and the translation.
///
/// Written as the reference (RenderWare math 1.02 vpu/detail/quatpos_type_inline.h; the PDB lines
/// of this version are the reference's). The reference's fpu::QuatPosTemplate constructor is left
/// out (no fpu/quatpos.h in this tree), and so is its EndianSwap(QuatPos) (not in the binary; this
/// tree has no EndianSwap(Quaternion)). The member templates are declared in
/// rw/math/vpu/quatpos.h, which includes this file at its end as the reference does.

#ifndef RW_MATH_VPU_DETAIL_QUATPOS_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_QUATPOS_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/quatpos.h"

namespace rw {
namespace math {
namespace vpu {

/**
  \brief Uninitialized transform.
*/
// 0x82D05250
inline QuatPos::QuatPos()
{
}

// 0x82D05258
#if !RW_MATH_VPU_IMPLICIT_COPY
inline QuatPos::QuatPos(const QuatPos &rhs)
{
    quat.mV = rhs.quat.mV;
    pos.mV = rhs.pos.mV;
}
#endif

/**
  \brief The rotation q followed by the translation p.
*/
// 0x82D05278
inline QuatPos::QuatPos(const Quaternion &q, const Vector3 &p)
    : quat(q)
    , pos(p)
{
}

inline QuatPos::QuatPos(const __vector4 &q, const __vector4 &p)
    : quat(q)
    , pos(p)
{
}

inline QuatPos::QuatPos(float quatX, float quatY, float quatZ, float quatW, float posX, float posY, float posZ)
    : quat(quatX, quatY, quatZ, quatW)
    , pos(posX, posY, posZ)
{
}

/**
  \brief The rotation from the four floats at xyzw_xyz (16-byte aligned), the translation from the
         next three (xyzw_xyz + 4, aligned too).
*/
inline QuatPos::QuatPos(const float *xyzw_xyz)
    : quat(RW_MATH_VPU_LoadFromAlignedFloatPointer(xyzw_xyz))
    , pos(RW_MATH_VPU_LoadFromAlignedFloatPointer(&xyzw_xyz[4]))
{
}

inline QuatPos::QuatPos(const VecFloat &quatX, const VecFloat &quatY, const VecFloat &quatZ, const VecFloat &quatW,
                        const VecFloat &posX, const VecFloat &posY, const VecFloat &posZ)
    : quat(quatX, quatY, quatZ, quatW)
    , pos(posX, posY, posZ)
{
}

inline QuatPos::QuatPos(const VecFloatRefIndex &quatX, const VecFloatRefIndex &quatY, const VecFloatRefIndex &quatZ,
                        const VecFloatRefIndex &quatW, const VecFloatRefIndex &posX, const VecFloatRefIndex &posY,
                        const VecFloatRefIndex &posZ)
    : quat(quatX, quatY, quatZ, quatW)
    , pos(posX, posY, posZ)
{
}

template <VectorAxis QUAT_XSRC_INDEX, VectorAxis QUAT_YSRC_INDEX, VectorAxis QUAT_ZSRC_INDEX, VectorAxis QUAT_WSRC_INDEX,
          VectorAxis POS_XSRC_INDEX, VectorAxis POS_YSRC_INDEX, VectorAxis POS_ZSRC_INDEX>
inline QuatPos::QuatPos(VecFloatRef<QUAT_XSRC_INDEX> quatX, VecFloatRef<QUAT_YSRC_INDEX> quatY, VecFloatRef<QUAT_ZSRC_INDEX> quatZ,
                        VecFloatRef<QUAT_WSRC_INDEX> quatW, VecFloatRef<POS_XSRC_INDEX> posX, VecFloatRef<POS_YSRC_INDEX> posY,
                        VecFloatRef<POS_ZSRC_INDEX> posZ)
    : quat(quatX, quatY, quatZ, quatW)
    , pos(posX, posY, posZ)
{
}

// 0x82D05298
inline QuatPos &QuatPos::operator=(const QuatPos &q)
{
    quat.mV = q.quat.mV;
    pos.mV = q.pos.mV;
    return *this;
}

/**
  \brief Sets the rotation (x, y, z, w) and the translation (x, y, z).
*/
inline void QuatPos::Set(float quatX, float quatY, float quatZ, float quatW, float posX, float posY, float posZ)
{
    quat.Set(quatX, quatY, quatZ, quatW);
    pos.Set(posX, posY, posZ);
}

inline void QuatPos::Set(const VecFloat &quatX, const VecFloat &quatY, const VecFloat &quatZ, const VecFloat &quatW,
                         const VecFloat &posX, const VecFloat &posY, const VecFloat &posZ)
{
    quat.Set(quatX, quatY, quatZ, quatW);
    pos.Set(posX, posY, posZ);
}

inline void QuatPos::Set(const VecFloatRefIndex &quatX, const VecFloatRefIndex &quatY, const VecFloatRefIndex &quatZ,
                         const VecFloatRefIndex &quatW, const VecFloatRefIndex &posX, const VecFloatRefIndex &posY,
                         const VecFloatRefIndex &posZ)
{
    quat.Set(quatX, quatY, quatZ, quatW);
    pos.Set(posX, posY, posZ);
}

template <VectorAxis QUAT_XSRC_INDEX, VectorAxis QUAT_YSRC_INDEX, VectorAxis QUAT_ZSRC_INDEX, VectorAxis QUAT_WSRC_INDEX,
          VectorAxis POS_XSRC_INDEX, VectorAxis POS_YSRC_INDEX, VectorAxis POS_ZSRC_INDEX>
inline void QuatPos::Set(VecFloatRef<QUAT_XSRC_INDEX> quatX, VecFloatRef<QUAT_YSRC_INDEX> quatY, VecFloatRef<QUAT_ZSRC_INDEX> quatZ,
                         VecFloatRef<QUAT_WSRC_INDEX> quatW, VecFloatRef<POS_XSRC_INDEX> posX, VecFloatRef<POS_YSRC_INDEX> posY,
                         VecFloatRef<POS_ZSRC_INDEX> posZ)
{
    quat.Set(quatX, quatY, quatZ, quatW);
    pos.Set(posX, posY, posZ);
}

// 0x82DF0118
inline void QuatPos::SetQuaternion(const Quaternion &q)
{
    quat = q;
}

// 0x82DF0128
inline void QuatPos::SetPos(const Vector3 &v)
{
    pos = v;
}

/**
  \brief All seven elements zero (not a valid rotation).
*/
inline void QuatPos::SetZero()
{
    Set(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
}

/**
  \brief The identity transform: rotation (0, 0, 0, 1), translation (0, 0, 0).
*/
inline void QuatPos::SetIdentity()
{
    Set(0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f);
}

// 0x82DF0140
inline Quaternion &QuatPos::GetQuaternion()
{
    return quat;
}

// 0x82E84368
inline const Quaternion &QuatPos::GetQuaternion() const
{
    return quat;
}

// 0x82DF0148
inline Vector3 &QuatPos::GetPos()
{
    return pos;
}

// 0x82E84380
inline const Vector3 &QuatPos::GetPos() const
{
    return pos;
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_QUATPOS_TYPE_INLINE_H
