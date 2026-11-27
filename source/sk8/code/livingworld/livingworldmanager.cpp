// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The living world manager: entity lists and lookups, census, LOD execution groups and their per-entity update tasks.
#include "livingworldmanager.h"

#include "assets/gameassetmanager.h"
#include "camera/cameramanager.h"
#include "challenge/activitymanager.h"
#include "challenge/challengecharactermanager.h"
#include "challenge/sk8challengesystem.h"
#include "challenge/stategraph/activity.h"
#include "debug/debuggraph.h"
#include "EASTL/sort.h"
#include "entity/actor.h"
#include "gametalk/gametalk.h"
#include "generated/attribsys/classes/livingworld_entities.h"
#include "generated/eventsys/messages/cmsgwaypointgroupadded.h"
#include "generated/eventsys/messages/cmsgwaypointgroupremoved.h"
#include "generated/eventsys/messages/cmsgworldpainter_keychange.h"
#include "interfaces/icamera.h"
#include "juice/juicehookmanager.h"
#include "livingworld/collision/livingworldcollision.h"
#include "livingworld/entity/pedgroup/pedgroup.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/headtracking/livingworldheadtracking.h"
#include "livingworld/livingworldanimdata.h"
#include "livingworld/postadjust/livingworldpostadjust.h"
#include "livingworld/util/doublebuffer_physicslinetestbatch.h"
#include "livingworld/util/geotests.h"
#include "livingworld_ai/pathogen/meshstore.h"
#include "livingworld_ai/pathogen/navrig.h"
#include "livingworld_ai/pathogen/navrigvalidator.h"
#include "livingworld_ai/pathogen/solver.h"
#include "livingworld_ai/prop/actortracker.h"
#include "livingworld_ai/state/chasemanager.h"
#include "livingworld_ai/waypoint/waypointgroup.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_audio.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/physicsbody.h"
#include "physics/physicsisland.h"
#include "physics/physicsutility.h"
#include "physics/physicsworld.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"
#include "scaffold/attrib/attribsysutils.h"
#include "sim/sim.h"
#include "state/statecache.h"
#include "state/statehierarchicalcontroller.h"

#include <string.h>
#include <winnt.h>
#include <xtl.h>

namespace Sk8 {
namespace LivingWorld {

#define LIVINGWORLD_COLLECTION_KEY 0xF97B9086CAA50C53ull    // Attrib::StringToKey("livingworld")

typedef SingletonHolder<Sk8::Debug::Graph, DynamicMemorySingletonTypeTraits<Sk8::Debug::Graph> > TheDebugGraph;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

// Debug graph handles of the living world (census counts, line tests, frame time).
Sk8::Debug::GraphHandle gCensusHandle;
Sk8::Debug::GraphHandle gEntitiesUpdatedHandle;
Sk8::Debug::GraphHandle gCensusVehicleHandle;
Sk8::Debug::GraphHandle gCensusPedHandle;
Sk8::Debug::GraphHandle gCensusPropHandle;
Sk8::Debug::GraphHandle gLWLineTestGraphHandle;
Sk8::Debug::GraphHandle gFRAMESAVERPedsHandle;
Sk8::Debug::GraphHandle gFRAMESAVERVehiclesHandle;
Sk8::Debug::GraphHandle gLWSimFrameTime;
Sk8::Debug::GraphHandle gLWNavRigLineTestsHandle;

/**
  \brief Debug menu command: asks the living world manager to cull every entity.
*/
// 0x82AEEA60
void RequestAllCull(void *)
{
    TheSimulation::Get().GetLivingWorldManager().RequestAllCull();
}

/**
  \brief Debug menu command: flushes the state graph cache, then culls every entity so they respawn with
         freshly loaded state graphs.
  \param pPtr  The command's argument, passed on to RequestAllCull.
*/
// 0x82AEEB10
void ReloadEntities(void *pPtr)
{
    TheSimulation::Get().GetStateGraphCache().Flush();
    RequestAllCull(pPtr);
}

/**
  \brief The model key of the pedestrian type the DebugSpawn_SpawnType console variable selects.
  \return  The model key; business_male01's key when the selection is out of range.
*/
// 0x82ACA1C8
unsigned __int64 GetDebugType()
{
    unsigned __int64 modelKey = Attrib::StringToKey("business_male01");
    switch (DebugSpawn_SpawnType)
    {
        // The case order is the source's (the adult females come before the adult males).
        case 0:  modelKey = Attrib::StringToKey("business_male01"); break;
        case 1:  modelKey = Attrib::StringToKey("business_female01"); break;
        case 2:  modelKey = Attrib::StringToKey("jock01"); break;
        case 3:  modelKey = Attrib::StringToKey("jock02"); break;
        case 4:  modelKey = Attrib::StringToKey("jock03"); break;
        case 5:  modelKey = Attrib::StringToKey("granny01"); break;
        case 6:  modelKey = Attrib::StringToKey("security01"); break;
        case 7:  modelKey = Attrib::StringToKey("teenage_male01"); break;
        case 8:  modelKey = Attrib::StringToKey("teenage_female01"); break;
        case 9:  modelKey = Attrib::StringToKey("teenage_female02"); break;
        case 12: modelKey = Attrib::StringToKey("adult_female01"); break;
        case 13: modelKey = Attrib::StringToKey("adult_female02"); break;
        case 10: modelKey = Attrib::StringToKey("adult_male01"); break;
        case 11: modelKey = Attrib::StringToKey("adult_male02"); break;
    }

    return modelKey;
}

/**
  \brief Debug menu command: spawning pedestrians on nav mesh waypoints (empty in this build).
*/
// 0x82ACA318
void DebugSpawn_DoDebugNavMeshWaypointSpawn(void *)
{
}

/**
  \brief Debug menu command: spawns kNumEntitiesToSpawn pedestrians of the DebugSpawn_SpawnType type in a
         grid six wide, starting 20 m in front of the local skater.
*/
// 0x82B18138
void DebugSpawn_SpawnNinetySeven(void *)
{
    Random::Unlock();
    Actor *pSkater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
    if (pSkater != NULL)
    {
        rw::math::vpu::Matrix44Affine transform = pSkater->GetTransform();

        const unsigned int numToSpawn = kNumEntitiesToSpawn;
        const rw::math::vpu::VecFloat fWidth(6.0f);     // pedestrians per row
        const rw::math::vpu::VecFloat spacing(3.0f);
        const rw::math::vpu::Vector3 origin = transform.GetW() + rw::math::vpu::Normalize(transform.GetZ()) * 20.0f;
        // The rows are centred on the skater's x axis.
        const rw::math::vpu::VecFloat startX = ((float)numToSpawn * -1.0f / fWidth) * 0.5f;
        const rw::math::vpu::Vector3 xAxis = rw::math::vpu::Normalize(transform.GetX());
        const rw::math::vpu::Vector3 zAxis = rw::math::vpu::Normalize(transform.GetZ());
        rw::math::vpu::VecFloat x = startX;
        rw::math::vpu::VecFloat z(0.0f);

        for (unsigned int i = 0; i < numToSpawn; ++i)
        {
            if (rw::math::vpu::Modulo(rw::math::vpu::VecFloat((float)i), fWidth) == 0.0f)
            {
                // Next row.
                x = startX;
                z += spacing;
            }
            else
            {
                x += spacing;
            }

            transform.SetW(origin + xAxis * x + zAxis * z);
            TheSimulation::Get().GetLivingWorldManager().GetCensusMan().SpawnByType(eBaseEntityType_PEDESTRIANTYPE, GetDebugType(), transform, false, false, true, true);
        }
    }
}

/**
  \brief Debug menu command: culls everything, then spawns one pedestrian of every pedestrian entity that is
         available in the anim viewer, in a line across the local skater's view 20 m ahead.
  \param ptr  The command's argument, passed on to RequestAllCull.
*/
// 0x82B18648
void DebugSpawnAllCharacterTypes(void *ptr)
{
    Random::Unlock();
    RequestAllCull(ptr);
    Actor *pSkater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
    if (pSkater != NULL)
    {
        rw::math::vpu::Matrix44Affine transform = pSkater->GetTransform();

        eastl::vector<unsigned __int64> pedestrianEntities;
        AttribSysUtils::GetLeafCollections(Attrib::Gen::livingworld_entities::ClassKey(), 0x5B6A0051DD6A295Cull /* Attrib::StringToKey("pedestrians") */, pedestrianEntities);

        const unsigned int numEntities = pedestrianEntities.size();
        const rw::math::vpu::Vector3 xAxis = rw::math::vpu::Normalize(transform.GetX());
        // The line is centred on the skater, 1.5 m between pedestrians.
        rw::math::vpu::Vector3 position = transform.GetW() - xAxis * (float)numEntities * 1.5f;
        for (unsigned int i = 0; i < numEntities; ++i)
        {
            Attrib::Gen::livingworld_entities pedestrianEntity(pedestrianEntities[i], 0);
            if (pedestrianEntity.AvailableInAnimViewer())
            {
                transform.SetW(position + rw::math::vpu::Normalize(transform.GetZ()) * 20.0f);
                position += xAxis;
                TheSimulation::Get().GetLivingWorldManager().GetCensusMan().SpawnByType(eBaseEntityType_PEDESTRIANTYPE, pedestrianEntities[i], transform, false, true, true, true);
            }
        }
    }
}

/**
  \brief World painter key change handler (empty in this build).
*/
// 0x82ACA320
void Manager::TestWorldPainterKeyChangeMessageHandler(const cMsgWorldPainter_KeyChange &)
{
}

/**
  \brief A random number from the simulation's random stream.
  \return  A value in [0, 1).
*/
// 0x82AE2318
float Manager::LWRand()
{
    return (float)TheSimulation::Get().GetRandomValue() * (1.0f / 4294967296.0f);
}

DoubleBuffer_PhysicsLineTestBatch *Manager::sPedestrianPhysicsLineTestBatch;
unsigned int Manager::sVehicleLineTestBatchIdx;
unsigned int Manager::livingworldlinetestcountperframe;
Sk8::Physics::LineTestBatch Manager::sVehicleWorldLineTestBatch;
tVehicleLineTestBatchEntry Manager::sVehicleLineTestBatch[Manager::eMaxVehicleLineTestBatchSize];
BehaviourMan Manager::mBehaviourMan;
Manager::proxy_t Manager::sproxyList[kMaxLivingWorldEntities];

/**
  \brief Builds the manager: execution groups sized from the console variables, the census and the other
         sub-managers, and the debug graph channels of the living world.
*/
// 0x82B1BF08
Manager::Manager()
: mNoFi_ExecutionGroup(kNoFiFrameCount),
  mHiFi_ExecutionGroup(kHiFiFrameCount),
  mLoFi_ExecutionGroup(kLoFiFrameCount),
  mDebugAttribs(LIVINGWORLD_COLLECTION_KEY, 0),
  behaviourevaluateframesavertimer(0),
  mFrameTimer(rw::core::timer::Stopwatch::UnitsMilliseconds),
  mpActorTracker(NULL)
{
    gCensusHandle = TheDebugGraph::Instance().CreateChannel("Total Entity Counts", xcore::tRGBA::kPurple);
    gEntitiesUpdatedHandle = TheDebugGraph::Instance().CreateChannel("Entity Updates/Frame", xcore::tRGBA::kBlue);
    gCensusVehicleHandle = TheDebugGraph::Instance().CreateChannel("Vehicle Counts", xcore::tRGBA::kOrange);
    gCensusPedHandle = TheDebugGraph::Instance().CreateChannel("Pedestrian Counts", xcore::tRGBA::kGreen);
    gCensusPropHandle = TheDebugGraph::Instance().CreateChannel("Prop Counts", xcore::tRGBA::kYellow);
    gLWLineTestGraphHandle = TheDebugGraph::Instance().CreateChannel("LW Line Test Counts", xcore::tRGBA::kRed);
    gLWNavRigLineTestsHandle = TheDebugGraph::Instance().CreateChannel("NavRig Physics Tests", xcore::tRGBA::kOrange);

    gFRAMESAVERPedsHandle = TheDebugGraph::Instance().CreateChannel("FrameSaver Peds Target", xcore::tRGBA::kWhite);
    gFRAMESAVERVehiclesHandle = TheDebugGraph::Instance().CreateChannel("FrameSaver Vehicles Target", xcore::tRGBA::kGray);

    gLWSimFrameTime = TheDebugGraph::Instance().CreateChannel("LW Sim Frame Time", xcore::tRGBA::kYellow);
}

/**
  \brief Destroys the manager (the members clean up after themselves; DeInit releases the entities).
*/
// 0x82B0F368
Manager::~Manager()
{
}

/**
  \brief Sets the living world up: memory stores, animation, the sub-managers,
         the chase manager, prop data and the shared line test batches.
*/
// 0x82B1C6D0
void Manager::Init()
{
    InitMemory();
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (0x82C787A8: InitMemory, then the animation manager) */
    EA::GameTalk::GameTalkManager::GetInstance()->RegisterMessageHandler(LivingWorldGameTalkHandler, "LiveDevClient_LivingWorld");
#endif
    InitLivingWorldAnim();

    mModelMan.Init(&mPedAnimConstructInfo);

    mWaypointActivationManager.Init();

    mCensusMan.Init();

    mRAINMan.Init();

    mMeshMan.Init();

    mpChaseManager = new (kMemCategory_LivingWorld, "LivingWorld Chase Manager", EA::Allocator::MEM_PERM) ChaseManager();

    geotest::InBounds_UnitTest();

    InitPropData();

    JuiceHookManagerSingleton::Get().AddJuiceWorldPainterKeyChangeMessageHandler();

    TheSimulation::Get().GetPhysicsWorld().RegisterLineTestBatch(sVehicleWorldLineTestBatch);

    sPedestrianPhysicsLineTestBatch = new (kMemCategory_LivingWorld, "DoubleBuffer_PhysicsLineTestBatch", EA::Allocator::MEM_PERM) DoubleBuffer_PhysicsLineTestBatch();
    sPedestrianPhysicsLineTestBatch->Init();

    for (unsigned int i = 0; i < 10; ++i)
        mFrameTimeHistory[i] = 0.0f;
}

/**
  \brief Initialises the living world animation manager and takes the pedestrian bind pose and hierarchy
         from it for pedestrian construction.
*/
// 0x82B0F718
void Manager::InitLivingWorldAnim()
{
    mAnimManager.Init();
    mPedAnimConstructInfo.BindPose = mAnimManager.GetPedestrianBindPose();
    mPedAnimConstructInfo.Hierarchy = mAnimManager.GetFullSkeletonPlaybackData()->GetSkeleton();
}

/**
  \brief Shuts the living world down: line test batches, every entity, the actor tracker, the sub-managers and
         the memory stores.
*/
// 0x82B1E740
void Manager::DeInit()
{
    TheSimulation::Get().GetPhysicsWorld().UnregisterLineTestBatch(sVehicleWorldLineTestBatch);

    sPedestrianPhysicsLineTestBatch->DeInit();

    ClearSpacialLookups();

    while (!mAllPedestrianEntities.empty())
    {
        Reset(true);
    }

    if (kEnableActorTracker)
    {
        mBehaviourMan.RemoveBehaviourSource(mpActorTracker);
        mpActorTracker = NULL;
    }

    mWaypointActivationManager.DeInit();

    mCensusMan.DeInit();

    delete mpChaseManager;
    delete sPedestrianPhysicsLineTestBatch;

    mPedAnimConstructInfo.BindPose = 0;
    mPedAnimConstructInfo.Hierarchy = NULL;

    mAnimManager.DeInit();

    mMeshMan.DeInit();

    mRAINMan.DeInit();

    mModelMan.DeInit();

    DeInitMemory();
}

/**
  \brief Resets the census and the chase manager; when the living world was just switched off (or force is
         set) also removes every entity, rebuilds the waypoint lookups and checks the entity lists are empty.
         The census target cache is cleared either way.
  \param force  Remove the entities even when the living world stays allowed.
*/
// 0x82B1C9D8
void Manager::Reset(bool force)
{
    const bool bAllowedBefore = mCensusMan.AllowLivingWorldSpawn();
    mCensusMan.Reset();
    mpChaseManager->Reset();

    if ((!mCensusMan.AllowLivingWorldSpawn() && bAllowedBefore) || force)
    {
        ForceAllPluginsUnregistered();

        for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllLivingWorldEntities.begin(); it != mAllLivingWorldEntities.end(); ++it)
        {
            Sk8::ILivingEntity *pEntity = *it;
            if (pEntity != NULL)
            {
                pEntity->Reset();
            }
        }

        RequestAllCull();
        // Cull everything (a zero radius, culling outside it); a few passes, since a cull can release more.
        for (unsigned int pass = 0; pass < 5 && mAllLivingWorldEntities.size() > 0; ++pass)
        {
            mCensusMan.EvaluativeCull(mAllPedestrianEntities, mPedestrianMap, mCensusMan.mNumPedestrians, 0.0f, true);
            mCensusMan.mNumPedestrians = (mCensusMan.mNumPedestrians > 0) ? mCensusMan.mNumPedestrians : 0;
            mCensusMan.EvaluativeCull(mAllVehicles, mVehicleMap, mCensusMan.mNumVehicles, 0.0f, true);
            mCensusMan.mNumVehicles = (mCensusMan.mNumVehicles > 0) ? mCensusMan.mNumVehicles : 0;
            mCensusMan.EvaluativeCull(mAllPropEntities, mPropMap, mCensusMan.mNumProps, 0.0f, true);
            mCensusMan.mNumProps = (mCensusMan.mNumProps > 0) ? mCensusMan.mNumProps : 0;
        }

        ClearSpacialLookups();

        mWaypointGUIDMap.clear();

        // Re-register the streamed waypoint data (without messages).
        for (waypointChunkIDMap_t::iterator it = mWaypointChunkIDMap.begin(); it != mWaypointChunkIDMap.end(); ++it)
        {
            RegisterWaypointData(it->first, false);
        }

#line 486
        XCORE_ASSERT(mAllPedestrianEntities.size() == 0);
        XCORE_ASSERT(mAllPropEntities.size() == 0);
        XCORE_ASSERT(mAllVehicles.size() == 0);
        XCORE_ASSERT(mAllLivingWorldEntities.size() == 0);
    }

