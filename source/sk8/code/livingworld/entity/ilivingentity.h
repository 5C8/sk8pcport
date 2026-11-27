// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ILivingEntity: the base of the living world entities (pedestrians, vehicles, props, ped groups),
/// and tCoreEntityData, the transform and simulation state each of them keeps.

#ifndef LIVINGWORLD_ENTITY_ILIVINGENTITY_H
#define LIVINGWORLD_ENTITY_ILIVINGENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworldentitytypes.h"
#include "assman/assetid.h"
#include "EASTL/fixed_string.h"
#include "EASTL/fixed_vector.h"
#include "command/commanddata.h"
#include "entity/Entity.h"
#include "interfaces/ibehavioursink.h"
#include "livingworld/impl/censustargetcache.h"
#include "livingworld/rain/irainitem.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector2.h"
#include "xcore/impl/colour.h"
#include "xcore/impl/memory.h"
#include "livingworld_ai/Navigation/navigation.h"
namespace BehaviourGraph {

class TransferableBehaviour;

} // namespace BehaviourGraph

namespace Pathogen {

struct NavTileHandle;

} // namespace Pathogen

namespace Sk8 {

class AIGraph;
namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace LivingWorld {

class CensusMan; class Manager;
class Navigation;
class cLivingWorldCollision;
struct tAttribCache;

} // namespace LivingWorld

class Prop;

/// The transform and simulation state of a living world entity: current and target transforms,
/// velocity, viewport and player distances, entity/model keys and recipe, LOD and simulation levels,
/// cull state and colours.
struct tCoreEntityData
{
    /// Progress of an explicit cull request (RequestExplicitCull).
    enum eCullStatus
    {
        eCullStatus_Normal = 0,
        eCullStatus_Requested = 1,
        eCullStatus_Completed = 2,
    };

    rw::math::vpu::Matrix44Affine m_transform;
    rw::math::vpu::Matrix44Affine mTargetTransform;
    rw::math::vpu::Vector3 mActualVelocity;
    rw::math::vpu::Vector2 m_positionxz;
    LivingWorld::tDistanceStack mViewportDistance;
    LivingWorld::tDistanceStack mPlayerDistance;
    LivingWorld::eBaseEntityType mEntityType;
    unsigned __int64 mEntityKey;
    unsigned __int64 mModelKey;
    assman::cAssetID mRecipeID;
    LivingWorld::eLOSimType mCurrentLOSimType;
    LivingWorld::eLODType mCurrentLODType;
    bool bIsActingIndividually;
    bool bAllowCull;
    tCoreEntityData::eCullStatus mCullStatus;
    bool bExplicitUpdateRequested;
    unsigned char mColorIndex1;
    unsigned char mColorIndex2;

    // The entity type, keys and the explicit update flag are left for the entity to set (mRecipeID
    // starts as kInvalidAssetID through its own constructor).
    tCoreEntityData()
    {
        m_transform = rw::math::vpu::GetMatrix44Affine_Identity();
        mTargetTransform = rw::math::vpu::GetMatrix44Affine_Identity();
        mCurrentLOSimType = LivingWorld::eLOSimType_HiFI;
        mCurrentLODType = LivingWorld::eLODType_LoFI;
        mCullStatus = eCullStatus_Normal;
        bIsActingIndividually = true;
        bAllowCull = true;
        mColorIndex1 = 0;
        mColorIndex2 = 0;
    }

