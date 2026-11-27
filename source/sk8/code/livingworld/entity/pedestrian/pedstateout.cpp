// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::PedStateOut: the state a pedestrian reports to the audio code, and the pedestrian's id, type,
/// velocity, audio characteristics and AI state behind it.
#include "pedstateout.h"

#include "Pedestrian.h"
#include "entity/aigraph.h"
#include "generated/attribsys/classes/livingworld_entities.h"
#include "state/StateState.h"
#include "state/statehierarchicalcontroller.h"

namespace Sk8 {

/**
  \brief Constructs the state of a pedestrian: moving, no foot down, no audio state yet.
  \param pPed  The pedestrian.
*/
// 0x82B238C0
PedStateOut::PedStateOut(Pedestrian *pPed)
    : pPedestrian(pPed)
    , bIsStopped(false)
    , bLeftFootDown(false)
    , bRightFootDown(false)
    , eState(Audio::ePedestrianAudioState_Max)
    , mbWasPlayerCollision(false)
{
}

/**
  \brief The pedestrian's living world id.
*/
// 0x82B238F0
const LivingWorld::tEntityLivingWorldID &PedStateOut::GetEntityID() const
{
    return pPedestrian->GetID();
}

/**
  \brief The pedestrian's living world entity type.
*/
// 0x82B23900
LivingWorld::eBaseEntityType PedStateOut::GetEntityType() const
{
    return pPedestrian->GetEntityType();
}

/**
  \brief The pedestrian's velocity.
*/
// 0x82B23918
rw::math::vpu::Vector3 PedStateOut::GetVelocity() const
{
    return pPedestrian->GetVelocity();
}

/**
  \brief The name of the pedestrian's current AI state.
  \return  NULL without an AI graph or a current state.
*/
// 0x82B2AEC8
const char *PedStateOut::GetAIStateName() const
{
    AIGraph *pAIGraph = pPedestrian->GetAIGraph();
    if (pAIGraph != NULL)
    {
        const StateGraph::State *pState = pAIGraph->GetHierarchicalController()->GetCurrentState();
        if (pState != NULL)
        {
            return pState->GetName();
        }
    }
    return NULL;
}

/**
  \brief The collection key of the audio characteristics the pedestrian's livingworld_entities collection
         names.
*/
// 0x82B2AF50
unsigned __int64 PedStateOut::GetPedestrianKey() const
{
    Attrib::Gen::livingworld_entities pedestrians(pPedestrian->GetEntityKey(), 0);
    return pedestrians.Audio_Characteristics().GetCollectionKey();
}

} // namespace Sk8