    mCensusTargetCache.ClearCache();
}

/**
  \brief Makes every living entity drop the behaviour plug-in it is running.
*/
// 0x82AE23B8
void Manager::ForceAllPluginsUnregistered()
{
    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllLivingWorldEntities.begin(); it != mAllLivingWorldEntities.end(); ++it)
    {
        Sk8::ILivingEntity *pEntity = *it;
        if (pEntity != NULL)
        {
            pEntity->ForceUnRegisterOfPlugin();
        }
    }
}

/**
  \brief Loading the state graphs up front (empty in this build).
*/
// 0x82ACA328
void Manager::PreLoadStateGraphs()
{
}

/**
  \brief Registers a streamed block of waypoint data: remembers it by asset, and spawns a waypoint group prop
         at the centroid of each of its groups whose entity type has a spawn callback.
  \param assetID       The waypoint data asset.
  \param bSendMessage  Announce each new group with a cMsgWaypointGroupAdded.
*/
// 0x82B18BB0
void Manager::RegisterWaypointData(assman::cAssetID assetID, bool bSendMessage)
{
    const pegasus::tWayPointData *pWaypointData = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<pegasus::tWayPointData>(assetID);
    if (pWaypointData != NULL)
    {
        mWaypointChunkIDMap.insert(eastl::pair<const assman::cAssetID, const pegasus::tWayPointData *>(assetID, pWaypointData));

        if (kDebugPrintWaypointStreamBlockContents)
        {
#line 538
            XCORE_PRINT("LW", "WAYPOINT STREAM BLOCK BEGIN---------------------------------------------------------\n");
        }

        for (unsigned int cx = 0; cx < pWaypointData->m_uiNumWayPointGroups; ++cx)
        {
            const pegasus::tWayPointGroup &group = pWaypointData->m_WayPointGroups.Pointer[cx];

            if (kDebugPrintWaypointStreamBlockContents)
            {
#line 551
                XCORE_PRINT("LW", " >%s< \n", group.m_Name.Pointer);
            }

            // Only groups whose entity type the census can create.
            if (mCensusMan.mCallBackMap[group.m_AttribKey.m_InstanceKey] != NULL)
            {
                rw::math::vpu::Matrix44Affine transform;
                transform.SetIdentity();
                transform.GetW() = group.m_Centroid;

                Sk8::ILivingEntity *pEntity = TheSimulation::Get().GetLivingWorldManager().GetCensusMan().SpawnByType(eBaseEntityType_PROPTYPE, group.m_AttribKey.m_InstanceKey, transform, false, false, true, true);
                if (pEntity != NULL)
                {
                    Sk8::WaypointGroup *pWaypointGroup = static_cast<Sk8::WaypointGroup *>(pEntity);
                    pWaypointGroup->RegisterWaypointList(group.m_NumWayPoints, group.m_WayPoints.Pointer, &group);

                    pWaypointGroup->SetGUID(group.m_uiGuidLocal);
                    eastl::fixed_hash_map<unsigned __int64, Sk8::Prop *, 256, 257, false>::iterator waypointGUIDIter = mWaypointGUIDMap.find(group.m_uiGuidLocal);
                    if (waypointGUIDIter == mWaypointGUIDMap.end())
                    {
                        mWaypointGUIDMap.insert(eastl::pair<const unsigned __int64, Sk8::Prop *>(group.m_uiGuidLocal, pWaypointGroup));
                    }

                    if (bSendMessage)
                    {
                        cMsgWaypointGroupAdded msg(group.m_uiGuidLocal);
                        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
                    }
                }
            }
        }

        if (kDebugPrintWaypointStreamBlockContents)
        {
#line 600
            XCORE_PRINT("LW", "WAYPOINT STREAM BLOCK END---------------------------------------------------------\n");
        }
    }
}

/**
  \brief Unregisters a streamed block of waypoint data: tells the pedestrians its groups go away, then culls
         each waypoint group prop of the block, releasing the pedestrians that locked its waypoints.
  \param assetID       The waypoint data asset.
  \param bSendMessage  Announce each removed group with a cMsgWaypointGroupRemoved.
*/
// 0x82AF4888
void Manager::DeRegisterWaypointData(assman::cAssetID assetID, bool bSendMessage)
{
    const pegasus::tWayPointData *pWaypointData = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<pegasus::tWayPointData>(assetID);
    if (pWaypointData != NULL)
    {
        waypointChunkIDMap_t::iterator waypointChunkIDIter = mWaypointChunkIDMap.find(assetID);
#line 619
        XCORE_ASSERT(waypointChunkIDIter != mWaypointChunkIDMap.end());

        if (waypointChunkIDIter != mWaypointChunkIDMap.end())
        {
            mWaypointChunkIDMap.erase(waypointChunkIDIter);
        }

        for (unsigned int cx = 0; cx < pWaypointData->m_uiNumWayPointGroups; ++cx)
        {
            const pegasus::tWayPointGroup &group = pWaypointData->m_WayPointGroups.Pointer[cx];
            for (eastl::fixed_list<Sk8::Pedestrian *, 60, false>::iterator it = mAllPedestrianEntities.begin(); it != mAllPedestrianEntities.end(); ++it)
            {
                Sk8::Pedestrian *pPedestrian = *it;
                if (pPedestrian != NULL)
                {
                    pPedestrian->NotifyOfWaypointDeRegister(group.m_uiGuidLocal);
                }
            }
        }

        for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllPropEntities.begin(); it != mAllPropEntities.end(); ++it)
        {
            Sk8::WaypointGroup *pWaypointGroup = static_cast<Sk8::WaypointGroup *>(UCOM::QueryInterface<Sk8::IWaypointGroup>(*it));
            if (pWaypointGroup != NULL)
            {
                for (unsigned int cx = 0; cx < pWaypointData->m_uiNumWayPointGroups; ++cx)
                {
                    const pegasus::tWayPointGroup &group = pWaypointData->m_WayPointGroups.Pointer[cx];
                    if (pWaypointGroup->GetGUID() == group.m_uiGuidLocal)
                    {
                        if (bSendMessage)
                        {
                            cMsgWaypointGroupRemoved msg(group.m_uiGuidLocal);
                            TheSimulation::Get().GetBroadcaster().SendMsg(msg);
                        }

                        eastl::fixed_hash_map<unsigned __int64, Sk8::Prop *, 256, 257, false>::iterator waypointGUIDIter = mWaypointGUIDMap.find(pWaypointGroup->GetGUID());
                        if (waypointGUIDIter != mWaypointGUIDMap.end() && waypointGUIDIter->second == pWaypointGroup)
                        {
                            waypointGUIDIter = mWaypointGUIDMap.erase(waypointGUIDIter);
                        }

                        pWaypointGroup->RequestExplicitCull();
                        for (unsigned int waypointIndex = 0; waypointIndex < pWaypointGroup->GetNumWaypoints(); ++waypointIndex)
                        {
                            if (pWaypointGroup->GetWaypoint(waypointIndex) != NULL)
                            {
                                Sk8::Pedestrian *pLockingEntity = pWaypointGroup->GetWaypoint(waypointIndex)->GetLockingEntity();
                                if (pLockingEntity != NULL)
                                {
                                    pLockingEntity->ClearCurrentWaypoint();
                                }
                            }
                        }

                        pWaypointGroup->RegisterWaypointList(0, NULL, NULL);
                    }
                }
            }
        }
    }
}

/**
  \brief Spawns the actor tracker prop (when enabled) and adds it to the behaviour sources.
*/
// 0x82B190B8
void Manager::InitPropData()
{
    rw::math::vpu::Matrix44Affine transform;
    transform.SetIdentity();

    if (kEnableActorTracker)
    {
        mpActorTracker = static_cast<Sk8::ActorTracker *>(TheSimulation::Get().GetLivingWorldManager().GetCensusMan().SpawnByType(eBaseEntityType_PROPTYPE, Attrib::StringToKey("actortracker_spectator"), transform, false, false, true, true));

        if (mpActorTracker != NULL)
        {
            mBehaviourMan.AddBehaviourSource(mpActorTracker);
        }
    }
}

/**
  \brief Removes the actor tracker from the behaviour sources (when enabled).
*/
// 0x82ACA330
void Manager::DeInitPropData()
{
    if (kEnableActorTracker)
    {
        mBehaviourMan.RemoveBehaviourSource(mpActorTracker);
        mpActorTracker = NULL;
    }
}

/**
  \brief Debug initialisation: runs the geometry test self-checks.
*/
// 0x82AD70E8
void Manager::DEBUGINIT()
{
    geotest::InBounds_UnitTest();
}

/**
  \brief Allocates the living world memory: one block store per kind of entity data, and the node pools of
         the pedestrian, vehicle and prop KD-trees.
*/
// 0x82AE2440
void Manager::InitMemory()
{
    mMemory = new (kMemCategory_LivingWorld, "LivingWorldMemory", EA::Allocator::MEM_PERM) Memory;

    // Block size in bytes, then the number of blocks: 256 props, 24 vehicles, 340 (kMaxLivingWorldEntities)
    // entities, 60 pedestrians.
    mMemory->Init(Memory::eMemStore_Prop, 0x5E0, 256, "Prop MemStore");
    mMemory->Init(Memory::eMemStore_Vehicle, 0x430, 24, "Vehicle MemStore");
    mMemory->Init(Memory::eMemStore_CoreTransforms, 0x170, kMaxLivingWorldEntities, "CoreTransform MemStore");
    mMemory->Init(Memory::eMemStore_NavRig, 0x110, 60, "NavRig MemStore");
    mMemory->Init(Memory::eMemStore_Intent, 0x500, 60, "Intent MemStore");
    mMemory->Init(Memory::eMemStore_Main, 0x1660, 60, "Main MemStore");
    mMemory->Init(Memory::eMemStore_AIState, 0x470, 60, "AIState MemStore");
#if defined(SK8_PC)
    // PORT-FIX: the Xbox block (0x23E0) is the Xbox sizeof(tAnimData); the PC layout is 0x23F0 (9200 bytes), so every
    // tAnimData wrote 16 bytes into the next block and zeroed its neighbour's vtable pointer: ~Pedestrian then called
    // through a NULL vtable when the census culled that neighbour (crash 40-60 s into free skate). The other stores'
    // blocks match their PC types exactly (measured: Main 0x1660 = SecurityGuard, Intent 0x500, AIState 0x470,
    // NavRig 0x110, Vehicle 0x430, CoreTransforms 0x170, PostAdjust 0x160, HeadTracking 0x80, SpatialAdjust 0x70).
    mMemory->Init(Memory::eMemStore_AnimData, sizeof(LivingWorld::tAnimData) > 0x23E0 ? (sizeof(LivingWorld::tAnimData) + 15) & ~15u : 0x23E0, 60, "AnimData MemStore");
#else
    mMemory->Init(Memory::eMemStore_AnimData, 0x23E0, 60, "AnimData MemStore");
#endif
    mMemory->Init(Memory::eMemStore_CollisionObjectData, 0x30, kMaxLivingWorldEntities, "CollisionObjectData MemStore");
    mMemory->Init(Memory::eMemStore_PostAdjustData, 0x160, 60, "PostAdjustData MemStore");
    mMemory->Init(Memory::eMemStore_HeadTracking, 0x80, 60, "HeadTracking MemStore");
    mMemory->Init(Memory::eMemStore_SpatialAdjust, 0x70, 60, "Spatial Adjust MemStore");

    m_pedestriantree.AllocBuffer(60, kMemCategory_LivingWorld, "Pedestrian KDTree MemStore");
    m_vehicletree.AllocBuffer(24, kMemCategory_LivingWorld, "Vehicle KDTree MemStore");
    m_proptree.AllocBuffer(256, kMemCategory_LivingWorld, "Prop KDTree MemStore");
}

/**
  \brief Frees the living world memory InitMemory allocated.
*/
// 0x82AE2748
void Manager::DeInitMemory()
{
    for (unsigned int i = 0; i < Memory::eMemStore_NUMDATASTORES; ++i)
    {
        mMemory->DeInit((Memory::eMemStore)i);
    }

    delete mMemory;
    mMemory = NULL;

    m_pedestriantree.DeAllocBuffer();
    m_vehicletree.DeAllocBuffer();
    m_proptree.DeAllocBuffer();
}

