// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PedGroup, a living world entity that moves a group of pedestrians together.

#ifndef LIVINGWORLD_ENTITY_PEDGROUP_PEDGROUP_H
#define LIVINGWORLD_ENTITY_PEDGROUP_PEDGROUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/hash_map.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld/animviewer/livingworldanimviewerdefines.h"
namespace Sk8 {

class AIGraph;
struct tPedestrianAnimConstructInfo;

/// A living world group entity: the pedestrians in it (by entity, each with its transform local to the group and
/// its position offset), the group's own transform and its AI graph.
class PedGroup : public ILivingEntity
{
public:
    /// One member of the group: its transform local to the group, its last world transform, its position offset
    /// (local and transformed) and the entity.
    struct tIndividualHandle
    {
        rw::math::vpu::Matrix44Affine mLocalTransform;
        rw::math::vpu::Matrix44Affine mWorldTransform;
        rw::math::vpu::Vector3 mPositionOffset;
        rw::math::vpu::Vector3 mTransformedPositionOffset;
        ILivingEntity *pEntity;

        tIndividualHandle(const tIndividualHandle &);

        // 0x82B26EF8
        // mTransformedPositionOffset is left unset.
        tIndividualHandle(rw::math::vpu::Matrix44Affine _LocalTransform, rw::math::vpu::Vector3 _positionOffset, ILivingEntity *_pEntity)
            : mLocalTransform(_LocalTransform),
              mWorldTransform(rw::math::vpu::GetMatrix44Affine_Identity()),
              mPositionOffset(_positionOffset),
              pEntity(_pEntity)
        {
        }
    };

    typedef eastl::vector<PedGroup::tIndividualHandle,eastl::allocator> IndividualList;
    typedef eastl::hash_map<ILivingEntity *,PedGroup::tIndividualHandle *,eastl::hash<ILivingEntity *>,eastl::equal_to<ILivingEntity *>,eastl::allocator,0> IndividualMap;
private:
    rw::math::vpu::Matrix44Affine m_transform;
    eastl::hash_map<ILivingEntity *,PedGroup::tIndividualHandle *,eastl::hash<ILivingEntity *>,eastl::equal_to<ILivingEntity *>,eastl::allocator,0> mIndividuals;
    AIGraph *mpAIGraph;

public:
    PedGroup(unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo &info);

    virtual ~PedGroup();

    virtual void InitModels(assman::cAssetID recipeID);

    virtual void Reload();

    virtual rw::math::vpu::Vector3 GetPosition();

    virtual rw::math::vpu::Vector3 GetPosition() const;

    virtual rw::math::vpu::Matrix44Affine GetTransform() const;

    virtual void SetPosition(const rw::math::vpu::Vector3 &pos);

    virtual void SetTransform(const rw::math::vpu::Matrix44Affine &transform);

    // 0x82B518E0
    virtual void UpdateTargetTransform(const float dT)
    {
    }

    virtual void GetSerializable(eastl::fixed_vector<ILivingEntity const *,340,0,eastl::allocator> &serializable) const;

    virtual void UpdateState(const float dT);

    PedGroup::tIndividualHandle *GetHandle(ILivingEntity *pEntity);
};

} // namespace Sk8

#endif // LIVINGWORLD_ENTITY_PEDGROUP_PEDGROUP_H
