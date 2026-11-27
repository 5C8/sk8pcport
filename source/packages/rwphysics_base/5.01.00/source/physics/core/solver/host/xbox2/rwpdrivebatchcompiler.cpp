// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The drive batch compiler of the Xbox 360 solver: builds the drive jacobian stack from the active
/// drives.
///
/// RenderWare Physics 5.01 (no reference source covers this file).

#include "private_drivejacobian.hpp"
#include "rw/physics/drivemethods.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/simulation.h"

namespace rw {
namespace physics {

/**
  \brief Resets the drive and drive spy counts, then builds one DriveJacobian on m_DJ_Stack for
  each active drive with at least one active body, over the time step.
*/
// 0x83438810
void Simulation::DriveBatchBuild()
{
    const unsigned int activeDriveCount = m_ActiveDR_Count;
    m_DS_Count = 0;
    m_DR_Count = 0;

    if (activeDriveCount != 0)
    {
        DriveJacobian *const jacobians = static_cast<DriveJacobian *>(m_DJ_Stack);
        Drive *drive = m_ActiveDR_Anchor->GetRight();
        do
        {
            if (((drive->GetParent()->GetState() | drive->GetChild()->GetState()) & ACTIVE_BODY) != 0)
            {
                jacobians[m_DR_Count++].Build(*drive, m_TimeStep);
            }

            drive = drive->GetRight();
        }
        while (drive != m_ActiveDR_Anchor);
    }
}

} // namespace physics
} // namespace rw