/**
  \brief Cache prefetch for an execution target loop: touches an entity's core data while the loop works on
         the current target.
  \param it   The current target.
  \param end  The end of the target list.
*/
// 0x82ACA468
void Manager::ExecutionTargetCacheLookAhead(tExecutionTarget *it, tExecutionTarget *end)
{
    tExecutionTarget *pNext = it + 1;
    if (pNext != end)
    {
        // Touches the current target's data although the end test is made on the next one (as shipped).
        tExecutionTarget executionTarget = *it;
        Sk8::ILivingEntity *pEntity = executionTarget.pEntity;
#line 842
        XCORE_ASSERT(pEntity);

        __dcbt(0, pEntity->m_pCoreData);
    }
}

/**
  \brief Cache prefetch for a pedestrian loop: touches the core data of the next pedestrian.
  \param it   The current pedestrian.
  \param end  The end of the list.
*/
// 0x82AD7158
void Manager::LivingEntityCacheLookAhead(eastl::ListIterator<Sk8::Pedestrian *, Sk8::Pedestrian **, Sk8::Pedestrian *&> it, eastl::ListIterator<Sk8::Pedestrian *, Sk8::Pedestrian **, Sk8::Pedestrian *&> end)
{
    eastl::ListIterator<Sk8::Pedestrian *, Sk8::Pedestrian **, Sk8::Pedestrian *&> next = it;
    ++next;
    if (next != end)
    {
        Sk8::Pedestrian *pEntity = *next;
#line 857
        XCORE_ASSERT(pEntity);

        __dcbt(0, pEntity->m_pCoreData);
    }
}

/**
  \brief Cache prefetch for a living entity loop: touches the core data of the next entity.
  \param it   The current entity.
  \param end  The end of the list.
*/
// 0x82AD71D8
void Manager::LivingEntityCacheLookAhead(eastl::ListIterator<Sk8::ILivingEntity *, Sk8::ILivingEntity **, Sk8::ILivingEntity *&> it, eastl::ListIterator<Sk8::ILivingEntity *, Sk8::ILivingEntity **, Sk8::ILivingEntity *&> end)
{
    eastl::ListIterator<Sk8::ILivingEntity *, Sk8::ILivingEntity **, Sk8::ILivingEntity *&> next = it;
    ++next;
    if (next != end)
    {
        Sk8::ILivingEntity *pEntity = *next;
#line 873
        XCORE_ASSERT(pEntity);

        __dcbt(0, pEntity->m_pCoreData);
    }
}

/**
  \brief Keeps the history of living world frame times; when the average reaches the target frame time (the
         console target, or the main challenge's forced adaptive time when lower) the census lowers its
         frame-saver pedestrian and vehicle limits (adaptive census), otherwise it raises them again.
*/
// 0x82AE2840
void Manager::EvalFrameTime()
{
    for (int i = 9; i > 0; --i)
    {
        mFrameTimeHistory[i] = mFrameTimeHistory[i - 1];
    }

    mFrameTimeHistory[0] = mFrameTimer.GetElapsedTimeFloat();

    float averageFrameTime = 0.0f;
    for (int i = 0; i < 10; ++i)
    {
        averageFrameTime += mFrameTimeHistory[i];
    }

    averageFrameTime *= 0.1f;
    if (kPlotFrameTimeAvg)
    {
        gLWSimFrameTime.Submit(averageFrameTime);
    }

    float targetFrameTime = kTargetFrameTime;
    const ChallengeRuntime::cActivity *pMainChallenge = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetMainChallenge();
    if (pMainChallenge != NULL)
    {
        float forcedAdaptiveTime;
        if (pMainChallenge->LivingWorldForcedAdaptiveTime(forcedAdaptiveTime))
        {
            targetFrameTime = rw::math::fpu::Min(forcedAdaptiveTime, targetFrameTime);
        }
    }

    if (averageFrameTime >= targetFrameTime)
    {
        if (kEnableAdaptiveLivingWorldCensus)
        {
            --mCensusMan.mFRAMESAVER_MaxVehicles;
            mCensusMan.mFRAMESAVER_MaxVehicles = (mCensusMan.mFRAMESAVER_MaxVehicles > 0) ? mCensusMan.mFRAMESAVER_MaxVehicles : 0;
            --mCensusMan.mFRAMESAVER_MaxPedestrians;
            mCensusMan.mFRAMESAVER_MaxPedestrians = (mCensusMan.mFRAMESAVER_MaxPedestrians > 0) ? mCensusMan.mFRAMESAVER_MaxPedestrians : 0;
        }
        else
        {
            mCensusMan.mFRAMESAVER_MaxPedestrians = kMAXPEDESTRIANS;
            mCensusMan.mFRAMESAVER_MaxVehicles = kMAXVEHICLES;
        }
    }
    else
    {
        mCensusMan.IncrementFrameSaverTargets();
    }
}

/**
  \brief The AI and animation half of the living world frame: frame time bookkeeping and debug graphs, the
         sub-managers (models, waypoints, RAIN, census, chases), the execution group buckets, the spatial
         lookups and execution targets, audibles and plug-in behaviours, then the entity updates.
  \param dT  The frame time.
*/
// 0x82B1EF50
void Manager::UpdateAIAnim(float dT)
{
    if (!kPlotFrameTimeAvg)
    {
        gLWSimFrameTime.Submit((float)mFrameTimer.GetElapsedTime());
    }

    EvalFrameTime();

    mFrameTimer.Reset();
    mFrameTimer.Start();

    mDebugHarness.Update();

    sPedestrianPhysicsLineTestBatch->SwapDoubleBuffers();

#line 949
    PROFILE_FUNCTION();
    gCensusHandle.Submit((float)mAllLivingWorldEntities.size());
    gCensusVehicleHandle.Submit((float)mAllVehicles.size());
    gCensusPedHandle.Submit((float)mAllPedestrianEntities.size());
    gCensusPropHandle.Submit((float)mAllPropEntities.size());
    gLWLineTestGraphHandle.Submit((float)livingworldlinetestcountperframe);
    gLWNavRigLineTestsHandle.Submit((float)sPedestrianPhysicsLineTestBatch->GetNumReceiveBatchTests());
    gFRAMESAVERPedsHandle.Submit((float)mCensusMan.mFRAMESAVER_MaxPedestrians);
    gFRAMESAVERVehiclesHandle.Submit((float)mCensusMan.mFRAMESAVER_MaxVehicles);
    livingworldlinetestcountperframe = 0;

    Sk8::Debug::DebugOverlayScope scope(this, Sk8::Debug::DebugOverlayScope::ET_Default);

    const rw::math::vpu::Vector3 cameraPosition = TheSimulation::Get().GetCameraManager().GetCamera(Camera::CameraManager::eCameraID_Game)->GetPosition();

    {
#line 968
        PROFILE_SCOPE(mModelMan_Update);
        mModelMan.Update();
    }
    {
#line 973
        PROFILE_SCOPE(mWaypointActivationManager_Update);
        mWaypointActivationManager.Update(dT);
    }
    {
#line 978
        PROFILE_SCOPE(mRAINMan_Update);
        mRAINMan.Update(dT);
    }
    {
#line 983
        PROFILE_SCOPE(mCensusMan_Update);
        mCensusMan.Update(cameraPosition);
    }

    UpdateLOSLODAndVisibility();

    mCensusMan.EvaluateCensus();

    {
#line 992
        PROFILE_SCOPE(mpChaseManager_Update);
        mpChaseManager->Update(dT);
    }
    {
#line 997
        PROFILE_SCOPE(mNoFi_ExecutionGroup_UpdateGroup);
        mNoFi_ExecutionGroup.UpdateGroup();
    }
    {
#line 1001
        PROFILE_SCOPE(mHiFi_ExecutionGroup_UpdateGroup);
        mHiFi_ExecutionGroup.UpdateGroup();
    }
    {
#line 1005
        PROFILE_SCOPE(mLoFi_ExecutionGroup_UpdateGroup);
        mLoFi_ExecutionGroup.UpdateGroup();
    }
    {
#line 1010
        PROFILE_SCOPE(ClearSpacialLookups);
        ClearSpacialLookups();
    }
    {
#line 1016
        PROFILE_SCOPE(mMeshMan_FrameBegin);
        mMeshMan.FrameBegin();
    }
    {
#line 1021
        PROFILE_SCOPE(mMeshMan_Update);
        mMeshMan.Update();
    }
    {
#line 1027
        PROFILE_SCOPE(UpdateSpacialLookups);
        UpdateSpacialLookups();
    }
    {
#line 1032
        PROFILE_SCOPE(RefreshExecutionTargetsForThisFrame);
        RefreshExecutionTargetsForThisFrame(dT);
    }

    gEntitiesUpdatedHandle.Submit((float)mExecutionTargetList.size());

    {
#line 1039
        PROFILE_SCOPE(UpdatePedestrianAudibles);
        UpdatePedestrianAudibles();
    }
    {
#line 1044
        PROFILE_SCOPE(EvaluateTransferableBehaviours);
        EvaluateTransferableBehaviours();
    }

    UpdateEntitiesCurrentFrame(dT);

    UpdateEntitiesPreFrame(dT);

    UpdateAnimManager(dT);

    UpdateVehiclesRawTransforms(dT);

    mFrameTimer.Stop();
}

/**
  \brief The synchronised animation half of the frame: animation trees, the anim viewer and the pedestrians'
         target transforms.
  \param dT  The frame time.
*/
// 0x82B12D70
void Manager::UpdateSyncAnim(float dT)
{
#line 1065
    PROFILE_FUNCTION();

    mFrameTimer.Start();

    mAnimManager.SyncAnimationTrees(mAllPedestrianEntities);
    mAnimManager.DebugAnims(mAllPedestrianEntities);

    mAnimViewer.Update(dT, mAllPedestrianEntities, mAnimManager.GetAnimCommandBufferSizeRef(), mAnimManager.GetAnimCommandBuffer());

#line 1078
    XCORE_ASSERT(! Math::IsNaN( dT ));

    UpdatePedestriansRawTransforms(dT);
}

/**
  \brief Updates the living world animation manager, with the pedestrians near the camera that get the
         mid-level simulation animation.
  \param dT  The frame time.
*/
// 0x82B19210
void Manager::UpdateAnimManager(float dT)
{
#line 1086
    PROFILE_FUNCTION();

    Sk8::ILivingEntity *midSimAnimPedestrians[cLivingWorldAnimManager::kMaxMidSimAnimCharacters];
    float midSimAnimPedestriansDistance[cLivingWorldAnimManager::kMaxMidSimAnimCharacters];
    unsigned int numMidSimAnimPedestrians = 0;

    {
#line 1094
        PROFILE_SCOPE(PedestriansWithinRange);

        const rw::math::vpu::Vector3 cameraPos3D = TheSimulation::Get().GetCameraManager().GetCamera(Camera::CameraManager::eCameraID_Game)->GetPosition();
        const rw::math::vpu::Vector2 cameraPos2D(cameraPos3D.GetX(), cameraPos3D.GetZ());
        GetPedestriansWithinRange(cameraPos2D, 30.0f, cLivingWorldAnimManager::kMaxMidSimAnimCharacters, midSimAnimPedestrians, midSimAnimPedestriansDistance, numMidSimAnimPedestrians);
    }

#line 1108
    XCORE_ASSERT_MSG(numMidSimAnimPedestrians <= 10, "Too Many peds within range : Expecting at most %d, found %d, radius = %d", 10, numMidSimAnimPedestrians, 30);

    mAnimManager.Update(dT, mAllPedestrianEntities, numMidSimAnimPedestrians, midSimAnimPedestrians);
}

/**
  \brief Moves the vehicles: RAIN targets, target transforms, then the batch of vehicle line tests.
  \param dT  The frame time.
*/
// 0x82B02CE0
void Manager::UpdateVehiclesRawTransforms(float dT)
{
#line 1115
    PROFILE_FUNCTION();

    VehiclesUpdateTargetRAINInfo(dT);

    {
#line 1125
        PROFILE_SCOPE(VehiclesUpdateTargetTransforms);
        UpdateTargetTransforms(mAllVehicles, dT);
    }

    VehiclesCreateLineTestBatch();
}

/**
  \brief Moves the pedestrians to their target transforms.
  \param dT  The frame time.
*/
// 0x82B02DC0
void Manager::UpdatePedestriansRawTransforms(float dT)
{
#line 1138
    PROFILE_FUNCTION();

    {
#line 1143
        PROFILE_SCOPE(PedestriansUpdateTargetTransforms);
        UpdateTargetTransforms(mAllPedestrianEntities, dT);
    }
}

/**
  \brief The end of the living world frame: collisions, head tracking, post adjustment, vehicle line test
         results, final transforms, wheels, renderability, collision flags and debug drawing; with spike
         profiling on, a frame over twice the target time forces a profile analysis.
  \param dT  The frame time.
*/
// 0x82B02E88
void Manager::UpdatePostTransforms(float dT)
{
#line 1152
    PROFILE_FUNCTION();

    UpdateAllCollisions(dT);

    UpdateHeadTracking(dT);

    UpdateAnimPostAdjust(dT);

    VehiclesProcessLineTestBatch();

    UpdateTransforms(dT);

    VehiclesUpdateWheelAnimInfo(dT);

    Task_SetRenderable(mExecutionTargetList);

    ResetEntityCollisionFlags(dT);

    FullFPSDebugDraw();

    mFrameTimer.Stop();

    if (kEnableLWSpikeForcedProfiling)
    {
        if (mFrameTimer.GetElapsedTimeFloat() > kTargetFrameTime * 2.0f)
        {
            GameModule *pGameModule = QueryModule<GameModule>(SK8App->GetActiveModule());
            if (pGameModule != NULL)
            {
                pGameModule->ForceAnalyze();
            }
        }
    }
}

/**
  \brief Clears the collision flags of every pedestrian and vehicle (world and skater body parts colliding,
         colliding with the skater) for the next frame.
  \param dT  The frame time (unused).
*/
// 0x82AF4D58
void Manager::ResetEntityCollisionFlags(float dT)
{
#line 1216
    PROFILE_FUNCTION();
    {
#line 1218
        PROFILE_SCOPE(Pedestrians);
        for (eastl::fixed_list<Sk8::Pedestrian *, 60, false>::iterator it = mAllPedestrianEntities.begin(); it != mAllPedestrianEntities.end(); ++it)
        {
            LivingEntityCacheLookAhead(it, mAllPedestrianEntities.end());
#line 1223
            XCORE_ASSERT((*it));

            cLivingWorldCollision *pCollision = (*it)->GetLivingWorldCollision();
            if (pCollision != NULL)
            {
                pCollision->SetAllWorldCollisionBodyPartsColliding(false);
                pCollision->SetAllSkaterCollisionBodyPartsColliding(false);
                pCollision->SetCollidingWithSkater(false);
            }
        }
    }
    {
#line 1237
        PROFILE_SCOPE(Vehicles);
        for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllVehicles.begin(); it != mAllVehicles.end(); ++it)
        {
            LivingEntityCacheLookAhead(it, mAllVehicles.end());
#line 1242
            XCORE_ASSERT((*it));

            cLivingWorldCollision *pCollision = (*it)->GetLivingWorldCollision();
            if (pCollision != NULL)
            {
                pCollision->SetAllWorldCollisionBodyPartsColliding(false);
                pCollision->SetAllSkaterCollisionBodyPartsColliding(false);
                pCollision->SetCollidingWithSkater(false);
            }
        }
    }
}

