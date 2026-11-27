// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::tPedestrianStateStorage: per-pedestrian state of the living-world AI.

#ifndef LIVINGWORLD_AI_STATE_PEDESTRIANAISTATE_H
#define LIVINGWORLD_AI_STATE_PEDESTRIANAISTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld_ai/state/plugin/pluginoverridedata.h"
#include "util/hashname.h"
#include "util/tlistproxy.h"

namespace Sk8 {
namespace LivingWorld {

/// One AI timer slot: what it times and the time.
struct tTimerStore
{
    eTimerType type;
    float mTime;

    // 0x82B225C8
    tTimerStore()
        : type(eTimerType_FREETIMER),
          mTime(0.0f)
    {
    }
};

/// AI state of one pedestrian: timer slots, warning and collision counts, behaviour flags, takedown and
/// collision-nearby data, pathing master/slave links, the intents monitored per state (by name hash), the
/// plugin timers and the conversation role and style.
struct tPedestrianStateStorage
{
    /// Part the pedestrian plays in a conversation, and its mood.
    enum eConversationRole
    {
        eConversationRole_NoConversation = 0,
        eConversationRole_Sink = 1,
        eConversationRole_Source = 2,
        eConversationRole_ReadyInPosition = 3,
        eConversationRole_AudioTriggeredConversation = 4,
        eConversationRole_ExitConversation = 5,
    };

    enum eConversationStyle
    {
        eConversationStyle_Neutral = 0,
        eConversationStyle_Positive = 1,
        eConversationStyle_Negative = 2,
    };

    /// Offensive actions seen and the time-out before they are forgotten.
    struct tPedestrianWarnState
    {
        float mOffensiveActionTimeOut;
        unsigned int mOffensiveActionCount;
    };

    enum
    {
        eNumSimultaneousTimers = 8,
    };

    /// What the pedestrian collided with.
    struct EntityCollisionData
    {
        bool mbHasCollided;
        bool mbColliderIsActor;
        bool mbColliderIsLocalPlayer;
    };

    typedef Sk8::util::tListProxy<cIntentGenPacket> packetProxy_t;
    typedef eastl::fixed_map<unsigned int,Sk8::util::tListProxy<cIntentGenPacket>,16,1,eastl::less<unsigned int>,eastl::allocator> intentStateMap_t;
    typedef eastl::fixed_map<unsigned int,float,16,1,eastl::less<unsigned int>,eastl::allocator> plugintimermap_t;
    static const char *kTakedownRegistrationName;
    static const char *kSpectateRegistrationName;
    static const char *kSitRegistrationName;
    static const char *kConverseRegistrationName;
    static const char *kSGAlertRegistrationName;
    static const char *kSGIntentRegistrationName;
    tTimerStore mTimers[8];
    rw::math::vpu::Vector3 mAlternatePathingHeading;
    tPedestrianStateStorage::tPedestrianWarnState mWarnState;
    unsigned int mWarningCount;
    unsigned int mCollisionCount;
    tPedestrianStateStorage::EntityCollisionData mEntityCollisionData;
    unsigned int mShouldWarn : 1;
    unsigned int mPhotographerTakingPictures : 1;
    unsigned int mPhotographerReviewingPictures : 1;
    unsigned int mbChasingSkater : 1;
    unsigned int mbRespondingToCollisionNearby : 1;
    unsigned int mOnCellPhone : 1;
    unsigned int mbPatrolling : 1;
    unsigned int mbBriskWanderer : 1;
    unsigned int mIsDivingTakedown : 1;
    unsigned int mbStartChaseTimer : 1;
    unsigned int mbProChallengeStarted : 1;
    unsigned int mbDisableHeavyCollision : 1;
    unsigned int mbSGIsDangerous : 1;
    tPluginOverrideData mPluginOverrideData;
    eTakedownStatus mTakedownStatus;
    Sk8::Pedestrian::eTakeDownType mTakeDownType;
    rw::math::vpu::Vector3 mTakeDownTarget;
    Sk8::ePedCollisionForce mCollisionNearbyForce;
    int mColliderNearby;
    int mHonkingVehicleId;
    int mIsMaster_SlavesId;
    int mIsSlave_MastersId;
    rw::math::vpu::Vector3 mSlaveTargetOffset;
    unsigned int mLeadPedestrianId;
private:
    eastl::fixed_map<unsigned int,Sk8::util::tListProxy<cIntentGenPacket>,16,1,eastl::less<unsigned int>,eastl::allocator> mIntentMap;
    eastl::fixed_map<unsigned int,float,16,1,eastl::less<unsigned int>,eastl::allocator> mPluginTimerMap;
    tPedestrianStateStorage::eConversationRole mConversationRole;
    tPedestrianStateStorage::eConversationStyle mConversationStyle;

public:
    void Reset();

    void UpdateTimers(float dt);

    bool RegisterIntentMonitor(const char *StateName, cIntentGenPacket *pPacket);

    const cIntentGenPacket *GetMonitoredIntent(unsigned int StateHash) const;

    const cIntentGenPacket *GetMonitoredIntent(const char *StateName) const;

    cIntentGenPacket *GetMonitoredIntent(unsigned int StateHash);

    // 0x82BB78B8
    cIntentGenPacket *GetMonitoredIntent(const char *StateName)
    {
        intentStateMap_t::iterator it = mIntentMap.find(GetHashValue32(StateName));
        if (it != mIntentMap.end())
            return *it->second;
        return NULL;
    }

    void ClearMonitoredIntent(const char *StateName);

    void DebugDrawIntentMap(const rw::math::vpu::Vector3 &pos);

    void DebugDrawTimerStack(const rw::math::vpu::Vector3 &pos);

    bool PluginTimerExpired(unsigned int statenamehash);

    void ResetPluginTimer(unsigned int statenamehash, float initialTime);

    // 0x82B759F8
    void SetConversationRole(tPedestrianStateStorage::eConversationRole role)
    {
        mConversationRole = role;
    }

    // 0x82B75A08
    tPedestrianStateStorage::eConversationRole GetConversationRole() const
    {
        return mConversationRole;
    }

    // 0x82B75BF8
    void SetConversationStyle(tPedestrianStateStorage::eConversationStyle style)
    {
        mConversationStyle = style;
    }

    // 0x82B75A18
    tPedestrianStateStorage::eConversationStyle GetConversationStyle() const
    {
        return mConversationStyle;
    }

    // 0x82B225E8
    bool IsPathingSlave() const
    {
        return mIsSlave_MastersId != -1;
    }

    // 0x82B22608
    bool IsPathingMaster() const
    {
        return mIsMaster_SlavesId != -1;
    }

    void SetTimer(eTimerType type, float value);

    float GetTimer(eTimerType type);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_STATE_PEDESTRIANAISTATE_H
