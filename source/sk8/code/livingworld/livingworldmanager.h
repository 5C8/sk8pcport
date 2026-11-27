// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The living world manager: owns and updates the ambient pedestrians, vehicles, props and groups
/// (census, LOD execution groups, navigation, animation, spatial lookups, line test batches).
#ifndef LIVINGWORLD_LIVINGWORLDMANAGER_H
#define LIVINGWORLD_LIVINGWORLDMANAGER_H
#pragma once

#include "censusman.h"
#include "executiongroup.h"
#include "livingworldanimmanager.h"
#include "livingworlddebugharness.h"
#include "livingworldwaypointactivationmanager.h"
#include "meshman.h"
#include "modelman.h"
#include "rainman.h"
#include "livingworld/animviewer/livingworldanimviewer.h"
#include "livingworld/debug/livedev.h"
#include "livingworld/impl/censustargetcache.h"
#include "state/transferable/behaviourman.h"
#include "livingworld_ai/state/chasemanager.h"
#line 21
namespace rw { namespace collision { struct VolumeLineSegIntersectResult; } }
namespace BehaviourGraph {

class TransferableBehaviour;

} // namespace BehaviourGraph
namespace pegasus { struct tWayPointData; }
namespace Pathogen {

struct NavTileHandle;

} // namespace Pathogen

namespace Sk8 {
namespace Debug {

class DebugOverlay;
class GraphHandle;
} // namespace Debug
namespace Physics { class LineTestBatch; }
namespace LivingWorld {

class ChaseManager;
struct Memory;
struct tVehicleLineTestBatchEntry;
class DoubleBuffer_PhysicsLineTestBatch;
} // namespace LivingWorld
class ActorTracker;
class PedGroup;
class Pedestrian;
class Vehicle;

} // namespace Sk8

class cMsgWorldPainter_KeyChange;
namespace xcore {

class MemCategoryID;

} // namespace xcore

namespace Sk8 {
namespace LivingWorld {

/// Most living world entities (pedestrians and vehicles) at once (PDB constant, no storage).
const unsigned int kMaxLivingWorldEntities = 340;

/// The living world manager: entity lists and lookup maps, the census, the LOD execution groups that
/// schedule the per-entity update tasks (Task_*), spatial KD-trees and the shared line test batches.
class Manager : public MemBase
{
    friend class CensusMan; friend class RAINMan;   // spawn/cull through the entity lists, maps and LOS list; RAINMan walks the entity list
    typedef Sk8::util::tListProxy<Sk8::ILivingEntity> proxy_t;
    typedef eastl::fixed_hash_map<assman::cAssetID,pegasus::tWayPointData const *,128,129,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> waypointChunkIDMap_t;
public:
    /// Size of the vehicle line test batch (sVehicleLineTestBatch).
    enum
    {
        eMaxVehicleLineTestBatchSize = 75,
    };

    static DoubleBuffer_PhysicsLineTestBatch *sPedestrianPhysicsLineTestBatch;
    static unsigned int sVehicleLineTestBatchIdx;
    static tVehicleLineTestBatchEntry sVehicleLineTestBatch[75];
    static Sk8::Physics::LineTestBatch sVehicleWorldLineTestBatch;
private:
    Memory *mMemory;
    eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> mPreFrameTargetList;
    eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> mExecutionTargetList;
    ExecutionGroup mNoFi_ExecutionGroup;
    ExecutionGroup mHiFi_ExecutionGroup;
    ExecutionGroup mLoFi_ExecutionGroup;
    eastl::fixed_list<Sk8::ILivingEntity *,340,0,eastl::allocator> mAllLivingWorldEntities;
    eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> mAllPedestrianEntities;
    eastl::fixed_list<Sk8::ILivingEntity *,340,0,eastl::allocator> mAllVehicles;
    eastl::fixed_list<Sk8::ILivingEntity *,340,0,eastl::allocator> mAllPropEntities;
    eastl::fixed_list<Sk8::ILivingEntity *,340,0,eastl::allocator> mAllGroups;
    eastl::fixed_hash_map<unsigned int,Sk8::Pedestrian *,60,61,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator> mPedestrianMap;
    eastl::fixed_hash_map<unsigned int,Sk8::ILivingEntity *,340,341,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator> mPropMap;
    eastl::fixed_hash_map<unsigned int,Sk8::ILivingEntity *,340,341,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator> mVehicleMap;
    eastl::fixed_hash_map<unsigned int,Sk8::ILivingEntity *,340,341,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator> mGroupMap;
    eastl::fixed_hash_map<unsigned __int64,Sk8::Prop *,256,257,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> mWaypointGUIDMap;
    eastl::fixed_hash_map<assman::cAssetID,pegasus::tWayPointData const *,128,129,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> mWaypointChunkIDMap;
    CensusMan mCensusMan;
    MeshMan mMeshMan;
    CensusTargetCache mCensusTargetCache;
    RAINMan mRAINMan;
    ModelMan mModelMan;
    LiveDev mLiveDev;
    ChaseManager *mpChaseManager;
    static BehaviourMan mBehaviourMan;
    KDTree<Sk8::util::tListProxy<Sk8::ILivingEntity>,rw::math::vpu::Vector2,2> m_pedestriantree;
    KDTree<Sk8::util::tListProxy<Sk8::ILivingEntity>,rw::math::vpu::Vector2,2> m_vehicletree;
    KDTree<Sk8::util::tListProxy<Sk8::ILivingEntity>,rw::math::vpu::Vector2,2> m_proptree;
    static Sk8::util::tListProxy<Sk8::ILivingEntity> sproxyList[340];
    Attrib::Gen::debugmanager mDebugAttribs;
    cLivingWorldAnimManager mAnimManager;
    cLivingWorldWaypointActivationManager mWaypointActivationManager;
    cLivingWorldAnimViewer mAnimViewer;
    Sk8::tPedestrianAnimConstructInfo mPedAnimConstructInfo;
    unsigned int behaviourevaluateframesavertimer;
    static unsigned int livingworldlinetestcountperframe;
    xcore::StopWatch mFrameTimer;
    float mFrameTimeHistory[10];
    Sk8::ActorTracker *mpActorTracker;
    LivingWorldDebugHarness mDebugHarness;

public:
    void TestWorldPainterKeyChangeMessageHandler(const cMsgWorldPainter_KeyChange &msg);