/**
  \brief Lets the pedestrians hear and watch the local skater: a hard wheel landing (loud enough for the
         distance), wheel slide, a grind or a wipeout are recorded as audibles by the pedestrians within 75 m;
         banked points or a wipeout are recorded by every pedestrian as a spectate event.
*/
// 0x82AE2B88
void Manager::UpdatePedestrianAudibles()
{
    // Records of the hearing and spectating tests (unused in this build; only their constructors were kept).
    struct tAudibleTests
    {
        tAudibleTests()
        : pEntity(NULL),
          bCanHear(false),
          bLanded(false),
          fMaxLanding(0.0f)
        {
        }

        const Sk8::Actor *pEntity;
        bool bCanHear;
        bool bLanded;
        float fMaxLanding;
    };

    struct tSpectateTests
    {
        tSpectateTests()
        : pEntity(NULL),
          iScore(0),
          bWipedOut(false)
        {
        }

        const Sk8::Actor *pEntity;
        int iScore;
        bool bWipedOut;
    };

    float fMaxLanding = 0.0f;

    const Sk8::Actor *pSkater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
    if (pSkater != NULL)
    {
        const Physics::PhysOut *pPhysOut = pSkater->GetPhysOut();

        bool bNoisy = false;

        // A wheel that touched down this frame.
        const Physics::tWheelLanding &wheelLanding = pPhysOut->GetAudio()->GetWheelLanding();
        const Physics::tWheelLanding &prevWheelLanding = pPhysOut->GetAudio()->GetPrevWheelLanding();
        const bool bLanded = (wheelLanding.mLanded[0] && !prevWheelLanding.mLanded[0])
                          || (wheelLanding.mLanded[1] && !prevWheelLanding.mLanded[1])
                          || (wheelLanding.mLanded[2] && !prevWheelLanding.mLanded[2])
                          || (wheelLanding.mLanded[3] && !prevWheelLanding.mLanded[3]);
        if (bLanded)
        {
            fMaxLanding = 0.0f;
            for (int wheel = 0; wheel < 4; ++wheel)
            {
                if (wheelLanding.mLanded[wheel] && wheelLanding.mImpactStrength[wheel] > fMaxLanding)
                {
                    fMaxLanding = wheelLanding.mImpactStrength[wheel];
                }
            }
        }

        const rw::math::vpu::VecFloat wheelSlide(pPhysOut->GetAudio()->GetWheelSlide());
        if (wheelSlide > rw::math::vpu::VecFloat(0.3f))
        {
            bNoisy = true;
        }

        if (pPhysOut->GetAudio()->GetIsGrinding())
        {
            bNoisy = true;
        }

        if (pPhysOut->GetState()->GetIsWipingOut())
        {
            bNoisy = true;
        }

        const Physics::PhysOut_Scoring2 *pScoring = pPhysOut->GetScoring2();
        const int bankedPoints = pScoring->GetBankedPointChangeThisFrame();
        const bool bWipedOut = pScoring->GetJustWipedOut() || pScoring->GetWipeoutInterruptedTrick();

        if (bNoisy || bLanded)
        {
            for (eastl::fixed_list<Sk8::Pedestrian *, 60, false>::iterator it = mAllPedestrianEntities.begin(); it != mAllPedestrianEntities.end(); ++it)
            {
                Sk8::Pedestrian *pPedestrian = *it;
                // Within hearing range (75 m)?
                const float distanceSquaredBeyondRange = rw::math::vpu::MagnitudeSquared(pPedestrian->GetPosition() - pSkater->GetPosition()) - 5625.0f;
                if (distanceSquaredBeyondRange <= 0.0f)
                {
                    const float distance = rw::math::vpu::Magnitude(pPedestrian->GetPosition() - pSkater->GetPosition());

                    // A landing is heard when it is harder than 0.1 plus 0.4 per 75 m of distance.
                    if (bNoisy || (bLanded && fMaxLanding > distance * (1.0f / 75.0f) * 0.4f + 0.1f))
                    {
                        AI::IPerception::tAudible audible(pSkater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass());
                        audible.bIsActive = true;
                        pPedestrian->GetPerception()->RecordAudible(audible);
                    }
                }
            }
        }

        if (bankedPoints > 0 || bWipedOut)
        {
            for (eastl::fixed_list<Sk8::Pedestrian *, 60, false>::iterator it = mAllPedestrianEntities.begin(); it != mAllPedestrianEntities.end(); ++it)
            {
                Sk8::Pedestrian *pPedestrian = *it;
                AI::IPerception::tSpectateEvent specEvent(pSkater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), bankedPoints, bWipedOut);
                specEvent.bisActive = true;
                pPedestrian->GetPerception()->RecordSpectateEvent(specEvent);
            }
        }
    }
}

/**
  \brief Runs the post adjustment (foot placement) of every animated pedestrian whose head is tracking
         something, towards the head tracking target.
  \param dT  The frame time.
*/
// 0x82AF4FE0
void Manager::UpdateAnimPostAdjust(float dT)
{
#line 1426
    PROFILE_FUNCTION();
    for (eastl::fixed_list<Sk8::Pedestrian *, 60, false>::iterator it = mAllPedestrianEntities.begin(); it != mAllPedestrianEntities.end(); ++it)
    {
#line 1429
        XCORE_ASSERT((*it));

        Sk8::Pedestrian *pPedestrian = *it;
        if (cLivingWorldAnimManager::ValidAnimatingPedestrian(pPedestrian) == true)
        {
            if (pPedestrian->GetHeadTargeting().IsHeadTracking(pPedestrian->GetPedAnimData()))
            {
                const rw::math::vpu::Vector3 &target = pPedestrian->GetHeadTargeting().GetHeadTrackingTarget();
                pPedestrian->GetLivingWorldPostAdjust().Update(dT, pPedestrian->GetTargetTransform(), pPedestrian->GetSimLODPoseBuffer(), target);
            }
        }
    }
}

/**
  \brief Updates the head tracking of every animated pedestrian (towards the local skater and its other
         targets).
  \param dT  The frame time.
*/
// 0x82AF5228
void Manager::UpdateHeadTracking(float dT)
{
#line 1449
    PROFILE_FUNCTION();

    cLivingWorldHeadTracking::tHeadTrackingUpdateParams params;
    params.Skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());

    for (eastl::fixed_list<Sk8::Pedestrian *, 60, false>::iterator it = mAllPedestrianEntities.begin(); it != mAllPedestrianEntities.end(); ++it)
    {
#line 1455
        XCORE_ASSERT((*it));

        Sk8::Pedestrian *pPedestrian = *it;
        if (cLivingWorldAnimManager::ValidAnimatingPedestrian(pPedestrian) == true)
        {
            params.Orientation = pPedestrian->GetTargetTransform();
            params.Nav = pPedestrian->GetNavigation();
            params.AnimData = &pPedestrian->GetAnimData();
            pPedestrian->GetHeadTargeting().Update(dT, params);
        }
    }
}

/**
  \brief Updates every vehicle's RAIN (road network) target.
  \param dT  The frame time.
*/
// 0x82AF5550
void Manager::VehiclesUpdateTargetRAINInfo(float dT)
{
#line 1473
    PROFILE_FUNCTION();
    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllVehicles.begin(); it != mAllVehicles.end(); ++it)
    {
#line 1476
        XCORE_ASSERT((*it));

        Sk8::Vehicle *pVehicle = static_cast<Sk8::Vehicle *>(*it);
        pVehicle->UpdateTargetRAINInfo(dT);
    }
}

/**
  \brief Updates every vehicle's wheel adjustments (wheel animation).
  \param dT  The frame time.
*/
// 0x82AF5618
void Manager::VehiclesUpdateWheelAnimInfo(float dT)
{
#line 1487
    PROFILE_FUNCTION();
    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllVehicles.begin(); it != mAllVehicles.end(); ++it)
    {
#line 1490
        XCORE_ASSERT((*it));

        Sk8::Vehicle *pVehicle = static_cast<Sk8::Vehicle *>(*it);
        pVehicle->UpdateWheelAdjustments(dT);
    }
}

/**
  \brief Rebuilds this frame's execution target lists (current and pre-frame) from the HiFi, LoFi and NoFi
         execution groups' buckets, sorted.
  \param explicitdT  The frame time (unused).
*/
// 0x82B0F7A0
void Manager::RefreshExecutionTargetsForThisFrame(float explicitdT)
{
#line 1501
    PROFILE_FUNCTION();
    mExecutionTargetList.clear();
    mPreFrameTargetList.clear();

    mHiFi_ExecutionGroup.GetCurrentBucketContents(mExecutionTargetList);
    mHiFi_ExecutionGroup.GetPreFrameBucketContents(mPreFrameTargetList);

    mLoFi_ExecutionGroup.GetCurrentBucketContents(mExecutionTargetList);
    mLoFi_ExecutionGroup.GetPreFrameBucketContents(mPreFrameTargetList);

    mNoFi_ExecutionGroup.GetCurrentBucketContents(mExecutionTargetList);
    mNoFi_ExecutionGroup.GetPreFrameBucketContents(mPreFrameTargetList);

    eastl::quick_sort(mExecutionTargetList.begin(), mExecutionTargetList.end());
    eastl::quick_sort(mPreFrameTargetList.begin(), mPreFrameTargetList.end());
}

/**
  \brief Asks every living entity to be culled.
*/
// 0x82AE31D8
void Manager::RequestAllCull()
{
    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllLivingWorldEntities.begin(); it != mAllLivingWorldEntities.end(); ++it)
    {
        Sk8::ILivingEntity *pEntity = *it;
        if (pEntity != NULL)
        {
            pEntity->RequestExplicitCull();
        }
    }
}

/**
  \brief Asks every pedestrian and vehicle the census manages to be culled (the challenge characters stay).
*/
// 0x82AE3248
void Manager::RequestCensusManagedCull()
{
    const Challenge::cChallengeCharacterManager &characterManager = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetCharacterManager();

    for (eastl::fixed_list<Sk8::Pedestrian *, 60, false>::iterator it = mAllPedestrianEntities.begin(); it != mAllPedestrianEntities.end(); ++it)
    {
        Sk8::ILivingEntity *pEntity = *it;
        if (pEntity != NULL && !characterManager.IsChallengeCharacter(pEntity))
        {
            pEntity->RequestExplicitCull();
        }
    }

    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllVehicles.begin(); it != mAllVehicles.end(); ++it)
    {
        Sk8::ILivingEntity *pEntity = *it;
        if (pEntity != NULL && !characterManager.IsChallengeCharacter(pEntity))
        {
            pEntity->RequestExplicitCull();
        }
    }
}

/**
  \brief Runs the pre-frame tasks on the pre-frame execution targets: line test hack, key distances, state
         graphs, navigation, and the nav rig transform, validation, line tests and orientation.
  \param explicitdT  The frame time (unused).
*/
// 0x82B1E9E8
void Manager::UpdateEntitiesPreFrame(float explicitdT)
{
    rw::math::vpu::Vector3 playerPos(0.0f, 0.0f, 0.0f);
    const Sk8::Actor *pLocalSkater = TheSimulation::Get().GetSkaterManager().GetLocal();
    if (pLocalSkater != NULL)
    {
        playerPos = pLocalSkater->GetPosition();
    }

    const rw::math::vpu::Vector3 cameraPosition = TheSimulation::Get().GetCameraManager().GetCamera(Camera::CameraManager::eCameraID_Game)->GetPosition();

    Task_HackPedestriansLineTests(mPreFrameTargetList);

    Task_UpdateKeyDistances(mPreFrameTargetList, cameraPosition, playerPos);

    Task_UpdateStateGraphs(mPreFrameTargetList);

    Task_UpdateNavigation(mPreFrameTargetList);

    Task_TransformNavRigs(mPreFrameTargetList);

    Task_ValidateNavRigs(mPreFrameTargetList);

    Task_ProcessNavRigLineTestBatch(mPreFrameTargetList);

    Task_DistributeNavRigLineTestResults(mPreFrameTargetList);

    Task_OrientNavRigsToWorld(mPreFrameTargetList);

    Task_CreatePhysicsNavRigLineTestBatch(mPreFrameTargetList);
}

/**
  \brief Runs the current-frame tasks on this frame's execution targets: the physics nav rig line tests,
         nav modifiers and intents.
  \param dT  The frame time (unused).
*/
// 0x82B03008
void Manager::UpdateEntitiesCurrentFrame(float dT)
{
#line 1632
    PROFILE_FUNCTION();

    Task_ProcessPhysicsNavRigLineTestBatch(mExecutionTargetList);

    Task_ReceivePhysicsNavRigLineTestBatch(mExecutionTargetList);

    Task_EvaluateNavModifiers(mExecutionTargetList);

    Task_UpdateIntents(mExecutionTargetList);
}

/**
  \brief Debug drawing done every frame: each entity's debug log and own drawing, the collision volumes (when
         enabled) and the chase manager.
*/
// 0x82AEEC58
void Manager::FullFPSDebugDraw()
{
    Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();

    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllLivingWorldEntities.begin(); it != mAllLivingWorldEntities.end(); ++it)
    {
#line 1667
        XCORE_ASSERT((*it));

        (*it)->GetDebugLog().DebugDrawLog(debugOverlay, (*it)->GetPosition(), xcore::tRGBA::kRed, 100.0f);
        (*it)->FullFPSDebugDraw();
    }

    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllLivingWorldEntities.begin(); it != mAllLivingWorldEntities.end(); ++it)
    {
#line 1676
        XCORE_ASSERT((*it));

        cLivingWorldCollision *pCollision = (*it)->GetLivingWorldCollision();
        if (pCollision != NULL)
        {
            pCollision->CollisionDebugDraw(debugOverlay);
        }
    }

    if (kDebugChaseManager)
    {
        mpChaseManager->DebugDraw();
    }
}

/**
  \brief Moves the pedestrians and then the vehicles towards their target transforms.
  \param dT  The frame time.
*/
// 0x82B030A0
void Manager::UpdateTargetTransforms(float dT)
{
#line 1695
    PROFILE_FUNCTION();
    {
#line 1698
        PROFILE_SCOPE(Pedestrians);
        UpdateTargetTransforms(mAllPedestrianEntities, dT);
    }
    {
#line 1703
        PROFILE_SCOPE(Vehicles);
        UpdateTargetTransforms(mAllVehicles, dT);
    }
}

/**
  \brief Runs the transform update (pre, update, post) of every pedestrian and every vehicle.
  \param dT  The frame time.
*/
// 0x82AF56E0
void Manager::UpdateTransforms(float dT)
{
#line 1711
    PROFILE_FUNCTION();
    {
#line 1714
        PROFILE_SCOPE(Pedestrians);
        for (eastl::fixed_list<Sk8::Pedestrian *, 60, false>::iterator it = mAllPedestrianEntities.begin(); it != mAllPedestrianEntities.end(); ++it)
        {
            LivingEntityCacheLookAhead(it, mAllPedestrianEntities.end());
#line 1719
            XCORE_ASSERT((*it));

            (*it)->PreUpdateTransform();
            (*it)->UpdateTransform(dT);
            (*it)->PostUpdateTransform();
        }
    }
    {
#line 1729
        PROFILE_SCOPE(Vehicles);
        for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllVehicles.begin(); it != mAllVehicles.end(); ++it)
        {
            LivingEntityCacheLookAhead(it, mAllVehicles.end());
#line 1734
            XCORE_ASSERT((*it));

            (*it)->PreUpdateTransform();
            (*it)->UpdateTransform(dT);
            (*it)->PostUpdateTransform();
        }
    }
}

