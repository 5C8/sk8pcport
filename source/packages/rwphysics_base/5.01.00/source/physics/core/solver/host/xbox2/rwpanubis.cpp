// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Anubis pipeline of the Xbox 360 solver: the iterative (projected Gauss-Seidel) pass over
/// the contact jacobians, which accumulates and clamps each contact's impulse and applies its
/// change to the reaction forces of both bodies.
///
/// RenderWare Physics 5.01 (no reference source covers this file). The loop is hand-scheduled VMX
/// code over the contact jacobian stack (ContactJacobian, private_contactjacobian.hpp, of which
/// Simulation is a friend): each fpu Vector3 member and the word after it are read as one
/// 16-byte slot (RWP_SLOT), and m_ia/m_ib hold the addresses of the bodies' ReactionForces.

#include "rw/physics/driveframes.h"      // rwp_Swizzle_Z0X0Y0W0, rwp_Swizzle_Y0Z0X0W0
#include "rw/physics/simulation.h"
#include "rw/physics/xenonconstants.h"   // rwp_Swizzle_X0Y0Z0X0, rwp_Combine_*, rwp_Friction_Filters
#include "private_contactjacobian.hpp"
#include "private_reactionforces.hpp"

#ifndef RWP_VECTOR_CONSTANT
/// An rwp_ select or permute constant as a vector.
#define RWP_VECTOR_CONSTANT(constant) (*(const __vector4 *)(constant))
#endif

namespace rw {
namespace physics {

/**
  \brief Runs m_MaxIteration passes of the contact solver over the m_CT_Count contact jacobians.

  For each contact: the relative displacement of the contact points (B - A, linear plus angular x
  lever arm) and the relative correction are taken into the contact frame and added to the
  accumulated impulse and its bias; the normal impulse is kept non-negative, the friction impulse
  inside the static friction cone (else it is set to the dynamic friction bound), and the change
  of the impulse is applied to both bodies' reaction forces.
*/
// 0x83431078
void Simulation::Anubis_Pipeline()
{
    const unsigned int contactCount = m_CT_Count;
    ContactJacobian *const contactStack = static_cast<ContactJacobian *>(m_CJ_Stack);

    const __vector4 swizzleZXY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0X0Y0W0);
    const __vector4 swizzleYZX = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Z0X0W0);
    const __vector4 swizzleXYZX = RWP_VECTOR_CONSTANT(rwp_Swizzle_X0Y0Z0X0);
    const __vector4 combineX = RWP_VECTOR_CONSTANT(rwp_Combine_X0X0X0X1);
    const __vector4 combineY = RWP_VECTOR_CONSTANT(rwp_Combine_Y0Y0Y0Y1);
    const __vector4 combineZ = RWP_VECTOR_CONSTANT(rwp_Combine_Z0Z0Z0Z1);
    const __vector4 combineBound = RWP_VECTOR_CONSTANT(rwp_Combine_X1X0X0X1);
    const __vector4 frictionFilters = RWP_VECTOR_CONSTANT(rwp_Friction_Filters);

    unsigned int iterationsLeft = m_MaxIteration;
    while (iterationsLeft != 0)
    {
        ContactJacobian *jacobian = contactStack;
        --iterationsLeft;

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
    }
}

} // namespace physics
} // namespace rw
