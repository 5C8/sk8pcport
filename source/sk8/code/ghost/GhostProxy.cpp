// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::GhostProxy: the command proxy of a ghost skater, which mirrors a player's commands to the
/// ghost and passes the ghost's contacts back to the player's physics.

#include "ghostproxy.h"

#include "entity/SkaterManager.h"
#include "sim/sim.h"
#include "sim/simcontroller.h"

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

namespace Sk8 {

// kGhostPlayerIndex: ghost.h.






// 0x82A60518
GhostProxy::GhostProxy(SimController *simController, int simPlayerIndex)
: mSimController(simController), mSimPlayerIndex(simPlayerIndex), mLastState(Ghost::State_InSync)
{
    XCORE_ASSERT(mSimController);
}

/// Sends the contacts the ghost's phantoms had this tick to the ghost's and the player's physics
/// bodies, then clears them.
// 0x82A66600
void GhostProxy::Tick()
{
    CheckGhostState();
    const Ghost *ghost = SimulationSingleton::Get().GetSkaterManager().GetGhost();
    if (ghost != NULL)
    {
        if (ghost->GetSkateboardContacts().mCount != 0)
        {
            mSimController->DoGhostCommand(Command(CommandID_PhysicsSkateboard_Ghost, ghost->GetSkateboardContacts()));
            mSimController->DoCommand(Command(CommandID_PhysicsSkateboard_0 + mSimPlayerIndex, ghost->GetSkateboardContacts()));
        }
        if (ghost->GetSkeletonContacts().mCount != 0)
        {
            mSimController->DoGhostCommand(Command(CommandID_PhysicsSkeleton_Ghost, ghost->GetSkeletonContacts()));
            mSimController->DoCommand(Command(CommandID_PhysicsSkeleton_0 + mSimPlayerIndex, ghost->GetSkeletonContacts()));
        }
        ghost->ClearContacts();
    }
}










/// When the ghost falls out of sync (or waits for it), respawns it where the ghost is.
// 0x82A63E00
void GhostProxy::CheckGhostState()
{
    const Ghost *ghost = SimulationSingleton::Get().GetSkaterManager().GetGhost();
    if (ghost != NULL)
    {
        const Ghost::State state = ghost->GetState();
        if (mLastState != state)
        {
            mLastState = state;
            if (state == Ghost::State_OutOfSync || state == Ghost::State_WaitingForSync)
            {


                XCORE_SPAM("Ghost: Resyncing Ghost\n");
                PlayerSpawnData spawnData;
                spawnData.mPlayerIndex = mSimPlayerIndex;
                spawnData.mWhere = ghost->GetTransform();
                DoCommand(Command(CommandID_SkaterManager, spawnData));
            }
        }
    }
}




/// Runs a player's command and mirrors it to the ghost: input goes to the ghost's input, the skater
/// manager commands are re-addressed to the ghost's player index (a spawn becomes a ghost spawn).
// 0x82A66868
void GhostProxy::DoCommand(const Command &command)
{
    mSimController->DoCommand(command);
    switch (command.GetType())
    {
        case PlayerSpawnData::DATA_TYPE:
        {



            XCORE_ASSERT(command.GetReceiverID() == CommandID_SkaterManager);
            PlayerSpawnData spawnData;
            command.GetData(spawnData);
            GhostSpawnData ghostSpawnData;
            ghostSpawnData.mSimPlayerIndex = spawnData.mPlayerIndex;
            ghostSpawnData.mWhere = spawnData.mWhere;
            mSimController->DoGhostCommand(Command(CommandID_SkaterManager, ghostSpawnData));
            break;
        }

        case PlayerUnSpawnData::DATA_TYPE:
        {


            XCORE_ASSERT(command.GetReceiverID() == CommandID_SkaterManager);
            PlayerUnSpawnData data;
            command.GetData(data);
            data.mPlayerIndex = kGhostPlayerIndex;
            mSimController->DoGhostCommand(Command(CommandID_SkaterManager, data));
            break;
        }

        case PlayerInputData::DATA_TYPE:
            mSimController->DoGhostCommand(Command(CommandID_GameInput_Ghost, PlayerInputData::DATA_TYPE, command.GetDataPtr(), command.GetDataSize()));
            break;

        case PlayerInputGainFocusData::DATA_TYPE:
        {
            PlayerInputGainFocusData data;
            mSimController->DoGhostCommand(Command(CommandID_GameInput_Ghost, data));
            break;
        }

        case PlayerTeleportData::DATA_TYPE:
        {


            XCORE_ASSERT(command.GetReceiverID() == CommandID_SkaterManager);
            PlayerTeleportData data;
            command.GetData(data);
            data.mPlayerIndex = kGhostPlayerIndex;
            mSimController->DoGhostCommand(Command(CommandID_SkaterManager, data));
            break;
        }

        case PlayerWipeoutData::DATA_TYPE:
        {

            XCORE_ASSERT(command.GetReceiverID() == CommandID_SkaterManager);
            PlayerWipeoutData data;
            command.GetData(data);
            data.mPlayerIndex = kGhostPlayerIndex;
            mSimController->DoGhostCommand(Command(CommandID_SkaterManager, data));
            break;
        }

        case PlayerPinData::DATA_TYPE:
        {

            XCORE_ASSERT(command.GetReceiverID() == CommandID_SkaterManager);
            PlayerPinData data;
            command.GetData(data);
            data.mPlayerIndex = kGhostPlayerIndex;
            mSimController->DoGhostCommand(Command(CommandID_SkaterManager, data));
            break;
        }

        case PlayerSetTransformData::DATA_TYPE:
        {

            XCORE_ASSERT(command.GetReceiverID() == CommandID_SkaterManager);
            PlayerSetTransformData data;
            command.GetData(data);
            data.mPlayerIndex = kGhostPlayerIndex;
            mSimController->DoGhostCommand(Command(CommandID_SkaterManager, data));
            break;
        }

        default:
            break;
    }
}

} // namespace Sk8
