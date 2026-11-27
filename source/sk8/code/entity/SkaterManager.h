// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SkaterManager: owns the skaters of the simulation (players, AI skaters and the ghost).

#ifndef ENTITY_SKATERMANAGER_H
#define ENTITY_SKATERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rumblemanager.h"
#include "ai/skater/aiclienttype.h"
#include "anim/skateranimshared.h"
#include "interfaces/icommandreceiver.h"
#include "state/content/gesturetrickmapping.h"
#include "util/Observable.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/impl/assert.h"

namespace Sk8 {

class Actor;
class Entity;
class Ghost;
class Simulation;
enum SimulationFlags : int;   // entity/Entity.h

/// Observer of the SkaterManager: told when a skater is created or destroyed and when the local skater changes.
class ISkaterObserver
{
public:
    // 0x82962EB8
    virtual ~ISkaterObserver()
    {
    }

    virtual void OnSkaterCreated(const Actor *) = 0;

    virtual void OnSkaterDestroyed(const Actor *) = 0;

    virtual void OnLocalSkaterChanged(const Actor *) = 0;
};

/// Owner of the skaters (up to 7 actors, sorted by player index), the ghost and the local skater: spawns and destroys
/// AI skaters, players and the ghost on commands, updates their animation and physics, and holds what the skaters
/// share (gesture trick mapping, skater animation data, rumble manager).
class SkaterManager : private ICommandReceiver, public Observable<ISkaterObserver,10>
{
    typedef eastl::fixed_vector<Actor *,7,1,eastl::allocator> SkaterContainer;
    Simulation &mSimulation;
    eastl::fixed_vector<Actor *,7,1,eastl::allocator> mSkaterList;
    Ghost *mGhost;
    const Actor *mLocal;
    int mLocalIndex;
    Skater::GestureTrickMapping mGestureTrickMapping;
    Skater::SkaterAnimShared mSkaterAnimShared;
    Input::RumbleManager mRumbleManager;

public:
    SkaterManager();

    virtual ~SkaterManager();

    void Init();

    void Purge();

    void Reset();

    // 0x827FEFA8
    unsigned int GetCount() const
    {
        return mSkaterList.size();
    }

    // 0x827FEFC8
    Actor *GetActor(unsigned int idx)
    {
        // The binary has the GetActor asserts on lines 41 (this overload) and 42 of the original header.
#line 41
        XCORE_ASSERT(idx<GetCount());
        return mSkaterList[idx];
    }
#line 87 // back to this file's own line numbers

    // 0x827FF088
    const Actor *GetActor(unsigned int idx) const
    {
#line 42
        XCORE_ASSERT(idx<GetCount());
        return mSkaterList[idx];
    }
#line 96 // back to this file's own line numbers

    Actor *FindByIndex(int playerIndex);

    const Actor *FindByIndex(int playerIndex) const;

    void UpdateAnimation(SimulationFlags updateMask);

    void UpdatePhysics(SimulationFlags updateMask);

    void PostUpdate(SimulationFlags updateMask);

    // 0x82A5EFD0
    const Ghost *GetGhost() const
    {
        return mGhost;
    }

    // 0x827EEDE8
    const Actor *GetLocal() const
    {
        return mLocal;
    }

    // 0x827EEDF8
    int GetLocalIndex() const
    {
        return mLocalIndex;
    }

    int GetLocalSimIndex() const;

    void SetLocalIndex(int idx);

    // 0x82FFCAF0
    const Skater::GestureTrickMapping &GetGestureTrickMapping() const
    {
        return mGestureTrickMapping;
    }

    // 0x8302FF38
    const Skater::SkaterAnimShared &GetSkaterAnimShared() const
    {
        return mSkaterAnimShared;
    }

private:
    virtual void OnCommand(const Command &command);

    virtual unsigned int GetReceiverID() const;

    void SpawnAi(int aiId, int recipeId, const rw::math::vpu::Matrix44Affine &pos, AI::AIClientType clientType, const char *skaterProfileName);

    void SpawnPlayer(int playerId, const rw::math::vpu::Matrix44Affine &pos);

    void SpawnGhost(int simplayerId, const rw::math::vpu::Matrix44Affine &pos);

    rw::math::vpu::Matrix44Affine AdjustSpawnPosition(const rw::math::vpu::Matrix44Affine &pos);

    void DestroyPlayer(int playerId);

    void InitPlayer(Entity *entity);

    void UpdateLocalPlayer();

    void Sort();
};

} // namespace Sk8

#endif // ENTITY_SKATERMANAGER_H