    Manager();

    virtual ~Manager();

    virtual void Init();

    virtual void DeInit();

    void Reset(bool force);

    void ForceAllPluginsUnregistered();

    void UpdateAIAnim(float dT);

    void UpdateSyncAnim(float dT);

    void UpdateVehiclesRawTransforms(float dT);

    void UpdatePedestriansRawTransforms(float dT);

    void UpdatePostTransforms(float dT);

    void UpdateAnimPostAdjust(float dT);

    void UpdateHeadTracking(float dT);

    void VehiclesCreateLineTestBatch();

    void VehiclesProcessLineTestBatch();

    void VehiclesUpdateTargetRAINInfo(float dT);

    void VehiclesUpdateWheelAnimInfo(float dT);

    MeshMan &GetMeshMan() { return mMeshMan; }
    CensusMan &GetCensusMan() { return mCensusMan; }

    LiveDev &GetLiveDev() { return mLiveDev; }

    const RAINMan &GetRAINMan() const { return mRAINMan; }
    RAINMan &GetRAINMan() { return mRAINMan; }
    const ModelMan &GetModelMan() const;
    ModelMan &GetModelMan() { return mModelMan; }

    Memory &GetLWMemory() { return *mMemory; }
    ChaseManager &GetChaseManager() { return *mpChaseManager; }
    cLivingWorldWaypointActivationManager &GetWaypointManager() { return mWaypointActivationManager; }

    const Sk8::tPedestrianAnimConstructInfo &GetPedestrianConstructionInfo() { return mPedAnimConstructInfo; }
    void IncrementPedestrianMotionGraphPoolIndex();

    const cLivingWorldAnimManager &GetLivingWorldAnimManager() const { return mAnimManager; }
    cLivingWorldAnimManager &GetLivingWorldAnimManager() { return mAnimManager; }

    void RegisterWaypointData(assman::cAssetID assetID, bool bSendMessage);

    void DeRegisterWaypointData(assman::cAssetID assetID, bool bSendMessage);

    void PreLoadStateGraphs();

    void GetPedestriansWithinRange(const rw::math::vpu::Vector2 &point, float radius, unsigned int maxEntities, Sk8::ILivingEntity **pArray, float *distanceArray, unsigned int &numEntities);

    void GetVehiclesWithinRange(const rw::math::vpu::Vector2 &point, float radius, unsigned int maxEntities, Sk8::ILivingEntity **pArray, float *distanceArray, unsigned int &numEntities);

    bool DoesAnyVehicleIntersectSphere(const rw::math::vpu::Vector3 &pos, rw::math::vpu::VecFloat radius);

    bool DoesAnyPedestrianIntersectSphere(const rw::math::vpu::Vector3 &pos, rw::math::vpu::VecFloat radius);

    bool IsPositionInsideAnyVehicle(const rw::math::vpu::Vector3 &testPos);

    void GetPropsWithinRange(const rw::math::vpu::Vector2 &point, float radius, unsigned int maxEntities, Sk8::ILivingEntity **pArray, float *distanceArray, unsigned int &numEntities);

    void AddToManager(Sk8::PedGroup &group);

