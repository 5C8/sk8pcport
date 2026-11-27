// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Ghost: the ghost skater of an online game, its sync check against the simulation and its
/// collision rules for the other skaters.

#include "ghost.h"

#include "generated/attribsys/classes/challenges.h"
#include "net/NetUtil.h"
#include "phantom.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/phystypes.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/skeleton/physicsskeletonbody.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "sim/sim.h"

namespace Sk8 {

SyncLog::SyncLevel kGhostSyncLevel = SyncLog::SL_High;
const char *kGhostStateNames[5] = { "State_InSync", "State_OutOfSync", "State_WaitingForWipeOut", "State_WipingOut", "State_WaitingForSync" };



















/// Logs an actor for the sync check: the tick, then the actor's own log (Actor's, also for a ghost,
/// whose GetSyncLog override logs nothing).
// 0x82A64960
void DoSyncChecking(SyncLog &log, const Actor *actor, unsigned int tick)
{
    XCORE_ASSERT(log.GetSyncScope() == SyncLog::SS_Entity);
    PROFILE_FUNCTION();
    DoCRC(log, tick);
    log.AddToken(MakeValueToken(log, "Tick", tick));
    actor->Actor::GetSyncLog(log);
}















/// The physics body of an actor's skateboard.
// 0x82A61B60
const Physics::Body *GetSkateboard(const Actor *actor)
{
    return UCOM::QueryInterface<Physics::IPhysical>(actor)->GetSkateboard()->GetSkateboardBody();
}



/// The physics body of an actor's skeleton.
// 0x82A61BD8
const Physics::Body *GetSkeleton(const Actor *actor)
{
    return UCOM::QueryInterface<Physics::IPhysical>(actor)->GetSkeleton()->GetSkeletonBody();
}




/// Whether an actor is wiping out.
// 0x82A5F140
bool IsWipingOut(const Actor *actor)
{
    return GetPhysOutVar(actor->GetPhysOut(), State, IsWipingOut);
}

static cVarFloatRef kActorIdleTime("Ghost", "kActorIdleTime", "Idle Actor Time (s)", 5.0f, 0.1f, 1000.0f, NULL);
static cVarFloatRef kActorIdleVelocity("Ghost", "kActorIdleVelocity", "Idle Actor Velocity m/s", 0.65f, 0.1f, 10.0f, NULL);
static cVarBoolRef kEnableActorIdleCollisionDisable("Ghost", "kEnableActorIdleCollisionDisable", "Enable Idle Collision Disabling", true, NULL);
static inline bool IsIdleTime(float idleTime) { return idleTime >= kActorIdleTime; }  // reconstruction, see UpdateActorInfo

/// Whether an actor is idle this tick: its skateboard slower than kActorIdleVelocity and not wiping out.
// 0x82A601D8
bool IsActorIdle(const Actor *actor)
{
    return fabsf(GetPhysOutVar(actor->GetPhysOut(), SkateboardMotion, SkateboardSurfaceSpeed)) <= kActorIdleVelocity
        && !IsWipingOut(actor);
}


/// Whether an actor is teleporting.
// 0x82A5F188
bool IsActorTeleporting(const Actor *actor)
{
    return GetPhysOutVar(actor->GetPhysOut(), State, PhysicsState) == Physics::PHYSICS_STATE_TELEPORTING;
}

/// Whether the ghost does not collide at all: in the online challenges where the skaters race or
/// compete on the same spot (S.K.A.T.E., Own the Spot, Spot Race, Death Race).
// 0x82A60290
bool AreCollisionsDisabled()
{
    const BE::CommonBackEnd::GameInfo &gameInfo = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo();
    if (gameInfo.gameMode != BE::CommonBackEnd::GM_OnlineChallenge)
        return false;
    Attrib::Gen::challenges challenge(gameInfo.challengeKey, 0);
    XCORE_ASSERT(challenge.IsValid());
    switch (Net::GetNetChallengeType(challenge.ChallengeType()))
    {
        case Net::Challenge_SKATE:
        case Net::Challenge_OwnTheSpot:
        case Net::Challenge_SpotRace:
        case Net::Challenge_DeathRace:
            return true;
        default:
            return false;
    }
}







// 0x82A603E0
Ghost::ActorInfo::ActorInfo()
: ignoredSkateboard(NULL), ignoredSkeleton(NULL), idleTime(kActorIdleTime), collisionFreeTime(0.0f), inCollision(false),
  isCollideable(false)
{
}

/// Creates the ghost of a simulated player, with its phantoms unless the game mode disables collisions.
// 0x82A67810
Ghost::Ghost(unsigned int simPlayerID, const rw::math::vpu::Matrix44Affine &pos)
: Actor(pos, kGhostPlayerIndex, FLAG_Visual),
  mSpawnedTick(TheSimulation::Get().GetVisualGameTick()),
  mSimPlayerID(simPlayerID),
  mState(State_InSync),
  mStateName("Ghost State: "),
  mCollisionsDisabled(AreCollisionsDisabled())
{
    ClearContacts();
    if (!mCollisionsDisabled)
    {


        XCORE_SPAM("Ghost: Collisions are ENABLED\n");
        CreatePhantoms();
    }
    else
    {
        XCORE_SPAM("Ghost: Collisions are DISABLED\n");
    }
}


// 0x82A664B0
Ghost::~Ghost()
{
    eastl::for_each(mPhantoms.begin(), mPhantoms.end(), xcore::DeleteItem());
    mPhantoms.clear();
}

/// Before a tick: on a simulation tick, clears the contacts and updates the collision info of every
/// player (resets that of an empty slot); on a visual tick, updates the ghost's own.
// 0x82A63C60
void Ghost::PreSim(SimulationFlags updateMask)
{
    if (updateMask & FLAG_Simulation)
    {
        ClearContacts();
        const SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
        for (int playerIndex = 0; playerIndex < kGhostPlayerIndex; ++playerIndex)
        {
            const Actor *actor = skaterManager.FindByIndex(playerIndex);
            if (actor != NULL)
                UpdateActorInfo(actor, false);
            else
                mActorInfo[playerIndex] = ActorInfo();
        }
    }
    if (updateMask & FLAG_Visual)
        UpdateActorInfo(this, false);
}






/// Updates an actor's idle time and collision state. An actor idle for kActorIdleTime (or teleporting)
/// stops colliding with the ghost; when it moves again it collides again, unless it is still touching
/// the ghost, in which case it stays idle. A wiping-out actor's skateboard (or any, with
/// ignoreSkateboard) is ignored.
// 0x82A61C50
void Ghost::UpdateActorInfo(const Actor *actor, bool ignoreSkateboard)
{
    ActorInfo &info = mActorInfo[actor->GetPlayerID()];
    // IsIdleTime: not in the binary (always inlined); both idle tests are bool return values there.

    const bool wasIdle = IsIdleTime(info.idleTime);
    info.idleTime = IsActorIdle(actor) ? info.idleTime + kUpdateTime : 0.0f;
    info.idleTime += IsActorTeleporting(actor) ? kActorIdleTime : 0.0f;
    const bool isIdle = IsIdleTime(info.idleTime);

    info.ignoredSkateboard = (IsWipingOut(actor) || ignoreSkateboard) ? GetSkateboard(actor) : NULL;

    if (wasIdle == isIdle)
    {
        info.inCollision = false;
        info.isCollideable = !isIdle;
    }
    else if (!wasIdle)
    {
        info.isCollideable = false;
        info.inCollision = false;
    }
    else if (info.inCollision)
    {
        // Woke up inside the ghost: stay idle until it has moved off.
        info.idleTime = kActorIdleTime;
        info.isCollideable = false;
        info.inCollision = false;
    }
    else
    {
        info.inCollision = false;
        info.isCollideable = true;
    }
}




/// Whether the ghost collides with an actor: itself, a collideable actor, or any actor when
/// collisions are disabled (binary behaviour: IsBodyIgnored ignores everything then anyway).
// 0x82A5F1F0
bool Ghost::IsActorCollideable(const Actor *actor) const
{
    if (actor == this)
        return true;
    return mActorInfo[actor->GetPlayerID()].isCollideable || mCollisionsDisabled;
}



/// After the ghost's tick: logs it for the sync check against the simulation's same tick.
// 0x82A67A60
void Ghost::OnGhostSimulate(unsigned int ghostTick)
{
    PROFILE_FUNCTION();
    UpateState();

    Net::Ptr<SyncLog> log(new ("OnGhostSimulate") SyncLog(kGhostSyncLevel, SyncLog::SS_Entity));
    DoSyncChecking(*log, this, ghostTick);
    mSyncLog.insert(eastl::make_pair(ghostTick, log));
}





/// After the simulation's tick: compares the simulated actor's log with the ghost's log of the same
/// tick (dumping both and asserting when they first differ), then updates the phantoms.
// 0x82A65A28
void Ghost::OnSimulate(unsigned int simTick, const Actor *simActor)
{
    PROFILE_FUNCTION();
    if (simActor != NULL)
    {
        SyncLogMap::iterator it = mSyncLog.find(simTick);


        XCORE_ASSERT(it != mSyncLog.end());
        const SyncLog &ghostLog = *it->second;
        SyncLog simSyncLog(kGhostSyncLevel, SyncLog::SS_Entity);
        DoSyncChecking(simSyncLog, simActor, simTick);
        if (ghostLog.GetCheckSum() != simSyncLog.GetCheckSum())
        {
            if (mState == State_InSync)
            {
                mState = State_OutOfSync;




                XCORE_SPAM("*** Ghost and Sim Actor went OUT-OF-SYNC on frame %d! ***\n", simTick);
                char filename[256];
                rw::core::stdc::Snprintf(filename, sizeof(filename), "d:\\syncerror-frame%d_sim.log", simTick);
                simSyncLog.PrintToFile(filename);
                rw::core::stdc::Snprintf(filename, sizeof(filename), "d:\\syncerror-frame%d_viz.log", simTick);
                ghostLog.PrintToFile(filename);




                XCORE_ASSERT_MSG(false, "The Ghost went out of Sync! Check sync logs and let Jeff know!\n");
            }
        }
        else if (mState == State_WaitingForSync || mState == State_OutOfSync)
        {
            mState = State_InSync;
        }

        mSyncLog.erase(it);
    }






    {
        PROFILE_SCOPE(Phantoms);
        eastl::for_each(mPhantoms.begin(), mPhantoms.end(), eastl::mem_fun(&Phantom::Update));
    }
}

/// Phantom collision filter (marks the body's actor in collision): ignores the ghost's own sim actor,
/// its actor's ignored bodies and, with idle collision disabling, all unless both are collideable.
// 0x82A60428
bool Ghost::IsBodyIgnored(const Physics::Body *body)
{
    const int playerID = body->GetOwnerEntity()->GetPlayerID();
    if (playerID == mSimPlayerID)
        return true;

    ActorInfo &info = mActorInfo[playerID];
    info.inCollision = true;
    if (body == info.ignoredSkateboard || body == info.ignoredSkeleton)
        return true;
    if (!kEnableActorIdleCollisionDisable || (info.isCollideable && mActorInfo[kGhostPlayerIndex].isCollideable))
        return false;
    return true;
}






















/// Creates the skeleton and skateboard phantoms.
// 0x82A672F8
void Ghost::CreatePhantoms()
{
    // Debug switches (no code changes them).
    static bool sCreateSkeleton = true;
    static bool sCreateSkateboard = true;

    Phantom *phantom;
    if (sCreateSkeleton)
    {
        phantom = new (kMemCategory_Physics, "Phantom", EA::Allocator::MEM_PERM) PhantomSkeleton(this);
        phantom->Init();
        mPhantoms.push_back(phantom);
    }
    if (sCreateSkateboard)
    {
        phantom = new (kMemCategory_Physics, "Phantom", EA::Allocator::MEM_PERM) PhantomSkateboard(this);
        phantom->Init();
        mPhantoms.push_back(phantom);
    }
}


/// Advances the sync state: a wipeout that is over makes the ghost wait for sync. Then shows the
/// state in the debug string.
// 0x82A5F2A8
void Ghost::UpateState()
{
    switch (mState)
    {
        case State_InSync:
        case State_WaitingForWipeOut:
            // Binary: the physics output is fetched here and its result not used; kept.
            GetPhysOut();
            break;
        case State_WipingOut:
            if (GetPhysOutVar(GetPhysOut(), Skeleton, IsWipeoutOver))
                mState = State_WaitingForSync;
            break;
    }
    mStateName.SetValue(kGhostStateNames[mState]);
}

} // namespace Sk8
