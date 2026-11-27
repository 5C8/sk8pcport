// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::tPedestrianStateStorage: a pedestrian's AI timers, monitored intent packets, plugin timers and
/// their debug drawing.
#include "pedestrianaistate.h"

#include "debug/debugoverlay.h"
#include "scaffold/core/math/math.h"
#include "util/hashname.h"

namespace Sk8 {
namespace LivingWorld {

const char *tPedestrianStateStorage::kTakedownRegistrationName = "ActiveTakedown";
const char *tPedestrianStateStorage::kSpectateRegistrationName = "Spectate";
const char *tPedestrianStateStorage::kSitRegistrationName = "Sit";
const char *tPedestrianStateStorage::kConverseRegistrationName = "Converse";
const char *tPedestrianStateStorage::kSGAlertRegistrationName = "SGAlert";
const char *tPedestrianStateStorage::kSGIntentRegistrationName = "SGIntent";

/**
  \brief Resets the AI state: frees every timer, clears the warning, collision and takedown data, every behaviour
         flag except mbPatrolling, the monitored intents, the conversation role, the plugin overrides and the
         pathing master/slave links. The plugin timers and the conversation style are kept.
*/
// 0x82BBC8C0
#line 18
void tPedestrianStateStorage::Reset()
{
    for (int i = 0; i < eNumSimultaneousTimers; ++i)
    {
        mTimers[i].mTime = 0.0f;
        mTimers[i].type = eTimerType_FREETIMER;
    }

    mWarnState.mOffensiveActionTimeOut = 0.0f;
    mWarnState.mOffensiveActionCount = 0;
    mWarningCount = 0;
    mCollisionCount = 0;
    mEntityCollisionData.mbHasCollided = false;
    mEntityCollisionData.mbColliderIsActor = false;
    mEntityCollisionData.mbColliderIsLocalPlayer = false;
    mTakeDownType = Sk8::Pedestrian::eTakeDownType_NOTAKEDOWN;
    mTakeDownTarget = rw::math::vpu::Vector3(0.0f, 500.0f, 0.0f);
    mShouldWarn = 0;
    mPhotographerTakingPictures = 0;
    mPhotographerReviewingPictures = 0;
    mbChasingSkater = 0;
    mbRespondingToCollisionNearby = 0;
    mOnCellPhone = 0;
    mbBriskWanderer = 0;
    mIsDivingTakedown = 0;
    mbStartChaseTimer = 0;
    mbProChallengeStarted = 0;
    mbDisableHeavyCollision = 0;
    mbSGIsDangerous = 0;
    mIntentMap.clear();
    mConversationRole = eConversationRole_NoConversation;
    mPluginOverrideData.Reset();
    mColliderNearby = -1;
    mHonkingVehicleId = -1;
    mIsMaster_SlavesId = -1;
    mIsSlave_MastersId = -1;
    mSlaveTargetOffset = rw::math::vpu::Vector3(0.0f, 0.0f, -1.0f);
    mLeadPedestrianId = 0;
}

/**
  \brief Sets a timer: the slot already running that timer type, else a free slot.
  \param type   The timer.
  \param value  Its time.
*/
// 0x82B7BBB8
#line 88
void tPedestrianStateStorage::SetTimer(eTimerType type, float value)
{
    for (unsigned int i = 0; i < eNumSimultaneousTimers; ++i)
    {
        if (type == mTimers[i].type)
        {
            mTimers[i].mTime = value;
            return;
        }
    }

    for (unsigned int i = 0; i < eNumSimultaneousTimers; ++i)
    {
        if (mTimers[i].type == eTimerType_FREETIMER)
        {
            mTimers[i].mTime = value;
            mTimers[i].type = type;
            return;
        }
    }

#line 111
    XCORE_ASSERT(0 && "Too Many Simultaneous AI State Timers In Play");
}

/**
  \brief The time of a timer.
  \param type  The timer.
  \return      Its time, 0 when no slot runs it.
*/
// 0x82B7BCA0
#line 115
float tPedestrianStateStorage::GetTimer(eTimerType type)
{
    for (unsigned int i = 0; i < eNumSimultaneousTimers; ++i)
    {
        if (type == mTimers[i].type)
            return mTimers[i].mTime;
    }

    return 0.0f;
}

/**
  \brief Counts the timers down: a timer stops at -0 once it has gone below zero, which frees its slot; the plugin
         timers count down to -30.
  \param dt  Frame time.
*/
// 0x82BADC28
#line 129
void tPedestrianStateStorage::UpdateTimers(float dt)
{
    for (int i = 0; i < eNumSimultaneousTimers; ++i)
    {
        mTimers[i].mTime = Math::Fsel(mTimers[i].mTime, mTimers[i].mTime - dt, -0.0f);
        // -0 compares equal to 0, so a timer that lands exactly on 0 is freed too.
        if (mTimers[i].mTime == -0.0f)
            mTimers[i].type = eTimerType_FREETIMER;
    }

    for (plugintimermap_t::iterator it = mPluginTimerMap.begin(); it != mPluginTimerMap.end(); ++it)
    {
        if (it->second >= -30.0f)
            it->second -= dt;
    }
}

/**
  \brief Draws the hash and packet state of every monitored intent above a position.
  \param pos  Position of the pedestrian.
*/
// 0x82BADD20
#line 167
void tPedestrianStateStorage::DebugDrawIntentMap(const rw::math::vpu::Vector3 &pos)
{
    Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();
    rw::math::vpu::Vector3 textPos = pos + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f);
    const rw::math::vpu::Vector3 lineStep(0.0f, -0.1f, 0.0f);