/**
  \brief Runs the target transform update (pre, update, post) of every pedestrian of a list.
  \param entityList  The pedestrians.
  \param dT          The frame time.
*/
// 0x82AF5968
void Manager::UpdateTargetTransforms(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &entityList, float dT)
{
#line 1747
    PROFILE_FUNCTION();
    for (eastl::fixed_list<Sk8::Pedestrian *, 60, false>::iterator it = entityList.begin(); it != entityList.end(); ++it)
    {
        LivingEntityCacheLookAhead(it, entityList.end());
#line 1751
        XCORE_ASSERT((*it));

        (*it)->PreUpdateTargetTransform();
        (*it)->UpdateTargetTransform(dT);
        (*it)->PostUpdateTargetTransform();
    }
}

/**
  \brief Runs the target transform update (pre, update, post) of every entity of a list.
  \param entityList  The entities.
  \param dT          The frame time.
*/
// 0x82AF5AA8
void Manager::UpdateTargetTransforms(eastl::fixed_list<Sk8::ILivingEntity *,340,0,eastl::allocator> &entityList, float dT)
{
#line 1764
    PROFILE_FUNCTION();
    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = entityList.begin(); it != entityList.end(); ++it)
    {
        LivingEntityCacheLookAhead(it, entityList.end());
#line 1768
        XCORE_ASSERT((*it));

        (*it)->PreUpdateTargetTransform();
        (*it)->UpdateTargetTransform(dT);
        (*it)->PostUpdateTargetTransform();
    }
}

/**
  \brief Runs the collision update (pre, update, post) of every living entity.
  \param dT  The frame time.
*/
// 0x82AF5BE8
void Manager::UpdateAllCollisions(float dT)
{
#line 1780
    PROFILE_FUNCTION();
    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllLivingWorldEntities.begin(); it != mAllLivingWorldEntities.end(); ++it)
    {
        LivingEntityCacheLookAhead(it, mAllLivingWorldEntities.end());
#line 1785
        XCORE_ASSERT((*it));

        (*it)->PreCollisionUpdate();
        (*it)->UpdateCollisions(dT);
        (*it)->PostCollisionUpdate();
    }
}

/**
  \brief Empties the pedestrian, vehicle and prop KD-trees.
*/
// 0x82AF5D30
void Manager::ClearSpacialLookups()
{
#line 1799
    PROFILE_FUNCTION();

    m_pedestriantree.Clear();
    m_vehicletree.Clear();
    m_proptree.Clear();
}

/**
  \brief Inserts every pedestrian, vehicle and prop at its ground position into its KD-tree.
*/
// 0x82AF5DE0
void Manager::UpdateSpacialLookups()
{
#line 1808
    PROFILE_FUNCTION();

    // The trees are reached through the simulation's manager, not this one (as shipped).
    for (eastl::fixed_list<Sk8::Pedestrian *, 60, false>::iterator it = mAllPedestrianEntities.begin(); it != mAllPedestrianEntities.end(); ++it)
    {
        LivingEntityCacheLookAhead(it, mAllPedestrianEntities.end());
#line 1814
        XCORE_ASSERT((*it));

        Sk8::ILivingEntity *pEntity = *it;
        KDObject<proxy_t, rw::math::vpu::Vector2, 2> obj(pEntity->GetPositionXZ(), proxy_t(pEntity));
#line 1818
        XCORE_ASSERT(pEntity->IsInitialized());
        TheSimulation::Get().GetLivingWorldManager().m_pedestriantree.Insert(obj);
    }

    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllVehicles.begin(); it != mAllVehicles.end(); ++it)
    {
        LivingEntityCacheLookAhead(it, mAllVehicles.end());
#line 1827
        XCORE_ASSERT((*it));

        Sk8::ILivingEntity *pEntity = *it;
        KDObject<proxy_t, rw::math::vpu::Vector2, 2> obj(pEntity->GetPositionXZ(), proxy_t(pEntity));
#line 1831
        XCORE_ASSERT(pEntity->IsInitialized());
        TheSimulation::Get().GetLivingWorldManager().m_vehicletree.Insert(obj);
    }

    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllPropEntities.begin(); it != mAllPropEntities.end(); ++it)
    {
        LivingEntityCacheLookAhead(it, mAllPropEntities.end());
#line 1840
        XCORE_ASSERT((*it));

        Sk8::ILivingEntity *pEntity = *it;
        KDObject<proxy_t, rw::math::vpu::Vector2, 2> obj(pEntity->GetPositionXZ(), proxy_t(pEntity));
#line 1844
        XCORE_ASSERT(pEntity->IsInitialized());
        TheSimulation::Get().GetLivingWorldManager().m_proptree.Insert(obj);
    }
}

/**
  \brief Task: moves each target's nav rig to its entity.
  \param entityList  The execution targets.
*/
// 0x82AF62A0
void Manager::Task_TransformNavRigs(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 1853
    PROFILE_FUNCTION();
    for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 1857
        XCORE_ASSERT(NULL != executionTarget.pEntity);

        executionTarget.pEntity->TransformNavRig();
    }
}

/**
  \brief Builds the vehicles' batch of ground line tests: each vehicle adds its tests to sVehicleLineTestBatch,
         which go to the physics batch as one sub-batch per vehicle; the batch is submitted to the
         simulation island.
*/
// 0x82AF6370
void Manager::VehiclesCreateLineTestBatch()
{
#line 1866
    PROFILE_FUNCTION();

    unsigned int firstTest = 0;
    sVehicleLineTestBatchIdx = 0;
    sVehicleWorldLineTestBatch.BeginBatch();
    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllVehicles.begin(); it != mAllVehicles.end(); ++it)
    {
#line 1874
        XCORE_ASSERT((*it));

        Sk8::Vehicle *pVehicle = static_cast<Sk8::Vehicle *>(*it);
        pVehicle->AddGroundTestsToBatch(sVehicleLineTestBatch, sVehicleLineTestBatchIdx, eMaxVehicleLineTestBatchSize);

        if (firstTest != sVehicleLineTestBatchIdx)
        {
            sVehicleWorldLineTestBatch.BeginSubBatch();
            for (unsigned int i = firstTest; i < sVehicleLineTestBatchIdx; ++i)
            {
                sVehicleWorldLineTestBatch.AddTest(sVehicleLineTestBatch[i].start, sVehicleLineTestBatch[i].end, 0.0f);
            }
            sVehicleWorldLineTestBatch.EndSubBatch();
        }

        firstTest = sVehicleLineTestBatchIdx;
    }

    sVehicleWorldLineTestBatch.EndBatch(&TheSimulation::Get().GetPhysicsWorld().GetSimulationIsland());
}

/**
  \brief Waits for the vehicles' ground line tests and hands each vehicle its results (three tests each).
*/
// 0x82AF65B0
void Manager::VehiclesProcessLineTestBatch()
{
#line 1900
    PROFILE_FUNCTION();

    sVehicleWorldLineTestBatch.Sync();

    // Looked up but not used (as shipped).
    Sk8::Debug::DebugOverlay *pDebugOverlay = NULL;
    if (kDebugNavRigPhysics)
    {
        pDebugOverlay = &SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();
    }

    for (unsigned int i = 0; i < sVehicleLineTestBatchIdx; )
    {
        Sk8::Vehicle *pVehicle = sVehicleLineTestBatch[i].pVehicle;
        const rw::collision::VolumeLineSegIntersectResult *pGroundProjections[3];
        pGroundProjections[0] = sVehicleWorldLineTestBatch.GetResult(i++);
        pGroundProjections[1] = sVehicleWorldLineTestBatch.GetResult(i++);
        pGroundProjections[2] = sVehicleWorldLineTestBatch.GetResult(i++);
        pVehicle->ReceiveGroundTestsFromBatch(pGroundProjections);
    }
}

/**
  \brief Task: builds the pedestrians' batch of physics nav rig line tests in the send buffer: each target adds
         its tests, which go to the physics batch as one sub-batch per target; the batch is submitted to the
         simulation island (when physics tests are enabled).
  \param entityList  The execution targets.
*/
// 0x82AF6710
void Manager::Task_CreatePhysicsNavRigLineTestBatch(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
    if (kPhysicsDoPhysicsTests)
    {
#line 1931
        PROFILE_FUNCTION();

        unsigned int firstTest = 0;
        Sk8::Physics::LineTestBatch &batch = sPedestrianPhysicsLineTestBatch->GetCurrentSendBatch();
        unsigned int &numTests = sPedestrianPhysicsLineTestBatch->GetNumSendBatchTests();
        tLineTestBatchEntry *pLineTestHookup = sPedestrianPhysicsLineTestBatch->GetCurrentSendLineTestHookup();
        numTests = 0;
        batch.BeginBatch();

        for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
        {
            tExecutionTarget executionTarget = *it;
#line 1946
            XCORE_ASSERT(NULL != executionTarget.pEntity);

            executionTarget.pEntity->AddTestsToBatch(pLineTestHookup, numTests, DoubleBuffer_PhysicsLineTestBatch::eMaxLineTestBatchSize);

            batch.BeginSubBatch();
            for (unsigned int i = firstTest; i < numTests; ++i)
            {
                pLineTestHookup[i].mbTestSubmitted = batch.AddTest(pLineTestHookup[i].start, pLineTestHookup[i].end, pLineTestHookup[i].fatness);
            }
            batch.EndSubBatch();

            firstTest = numTests;
        }

        batch.EndBatch(&TheSimulation::Get().GetPhysicsWorld().GetSimulationIsland());
    }
}

/**
  \brief Task: waits for the receive buffer's physics line tests and stores each result's distance in its entry.
  \param entityList  The execution targets (unused).
*/
// 0x82AF6978
void Manager::Task_ProcessPhysicsNavRigLineTestBatch(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 1965
    PROFILE_FUNCTION();

    Sk8::Physics::LineTestBatch &batch = sPedestrianPhysicsLineTestBatch->GetCurrentReceiveBatch();
    unsigned int &numTests = sPedestrianPhysicsLineTestBatch->GetNumReceiveBatchTests();
    tLineTestBatchEntry *pLineTestHookup = sPedestrianPhysicsLineTestBatch->GetCurrentReceiveLineTestHookup();

    batch.Sync();

    for (unsigned int i = 0; i < numTests; ++i)
    {
        // The fatness is not used for a test the batch already ran (an unset value is passed, as shipped).
        TestLineWithPhysicsLineTest(batch.GetResult(i), rw::math::vpu::VecFloat(), pLineTestHookup[i].start, pLineTestHookup[i].end, pLineTestHookup[i].distance, NULL);
    }
}

/**
  \brief Task: applies the receive buffer's line test distances to the nav rigs (a hit closer than the starting
         physics distance shortens the ray; otherwise the ray is clear), then draws the tests when
         kNavRigPhysics_ShowFatness is set.
  \param entityList  The execution targets (unused).
*/
// 0x82AF6A68
void Manager::Task_ReceivePhysicsNavRigLineTestBatch(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 1990
    PROFILE_FUNCTION();

    tLineTestBatchEntry *pLineTestHookup = sPedestrianPhysicsLineTestBatch->GetCurrentReceiveLineTestHookup();
    unsigned int &numTests = sPedestrianPhysicsLineTestBatch->GetNumReceiveBatchTests();
    for (unsigned int i = 0; i < numTests; ++i)
    {
        tLineTestBatchEntry &entry = pLineTestHookup[i];
        if (entry.mbTestSubmitted)
        {
            Pathogen::NavRig *pNavRig = entry.mpNavRig;
            const unsigned int rayNum = entry.mRayId;
            const float currentDistance = pNavRig->GetDistance(rayNum);
            const float currentPhysicsDistance = pNavRig->GetPhysicsDistance(rayNum);
            // A hit at (or within 1 cm of) the starting physics distance leaves the ray clear (1000 m).
            const float hitDistance = (entry.distance + 0.01f >= pNavRig->GetStartingPhysicsDistance()) ? 1000.0f : entry.distance;
            pNavRig->SetDistance(rayNum, rw::math::fpu::Min(currentDistance, hitDistance));
            pNavRig->SetPhysicsDistance(entry.mRayId, rw::math::fpu::Min(currentPhysicsDistance, entry.distance));
        }
    }

    if (kNavRigPhysics_ShowFatness)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();
        for (unsigned int i = 0; i < numTests; ++i)
        {
            tLineTestBatchEntry &entry = pLineTestHookup[i];
            Pathogen::NavRig *pNavRig = entry.mpNavRig;
            const unsigned int rayNum = entry.mRayId;

            const float startingPhysicsDistance = pNavRig->GetStartingPhysicsDistance();
            const float distance = entry.distance;

            const rw::math::vpu::Vector3 intersectPoint = pNavRig->GetPosition() + pNavRig->GetRay(rayNum) * distance;
            const rw::math::vpu::Vector3 labelOffset(0.0f, (float)rayNum * 0.5f + 1.0f, 0.0f);
            debugOverlay.DrawLine3D(intersectPoint, intersectPoint + labelOffset, 1, xcore::tRGBA::kGray, 12);

            xcore::tRGBA textColour = xcore::tRGBA::kBlue;
            xcore::tRGBA flatColour = xcore::tRGBA::kOrange;
            if (startingPhysicsDistance > distance)
            {
                textColour = xcore::tRGBA::kRed;
            }
            else
            {
                flatColour.Alpha() = 0.2f;
            }

            debugOverlay.DrawText3DPersistent(intersectPoint + labelOffset, 100.0f, textColour, 12, "%d: %f", rayNum, entry.distance);
            debugOverlay.DrawCylinder(entry.start, entry.start + pNavRig->GetRay(rayNum) * distance, entry.fatness, xcore::tRGBA::kOrange, flatColour, 12);
        }
    }
}

/**
  \brief Task: evaluates each target's nav modifiers.
  \param entityList  The execution targets.
*/
// 0x82AF6F78
void Manager::Task_EvaluateNavModifiers(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2068
    PROFILE_FUNCTION();
    for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2072
        XCORE_ASSERT(NULL != executionTarget.pEntity);

        executionTarget.pEntity->EvaluateNavModifiers();
    }
}

/**
  \brief Task: validates each target's nav rig: begins its batch registration, checks it against the path,
         pedestrians and vehicles (each when enabled), then ends the registration.
  \param entityList  The execution targets.
*/
// 0x82AF7048
void Manager::Task_ValidateNavRigs(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2082
    PROFILE_FUNCTION();

    TheSimulation::Get().GetLivingWorldManager().GetLWMemory().PreFetch(Memory::eMemStore_NavRig);

    for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2088
        XCORE_ASSERT(NULL != executionTarget.pEntity);

        executionTarget.pEntity->RegisterNavRig_BeginAddToBatch();

        if (kDoPathValidation)
        {
            executionTarget.pEntity->ValidateNavRigAgainstPath();
        }

        if (kNavRigValidateAgainstPeds)
        {
            executionTarget.pEntity->ValidateNavRigAgainstEntities();
        }

        if (kNavRigValidateAgainstVehicles)
        {
            executionTarget.pEntity->ValidateNavRigAgainstVehicles();
        }

        executionTarget.pEntity->RegisterNavRig_EndAddToBatch();
    }
}