    // Puts the data back into a neutral state: identity transforms, an invalid entity type, zero
    // keys and default flags (the recipe and the LOD/simulation levels are kept).
    virtual ~tCoreEntityData()
    {
        m_transform = rw::math::vpu::GetMatrix44Affine_Identity();
        mTargetTransform = rw::math::vpu::GetMatrix44Affine_Identity();
        mEntityType = LivingWorld::eBaseEntityType_Invalid;
        mEntityKey = 0;
        mModelKey = 0;
        mCullStatus = eCullStatus_Normal;
        bIsActingIndividually = false;
        bAllowCull = true;
        bExplicitUpdateRequested = false;
        mColorIndex1 = 0;
        mColorIndex2 = 0;
    }
};

/// Base of every living world entity (pedestrian, vehicle, prop, ped group). On top of Entity it is a
/// behaviour sink (behaviour graph plug-ins) and steps through the living world update phases
/// (state graph, navigation, target transform, collisions, transform); its transform and state live
/// in a tCoreEntityData. LOD and simulation level follow the viewport distance (TestLODRange,
/// TestLOSRange).
class ILivingEntity : public Entity, public LivingWorld::IBehaviourSink
{
    // Prop::SetPropPosition (inline, 0x82B51DE8) writes m_pCoreData directly; AreaLock reads
    // mpLivingWorldCollision directly (its code matches the binary only that way, game213).
    friend class Prop;
    friend class AreaLock;
    friend class LivingWorld::CensusMan;    // reads and writes m_pCoreData's cull status directly
    friend class LivingWorld::Manager;      // prefetches m_pCoreData (the cache look-aheads)
    friend class Pedestrian;                // reads mpLivingWorldCollision directly (OnLOSimFrameRateSwitch, game313)

public:
    /// What the entity's behaviour is doing (debug draw state).
    enum eBehaviourState
    {
        eBehaviourState_NOPATH = 0,
        eBehaviourState_Wander = 1,
        eBehaviourState_Stop = 2,
        eBehaviourState_Group = 3,
        eBehaviourState_Avoid = 4,
        eBehaviourState_Vehicle = 5,
        eBehaviourState_NavToGroup = 6,
        eBehaviourState_Plugin = 7,
    };

    /// Per-entity debug text lines (up to maxLineNumber of maxBufferLineSize characters), drawn
    /// next to the entity; the list is allocated on first use.
    class tDebugLog
    {
    public:
        enum
        {
            maxBufferLineSize = 256,
            maxLineNumber = 8,
        };

        typedef eastl::fixed_string<char,256,0,eastl::allocator> str_t;
        typedef eastl::fixed_vector<eastl::fixed_string<char,256,0,eastl::allocator>,8,0,eastl::allocator> debugtextlist_t;
        eastl::fixed_vector<eastl::fixed_string<char,256,0,eastl::allocator>,8,0,eastl::allocator> *mpDebugTextList;

        tDebugLog()
        : mpDebugTextList(NULL)
        {
        }

        ~tDebugLog()
        {
            delete mpDebugTextList;
            mpDebugTextList = NULL;
        }

        void DebugDrawLog(Debug::DebugOverlay &debugOverlay, const rw::math::vpu::Vector3 &position, xcore::tRGBA color, float siteDistance);
    };

    enum
    {
        eMaxNumContainedProps = 8,
    };

private:
    tCoreEntityData *m_pCoreData;
    const LivingWorld::tRAINItemData *m_pRAINData;
    const LivingWorld::tAttribCache *m_pAttribData;
    BehaviourGraph::TransferableBehaviour *m_pPluginBehaviour;
    ILivingEntity *mpParentPedGroup;
    Prop *mContainedProps[8];
    unsigned int mNumContainedProps;
    LivingWorld::cLivingWorldCollision *mpLivingWorldCollision;
    LivingWorld::tEntityLivingWorldID mID;
    ILivingEntity::tDebugLog mDebugLog;
    bool m_bIsRenderReady;
    bool m_bPluginRemovalRequested;
protected:
    AIGraph *mpAIGraph;

public:
    ILivingEntity(LivingWorld::eBaseEntityType type, unsigned __int64 entityKey, unsigned __int64 modelKey);

    virtual ~ILivingEntity();

    virtual void Reset()
    {
    }

    virtual void InitModels(assman::cAssetID recipeID);

    virtual void DeInitModels();

