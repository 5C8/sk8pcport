// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Two-bone inverse kinematics: places the middle joint B of a joint chain A-B-C so that the end of
/// the chain reaches a target position, with the angle at the middle joint kept within limits.
///
/// The #line directives put the constants, the assert (its __LINE__ is passed to FailAssert) and
/// the functions on their lines of the original file.

#include "twoboneik.h"

#include "interpolators.h"
#include "math.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/impl/assert.h"

#include <xboxmath.h>

#line 6
namespace Math {

static rw::math::vpu::VecFloat kTwoBoneEPS(0.0005f);
static rw::math::vpu::VecFloat kOne(1.0f);
static rw::math::vpu::VecFloat kNegOne(-1.0f);
static rw::math::vpu::VecFloat kTwoPI(6.2831855f);
static rw::math::vpu::VecFloat kTwo(2.0f);
static rw::math::vpu::VecFloat kOneEighty(180.0f);
static rw::math::vpu::VecFloat kRadToDeg(rw::math::fpu::RADIANS_TO_DEGREES);
static rw::math::vpu::VecFloat kDegToRad(rw::math::fpu::DEGREES_TO_RADIANS);

/**
  \brief Solves the chain A-B-C for a target end position. The work is done in the plane of the
         chain: M has its x axis along A->C and its z axis along the chain's normal, Mpri the same
         plane with its x axis along A->Cpri. When the target is closer or farther than the joint
         limits allow, Cpri is moved into range and the solve repeats (at most MaxRecurrsiveCalls
         times).
  \param A                    The root joint.
  \param B                    The middle joint.
  \param C                    The end joint.
  \param Bpri                 Receives the new middle joint position.
  \param Cpri                 The target end position on entry; the end position reached on return.
  \param MinThetaDeg          The smallest middle joint angle, in degrees (below 90).
  \param MaxThetaDeg          The largest middle joint angle, in degrees.
  \param OverrideMaxWithOrig  Raise the largest angle to the chain's current angle when that is
                              larger.
  \param MaxRecurrsiveCalls   How many more times the target may be moved into range.
  \return                     reachable; unreachable (the chain is stretched straight towards the
                              target); invalid (no calls left, or a bone of zero length).
*/
#line 20
TwoBoneIKresult _TwoBoneIKSolve(const rw::math::vpu::Vector3 &A, const rw::math::vpu::Vector3 &B, const rw::math::vpu::Vector3 &C, rw::math::vpu::Vector3 *Bpri, rw::math::vpu::Vector3 *Cpri, const rw::math::vpu::VecFloat &MinThetaDeg, const rw::math::vpu::VecFloat &MaxThetaDeg, bool OverrideMaxWithOrig, unsigned int MaxRecurrsiveCalls)
{
    using namespace rw::math::vpu;
    XCORE_ASSERT_MSG(MinThetaDeg <= VecFloat(90.0f), "Invalid Minimum Theta Passed %0.4f\n", MinThetaDeg.GetFloat());

    if (MaxRecurrsiveCalls == 0)
    {
        *Cpri = C;
        *Bpri = B;
        return invalid;
    }

    const Vector3 AB = B - A;
    const Vector3 BC = C - B;
    const VecFloat lenAB = Magnitude(AB);
    const VecFloat lenBC = Magnitude(BC);
    if (lenAB < kTwoBoneEPS || lenBC < kTwoBoneEPS)
    {
        *Bpri = B;
        return invalid;
    }

    // The chain's frame: x along A->C, z along the chain's normal, origin A.
    const Vector3 N = Normalize(Cross(AB, BC));
    Matrix44Affine M;
    M.xAxis = Normalize(C - A);
    M.yAxis = Cross(M.xAxis, N);
    M.zAxis = N;
    M.wAxis = A;
    VecFloat determinant;
    const Matrix44Affine Minv = Inverse(M, determinant);

    // The target's frame: the same plane, x along A->Cpri.
    Matrix44Affine Mpri;
    Mpri.xAxis = Normalize(*Cpri - A);
    Mpri.yAxis = Cross(Mpri.xAxis, N);
    Mpri.zAxis = Cross(Mpri.yAxis, Mpri.xAxis);
    Mpri.wAxis = A;
    const Matrix44Affine Mpriinv = Inverse(Mpri, determinant);

    const Vector3 Aproj = TransformPoint(A, Minv);
    const Vector3 Cproj = TransformPoint(C, Minv);
    const Vector3 Bproj = TransformPoint(B, Minv);
    const Vector3 Cpriproj = TransformPoint(*Cpri, Mpriinv);
    const Vector3 v3 = Cpriproj - Aproj;
    const VecFloat distSq = v3.X() * v3.X() + v3.Y() * v3.Y();
    const VecFloat dist = Sqrt(distSq);

    // The chain's current angle at B.
    const VecFloat thetaDeg = ACos(Dot(AB, -BC) / (lenAB * -lenBC)) * kRadToDeg;
    VecFloat maxThetaDeg = MaxThetaDeg;
    if (thetaDeg > maxThetaDeg && OverrideMaxWithOrig)
    {
        maxThetaDeg = thetaDeg;
    }

    // The distances from A to C at the smallest and the largest angle (law of cosines).
    const VecFloat lenSqSum = lenAB * lenAB + lenBC * lenBC;
    const VecFloat twoLenProduct = kTwo * lenAB * lenBC;
    const VecFloat minDist = Sqrt(lenSqSum - twoLenProduct * Cos(MinThetaDeg * kDegToRad));
    const VecFloat maxDist = Sqrt(lenSqSum - twoLenProduct * Cos(maxThetaDeg * kDegToRad));

    if (minDist > dist || dist > maxDist)
    {
        if (dist > lenAB + lenBC && maxThetaDeg == kOneEighty)
        {
            // Out of reach and the chain may straighten: point it at the target.
            const Vector3 dir = Normalize(v3);
            const Vector3 newBproj = Aproj + dir * lenAB;
            const Vector3 newCproj = newBproj + dir * lenBC;
            *Bpri = TransformPoint(newBproj, Mpri);
            *Cpri = TransformPoint(newCproj, Mpri);
            return unreachable;
        }

        // Move the target just inside the range and solve again.
        if (dist > maxDist)
        {
            *Cpri = A + Normalize(*Cpri - A) * (maxDist - kTwoBoneEPS);
        }
        else
        {
            *Cpri = A + Normalize(*Cpri - A) * (minDist + kTwoBoneEPS);
        }
        return _TwoBoneIKSolve(A, B, C, Bpri, Cpri, MinThetaDeg, MaxThetaDeg, OverrideMaxWithOrig, MaxRecurrsiveCalls - 1);
    }

    // The angle at B that reaches the target.
    const VecFloat solvedThetaDeg = ACos(Clamp((lenSqSum - distSq) / twoLenProduct, kZero, kOne)) * kRadToDeg;
    if (MinThetaDeg >= solvedThetaDeg)
    {
        *Cpri = A + Normalize(*Cpri - A) * (minDist + kTwoBoneEPS);
        return _TwoBoneIKSolve(A, B, C, Bpri, Cpri, MinThetaDeg, MaxThetaDeg, OverrideMaxWithOrig, MaxRecurrsiveCalls - 1);
    }

    // The target's direction in the target frame, signed by the side B is on.
    VecFloat phi = ACos(Clamp(v3.X() / dist, kZero, kOne));
    if ((kZero > Bproj.Y() && Cpriproj.Y() > kZero) || (Bproj.Y() > kZero && kZero > Cpriproj.Y()))
    {
        phi = kNegOne * phi;
    }

    // The angle at A, and the two positions of B it gives (one on each side of A->C).
    const VecFloat theta1 = ACos(Clamp((lenAB * lenAB + distSq - lenBC * lenBC) / (kTwo * lenAB * dist) + phi, kZero, kOne));
    const Matrix44Affine rotation1 = Matrix44AffineFromZRotationAngle(theta1);
    const Matrix44Affine rotation2 = Matrix44AffineFromZRotationAngle(kTwoPI - theta1);
    const Vector3 AC = Cproj - Aproj;
    const Vector3 N1 = Normalize(TransformPoint(AC, rotation1));
    const Vector3 N2 = Normalize(TransformPoint(AC, rotation2));
    const Vector3 B1pri = TransformPoint(Aproj + N1 * lenAB, Mpri);
    const Vector3 B2pri = TransformPoint(Aproj + N2 * lenAB, Mpri);

    // Keep B on the side of A->C it was on.
    *Bpri = (Cproj.Y() > Bproj.Y()) ? B2pri : B1pri;
    return reachable;
}

/**
  \brief _TwoBoneIKSolve with the angle limits given as floats.
*/
#line 215
TwoBoneIKresult TwoBoneIKSolve(const rw::math::vpu::Vector3 A, const rw::math::vpu::Vector3 B, const rw::math::vpu::Vector3 C, rw::math::vpu::Vector3 *Bpri, rw::math::vpu::Vector3 *Cpri, float MinThetaDeg, float MaxThetaDeg, bool OverrideMaxWithOrig, unsigned int MaxRecurrsiveCalls)
{
    const rw::math::vpu::VecFloat _MaxThetaDeg(MaxThetaDeg);
    const rw::math::vpu::VecFloat _MinThetaDeg(MinThetaDeg);
    return _TwoBoneIKSolve(A, B, C, Bpri, Cpri, _MinThetaDeg, _MaxThetaDeg, OverrideMaxWithOrig, MaxRecurrsiveCalls);
}

} // namespace Math