/**
  \brief Task: runs the nav rig validator's batch of line tests (shared by every target).
  \param entityList  The execution targets (unused).
*/
// 0x82AF7258
void Manager::Task_ProcessNavRigLineTestBatch(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2119
    PROFILE_FUNCTION();
    TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetNavRigValidator().ProcessBatch();
}

/**
  \brief Task: gives each target the results of the nav rig validator's line tests.
  \param entityList  The execution targets.
*/
// 0x82AF7350
void Manager::Task_DistributeNavRigLineTestResults(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2126
    PROFILE_FUNCTION();

    TheSimulation::Get().GetLivingWorldManager().GetLWMemory().PreFetch(Memory::eMemStore_NavRig);

    tExecutionTarget *it = entityList.begin();
    tExecutionTarget *end = entityList.end();
    for (; it != end; ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2134
        XCORE_ASSERT(executionTarget.pEntity);

        executionTarget.pEntity->ReceiveNavRigLineTestBatch();
    }
}

/**
  \brief Task: orients each target's nav rig to the world topology (when enabled).
  \param entityList  The execution targets.
*/
// 0x82AF74A0
void Manager::Task_OrientNavRigsToWorld(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2144
    PROFILE_FUNCTION();
    if (kNavRigOrientToWorldTopology)
    {
        tExecutionTarget *it = entityList.begin();
        tExecutionTarget *end = entityList.end();
        for (; it != end; ++it)
        {
            tExecutionTarget executionTarget = *it;
#line 2152
            XCORE_ASSERT(executionTarget.pEntity);

            executionTarget.pEntity->OrientNavRigToWorldTopology();
        }
    }
}

/**
  \brief Task: updates each target's intent.
  \param entityList  The execution targets.
*/
// 0x82AF7588
void Manager::Task_UpdateIntents(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2162
    PROFILE_FUNCTION();
    tExecutionTarget *it = entityList.begin();
    tExecutionTarget *end = entityList.end();
    for (; it != end; ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2169
        XCORE_ASSERT(executionTarget.pEntity);

        executionTarget.pEntity->UpdateIntent();
    }
}

/**
  \brief Task: marks each target renderable.
  \param entityList  The execution targets.
*/
// 0x82AF7650
void Manager::Task_SetRenderable(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2178
    PROFILE_FUNCTION();
    for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2182
        XCORE_ASSERT(NULL != executionTarget.pEntity);

        executionTarget.pEntity->SetIsRenderable(true);
    }
}

/**
  \brief Task: forces each target's position to the ground plane (a stand-in for line tests).
  \param entityList  The execution targets.
*/
// 0x82AF7728
void Manager::Task_HackPedestriansLineTests(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2192
    PROFILE_FUNCTION();
    for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2196
        XCORE_ASSERT(executionTarget.pEntity);

        executionTarget.pEntity->Hack_ForcePositionToGroundPlane();
    }
}

/**
  \brief Task: refreshes each target's distances to the camera and player; for pedestrians also finds the nav
         mesh cell they stand on (and, with kDrawCurrentNavCell, draws it and its neighbours).
  \param entityList      The execution targets.
  \param cameraPosition  The game camera's position.
  \param playerPos       The local skater's position.
*/
// 0x82B1CEE0
void Manager::Task_UpdateKeyDistances(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList, const rw::math::vpu::Vector3 &cameraPosition, const rw::math::vpu::Vector3 &playerPos)
{
#line 2206
    PROFILE_FUNCTION();

    MeshMan &meshMan = TheSimulation::Get().GetLivingWorldManager().GetMeshMan();
    for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2212
        XCORE_ASSERT(executionTarget.pEntity);

        if (UCOM::QueryInterface<Sk8::IPedestrian>(executionTarget.pEntity) != NULL)
        {
            Pathogen::tMeshCell meshCell = meshMan.GetMeshStore().GetMeshCell(executionTarget.pEntity->GetPosition());
            static_cast<Sk8::Pedestrian *>(executionTarget.pEntity)->SetPathogenCell(meshCell);

            if (meshCell.IsValid() && kDrawCurrentNavCell)
            {
                Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();
                const rw::math::vpu::Vector3 offset(0.0f, 4.0f, 0.0f);
                const rw::math::vpu::Vector3 neighborOffset(0.0f, 4.1f, 0.0f);

                // The cell, raised 4 m.
                rw::math::vpu::Vector3 point[3];
                point[0] = meshCell.GetPoint(0) + offset;
                point[1] = meshCell.GetPoint(1) + offset;
                point[2] = meshCell.GetPoint(2) + offset;

                debugOverlay.DrawLine3D(point[0], point[1], 1, xcore::tRGBA::kGreen, 12);
                debugOverlay.DrawLine3D(point[1], point[2], 1, xcore::tRGBA::kGreen, 12);
                debugOverlay.DrawLine3D(point[2], point[0], 1, xcore::tRGBA::kGreen, 12);

                // Each neighbour across an edge, and a line between the centroids.
                for (unsigned int edgeIndex = 0; edgeIndex < 3; ++edgeIndex)
                {
                    Pathogen::tMeshEdge edge = meshCell.GetEdge(edgeIndex);
                    Pathogen::tMeshCell cell0 = edge.GetCell(0);
                    Pathogen::tMeshCell cell1 = edge.GetCell(1);
                    const unsigned int cell0ID = cell0.IsValid() ? cell0.GetID() : pegasus::tNavMeshData::kInvalidCellID;
                    Pathogen::tMeshCell neighborCell = (cell0ID == meshCell.GetID()) ? cell1 : cell0;

                    if (neighborCell.IsValid())
                    {
                        rw::math::vpu::Vector3 npoint[3];
                        npoint[0] = neighborCell.GetPoint(0) + neighborOffset;
                        npoint[1] = neighborCell.GetPoint(1) + neighborOffset;
                        npoint[2] = neighborCell.GetPoint(2) + neighborOffset;

                        debugOverlay.DrawLine3D(npoint[0], npoint[1], 1, xcore::tRGBA::kOrange, 12);
                        debugOverlay.DrawLine3D(npoint[1], npoint[2], 1, xcore::tRGBA::kOrange, 12);
                        debugOverlay.DrawLine3D(npoint[2], npoint[0], 1, xcore::tRGBA::kOrange, 12);

                        const rw::math::vpu::Vector3 centroid0 = neighborCell.GetCentroid() + neighborOffset;
                        const rw::math::vpu::Vector3 centroid1 = meshCell.GetCentroid() + offset;
                        debugOverlay.DrawLine3D(centroid0, centroid1, 1, xcore::tRGBA::kPurple, 12);
                    }
                }
            }
        }

        ComputeDistances(*executionTarget.pEntity, cameraPosition, playerPos);
    }
}

/**
  \brief Task: runs each target's state graph update (pre, update, post) with the target's time step.
  \param entityList  The execution targets.
*/
// 0x82AF77F8
void Manager::Task_UpdateStateGraphs(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2286
    PROFILE_FUNCTION();
    for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2290
        XCORE_ASSERT(executionTarget.pEntity);

        executionTarget.pEntity->PreStateGraphUpdate(executionTarget.dT);
        executionTarget.pEntity->UpdateState(executionTarget.dT);
        executionTarget.pEntity->PostStateGraphUpdate();
    }
}

/**
  \brief Task: the navigation update in its stages (pre, seek, A*, update, post).
  \param entityList  The execution targets.
*/
// 0x82B031A8
void Manager::Task_UpdateNavigation(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2301
    PROFILE_FUNCTION();
    Task_PreNavigation(entityList);
    Task_SeekNavigation(entityList);
    Task_AStarNavigation(entityList);
    Task_NavigationDoUpdate(entityList);
    Task_PostNavigation(entityList);
}

/**
  \brief Task: each target's pre-navigation update.
  \param entityList  The execution targets.
*/
// 0x82AF7910
void Manager::Task_PreNavigation(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2312
    PROFILE_FUNCTION();
    for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2317
        XCORE_ASSERT(executionTarget.pEntity);

        executionTarget.pEntity->PreNavigationUpdate();
    }
}

/**
  \brief Task: lets each target's navigation seek (no forced retarget).
  \param entityList  The execution targets.
*/
// 0x82AF79E0
void Manager::Task_SeekNavigation(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2326
    PROFILE_FUNCTION();
    for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2331
        XCORE_ASSERT(executionTarget.pEntity);

        Navigation *pNavigation = executionTarget.pEntity->GetNavigation();
        if (pNavigation != NULL)
        {
            pNavigation->Seek(false);
        }
    }
}

/**
  \brief Task: resolves each target's navigation path (A*).
  \param entityList  The execution targets.
*/
// 0x82AF7AD0
void Manager::Task_AStarNavigation(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2344
    PROFILE_FUNCTION();
    for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2349
        XCORE_ASSERT(executionTarget.pEntity);

        Navigation *pNavigation = executionTarget.pEntity->GetNavigation();
        if (pNavigation != NULL)
        {
            pNavigation->ResolvePath();
        }
    }
}

/**
  \brief Task: updates each target's navigation with the target's time step.
  \param entityList  The execution targets.
*/
// 0x82AF7BC0
void Manager::Task_NavigationDoUpdate(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2362
    PROFILE_FUNCTION();
    for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2367
        XCORE_ASSERT(executionTarget.pEntity);

        Navigation *pNavigation = executionTarget.pEntity->GetNavigation();
        if (pNavigation != NULL)
        {
            pNavigation->Update(executionTarget.dT);
        }
    }
}

/**
  \brief Task: each target's post-navigation update.
  \param entityList  The execution targets.
*/
// 0x82AF7CB0
void Manager::Task_PostNavigation(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &entityList)
{
#line 2380
    PROFILE_FUNCTION();
    for (tExecutionTarget *it = entityList.begin(); it != entityList.end(); ++it)
    {
        tExecutionTarget executionTarget = *it;
#line 2386
        XCORE_ASSERT(executionTarget.pEntity);

        executionTarget.pEntity->PostNavigationUpdate();
    }
}

/**
  \brief The pedestrians within a radius of a ground point, nearest first.
  \param point          The ground (x, z) point.
  \param radius         The search radius.
  \param maxEntities    The size of the result arrays (below kMaxLivingWorldEntities).
  \param pArray         Receives the pedestrians; the slots past the ones found are set to NULL.
  \param distanceArray  Receives their distances.
  \param numEntities    Receives the number found.
*/
// 0x82B152F8
void Manager::GetPedestriansWithinRange(const rw::math::vpu::Vector2 &point, float radius, unsigned int maxEntities, Sk8::ILivingEntity **pArray, float *distanceArray, unsigned int &numEntities)
{
#line 2399
    PROFILE_FUNCTION();

#line 2402
    XCORE_ASSERT(maxEntities < Sk8::LivingWorld::kMaxLivingWorldEntities);

    m_pedestriantree.FindNear(point, radius, sproxyList, distanceArray, numEntities, maxEntities);

    for (unsigned int cx = 0; cx < maxEntities; ++cx)
    {
        if (cx < numEntities)
        {
#line 2409
            XCORE_ASSERT(sproxyList[cx].mData);
        }

        pArray[cx] = (cx < numEntities) ? sproxyList[cx].mData : NULL;
    }

    memset(sproxyList, 0, sizeof(sproxyList));
}

/**
  \brief The props within a radius of a ground point, nearest first.
  \param point          The ground (x, z) point.
  \param radius         The search radius.
  \param maxEntities    The size of the result arrays (below kMaxLivingWorldEntities).
  \param pArray         Receives the props; the slots past the ones found are set to NULL.
  \param distanceArray  Receives their distances.
  \param numEntities    Receives the number found.
*/
// 0x82B15470
void Manager::GetPropsWithinRange(const rw::math::vpu::Vector2 &point, float radius, unsigned int maxEntities, Sk8::ILivingEntity **pArray, float *distanceArray, unsigned int &numEntities)
{
#line 2424
    PROFILE_FUNCTION();

#line 2427
    XCORE_ASSERT(maxEntities < Sk8::LivingWorld::kMaxLivingWorldEntities);

    m_proptree.FindNear(point, radius, sproxyList, distanceArray, numEntities, maxEntities);

    for (unsigned int cx = 0; cx < maxEntities; ++cx)
    {
        if (cx < numEntities)
        {
#line 2434
            XCORE_ASSERT(sproxyList[cx].mData);
        }

        pArray[cx] = (cx < numEntities) ? sproxyList[cx].mData : NULL;
    }

    memset(sproxyList, 0, sizeof(sproxyList));
}

/**
  \brief Whether a sphere touches any pedestrian near it: the sphere's centre is tested in the frame of each
         pedestrian's skater collision body against the pedestrian's half extents grown by the radius.
  \param pos     The sphere's centre.
  \param radius  The sphere's radius.
  \return        true when a pedestrian is touched.
*/
// 0x82B155E8
bool Manager::DoesAnyPedestrianIntersectSphere(const rw::math::vpu::Vector3 &pos, rw::math::vpu::VecFloat radius)
{
    const unsigned int kMaxNearbyEntities = 6;
    Sk8::ILivingEntity *pEntityList[kMaxNearbyEntities];
    float distance[kMaxNearbyEntities];
    const rw::math::vpu::Vector2 pos2D(pos.GetX(), pos.GetZ());
    unsigned int numEntitiesFound = 0;

    GetPedestriansWithinRange(pos2D, radius + rw::math::vpu::VecFloat(2.0f), kMaxNearbyEntities, pEntityList, distance, numEntitiesFound);

    const rw::math::vpu::VecFloat half(0.5f);
    for (unsigned int i = 0; i < numEntitiesFound; ++i)
    {
        Sk8::ILivingEntity *pEntity = pEntityList[i];
        const rw::math::vpu::Matrix44Affine transform = pEntity->GetLivingWorldCollision()->GetSkaterCollisionBody()->GetPosition(0);
        const rw::math::vpu::Vector3 relPos = pos - transform.GetW();
        const rw::math::vpu::Vector3 localPos = rw::math::vpu::TransformVector(relPos, rw::math::vpu::InverseOrthonormal(transform));

        if (kDrawLWPosTest)
        {
            const rw::math::vpu::VecFloat height = radius + half * pEntity->GetHeight();
            const rw::math::vpu::VecFloat width = radius + half * pEntity->GetWidth();
            const rw::math::vpu::VecFloat length = radius + half * pEntity->GetLength();
            Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();
            debugOverlay.DrawBox(transform, rw::math::vpu::Vector3(width, length, height), xcore::tRGBA(0.25f, 1.0f, 0.2f, 1.0f), xcore::tRGBA(0.25f, 1.0f, 0.0f, 0.5f), 1);
#line 2488
            XCORE_PRINT("Physics", "lhw = %f,%f,%f\n", (float)height, (float)length, (float)width);
            XCORE_PRINT("Physics", "relpos =%f,%f,%f\n", (float)relPos.GetX(), (float)relPos.GetY(), (float)relPos.GetZ());
            XCORE_PRINT("Physics", "localpos =%f,%f,%f\n", (float)localPos.GetX(), (float)localPos.GetY(), (float)localPos.GetZ());
        }

        // The body frame's z is the pedestrian's height and y its length.
        if (radius + half * pEntity->GetHeight() > rw::math::vpu::Abs(localPos.GetZ())
            && radius + half * pEntity->GetWidth() > rw::math::vpu::Abs(localPos.GetX())
            && radius + half * pEntity->GetLength() > rw::math::vpu::Abs(localPos.GetY()))
        {
            return true;
        }
    }

    return false;
}