    virtual void AddModelsToWorld(bool bAllowCollisionsWithWorld);

    virtual void RemoveModelsFromWorld();

    virtual void UpdateAttributes()
    {
    }

    virtual void CreateLivingWorldCollision();

    virtual void DestroyLivingWorldCollision();

    virtual void FillCollisionPartTargetTransforms(eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms, bool isFromPipe);

    virtual void FillWorldCollisionPartTargetTransforms(eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms);

    virtual void FillSkaterCollisionPartTargetTransforms(eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms);

    virtual void InitContainedProps();

    virtual void UpdateContainedPropTransforms();

    virtual bool IsSourcingPluginBehaviours();

    virtual void SetContainingEntity(ILivingEntity *pEntity)
    {
    }

    virtual ILivingEntity *GetContainingEntity()
    {
        return NULL;
    }

    virtual const ILivingEntity *GetContainingEntity() const
    {
        return NULL;
    }

    virtual void RequestBehaviourPluginRemovalDuringStateGraphUpdate();

    virtual void SetBehaviourPlugin(BehaviourGraph::TransferableBehaviour *pPlugin);

    virtual bool CanSetBehaviourPlugin(BehaviourGraph::TransferableBehaviour *pSource)
    {
        return true;
    }

    virtual BehaviourGraph::TransferableBehaviour *GetBehaviourPlugin() const
    {
        return m_pPluginBehaviour;
    }

    virtual void ForceUnRegisterOfPlugin();

    virtual void RequestAllSinksDeRegister();

    virtual bool ChallengeSystemCanCull() const
    {
        return true;
    }

    virtual void ReleaseNavMeshTile(Pathogen::NavTileHandle *pHandle)
    {
    }

    const LivingWorld::tEntityLivingWorldID &GetID() const
    {
        return mID;
    }

    // The behaviour sink type of an entity is its entity key.
    virtual unsigned __int64 GetType() const
    {
        return m_pCoreData->mEntityKey;
    }

    LivingWorld::eBaseEntityType GetEntityType() const
    {
        return m_pCoreData->mEntityType;
    }

    unsigned __int64 GetEntityKey() const
    {
        return m_pCoreData->mEntityKey;
    }

    unsigned __int64 GetModelKey() const
    {
        return m_pCoreData->mModelKey;
    }

    void SetRecipeID(assman::cAssetID recipeID)
    {
        m_pCoreData->mRecipeID = recipeID;
    }

    assman::cAssetID GetRecipeID() const
    {
        return m_pCoreData->mRecipeID;
    }

    virtual LivingWorld::Navigation *GetNavigation() const
    {
        return NULL;
    }

    virtual AIGraph *GetAIGraph()
    {
        return mpAIGraph;
    }

    const LivingWorld::tAttribCache *GetAttribData();

    virtual rw::math::vpu::Vector3 GetPosition() const
    {
        return m_pCoreData->m_transform.wAxis;
    }

    rw::math::vpu::Vector2 GetPositionXZ() const
    {
        return m_pCoreData->m_positionxz;
    }

    virtual rw::math::vpu::Matrix44Affine GetTransform() const
    {
        return m_pCoreData->m_transform;
    }

    const tCoreEntityData *GetCoreData() const
    {
        return m_pCoreData;
    }

    virtual rw::math::vpu::Vector3 GetVelocity() const
    {
        return m_pCoreData->mActualVelocity;
    }

    // The target transform's rows: x is the binormal, y the normal, z the heading, w the position.
    const rw::math::vpu::Matrix44Affine &GetTargetTransform() const
    {
        return m_pCoreData->mTargetTransform;
    }

    rw::math::vpu::Vector3 GetTargetBinormal() const
    {
        return m_pCoreData->mTargetTransform.xAxis;
    }

    rw::math::vpu::Vector3 GetTargetNormal() const
    {
        return m_pCoreData->mTargetTransform.yAxis;
    }

