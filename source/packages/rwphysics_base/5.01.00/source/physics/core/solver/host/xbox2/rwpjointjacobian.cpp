// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JointJacobian::Build, the Xbox 360 solver's setup of one joint: the linear and angular
/// constraint rows, inverse inertia products, effective masses and the position and angle limits
/// of a joint between two rigid bodies.
///
/// RenderWare Physics 5.01 (no reference source covers the Xbox 360 solver). The frames and limits
/// are worked out with the rwmath vpu types; the jacobian itself is written with VMX intrinsics as
/// the binary computes it (as ContactJacobian::Build).

#include "private_jointjacobian.hpp"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "rw/physics/contactmethods.h"
#include "rw/physics/jointframes.h"
#include "rw/physics/jointlimits.h"
#include "rw/physics/jointmethods.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/xenonconstants.h"
#include "source/physics/core/types/private_quaternion.hpp"

namespace rw {
namespace physics {

/// Vector slots of a RigidBody (16 bytes each): m_com + m_Id, m_Ifull + m_invm, m_Isplt + m_state.
enum
{
    kBodyCom = 1,
    kBodyIfull = 7,
    kBodyIsplt = 8
};

/// Cosine of the cone angle above which the child x axis counts as aligned with the parent's (no
/// swing direction).
static rw::math::vpu::VecFloat ALMOST_ONE(0.99999f);
/// The largest float as a VecFloat: the bound of an unlimited axis. Built from a copy of MAX_FLOAT
/// (a temporary on the stack, as the binary's initializer makes).
static rw::math::vpu::VecFloat MAX_VECFLOAT(+rw::math::fpu::MAX_FLOAT);

/**
  \brief Builds the solver data of a joint.

  The linear rows are the axes of the parent's linear frame (m_L_*). The angular rows are the twist
  axis and two swing axes: the relative quaternion derivatives of a locked axis (whose angle error
  becomes a fixed limit), the parent frame axes of a free one, and for cones, hinges and axles the
  axes the swing limit is measured about. Each row pair gets the inverse inertia products of the
  active bodies, the diagonal effective masses and the lower and upper limits of the motion along
  it in this step (the separation or angle within the joint limits, plus the relative motion).

  \param jtx  The joint.
*/
// 0x83435BF8
void JointJacobian::Build(const Joint &jtx)
{
    using namespace rw::math::vpu;

    const JointFrames &sk = *jtx.GetFrames();
    const JointLimits &sl = *jtx.GetLimits();
    const RigidBody &A = *jtx.GetChild();
    const RigidBody &B = *jtx.GetParent();

    // The angular frames in world space, the jacobian of their relative orientation and the
    // rotation matrices of the frames, of the relative orientation and of the linear frame.
    const rw::math::vpu::Quaternion qatp = A.GetQuaternion() * sk.GetChildAngularFrame();
    const rw::math::vpu::Quaternion qbtp = B.GetQuaternion() * sk.GetParentAngularFrame();
    Jacobian_RQD jrd;
    jrd.Create(qatp, qbtp);

    const Matrix33 frameA = Matrix33FromQuaternion(qatp);
    const Matrix33 frameB = Matrix33FromQuaternion(qbtp);
    const Matrix33 R = Matrix33FromQuaternion(jrd.GetRelativeQuaternion());
    const Matrix33 L = Matrix33FromQuaternion(B.GetQuaternion() * sk.GetParentLinearFrame());

    // The lever arms of the frame origins.
    const Vector3 ra = Mult(sk.GetChildPosition(), A.GetOrientation());
    const Vector3 rb = Mult(sk.GetParentPosition(), B.GetOrientation());

    const VecFloat zero = GetVecFloat_Zero();
    const VecFloat one = GetVecFloat_One();
    const VecFloat two = GetVecFloat_Two();

    // The angular rows (twist, swing about the second and third axes) and the bounds of the
    // angles along them; free by default.
    Vector3 twistAxis = frameB.xAxis;
    Vector3 swingAxisY = frameB.yAxis;
    Vector3 swingAxisZ = frameB.zAxis;
    Vector3 upper(MAX_VECFLOAT, MAX_VECFLOAT, MAX_VECFLOAT);
    Vector3 lower(-MAX_VECFLOAT, -MAX_VECFLOAT, -MAX_VECFLOAT);

    switch (sl.GetSwingType())
    {
    case SWING_LOCKED:
        // Both swing angles held at zero: the quaternion rows, the angle errors as fixed bounds.
        swingAxisY = jrd.J_axis();
        swingAxisZ = jrd.K_axis();
        upper.SetY(two * jrd.J_error());
        lower.SetY(two * jrd.J_error());
        upper.SetZ(two * jrd.K_error());
        lower.SetZ(two * jrd.K_error());
        break;

    case SWING_CONE:
        // Unless the x axes are aligned (then the swing is free), the swing axis is perpendicular
        // to both x axes; the angle from the parent's x axis is bounded by the cone.
        if (!(R.xAxis.X() >= ALMOST_ONE))
        {
            const VecFloat invSin = one / Sqrt(MultAdd(VecFloat(R.yAxis.X()), VecFloat(R.yAxis.X()), R.zAxis.X() * R.zAxis.X()));
            swingAxisY = Cross(frameA.xAxis, frameB.xAxis) * invSin;
            const float coneLimit = sl.GetSwingLimit() - static_cast<float>(R.xAxis.X());
            lower.SetY(VecFloat(coneLimit) * invSin);
            swingAxisZ = Cross(swingAxisY, frameA.xAxis);
        }
        break;

    case SWING_HINGE:
        // A hinge about the second axis, with a limited angle.
        if (sl.GetTwistType() != TWIST_LOCKED)
        {
            upper.SetZ(-R.yAxis.X());
            lower.SetZ(-R.yAxis.X());
            swingAxisZ = Cross(frameA.xAxis, swingAxisY);
        }
        else
        {
            swingAxisZ = jrd.K_axis();
            lower.SetZ(two * jrd.K_error());
            upper.SetZ(two * jrd.K_error());
        }

        if (R.zAxis.X() != zero)
        {
            const float hingeLimit = sl.GetSwingLimit() - static_cast<float>(R.xAxis.X());
            const VecFloat bound = VecFloat(hingeLimit) / VecFloat(R.zAxis.X());
            if (zero > R.zAxis.X())
            {
                upper.SetY(bound);
            }
            else
            {
                lower.SetY(bound);
            }
        }
        break;

    case SWING_AXLE:
        // A hinge about the second axis without limit.
        if (sl.GetTwistType() != TWIST_LOCKED)
        {
            upper.SetZ(-R.yAxis.X());
            lower.SetZ(-R.yAxis.X());
            swingAxisZ = Cross(frameA.xAxis, swingAxisY);
        }
        else
        {
            swingAxisZ = jrd.K_axis();
            lower.SetZ(two * jrd.K_error());
            upper.SetZ(two * jrd.K_error());
        }
        break;

    default:
        break;
    }

    switch (sl.GetTwistType())
    {
    case TWIST_LOCKED:
        // The twist held at zero: the quaternion row, the angle error as a fixed bound.
        twistAxis = jrd.I_axis();
        lower.SetX(two * jrd.I_error());
        upper.SetX(two * jrd.I_error());
        break;

    case TWIST_ARC:
    {
        // The twist about the child's x axis, bounded on the side it is on.
        twistAxis = frameA.xAxis;
        const VecFloat sinTwist = R.yAxis.Z() - R.zAxis.Y();
        if (sinTwist != zero)
        {
            const VecFloat bound = ((one + R.xAxis.X()) * sl.GetTwistLimit() - (R.yAxis.Y() + R.zAxis.Z())) / sinTwist;
            if (zero > sinTwist)
            {
                upper.SetX(bound);
            }
            else
            {
                lower.SetX(bound);
            }
        }
        break;
    }

    default:
        break;
    }

    // The relative angular motion of this step along the angular rows, and the angle bounds
    // shifted by it.
    const Vector3 rotation = ((B.GetAngularDisplacement() - A.GetAngularDisplacement()) + B.GetTorqueDisplacement())
                           - A.GetTorqueDisplacement();
    const Vector3 angularMotion(Dot(twistAxis, rotation), Dot(swingAxisY, rotation), Dot(swingAxisZ, rotation));
    const Vector3 lowerAngle = lower + angularMotion;
    const Vector3 upperAngle = angularMotion + upper;

    // Every word of the jacobian is written: clear its three cache lines instead of loading them.
    __dcbz128(0, this);
    __dcbz128(128, this);
    __dcbz128(256, this);
    __dcbt(0, &A);
    __dcbt(0, &B);

    // The body slots read directly (the solver's packed view of a RigidBody, as the batch compilers
    // read it): the centre of mass with the reaction forces id, and the world inverse inertia rows
    // m_Ifull (with the inverse mass) and m_Isplt (with the state).
    const __vector4 *const bodyA = reinterpret_cast<const __vector4 *>(&A);
    const __vector4 *const bodyB = reinterpret_cast<const __vector4 *>(&B);

    const __vector4 zeroVector = __vspltisb(0);
    const __vector4 activeBody = __vspltisw(ACTIVE_BODY);
    const __vector4 selectXYZ = RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0);
    const __vector4 swizzleZXY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0X0Y0W0);
    const __vector4 swizzleYZX = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Z0X0W0);
    const __vector4 inertiaRow2 = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0Z1X1W0);
    const __vector4 inertiaRow1 = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Y1Z1W0);
    const __vector4 transposeX = RWP_VECTOR_CONSTANT(rwp_Permute_X0Y0X1Y1);
    const __vector4 transposeY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0W0Y1X1);
    const __vector4 transposeZ = RWP_VECTOR_CONSTANT(rwp_Swizzle_X0Y0Z1X1);
    const __vector4 withX = RWP_VECTOR_CONSTANT(rwp_Combine_X0Y0Z0X1);
    const __vector4 withY = RWP_VECTOR_CONSTANT(rwp_Combine_X0Y0Z0Y1);
    const __vector4 withZ = RWP_VECTOR_CONSTANT(rwp_Combine_X0Y0Z0Z1);

    // The lever arms keep the reaction forces ids of the bodies (the fourth words of m_com).
    RWP_SLOT(m_ra) = __vsel(bodyA[kBodyCom], ra.mV, selectXYZ);
    RWP_SLOT(m_Pos_Imp) = zeroVector;
    RWP_SLOT(m_Ang_Imp) = zeroVector;
    RWP_SLOT(m_rb) = __vsel(bodyB[kBodyCom], rb.mV, selectXYZ);
    RWP_SLOT(m_L_ri) = L.xAxis.mV;
    m_joint = jtx.OffsetFromAddress();

    // The world inverse inertia and inverse mass of each body, zero unless it is active.
    const __vector4 bodyAIsActive = __vcmpequw(__vand(__vspltw(bodyA[kBodyIsplt], 3), activeBody), activeBody);
    const __vector4 inertiaA0 = __vsel(zeroVector, bodyA[kBodyIfull], bodyAIsActive);
    const __vector4 splitA = __vsel(zeroVector, bodyA[kBodyIsplt], bodyAIsActive);
    const __vector4 inertiaA1 = __vperm(inertiaA0, splitA, inertiaRow1);
    const __vector4 inertiaA2 = __vperm(inertiaA0, splitA, inertiaRow2);
    const __vector4 bodyBIsActive = __vcmpequw(__vand(activeBody, __vspltw(bodyB[kBodyIsplt], 3)), activeBody);
    const __vector4 inertiaB0 = __vsel(zeroVector, bodyB[kBodyIfull], bodyBIsActive);
    const __vector4 splitB = __vsel(zeroVector, bodyB[kBodyIsplt], bodyBIsActive);
    const __vector4 inertiaB1 = __vperm(inertiaB0, splitB, inertiaRow1);
    const __vector4 inertiaB2 = __vperm(inertiaB0, splitB, inertiaRow2);

    const __vector4 Lri = L.xAxis.mV;
    const __vector4 Lup = L.yAxis.mV;
    const __vector4 Lat = L.zAxis.mV;
    const __vector4 Tri = twistAxis.mV;
    const __vector4 Tup = swingAxisY.mV;
    const __vector4 Tat = swingAxisZ.mV;

    // The inverse masses go to the fourth words of the up and at rows (m_ima, m_imb).
    RWP_SLOT(m_L_up) = __vsel(inertiaA0, Lup, selectXYZ);
    RWP_SLOT(m_L_at) = __vsel(inertiaB0, Lat, selectXYZ);

    // Each lever arm cross each linear row, and the inverse inertias applied to them and to the
    // angular rows: IRAL = IA (ra x L), IAT = IA T, IRBL = IB (rb x L), and IBT = IB T in the
    // fourth words (m_IBT_X_ri, _Y_ri, _Z_ri, and so on).
    const __vector4 raZXY = __vperm(ra.mV, ra.mV, swizzleZXY);
    const __vector4 raYZX = __vperm(ra.mV, ra.mV, swizzleYZX);
    const __vector4 rbZXY = __vperm(rb.mV, rb.mV, swizzleZXY);
    const __vector4 rbYZX = __vperm(rb.mV, rb.mV, swizzleYZX);
    const __vector4 LriYZX = __vperm(Lri, Lri, swizzleYZX);
    const __vector4 LriZXY = __vperm(Lri, Lri, swizzleZXY);
    const __vector4 LupYZX = __vperm(Lup, Lup, swizzleYZX);
    const __vector4 LupZXY = __vperm(Lup, Lup, swizzleZXY);
    const __vector4 LatYZX = __vperm(Lat, Lat, swizzleYZX);
    const __vector4 LatZXY = __vperm(Lat, Lat, swizzleZXY);

    const __vector4 raCrossRi = __vnmsubfp(raZXY, LriYZX, __vmaddfp(raYZX, LriZXY, zeroVector));
    const __vector4 raCrossUp = __vnmsubfp(raZXY, LupYZX, __vmaddfp(raYZX, LupZXY, zeroVector));
    const __vector4 raCrossAt = __vnmsubfp(raZXY, LatYZX, __vmaddfp(raYZX, LatZXY, zeroVector));
    const __vector4 rbCrossRi = __vnmsubfp(LriYZX, rbZXY, __vmaddfp(LriZXY, rbYZX, zeroVector));
    const __vector4 rbCrossUp = __vnmsubfp(LupYZX, rbZXY, __vmaddfp(LupZXY, rbYZX, zeroVector));
    const __vector4 rbCrossAt = __vnmsubfp(LatYZX, rbZXY, __vmaddfp(LatZXY, rbYZX, zeroVector));

    const __vector4 irALRi = __vmaddfp(inertiaA2, __vspltw(raCrossRi, 2), __vmaddfp(inertiaA1, __vspltw(raCrossRi, 1), __vmaddfp(inertiaA0, __vspltw(raCrossRi, 0), zeroVector)));
    const __vector4 irALUp = __vmaddfp(inertiaA2, __vspltw(raCrossUp, 2), __vmaddfp(inertiaA1, __vspltw(raCrossUp, 1), __vmaddfp(inertiaA0, __vspltw(raCrossUp, 0), zeroVector)));
    const __vector4 irALAt = __vmaddfp(inertiaA2, __vspltw(raCrossAt, 2), __vmaddfp(inertiaA1, __vspltw(raCrossAt, 1), __vmaddfp(inertiaA0, __vspltw(raCrossAt, 0), zeroVector)));
    const __vector4 irBLRi = __vmaddfp(inertiaB2, __vspltw(rbCrossRi, 2), __vmaddfp(inertiaB1, __vspltw(rbCrossRi, 1), __vmaddfp(inertiaB0, __vspltw(rbCrossRi, 0), zeroVector)));
    const __vector4 irBLUp = __vmaddfp(inertiaB2, __vspltw(rbCrossUp, 2), __vmaddfp(inertiaB1, __vspltw(rbCrossUp, 1), __vmaddfp(inertiaB0, __vspltw(rbCrossUp, 0), zeroVector)));
    const __vector4 irBLAt = __vmaddfp(inertiaB2, __vspltw(rbCrossAt, 2), __vmaddfp(inertiaB1, __vspltw(rbCrossAt, 1), __vmaddfp(inertiaB0, __vspltw(rbCrossAt, 0), zeroVector)));
    const __vector4 iATRi = __vmaddfp(inertiaA2, __vspltw(Tri, 2), __vmaddfp(inertiaA1, __vspltw(Tri, 1), __vmaddfp(inertiaA0, __vspltw(Tri, 0), zeroVector)));
    const __vector4 iATUp = __vmaddfp(inertiaA2, __vspltw(Tup, 2), __vmaddfp(inertiaA1, __vspltw(Tup, 1), __vmaddfp(inertiaA0, __vspltw(Tup, 0), zeroVector)));
    const __vector4 iATAt = __vmaddfp(inertiaA2, __vspltw(Tat, 2), __vmaddfp(inertiaA1, __vspltw(Tat, 1), __vmaddfp(inertiaA0, __vspltw(Tat, 0), zeroVector)));
    const __vector4 iBTRi = __vmaddfp(inertiaB2, __vspltw(Tri, 2), __vmaddfp(inertiaB1, __vspltw(Tri, 1), __vmaddfp(inertiaB0, __vspltw(Tri, 0), zeroVector)));
    const __vector4 iBTUp = __vmaddfp(inertiaB2, __vspltw(Tup, 2), __vmaddfp(inertiaB1, __vspltw(Tup, 1), __vmaddfp(inertiaB0, __vspltw(Tup, 0), zeroVector)));
    const __vector4 iBTAt = __vmaddfp(inertiaB2, __vspltw(Tat, 2), __vmaddfp(inertiaB1, __vspltw(Tat, 1), __vmaddfp(inertiaB0, __vspltw(Tat, 0), zeroVector)));

    RWP_SLOT(m_IRAL_ri) = __vperm(irALRi, iBTRi, withX);
    RWP_SLOT(m_IAT_ri) = __vperm(iATRi, iBTRi, withY);
    RWP_SLOT(m_IRBL_ri) = __vperm(irBLRi, iBTRi, withZ);
    RWP_SLOT(m_IRAL_up) = __vperm(irALUp, iBTUp, withX);
    RWP_SLOT(m_IAT_up) = __vperm(iATUp, iBTUp, withY);
    RWP_SLOT(m_IRBL_up) = __vperm(irBLUp, iBTUp, withZ);
    RWP_SLOT(m_IRAL_at) = __vperm(irALAt, iBTAt, withX);
    RWP_SLOT(m_IAT_at) = __vperm(iATAt, iBTAt, withY);
    RWP_SLOT(m_IRBL_at) = __vperm(irBLAt, iBTAt, withZ);
    m_nb = jtx.GetSpy();

    // The inverse effective masses of the linear rows (estimates) and of the angular rows
    // (estimates, halved): each row's inverse inertia terms summed across the lanes (a
    // transpose) plus the inverse masses.
    const __vector4 linearRi = __vmaddfp(rbCrossRi, irBLRi, __vmaddfp(raCrossRi, irALRi, zeroVector));
    const __vector4 linearUp = __vmaddfp(rbCrossUp, irBLUp, __vmaddfp(raCrossUp, irALUp, zeroVector));
    const __vector4 linearAt = __vmaddfp(rbCrossAt, irBLAt, __vmaddfp(raCrossAt, irALAt, zeroVector));
    const __vector4 linearHigh = __vmrghw(linearRi, linearUp);
    const __vector4 linearDiagonal = __vrefp(__vaddfp(__vaddfp(__vperm(__vmrglw(linearRi, linearUp), linearAt, transposeZ),
                                                                __vperm(linearHigh, linearAt, transposeY)),
                                                       __vaddfp(__vperm(linearHigh, linearAt, transposeX),
                                                                __vaddfp(__vspltw(inertiaA0, 3), __vspltw(inertiaB0, 3)))));
    const __vector4 angularRi = __vmaddfp(Tri, __vaddfp(iBTRi, iATRi), zeroVector);
    const __vector4 angularUp = __vmaddfp(Tup, __vaddfp(iBTUp, iATUp), zeroVector);
    const __vector4 angularAt = __vmaddfp(Tat, __vaddfp(iBTAt, iATAt), zeroVector);
    const __vector4 angularHigh = __vmrghw(angularRi, angularUp);
    const __vector4 angularDiagonal = __vmaddfp(__vrefp(__vaddfp(__vperm(__vmrglw(angularRi, angularUp), angularAt, transposeZ),
                                                                 __vaddfp(__vperm(angularHigh, angularAt, transposeX),
                                                                          __vperm(angularHigh, angularAt, transposeY)))),
                                                rwp_One_Half, zeroVector);

    // The angle bounds of this step: the relative motion less and plus the angular displacement
    // limits, held within the joint's angle bounds; scaled by the inverse effective masses. They
    // go to the fourth words (m_Ang_X_Max ... m_Ang_Z_Min).
    const Vector3 angularLimit = sl.GetAngularDisplacementLimit();
    const __vector4 angleMax = __vmaddfp(angularDiagonal, __vmaxfp(lowerAngle.mV, __vminfp(__vsubfp(angularMotion.mV, angularLimit.mV), upperAngle.mV)), zeroVector);
    const __vector4 angleMin = __vmaddfp(angularDiagonal, __vminfp(upperAngle.mV, __vmaxfp(lowerAngle.mV, __vaddfp(angularMotion.mV, angularLimit.mV))), zeroVector);

    // The transposed rows scaled by the inverse effective masses.
    const __vector4 transposeHighL = __vmrghw(Lri, Lup);
    const __vector4 transposeHighT = __vmrghw(Tri, Tup);
    RWP_SLOT(m_LT_ri) = __vmaddfp(__vperm(transposeHighL, Lat, transposeX), linearDiagonal, zeroVector);
    RWP_SLOT(m_TT_ri) = __vmaddfp(__vperm(transposeHighT, Tat, transposeX), angularDiagonal, zeroVector);
    RWP_SLOT(m_LT_up) = __vperm(__vmaddfp(linearDiagonal, __vperm(transposeHighL, Lat, transposeY), zeroVector), angleMax, withX);
    RWP_SLOT(m_LT_at) = __vperm(__vmaddfp(linearDiagonal, __vperm(__vmrglw(Lri, Lup), Lat, transposeZ), zeroVector), angleMin, withX);
    RWP_SLOT(m_TT_up) = __vperm(__vmaddfp(angularDiagonal, __vperm(transposeHighT, Tat, transposeY), zeroVector), angleMax, withY);
    RWP_SLOT(m_TT_at) = __vperm(__vmaddfp(angularDiagonal, __vperm(__vmrglw(Tri, Tup), Tat, transposeZ), zeroVector), angleMin, withY);

    // The separation bounds of this step along the linear rows: the predicted separation of the
    // frame origins (positions and displacements of the two points) less and plus the position
    // limits, and the relative motion less and plus the displacement limits held within them.
    const Vector3 motionB = B.GetLocalDisplacement(rb) + B.GetLocalForceDisplacement(rb);
    const Vector3 motionA = A.GetLocalDisplacement(ra) + A.GetLocalForceDisplacement(ra);
    const Vector3 separation = ((B.GetPosition() + rb) + motionB) - ((A.GetPosition() + ra) + motionA);
    const Vector3 linearSeparation(Dot(separation, L.xAxis), Dot(separation, L.yAxis), Dot(separation, L.zAxis));
    const Vector3 motion = motionB - motionA;
    const Vector3 linearMotion(Dot(motion, L.xAxis), Dot(motion, L.yAxis), Dot(motion, L.zAxis));
    const Vector3 positionLimit = sl.GetPositionLimit();
    const Vector3 displacementLimit = sl.GetDisplacementLimit();
    const __vector4 lowerSeparation = (linearSeparation - positionLimit).mV;
    const __vector4 upperSeparation = (linearSeparation + positionLimit).mV;
    RWP_SLOT(m_Pos_Max) = __vperm(__vmaddfp(linearDiagonal, __vmaxfp(lowerSeparation, __vminfp((linearMotion - displacementLimit).mV, upperSeparation)), zeroVector),
                                  angleMax, withZ);
    RWP_SLOT(m_Pos_Min) = __vperm(__vmaddfp(linearDiagonal, __vminfp(upperSeparation, __vmaxfp(lowerSeparation, (linearMotion + displacementLimit).mV)), zeroVector),
                                  angleMin, withZ);
}

} // namespace physics
} // namespace rw