/**
  \brief Whether a sphere touches any vehicle near it: the sphere's centre is tested in each vehicle's target
         frame against the vehicle's half extents grown by the radius (1 m more in height).
  \param pos     The sphere's centre.
  \param radius  The sphere's radius.
  \return        true when a vehicle is touched.
*/
// 0x82B19410
bool Manager::DoesAnyVehicleIntersectSphere(const rw::math::vpu::Vector3 &pos, rw::math::vpu::VecFloat radius)
{
    const unsigned int kMaxNearbyEntities = 6;
    Sk8::ILivingEntity *pEntityList[kMaxNearbyEntities];
    float distance[kMaxNearbyEntities];
    unsigned int numEntitiesFound = 0;
    const rw::math::vpu::Vector2 pos2D(pos.GetX(), pos.GetZ());
    const rw::math::vpu::VecFloat heightAllowance(1.0f);

    GetVehiclesWithinRange(pos2D, radius + rw::math::vpu::VecFloat(8.0f), kMaxNearbyEntities, pEntityList, distance, numEntitiesFound);

    const rw::math::vpu::VecFloat half(0.5f);
    for (unsigned int i = 0; i < numEntitiesFound; ++i)
    {
        Sk8::ILivingEntity *pEntity = pEntityList[i];
        const rw::math::vpu::Matrix44Affine transform = pEntity->GetTargetTransform();
        const rw::math::vpu::VecFloat length = radius + half * pEntity->GetLength();

        if (kDrawLWPosTest)
        {
            const rw::math::vpu::VecFloat lengthExtent = radius + half * pEntity->GetLength();
            const rw::math::vpu::VecFloat width = pEntity->GetWidth();
            const rw::math::vpu::VecFloat height = pEntity->GetHeight();
            Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();
            debugOverlay.DrawBox(transform, rw::math::vpu::Vector3(width, height, lengthExtent), xcore::tRGBA(0.25f, 1.0f, 0.2f, 1.0f), xcore::tRGBA(1.0f, 1.0f, 0.0f, 0.3f), 1);
        }

        const rw::math::vpu::Vector3 localPos = rw::math::vpu::TransformVector(pos - transform.GetW(), rw::math::vpu::InverseOrthonormal(transform));
        if (length > rw::math::vpu::Abs(localPos.GetZ())
            && radius + half * pEntity->GetWidth() > rw::math::vpu::Abs(localPos.GetX())
            && heightAllowance + (radius + half * pEntity->GetHeight()) > rw::math::vpu::Abs(localPos.GetY()))
        {
            return true;
        }
    }

    return false;
}

/**
  \brief Whether a point is inside the body of any vehicle near it (a box from the console variables: half
         the vehicle's width and length less kInsideVehicleTest_X / _Z, kInsideVehicleTest_YSize high,
         raised by kInsideVehicleTest_YOffset).
  \param testPos  The point.
  \return         true when the point is inside a vehicle.
*/
// 0x82B198E0
bool Manager::IsPositionInsideAnyVehicle(const rw::math::vpu::Vector3 &testPos)
{
    const unsigned int kMaxNearbyEntities = 6;
    Sk8::ILivingEntity *pEntityList[kMaxNearbyEntities];
    float distance[kMaxNearbyEntities];
    const rw::math::vpu::Vector2 pos2D(testPos.GetX(), testPos.GetZ());
    unsigned int numEntitiesFound = 0;

    GetVehiclesWithinRange(pos2D, rw::math::vpu::VecFloat(8.0f), kMaxNearbyEntities, pEntityList, distance, numEntitiesFound);

    const rw::math::vpu::VecFloat yOffset(kInsideVehicleTest_YOffset);
    const rw::math::vpu::VecFloat halfYSize(kInsideVehicleTest_YSize * 0.5f);
    const rw::math::vpu::VecFloat half(0.5f);
    for (unsigned int i = 0; i < numEntitiesFound; ++i)
    {
        Sk8::ILivingEntity *pEntity = pEntityList[i];
        rw::math::vpu::Matrix44Affine transform = pEntity->GetTargetTransform();
        transform.SetW(transform.GetY() * (halfYSize + yOffset) + transform.GetW());

        const rw::math::vpu::VecFloat zSize = half * pEntity->GetLength() - kInsideVehicleTest_Z;
        const rw::math::vpu::Vector3 localPos = rw::math::vpu::TransformVector(testPos - transform.GetW(), rw::math::vpu::InverseOrthonormal(transform));

        if (kDrawInsideVehicleTest)
        {
            const rw::math::vpu::VecFloat xSize = half * pEntity->GetWidth() - kInsideVehicleTest_X;
            Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();
            const rw::math::vpu::Vector3 size(xSize, halfYSize, zSize);
            debugOverlay.DrawBox(transform, size, xcore::tRGBA(0.25f, 1.0f, 0.2f, 1.0f), xcore::tRGBA(0.5f, 1.0f, 0.8f, 0.3f), 1);
            debugOverlay.DrawSphere(testPos, 0.2f, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack, 1);
            debugOverlay.DrawAxes(rw::math::vpu::Matrix44Affine(rw::math::vpu::Vector3(1.0f, 0.0f, 0.0f), rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), rw::math::vpu::Vector3(0.0f, 0.0f, 1.0f), testPos), 1.0f, 1);
            Sk8::Physics::PhysicsUtility::DebugDrawVector("localPos", localPos, 200, 400, 1);
            Sk8::Physics::PhysicsUtility::DebugDrawVector("Size", size, 500, 400, 1);
        }

        if (zSize > rw::math::vpu::Abs(localPos.GetZ())
            && half * pEntity->GetWidth() - kInsideVehicleTest_X > rw::math::vpu::Abs(localPos.GetX())
            && halfYSize > rw::math::vpu::Abs(localPos.GetY()))
        {
            if (kDrawInsideVehicleTest)
            {
                SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get().DrawText2D(500, 500, xcore::tRGBA::kRed, true, "INSIDE VEHICLE");
            }
            return true;
        }
    }

    return false;
}

/**
  \brief The vehicles within a radius of a ground point, nearest first.
  \param point          The ground (x, z) point.
  \param radius         The search radius.
  \param maxEntities    The size of the result arrays (below kMaxLivingWorldEntities).
  \param pArray         Receives the vehicles found.
  \param distanceArray  Receives their distances.
  \param numEntities    Receives the number found.
*/
// 0x82B15C00
void Manager::GetVehiclesWithinRange(const rw::math::vpu::Vector2 &point, float radius, unsigned int maxEntities, Sk8::ILivingEntity **pArray, float *distanceArray, unsigned int &numEntities)
{
#line 2683
    PROFILE_FUNCTION();

#line 2686
    XCORE_ASSERT(maxEntities < Sk8::LivingWorld::kMaxLivingWorldEntities);

    m_vehicletree.FindNear(point, radius, sproxyList, distanceArray, numEntities, maxEntities);

    // Unlike the pedestrian and prop versions, only the slots found are written.
    for (unsigned int cx = 0; cx < numEntities; ++cx)
    {
        if (cx < numEntities)
        {
#line 2693
            XCORE_ASSERT(sproxyList[cx].mData);
        }

        pArray[cx] = (cx < numEntities) ? sproxyList[cx].mData : NULL;
    }

    memset(sproxyList, 0, sizeof(sproxyList));
}

/**
  \brief A random position on the ground plane around a point, between two radii.
  \param relativePos  The centre.
  \param innerRadii   The smallest distance from the centre.
  \param outerRadii   The largest distance from the centre.
  \return             The position.
*/
// 0x82AE3398
rw::math::vpu::Vector3 Manager::RandomPosition(const rw::math::vpu::Vector3 &relativePos, float innerRadii, float outerRadii)
{
    const rw::math::vpu::Vector3 direction = rw::math::vpu::Normalize(rw::math::vpu::Vector3(LWRand() - 0.5f, 0.0f, LWRand() - 0.5f));

    const float distance = LWRand() * (outerRadii - innerRadii) + innerRadii;

    return relativePos + direction * rw::math::vpu::VecFloat(distance);
}

/**
  \brief Refreshes an entity's viewport and player distances, and its RAIN (road network) data: pedestrians look
         it up with their nav cell's score; vehicles only while their collision is colliding (none otherwise).
  \param pEntity         The entity.
  \param cameraPosition  The game camera's position.
  \param playerPos       The local skater's position.
*/
// 0x82B19FB0
void Manager::ComputeDistances(Sk8::ILivingEntity &pEntity, const rw::math::vpu::Vector3 &cameraPosition, const rw::math::vpu::Vector3 &playerPos)
{
    const rw::math::vpu::Vector3 pos = pEntity.GetPosition();
    const rw::math::vpu::Vector3 distVect = cameraPosition - pos;
    const rw::math::vpu::Vector3 playerDistVect = playerPos - pos;
    const rw::math::vpu::VecFloat magnitude = rw::math::vpu::Magnitude(distVect);
    const rw::math::vpu::Vector3 normal = rw::math::vpu::Normalize(distVect);
    const rw::math::vpu::VecFloat playerMagnitude = rw::math::vpu::Magnitude(playerDistVect);
    const rw::math::vpu::Vector3 playerNormal = rw::math::vpu::Normalize(playerDistVect);

    pEntity.m_pCoreData->mViewportDistance.Set(magnitude, distVect, normal, 0);
    pEntity.m_pCoreData->mPlayerDistance.Set(playerMagnitude, playerDistVect, playerNormal, 0);

    RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    bool bCheckNavCells = true;
    float navCellScore = 1.0f;
    switch (pEntity.GetEntityType())
    {
        case eBaseEntityType_VEHICLETYPE:
#line 2744
            XCORE_ASSERT(pEntity.GetLivingWorldCollision() != 0);
            if (!pEntity.GetLivingWorldCollision()->IsColliding())
            {
                pEntity.SetRAINData(NULL);
                return;
            }
            break;

        case eBaseEntityType_PEDESTRIANTYPE:
#line 2749
            XCORE_ASSERT(pEntity.GetLivingWorldCollision() != 0);
            navCellScore = Pathogen::MeshStore::GetCellScore(static_cast<Sk8::Pedestrian &>(pEntity).GetPathogenCell(), 0.0f);
            bCheckNavCells = false;
            break;
    }

    pEntity.SetRAINData(rainMan.GetPointRoadData(pos, bCheckNavCells, navCellScore));
}

/**
  \brief Hands a copy of a behaviour source's transferable behaviour to an entity when the entity is within the
         behaviour's radius, does not already run it, accepts it and the behaviour activates for it.
  \param pSource  The behaviour source.
  \param tb       The transferable behaviour.
  \param pEntity  The candidate entity (may be NULL).
  \return         true when the behaviour was transferred.
*/
// 0x82ACA590
bool Manager::DoBehaviourPluginTransfer(IBehaviourSource *pSource, ::BehaviourGraph::TransferableBehaviour *tb, Sk8::ILivingEntity *pEntity)
{
    if (pEntity != NULL && pEntity->GetBehaviourPlugin() == NULL)
    {
        ::BehaviourGraph::TransferableBehaviour *pCurrentBehaviour = pEntity->GetBehaviourPlugin();
        const rw::math::vpu::VecFloat distance = rw::math::vpu::Magnitude(pSource->GetPosition() - pEntity->GetPosition());

        if ((tb->GetRadius() > distance && pCurrentBehaviour == NULL)
            || (tb->GetRadius() > distance && pCurrentBehaviour != NULL && !(*pCurrentBehaviour == *tb)))
        {
            // The activation is a bool, compared as a float (as shipped).
            const bool bActivated = tb->GetActivation(tb->GetController()->GetRootContext(), pEntity) == 1.0f;
            if (bActivated)
            {
                if (pEntity->CanSetBehaviourPlugin(tb))
                {
                    ::BehaviourGraph::TransferableBehaviour *pCopy = tb->Copy();
                    pSource->AddBehaviourSink(*pEntity);
                    pEntity->SetBehaviourPlugin(pCopy);
                    return true;
                }
            }
        }
    }

    return false;
}

/**
  \brief Drops the plug-ins whose removal was requested, then every 11th frame offers each behaviour source's
         transferable behaviours to every pedestrian.
*/
// 0x82AE34E8
void Manager::EvaluateTransferableBehaviours()
{
    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllLivingWorldEntities.begin(); it != mAllLivingWorldEntities.end(); ++it)
    {
        if ((*it)->PluginRemovalRequested())
        {
            (*it)->SetBehaviourPlugin(NULL);
        }
    }

    behaviourevaluateframesavertimer = (behaviourevaluateframesavertimer <= 10) ? behaviourevaluateframesavertimer + 1 : 0;
    if (behaviourevaluateframesavertimer == 0)
    {
        for (eastl::ListIterator<IBehaviourSource *, IBehaviourSource **, IBehaviourSource *&> it = mBehaviourMan.BeginSourceList(); it != mBehaviourMan.EndSourceList(); ++it)
        {
            IBehaviourSource *pSource = *it;
            // Not used (as shipped).
            const rw::math::vpu::Vector3 sourcePos = pSource->GetPosition();
            if (pSource->CanTransferBehaviourPlugin())
            {
                for (unsigned int i = 0; i < pSource->GetNumTransferableBehaviours(); ++i)
                {
                    eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> ptr = pSource->GetTransferableBehaviour(i);
                    for (eastl::fixed_list<Sk8::Pedestrian *, 60, false>::iterator pedIt = mAllPedestrianEntities.begin(); pedIt != mAllPedestrianEntities.end(); ++pedIt)
                    {
                        DoBehaviourPluginTransfer(pSource, ptr.get(), *pedIt);
                    }
                }
            }
        }
    }
}

/**
  \brief Updates every entity's level of detail and simulation level from its viewport distance (pedestrians
         chasing the skater stay at full simulation), moving entities between the execution groups.
*/
// 0x82AF7D80
void Manager::UpdateLOSLODAndVisibility()
{
#line 2847
    PROFILE_FUNCTION();

    // An entity with the levels it should have and the ones it has.
    struct tLODLevel
    {
        Sk8::ILivingEntity *pEntity;
        eLODType newlodtype;
        eLOSimType newsimtype;
        eLOSimType currentSimtype;
        eLODType currentLodtype;
    };

    tLODLevel loddata[kMaxLivingWorldEntities];
    unsigned int numEntities = 0;
    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllLivingWorldEntities.begin(); it != mAllLivingWorldEntities.end(); ++it, ++numEntities)
    {
        tLODLevel &lodLevel = loddata[numEntities];
        lodLevel.pEntity = *it;
        lodLevel.newlodtype = (*it)->TestLODRange();
        lodLevel.newsimtype = (*it)->TestLOSRange();
        lodLevel.currentSimtype = (*it)->GetLOSimType();
        lodLevel.currentLodtype = (*it)->GetLODType();

        if (UCOM::QueryInterface<Sk8::IPedestrian>(lodLevel.pEntity) != NULL && static_cast<Sk8::Pedestrian *>(lodLevel.pEntity)->IsChasingSkater())
        {
            lodLevel.newsimtype = eLOSimType_HiFI;
        }
    }

    for (unsigned int i = 0; i < numEntities; ++i)
    {
        tLODLevel &lodLevel = loddata[i];
        if (lodLevel.newlodtype != lodLevel.currentLodtype && lodLevel.pEntity->OnLODSwitch(lodLevel.currentLodtype, lodLevel.newlodtype))
        {
            lodLevel.pEntity->SetLODType(lodLevel.newlodtype);
        }

        if (lodLevel.newsimtype != lodLevel.currentSimtype && lodLevel.pEntity->OnLOSimFrameRateSwitch(lodLevel.currentSimtype, lodLevel.newsimtype))
        {
            RemoveFromLOSList(*lodLevel.pEntity);
            lodLevel.pEntity->SetLOSimType(lodLevel.newsimtype);
            AddToLOSList(*lodLevel.pEntity);
            lodLevel.pEntity->OnLOSimFrameRateSwitched();
        }
    }
}

