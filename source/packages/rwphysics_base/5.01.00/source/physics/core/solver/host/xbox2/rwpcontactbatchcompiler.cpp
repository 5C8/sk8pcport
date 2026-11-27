// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The contact batch compiler of the Xbox 360 solver: turns every contact of the contact stack, in
/// place, from the Contact layout into the ContactJacobian layout the solver iterates on.
///
/// RenderWare Physics 5.01 (no reference source covers the Xbox 360 solver). Written with VMX
/// intrinsics as the binary computes it.

#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/simulation.h"
#include "rw/physics/xenonconstants.h"
#include "source/physics/core/solver/host/xbox2/private_contactjacobian.hpp"

namespace rw {
namespace physics {

/**
  \brief Builds the contact jacobians of the step's contacts, in place on the contact stack.

  For each contact: the lever arms of both bodies, the world inverse inertia of each active body
  (a body that is not active counts as one of infinite mass: zero inverse inertia and mass) applied
  to the lever arm cross each frame axis, the inverse of the effective mass along each axis, the
  frame scaled by it, and the scaled separation of the contact points with the restitution term
  that limits the normal impulse. The impulses start at zero.
*/
// 0x83431398
void Simulation::ContactBatchBuild()
{
    unsigned int count = m_CT_Count;
    __vector4 *contact = static_cast<__vector4 *>(m_CJ_Stack);

    if (count != 0)
    {
        const __vector4 activeBody = __vspltisw(ACTIVE_BODY);
        const __vector4 zero = __vspltisb(0);
        const __vector4 spyBody = __vspltisw(SPY_BODY);
        const __vector4 selectX = RWP_VECTOR_CONSTANT(rwp_Select_X1Y0Z0W0);
        const __vector4 selectXYZ = RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0);
        const __vector4 swizzleZXY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0X0Y0W0);
        const __vector4 swizzleYZX = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Z0X0W0);
        const __vector4 inertiaRow2 = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0Z1X1W0);
        const __vector4 inertiaRow1 = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Y1Z1W0);
        const __vector4 transposeX = RWP_VECTOR_CONSTANT(rwp_Permute_X0Y0X1Y1);
        const __vector4 transposeY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0W0Y1X1);
        const __vector4 transposeZ = RWP_VECTOR_CONSTANT(rwp_Swizzle_X0Y0Z1X1);

        do
        {
            // Prefetch the next contact.
            __dcbt(256, contact);
            __dcbt(384, contact);

            const __vector4 positionA = contact[kContactPositionA];
            const __vector4 positionB = contact[kContactPositionB];
            const __vector4 normal = contact[kContactNormal];
            const __vector4 up = contact[kContactUp];
            const __vector4 at = contact[kContactAt];
            const __vector4 displacement = contact[kContactDisplacement];
            const __vector4 comA = contact[kContactComA];
            const __vector4 comB = contact[kContactComB];
            const __vector4 inertiaSplitA = contact[kContactInertiaSplitA];
            const __vector4 inertiaSplitB = contact[kContactInertiaSplitB];
            const __vector4 forceA = contact[kContactForceA];
            const __vector4 forceB = contact[kContactForceB];
            const __vector4 torqueA = contact[kContactTorqueA];
            const __vector4 torqueB = contact[kContactTorqueB];

            // The lever arms; the slots keep the reaction forces ids of the bodies (w of m_com).
            const __vector4 armA = __vsubfp(positionA, comA);
            const __vector4 armB = __vsubfp(positionB, comB);

            // The constraint rows are the frame axes; they keep the body links and the tag.
            contact[kJacobianConstraintRi] = __vsel(positionA, normal, selectXYZ);
            contact[kJacobianConstraintUp] = __vsel(positionB, up, selectXYZ);
            contact[kJacobianRadiusA] = __vsel(comA, armA, selectXYZ);
            contact[kJacobianRadiusB] = __vsel(comB, armB, selectXYZ);
            contact[kJacobianConstraintAt] = __vsel(displacement, at, selectXYZ);

            // The world inverse inertia of each body (its rows from m_Ifull and m_Isplt, as
            // RigidBody::GetWorldSpaceInverseInertia) and its inverse mass, zero unless active.
            const __vector4 stateA = __vspltw(inertiaSplitA, 3);
            const __vector4 stateB = __vspltw(inertiaSplitB, 3);
            const __vector4 bodyAIsActive = __vcmpequw(__vand(stateA, activeBody), activeBody);
            const __vector4 bodyBIsActive = __vcmpequw(__vand(activeBody, stateB), activeBody);
            const __vector4 inertiaA0 = __vsel(zero, contact[kContactInertiaFullA], bodyAIsActive);
            const __vector4 splitA = __vsel(zero, inertiaSplitA, bodyAIsActive);
            const __vector4 inertiaA1 = __vperm(inertiaA0, splitA, inertiaRow1);
            const __vector4 inertiaA2 = __vperm(inertiaA0, splitA, inertiaRow2);
            const __vector4 inertiaB0 = __vsel(zero, contact[kContactInertiaFullB], bodyBIsActive);
            const __vector4 splitB = __vsel(zero, inertiaSplitB, bodyBIsActive);
            const __vector4 inertiaB1 = __vperm(inertiaB0, splitB, inertiaRow1);
            const __vector4 inertiaB2 = __vperm(inertiaB0, splitB, inertiaRow2);

            const __vector4 armAZXY = __vperm(armA, armA, swizzleZXY);
            const __vector4 armAYZX = __vperm(armA, armA, swizzleYZX);
            const __vector4 armBZXY = __vperm(armB, armB, swizzleZXY);
            const __vector4 armBYZX = __vperm(armB, armB, swizzleYZX);
            const __vector4 normalYZX = __vperm(normal, normal, swizzleYZX);
            const __vector4 normalZXY = __vperm(normal, normal, swizzleZXY);
            const __vector4 upYZX = __vperm(up, up, swizzleYZX);
            const __vector4 upZXY = __vperm(up, up, swizzleZXY);
            const __vector4 atYZX = __vperm(at, at, swizzleYZX);
            const __vector4 atZXY = __vperm(at, at, swizzleZXY);

            // Each lever arm cross each frame axis, and the inverse inertia applied to it.
            const __vector4 armACrossNormal = __vnmsubfp(armAZXY, normalYZX, __vmaddfp(armAYZX, normalZXY, zero));
            const __vector4 armACrossUp = __vnmsubfp(armAZXY, upYZX, __vmaddfp(armAYZX, upZXY, zero));
            const __vector4 armACrossAt = __vnmsubfp(armAZXY, atYZX, __vmaddfp(armAYZX, atZXY, zero));
            const __vector4 armBCrossNormal = __vnmsubfp(armBZXY, normalYZX, __vmaddfp(armBYZX, normalZXY, zero));
            const __vector4 armBCrossUp = __vnmsubfp(upYZX, armBZXY, __vmaddfp(upZXY, armBYZX, zero));
            const __vector4 armBCrossAt = __vnmsubfp(atYZX, armBZXY, __vmaddfp(atZXY, armBYZX, zero));

            const __vector4 irACUp = __vmaddfp(inertiaA2, __vspltw(armACrossUp, 2), __vmaddfp(inertiaA1, __vspltw(armACrossUp, 1), __vmaddfp(inertiaA0, __vspltw(armACrossUp, 0), zero)));
            contact[kJacobianIRACUp] = irACUp;
            const __vector4 irACAt = __vmaddfp(inertiaA2, __vspltw(armACrossAt, 2), __vmaddfp(inertiaA1, __vspltw(armACrossAt, 1), __vmaddfp(inertiaA0, __vspltw(armACrossAt, 0), zero)));
            contact[kJacobianIRACAt] = irACAt;
            const __vector4 irBCUp = __vmaddfp(inertiaB2, __vspltw(armBCrossUp, 2), __vmaddfp(inertiaB1, __vspltw(armBCrossUp, 1), __vmaddfp(inertiaB0, __vspltw(armBCrossUp, 0), zero)));
            contact[kJacobianIRBCUp] = irBCUp;
            const __vector4 irACRi = __vmaddfp(inertiaA2, __vspltw(armACrossNormal, 2), __vmaddfp(inertiaA1, __vspltw(armACrossNormal, 1), __vmaddfp(inertiaA0, __vspltw(armACrossNormal, 0), zero)));
            contact[kJacobianIRACRi] = __vsel(inertiaA0, irACRi, selectXYZ);
            const __vector4 irBCRi = __vmaddfp(inertiaB2, __vspltw(armBCrossNormal, 2), __vmaddfp(inertiaB1, __vspltw(armBCrossNormal, 1), __vmaddfp(inertiaB0, __vspltw(armBCrossNormal, 0), zero)));
            contact[kJacobianIRBCRi] = __vsel(inertiaB0, irBCRi, selectXYZ);
            const __vector4 irBCAt = __vmaddfp(inertiaB2, __vspltw(armBCrossAt, 2), __vmaddfp(inertiaB1, __vspltw(armBCrossAt, 1), __vmaddfp(inertiaB0, __vspltw(armBCrossAt, 0), zero)));
            contact[kJacobianIRBCAt] = irBCAt;

            // The effective mass along each axis: the angular terms (r x a) . I (r x a) of both
            // bodies summed across the lanes by a transposition, plus both inverse masses; its
            // inverse (estimate) per axis in x, y, z.
            const __vector4 angularRi = __vmaddfp(armBCrossNormal, irBCRi, __vmaddfp(armACrossNormal, irACRi, zero));
            const __vector4 angularUp = __vmaddfp(armBCrossUp, irBCUp, __vmaddfp(armACrossUp, irACUp, zero));
            const __vector4 angularAt = __vmaddfp(armBCrossAt, irBCAt, __vmaddfp(armACrossAt, irACAt, zero));
            const __vector4 angularHigh = __vmrghw(angularRi, angularUp);
            const __vector4 inverseMass = __vrefp(__vaddfp(__vaddfp(__vperm(__vmrglw(angularRi, angularUp), angularAt, transposeZ),
                                                                    __vaddfp(__vperm(angularHigh, angularAt, transposeX), __vspltw(inertiaA0, 3))),
                                                           __vaddfp(__vperm(angularHigh, angularAt, transposeY), __vspltw(inertiaB0, 3))));

            // The frame transposed: its columns, which scaled by the inverse effective masses are
            // the jacobian's frame rows. The flag word gets the spy bit of either body.
            const __vector4 frameHigh = __vmrghw(normal, up);
            const __vector4 frameX = __vperm(frameHigh, at, transposeX);
            const __vector4 frameY = __vperm(frameHigh, at, transposeY);
            const __vector4 frameZ = __vperm(__vmrglw(normal, up), at, transposeZ);
            contact[kJacobianFrameAt] = __vsel(at, __vmaddfp(frameZ, inverseMass, zero), selectXYZ);
            contact[kJacobianFrameUp] = __vsel(up, __vmaddfp(inverseMass, frameY, zero), selectXYZ);
            contact[kJacobianImpulse] = zero;
            contact[kJacobianFrameRi] = __vsel(__vand(spyBody, __vor(stateA, stateB)), __vmaddfp(inverseMass, frameX, zero), selectXYZ);

            // The separation of the contact points, their relative displacement over the step
            // (with the force and torque displacements at the points of the active bodies) and
            // the restitution's part of the displacement, in the frame and scaled.
            const __vector4 separation = __vsubfp(positionB, positionA);
            const __vector4 pointForceA = __vsel(zero, __vmaddfp(armAZXY, __vperm(torqueA, torqueA, swizzleYZX), __vnmsubfp(armAYZX, __vperm(torqueA, torqueA, swizzleZXY), forceA)), bodyAIsActive);
            const __vector4 pointForceB = __vsel(zero, __vmaddfp(armBZXY, __vperm(torqueB, torqueB, swizzleYZX), __vnmsubfp(armBYZX, __vperm(torqueB, torqueB, swizzleZXY), forceB)), bodyBIsActive);
            const __vector4 motion = __vaddfp(displacement, __vaddfp(separation, __vsubfp(pointForceB, pointForceA)));
            const __vector4 bounce = __vnmsubfp(displacement, __vspltw(normal, 3), zero);

            const __vector4 distance = __vmaddfp(inverseMass, __vmaddfp(frameZ, __vspltw(separation, 2), __vmaddfp(frameY, __vspltw(separation, 1), __vmaddfp(frameX, __vspltw(separation, 0), zero))), zero);
            const __vector4 limit = __vmaddfp(inverseMass, __vmaddfp(frameZ, __vspltw(motion, 2), __vmaddfp(frameY, __vspltw(motion, 1), __vmaddfp(frameX, __vspltw(motion, 0), zero))), zero);
            const __vector4 restitution = __vmaddfp(inverseMass, __vmaddfp(frameZ, __vspltw(bounce, 2), __vmaddfp(frameY, __vspltw(bounce, 1), __vmaddfp(frameX, __vspltw(bounce, 0), zero))), zero);

            // The normal limit (x) less the restitution correction: none when the restitution
            // term reaches the limit, the restitution term when the points are apart (distance
            // >= 0), else the part of distance + restitution below zero.
            __vector4 correction = __vsel(__vaddfp(distance, restitution), zero, __vcmpgefp(restitution, zero));
            correction = __vsel(correction, restitution, __vcmpgefp(distance, zero));
            correction = __vsel(correction, zero, __vcmpgefp(restitution, limit));
            contact[kJacobianLimit] = __vsel(__vspltw(distance, 0), __vsubfp(limit, __vand(correction, selectX)), selectXYZ);

            contact += kContactSlots;
        }
        while (--count != 0);
    }
}

} // namespace physics
} // namespace rw
