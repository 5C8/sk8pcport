// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::PedGroup: a living world entity that moves a group of pedestrians together.
#include "pedgroup.h"

#include "livingworld/censusman.h"
#include "livingworld/collision/livingworldcollision.h"
#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"
#include "livingworld/model/lwmodel.h"
#include "generated/attribsys/classes/livingworld_entities.h"

namespace Sk8 {

/**
  \brief Creates the group's two pedestrians (the group collection's PedGroupMembers) side by side, half a model
         width either side of the group's centre, and hands them to the group.
  \param entityKey  The group's livingworld_entities collection.
  \param modelKey   The group's model.
  \param info       Animation construction info for the pedestrians.
*/
// 0x82B51380
PedGroup::PedGroup(unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo &info)
    : ILivingEntity(LivingWorld::eBaseEntityType_PEDGROUPTYPE, entityKey, modelKey)
    , m_transform(rw::math::vpu::GetMatrix44Affine_Identity())
    , mpAIGraph(NULL)
#line 19
{
    Attrib::Gen::livingworld_entities targetEntity(entityKey, 0);
    ILivingEntity *pPed1 = LivingWorld::CensusMan::CreateLivingEntity(LivingWorld::eBaseEntityType_PEDESTRIANTYPE, targetEntity.PedGroupMembers(0).GetCollectionKey(), 0, info);
    ILivingEntity *pPed2 = LivingWorld::CensusMan::CreateLivingEntity(LivingWorld::eBaseEntityType_PEDESTRIANTYPE, targetEntity.PedGroupMembers(1).GetCollectionKey(), 0, info);

    pPed1->InitModels(0ull);
    pPed2->InitModels(0ull);

#line 29
    XCORE_ASSERT(pPed1->GetLivingWorldCollision() != 0);
    XCORE_ASSERT(pPed2->GetLivingWorldCollision() != 0);

    const LivingWorld::LWModel *pModel1 = pPed1->GetLivingWorldCollision()->GetLivingWorldModel();
    const LivingWorld::LWModel *pModel2 = pPed2->GetLivingWorldCollision()->GetLivingWorldModel();
    const float offset1 = pModel1 != NULL ? pModel1->GetDimensions().GetX().GetFloat() * 0.5f : 0.0f;
    const float offset2 = pModel2 != NULL ? pModel2->GetDimensions().GetX().GetFloat() * -0.5f : 0.0f;
    const rw::math::vpu::Vector3 positionOffset1(offset1, 0.0f, 0.0f);
    const rw::math::vpu::Vector3 positionOffset2(offset2, 0.0f, 0.0f);

    pPed1->SetIsActingIndividually(false);
    pPed2->SetIsActingIndividually(false);
    pPed1->SetParentPedGroup(this);
    pPed2->SetParentPedGroup(this);

    tIndividualHandle *pHandle1 = new (kMemCategory_LivingWorld, "tIndividualHandle", EA::Allocator::MEM_PERM) tIndividualHandle(m_transform, positionOffset1, pPed1);
    tIndividualHandle *pHandle2 = new (kMemCategory_LivingWorld, "tIndividualHandle", EA::Allocator::MEM_PERM) tIndividualHandle(m_transform, positionOffset2, pPed2);
    mIndividuals[pPed1] = pHandle1;
    mIndividuals[pPed2] = pHandle2;
}

// 0x82B51908
PedGroup::~PedGroup()
#line 54
{
}

/// Loads the group's AI graph (the state graph its livingworld_entities collection names).
// 0x82B2B688
void PedGroup::InitModels(assman::cAssetID recipeID)
#line 58
{
    Attrib::Gen::livingworld_entities entityattribs(GetEntityKey(), 0);
    LoadAIGraph(entityattribs.StateGraphFileName());
}

// 0x82B24140
void PedGroup::UpdateState(const float dT)
#line 65
{
}

/**
  \brief The handle of a member of the group.
  \param pEntity  The member (a new handle slot, NULL, is made for an entity not in the group).
  \return         Its handle.
*/
// 0x82B4B278
PedGroup::tIndividualHandle *PedGroup::GetHandle(ILivingEntity *pEntity)
#line 98
{
    return mIndividuals[pEntity];
}

/**
  \brief Moves the group to the average position of its members and returns it.
  \return  The new group position.
*/
// 0x82B3C3A0
rw::math::vpu::Vector3 PedGroup::GetPosition()
#line 104
{
    rw::math::vpu::VecFloat count(0.0f);
    rw::math::vpu::Vector3 sum(0.0f, 0.0f, 0.0f);
    // Whether every member acts individually; worked out but never used.
    bool bAllActingIndividually = true;
    for (IndividualMap::iterator it = mIndividuals.begin(), itEnd = mIndividuals.end(); it != itEnd; ++it)
    {
        if (it->second->pEntity != NULL)
        {
            bAllActingIndividually = bAllActingIndividually && it->second->pEntity->IsActingIndividually();
            count += 1.0f;
            sum += it->second->pEntity->GetPosition();
        }
    }

    const rw::math::vpu::Vector3 position = sum / count;
    SetPosition(position);
    return position;
}

/**
  \brief Adds the group's members to a list of entities to serialise.
  \param serializable  The list.
*/
// 0x82B3C5D0
void PedGroup::GetSerializable(eastl::fixed_vector<ILivingEntity const *,340,0,eastl::allocator> &serializable) const
#line 131
{
    for (IndividualMap::const_iterator it = mIndividuals.begin(), itEnd = mIndividuals.end(); it != itEnd; ++it)
    {
        const ILivingEntity *pEntity = it->second->pEntity;
        if (pEntity != NULL)
        {
            pEntity->GetSerializable(serializable);
        }
    }
}

// 0x82B24148
void PedGroup::Reload()
#line 160
{
}

// 0x82B24150
rw::math::vpu::Vector3 PedGroup::GetPosition() const
#line 166
{
    return m_transform.wAxis;
}

// 0x82B24168
rw::math::vpu::Matrix44Affine PedGroup::GetTransform() const
#line 172
{
    return m_transform;
}

// 0x82B241B0
void PedGroup::SetPosition(const rw::math::vpu::Vector3 &pos)
#line 178
{
    m_transform.wAxis = pos;
}

// 0x82B241C8
void PedGroup::SetTransform(const rw::math::vpu::Matrix44Affine &transform)
#line 185
{
    m_transform = transform;
}

} // namespace Sk8