/**
  \brief Takes an entity out of the execution group of its simulation level.
  \param pEntity  The entity.
*/
// 0x82ACA830
void Manager::RemoveFromLOSList(Sk8::ILivingEntity &pEntity)
{
    switch (pEntity.GetLOSimType())
    {
        case eLOSimType_NoFI:
            mNoFi_ExecutionGroup.RemoveLOSimAble(pEntity);
            break;

        case eLOSimType_LoFI:
            mLoFi_ExecutionGroup.RemoveLOSimAble(pEntity);
            break;

        case eLOSimType_HiFI:
            mHiFi_ExecutionGroup.RemoveLOSimAble(pEntity);
            break;
    }
}

/**
  \brief Puts an entity into the execution group of its simulation level.
  \param pEntity  The entity.
*/
// 0x82ACA8A8
void Manager::AddToLOSList(Sk8::ILivingEntity &pEntity)
{
    switch (pEntity.GetLOSimType())
    {
        case eLOSimType_NoFI:
            mNoFi_ExecutionGroup.AddLOSimAble(pEntity);
            break;

        case eLOSimType_LoFI:
            mLoFi_ExecutionGroup.AddLOSimAble(pEntity);
            break;

        case eLOSimType_HiFI:
            mHiFi_ExecutionGroup.AddLOSimAble(pEntity);
            break;
    }
}

/**
  \brief Registers a new ped group: entity list, group list and the group map (by entity ID).
  \param group  The group.
*/
// 0x82B08B78
void Manager::AddToManager(Sk8::PedGroup &group)
{
    mAllLivingWorldEntities.push_back(&group);
    mAllGroups.push_back(&group);
    mGroupMap.insert(eastl::pair<const unsigned int, Sk8::ILivingEntity *>(group.GetID(), &group));
}

/**
  \brief Registers a new vehicle: entity list, vehicle list and the vehicle map (by entity ID).
  \param vehicle  The vehicle.
*/
// 0x82B08C28
void Manager::AddToManager(Sk8::Vehicle &vehicle)
{
    mAllLivingWorldEntities.push_back(&vehicle);
    mAllVehicles.push_back(&vehicle);
    mVehicleMap.insert(eastl::pair<const unsigned int, Sk8::ILivingEntity *>(vehicle.GetID(), &vehicle));
}

/**
  \brief Registers a new pedestrian: entity list, pedestrian list and the pedestrian map (by entity ID).
  \param ped  The pedestrian.
*/
// 0x82B08CD8
void Manager::AddToManager(Sk8::Pedestrian &ped)
{
    mAllLivingWorldEntities.push_back(&ped);
    mAllPedestrianEntities.push_back(&ped);
    mPedestrianMap.insert(eastl::pair<const unsigned int, Sk8::Pedestrian *>(ped.GetID(), &ped));
}

/**
  \brief Registers a new prop: entity list, prop list and the prop map (by entity ID).
  \param prop  The prop.
*/
// 0x82B08D88
void Manager::AddToManager(Sk8::Prop &prop)
{
    mAllLivingWorldEntities.push_back(&prop);
    mAllPropEntities.push_back(&prop);
    mPropMap.insert(eastl::pair<const unsigned int, Sk8::ILivingEntity *>(prop.GetID(), &prop));
}

/**
  \brief The vehicle with an entity ID.
  \param index  The entity ID.
  \return       The vehicle, or NULL.
*/
// 0x82AF8168
Sk8::Vehicle *Manager::GetVehicle(unsigned int index)
{
    Sk8::Vehicle *pVehicle = NULL;
    eastl::fixed_hash_map<unsigned int, Sk8::ILivingEntity *, 340, 341, false>::iterator vehicleIter = mVehicleMap.find(index);
    if (vehicleIter != mVehicleMap.end())
    {
        pVehicle = static_cast<Sk8::Vehicle *>(vehicleIter->second);
    }

    return pVehicle;
}

/**
  \brief The pedestrian with an entity ID.
  \param index  The entity ID.
  \return       The pedestrian, or NULL.
*/
// 0x82AF81F8
Sk8::Pedestrian *Manager::GetPedestrian(unsigned int index)
{
    Sk8::Pedestrian *pPedestrian = NULL;
    eastl::fixed_hash_map<unsigned int, Sk8::Pedestrian *, 60, 61, false>::iterator pedestrianIter = mPedestrianMap.find(index);
    if (pedestrianIter != mPedestrianMap.end())
    {
        pPedestrian = pedestrianIter->second;
    }

    return pPedestrian;
}

/**
  \brief The prop with an entity ID.
  \param index  The entity ID.
  \return       The prop, or NULL.
*/
// 0x82AF8288
Sk8::Prop *Manager::GetProp(unsigned int index)
{
    Sk8::Prop *pProp = NULL;
    eastl::fixed_hash_map<unsigned int, Sk8::ILivingEntity *, 340, 341, false>::iterator propIter = mPropMap.find(index);
    if (propIter != mPropMap.end())
    {
        pProp = static_cast<Sk8::Prop *>(propIter->second);
    }

    return pProp;
}

/**
  \brief The waypoint group prop registered under a waypoint group GUID.
  \param guid  The waypoint group's local GUID.
  \return      The waypoint group, or NULL.
*/
// 0x82AF8318
Sk8::WaypointGroup *Manager::GetWaypointByGUID(unsigned __int64 guid)
{
    Sk8::WaypointGroup *pWaypointGroup = NULL;
    eastl::fixed_hash_map<unsigned __int64, Sk8::Prop *, 256, 257, false>::iterator propIter = mWaypointGUIDMap.find(guid);
    if (propIter != mWaypointGUIDMap.end())
    {
        pWaypointGroup = static_cast<Sk8::WaypointGroup *>(propIter->second);
    }

    return pWaypointGroup;
}

/**
  \brief Collects the entities to serialise (replays): every renderable entity that is not being culled adds
         itself.
  \param serializable  Receives the entities.
*/
// 0x82AE3750
void Manager::GetSerializable(eastl::fixed_vector<Sk8::ILivingEntity const *,340,0,eastl::allocator> &serializable) const
{
    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::const_iterator it = mAllLivingWorldEntities.begin(); it != mAllLivingWorldEntities.end(); ++it)
    {
        Sk8::ILivingEntity *pEntity = *it;
        if (pEntity->IsRenderable() && pEntity->GetCullStatus() == tCoreEntityData::eCullStatus_Normal)
        {
            pEntity->GetSerializable(serializable);
        }
    }
}

/**
  \brief Runs a physics line test now (against the visual island when there is one) and measures the hit.
  \param fatness        The thickness of the test.
  \param startPos       The start of the line.
  \param endPos         The end of the line.
  \param distance       Receives the distance from the start to the hit.
  \param pDebugOverlay  Unused.
  \return               true when the line hit something.
*/
// 0x82AE37F0
bool Manager::TestLineWithPhysicsLineTest(rw::math::vpu::VecFloat fatness, const rw::math::vpu::Vector3 &startPos, const rw::math::vpu::Vector3 &endPos, float &distance, Sk8::Debug::DebugOverlay *pDebugOverlay)
{
    ++livingworldlinetestcountperframe;

    const rw::collision::VolumeLineSegIntersectResult *pResult = TheSimulation::Get().GetPhysicsWorld().GetVisualIsland().LineCollisionTest(startPos, endPos, fatness);
    if (pResult != NULL && pResult->lineParam != 0.0f)
    {
        distance = rw::math::vpu::Magnitude(pResult->position - startPos);
        return true;
    }

    return false;
}

/**
  \brief Measures the hit of a physics line test a batch already ran.
  \param pGroundProjection  The test's result (NULL: no hit).
  \param fatness            The thickness of the test (unused).
  \param startPos           The start of the line.
  \param endPos             The end of the line (unused).
  \param distance           Receives the distance from the start to the hit.
  \param pDebugOverlay      Unused.
  \return                   true when the line hit something.
*/
// 0x82ACA920
bool Manager::TestLineWithPhysicsLineTest(const rw::collision::VolumeLineSegIntersectResult *pGroundProjection, rw::math::vpu::VecFloat fatness, const rw::math::vpu::Vector3 &startPos, const rw::math::vpu::Vector3 &endPos, float &distance, Sk8::Debug::DebugOverlay *pDebugOverlay)
{
    ++livingworldlinetestcountperframe;

    if (pGroundProjection != NULL && pGroundProjection->lineParam != 0.0f)
    {
        distance = rw::math::vpu::Magnitude(pGroundProjection->position - startPos);
        return true;
    }

    return false;
}

/**
  \brief Lets every entity drop its references into a nav mesh tile that is going away.
  \param pHandle  The tile.
*/
// 0x82AE39D8
void Manager::ReleaseNavMeshTile(Pathogen::NavTileHandle *pHandle)
{
    for (eastl::fixed_list<Sk8::ILivingEntity *, 340, false>::iterator it = mAllLivingWorldEntities.begin(); it != mAllLivingWorldEntities.end(); ++it)
    {
        (*it)->ReleaseNavMeshTile(pHandle);
    }
}

/**
  \brief Finds the ground under (or over) a position with one comprehensive physics line test along y, either
         the lowest hit or the hit nearest the position.
  \param position           The position.
  \param fLineOffsetLength  The half length of the vertical test line.
  \param groundNormal       Receives the normal of the hit chosen.
  \param bTestValid         Receives whether anything was hit.
  \param bChooseLowestY     Choose the lowest hit (otherwise the nearest in y).
  \return                   The position moved to the hit's height (unchanged when nothing was hit).
*/
// 0x82AF83B0
rw::math::vpu::Vector3 Manager::ValidateYWithPhysicsLineTest(const rw::math::vpu::Vector3 &position, float fLineOffsetLength, rw::math::vpu::Vector3 &groundNormal, bool &bTestValid, bool bChooseLowestY)
{
#line 3200
    PROFILE_FUNCTION();

    // Initialised by the first call only: later calls keep its line length (as shipped).
    static const rw::math::vpu::Vector3 vCollisionCheckOffset(0.0f, fLineOffsetLength * -1.0f, 0.0f);

    ++livingworldlinetestcountperframe;

    rw::collision::VolumeLineSegIntersectResult pGroundProjection[64];
    const unsigned int numHits = TheSimulation::Get().GetPhysicsWorld().GetVisualIsland().LineCollisionTestComprehensive(position - vCollisionCheckOffset, position + vCollisionCheckOffset, pGroundProjection, 64);

    const rw::math::vpu::Vector3 point1 = position - vCollisionCheckOffset;
    const rw::math::vpu::Vector3 point2 = position + vCollisionCheckOffset;
    if (numHits != 0)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();
        if (kDrawPhysicsLineTests)
        {
            debugOverlay.DrawSphere(point1, 0.2f, xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, 30);
            debugOverlay.DrawSphere(point2, 0.2f, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 30);
        }

        if (bChooseLowestY)
        {
            rw::math::vpu::VecFloat lowestY = pGroundProjection[0].position.GetY();
            groundNormal = pGroundProjection[0].normal;
            for (unsigned int i = 0; i < numHits; ++i)
            {
                if (pGroundProjection[i].lineParam != 0.0f)
                {
                    if (kDrawPhysicsLineTests)
                    {
                        debugOverlay.DrawSphere(pGroundProjection[i].position, 0.1f, xcore::tRGBA::kYellow, xcore::tRGBA::kBlue, 30);
                        debugOverlay.DrawLine3D(point1, point2, 1, xcore::tRGBA::kYellow, 30);
                    }

                    if (lowestY > pGroundProjection[i].position.GetY())
                    {
                        lowestY = pGroundProjection[i].position.GetY();
                        groundNormal = pGroundProjection[i].normal;
                    }
                }
            }

            bTestValid = true;
            return rw::math::vpu::Vector3(position.GetX(), lowestY, position.GetZ());
        }
        else
        {
            unsigned int closestHit = 0;
            rw::math::vpu::VecFloat closestYDistance = rw::math::vpu::Abs(pGroundProjection[0].position.GetY() - position.GetY());
            for (unsigned int i = 0; i < numHits; ++i)
            {
                if (pGroundProjection[i].lineParam != 0.0f)
                {
                    const rw::math::vpu::VecFloat yDistance = rw::math::vpu::Abs(pGroundProjection[i].position.GetY() - position.GetY());
                    if (closestYDistance > yDistance)
                    {
                        closestYDistance = yDistance;
                        closestHit = i;
                    }
                }
            }

            groundNormal = pGroundProjection[closestHit].normal;
            bTestValid = true;
            return rw::math::vpu::Vector3(position.GetX(), pGroundProjection[closestHit].position.GetY(), position.GetZ());
        }
    }

    if (kDrawPhysicsLineTests)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();
        debugOverlay.DrawSphere(point1, 0.2f, xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, 30);
        debugOverlay.DrawSphere(point2, 0.2f, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 30);
        debugOverlay.DrawLine3D(point1, point2, 1, xcore::tRGBA::kGray, 30);
    }

    bTestValid = false;
    return position;
}

/**
  \brief Moves new pedestrians on to the next motion graph pool: the pedestrians use pools 2 and 3 in turn.
*/
// 0x82ACA9F8
void Manager::IncrementPedestrianMotionGraphPoolIndex()
{
    enum { kFirstPedestrianMotionGraphPool = 2 };

    mPedAnimConstructInfo.MotionGraphPool = (mPedAnimConstructInfo.MotionGraphPool - kFirstPedestrianMotionGraphPool + 1) % tAnimData::kMaxPedestrianMotionGraphPool
                                          + kFirstPedestrianMotionGraphPool;
}

/**
  \brief Debug: spawns one of every pedestrian character.
*/
// 0x82B1A320
void Manager::DebugSpawnAllCharacters()
{
    DebugSpawnAllCharacterTypes(NULL);
}

/**
  \brief The pedestrian with an entity ID (for Juice).
  \param id  The entity ID.
  \return    The pedestrian, or NULL.
*/
// 0x82AE3A38
Sk8::Pedestrian *Manager::GetJuicePedestrian(unsigned int id)
{
    for (eastl::fixed_list<Sk8::Pedestrian *, 60, false>::iterator it = mAllPedestrianEntities.begin(); it != mAllPedestrianEntities.end(); ++it)
    {
        Sk8::Pedestrian *pPedestrian = *it;
        if (pPedestrian->GetID().ID == id)
        {
            return pPedestrian;
        }
    }

    return NULL;
}

} // namespace LivingWorld
} // namespace Sk8
