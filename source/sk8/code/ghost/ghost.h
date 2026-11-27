// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Ghost: the local copy of a remote online player's skater, kept in sync with the simulation.

#ifndef GHOST_GHOST_H
#define GHOST_GHOST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command/commanddata.h"
#include "EASTL/fixed_map.h"
#include "EASTL/fixed_vector.h"
#include "entity/actor.h"
#include "NetPtr.h"
#include "util/debugstringref.h"
#include "util/synclog.h"
#include "be/be_game.h"
#include "command/commandtypes.h"
namespace Sk8 {
namespace Physics {

class Body;

} // namespace Physics

class Phantom;

/// A ghost: the actor showing a remote player's skater from that player's simulation, with sync logs,
/// a sync state machine, phantom bodies for collisions with the local actors, and the contacts
/// reported for its skeleton and skateboard.
class Ghost : public Actor
{
public:
    enum State
    {
        State_InSync = 0,
        State_OutOfSync = 1,
        State_WaitingForWipeOut = 2,
        State_WipingOut = 3,
        State_WaitingForSync = 4,
        State_Count = 5,
    };

    typedef eastl::fixed_map<unsigned int,Net::Ptr<SyncLog>,60,1,eastl::less<unsigned int>,eastl::allocator> SyncLogMap;
    typedef eastl::fixed_vector<Phantom *,7,1,eastl::allocator> PhantomCont;
    /// Collision bookkeeping for one other actor: its ignored bodies, idle and collision-free times.
    struct ActorInfo
    {
        const Physics::Body *ignoredSkateboard;
        const Physics::Body *ignoredSkeleton;
        float idleTime;
        float collisionFreeTime;
        bool inCollision;
        bool isCollideable;

        ActorInfo();
    };

private:
    unsigned int mSpawnedTick;
    int mSimPlayerID;
    eastl::fixed_map<unsigned int,Net::Ptr<SyncLog>,60,1,eastl::less<unsigned int>,eastl::allocator> mSyncLog;
    Ghost::State mState;
    DebugStringRef mStateName;
    eastl::fixed_vector<Phantom *,7,1,eastl::allocator> mPhantoms;
    Ghost::ActorInfo mActorInfo[7];
    bool mCollisionsDisabled;
    // mutable: ClearContacts() is const.
    mutable SkeletonContactsData mSkeletonContacts;
    mutable SkateboardContactsData mSkateboardContacts;

public:
    Ghost(unsigned int simPlayerID, const rw::math::vpu::Matrix44Affine &pos);

    virtual ~Ghost();

    void PreSim(SimulationFlags updateMask);

    void OnGhostSimulate(unsigned int ghostTick);

    void OnSimulate(unsigned int simTick, const Actor *simActor);

    // 0x82A3BE70
    unsigned int GetSpawnedTick() const
    {
        return mSpawnedTick;
    }

    // 0x82A3BE80
    int GetSimPlayerID() const
    {
        return mSimPlayerID;
    }

    // 0x82A5F000
    Ghost::State GetState() const
    {
        return mState;
    }

    // 0x82A5F010
    const SkeletonContactsData &GetSkeletonContacts() const
    {
        return mSkeletonContacts;
    }

    // 0x82A5F020
    const SkateboardContactsData &GetSkateboardContacts() const
    {
        return mSkateboardContacts;
    }

    // 0x82A5F030
    void ClearContacts() const
    {
        mSkeletonContacts.mCount = 0;
        mSkateboardContacts.mCount = 0;
    }

    // 0x82A600F8
    bool AddSkeletonContact(const rw::math::vpu::Vector3 &pt, const rw::math::vpu::Vector3 &normal, int partIndex)
    {
        // Room left (the arrays hold 23 contacts)? Otherwise the contact is dropped.
        if (mSkeletonContacts.mCount < sizeof(mSkeletonContacts.mPoint) / sizeof(mSkeletonContacts.mPoint[0]))
        {
            mSkeletonContacts.mPoint[mSkeletonContacts.mCount] = pt;
            mSkeletonContacts.mNormal[mSkeletonContacts.mCount] = normal;
            mSkeletonContacts.mPartIndex[mSkeletonContacts.mCount] = partIndex;
            ++mSkeletonContacts.mCount;
            return true;
        }
        return false;
    }

    // 0x82A60170
    bool AddSkateboardContact(const rw::math::vpu::Vector3 &pt, const rw::math::vpu::Vector3 &normal)
    {
        // Room left (the arrays hold 25 contacts)? Otherwise the contact is dropped.
        if (mSkateboardContacts.mCount < sizeof(mSkateboardContacts.mPoint) / sizeof(mSkateboardContacts.mPoint[0]))
        {
            mSkateboardContacts.mPoint[mSkateboardContacts.mCount] = pt;
            mSkateboardContacts.mNormal[mSkateboardContacts.mCount] = normal;
            ++mSkateboardContacts.mCount;
            return true;
        }
        return false;
    }

    bool IsBodyIgnored(const Physics::Body *body);

    bool IsActorCollideable(const Actor *actor) const;

private:
    // 0x82A66588
    virtual void GetSyncLog(SyncLog &log) const
    {
    }

    void UpdateActorInfo(const Actor *actor, bool ignoreSkateboard);

    void CreatePhantoms();

    void UpateState();
};

void DoSyncChecking(SyncLog &log, const Actor *actor, unsigned int tick);

const Physics::Body *GetSkateboard(const Actor *actor);

const Physics::Body *GetSkeleton(const Actor *actor);

bool IsWipingOut(const Actor *actor);

bool IsActorIdle(const Actor *actor);

bool IsActorTeleporting(const Actor *actor);

bool AreCollisionsDisabled();

enum
{
    /// The ghost's player index: after the local players' (its command receivers are the *_Ghost
    /// CommandIDs; Ghost::mActorInfo holds one entry per player index).
    kGhostPlayerIndex = CommandID_GameInput_Ghost - CommandID_GameInput_0
};

extern SyncLog::SyncLevel kGhostSyncLevel;
extern const char *kGhostStateNames[5];

} // namespace Sk8

#endif // GHOST_GHOST_H