    rw::math::vpu::Vector3 GetTargetHeading() const
    {
        return m_pCoreData->mTargetTransform.zAxis;
    }

    rw::math::vpu::Vector3 GetTargetPosition() const
    {
        return m_pCoreData->mTargetTransform.wAxis;
    }

    virtual void SetAllowCull(bool bAllowCull)
    {
        m_pCoreData->bAllowCull = bAllowCull;
    }

    virtual bool GetAllowCull()
    {
        return m_pCoreData->bAllowCull;
    }

    unsigned char GetColorIndex1() const
    {
        return m_pCoreData->mColorIndex1;
    }

    void SetColorIndex1(unsigned char colorIndex1)
    {
        m_pCoreData->mColorIndex1 = colorIndex1;
    }

    unsigned char GetColorIndex2() const
    {
        return m_pCoreData->mColorIndex2;
    }

    void SetColorIndex2(unsigned char colorIndex2)
    {
        m_pCoreData->mColorIndex2 = colorIndex2;
    }

    virtual bool IsInitialized() const
    {
        return m_pCoreData != 0;
    }

    virtual bool IsRenderable() const
    {
        return m_bIsRenderReady;
    }

    virtual void SetIsRenderable(bool bIsRenderable)
    {
        m_bIsRenderReady = bIsRenderable;
    }

    virtual void SetTargetTransform(const rw::math::vpu::Matrix44Affine &targetTransform);

    virtual void SetTargetBinormal(const rw::math::vpu::Vector3 &targetBinormal)
    {
        m_pCoreData->mTargetTransform.xAxis = rw::math::vpu::Normalize(targetBinormal);
    }

    virtual void SetTargetNormal(const rw::math::vpu::Vector3 &targetNormal)
    {
        m_pCoreData->mTargetTransform.yAxis = rw::math::vpu::Normalize(targetNormal);
    }

    virtual void SetTargetHeading(const rw::math::vpu::Vector3 &targetHeading)
    {
        m_pCoreData->mTargetTransform.zAxis = rw::math::vpu::Normalize(targetHeading);
    }

    virtual void SetTargetPosition(const rw::math::vpu::Vector3 &targetPosition)
    {
        m_pCoreData->mTargetTransform.wAxis = targetPosition;
    }

    // Moves the target position in the ground plane: x and z from targetPosition, the height kept.
    virtual void SetTargetPositionXZ(const rw::math::vpu::Vector3 &targetPosition)
    {
        rw::math::vpu::Vector3 &position = m_pCoreData->mTargetTransform.wAxis;
        position.Set(targetPosition.GetX(), position.GetY(), targetPosition.GetZ());
    }

    virtual void DebugDraw(ILivingEntity::eBehaviourState state)
    {
    }

    virtual void FullFPSDebugDraw()
    {
    }

    virtual void Hack_ForcePositionToGroundPlane()
    {
    }

    virtual void PreStateGraphUpdate(const float dT);

    virtual void UpdateState(const float dT);

    virtual void PostStateGraphUpdate();

    virtual void PreNavigationUpdate()
    {
    }

    virtual void PostNavigationUpdate()
    {
    }

    virtual void PreUpdateTargetTransform()
    {
    }

    virtual void UpdateTargetTransform(const float) = 0;

    virtual void PostUpdateTargetTransform()
    {
    }

    virtual void PreCollisionUpdate()
    {
    }

    virtual void UpdateCollisions(const float dT);

    virtual void PostCollisionUpdate()
    {
    }

    virtual void PreUpdateTransform()
    {
    }

    virtual void UpdateTransform(const float dT);

    virtual void PostUpdateTransform();

    virtual void TransformNavRig()
    {
    }

    virtual void ValidateNavRigAgainstPhysics()
    {
    }

    virtual void ValidateNavRigAgainstPath()
    {
    }

    virtual void ValidateNavRigAgainstEntities()
    {
    }

