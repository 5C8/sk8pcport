// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The joint spy of the Xbox 360 solver: after the solve, the joint records (JointSpy) of the spied
/// joints, written over the start of the joint jacobian stack.
///
/// RenderWare Physics 5.01 (no reference source covers the Xbox 360 solver).

#include "private_jointjacobian.hpp"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/physics/jointmethods.h"
#include "rw/physics/jointspymethods.h"
#include "rw/physics/simulation.h"

namespace rw {
namespace physics {

/**
  \brief Writes one JointSpy record for each spied joint jacobian (non-zero flag) of the m_JT_Count
  on m_JJ_Stack and counts them in m_JS_Count.

  The records are packed from the start of m_JJ_Stack, over the jacobians already read. Each holds
  the linear stress (the positional impulse through the constraint rows, scaled by the sum of the
  inverse masses), the angular stress (the impulses through the inverse inertia rows of both
  bodies), and the joint and its tag.
*/
// 0x834328B0
void Simulation::SpyJointJacobians()
{
    const JointJacobian *const jacobians = static_cast<const JointJacobian *>(m_JJ_Stack);
    JointSpy *spy = static_cast<JointSpy *>(m_JJ_Stack);

    for (unsigned int index = 0; index < m_JT_Count; ++index)
    {
        const JointJacobian &jacobian = jacobians[index];
        if (jacobian.GetFlag() != 0)
        {
            const rw::math::vpu::Vector3 positionImpulse = jacobian.GetPosImp();
            const rw::math::vpu::Vector3 angularImpulse = jacobian.GetAngImp();

            spy->SetLinearStress(positionImpulse * jacobian.GetMatC() * rw::math::vpu::VecFloat(jacobian.GetImB() + jacobian.GetImA()));
            spy->SetAngularStress(positionImpulse * jacobian.GetMatIRAC() + angularImpulse * jacobian.GetMatIAT()
                                  + positionImpulse * jacobian.GetMatIRBC() + angularImpulse * jacobian.GetMatIBT());
            spy->SetJoint(jacobian.GetJoint());
            spy->SetTag(reinterpret_cast<const Joint *>(jacobian.GetJoint())->GetTag());
            ++spy;
            ++m_JS_Count;
        }
    }
}

} // namespace physics
} // namespace rw