    for (intentStateMap_t::iterator it = mIntentMap.begin(); it != mIntentMap.end(); ++it)
    {
        textPos += lineStep;
        switch ((*it->second)->GetPacketState())
        {
            case cIntentGenPacket::ePacketState_NotAdded:
                debugOverlay.DrawText3D(textPos, 15.0f, xcore::tRGBA::kGreen, "%u NotAdded", it->first);
                break;
            case cIntentGenPacket::ePacketState_InQueue:
                debugOverlay.DrawText3D(textPos, 15.0f, xcore::tRGBA::kGreen, "%u InQueue", it->first);
                break;
            case cIntentGenPacket::ePacketState_Active:
                debugOverlay.DrawText3D(textPos, 15.0f, xcore::tRGBA::kGreen, "%u Active", it->first);
                break;
            case cIntentGenPacket::ePacketState_CompleteNormal:
                debugOverlay.DrawText3D(textPos, 15.0f, xcore::tRGBA::kGreen, "%u CompleteNormal", it->first);
                break;
            case cIntentGenPacket::ePacketState_ClearedByHighPriority:
                debugOverlay.DrawText3D(textPos, 15.0f, xcore::tRGBA::kGreen, "%u ClearedByHighPriority", it->first);
                break;
            case cIntentGenPacket::ePacketState_ClearedByCall:
                debugOverlay.DrawText3D(textPos, 15.0f, xcore::tRGBA::kGreen, "%u ClearedByCall", it->first);
                break;
            default:
                break;
        }
    }
}

/**
  \brief Draws the time and type of every running timer above a position.
  \param pos  Position of the pedestrian.
*/
// 0x82BAE050
#line 198
void tPedestrianStateStorage::DebugDrawTimerStack(const rw::math::vpu::Vector3 &pos)
{
    // Names by eTimerType (the binary's names; eTimerType_ForceWarnTimer is "ForceFirstWarning").
    const char *timerTypeNames[eTimerType_FREETIMER] =
    {
        "eTimerType_NextWarnTimer",
        "eTimerType_InvestigateTimer",
        "eTimerType_ChaseSkaterOutViewTimer",
        "eTimerType_ChaseExhaustionTimer",
        "eTimerType_RestTimer",
        "eTimerType_OutOfViewTimer",
        "eTimerType_LookAtTimer",
        "eTimerType_AlertTimer",
        "eTimerType_TimedRangeRandom",
        "eTimerType_SpectatorBoredomTimer",
        "eTimerType_SpectatorCheerTimer",
        "eTimerType_AmbientBehaviourTimer",
        "eTimerType_CellPhoneTimer",
        "eTimerType_GatherTimer",
        "eTimerType_WanderWaitTimer",
        "eTimerType_NoSkateBuffer",
        "eTimerType_AttemptTakeDownTimeout",
        "eTimerType_TakeDownSuccessTimeout",
        "eTimerType_ReturnToGuardAreaIgnoreTimeout",
        "eTimerType_ProRecTimer",
        "eTimerType_TargetConverse",
        "eTimerType_AlternatePathingTimer",
        "eTimerType_StartChase",
        "eTimerType_ForceFirstWarning",
        "eTimerType_WaitAfterCheer",
    };

    Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();
    rw::math::vpu::Vector3 textPos = pos + rw::math::vpu::Vector3(0.0f, 3.0f, 0.0f);
    const rw::math::vpu::Vector3 lineStep(0.0f, -0.1f, 0.0f);

    for (int i = 0; i < eNumSimultaneousTimers; ++i)
    {
        if (mTimers[i].type != eTimerType_FREETIMER)
            debugOverlay.DrawText3D(textPos, 100.0f, xcore::tRGBA::kPurple, "%f::\t%s", mTimers[i].mTime, timerTypeNames[mTimers[i].type]);

        textPos += lineStep;
    }
}

/**
  \brief Whether a plugin timer has run out (a missing one is added at 0, so it has).
  \param statenamehash  Hash of the plugin state's name.
*/
// 0x82BE11D0
#line 245
bool tPedestrianStateStorage::PluginTimerExpired(unsigned int statenamehash)
{
    return mPluginTimerMap[statenamehash] <= 0.0f;
}

/**
  \brief Restarts a plugin timer. When the map is full, the entry with the lowest key below the lowest time seen
         is dropped first.
  \param statenamehash  Hash of the plugin state's name.
  \param initialTime    The time to count down from.
*/
// 0x82BE1230
#line 251
void tPedestrianStateStorage::ResetPluginTimer(unsigned int statenamehash, float initialTime)
{
    if (mPluginTimerMap.size() >= 16)
    {
        // Binary bug, kept: meant to drop the timer with the lowest time, the loop compares each key (converted to
        // float) with the lowest time. The first entry is read before the map is known not to be empty (it is
        // full here).
        plugintimermap_t::iterator it = mPluginTimerMap.begin();
        float lowestTime = it->second;
        unsigned int lowestKey = it->first;
        for (; it != mPluginTimerMap.end(); ++it)
        {
            if ((float)it->first < lowestTime)
            {
                lowestTime = it->second;
                lowestKey = it->first;
            }
        }

        plugintimermap_t::iterator lowest = mPluginTimerMap.find(lowestKey);
        if (lowest != mPluginTimerMap.end())
            mPluginTimerMap.erase(lowest);
    }

    mPluginTimerMap[statenamehash] = initialTime;
}

/**
  \brief Monitors an intent packet for a state: the packet becomes unmanaged (the AI state owns it).
  \param StateName  Name of the state.
  \param pPacket    The packet.
  \return           False when the state already monitors a packet.
*/
// 0x82BE1380
#line 273
bool tPedestrianStateStorage::RegisterIntentMonitor(const char *StateName, cIntentGenPacket *pPacket)
{
    pPacket->SetManagedPacket(false);
    const unsigned int stateHash = GetHashValue32(StateName);
    if (GetMonitoredIntent(stateHash) != NULL)
        return false;

    mIntentMap[stateHash] = packetProxy_t(pPacket);
    return true;
}

/**
  \brief The intent packet a state monitors.
  \param StateHash  Hash of the state's name.
  \return           The packet, or NULL.
*/
// 0x82BAE300
#line 291
cIntentGenPacket *tPedestrianStateStorage::GetMonitoredIntent(unsigned int StateHash)
{
    intentStateMap_t::iterator it = mIntentMap.find(StateHash);
    if (it != mIntentMap.end())
        return *it->second;
    return NULL;
}

// 0x82BB8AD0
#line 298
const cIntentGenPacket *tPedestrianStateStorage::GetMonitoredIntent(unsigned int StateHash) const
{
    intentStateMap_t::const_iterator it = mIntentMap.find(StateHash);
    if (it != mIntentMap.end())
        return *it->second;
    return NULL;
}

/**
  \brief Stops monitoring the intent packet of a state.
  \param StateName  Name of the state.
*/
// 0x82BBCA38
#line 305
void tPedestrianStateStorage::ClearMonitoredIntent(const char *StateName)
{
    mIntentMap.erase(GetHashValue32(StateName));
}

} // namespace LivingWorld
} // namespace Sk8
