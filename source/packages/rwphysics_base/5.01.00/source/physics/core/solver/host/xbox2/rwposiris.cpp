// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Osiris pipeline of the Xbox 360 solver: the iterative pass over the joint jacobians, which
/// accumulates each joint's linear and angular impulse, keeps the joint inside its limits and
/// applies the change of the impulses to the reaction forces of both bodies.
///
/// RenderWare Physics 5.01 (no reference source covers the Xbox 360 solver). Written with VMX
/// intrinsics over the jacobian's vector slots, as the binary computes it.

#include "rw/physics/driveframes.h"      // rwp_Swizzle_Z0X0Y0W0, rwp_Swizzle_Y0Z0X0W0
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/simulation.h"
#include "rw/physics/xenonconstants.h"   // rwp_Transpo_Z0W0W1W1
#include "private_jointjacobian.hpp"
#include "private_reactionforces.hpp"

namespace rw {
namespace physics {

/**
  \brief Runs m_MaxIteration passes of the joint solver over the m_JT_Count joint jacobians.

  For each joint: the relative linear displacement of the attachment points (B - A, linear plus
  angular x lever arm) and the relative angular displacement are taken into the joint frames (LT
  and TT rows) and added to the accumulated impulses. The new impulse is the part of impulse + max
  above zero plus the part of impulse + min below zero (the limits m_Pos_Max/m_Pos_Min and the
  angular ones in the w words of the frame rows), so it is zero while the joint is inside its
  limits. The changes go to both bodies' reaction forces as in Isis_Pipeline.
*/
// 0x83432A90
void Simulation::Osiris_Pipeline()
{
    unsigned int iterationsLeft = m_MaxIteration;
    if (iterationsLeft != 0)
    {
        const unsigned int jointCount = m_JT_Count;
        JointJacobian *const jointStack = static_cast<JointJacobian *>(m_JJ_Stack);

        const __vector4 swizzleZXY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0X0Y0W0);
        const __vector4 swizzleYZX = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Z0X0W0);
        const __vector4 transposeW = RWP_VECTOR_CONSTANT(rwp_Transpo_Z0W0W1W1);

