// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Horus pipeline of the Xbox 360 solver: the iterative pass over all constraints, each
/// iteration solving the contacts (as Anubis_Pipeline), then the joints (as Osiris_Pipeline), then
/// the drives (as Isis_Pipeline).
///
/// RenderWare Physics 5.01 (no reference source covers the Xbox 360 solver). The binary repeats
/// the three loop bodies here (no shared code); they are written as in the three pipelines.

#include "rw/physics/driveframes.h"      // rwp_Swizzle_Z0X0Y0W0, rwp_Swizzle_Y0Z0X0W0
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/simulation.h"
#include "rw/physics/xenonconstants.h"   // rwp_Swizzle_X0Y0Z0X0, rwp_Combine_*, rwp_Friction_Filters, rwp_Transpo_Z0W0W1W1
#include "private_contactjacobian.hpp"
#include "private_drivejacobian.hpp"
#include "private_jointjacobian.hpp"
#include "private_reactionforces.hpp"

namespace rw {
namespace physics {

/**
  \brief Runs m_MaxIteration passes over the contact, joint and drive jacobians (in that order in
  each pass), with the solver steps of Anubis_Pipeline, Osiris_Pipeline and Isis_Pipeline.
*/
// 0x83431D70
void Simulation::Horus_Pipeline()
{
    unsigned int iterationsLeft = m_MaxIteration;
    if (iterationsLeft != 0)
    {
        ContactJacobian *const contactStack = static_cast<ContactJacobian *>(m_CJ_Stack);
        const unsigned int contactCount = m_CT_Count;
        const unsigned int jointCount = m_JT_Count;
        JointJacobian *const jointStack = static_cast<JointJacobian *>(m_JJ_Stack);
        const unsigned int driveCount = m_DR_Count;
        DriveJacobian *const driveStack = static_cast<DriveJacobian *>(m_DJ_Stack);

        const __vector4 selectXYZ = RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0);
        const __vector4 swizzleZXY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0X0Y0W0);
        const __vector4 swizzleYZX = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Z0X0W0);
        const __vector4 swizzleXYZX = RWP_VECTOR_CONSTANT(rwp_Swizzle_X0Y0Z0X0);
        const __vector4 combineX = RWP_VECTOR_CONSTANT(rwp_Combine_X0X0X0X1);
        const __vector4 combineY = RWP_VECTOR_CONSTANT(rwp_Combine_Y0Y0Y0Y1);
        const __vector4 combineZ = RWP_VECTOR_CONSTANT(rwp_Combine_Z0Z0Z0Z1);
        const __vector4 combineBound = RWP_VECTOR_CONSTANT(rwp_Combine_X1X0X0X1);
        const __vector4 frictionFilters = RWP_VECTOR_CONSTANT(rwp_Friction_Filters);
        const __vector4 transposeW = RWP_VECTOR_CONSTANT(rwp_Transpo_Z0W0W1W1);