    virtual void ValidateNavRigAgainstVehicles()
    {
    }

    virtual void OrientNavRigToWorldTopology()
    {
    }

    virtual void RegisterNavRig_BeginAddToBatch()
    {
    }

    virtual void ReceiveNavRigLineTestBatch()
    {
    }

    virtual void RegisterNavRig_EndAddToBatch()
    {
    }

    virtual void EvaluateNavModifiers()
    {
    }

    virtual void AddTestsToBatch(LivingWorld::tLineTestBatchEntry *batchEntry, unsigned int &batchIdx, unsigned int eMaxLineTestBatchSize)
    {
    }

    virtual void UpdateAnimationData(float dT)
    {
    }

    virtual const rw::math::vpu::Vector3 &GetHeadTrackingPointOfInterest() const
    {
        return m_pCoreData->mTargetTransform.wAxis;
    }

    LivingWorld::cLivingWorldCollision *GetLivingWorldCollision()
    {
        return mpLivingWorldCollision;
    }

    const LivingWorld::cLivingWorldCollision *GetLivingWorldCollision() const
    {
        return mpLivingWorldCollision;
    }

    void SetLivingWorldCollision(LivingWorld::cLivingWorldCollision *collision)
    {
        mpLivingWorldCollision = collision;
    }

    virtual void MSG_collisionnearby(ILivingEntity *collidedEntity, ePedCollisionForce force)
    {
    }

    virtual bool OnLOSimFrameRateSwitch(LivingWorld::eLOSimType fromType, LivingWorld::eLOSimType toType);

    virtual void OnLOSimFrameRateSwitched();

    virtual bool OnLODSwitch(LivingWorld::eLODType fromType, LivingWorld::eLODType toType);

    void UpdateDistanceToViewPort(const rw::math::vpu::VecFloat &magnitude, const rw::math::vpu::Vector3 &distance, const rw::math::vpu::Vector3 &normal, unsigned int idx)
    {
        m_pCoreData->mViewportDistance.Set(magnitude, distance, normal, idx);
    }

    const LivingWorld::tDistanceStack &GetPreCalculatedPlayerDistances() const
    {
        return m_pCoreData->mPlayerDistance;
    }

    const LivingWorld::tDistanceStack &GetPreCalculatedViewportDistances() const;

    void UpdateDistanceToPlayer(const rw::math::vpu::VecFloat &magnitude, const rw::math::vpu::Vector3 &distance, const rw::math::vpu::Vector3 &normal, unsigned int idx)
    {
        m_pCoreData->mPlayerDistance.Set(magnitude, distance, normal, idx);
    }

    virtual void GetSerializable(eastl::fixed_vector<ILivingEntity const *,340,0,eastl::allocator> &serializable) const;

    virtual ILivingEntity::tDebugLog &GetDebugLog()
    {
        return mDebugLog;
    }

    virtual bool DoWorldCollisions()
    {
        return false;
    }

    virtual bool DoWorldCollisionsOnlyInHiFi()
    {
        return false;
    }

    virtual bool DoSkaterCollisions()
    {
        return false;
    }

    virtual void UpdateIntent()
    {
    }

    void SetLOSimType(LivingWorld::eLOSimType type)
    {
        m_pCoreData->mCurrentLOSimType = type;
    }

    LivingWorld::eLOSimType GetLOSimType() const
    {
        return m_pCoreData->mCurrentLOSimType;
    }

    void SetLODType(LivingWorld::eLODType type)
    {
        m_pCoreData->mCurrentLODType = type;
    }

    LivingWorld::eLODType GetLODType() const
    {
        return m_pCoreData->mCurrentLODType;
    }

    void RequestExplicitCull();

    tCoreEntityData::eCullStatus GetCullStatus() const
    {
        return m_pCoreData->mCullStatus;
    }

    void SetExplicitUpdateNextFrame(bool bExplicitUpdateNextFrame)
    {
        m_pCoreData->bExplicitUpdateRequested = bExplicitUpdateNextFrame;
    }

