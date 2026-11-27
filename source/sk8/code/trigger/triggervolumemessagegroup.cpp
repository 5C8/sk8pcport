// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cTriggerVolumeMessageGroup: the trigger volume group that tells the challenge system (enter and
/// exit collision messages) when a skater enters or leaves one of its volumes.
#include "triggervolumemessagegroup.h"

#include "triggervolumeutils.h"
#include "challenge/sk8challengesystem.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgtriggerentercollision.h"
#include "generated/eventsys/messages/cmsgtriggerexitcollision.h"
#include "physics/physicsutility.h"
#include "rw/collision/capsule.h"
#include "sim/sim.h"

#include <string.h>

namespace Sk8 {

typedef SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > > TheSimulation;

// 0x83095330
cTriggerVolumeMessageGroup::cTriggerVolumeMessageGroup()
#line 21
    : CollisionTestVolume(NULL)
{
}

/**
  \brief DeInit must have run (it frees the skater test volume).
*/
// 0x83094300
cTriggerVolumeMessageGroup::~cTriggerVolumeMessageGroup()
#line 25
{
    XCORE_ASSERT(this->CollisionTestVolume == 0);
}

/**
  \brief Creates the tree over boundingBox and the capsule GenerateActorVolume shapes into each
         skater's test volume.
  \param boundingBox  The space the tree covers.
  \param allocator    Gives the memory of the tree and of the capsule.
*/
// 0x830902C8
void cTriggerVolumeMessageGroup::Init(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &boundingBox, rw::IResourceAllocator &allocator)
#line 31
{
    CollisionTestVolume = Physics::PhysicsUtility::CreateCollisionCapsule(allocator, 1.0f, 1.0f);
    cTriggerVolumeGroup::Init(boundingBox, allocator);
}

/**
  \brief Frees the capsule and the tree.
  \param allocator  The allocator Init took them from.
*/
// 0x83090338
void cTriggerVolumeMessageGroup::DeInit(rw::IResourceAllocator &allocator)
#line 40
{
    allocator.Free(CollisionTestVolume);
    CollisionTestVolume = NULL;
    cTriggerVolumeGroup::DeInit(allocator);
}

/**
  \brief Removes a trigger volume; each simulated skater inside it gets the exit messages (full
         path GUID, then local GUID).
  \param instance  The volume (not NULL).
  \return          Its index, or 256 if the group does not have it.
*/
// 0x83096F70
unsigned int cTriggerVolumeMessageGroup::Remove(const pegasus::tTriggerInstance *instance)
#line 49
{
    XCORE_ASSERT(instance != 0);

    // One entry per skater: whether the skater was inside the volume.
    bool removedFromPrevious[7];
    unsigned int index = cTriggerVolumeGroup::Remove(instance, PreviousCollisionIndicies, 7, removedFromPrevious);
    Challenge::cChallengeEventBroadcaster &broadcaster = TheSimulation::Get().GetChallengeSys().GetBroadcaster();
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    unsigned int skaterCount = skaterManager.GetCount();

    for (unsigned int i = 0; i < skaterCount; ++i)
    {
        const Actor *actor = skaterManager.GetActor(i);

        if ((actor->GetFlags() & FLAG_Simulation) && removedFromPrevious[i] == true)
        {
            cMsgTriggerExitCollision exitMessage(instance->m_uiGuid, instance->m_uiGuid, actor->GetPlayerID());
            broadcaster.SendMsg(exitMessage);

            cMsgTriggerExitCollision localExitMessage(instance->m_uiGuidLocal, instance->m_uiGuid, actor->GetPlayerID());
            broadcaster.SendMsg(localExitMessage);
        }
    }

    return index;
}

/**
  \brief Forgets that the skaters are inside a trigger volume, so that they enter it again.
  \param instance  The volume.
*/
// 0x83093780
void cTriggerVolumeMessageGroup::ResetTriggerVolumeState(const pegasus::tTriggerInstance *instance)
#line 84
{
    unsigned int index = GetTriggerVolumeIndex(instance);

    if (index != cTriggerVolumeTree::kMaxOctTreeNodes)
    {
        for (int i = 0; i < 7; ++i)
        {
            eastl::fixed_vector<unsigned int,256,1,eastl::allocator>::iterator it = eastl::find(PreviousCollisionIndicies[i].begin(), PreviousCollisionIndicies[i].end(), index);

            if (it != PreviousCollisionIndicies[i].end())
                PreviousCollisionIndicies[i].erase(it);
        }
    }
}

/**
  \brief Tests each simulated skater's capsule against the volumes and sends the enter and exit
         collision messages (full path GUID, then local GUID) for the volumes it entered and left
         since the last update.
*/
// 0x830972F0
void cTriggerVolumeMessageGroup::Update()
#line 103
{
    XCORE_ASSERT(this->CollisionTestVolume != 0);

    Challenge::cChallengeEventBroadcaster &broadcaster = TheSimulation::Get().GetChallengeSys().GetBroadcaster();
    SkaterManager &skateManager = TheSimulation::Get().GetSkaterManager();
    unsigned int skaterCount = skateManager.GetCount();

    for (unsigned int i = 0; i < skaterCount; ++i)
    {
        const Actor *actor = skateManager.GetActor(i);

        if (actor->GetFlags() & FLAG_Simulation)
        {
            rw::math::vpu::Matrix44Affine mtx = rw::math::vpu::GetMatrix44Affine_Identity();

            TriggerVolumeUtils::GenerateActorVolume(actor, *CollisionTestVolume, mtx);

            cTriggerVolumeTree::tManagedOctTreeCollisionInfo collidingData;
            cTriggerVolumeTree::tManagedOctTreeCollisionInfo enteredData;
            cTriggerVolumeTree::tManagedOctTreeCollisionInfo exitedData;

            TriggerVolumeTree.GetCollisions(*CollisionTestVolume, mtx, PreviousCollisionIndicies[i], collidingData, enteredData, exitedData, false);

            for (cTriggerVolumeTree::tManagedOctTreeDataVector::iterator it = enteredData.Data.begin(); it != enteredData.Data.end(); ++it)
            {
                const pegasus::tTriggerInstance *instance = *it;

#line 136
                XCORE_ASSERT(instance != 0);

                cMsgTriggerEnterCollision enterMessage(instance->m_uiGuid, instance->m_uiGuid, actor->GetPlayerID());
                broadcaster.SendMsg(enterMessage);

                cMsgTriggerEnterCollision localEnterMessage(instance->m_uiGuidLocal, instance->m_uiGuid, actor->GetPlayerID());
                broadcaster.SendMsg(localEnterMessage);
            }

            for (cTriggerVolumeTree::tManagedOctTreeDataVector::iterator it = exitedData.Data.begin(); it != exitedData.Data.end(); ++it)
            {
                const pegasus::tTriggerInstance *instance = *it;

#line 149
                XCORE_ASSERT(instance != 0);

                cMsgTriggerExitCollision exitMessage(instance->m_uiGuid, instance->m_uiGuid, actor->GetPlayerID());
                broadcaster.SendMsg(exitMessage);

                cMsgTriggerExitCollision localExitMessage(instance->m_uiGuidLocal, instance->m_uiGuid, actor->GetPlayerID());
                broadcaster.SendMsg(localExitMessage);
            }

            // The volumes touched now are the next update's previous result.
            PreviousCollisionIndicies[i].resize(collidingData.Indices.size());
            eastl::copy(collidingData.Indices.begin(), collidingData.Indices.end(), PreviousCollisionIndicies[i].begin());
        }
    }
}

} // namespace Sk8
