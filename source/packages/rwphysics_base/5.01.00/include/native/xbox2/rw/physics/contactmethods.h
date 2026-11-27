// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The contact of the simulation (rw::physics::Contact), Xbox 360 version: one 256-byte record of
/// the contact jacobian stack, with its accessors and its setup from a collision.
///
/// As in the rigid body, each fpu Vector3 member is followed by a 32-bit member, so the pair fills
/// one aligned 16-byte vector slot (m_posA and m_bodyA, m_ri and m_res, ...), read and written as a
/// whole. The #line directive gives the asserts the line numbers the binary passes (their place in
/// the original header).

#ifndef RW_PHYSICS_CONTACTMETHODS_H
#define RW_PHYSICS_CONTACTMETHODS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/math/fpu/vector4.h"
#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/vector3.h"
#include "rw/physics/rigidbodymethods.h"   // RigidBody, RWP_SLOT, rwp_Select/Swizzle constants
#include "rw/physics/simulation.h"

/// The vector constants of the contact frame setup (x and z axes, sign bits, smallest squared length
/// of a usable tangent, one half) are defined in xenonconstants.h with every other rwp_ constant (fin6).
#include "rw/physics/xenonconstants.h"     // rwp_Identity_Row0
                                            // rwp_Identity_Row2
                                            // rwp_Negative_Zero
                                            // rwp_Tolerance_Normal
                                            // rwp_One_Half

namespace rw {
namespace physics {

class RigidBody;

/**
A contact between two rigid bodies, as the solver uses it: the contact positions on both bodies,
the contact frame (m_ri is the normal, m_up and m_at the tangents), the restitution and the static
and dynamic friction, the relative displacement of the contact points over the step and a tag.
m_pad holds copies of the bodies' centres of mass, inverse inertia and force and torque
displacements.
*/
class Contact
{
    rw::math::fpu::Vector3Template<float> m_posA;
    int m_bodyA;
    rw::math::fpu::Vector3Template<float> m_posB;
    int m_bodyB;
    rw::math::fpu::Vector3Template<float> m_ri;
    float m_res;
    rw::math::fpu::Vector3Template<float> m_up;
    float m_mus;
    rw::math::fpu::Vector3Template<float> m_at;
    float m_mud;
    rw::math::fpu::Vector3Template<float> m_dsp;
    unsigned int m_tag;
    rw::math::fpu::Vector4Template<float> m_pad[10];

public:
    Contact();

    ~Contact();

    static rw::ResourceDescriptor GetResourceDescriptor();

    /**
      \brief Gets the first body. On this platform m_bodyA holds the body pointer, so the
      simulation is not needed.
    */
    // 0x82D12C10
    RigidBody *GetBodyA(Simulation * /*stasis*/) const
    {
        return reinterpret_cast<RigidBody *>(m_bodyA);
    }

    /**
      \brief Gets the second body (see GetBodyA).
    */
    // 0x82D12C20
    RigidBody *GetBodyB(Simulation * /*stasis*/) const
    {
        return reinterpret_cast<RigidBody *>(m_bodyB);
    }

    // 0x82D06A80
    unsigned int GetTag() const
    {
        return m_tag;
    }

