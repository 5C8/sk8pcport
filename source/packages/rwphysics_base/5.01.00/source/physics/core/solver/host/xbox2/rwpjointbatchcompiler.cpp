// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The joint batch compiler of the Xbox 360 solver: builds the joint jacobian stack from the active
/// joints.
///
/// RenderWare Physics 5.01 (no reference source covers the Xbox 360 solver).

#include "private_jointjacobian.hpp"
#include "rw/physics/jointmethods.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/simulation.h"

namespace rw {
namespace physics {

/**
  \brief Resets the joint and joint spy counts, then builds one JointJacobian on m_JJ_Stack for
  each active joint with at least one active body.
*/
// 0x834388A8
void Simulation::JointBatchBuild()
{
    const unsigned int activeJointCount = m_ActiveJT_Count;
    m_JS_Count = 0;
    m_JT_Count = 0;

    if (activeJointCount != 0)
    {
        JointJacobian *const jacobians = static_cast<JointJacobian *>(m_JJ_Stack);
        Joint *joint = m_ActiveJT_Anchor->GetRight();
        do
        {
            if (((joint->GetParent()->GetState() | joint->GetChild()->GetState()) & ACTIVE_BODY) != 0)
            {
                jacobians[m_JT_Count++].Build(*joint);
            }

            joint = joint->GetRight();
        }
        while (joint != m_ActiveJT_Anchor);
    }
}

} // namespace physics
} // namespace rw