    bool HasExplicitUpdateRequested()
    {
        return m_pCoreData->bExplicitUpdateRequested;
    }

    virtual void LoadAIGraph(const char *szAIGraphFileName);

    virtual void SetParentPedGroup(ILivingEntity *pParentPedGroup)
    {
        mpParentPedGroup = pParentPedGroup;
    }

    virtual ILivingEntity *GetParentPedGroup() const
    {
        return mpParentPedGroup;
    }

    void SetIsActingIndividually(bool bisindividual)
    {
        m_pCoreData->bIsActingIndividually = bisindividual;
    }

    bool IsActingIndividually()
    {
        return m_pCoreData->bIsActingIndividually;
    }

    void SetRAINData(const LivingWorld::tRAINItemData *pRAINData)
    {
        m_pRAINData = pRAINData;
    }

    const LivingWorld::tRAINItemData *GetRAINData()
    {
        return m_pRAINData;
    }

    virtual void ForceBreakOffChase()
    {
    }

    virtual bool IsBreakOffChaseForced() const
    {
        return false;
    }

    virtual bool IsOnRoadNetwork() const
    {
        return m_pRAINData != NULL
            && m_pRAINData->mpRAINItem != NULL
            && (m_pRAINData->mpRAINItem->GetType() == LivingWorld::eRAINItemType_Road
                || m_pRAINData->mpRAINItem->GetType() == LivingWorld::eRAINItemType_Intersection);
    }

    virtual bool IsOnIntersection() const
    {
        return m_pRAINData != NULL
            && m_pRAINData->mpRAINItem != NULL
            && m_pRAINData->mpRAINItem->GetType() == LivingWorld::eRAINItemType_Intersection;
    }

    virtual rw::math::vpu::VecFloat GetWidth() const;

    virtual rw::math::vpu::VecFloat GetHeight() const;

    virtual rw::math::vpu::VecFloat GetLength() const;

    virtual void OnInitialize()
    {
    }

    virtual void OnDeInitalize()
    {
    }

    // The simulation level for the distance to the (first) viewport: none beyond the low radius,
    // full up to the high radius, reduced in between.
    LivingWorld::eLOSimType TestLOSRange() const
    {
        if (m_pCoreData->mViewportDistance.mMagnitude[0] > m_pAttribData->lo_losim_radius)
            return LivingWorld::eLOSimType_NoFI;
        return m_pCoreData->mViewportDistance.mMagnitude[0] <= m_pAttribData->hi_losim_radius
            ? LivingWorld::eLOSimType_HiFI : LivingWorld::eLOSimType_LoFI;
    }

    // The model level of detail for the viewport distance, with the LOD radii.
    LivingWorld::eLODType TestLODRange() const
    {
        if (m_pCoreData->mViewportDistance.mMagnitude[0] > m_pAttribData->lo_lodradius)
            return LivingWorld::eLODType_NoFI;
        return m_pCoreData->mViewportDistance.mMagnitude[0] <= m_pAttribData->hi_lodradius
            ? LivingWorld::eLODType_HiFI : LivingWorld::eLODType_LoFI;
    }

    virtual bool PluginRemovalRequested() const
    {
        return m_bPluginRemovalRequested;
    }

protected:
    Prop *GetContainedProp(unsigned int cx);

private:
    void SetCullStatus(tCoreEntityData::eCullStatus status)
    {
        m_pCoreData->mCullStatus = status;
    }

    virtual void SetPosition(const rw::math::vpu::Vector3 &pos);

    virtual void SetTransform(const rw::math::vpu::Matrix44Affine &transform);
};

namespace LivingWorldEntity {

extern unsigned int NextEntityID;

} // namespace LivingWorldEntity
} // namespace Sk8

#endif // LIVINGWORLD_ENTITY_ILIVINGENTITY_H
