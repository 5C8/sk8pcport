// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutModule_Camera: copies each updated skater's wiping-out state into the actor's camera player data.

#include "camera.h"

#include "camera/controllers/game/shotparameterdefinitions.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_state.h"
#include "sim/sim.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Tells the camera which of the skaters this update covers are wiping out.
  \param updateMask  The simulation flags of the actors to update.
*/
// 0x82D5F300
#line 18
void PhysOutModule_Camera::Update(Sk8::SimulationFlags updateMask)
{
    // Skaters whose actor flags have none of the update mask are left alone.
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();

    for (unsigned int i = 0; i < skaterManager.GetCount(); ++i)
    {
        Actor *actor = skaterManager.GetActor(i);

        if (actor->GetFlags() & updateMask)
        {
            Camera::CamPlayerData &camPlayerData = actor->ProvideCamPlayerDataForOutputModule();
            const PhysOut *physOut = actor->GetPhysOut();

            camPlayerData.mIsWipingOut = GetPhysOutVar(physOut, State, IsWipingOut);
        }
    }
}

} // namespace Physics
} // namespace Sk8
