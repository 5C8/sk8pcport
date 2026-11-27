// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Prop: a living world prop, an entity that carries transferable behaviours.

#ifndef LIVINGWORLD_ENTITY_PROP_PROP_H
#define LIVINGWORLD_ENTITY_PROP_PROP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/list.h"
#include "interfaces/ibehavioursource.h"
#include "interfaces/iprop.h"
#include "livingworld/entity/ilivingentity.h"

namespace Sk8 {

class AIGraph;
namespace LivingWorld {

class IBehaviourSink;

} // namespace LivingWorld

/// A living world prop: a living entity with no movement of its own (its update stages are empty) that holds a list of
/// transferable behaviours (behaviour plugins handed to the pedestrians that use it, its registered behaviour sinks) and
/// can be contained by another living entity. Props are activated and deactivated by the census.
class Prop : public ILivingEntity, public LivingWorld::IBehaviourSource, public IProp
{
public:
    enum eDeactivateOperation
    {
        eDeactivateOperation_CullLockedEntities = 0,
        eDeactuvateOperation_ReleaseEntities = 1,
    };

private:
    AIGraph *mpAIGraph;
    eastl::vector<eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour>,eastl::allocator> mBehaviourList;
    eastl::list<LivingWorld::IBehaviourSink *,eastl::allocator> mBehaviourSinksList;
    ILivingEntity *mpContainingEntity;
    unsigned __int64 mLocalGUID;
    bool mIsActive;

public:
    Prop(unsigned __int64 entityKey, unsigned __int64 modelKey);

    virtual ~Prop();

    virtual void Reload();

    virtual bool OnLOSimFrameRateSwitch(LivingWorld::eLOSimType fromType, LivingWorld::eLOSimType toType);

    virtual void CreateLivingWorldCollision()
    {
    }

    virtual void AddTransferableBehaviour(eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> pTransferable);

    virtual unsigned int GetNumTransferableBehaviours();

    virtual void ForceUnRegisterOfAllSinks();

    virtual eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> GetTransferableBehaviour(unsigned int idx);

    virtual void AddBehaviourSink(LivingWorld::IBehaviourSink &sink)
    {
        mBehaviourSinksList.push_back(&sink);
    }

    virtual void RemoveBehaviourSink(LivingWorld::IBehaviourSink &sink)
    {
        mBehaviourSinksList.remove(&sink);
    }

    virtual unsigned int GetBehaviourSinkCount() const
    {
        return mBehaviourSinksList.size();
    }

    virtual bool CanTransferBehaviourPlugin() const;

    virtual void SetContainingEntity(ILivingEntity *pEntity);

    virtual ILivingEntity *GetContainingEntity();

    virtual const ILivingEntity *GetContainingEntity() const;

    virtual rw::math::vpu::Vector3 GetPosition() const
    {
        return ILivingEntity::GetPosition();
    }

    // The same stores as ILivingEntity::SetPosition (private; Prop is a friend of ILivingEntity): the transform's
    // translation and the cached xz position.
    virtual void SetPropPosition(const rw::math::vpu::Vector3 &pos)
    {
        m_pCoreData->m_transform.wAxis = pos;
        m_pCoreData->m_positionxz = rw::math::vpu::Vector2(pos.X(), pos.Z());
    }

    virtual bool IsRenderable() const
    {
        return false;
    }

    virtual bool IsOnRoadNetwork() const
    {
        return false;
    }

    virtual void FullFPSDebugDraw();

    virtual void UpdateTargetTransform(const float dT)
    {
    }

    virtual void PostUpdateTargetTransform()
    {
    }

    virtual void PreCollisionUpdate()
    {
    }

    virtual void UpdateCollisions(const float dT)
    {
    }

    virtual void PostCollisionUpdate()
    {
    }

    virtual void PreUpdateTransform()
    {
    }

    virtual void UpdateTransform(const float dT)
    {
    }

    virtual void PostUpdateTransform()
    {
    }

    void SetGUID(unsigned __int64 guid)
    {
        mLocalGUID = guid;
    }

    unsigned __int64 GetGUID()
    {
        return mLocalGUID;
    }

    virtual bool IsActive() const
    {
        return mIsActive;
    }

    virtual void Activate()
    {
        mIsActive = true;
    }

    virtual void Deactivate(Prop::eDeactivateOperation op)
    {
        mIsActive = false;
    }
};

} // namespace Sk8

#endif // LIVINGWORLD_ENTITY_PROP_PROP_H