    // 0x82D06A90
    rw::math::vpu::Vector3 GetPositionOnA() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_posA));
    }

    // 0x82D06AA0
    rw::math::vpu::Vector3 GetPositionOnB() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_posB));
    }

    /**
      \brief Gets the displacement of the contact point on B relative to the one on A over the step.
    */
    // 0x82D06AB8
    rw::math::vpu::Vector3 GetDisplacement() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_dsp));
    }

    /**
      \brief Gets the contact frame: the normal (x axis) and the two tangents.
    */
    // 0x82D06AD0
    rw::math::vpu::Matrix33 GetFrame() const
    {
        // The three axis slots are consecutive, laid out as a Matrix33.
        return *reinterpret_cast<const rw::math::vpu::Matrix33 *>(&m_ri);
    }

    float GetStaticFriction() const;

    // 0x82D06B08
    float GetDynamicFriction() const
    {
        return m_mud;
    }

    // 0x82D06B18
    float GetRestitution() const
    {
        return m_res;
    }

    void SetBodyA(RigidBody *);

    void SetBodyB(RigidBody *);

    void SetTag(const unsigned int);

    void SetPositionOnA(const rw::math::vpu::Vector3 &);

    void SetPositionOnB(const rw::math::vpu::Vector3 &);

    void SetFrame(const rw::math::vpu::Matrix33 &);

    void GenerateFrame(const rw::math::vpu::Vector3 &);

    void SetFriction(const float, const float);

    void SetRestitution(const float);

    void SetDisplacement(const rw::math::vpu::Vector3 &);

    /**
      \brief Sets up the contact from a collision between two bodies.

      The contact frame has the normal as its x axis (m_ri). The tangent m_at is the normal cross
      the lever arm (contact position minus centre of mass) of body A if A is active, else of body
      B; when that is too short (the arm along the normal), the x axis made perpendicular to the
      normal is used, or the negated z axis when the normal is within 45 degrees of x. m_up is
      m_at cross the normal; both are scaled by the estimated reciprocal length of the tangent.

      \param ba               The first body.
      \param bb               The second body.
      \param posa             The contact position on body A (world space).
      \param posb             The contact position on body B (world space).
      \param normal           The contact normal (unit length).
      \param staticFriction   The static friction coefficient.
      \param dynamicFriction  The dynamic friction coefficient.
      \param restitution      The restitution coefficient.
      \param tag              The contact tag.
    */
    // 0x82D06B28
    // Forced inline: ContactGenerator::AddIntersectionToSimulation and the game's
    // gpqueriesjobstage.cpp have it inlined; plain inline compiles a call there.
    __forceinline void GenerateFromCollision(RigidBody *ba, RigidBody *bb, const rw::math::vpu::Vector3 &posa, const rw::math::vpu::Vector3 &posb, const rw::math::vpu::Vector3 &normal, const float staticFriction, const float dynamicFriction, const float restitution, const unsigned int tag)
    {
#line 699
        rwASSERTM(ba, ("Invalid first rigid body in contact setup"));
        rwASSERTM(bb, ("Invalid second rigid body in contact setup"));

        // The contact is two 128-byte cache lines: zero them so that the stores below do not
        // fetch them first.
        __dcbz128(0, this);
        __dcbz128(128, this);

        const __vector4 zero = __vspltisb(0);
        const __vector4 select = RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0);
        const __vector4 swizzleZXY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0X0Y0W0);
        const __vector4 swizzleYZX = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Z0X0W0);
        const __vector4 n = normal.mV;
        const __vector4 nZXY = __vperm(n, n, swizzleZXY);
        const __vector4 nYZX = __vperm(n, n, swizzleYZX);

        // The lever arms: the contact positions relative to the centres of mass.
        const __vector4 comA = RWP_SLOT(ba->m_com);
        const __vector4 comB = RWP_SLOT(bb->m_com);
        const __vector4 armA = __vsubfp(posa.mV, comA);
        const __vector4 armB = __vsubfp(posb.mV, comB);
        const __vector4 armAZXY = __vperm(armA, armA, swizzleZXY);
        const __vector4 armAYZX = __vperm(armA, armA, swizzleYZX);
        const __vector4 armBZXY = __vperm(armB, armB, swizzleZXY);
        const __vector4 armBYZX = __vperm(armB, armB, swizzleYZX);

        // Each position shares its slot with its body (m_posA and m_bodyA, m_posB and m_bodyB):
        // the slot is built in a vector and stored whole.
        __vector4 slotA = posa.mV;
        slotA.u[3] = reinterpret_cast<unsigned int>(ba);
        __vector4 slotB = posb.mV;
        slotB.u[3] = reinterpret_cast<unsigned int>(bb);
        RWP_SLOT(m_posA) = slotA;
        RWP_SLOT(m_posB) = slotB;

        // The tangent: the normal cross the lever arm of A if A is active, else of B. The body
        // state is the w word of the m_Isplt slot.
        const __vector4 isplitA = RWP_SLOT(ba->m_Isplt);
        const __vector4 activeBody = __vspltisw(ACTIVE_BODY);
        const __vector4 bodyAIsActive = __vcmpequw(__vand(__vspltw(isplitA, 3), activeBody), activeBody);
        const __vector4 normalCrossArmA = __vmaddfp(armAZXY, nYZX, __vnmsubfp(armAYZX, nZXY, zero));
        const __vector4 normalCrossArmB = __vmaddfp(armBZXY, nYZX, __vnmsubfp(armBYZX, nZXY, zero));
        const __vector4 tangent = __vsel(normalCrossArmB, normalCrossArmA, bodyAIsActive);
        const __vector4 tangentX = __vspltw(tangent, 0);
        const __vector4 tangentY = __vspltw(tangent, 1);
        const __vector4 tangentZ = __vspltw(tangent, 2);
        const __vector4 tangentLengthSq = __vmaddfp(tangentZ, tangentZ, __vmaddfp(tangentY, tangentY, __vmaddfp(tangentX, tangentX, zero)));

        // The fallback tangent: the x axis minus its normal component while n.x * n.x <= 1/2,
        // else the z axis minus its normal component, negated. Their squared lengths are
        // 1 - n.x * n.x and 1 - n.z * n.z, their x and z elements.
        const __vector4 normalX = __vspltw(n, 0);
        const __vector4 xAxisPerp = __vnmsubfp(n, normalX, rwp_Identity_Row0);
        const __vector4 zAxisPerp = __vnmsubfp(n, __vspltw(n, 2), rwp_Identity_Row2);
        const __vector4 negativeZero = RWP_VECTOR_CONSTANT(rwp_Negative_Zero);
        const __vector4 useXAxis = __vcmpgefp(__vnmsubfp(normalX, normalX, rwp_One_Half), negativeZero);
        const __vector4 fallback = __vsel(__vxor(zAxisPerp, negativeZero), xAxisPerp, useXAxis);
        const __vector4 fallbackLengthSq = __vsel(__vspltw(zAxisPerp, 2), __vspltw(xAxisPerp, 0), useXAxis);

        const __vector4 tangentIsValid = __vcmpgefp(tangentLengthSq, rwp_Tolerance_Normal);
        const __vector4 at = __vsel(fallback, tangent, tangentIsValid);
        const __vector4 invLength = __vrsqrtefp(__vsel(fallbackLengthSq, tangentLengthSq, tangentIsValid));
        const __vector4 up = __vnmsubfp(__vperm(at, at, swizzleZXY), nYZX, __vmaddfp(__vperm(at, at, swizzleYZX), nZXY, zero));

        // The frame; the selects keep the w members (m_res, m_mus, m_mud).
        RWP_SLOT(m_ri) = __vsel(RWP_SLOT(m_ri), n, select);
        RWP_SLOT(m_up) = __vsel(RWP_SLOT(m_up), __vmaddfp(up, invLength, zero), select);
        RWP_SLOT(m_at) = __vsel(RWP_SLOT(m_at), __vmaddfp(at, invLength, zero), select);

        // The displacement of the contact point on B relative to the one on A: each is the body's
        // displacement plus its angular displacement cross the lever arm (as
        // RigidBody::GetLocalDisplacement).
        const __vector4 omegaA = RWP_SLOT(ba->m_omega);
        const __vector4 omegaB = RWP_SLOT(bb->m_omega);
        const __vector4 displacementA = __vmaddfp(armAZXY, __vperm(omegaA, omegaA, swizzleYZX), __vnmsubfp(armAYZX, __vperm(omegaA, omegaA, swizzleZXY), RWP_SLOT(ba->m_dsp)));
        const __vector4 displacementB = __vmaddfp(armBZXY, __vperm(omegaB, omegaB, swizzleYZX), __vnmsubfp(armBYZX, __vperm(omegaB, omegaB, swizzleZXY), RWP_SLOT(bb->m_dsp)));
        RWP_SLOT(m_dsp) = __vsel(RWP_SLOT(m_dsp), __vsubfp(displacementB, displacementA), select);

        // Copies of the bodies' state for the solver: the centres of mass, the world inverse
        // inertia (two slots each, with the inverse mass and the state in w) and the force and
        // torque displacements.
        RWP_SLOT(m_pad[0]) = comA;
        RWP_SLOT(m_pad[1]) = comB;
        RWP_SLOT(m_pad[2]) = RWP_SLOT(ba->m_Ifull);
        RWP_SLOT(m_pad[3]) = RWP_SLOT(bb->m_Ifull);
        RWP_SLOT(m_pad[4]) = isplitA;
        RWP_SLOT(m_pad[5]) = RWP_SLOT(bb->m_Isplt);
        RWP_SLOT(m_pad[6]) = RWP_SLOT(ba->m_force);
        RWP_SLOT(m_pad[7]) = RWP_SLOT(bb->m_force);
        RWP_SLOT(m_pad[8]) = RWP_SLOT(ba->m_torque);
        RWP_SLOT(m_pad[9]) = RWP_SLOT(bb->m_torque);

        m_res = restitution;
        m_mus = staticFriction;
        m_mud = dynamicFriction;
        m_tag = tag;
    }

    void GenerateFromCollision(RigidBody *, RigidBody *, const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &);
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_CONTACTMETHODS_H