    void AddToManager(Sk8::Prop &prop);

    void AddToManager(Sk8::Pedestrian &ped);

    void AddToManager(Sk8::Vehicle &vehicle);

    static void ComputeDistances(Sk8::ILivingEntity &pEntity, const rw::math::vpu::Vector3 &cameraPosition, const rw::math::vpu::Vector3 &playerPos);

    static rw::math::vpu::Vector3 RandomPosition(const rw::math::vpu::Vector3 &relativePos, float innerRadii, float outerRadii);

    static float LWRand();

    Sk8::Vehicle *GetVehicle(unsigned int index);

    Sk8::Pedestrian *GetPedestrian(unsigned int index);

    Sk8::Prop *GetProp(unsigned int index);

    Sk8::WaypointGroup *GetWaypointByGUID(unsigned __int64 guid);

    Sk8::Pedestrian *GetJuicePedestrian(unsigned int id);

    static BehaviourMan &GetBehaviourMan() { return mBehaviourMan; }

    /// Looks up the census target (cached attributes) of a model key; profiled (PROFILE_SCOPE passes __LINE__ 228).
    const tAttribCache *GetCensusTarget(unsigned __int64 modelKey)
    {
#line 228
        PROFILE_SCOPE(GetCensusTarget);
        return mCensusTargetCache.GetCensusTarget(modelKey);
    }

    void GetSerializable(eastl::fixed_vector<Sk8::ILivingEntity const *,340,0,eastl::allocator> &serializable) const;

    Attrib::Gen::debugmanager &GetDebugAttribs();

    void ClearSpacialLookups();

    void UpdateSpacialLookups();

    void RefreshExecutionTargetsForThisFrame(float explicitdT);

    void RequestAllCull();

    void RequestCensusManagedCull();

    void FullFPSDebugDraw();

    bool DoBehaviourPluginTransfer(IBehaviourSource *pSource, ::BehaviourGraph::TransferableBehaviour *tb, Sk8::ILivingEntity *pEntity);

    void ReleaseNavMeshTile(Pathogen::NavTileHandle *pHandle);

    void UpdatePedestrianAudibles();

    Sk8::ActorTracker *GetActorTracker() { return mpActorTracker; }

    LivingWorldDebugHarness &GetDebugHarness() { return mDebugHarness; }

    static void Task_UpdateKeyDistances(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList, const rw::math::vpu::Vector3 &cameraPosition, const rw::math::vpu::Vector3 &playerPos);

