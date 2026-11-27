// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Isis pipeline of the Xbox 360 solver: the iterative pass over the drive jacobians, which
/// accumulates each drive's linear and angular impulse, clamps them to the drive's limits and
/// applies their change to the reaction forces of both bodies.
///
/// RenderWare Physics 5.01 (no reference source covers the Xbox 360 solver). Written with VMX
/// intrinsics over the jacobian's vector slots, as the binary computes it.

#include "rw/physics/driveframes.h"      // rwp_Swizzle_Z0X0Y0W0, rwp_Swizzle_Y0Z0X0W0
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/simulation.h"
#include "rw/physics/xenonconstants.h"   // rwp_Transpo_Z0W0W1W1
#include "private_drivejacobian.hpp"
#include "private_reactionforces.hpp"

namespace rw {
namespace physics {

/**
  \brief Runs m_MaxIteration passes of the drive solver over the m_DR_Count drive jacobians.

  For each drive: the relative linear displacement of the attachment points (B - A, linear plus
  angular x lever arm) and the relative angular displacement are taken into the drive frames (LT
  and TT rows) and added to the accumulated impulses; the impulses are scaled by the drive dynamics
  (the w words of the impulse slots), offset, and clamped to plus or minus the limits (the w words
  of the frame rows). The change of each impulse is applied to both bodies' reaction forces: the
  linear change through the L rows and the inverse masses and the IRAL/IRBL rows, the angular
  change through the IAT rows and the IBT columns.
*/
// 0x834325A8
void Simulation::Isis_Pipeline()
{
    unsigned int iterationsLeft = m_MaxIteration;
    if (iterationsLeft != 0)
    {
        const unsigned int driveCount = m_DR_Count;
        DriveJacobian *const driveStack = static_cast<DriveJacobian *>(m_DJ_Stack);

        const __vector4 selectXYZ = RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0);
        const __vector4 swizzleZXY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0X0Y0W0);
        const __vector4 swizzleYZX = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Z0X0W0);
        const __vector4 transposeW = RWP_VECTOR_CONSTANT(rwp_Transpo_Z0W0W1W1);

