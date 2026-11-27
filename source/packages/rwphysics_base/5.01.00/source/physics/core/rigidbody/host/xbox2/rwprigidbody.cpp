// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The rigid body's end-of-step update (Xbox 360): integration of the solved displacements into the
/// position and orientation, drag and displacement limits, and the cool-down count that freezes a
/// body at rest.

#include "rw/physics/inertia.h"
#include "rw/physics/rigidbodymethods.h"
#include "source/physics/core/solver/host/xbox2/private_reactionforces.hpp"
#include "source/physics/core/types/private_quaternion.hpp"
#include <new>     // fin6: the unit's .rdata has <new>'s "bad allocation" right after the rwp_ constants
namespace rw {
namespace physics {

/**
  \brief Integrates the body over one step: the displacements from the solver (reaction forces) and
  the force and torque accumulators move the centre of mass and rotate the orientation; the body
  axes and world inverse inertia are recomputed; the new displacements get the inertia's drag and
  are clamped to its maximum displacements. The step's kinetic energy measure decides the cool-down
  count (a body below the simulation's freezing energy for long enough is frozen). Finally the
  reaction forces and the force accumulators are reset for the next step.
*/
// 0x834381A0
void RigidBody::DynamicUpdate()
{
    // On this platform the reaction forces id is the address of the body's ReactionForces.
    ReactionForces *reactionForces = reinterpret_cast<ReactionForces *>(m_Id);
    Quaternion &orientation = reinterpret_cast<Quaternion &>(m_qt);

    // The displacements of this step: the current ones, the accumulated forces and the solver's.
    rw::math::vpu::Vector3 linear = rw::math::vpu::Vector3(RWP_SLOT(m_dsp)) + rw::math::vpu::Vector3(RWP_SLOT(m_force))
        + reactionForces->GetLinearDisplacement();
    rw::math::vpu::Vector3 angular = rw::math::vpu::Vector3(RWP_SLOT(m_omega)) + rw::math::vpu::Vector3(RWP_SLOT(m_torque))
        + reactionForces->GetAngularDisplacement();

    // The position and orientation also take the solver's position corrections.
    m_com = rw::math::fpu::Vector3(rw::math::vpu::Vector3(RWP_SLOT(m_com)) + reactionForces->GetLinearCorrection() + linear);
    orientation.Rotate(angular + reactionForces->GetAngularCorrection());

    const rw::math::vpu::Matrix33 mat = orientation.NormaliseToMatrix();
    m_ri = rw::math::fpu::Vector3(mat.xAxis);
    m_up = rw::math::fpu::Vector3(mat.yAxis);
    m_at = rw::math::fpu::Vector3(mat.zAxis);
    InertiaUpdate();

    // Drag, then the limits on the displacement per step.
    const Inertia *inertia = m_inertia;
    angular = angular * rw::math::vpu::VecFloat(1.0f - inertia->GetAngularDrag());
    linear = linear * rw::math::vpu::VecFloat(1.0f - inertia->GetLinearDrag());

    const float maxAngularSquared = inertia->GetMaxAngularDisplacement() * inertia->GetMaxAngularDisplacement();
    const float maxLinear = inertia->GetMaxLinearDisplacement();
    float angularSquared = rw::math::vpu::Dot(angular, angular);
    float linearSquared = rw::math::vpu::Dot(linear, linear);

    if (angularSquared > maxAngularSquared)
    {
        angular = angular * rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(maxAngularSquared / angularSquared));
        angularSquared = maxAngularSquared;
    }

    if (linearSquared > maxLinear * maxLinear)
    {
        linear = linear * rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(maxLinear * maxLinear / linearSquared));
        linearSquared = maxLinear * maxLinear;
    }

    // Kinetic energy measure: the rotational part with the spherical inertia, the linear part as is.
    const Simulation *simulation = m_stasis;
    const float energy = inertia->GetSphericalInertia() * m_invm * angularSquared + linearSquared;

    if (energy < simulation->GetFreezingEnergy())
    {
        // Count the steps the energy does not grow, up to the simulation's cool-down.
        if (energy <= m_kine)
        {
            ++m_cool;
        }
        if (m_cool > simulation->GetCoolDown())
        {
            m_cool = simulation->GetCoolDown();
        }
    }
    else
    {
        m_cool = 0;
    }
    m_kine = energy;

    RWP_SLOT(m_dsp) = __vsel(RWP_SLOT(m_dsp), linear.mV, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
    RWP_SLOT(m_omega) = __vsel(RWP_SLOT(m_omega), angular.mV, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
    reactionForces->Reset();
    ResetForces();
}

} // namespace physics
} // namespace rw