        do
        {
            JointJacobian *jacobian = jointStack;
            --iterationsLeft;

            __dcbt(0, jacobian);
            __dcbt(128, jacobian);
            __dcbt(256, jacobian);

            unsigned int jointsLeft = jointCount;
            if (jointsLeft != 0)
            {
                const __vector4 zero = __vspltisw(0);
                do
                {
                    ReactionForces *const forcesA = reinterpret_cast<ReactionForces *>(jacobian->m_ia);
                    --jointsLeft;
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

                    const __vector4 oldLinearImpulse = RWP_SLOT(jacobian->m_Pos_Imp);
                    const __vector4 oldAngularImpulse = RWP_SLOT(jacobian->m_Ang_Imp);

                    // The angular limits are the w words of the frame rows (m_Ang_X/Y/Z_Max with
                    // m_Pos_Max, m_Ang_X/Y/Z_Min with m_Pos_Min).
                    const __vector4 angularMax = __vperm(__vmrglw(RWP_SLOT(jacobian->m_LT_up), RWP_SLOT(jacobian->m_TT_up)), RWP_SLOT(jacobian->m_Pos_Max), transposeW);
                    const __vector4 angularMin = __vperm(__vmrglw(RWP_SLOT(jacobian->m_LT_at), RWP_SLOT(jacobian->m_TT_at)), RWP_SLOT(jacobian->m_Pos_Min), transposeW);

                    const __vector4 linearSum = __vmaddfp(RWP_SLOT(jacobian->m_LT_at), __vspltw(linearMotion, 2),
                                                          __vmaddfp(RWP_SLOT(jacobian->m_LT_up), __vspltw(linearMotion, 1),
                                                                    __vmaddfp(RWP_SLOT(jacobian->m_LT_ri), __vspltw(linearMotion, 0), oldLinearImpulse)));
                    const __vector4 linearImpulse = __vaddfp(__vmaxfp(__vaddfp(RWP_SLOT(jacobian->m_Pos_Max), linearSum), zero),
                                                             __vminfp(zero, __vaddfp(linearSum, RWP_SLOT(jacobian->m_Pos_Min))));
                    RWP_SLOT(jacobian->m_Pos_Imp) = linearImpulse;

                    const __vector4 angularSum = __vmaddfp(RWP_SLOT(jacobian->m_TT_at), __vspltw(angularMotion, 2),
                                                           __vmaddfp(RWP_SLOT(jacobian->m_TT_up), __vspltw(angularMotion, 1),
                                                                     __vmaddfp(RWP_SLOT(jacobian->m_TT_ri), __vspltw(angularMotion, 0), oldAngularImpulse)));
                    const __vector4 angularImpulse = __vaddfp(__vmaxfp(zero, __vaddfp(angularMax, angularSum)),
                                                              __vminfp(zero, __vaddfp(angularSum, angularMin)));
                    RWP_SLOT(jacobian->m_Ang_Imp) = angularImpulse;

                    // Prefetch the next jacobian.
                    __dcbt(384, jacobian);
                    __dcbt(512, jacobian);
                    __dcbt(640, jacobian);

                    // The linear change: along the L rows, scaled by each body's inverse mass.
                    const __vector4 linearDelta = __vsubfp(linearImpulse, oldLinearImpulse);
                    const __vector4 linearDeltaX = __vspltw(linearDelta, 0);
                    const __vector4 linearDeltaY = __vspltw(linearDelta, 1);
                    const __vector4 linearDeltaZ = __vspltw(linearDelta, 2);
                    const __vector4 linearChange = __vmaddfp(RWP_SLOT(jacobian->m_L_at), linearDeltaZ,
                                                             __vmaddfp(RWP_SLOT(jacobian->m_L_up), linearDeltaY,
                                                                       __vmaddfp(RWP_SLOT(jacobian->m_L_ri), linearDeltaX, zero)));
                    forcesB->m_plin = __vnmsubfp(linearChange, __vspltw(RWP_SLOT(jacobian->m_L_at), 3), linearB);
                    forcesA->m_plin = __vmaddfp(linearChange, __vspltw(RWP_SLOT(jacobian->m_L_up), 3), linearA);

                    // The angular change of each body (see Isis_Pipeline).
                    const __vector4 angularDelta = __vsubfp(angularImpulse, oldAngularImpulse);
                    const __vector4 angularDeltaX = __vspltw(angularDelta, 0);
                    const __vector4 angularDeltaY = __vspltw(angularDelta, 1);
                    const __vector4 angularDeltaZ = __vspltw(angularDelta, 2);
                    forcesA->m_pang = __vaddfp(__vmaddfp(linearDeltaZ, RWP_SLOT(jacobian->m_IRAL_at), __vmaddfp(linearDeltaY, RWP_SLOT(jacobian->m_IRAL_up), __vmaddfp(linearDeltaX, RWP_SLOT(jacobian->m_IRAL_ri), angularA))),
                                               __vmaddfp(RWP_SLOT(jacobian->m_IAT_at), angularDeltaZ, __vmaddfp(RWP_SLOT(jacobian->m_IAT_up), angularDeltaY, __vmaddfp(RWP_SLOT(jacobian->m_IAT_ri), angularDeltaX, zero))));
                    const __vector4 ibtRi = __vperm(__vmrglw(RWP_SLOT(jacobian->m_IRAL_ri), RWP_SLOT(jacobian->m_IAT_ri)), RWP_SLOT(jacobian->m_IRBL_ri), transposeW);
                    const __vector4 ibtUp = __vperm(__vmrglw(RWP_SLOT(jacobian->m_IRAL_up), RWP_SLOT(jacobian->m_IAT_up)), RWP_SLOT(jacobian->m_IRBL_up), transposeW);
                    const __vector4 ibtAt = __vperm(__vmrglw(RWP_SLOT(jacobian->m_IRAL_at), RWP_SLOT(jacobian->m_IAT_at)), RWP_SLOT(jacobian->m_IRBL_at), transposeW);
                    forcesB->m_pang = __vaddfp(__vnmsubfp(linearDeltaZ, RWP_SLOT(jacobian->m_IRBL_at), __vnmsubfp(linearDeltaY, RWP_SLOT(jacobian->m_IRBL_up), __vnmsubfp(linearDeltaX, RWP_SLOT(jacobian->m_IRBL_ri), angularB))),
                                               __vnmsubfp(angularDeltaZ, ibtAt, __vnmsubfp(angularDeltaY, ibtUp, __vnmsubfp(angularDeltaX, ibtRi, zero))));

                    ++jacobian;
                }
                while (jointsLeft != 0);
            }
        }
        while (iterationsLeft != 0);
    }
}

} // namespace physics
} // namespace rw
