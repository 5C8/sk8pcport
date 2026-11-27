// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ContactJacobian::Build, the single-contact form of the Xbox 360 contact batch compiler: turns one
/// contact, in place, from the Contact layout into the ContactJacobian layout.
///
/// RenderWare Physics 5.01 (no reference source covers the Xbox 360 solver). Written with VMX
/// intrinsics as the binary computes it.

#include "private_contactjacobian.hpp"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/simulation.h"
#include "rw/physics/xenonconstants.h"

namespace rw {
namespace physics {

/**
  \brief Builds this contact jacobian from the contact stored in its place (see
  Simulation::ContactBatchBuild, which does the same for the whole contact stack; only the
  restitution correction of the normal limit is written with masks here, with its own tests).
*/
// 0x834318B0
void ContactJacobian::Build(Simulation *)
{
    __vector4 *contact = reinterpret_cast<__vector4 *>(this);

    const __vector4 activeBody = __vspltisw(ACTIVE_BODY);
    const __vector4 zero = __vspltisb(0);
    const __vector4 selectX = RWP_VECTOR_CONSTANT(rwp_Select_X1Y0Z0W0);
    const __vector4 selectXYZ = RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0);
    const __vector4 swizzleZXY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0X0Y0W0);
    const __vector4 swizzleYZX = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Z0X0W0);
    const __vector4 inertiaRow2 = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0Z1X1W0);
    const __vector4 inertiaRow1 = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Y1Z1W0);
    const __vector4 transposeX = RWP_VECTOR_CONSTANT(rwp_Permute_X0Y0X1Y1);
    const __vector4 transposeY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0W0Y1X1);
    const __vector4 transposeZ = RWP_VECTOR_CONSTANT(rwp_Swizzle_X0Y0Z1X1);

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

    // The constraint rows are the frame axes; they keep the body links and the tag.
    contact[kJacobianConstraintRi] = __vsel(positionA, normal, selectXYZ);
    contact[kJacobianConstraintUp] = __vsel(positionB, up, selectXYZ);
    contact[kJacobianConstraintAt] = __vsel(displacement, at, selectXYZ);

    // The lever arms; the slots keep the reaction forces ids of the bodies (w of m_com).
    const __vector4 armB = __vsubfp(positionB, comB);
    contact[kJacobianRadiusB] = __vsel(comB, armB, selectXYZ);
    const __vector4 armA = __vsubfp(positionA, comA);
    contact[kJacobianRadiusA] = __vsel(comA, armA, selectXYZ);

    // The world inverse inertia and inverse mass of each body, zero unless it is active.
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
    const __vector4 armACrossUp = __vnmsubfp(armAZXY, upYZX, __vmaddfp(armAYZX, upZXY, zero));
    const __vector4 irACUp = __vmaddfp(inertiaA2, __vspltw(armACrossUp, 2), __vmaddfp(inertiaA1, __vspltw(armACrossUp, 1), __vmaddfp(inertiaA0, __vspltw(armACrossUp, 0), zero)));
    contact[kJacobianIRACUp] = irACUp;
    const __vector4 armBCrossUp = __vnmsubfp(upYZX, armBZXY, __vmaddfp(upZXY, armBYZX, zero));
    const __vector4 irBCUp = __vmaddfp(inertiaB2, __vspltw(armBCrossUp, 2), __vmaddfp(inertiaB1, __vspltw(armBCrossUp, 1), __vmaddfp(inertiaB0, __vspltw(armBCrossUp, 0), zero)));
    contact[kJacobianIRBCUp] = irBCUp;
    const __vector4 armACrossAt = __vnmsubfp(armAZXY, atYZX, __vmaddfp(armAYZX, atZXY, zero));
    const __vector4 irACAt = __vmaddfp(inertiaA2, __vspltw(armACrossAt, 2), __vmaddfp(inertiaA1, __vspltw(armACrossAt, 1), __vmaddfp(inertiaA0, __vspltw(armACrossAt, 0), zero)));
    contact[kJacobianIRACAt] = irACAt;
    const __vector4 armBCrossAt = __vnmsubfp(armBZXY, atYZX, __vmaddfp(armBYZX, atZXY, zero));
    const __vector4 irBCAt = __vmaddfp(inertiaB2, __vspltw(armBCrossAt, 2), __vmaddfp(inertiaB1, __vspltw(armBCrossAt, 1), __vmaddfp(inertiaB0, __vspltw(armBCrossAt, 0), zero)));
    contact[kJacobianIRBCAt] = irBCAt;
    const __vector4 armACrossNormal = __vnmsubfp(armAZXY, normalYZX, __vmaddfp(armAYZX, normalZXY, zero));
    const __vector4 irACRi = __vmaddfp(inertiaA2, __vspltw(armACrossNormal, 2), __vmaddfp(inertiaA1, __vspltw(armACrossNormal, 1), __vmaddfp(inertiaA0, __vspltw(armACrossNormal, 0), zero)));
    contact[kJacobianIRACRi] = __vsel(inertiaA0, irACRi, selectXYZ);
    const __vector4 armBCrossNormal = __vnmsubfp(armBZXY, normalYZX, __vmaddfp(armBYZX, normalZXY, zero));
    const __vector4 irBCRi = __vmaddfp(inertiaB2, __vspltw(armBCrossNormal, 2), __vmaddfp(inertiaB1, __vspltw(armBCrossNormal, 1), __vmaddfp(inertiaB0, __vspltw(armBCrossNormal, 0), zero)));
    contact[kJacobianIRBCRi] = __vsel(inertiaB0, irBCRi, selectXYZ);
    contact[kJacobianImpulse] = zero;

    // The inverse effective masses along the axes (see Simulation::ContactBatchBuild).
    const __vector4 angularRi = __vmaddfp(armBCrossNormal, irBCRi, __vmaddfp(armACrossNormal, irACRi, zero));
    const __vector4 angularUp = __vmaddfp(armBCrossUp, irBCUp, __vmaddfp(armACrossUp, irACUp, zero));
    const __vector4 angularAt = __vmaddfp(armBCrossAt, irBCAt, __vmaddfp(armACrossAt, irACAt, zero));
    const __vector4 angularHigh = __vmrghw(angularRi, angularUp);
    const __vector4 inverseMass = __vrefp(__vaddfp(__vaddfp(__vperm(__vmrglw(angularRi, angularUp), angularAt, transposeZ),
                                                            __vaddfp(__vperm(angularHigh, angularAt, transposeX), __vspltw(inertiaA0, 3))),
                                                   __vaddfp(__vperm(angularHigh, angularAt, transposeY), __vspltw(inertiaB0, 3))));

    // The frame columns scaled by the inverse effective masses; the flag gets the spy bits.
    const __vector4 frameHigh = __vmrghw(normal, up);
    const __vector4 frameY = __vperm(frameHigh, at, transposeY);
    contact[kJacobianFrameUp] = __vsel(up, __vmaddfp(frameY, inverseMass, zero), selectXYZ);
    const __vector4 frameX = __vperm(frameHigh, at, transposeX);
    contact[kJacobianFrameRi] = __vsel(__vand(__vspltisw(SPY_BODY), __vor(stateA, stateB)), __vmaddfp(inverseMass, frameX, zero), selectXYZ);
    const __vector4 frameZ = __vperm(__vmrglw(normal, up), at, transposeZ);
    contact[kJacobianFrameAt] = __vsel(at, __vmaddfp(inverseMass, frameZ, zero), selectXYZ);

    // The scaled separation, relative motion and restitution term in the frame.
    const __vector4 separation = __vsubfp(positionB, positionA);
    const __vector4 pointForceA = __vsel(zero, __vmaddfp(armAZXY, __vperm(torqueA, torqueA, swizzleYZX), __vnmsubfp(armAYZX, __vperm(torqueA, torqueA, swizzleZXY), forceA)), bodyAIsActive);
    const __vector4 pointForceB = __vsel(zero, __vmaddfp(armBZXY, __vperm(torqueB, torqueB, swizzleYZX), __vnmsubfp(armBYZX, __vperm(torqueB, torqueB, swizzleZXY), forceB)), bodyBIsActive);
    const __vector4 motion = __vaddfp(displacement, __vaddfp(separation, __vsubfp(pointForceB, pointForceA)));
    const __vector4 bounce = __vnmsubfp(displacement, __vspltw(normal, 3), zero);

    const __vector4 distance = __vmaddfp(inverseMass, __vmaddfp(frameZ, __vspltw(separation, 2), __vmaddfp(frameY, __vspltw(separation, 1), __vmaddfp(frameX, __vspltw(separation, 0), zero))), zero);
    const __vector4 limit = __vmaddfp(inverseMass, __vmaddfp(frameZ, __vspltw(motion, 2), __vmaddfp(frameY, __vspltw(motion, 1), __vmaddfp(frameX, __vspltw(motion, 0), zero))), zero);
    const __vector4 restitution = __vmaddfp(inverseMass, __vmaddfp(frameZ, __vspltw(bounce, 2), __vmaddfp(frameY, __vspltw(bounce, 1), __vmaddfp(frameX, __vspltw(bounce, 0), zero))), zero);

    // The restitution correction of the normal limit (x only), when the limit is at least the
    // restitution term: the restitution term when the points are apart (distance > 0), else
    // distance + restitution when the restitution term is not positive.
    const __vector4 touching = __vcmpgefp(zero, distance);
    const __vector4 applies = __vand(__vcmpgefp(limit, restitution), selectX);
    const __vector4 correction = __vor(__vand(__vaddfp(distance, restitution), __vand(__vand(__vcmpgefp(zero, restitution), touching), applies)),
                                       __vand(restitution, __vand(applies, __vxor(touching, selectX))));
    contact[kJacobianLimit] = __vsel(__vspltw(distance, 0), __vsubfp(limit, correction), selectXYZ);
}

} // namespace physics
} // namespace rw
