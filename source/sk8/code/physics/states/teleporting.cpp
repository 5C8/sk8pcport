// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Teleporting: moves the skater to an external reset transform (or lets the skeleton find a place),
/// then hands over to the physics ground state.
#include "teleporting.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/physicsoutput.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/systems/physicstrajectoryselector.h"
#include "physics/systems/physicswipeout.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Creates the state with no teleport pending.
  \param input                The processed physics input.
  \param reckoning            The reckoning.
  \param skateboard           The skateboard.
  \param skeleton             The skeleton.
  \param wipeout              The wipeout detection.
  \param trajectorySelector   The trajectory selector.
  \param physOutConditioners  The physics output conditioners.
*/
// 0x82DC2B28
PhysState_Teleporting::PhysState_Teleporting(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, PhysOutConditioners *physOutConditioners)
    : PhysicsState(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector)
    , mPhysOutConditioners(physOutConditioners)
{
    Reset();
}

/**
  \brief Forgets any reset transform: no teleport ready.
*/
// 0x82DBE950
void PhysState_Teleporting::Reset()
{
    mTeleportReady = false;
    mDataAcquired = false;
}

/**
  \brief Starts the state with no teleport ready.
*/
// 0x82DBE968
void PhysState_Teleporting::Enter()
{
    Reset();
}

/**
  \brief Nothing to tear down when the state ends.
*/
// 0x82DBE980
void PhysState_Teleporting::Exit()
{
}

/**
  \brief Nothing external to reset.
*/
// 0x82DBE988
void PhysState_Teleporting::ResetExternals()
{
}

/**
  \brief Takes the external reset transform when one is given; otherwise lets the skeleton find a place.
*/
// 0x82DC2C08
void PhysState_Teleporting::Update()
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    if (processedPhysIn->mExternalPlayerResetActive)
    {
        mDataAcquired = true;
        mResetTransform = processedPhysIn->mExternalPlayerReset.mTransform;
        mTeleportReady = true;
    }
    else
    {
        GetSkeleton()->TeleportSomewhereAppropriate();
    }
}

/**
  \brief Predicts the deck as the base state does.
  \return The predicted deck transform.
*/
// 0x82DC2C90
rw::math::vpu::Matrix44Affine PhysState_Teleporting::PredictFutureOfDeck() const
{
    return PhysicsState::PredictFutureOfDeck();
}

/**
  \brief Nothing to do after the physics step.
*/
// 0x82DBE990
void PhysState_Teleporting::UpdatePostPhysics()
{
}

/**
  \brief Once the reset transform is known: the teleport is finished (on to the physics ground state) and the
         board teleports there.
  \param physOut_outArg  The output to fill.
*/
// 0x82DC2CD0
void PhysState_Teleporting::FillPhysOut(PhysOut *physOut_outArg) const
{
    if (mTeleportReady)
    {
        physOut_outArg->GetState()->SetIsTeleportFinished(true);
        physOut_outArg->GetState()->SetTeleportExitState(PHYSICS_STATE_PHYSICS_GROUND);
        SK8_MOD_offboard(::Mods::OffBoard::TeleportExitOffBoard(GetProcessedPhysIn(), mResetTransform);)  // MOD(offboard) H49: retail 0x82D43280 exit 500 for an off-board marker (the spawn dismount, glue/session_marker.cpp)
        physOut_outArg->GetSkateboardMotion()->SetDidTeleport(true);
        physOut_outArg->GetSkateboardMotion()->SetTeleportTransform(mResetTransform);
    }
}

/// Checksums one value of the state and logs it under its name.
#define TELEPORTING_SYNC_VALUE(name, value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, name, value))

/**
  \brief Logs the state for network synchronization checks.
  \param log  The sync log.
*/
// 0x82DCABC8
void PhysState_Teleporting::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "PhysState_Teleporting", TableSyncToken::PUSH));

    // The ready bit is checksummed as an int and logged as a bool.
    const int teleportReady = mTeleportReady;
    DoCRC(log, teleportReady);
    log.AddToken(MakeValueToken(log, "mTeleportReady", static_cast<bool>(mTeleportReady)));
    TELEPORTING_SYNC_VALUE("mDataAcquired", static_cast<bool>(mDataAcquired));
    if (mTeleportReady)
    {
        TELEPORTING_SYNC_VALUE("mResetTransform", mResetTransform);
    }

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef TELEPORTING_SYNC_VALUE

} // namespace Physics
} // namespace Sk8
