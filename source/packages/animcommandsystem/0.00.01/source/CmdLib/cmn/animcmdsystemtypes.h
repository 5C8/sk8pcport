// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Shared helpers of the animation command system's types: NaN checks on the vector values of a pose.

#ifndef SOURCE_CMDLIB_CMN_ANIMCMDSYSTEMTYPES_H
#define SOURCE_CMDLIB_CMN_ANIMCMDSYSTEMTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/math.h"

namespace AnimCmdSys {

/**
  \brief Checks that no component of a vector is a NaN.
  \param v  The vector to check.
  \return   true when all four components are numbers, false when any of them is a NaN.
*/
// 0x837916A0
inline bool CheckNanVector(rw::math::vpu::Vector4 v)
{
    // A NaN is the only value that does not compare equal to itself.
    return v.X() == v.X() && v.Y() == v.Y() && v.Z() == v.Z() && v.W() == v.W();
}

/**
  \brief Checks that no component of a quaternion is a NaN.
  \param q  The quaternion to check.
  \return   true when all four components are numbers, false when any of them is a NaN.
*/
// 0x83791720
inline bool CheckNanVector(rw::math::vpu::Quaternion q)
{
    return q.X() == q.X() && q.Y() == q.Y() && q.Z() == q.Z() && q.W() == q.W();
}

} // namespace AnimCmdSys

#endif // SOURCE_CMDLIB_CMN_ANIMCMDSYSTEMTYPES_H