        do
        {
            --iterationsLeft;

            // The contacts (Anubis_Pipeline).
            ContactJacobian *jacobian = contactStack;
            __dcbt(0, jacobian);
            __dcbt(128, jacobian);
            __dcbt(256, jacobian);
            __dcbt(384, jacobian);

            unsigned int contactsLeft = contactCount;
            if (contactsLeft != 0)
            {
                const __vector4 zero = __vspltisb(0);
            do
            {
                ReactionForces *const forcesA = reinterpret_cast<ReactionForces *>(jacobian->m_ia);
                --contactsLeft;
                ReactionForces *const forcesB = reinterpret_cast<ReactionForces *>(jacobian->m_ib);

                // Prefetch the record after next.
                __dcbt(512, jacobian);
                __dcbt(640, jacobian);

                const __vector4 radiusB = RWP_SLOT(jacobian->m_rb);
                const __vector4 radiusA = RWP_SLOT(jacobian->m_ra);
                const __vector4 radiusBZXY = __vperm(radiusB, radiusB, swizzleZXY);
                const __vector4 radiusAZXY = __vperm(radiusA, radiusA, swizzleZXY);

                const __vector4 angularB = forcesB->m_pang;
                const __vector4 angularA = forcesA->m_pang;
                const __vector4 angularCorrectionA = forcesA->m_vang;
                const __vector4 angularCorrectionB = forcesB->m_vang;
                const __vector4 linearB = forcesB->m_plin;
                const __vector4 linearA = forcesA->m_plin;

                // linear + angular x radius, as angular.yzx * radius.zxy - (angular.zxy * radius.yzx - linear).
                const __vector4 partialB = __vmaddfp(__vperm(angularB, angularB, swizzleYZX), radiusBZXY, linearB);
                const __vector4 linearCorrectionA = forcesA->m_vlin;
                const __vector4 partialA = __vmaddfp(__vperm(angularA, angularA, swizzleYZX), radiusAZXY, linearA);
                const __vector4 linearCorrectionB = forcesB->m_vlin;
                const __vector4 partialCorrectionA = __vmaddfp(__vperm(angularCorrectionA, angularCorrectionA, swizzleYZX), radiusAZXY, linearCorrectionA);
                const __vector4 partialCorrectionB = __vmaddfp(__vperm(angularCorrectionB, angularCorrectionB, swizzleYZX), radiusBZXY, linearCorrectionB);
                const __vector4 radiusAYZX = __vperm(radiusA, radiusA, swizzleYZX);
                const __vector4 radiusBYZX = __vperm(radiusB, radiusB, swizzleYZX);

                const __vector4 frameUp = RWP_SLOT(jacobian->m_CT_up);
                const __vector4 frameAt = RWP_SLOT(jacobian->m_CT_at);
                const __vector4 staticFriction = __vspltw(frameUp, 3);

                // Relative displacement and relative correction of the contact points (B - A).
                const __vector4 relativeDisplacement = __vsubfp(__vnmsubfp(__vperm(angularB, angularB, swizzleZXY), radiusBYZX, partialB),
                                                                __vnmsubfp(__vperm(angularA, angularA, swizzleZXY), radiusAYZX, partialA));
                const __vector4 relativeCorrection = __vsubfp(__vnmsubfp(__vperm(angularCorrectionB, angularCorrectionB, swizzleZXY), radiusBYZX, partialCorrectionB),
                                                              __vnmsubfp(__vperm(angularCorrectionA, angularCorrectionA, swizzleZXY), radiusAYZX, partialCorrectionA));
                const __vector4 dynamicFriction = __vspltw(frameAt, 3);
                const __vector4 relative = __vaddfp(relativeDisplacement, relativeCorrection);

                // (relative.c, relative.c, relative.c, correction.c) for each component c: the w
                // lane takes the correction into the contact frame on its own.
                const __vector4 relativeX = __vperm(relative, relativeCorrection, combineX);
                const __vector4 relativeY = __vperm(relative, relativeCorrection, combineY);
                const __vector4 relativeZ = __vperm(relative, relativeCorrection, combineZ);

                // Friction bound (0, normal impulse, normal impulse, 0) and the clamping limits:
                // lanes x and w have no upper limit (FLT_MAX) and a lower limit of zero.
                const __vector4 oldImpulse = RWP_SLOT(jacobian->m_Pos_Imp);
                const __vector4 bound = __vperm(oldImpulse, zero, combineBound);
                const __vector4 staticLow = __vnmsubfp(staticFriction, bound, zero);
                const __vector4 dynamicLow = __vnmsubfp(dynamicFriction, bound, zero);
                const __vector4 dynamicHigh = __vmaddfp(dynamicFriction, bound, frictionFilters);
                const __vector4 staticHigh = __vmaddfp(staticFriction, bound, frictionFilters);

                // New impulse: old impulse + limit + contact frame * relative motion.
                __vector4 impulse = __vaddfp(oldImpulse, RWP_SLOT(jacobian->m_Pos_Lim));
                impulse = __vmaddfp(__vperm(RWP_SLOT(jacobian->m_CT_ri), RWP_SLOT(jacobian->m_CT_ri), swizzleXYZX), relativeX, impulse);
                impulse = __vmaddfp(__vperm(frameUp, frameUp, swizzleXYZX), relativeY, impulse);
                impulse = __vmaddfp(__vperm(frameAt, frameAt, swizzleXYZX), relativeZ, impulse);

                const __vector4 cRi = RWP_SLOT(jacobian->m_C_ri);
                const __vector4 iracRi = RWP_SLOT(jacobian->m_IRAC_ri);
                const __vector4 irbcRi = RWP_SLOT(jacobian->m_IRBC_ri);

                // Below the static low limit: the dynamic low limit; above the static high limit:
                // the dynamic high limit.
                impulse = __vsel(dynamicHigh, __vsel(dynamicLow, impulse, __vcmpgefp(impulse, staticLow)), __vcmpgefp(staticHigh, impulse));
                const __vector4 delta = __vsubfp(impulse, oldImpulse);
                RWP_SLOT(jacobian->m_Pos_Imp) = impulse;

                const __vector4 deltaW = __vspltw(delta, 3);
                const __vector4 deltaX = __vspltw(delta, 0);
                const __vector4 deltaY = __vspltw(delta, 1);
                const __vector4 deltaZ = __vspltw(delta, 2);

                // Apply the change: the angular terms through the inverse inertia rows (IRAC for
                // A, IRBC for B), the linear ones through the C rows scaled by the inverse masses.
                // The correction impulse (w) acts along the normal (ri) only.
                const __vector4 newAngularCorrectionA = __vmaddfp(iracRi, deltaW, angularCorrectionA);
                const __vector4 linearCorrectionImpulse = __vmaddfp(cRi, deltaW, zero);
                const __vector4 linearImpulseRi = __vmaddfp(cRi, deltaX, zero);
                __vector4 newAngularB = __vnmsubfp(irbcRi, deltaX, angularB);
                __vector4 newAngularA = __vmaddfp(iracRi, deltaX, angularA);
                const __vector4 irbcUp = RWP_SLOT(jacobian->m_IRBC_up);
                const __vector4 newAngularCorrectionB = __vnmsubfp(irbcRi, deltaW, angularCorrectionB);
                forcesA->m_vang = newAngularCorrectionA;

                const __vector4 linearImpulseRiUp = __vmaddfp(RWP_SLOT(jacobian->m_C_up), deltaY, linearImpulseRi);
                const __vector4 cAt = RWP_SLOT(jacobian->m_C_at);
                newAngularB = __vnmsubfp(irbcUp, deltaY, newAngularB);
                newAngularA = __vmaddfp(RWP_SLOT(jacobian->m_IRAC_up), deltaY, newAngularA);
                const __vector4 inverseMassB = __vspltw(irbcRi, 3);
                forcesB->m_vang = newAngularCorrectionB;

                const __vector4 inverseMassA = __vspltw(iracRi, 3);
                const __vector4 irbcAt = RWP_SLOT(jacobian->m_IRBC_at);
                const __vector4 iracAt = RWP_SLOT(jacobian->m_IRAC_at);
                ++jacobian;

                const __vector4 newLinearCorrectionB = __vnmsubfp(linearCorrectionImpulse, inverseMassB, linearCorrectionB);
                const __vector4 linearImpulse = __vmaddfp(cAt, deltaZ, linearImpulseRiUp);
                const __vector4 newLinearCorrectionA = __vmaddfp(linearCorrectionImpulse, inverseMassA, linearCorrectionA);
                newAngularB = __vnmsubfp(irbcAt, deltaZ, newAngularB);
                newAngularA = __vmaddfp(iracAt, deltaZ, newAngularA);
                forcesB->m_vlin = newLinearCorrectionB;
                forcesB->m_pang = newAngularB;
                forcesA->m_vlin = newLinearCorrectionA;
                forcesA->m_pang = newAngularA;
                forcesB->m_plin = __vnmsubfp(linearImpulse, inverseMassB, linearB);
                forcesA->m_plin = __vmaddfp(linearImpulse, inverseMassA, linearA);
            }
            while (contactsLeft != 0);
            }

            // The joints (Osiris_Pipeline).
            JointJacobian *jointJacobian = jointStack;
            __dcbt(0, jointJacobian);
            __dcbt(128, jointJacobian);
            __dcbt(256, jointJacobian);

            unsigned int jointsLeft = jointCount;
            if (jointsLeft != 0)
            {
                const __vector4 zero = __vspltisw(0);
                do
                {
                    ReactionForces *const forcesA = reinterpret_cast<ReactionForces *>(jointJacobian->m_ia);
                    --jointsLeft;
                    ReactionForces *const forcesB = reinterpret_cast<ReactionForces *>(jointJacobian->m_ib);
                    __dcbt(0, forcesA);
                    __dcbt(0, forcesB);

                    const __vector4 linearA = forcesA->m_plin;
                    const __vector4 linearB = forcesB->m_plin;
                    const __vector4 angularA = forcesA->m_pang;
                    const __vector4 angularB = forcesB->m_pang;
                    const __vector4 radiusA = RWP_SLOT(jointJacobian->m_ra);
                    const __vector4 radiusB = RWP_SLOT(jointJacobian->m_rb);

                    // Relative displacement of the attachment points: linear + angular x radius.
                    const __vector4 pointA = __vnmsubfp(__vperm(angularA, angularA, swizzleZXY), __vperm(radiusA, radiusA, swizzleYZX),
                                                        __vmaddfp(__vperm(angularA, angularA, swizzleYZX), __vperm(radiusA, radiusA, swizzleZXY), linearA));
                    const __vector4 pointB = __vnmsubfp(__vperm(angularB, angularB, swizzleZXY), __vperm(radiusB, radiusB, swizzleYZX),
                                                        __vmaddfp(__vperm(angularB, angularB, swizzleYZX), __vperm(radiusB, radiusB, swizzleZXY), linearB));
                    const __vector4 linearMotion = __vsubfp(pointB, pointA);
                    const __vector4 angularMotion = __vsubfp(angularB, angularA);

                    const __vector4 oldLinearImpulse = RWP_SLOT(jointJacobian->m_Pos_Imp);
                    const __vector4 oldAngularImpulse = RWP_SLOT(jointJacobian->m_Ang_Imp);

                    // The angular limits are the w words of the frame rows (m_Ang_X/Y/Z_Max with
                    // m_Pos_Max, m_Ang_X/Y/Z_Min with m_Pos_Min).
                    const __vector4 angularMax = __vperm(__vmrglw(RWP_SLOT(jointJacobian->m_LT_up), RWP_SLOT(jointJacobian->m_TT_up)), RWP_SLOT(jointJacobian->m_Pos_Max), transposeW);
                    const __vector4 angularMin = __vperm(__vmrglw(RWP_SLOT(jointJacobian->m_LT_at), RWP_SLOT(jointJacobian->m_TT_at)), RWP_SLOT(jointJacobian->m_Pos_Min), transposeW);

                    const __vector4 linearSum = __vmaddfp(RWP_SLOT(jointJacobian->m_LT_at), __vspltw(linearMotion, 2),
                                                          __vmaddfp(RWP_SLOT(jointJacobian->m_LT_up), __vspltw(linearMotion, 1),
                                                                    __vmaddfp(RWP_SLOT(jointJacobian->m_LT_ri), __vspltw(linearMotion, 0), oldLinearImpulse)));
                    const __vector4 linearImpulse = __vaddfp(__vmaxfp(__vaddfp(RWP_SLOT(jointJacobian->m_Pos_Max), linearSum), zero),
                                                             __vminfp(zero, __vaddfp(linearSum, RWP_SLOT(jointJacobian->m_Pos_Min))));
                    RWP_SLOT(jointJacobian->m_Pos_Imp) = linearImpulse;

                    const __vector4 angularSum = __vmaddfp(RWP_SLOT(jointJacobian->m_TT_at), __vspltw(angularMotion, 2),
                                                           __vmaddfp(RWP_SLOT(jointJacobian->m_TT_up), __vspltw(angularMotion, 1),
                                                                     __vmaddfp(RWP_SLOT(jointJacobian->m_TT_ri), __vspltw(angularMotion, 0), oldAngularImpulse)));
                    const __vector4 angularImpulse = __vaddfp(__vmaxfp(zero, __vaddfp(angularMax, angularSum)),
                                                              __vminfp(zero, __vaddfp(angularSum, angularMin)));
                    RWP_SLOT(jointJacobian->m_Ang_Imp) = angularImpulse;

                    // Prefetch the next jointJacobian.
                    __dcbt(384, jointJacobian);
                    __dcbt(512, jointJacobian);
                    __dcbt(640, jointJacobian);

                    // The angular change of A first here (Osiris_Pipeline applies the linear
                    // changes first), then the linear changes, then the angular change of B.
                    const __vector4 linearDelta = __vsubfp(linearImpulse, oldLinearImpulse);
                    const __vector4 linearDeltaX = __vspltw(linearDelta, 0);
                    const __vector4 linearDeltaY = __vspltw(linearDelta, 1);
                    const __vector4 linearDeltaZ = __vspltw(linearDelta, 2);
                    const __vector4 angularDelta = __vsubfp(angularImpulse, oldAngularImpulse);
                    const __vector4 angularDeltaX = __vspltw(angularDelta, 0);
                    const __vector4 angularDeltaY = __vspltw(angularDelta, 1);
                    const __vector4 angularDeltaZ = __vspltw(angularDelta, 2);
                    forcesA->m_pang = __vaddfp(__vmaddfp(linearDeltaZ, RWP_SLOT(jointJacobian->m_IRAL_at), __vmaddfp(linearDeltaY, RWP_SLOT(jointJacobian->m_IRAL_up), __vmaddfp(linearDeltaX, RWP_SLOT(jointJacobian->m_IRAL_ri), angularA))),
                                               __vmaddfp(RWP_SLOT(jointJacobian->m_IAT_at), angularDeltaZ, __vmaddfp(RWP_SLOT(jointJacobian->m_IAT_up), angularDeltaY, __vmaddfp(RWP_SLOT(jointJacobian->m_IAT_ri), angularDeltaX, zero))));
                    const __vector4 linearChange = __vmaddfp(RWP_SLOT(jointJacobian->m_L_at), linearDeltaZ,
                                                             __vmaddfp(RWP_SLOT(jointJacobian->m_L_up), linearDeltaY,
                                                                       __vmaddfp(RWP_SLOT(jointJacobian->m_L_ri), linearDeltaX, zero)));
                    forcesB->m_plin = __vnmsubfp(linearChange, __vspltw(RWP_SLOT(jointJacobian->m_L_at), 3), linearB);
                    forcesA->m_plin = __vmaddfp(linearChange, __vspltw(RWP_SLOT(jointJacobian->m_L_up), 3), linearA);

                    const __vector4 ibtRi = __vperm(__vmrglw(RWP_SLOT(jointJacobian->m_IRAL_ri), RWP_SLOT(jointJacobian->m_IAT_ri)), RWP_SLOT(jointJacobian->m_IRBL_ri), transposeW);
                    const __vector4 ibtUp = __vperm(__vmrglw(RWP_SLOT(jointJacobian->m_IRAL_up), RWP_SLOT(jointJacobian->m_IAT_up)), RWP_SLOT(jointJacobian->m_IRBL_up), transposeW);
                    const __vector4 ibtAt = __vperm(__vmrglw(RWP_SLOT(jointJacobian->m_IRAL_at), RWP_SLOT(jointJacobian->m_IAT_at)), RWP_SLOT(jointJacobian->m_IRBL_at), transposeW);
                    forcesB->m_pang = __vaddfp(__vnmsubfp(linearDeltaZ, RWP_SLOT(jointJacobian->m_IRBL_at), __vnmsubfp(linearDeltaY, RWP_SLOT(jointJacobian->m_IRBL_up), __vnmsubfp(linearDeltaX, RWP_SLOT(jointJacobian->m_IRBL_ri), angularB))),
                                               __vnmsubfp(angularDeltaZ, ibtAt, __vnmsubfp(angularDeltaY, ibtUp, __vnmsubfp(angularDeltaX, ibtRi, zero))));

                    ++jointJacobian;
                }
                while (jointsLeft != 0);
            }

            // The drives (Isis_Pipeline).
            DriveJacobian *driveJacobian = driveStack;
            __dcbt(0, driveJacobian);
            __dcbt(128, driveJacobian);
            __dcbt(256, driveJacobian);

            unsigned int drivesLeft = driveCount;
            if (drivesLeft != 0)
            {
                const __vector4 zero = __vspltisw(0);
                do
                {
                    ReactionForces *const forcesA = reinterpret_cast<ReactionForces *>(driveJacobian->m_ia);
                    --drivesLeft;
                    ReactionForces *const forcesB = reinterpret_cast<ReactionForces *>(driveJacobian->m_ib);
                    __dcbt(0, forcesA);
                    __dcbt(0, forcesB);

                    const __vector4 linearA = forcesA->m_plin;
                    const __vector4 linearB = forcesB->m_plin;
                    const __vector4 angularA = forcesA->m_pang;
                    const __vector4 angularB = forcesB->m_pang;
                    const __vector4 radiusA = RWP_SLOT(driveJacobian->m_ra);
                    const __vector4 radiusB = RWP_SLOT(driveJacobian->m_rb);

                    // Relative displacement of the attachment points: linear + angular x radius.
                    const __vector4 pointA = __vnmsubfp(__vperm(angularA, angularA, swizzleZXY), __vperm(radiusA, radiusA, swizzleYZX),
                                                        __vmaddfp(__vperm(angularA, angularA, swizzleYZX), __vperm(radiusA, radiusA, swizzleZXY), linearA));
                    const __vector4 pointB = __vnmsubfp(__vperm(angularB, angularB, swizzleZXY), __vperm(radiusB, radiusB, swizzleYZX),
                                                        __vmaddfp(__vperm(angularB, angularB, swizzleYZX), __vperm(radiusB, radiusB, swizzleZXY), linearB));
                    const __vector4 linearMotion = __vsubfp(pointB, pointA);
                    const __vector4 angularMotion = __vsubfp(angularB, angularA);

                    // The limits are the w words of the frame rows (m_Pos_Lim_X/Y/Z, m_Ang_Lim_X/Y/Z).
                    const __vector4 oldLinearImpulse = RWP_SLOT(driveJacobian->m_Pos_Imp);
                    const __vector4 oldAngularImpulse = RWP_SLOT(driveJacobian->m_Ang_Imp);
                    const __vector4 linearLimit = __vperm(__vmrglw(RWP_SLOT(driveJacobian->m_LT_up), RWP_SLOT(driveJacobian->m_TT_up)), RWP_SLOT(driveJacobian->m_Pos_Off), transposeW);
                    const __vector4 angularLimit = __vperm(__vmrglw(RWP_SLOT(driveJacobian->m_LT_at), RWP_SLOT(driveJacobian->m_TT_at)), RWP_SLOT(driveJacobian->m_Ang_Off), transposeW);

                    // New impulses: (impulse + frame * motion) * dynamics + offset, clamped.
                    __vector4 linearImpulse = __vmaddfp(RWP_SLOT(driveJacobian->m_LT_at), __vspltw(linearMotion, 2),
                                                        __vmaddfp(RWP_SLOT(driveJacobian->m_LT_up), __vspltw(linearMotion, 1),
                                                                  __vmaddfp(RWP_SLOT(driveJacobian->m_LT_ri), __vspltw(linearMotion, 0), oldLinearImpulse)));
                    linearImpulse = __vmaddfp(linearImpulse, __vspltw(oldLinearImpulse, 3), RWP_SLOT(driveJacobian->m_Pos_Off));
                    linearImpulse = __vmaxfp(__vminfp(linearImpulse, linearLimit), __vsubfp(zero, linearLimit));
                    RWP_SLOT(driveJacobian->m_Pos_Imp) = __vsel(oldLinearImpulse, linearImpulse, selectXYZ);

                    __vector4 angularImpulse = __vmaddfp(RWP_SLOT(driveJacobian->m_TT_at), __vspltw(angularMotion, 2),
                                                         __vmaddfp(RWP_SLOT(driveJacobian->m_TT_up), __vspltw(angularMotion, 1),
                                                                   __vmaddfp(RWP_SLOT(driveJacobian->m_TT_ri), __vspltw(angularMotion, 0), oldAngularImpulse)));
                    angularImpulse = __vmaddfp(angularImpulse, __vspltw(oldAngularImpulse, 3), RWP_SLOT(driveJacobian->m_Ang_Off));
                    angularImpulse = __vmaxfp(__vminfp(angularImpulse, angularLimit), __vsubfp(zero, angularLimit));
                    RWP_SLOT(driveJacobian->m_Ang_Imp) = __vsel(oldAngularImpulse, angularImpulse, selectXYZ);

                    // Prefetch the next driveJacobian.
                    __dcbt(384, driveJacobian);
                    __dcbt(512, driveJacobian);
                    __dcbt(640, driveJacobian);

                    // The linear change: along the L rows, scaled by each body's inverse mass (the
                    // w words m_ima and m_imb).
                    const __vector4 linearDelta = __vsubfp(linearImpulse, oldLinearImpulse);
                    const __vector4 linearDeltaX = __vspltw(linearDelta, 0);
                    const __vector4 linearDeltaY = __vspltw(linearDelta, 1);
                    const __vector4 linearDeltaZ = __vspltw(linearDelta, 2);
                    const __vector4 linearChange = __vmaddfp(RWP_SLOT(driveJacobian->m_L_at), linearDeltaZ,
                                                             __vmaddfp(RWP_SLOT(driveJacobian->m_L_up), linearDeltaY,
                                                                       __vmaddfp(RWP_SLOT(driveJacobian->m_L_ri), linearDeltaX, zero)));
                    forcesB->m_plin = __vnmsubfp(linearChange, __vspltw(RWP_SLOT(driveJacobian->m_L_at), 3), linearB);
                    forcesA->m_plin = __vmaddfp(linearChange, __vspltw(RWP_SLOT(driveJacobian->m_L_up), 3), linearA);

                    // The angular change of each body: from the linear change through the IRAL /
                    // IRBL rows, from the angular change through the IAT rows (A) and the IBT
                    // columns (B, the w words of the IRAL, IAT and IRBL rows).
                    const __vector4 angularDelta = __vsubfp(angularImpulse, oldAngularImpulse);
                    const __vector4 angularDeltaX = __vspltw(angularDelta, 0);
                    const __vector4 angularDeltaY = __vspltw(angularDelta, 1);
                    const __vector4 angularDeltaZ = __vspltw(angularDelta, 2);
                    const __vector4 ibtRi = __vperm(__vmrglw(RWP_SLOT(driveJacobian->m_IRAL_ri), RWP_SLOT(driveJacobian->m_IAT_ri)), RWP_SLOT(driveJacobian->m_IRBL_ri), transposeW);
                    const __vector4 ibtUp = __vperm(__vmrglw(RWP_SLOT(driveJacobian->m_IRAL_up), RWP_SLOT(driveJacobian->m_IAT_up)), RWP_SLOT(driveJacobian->m_IRBL_up), transposeW);
                    const __vector4 ibtAt = __vperm(__vmrglw(RWP_SLOT(driveJacobian->m_IRAL_at), RWP_SLOT(driveJacobian->m_IAT_at)), RWP_SLOT(driveJacobian->m_IRBL_at), transposeW);
                    forcesB->m_pang = __vaddfp(__vnmsubfp(linearDeltaZ, RWP_SLOT(driveJacobian->m_IRBL_at), __vnmsubfp(linearDeltaY, RWP_SLOT(driveJacobian->m_IRBL_up), __vnmsubfp(linearDeltaX, RWP_SLOT(driveJacobian->m_IRBL_ri), angularB))),
                                               __vnmsubfp(ibtAt, angularDeltaZ, __vnmsubfp(ibtUp, angularDeltaY, __vnmsubfp(ibtRi, angularDeltaX, zero))));
                    forcesA->m_pang = __vaddfp(__vmaddfp(linearDeltaZ, RWP_SLOT(driveJacobian->m_IRAL_at), __vmaddfp(linearDeltaY, RWP_SLOT(driveJacobian->m_IRAL_up), __vmaddfp(linearDeltaX, RWP_SLOT(driveJacobian->m_IRAL_ri), angularA))),
                                               __vmaddfp(RWP_SLOT(driveJacobian->m_IAT_at), angularDeltaZ, __vmaddfp(RWP_SLOT(driveJacobian->m_IAT_up), angularDeltaY, __vmaddfp(RWP_SLOT(driveJacobian->m_IAT_ri), angularDeltaX, zero))));

                    ++driveJacobian;
                }
                while (drivesLeft != 0);
            }
        }
        while (iterationsLeft != 0);
    }
}

} // namespace physics
} // namespace rw
