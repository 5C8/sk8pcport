// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The contact spy of the Xbox 360 solver: after the solve, the contact records (ContactSpy) of the
/// spied contacts that pushed, written over the start of the contact stack.
///
/// RenderWare Physics 5.01 (no reference source covers the Xbox 360 solver).

#include "rw/physics/contactspymethods.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/simulation.h"
#include "source/physics/core/solver/host/xbox2/private_contactjacobian.hpp"

namespace rw {
namespace physics {

/**
  \brief Writes a ContactSpy for every contact jacobian with a spied body (SPY_BODY in its flag)
  and a positive normal impulse: the bodies and tag, the normal and friction stress (the impulse
  along the constraint rows, times the summed inverse masses) and the contact frame, positioned at
  the bodies' contact points averaged with the inverse masses as weights. The records are packed at
  the start of the contact stack (a record is smaller than a jacobian, so no jacobian still to be
  read is overwritten); m_CS_Count counts them.
*/
// 0x83434D70
void Simulation::SpyContactJacobians()
{
    const ContactJacobian *jacobian = static_cast<const ContactJacobian *>(m_CJ_Stack);
    ContactSpy *spy = static_cast<ContactSpy *>(m_CJ_Stack);

    for (unsigned int i = 0; i < m_CT_Count; ++i, ++jacobian)
    {
        if ((jacobian->GetFlag() & SPY_BODY) != 0)
        {
            rw::math::vpu::Vector3 imp = jacobian->GetPosImp();
            if (static_cast<float>(imp.X()) > 0.0f)
            {
                const RigidBody *bodyA = reinterpret_cast<const RigidBody *>(jacobian->GetBodyA());
                const RigidBody *bodyB = reinterpret_cast<const RigidBody *>(jacobian->GetBodyB());
                spy->SetBodyA(jacobian->GetBodyA());
                spy->SetBodyB(jacobian->GetBodyB());
                spy->SetTag(jacobian->GetTag());

                float a_mass = jacobian->GetImA();
                float b_mass = jacobian->GetImB();
                float s_mass = a_mass + b_mass;

                const rw::math::vpu::Matrix33 constraint = jacobian->GetMatC();
                spy->SetNormalStress(constraint.xAxis * imp.X() * rw::math::vpu::VecFloat(s_mass));
                spy->SetFrictionStress((constraint.yAxis * imp.Y() + constraint.zAxis * imp.Z()) * rw::math::vpu::VecFloat(s_mass));

                // The contact points on the bodies at the end of the step, weighted by the
                // inverse masses.
                s_mass = 1.0f / s_mass;
                const rw::math::vpu::Vector3 radiusA = jacobian->GetRadiusA();
                const rw::math::vpu::Vector3 radiusB = jacobian->GetRadiusB();
                const rw::math::vpu::Vector3 pointA = bodyA->GetPosition() + radiusA + rw::math::vpu::Cross(bodyA->GetAngularDisplacement(), radiusA);
                const rw::math::vpu::Vector3 pointB = bodyB->GetPosition() + radiusB + rw::math::vpu::Cross(bodyB->GetAngularDisplacement(), radiusB);
                spy->SetFrame(rw::math::vpu::Matrix44Affine(constraint.xAxis, constraint.yAxis, constraint.zAxis,
                                                            (pointA * rw::math::vpu::VecFloat(a_mass) + pointB * rw::math::vpu::VecFloat(b_mass)) * rw::math::vpu::VecFloat(s_mass)));

                ++spy;
                ++m_CS_Count;
            }
        }
    }
}

} // namespace physics
} // namespace rw
