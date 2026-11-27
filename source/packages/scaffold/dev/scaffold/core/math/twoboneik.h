// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Two-bone inverse kinematics: solves a joint chain A-B-C for new middle and end joint positions
/// (Bpri, Cpri) within limits on the angle at the middle joint.

#ifndef SCAFFOLD_CORE_MATH_TWOBONEIK_H
#define SCAFFOLD_CORE_MATH_TWOBONEIK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"

namespace Math {

/// Outcome of a two-bone IK solve: whether the target could be reached.
enum TwoBoneIKresult
{
    reachable = 0,
    unreachable = 1,
    invalid = 2,
    alloptions = 3,
};

TwoBoneIKresult _TwoBoneIKSolve(const rw::math::vpu::Vector3 &A, const rw::math::vpu::Vector3 &B, const rw::math::vpu::Vector3 &C, rw::math::vpu::Vector3 *Bpri, rw::math::vpu::Vector3 *Cpri, const rw::math::vpu::VecFloat &MinThetaDeg, const rw::math::vpu::VecFloat &MaxThetaDeg, bool OverrideMaxWithOrig, unsigned int MaxRecurrsiveCalls);

TwoBoneIKresult TwoBoneIKSolve(const rw::math::vpu::Vector3 A, const rw::math::vpu::Vector3 B, const rw::math::vpu::Vector3 C, rw::math::vpu::Vector3 *Bpri, rw::math::vpu::Vector3 *Cpri, float MinThetaDeg, float MaxThetaDeg, bool OverrideMaxWithOrig, unsigned int MaxRecurrsiveCalls);

} // namespace Math

#endif // SCAFFOLD_CORE_MATH_TWOBONEIK_H