        do
        {
            DriveJacobian *jacobian = driveStack;
            --iterationsLeft;

            __dcbt(0, jacobian);
            __dcbt(128, jacobian);
            __dcbt(256, jacobian);

            unsigned int drivesLeft = driveCount;
            if (drivesLeft != 0)
            {
                const __vector4 zero = __vspltisw(0);
                do
                {
                    ReactionForces *const forcesA = reinterpret_cast<ReactionForces *>(jacobian->m_ia);
                    --drivesLeft;
                    ReactionForces *const forcesB = reinterpret_cast<ReactionForces *>(jacobian->m_ib);
                    __dcbt(0, forcesA);
                    __dcbt(0, forcesB);

                    const __vector4 linearA = forcesA->m_plin;
                    const __vector4 linearB = forcesB->m_plin;
                    const __vector4 angularA = forcesA->m_pang;
                    const __vector4 angularB = forcesB->m_pang;
                    const __vector4 radiusA = RWP_SLOT(jacobian->m_ra);
                    const __vector4 radiusB = RWP_SLOT(jacobian->m_rb);

                    // Relative displacement of the attachment points: linear + angular x radius.
                    const __vector4 pointA = __vnmsubfp(__vperm(angularA, angularA, swizzleZXY), __vperm(radiusA, radiusA, swizzleYZX),
                                                        __vmaddfp(__vperm(angularA, angularA, swizzleYZX), __vperm(radiusA, radiusA, swizzleZXY), linearA));
                    const __vector4 pointB = __vnmsubfp(__vperm(angularB, angularB, swizzleZXY), __vperm(radiusB, radiusB, swizzleYZX),
                                                        __vmaddfp(__vperm(angularB, angularB, swizzleYZX), __vperm(radiusB, radiusB, swizzleZXY), linearB));
                    const __vector4 linearMotion = __vsubfp(pointB, pointA);
                    const __vector4 angularMotion = __vsubfp(angularB, angularA);

                    // The limits are the w words of the frame rows (m_Pos_Lim_X/Y/Z, m_Ang_Lim_X/Y/Z).
                    const __vector4 oldLinearImpulse = RWP_SLOT(jacobian->m_Pos_Imp);
                    const __vector4 oldAngularImpulse = RWP_SLOT(jacobian->m_Ang_Imp);
                    const __vector4 linearLimit = __vperm(__vmrglw(RWP_SLOT(jacobian->m_LT_up), RWP_SLOT(jacobian->m_TT_up)), RWP_SLOT(jacobian->m_Pos_Off), transposeW);
                    const __vector4 angularLimit = __vperm(__vmrglw(RWP_SLOT(jacobian->m_LT_at), RWP_SLOT(jacobian->m_TT_at)), RWP_SLOT(jacobian->m_Ang_Off), transposeW);

                    // New impulses: (impulse + frame * motion) * dynamics + offset, clamped.
                    __vector4 linearImpulse = __vmaddfp(RWP_SLOT(jacobian->m_LT_at), __vspltw(linearMotion, 2),
                                                        __vmaddfp(RWP_SLOT(jacobian->m_LT_up), __vspltw(linearMotion, 1),
                                                                  __vmaddfp(RWP_SLOT(jacobian->m_LT_ri), __vspltw(linearMotion, 0), oldLinearImpulse)));
                    linearImpulse = __vmaddfp(linearImpulse, __vspltw(oldLinearImpulse, 3), RWP_SLOT(jacobian->m_Pos_Off));
                    linearImpulse = __vmaxfp(__vminfp(linearImpulse, linearLimit), __vsubfp(zero, linearLimit));
                    RWP_SLOT(jacobian->m_Pos_Imp) = __vsel(oldLinearImpulse, linearImpulse, selectXYZ);

                    __vector4 angularImpulse = __vmaddfp(RWP_SLOT(jacobian->m_TT_at), __vspltw(angularMotion, 2),
                                                         __vmaddfp(RWP_SLOT(jacobian->m_TT_up), __vspltw(angularMotion, 1),
                                                                   __vmaddfp(RWP_SLOT(jacobian->m_TT_ri), __vspltw(angularMotion, 0), oldAngularImpulse)));
                    angularImpulse = __vmaddfp(angularImpulse, __vspltw(oldAngularImpulse, 3), RWP_SLOT(jacobian->m_Ang_Off));
                    angularImpulse = __vmaxfp(__vminfp(angularImpulse, angularLimit), __vsubfp(zero, angularLimit));
                    RWP_SLOT(jacobian->m_Ang_Imp) = __vsel(oldAngularImpulse, angularImpulse, selectXYZ);

                    // Prefetch the next jacobian.
                    __dcbt(384, jacobian);
                    __dcbt(512, jacobian);
                    __dcbt(640, jacobian);

                    // The linear change: along the L rows, scaled by each body's inverse mass (the
                    // w words m_ima and m_imb).
                    const __vector4 linearDelta = __vsubfp(linearImpulse, oldLinearImpulse);
                    const __vector4 linearDeltaX = __vspltw(linearDelta, 0);
                    const __vector4 linearDeltaY = __vspltw(linearDelta, 1);
                    const __vector4 linearDeltaZ = __vspltw(linearDelta, 2);
                    const __vector4 linearChange = __vmaddfp(RWP_SLOT(jacobian->m_L_at), linearDeltaZ,
                                                             __vmaddfp(RWP_SLOT(jacobian->m_L_up), linearDeltaY,
                                                                       __vmaddfp(RWP_SLOT(jacobian->m_L_ri), linearDeltaX, zero)));
                    forcesB->m_plin = __vnmsubfp(linearChange, __vspltw(RWP_SLOT(jacobian->m_L_at), 3), linearB);
                    forcesA->m_plin = __vmaddfp(linearChange, __vspltw(RWP_SLOT(jacobian->m_L_up), 3), linearA);

                    // The angular change of each body: from the linear change through the IRAL /
                    // IRBL rows, from the angular change through the IAT rows (A) and the IBT
                    // columns (B, the w words of the IRAL, IAT and IRBL rows).
                    const __vector4 angularDelta = __vsubfp(angularImpulse, oldAngularImpulse);
                    const __vector4 angularDeltaX = __vspltw(angularDelta, 0);
                    const __vector4 angularDeltaY = __vspltw(angularDelta, 1);
                    const __vector4 angularDeltaZ = __vspltw(angularDelta, 2);
                    const __vector4 ibtRi = __vperm(__vmrglw(RWP_SLOT(jacobian->m_IRAL_ri), RWP_SLOT(jacobian->m_IAT_ri)), RWP_SLOT(jacobian->m_IRBL_ri), transposeW);
                    const __vector4 ibtUp = __vperm(__vmrglw(RWP_SLOT(jacobian->m_IRAL_up), RWP_SLOT(jacobian->m_IAT_up)), RWP_SLOT(jacobian->m_IRBL_up), transposeW);
                    const __vector4 ibtAt = __vperm(__vmrglw(RWP_SLOT(jacobian->m_IRAL_at), RWP_SLOT(jacobian->m_IAT_at)), RWP_SLOT(jacobian->m_IRBL_at), transposeW);
                    forcesB->m_pang = __vaddfp(__vnmsubfp(linearDeltaZ, RWP_SLOT(jacobian->m_IRBL_at), __vnmsubfp(linearDeltaY, RWP_SLOT(jacobian->m_IRBL_up), __vnmsubfp(linearDeltaX, RWP_SLOT(jacobian->m_IRBL_ri), angularB))),
                                               __vnmsubfp(ibtAt, angularDeltaZ, __vnmsubfp(ibtUp, angularDeltaY, __vnmsubfp(ibtRi, angularDeltaX, zero))));
                    forcesA->m_pang = __vaddfp(__vmaddfp(linearDeltaZ, RWP_SLOT(jacobian->m_IRAL_at), __vmaddfp(linearDeltaY, RWP_SLOT(jacobian->m_IRAL_up), __vmaddfp(linearDeltaX, RWP_SLOT(jacobian->m_IRAL_ri), angularA))),
                                               __vmaddfp(RWP_SLOT(jacobian->m_IAT_at), angularDeltaZ, __vmaddfp(RWP_SLOT(jacobian->m_IAT_up), angularDeltaY, __vmaddfp(RWP_SLOT(jacobian->m_IAT_ri), angularDeltaX, zero))));

                    ++jacobian;
                }
                while (drivesLeft != 0);
            }
        }
        while (iterationsLeft != 0);
    }
}

} // namespace physics
} // namespace rw