    static void Task_UpdateStateGraphs(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_UpdateNavigation(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_HackPedestriansLineTests(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_UpdateIntents(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_SetRenderable(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_PreNavigation(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_SeekNavigation(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_AStarNavigation(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_NavigationDoUpdate(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_PostNavigation(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_TransformNavRigs(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_ValidateNavRigs(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_ProcessNavRigLineTestBatch(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_DistributeNavRigLineTestResults(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_OrientNavRigsToWorld(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_CreatePhysicsNavRigLineTestBatch(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_ProcessPhysicsNavRigLineTestBatch(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_ReceivePhysicsNavRigLineTestBatch(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static void Task_EvaluateNavModifiers(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList);

    static rw::math::vpu::Vector3 ValidateYWithPhysicsLineTest(const rw::math::vpu::Vector3 &position, float fLineOffsetLength, rw::math::vpu::Vector3 &groundNormal, bool &bTestValid, bool bChooseLowestY);

    static bool TestLineWithPhysicsLineTest(rw::math::vpu::VecFloat fatness, const rw::math::vpu::Vector3 &startPos, const rw::math::vpu::Vector3 &endPos, float &distance, Sk8::Debug::DebugOverlay *pDebugOverlay);

    static bool TestLineWithPhysicsLineTest(const rw::collision::VolumeLineSegIntersectResult *pGroundProjection, rw::math::vpu::VecFloat fatness, const rw::math::vpu::Vector3 &startPos, const rw::math::vpu::Vector3 &endPos, float &distance, Sk8::Debug::DebugOverlay *pDebugOverlay);

    eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &GetAllPedestrianList() { return mAllPedestrianEntities; }

    const cLivingWorldAnimViewer &GetLivingWorldAnimViewer() const { return mAnimViewer; }
    cLivingWorldAnimViewer &GetLivingWorldAnimViewer() { return mAnimViewer; }

    static void DebugSpawnAllCharacters();

private:
    virtual void InitMemory();

    void DeInitMemory();

    void InitPropData();

    void DeInitPropData();

    static void ExecutionTargetCacheLookAhead(tExecutionTarget *it, tExecutionTarget *end);

    static void LivingEntityCacheLookAhead(eastl::ListIterator<Sk8::Pedestrian *,Sk8::Pedestrian * *,Sk8::Pedestrian * &> it, eastl::ListIterator<Sk8::Pedestrian *,Sk8::Pedestrian * *,Sk8::Pedestrian * &> end);

    static void LivingEntityCacheLookAhead(eastl::ListIterator<Sk8::ILivingEntity *,Sk8::ILivingEntity * *,Sk8::ILivingEntity * &> it, eastl::ListIterator<Sk8::ILivingEntity *,Sk8::ILivingEntity * *,Sk8::ILivingEntity * &> end);

    void UpdateAnimManager(float dT);

    void UpdateLOSLODAndVisibility();

    void EvaluateTransferableBehaviours();

    void RemoveFromLOSList(Sk8::ILivingEntity &pEntity);

    void AddToLOSList(Sk8::ILivingEntity &pEntity);

    static void UpdateTargetTransforms(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &entityList, float dT);

    static void UpdateTargetTransforms(eastl::fixed_list<Sk8::ILivingEntity *,340,0,eastl::allocator> &entityList, float dT);

    void UpdateTargetTransforms(float dT);

    void UpdateTransforms(float dT);

    void ResetEntityCollisionFlags(float dT);

    void UpdateAllCollisions(float dT);

    void UpdateEntitiesPreFrame(float explicitdT);

    void UpdateEntitiesCurrentFrame(float dT);

    void Draw();

    void DEBUGINIT();

    void EvalFrameTime();

    void InitLivingWorldAnim();
};

/// The living world's memory: one fixed-size block store (Sk8::MemStore) per kind of entity data,
/// allocated from the LivingWorld memory category.
struct Memory
{
    /// The block stores, one per kind of entity data.
    enum eMemStore
    {
        eMemStore_Main = 0,
        eMemStore_Prop = 1,
        eMemStore_Vehicle = 2,
        eMemStore_CoreTransforms = 3,
        eMemStore_NavRig = 4,
        eMemStore_Intent = 5,
        eMemStore_AIState = 6,
        eMemStore_AnimData = 7,
        eMemStore_CollisionObjectData = 8,
        eMemStore_PostAdjustData = 9,
        eMemStore_HeadTracking = 10,
        eMemStore_SpatialAdjust = 11,
        eMemStore_NUMDATASTORES = 12,
    };

private:
    Sk8::MemStore mMemStore[12];

public:
    char *RequestBlock(Memory::eMemStore mem)
    {
        return mMemStore[mem].RequestBlock();
    }

    void FreeBlock(Memory::eMemStore mem, void *ptr)
    {
        mMemStore[mem].FreeBlock(ptr);
    }

    void Init(Memory::eMemStore mem, unsigned int maxMemberSize, unsigned int maxMemberCount, const char *debug_name)
    {
        mMemStore[mem].Init(maxMemberSize, maxMemberCount, kMemCategory_LivingWorld, debug_name);
    }

    void Reset(Memory::eMemStore mem);

    void DeInit(Memory::eMemStore mem)
    {
        mMemStore[mem].DeInit();
    }

    void MemoryStatistics(Sk8::Debug::DebugOverlay &debugOverlay);

    void PreFetch(Memory::eMemStore mem)
    {
        mMemStore[mem].PreFetch();
    }
};

/// One vehicle line test of the batch (Manager::sVehicleLineTestBatch): the segment and the vehicle it is for.
struct tVehicleLineTestBatchEntry
{
    rw::math::vpu::Vector3 start;
    rw::math::vpu::Vector3 end;
    Sk8::Vehicle *pVehicle;

    tVehicleLineTestBatchEntry()
    {
    }

    virtual ~tVehicleLineTestBatchEntry()
    {
    }
};

void RequestAllCull(void *formal);

void ReloadEntities(void *pPtr);

unsigned __int64 GetDebugType();

void DebugSpawn_DoDebugNavMeshWaypointSpawn(void *formal);

void DebugSpawn_SpawnNinetySeven(void *formal);

void DebugSpawnAllCharacterTypes(void *ptr);

extern Sk8::Debug::GraphHandle gCensusHandle;
extern Sk8::Debug::GraphHandle gEntitiesUpdatedHandle;
extern Sk8::Debug::GraphHandle gCensusVehicleHandle;
extern Sk8::Debug::GraphHandle gCensusPedHandle;
extern Sk8::Debug::GraphHandle gCensusPropHandle;
extern Sk8::Debug::GraphHandle gLWLineTestGraphHandle;
extern Sk8::Debug::GraphHandle gFRAMESAVERPedsHandle;
extern Sk8::Debug::GraphHandle gFRAMESAVERVehiclesHandle;
extern Sk8::Debug::GraphHandle gLWSimFrameTime;
extern Sk8::Debug::GraphHandle gLWNavRigLineTestsHandle;

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_LIVINGWORLDMANAGER_H
