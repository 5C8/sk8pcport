// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DriveJacobian::Build, the Xbox 360 solver's setup of one drive: the constraint rows, inverse
/// inertia products, effective masses, offsets and limits of a drive between two rigid bodies.
///
/// RenderWare Physics 5.01 (no reference source covers the Xbox 360 solver). Written with the
/// rwmath vpu types; the 16-byte slots of the jacobian (an fpu Vector3 member and the word after
/// it) are built as Vector3Plus values (the word is the plus element).

#include "private_drivejacobian.hpp"
#include "rw/math/vpu/detail/mask3_operation_inline.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "rw/math/vpu/detail/vector3plus_type_inline.h"
#include "rw/physics/contactmethods.h"
#include "rw/physics/drivedynamics.h"
#include "rw/physics/driveframes.h"
#include "rw/physics/drivemethods.h"
#include "rw/physics/rigidbodymethods.h"
#include "source/physics/core/types/private_quaternion.hpp"

namespace rw {
namespace physics {

/**
  \brief The reciprocal square root of each element of v (two Newton-Raphson steps).
*/
// 0x83431D28
rw::math::vpu::Vector3 InvSqrt(const rw::math::vpu::Vector3 &v)
{
    rw::math::vpu::VectorIntrinsic result;
    RW_MATH_VPU_ReciprocalSquareRoot(result, v.mV);
    return rw::math::vpu::Vector3(result);
}

/**
  \brief Builds the solver data of a drive for one time step.

  The linear rows are the axes of the parent frame (m_L_*), the angular rows the derivatives of the
  relative quaternion of the two frames, normalised (the parent frame axes when the relative
  rotation is a half turn about one of them). Each row pair gets the inverse inertia products of
  the active bodies, the diagonal effective masses, the offset to correct (the frame separation and
  angular error scaled by the drive's spring or damping terms, plus the relative motion of this
  step) and the impulse limits (the drive strengths).

  \param drv     The drive.
  \param t_step  The time step.
*/
// 0x83434F38
void DriveJacobian::Build(const Drive &drv, const float t_step)
{
    using namespace rw::math::vpu;

    // Every word of the jacobian is written: clear its three cache lines instead of loading them.
    __dcbz128(0, this);
    __dcbz128(128, this);
    __dcbz128(256, this);

    const DriveFrames &sk = *drv.GetFrames();
    DriveDynamics &dd = *drv.GetDynamics();
    const RigidBody &A = *drv.GetChild();
    const RigidBody &B = *drv.GetParent();
    const DriveDynamics::Params &linear = dd.LinearParams();
    const DriveDynamics::Params &angular = dd.AngularParams();

    const VecFloat zero = GetVecFloat_Zero();
    const VecFloat half = GetVecFloat_Half();
    const VecFloat one = GetVecFloat_One();
    const VecFloat dt(t_step);

    // The frames in world space, and the jacobian of their relative orientation.
    const rw::math::vpu::Quaternion qatp = A.GetQuaternion() * sk.GetChildOrientation();
    const rw::math::vpu::Quaternion qbtp = B.GetQuaternion() * sk.GetParentOrientation();
    Jacobian_RQD jrd;
    jrd.Create(qatp, qbtp);

    // The lever arms of the frame origins.
    const Vector3 ra = Mult(sk.GetChildPosition(), A.GetOrientation());
    const Vector3 rb = Mult(sk.GetParentPosition(), B.GetOrientation());

    // The linear rows: the axes of the parent frame.
    const Matrix33 L = Matrix33FromQuaternion(qbtp);

    // The angular rows: the relative quaternion derivatives scaled by 1 / sqrt(1 - e^2) for the
    // vector part e of the relative quaternion; at a half turn (some e^2 = 1) the frame axes.
    const Vector3 norm(jrd.I_error(), jrd.J_error(), jrd.K_error());
    const Vector3 normSquared = norm * norm;
    const MaskScalar halfTurn = CompAnyTrue(CompEqual(normSquared, Vector3(one)));
    const Vector3 scale = InvSqrt(Select(halfTurn, Vector3(one), one - normSquared));
    const Vector3 twister = Select(halfTurn, L.xAxis, jrd.I_axis()) * scale.X();
    const Vector3 swinger = Select(halfTurn, L.yAxis, jrd.J_axis()) * scale.Y();
    const Vector3 neutral = Select(halfTurn, L.zAxis, jrd.K_axis()) * scale.Z();

    // The linear coefficients: a soft drive scales the separation by the spring and the motion by
    // the damping (each at most 1); otherwise the separation is damped and the motion kept.
    VecFloat pos_coef;
    VecFloat vel_coef;
    if (linear.GetDriveType() == SOFT_DRIVE)
    {
        const VecFloat spring = VecFloat(linear.GetSpring()) * dt * dt;
        const VecFloat damping = VecFloat(linear.GetDamping()) * dt;
        pos_coef = Select(CompGreaterThan(spring, one), one, spring);
        vel_coef = Select(CompGreaterThan(damping, one), one, damping);
    }
    else
    {
        pos_coef = one / MultAdd(VecFloat(linear.GetDamping()), dt, one);
        vel_coef = one;
    }

    // The separation of the frame origins; a hard drive corrects at most its maximum displacement.
    Vector3 separation = (rb + B.GetPosition()) - (ra + A.GetPosition());
    if (linear.GetDriveType() == HARD_DRIVE)
    {
        const VecFloat maxDisplacement(linear.GetMaxDisplacement());
        const VecFloat lengthSquared = Dot(separation, separation);
        separation = separation * Select(CompGreaterThan(lengthSquared, maxDisplacement * maxDisplacement),
                                         maxDisplacement * rw::math::vpu::InvSqrt(lengthSquared), one);
    }

    // The angular coefficients, as the linear ones.
    VecFloat ang_coef;
    VecFloat omg_coef;
    if (angular.GetDriveType() == SOFT_DRIVE)
    {
        const VecFloat spring = VecFloat(angular.GetSpring()) * dt * dt;
        const VecFloat damping = VecFloat(angular.GetDamping()) * dt;
        ang_coef = Select(CompGreaterThan(spring, one), one, spring);
        omg_coef = Select(CompGreaterThan(damping, one), one, damping);
    }
    else
    {
        ang_coef = one / MultAdd(VecFloat(angular.GetDamping()), dt, one);
        omg_coef = one;
    }

    // The angular error (twice the scaled vector part); a hard drive limits it as above.
    Vector3 angularError = norm * scale * (one + one);
    if (angular.GetDriveType() == HARD_DRIVE)
    {
        const VecFloat maxDisplacement(angular.GetMaxDisplacement());
        const VecFloat lengthSquared = Dot(angularError, angularError);
        angularError = angularError * Select(CompGreaterThan(lengthSquared, maxDisplacement * maxDisplacement),
                                             maxDisplacement * rw::math::vpu::InvSqrt(lengthSquared), one);
    }

    RWP_SLOT(m_ra) = ra.mV;
    m_ia = A.GetReactionForcesId();
    RWP_SLOT(m_rb) = rb.mV;
    m_ib = B.GetReactionForcesId();
    RWP_SLOT(m_L_ri) = L.xAxis.mV;
    m_drive = drv.OffsetFromAddress();

    // The inverse inertia products: IRAL = IA (ra x L), IAT = IA T, IRBL = IB (rb x L), and
    // IBT = IB T in the plus (fourth) words of the three slots of each row; the inverse masses in
    // the plus words of _L_up (m_ima) and _L_at (m_imb); the diagonal effective masses of the
    // linear (Diag_L) and angular (Diag_T) rows. A body that is not active contributes nothing.
    Vector3Plus _L_up(L.yAxis.mV);
    Vector3Plus _L_at(L.zAxis.mV);
    Vector3Plus IRAL_ri, IRAL_up, IRAL_at;
    Vector3Plus IAT_ri, IAT_up, IAT_at;
    Vector3Plus _IRBL_ri(zero.mV), _IRBL_up(zero.mV), _IRBL_at(zero.mV);
    Vector3 Diag_L(zero);
    Vector3 Diag_T(zero);

    if ((A.GetState() & ACTIVE_BODY) != 0)
    {
        const VecFloat inverseMass(A.GetInverseMass());
        _L_up.SetPlus(A.GetInverseMass());

        const Matrix33 IA = A.GetWorldSpaceInverseInertia();
        const Vector3 raCrossRi = Cross(ra, L.xAxis);
        const Vector3 raCrossUp = Cross(ra, L.yAxis);
        const Vector3 raCrossAt = Cross(ra, L.zAxis);
        IRAL_ri = Mult(raCrossRi, IA).mV;
        IRAL_up = Mult(raCrossUp, IA).mV;
        IRAL_at = Mult(raCrossAt, IA).mV;
        IAT_ri = Mult(twister, IA).mV;
        IAT_up = Mult(swinger, IA).mV;
        IAT_at = Mult(neutral, IA).mV;
        Diag_L = Vector3(Dot(IRAL_ri.GetVector3(), raCrossRi), Dot(IRAL_up.GetVector3(), raCrossUp), Dot(IRAL_at.GetVector3(), raCrossAt)) + inverseMass;
        Diag_T = Vector3(Dot(IAT_ri.GetVector3(), twister), Dot(IAT_up.GetVector3(), swinger), Dot(IAT_at.GetVector3(), neutral));
    }
    else
    {
        IRAL_ri = IRAL_up = IRAL_at = zero.mV;
        IAT_ri = IAT_up = IAT_at = zero.mV;
        _L_up.SetPlus(zero);
    }

    if ((B.GetState() & ACTIVE_BODY) != 0)
    {
        const VecFloat inverseMass(B.GetInverseMass());
        _L_at.SetPlus(B.GetInverseMass());

        const Matrix33 IB = B.GetWorldSpaceInverseInertia();
        const Vector3 rbCrossRi = Cross(rb, L.xAxis);
        const Vector3 rbCrossUp = Cross(rb, L.yAxis);
        const Vector3 rbCrossAt = Cross(rb, L.zAxis);
        const Vector3 IBT_ri = Mult(twister, IB);
        const Vector3 IBT_up = Mult(swinger, IB);
        const Vector3 IBT_at = Mult(neutral, IB);
        _IRBL_ri = Mult(rbCrossRi, IB).mV;
        _IRBL_up = Mult(rbCrossUp, IB).mV;
        _IRBL_at = Mult(rbCrossAt, IB).mV;
        Diag_L += Vector3(Dot(_IRBL_ri.GetVector3(), rbCrossRi), Dot(_IRBL_up.GetVector3(), rbCrossUp), Dot(_IRBL_at.GetVector3(), rbCrossAt)) + inverseMass;
        Diag_T += Vector3(Dot(IBT_ri, twister), Dot(IBT_up, swinger), Dot(IBT_at, neutral));

        // m_IBT_ri_X, _Y, _Z in the ri slots, and so on.
        IRAL_ri.SetPlus(IBT_ri.X());
        IAT_ri.SetPlus(IBT_ri.Y());
        _IRBL_ri.SetPlus(IBT_ri.Z());
        IRAL_up.SetPlus(IBT_up.X());
        IAT_up.SetPlus(IBT_up.Y());
        _IRBL_up.SetPlus(IBT_up.Z());
        IRAL_at.SetPlus(IBT_at.X());
        IAT_at.SetPlus(IBT_at.Y());
        _IRBL_at.SetPlus(IBT_at.Z());
    }
    else
    {
        IRAL_ri.SetPlus(zero);
        IAT_ri.SetPlus(zero);
        _IRBL_ri.SetPlus(zero);
        IRAL_up.SetPlus(zero);
        IAT_up.SetPlus(zero);
        _IRBL_up.SetPlus(zero);
        IRAL_at.SetPlus(zero);
        IAT_at.SetPlus(zero);
        _IRBL_at.SetPlus(zero);
        _L_at.SetPlus(zero);
    }

    RWP_SLOT(m_L_up) = _L_up.mV;
    RWP_SLOT(m_L_at) = _L_at.mV;
    RWP_SLOT(m_IRAL_ri) = IRAL_ri.mV;
    RWP_SLOT(m_IAT_ri) = IAT_ri.mV;
    RWP_SLOT(m_IRBL_ri) = _IRBL_ri.mV;
    RWP_SLOT(m_IRAL_up) = IRAL_up.mV;
    RWP_SLOT(m_IAT_up) = IAT_up.mV;
    RWP_SLOT(m_IRBL_up) = _IRBL_up.mV;
    RWP_SLOT(m_IRAL_at) = IRAL_at.mV;
    RWP_SLOT(m_IAT_at) = IAT_at.mV;
    RWP_SLOT(m_IRBL_at) = _IRBL_at.mV;

    // The inverse effective masses, times one half.
    const VecFloat f_jl = half * one;
    Diag_L = Vector3(f_jl) / Diag_L;
    Diag_T = Vector3(f_jl) / Diag_T;

    // The motion of the parent frame origin relative to the child's in this step (displacements
    // and accumulated force displacements of the two points), and the relative angular motion.
    const Vector3 motion = (B.GetLocalDisplacement(rb) + B.GetLocalForceDisplacement(rb))
                         - (A.GetLocalDisplacement(ra) + A.GetLocalForceDisplacement(ra));
    const Vector3 rotation = (B.GetTorqueDisplacement() + (B.GetAngularDisplacement() - A.GetAngularDisplacement()))
                           - A.GetTorqueDisplacement();
    const Vector3 linearOffset = MultAdd(separation, Vector3(pos_coef), motion * vel_coef);
    const Vector3 angularOffset = MultAdd(angularError, Vector3(ang_coef),
                                          Vector3(Dot(twister, rotation), Dot(swinger, rotation), Dot(neutral, rotation)) * omg_coef);

    // The offsets to correct, along the rows, with the impulse limits (the strengths times the
    // inverse effective masses) in the plus words: m_Pos_Lim_X, _Y, _Z of the LT_up, TT_up and
    // Pos_Off slots, m_Ang_Lim_X, _Y, _Z of the LT_at, TT_at and Ang_Off slots.
    const VecFloat linearStrength(linear.GetMaxStrength());
    const VecFloat angularStrength(angular.GetMaxStrength());
    Vector3Plus posOff((Diag_L * Vector3(Dot(linearOffset, L.xAxis), Dot(linearOffset, L.yAxis), Dot(linearOffset, L.zAxis))).mV);
    posOff.SetPlus(VecFloat(Diag_L.Z()) * linearStrength);
    RWP_SLOT(m_Pos_Off) = posOff.mV;
    Vector3Plus angOff((Diag_T * angularOffset).mV);
    angOff.SetPlus(VecFloat(Diag_T.Z()) * angularStrength);
    RWP_SLOT(m_Ang_Off) = angOff.mV;

    // The transposed rows scaled by the inverse effective masses.
    RWP_SLOT(m_LT_ri) = (Diag_L * Vector3(L.xAxis.X(), L.yAxis.X(), L.zAxis.X())).mV;
    m_nb = drv.GetSpy();
    Vector3Plus LT_up((Diag_L * Vector3(L.xAxis.Y(), L.yAxis.Y(), L.zAxis.Y())).mV);
    LT_up.SetPlus(linearStrength * Diag_L.X());
    RWP_SLOT(m_LT_up) = LT_up.mV;
    Vector3Plus LT_at((Diag_L * Vector3(L.xAxis.Z(), L.yAxis.Z(), L.zAxis.Z())).mV);
    LT_at.SetPlus(angularStrength * Diag_T.X());
    RWP_SLOT(m_LT_at) = LT_at.mV;
    RWP_SLOT(m_TT_ri) = (Diag_T * Vector3(twister.X(), swinger.X(), neutral.X())).mV;
    Vector3Plus TT_up((Diag_T * Vector3(twister.Y(), swinger.Y(), neutral.Y())).mV);
    TT_up.SetPlus(linearStrength * Diag_L.Y());
    RWP_SLOT(m_TT_up) = TT_up.mV;
    Vector3Plus TT_at((Diag_T * Vector3(twister.Z(), swinger.Z(), neutral.Z())).mV);
    TT_at.SetPlus(angularStrength * Diag_T.Y());
    RWP_SLOT(m_TT_at) = TT_at.mV;

    // No impulse yet; the plus words keep the velocity coefficients (m_lindyn, m_angdyn).
    Vector3Plus posImp(zero.mV);
    posImp.SetPlus(vel_coef);
    RWP_SLOT(m_Pos_Imp) = posImp.mV;
    Vector3Plus angImp(zero.mV);
    angImp.SetPlus(omg_coef);
    RWP_SLOT(m_Ang_Imp) = angImp.mV;
}

} // namespace physics
} // namespace rw
