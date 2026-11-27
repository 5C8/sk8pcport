// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The drive spy of the Xbox 360 solver: turns the solved drive jacobians into DriveSpy records
/// (stresses and distances to the key frame) for the spy interface.
///
/// RenderWare Physics 5.01 (no reference source covers this file).

#include "private_drivejacobian.hpp"
#include "rw/math/fpu/vector4_operation.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/scalar.h"
#include "rw/physics/driveframes.h"
#include "rw/physics/drivemethods.h"
#include "rw/physics/drivespymethods.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/simulation.h"

namespace rw {
namespace physics {

/**
  \brief Writes one DriveSpy record for each spied drive jacobian (non-zero flag) of the m_DR_Count
  on m_DJ_Stack and counts them in m_DS_Count.

  The records are packed from the start of m_DJ_Stack, over the jacobians already read. Each holds
  the linear stress (the positional impulse through the constraint rows, scaled by the inverse
  masses), the angular stress (the impulses through the inverse inertia rows), the distance between
  the two drive frame positions in world space, one minus the absolute cosine between the two frame
  orientations, and the drive and its tag. With bit 0 of the flag set, the parent body's terms
  (inverse mass, IRBC and IBT rows) are added too.
*/
// 0x83433D18
void Simulation::SpyDriveJacobians()
{
    const DriveJacobian *const jacobians = static_cast<const DriveJacobian *>(m_DJ_Stack);
    DriveSpy *spy = static_cast<DriveSpy *>(m_DJ_Stack);

    for (unsigned int index = 0; index < m_DR_Count; ++index)
    {
        const DriveJacobian &jacobian = jacobians[index];
        const unsigned int flag = jacobian.GetFlag();
        if (flag != 0)
        {
            const Drive *const drive = reinterpret_cast<const Drive *>(jacobian.GetDrive());
            const DriveFrames *const frames = drive->GetFrames();
            const RigidBody *const child = drive->GetChild();
            const RigidBody *const parent = drive->GetParent();

            // The drive frames in world space.
            const rw::math::vpu::Quaternion childOrientation = child->GetQuaternion() * frames->GetChildOrientation();
            const rw::math::vpu::Quaternion parentOrientation = parent->GetQuaternion() * frames->GetParentOrientation();
            const rw::math::vpu::Vector3 childPosition = TransformPoint(frames->GetChildPosition(), child->GetTransform());
            const rw::math::vpu::Vector3 parentPosition = TransformPoint(frames->GetParentPosition(), parent->GetTransform());

            // The cosine of half the angle between the frames: their four-element dot product.
            const float cosine = rw::math::fpu::Dot(reinterpret_cast<const rw::math::fpu::Vector4Template<float> &>(childOrientation),
                                                    reinterpret_cast<const rw::math::fpu::Vector4Template<float> &>(parentOrientation));
            const rw::math::vpu::VecFloat linearDistance = Magnitude(parentPosition - childPosition);
            const rw::math::vpu::VecFloat angularDistance(1.0f - static_cast<float>(rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(cosine * cosine))));

            const rw::math::vpu::Vector3 positionImpulse = jacobian.GetPosImp();
            const rw::math::vpu::Vector3 angularImpulse = jacobian.GetAngImp();
            const rw::math::vpu::Vector3 linearImpulse = positionImpulse * jacobian.GetMatC();
            rw::math::vpu::Vector3 linearStress = linearImpulse * rw::math::vpu::VecFloat(jacobian.GetImA());
            rw::math::vpu::Vector3 angularStress = positionImpulse * jacobian.GetMatIRAC() + angularImpulse * jacobian.GetMatIAT();
            if ((flag & 1) != 0)
            {
                linearStress += linearImpulse * rw::math::vpu::VecFloat(jacobian.GetImB());
                angularStress += positionImpulse * jacobian.GetMatIRBC() + angularImpulse * jacobian.GetMatIBT();
            }

            spy->SetLinearDistanceToKey(linearDistance);
            spy->SetAngularDistanceToKey(angularDistance);
            spy->SetLinearStress(linearStress);
            spy->SetAngularStress(angularStress);
            spy->SetDrive(jacobian.GetDrive());
            spy->SetTag(drive->GetTag());
            ++spy;
            ++m_DS_Count;
        }
    }
}

} // namespace physics
} // namespace rw
