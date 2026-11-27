// (c) Electronic Arts. All Rights Reserved.
/// \file
/// RAINMan: the living world's road network (RAIN): loads the roads, intersections and super roads of the streamed
/// RAIN data, connects them, keeps the KD-trees of their points and answers point-on-road queries.
#include "rainman.h"

#include "livingworldmanager.h"
#include "assets/gameassetmanager.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/rain/intersection.h"
#include "livingworld/rain/road.h"
#include "livingworld/rain/superroad.h"
#include "livingworld/util/geotests.h"
#include "livingworld_ai/pathogen/meshstore.h"
#include "main/modules/gamemodule.h"
#include "physics/output/data/physout.h"
#include "scaffold/util/ucrc.h"
#include "sim/sim.h"
#include "entity/SkaterManager.h"
#include "livingworld/collision/livingworldcollision.h"
#include "livingworld/rain/passage.h"
#include "livingworld/rain/pin.h"
#include "livingworld/rain/segment.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "main/sk8appman.h"

// Collection keys of the RAIN attributes (Attrib::StringToKey of the names; the binary has them as constants).
#define TRAFFICLIGHTS_COLLECTION_KEY 0x835587ECAD20014Eull  // "trafficlights"
#define ROADNETWORK_COLLECTION_KEY   0x991DF788B8F61295ull  // "roadnetwork"
#define LIVINGWORLD_COLLECTION_KEY   0xF97B9086CAA50C53ull  // "livingworld"
#line 26
namespace Sk8 {
namespace LivingWorld {

static cVarBoolRef kLivingWorldDrawEntityRoadNetworkTests("AI_RAIN", "kLivingWorldDrawEntityRoadNetworkTests", "Draw Entity Road Network Tests", false, NULL);
static cVarBoolRef kUpdateAllIntersections("AI_RAIN", "kUpdateAllIntersections", "Update All Intersections", false, NULL);
static cVarBoolRef kUpdateAllRoads("AI_RAIN", "kUpdateAllRoads", "Update All Roads", false, NULL);
static cVarBoolRef kEnableStreamingForcedProfiling("AI_RAIN", "kEnableStreamingForcedProfiling", "Enable Streaming Forced Profiling", false, NULL);


static cVarBoolRef kDrawStatistics("AI_RAIN", "kDrawStatistics", "Draw RAIN Statistics", false, NULL);


Sk8::util::tListProxy<tRAINItemData> RAINMan::sproxyList[16];

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerHolder;
typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;
typedef eastl::hash_map<assman::cAssetID,pegasus::tRAINData *,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::allocator,0> tRAINChunkMap;
typedef eastl::fixed_hash_map<unsigned __int64,RAIN::Intersection *,72,73,1,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> tIntersectionMap;
typedef eastl::fixed_hash_map<unsigned __int64,RAIN::Road *,144,145,1,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> tRoadMap;
typedef eastl::fixed_hash_map<unsigned __int64,RAIN::SuperRoad *,144,145,1,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> tSuperRoadMap;
typedef eastl::fixed_list<Sk8::ILivingEntity *,340,0,eastl::allocator> tEntityList;

enum
{
    kMaxIntersections = 72,             ///< Capacity of the intersection memory store (and mIntersections).
    kMaxRoads = 144,                    ///< Capacity of the road and super road memory stores.
    kMaxSuperRoads = 144,
    kMaxRAINItemPoints = 3168,          ///< tRAINItemData blocks: two per road segment and per intersection.
    kMaxIntersectionKDNodes = 288,      ///< KD-tree nodes: four points per intersection,
    kMaxRoadKDNodes = 2880,             ///< two per road segment.
    kMaxNearItems = 16,                 ///< Items a point query looks at (sproxyList).
    kStatisticsX = 200,                 ///< Screen position of the kDrawStatistics text.
    kStatisticsY = 400,
    kStatisticsLineHeight = 20
};

#line 45
/**
  \brief Sets up the traffic lights and the attributes (trafficlights, roadnetwork, livingworld debug); the memory
         stores are made by Init.
*/
// 0x82B0E040
RAINMan::RAINMan()
    : mRAINDataOffset(0.0f, 0.0f)
    , mRAINDataWidth(0.0f, 0.0f)
    , mTrafficLightAttribs(TRAFFICLIGHTS_COLLECTION_KEY, 0)
    , mRAINAttribs(ROADNETWORK_COLLECTION_KEY, 0)
    , mDebugAttribs(LIVINGWORLD_COLLECTION_KEY, 0)
{
}

/**
  \brief Destroys the members.
*/
// 0x82B083B0
#line 49
RAINMan::~RAINMan()
{
}

/**
  \brief Makes the memory stores and gives each of the four traffic lights its state cycle: the odd lights start on
         green, the even ones red while the others run green and yellow.
*/
// 0x82B0E378
#line 53
void RAINMan::Init()
{
    InitMemory();

    const rw::math::vpu::VecFloat greenLightTime(mTrafficLightAttribs.GreenLightTime());
    const rw::math::vpu::VecFloat yellowLightTime(mTrafficLightAttribs.YellowLightTime());
    const rw::math::vpu::VecFloat noPassageLagTime(mTrafficLightAttribs.NoPassageLagTime());
    const rw::math::vpu::VecFloat pedBriskWalkDurationPercentage(mTrafficLightAttribs.PedBriskWalkDurationPercentage());

    for (unsigned int i = 0; i < 4; ++i)
    {
        RAIN::TrafficLight &trafficLight = mTrafficLights[i];
        trafficLight.SetPedBriskWalkDurationPercentage(pedBriskWalkDurationPercentage);
        if (i & 1)
        {
            trafficLight.AddState(RAIN::TrafficLight::LIGHTSTATE_RED, noPassageLagTime);
            trafficLight.AddState(RAIN::TrafficLight::LIGHTSTATE_GREEN, greenLightTime);
            trafficLight.AddState(RAIN::TrafficLight::LIGHTSTATE_YELLOW, yellowLightTime);
            trafficLight.AddState(RAIN::TrafficLight::LIGHTSTATE_RED, noPassageLagTime);
            trafficLight.AddState(RAIN::TrafficLight::LIGHTSTATE_RED, greenLightTime + yellowLightTime);
        }
        else
        {
            trafficLight.AddState(RAIN::TrafficLight::LIGHTSTATE_RED, noPassageLagTime);
            trafficLight.AddState(RAIN::TrafficLight::LIGHTSTATE_RED, greenLightTime + yellowLightTime);
            trafficLight.AddState(RAIN::TrafficLight::LIGHTSTATE_RED, noPassageLagTime);
            trafficLight.AddState(RAIN::TrafficLight::LIGHTSTATE_GREEN, greenLightTime);
            trafficLight.AddState(RAIN::TrafficLight::LIGHTSTATE_YELLOW, yellowLightTime);
        }
    }
}

/**
  \brief Disconnects and frees every intersection and road and drops the memory stores. Super roads are left to
         RemoveRAINData.
*/
// 0x82B0E660
#line 87
void RAINMan::DeInit()
{
    for (tIntersectionMap::iterator it = mIntersections.begin(); it != mIntersections.end(); ++it)
    {
        RAIN::Intersection *pIntersection = it->second;
        if (pIntersection != NULL)
        {
            DisconnectItem(pIntersection);
            pIntersection->Deinit();
            pIntersection->~Intersection();
            mpMemory->FreeBlock(RAINMemory::eRAINMemStore_Intersections, pIntersection);
        }
    }
    mIntersections.clear();

    for (tRoadMap::iterator it = mRoads.begin(); it != mRoads.end(); ++it)
    {
        RAIN::Road *pRoad = it->second;
        if (pRoad != NULL)
        {
            DisconnectItem(pRoad);
            pRoad->Deinit();
            pRoad->~Road();
            mpMemory->FreeBlock(RAINMemory::eRAINMemStore_Roads, pRoad);
        }
    }
    mRoads.clear();

    DeInitMemory();
}

/**
  \brief Makes the memory stores of the intersections, roads, super roads and KD-tree items, and the KD-tree buffers.
*/
// 0x82B084F0
#line 125
void RAINMan::InitMemory()
{
    const xcore::MemCategoryID memCategory("RAIN Memory");
    mpMemory = new (memCategory, EA::Allocator::MEM_PERM) RAINMemory;
    mpMemory->Init(RAINMemory::eRAINMemStore_Intersections, sizeof(RAIN::Intersection), kMaxIntersections, "Intersection MemStore");
    mpMemory->Init(RAINMemory::eRAINMemStore_Roads, sizeof(RAIN::Road), kMaxRoads, "Roads MemStore");
    mpMemory->Init(RAINMemory::eRAINMemStore_SuperRoads, sizeof(RAIN::SuperRoad), kMaxSuperRoads, "SuperRoads MemStore");
    mpMemory->Init(RAINMemory::eRAINMemStore_ItemPoints, sizeof(tRAINItemData), kMaxRAINItemPoints, "RAIN KDTree Items MemStore");
    AllocKDBuffers();
}

/**
  \brief Drops the KD-tree buffers and the memory stores.
*/
// 0x82B08620
#line 139
void RAINMan::DeInitMemory()
{
    DeAllocKDBuffers();
    for (unsigned int i = 0; i < RAINMemory::eRAINMemStore_NUMDATASTORES; ++i)
    {
        mpMemory->DeInit((RAINMemory::eRAINMemStore)i);
    }
    delete mpMemory;
    mpMemory = NULL;
}

/**
  \brief Builds the super roads, roads and intersections of a loaded RAIN chunk, connects them and records the chunk.
         Its points go into the KD-trees at once in an initial spawn, else on a later Update.
  \param assetID  The RAIN chunk's asset.
*/
// 0x82B10370
#line 153
void RAINMan::AddRAINData(assman::cAssetID assetID)
{
    PROFILE_FUNCTION();

    if (kEnableStreamingForcedProfiling)
    {
        AppModule *pModule = SK8App->GetActiveModule();
        if (pModule != NULL && pModule->GetType() == GameModule::MODULE_TYPE)
        {
            static_cast<GameModule *>(pModule)->ForceAnalyze();
        }
    }

    pegasus::tRAINData *pRAINData = GameAssetManagerHolder::Get().GetRegistryObject<pegasus::tRAINData>(assetID);
    if (pRAINData != NULL)
    {
        {
#line 178
            PROFILE_SCOPE(Load_SuperRoads);
            for (unsigned int i = 0; i < pRAINData->m_iNumSuperRoads; ++i)
            {
                pegasus::tRAINSuperRoad *pPegasusSuperRoad = &pRAINData->m_pSuperRoads[i];
                if (pPegasusSuperRoad != NULL && GetSuperRoad(pPegasusSuperRoad->m_NameID) == NULL)
                {
                    char *pBlock = mpMemory->RequestBlock(RAINMemory::eRAINMemStore_SuperRoads);
                    if (pBlock == NULL)
                    {
#line 194
                        XCORE_PRINT("LivingWorld", "Could not allocate SuperRoad\n");
                        break;
                    }

                    RAIN::SuperRoad *pSuperRoad = new (pBlock) RAIN::SuperRoad(pPegasusSuperRoad);
                    pSuperRoad->Init();
                    mSuperRoads[pSuperRoad->GetID()] = pSuperRoad;
                }
            }
        }

        eastl::fixed_vector<RAIN::Road *,256,0,eastl::allocator> roadVect;
        eastl::fixed_vector<RAIN::Intersection *,256,0,eastl::allocator> intersectVect;
        {
#line 215
            PROFILE_SCOPE(Load_Roads);
            for (unsigned int i = 0; i < pRAINData->m_iNumRoads; ++i)
            {
                pegasus::tRAINRoad *pPegasusRoad = &pRAINData->m_pRoads[i];
                if (pPegasusRoad != NULL)
                {
                    char *pBlock = mpMemory->RequestBlock(RAINMemory::eRAINMemStore_Roads);
                    if (pBlock == NULL)
                    {
#line 226
                        XCORE_PRINT("LivingWorld", "Could not allocate Road\n");
                        break;
                    }

                    RAIN::Road *pRoad = new (pBlock) RAIN::Road(pPegasusRoad);
                    pRoad->Init();
                    ConnectItem(pRoad);

                    RAIN::SuperRoad *pSuperRoad = GetSuperRoad(pRoad->GetSuperRoadID());
#line 236
                    XCORE_ASSERT_MSG(pSuperRoad != NULL, "Super Road does not exist in the file!\n");
                    pSuperRoad->AddRoad(pRoad);

#line 240
                    XCORE_ASSERT_MSG(mRoads.find(pRoad->GetID()) == mRoads.end(), "Duplicate Road\n");
                    mRoads[pRoad->GetID()] = pRoad;
                    roadVect.push_back(pRoad);

#line 246
                    XCORE_PRINT("Traffic", "Adding Road: %I64x\n", pRoad->GetID());
                }
            }
        }

        {
#line 254
            PROFILE_SCOPE(Load_Intersections);
            for (unsigned int i = 0; i < pRAINData->m_iNumIntersections; ++i)
            {
                pegasus::tRAINIntersection *pPegasusIntersection = &pRAINData->m_pIntersections[i];
                if (pPegasusIntersection != NULL)
                {
                    char *pBlock = mpMemory->RequestBlock(RAINMemory::eRAINMemStore_Intersections);
                    if (pBlock == NULL)
                    {
#line 265
                        XCORE_PRINT("LivingWorld", "Could not allocate Intersection\n");
                        break;
                    }

                    RAIN::Intersection *pIntersection = new (pBlock) RAIN::Intersection(pPegasusIntersection);
                    pIntersection->Init();
                    ConnectItem(pIntersection);

#line 276
                    XCORE_ASSERT_MSG(mIntersections.find(pIntersection->GetID()) == mIntersections.end(), "Duplicate Intersection\n");
                    mIntersections[pIntersection->GetID()] = pIntersection;

#line 280
                    XCORE_PRINT("Traffic", "Adding Intersection: %I64x\n", pIntersection->GetID());
                    intersectVect.push_back(pIntersection);
                }
            }
        }

        // The pedestrian data needs every item of the chunk connected first.
        {
#line 291
            PROFILE_SCOPE(PopulatePedData_Roads);
            for (RAIN::Road **it = roadVect.begin(); it != roadVect.end(); ++it)
            {
                if (*it != NULL)
                {
                    (*it)->PopulatePedData();
                }
            }
        }

        {
#line 304
            PROFILE_SCOPE(PopulatePedData_Intersections);
            for (RAIN::Intersection **it = intersectVect.begin(); it != intersectVect.end(); ++it)
            {
                if (*it != NULL)
                {
                    (*it)->PopulatePedData();
                }
            }
        }

        mRAINChunks[assetID] = pRAINData;
        RecalculateBoundingBox();

        tRAINChunkMap::iterator rainChunksPendingIter = mRAINChunksPendingForKDTree.find(assetID);
        if (TheSimulation::Get().GetLivingWorldManager().GetCensusMan().GetInitialSpawn())
        {
#line 332
            PROFILE_SCOPE(KDTree_Insert);
            PopulateRAINZones(assetID);
            BalanceRAINZones();
            if (rainChunksPendingIter != mRAINChunksPendingForKDTree.end())
            {
                mRAINChunksPendingForKDTree.erase(rainChunksPendingIter);
            }
        }
        else
        {
#line 343
            PROFILE_SCOPE(KDTree_PendingInsert);
            if (rainChunksPendingIter == mRAINChunksPendingForKDTree.end())
            {
                mRAINChunksPendingForKDTree.insert(tRAINChunkMap::value_type(assetID, pRAINData));
            }
        }
    }
}

/**
  \brief Frees the roads, intersections and (now empty) super roads of an unloaded RAIN chunk, forgets the entities'
         RAIN data and rebuilds the KD-trees from the remaining chunks (at once in an initial spawn, else on Update).
  \param assetID  The RAIN chunk's asset.
*/
// 0x82B0E990
#line 352
void RAINMan::RemoveRAINData(assman::cAssetID assetID)
{
    PROFILE_FUNCTION();

    if (kEnableStreamingForcedProfiling)
    {
        AppModule *pModule = SK8App->GetActiveModule();
        if (pModule != NULL && pModule->GetType() == GameModule::MODULE_TYPE)
        {
            static_cast<GameModule *>(pModule)->ForceAnalyze();
        }
    }

    tRAINChunkMap::iterator RAINDataChunk = mRAINChunks.find(assetID);
    if (RAINDataChunk != mRAINChunks.end())
    {
        pegasus::tRAINData *pRAINData = RAINDataChunk->second;
        if (pRAINData != NULL)
        {
            {
#line 377
                PROFILE_SCOPE(Unload_Roads);
                for (unsigned int i = 0, numRoads = pRAINData->m_iNumRoads; i < numRoads; ++i)
                {
                    tRoadMap::iterator roadIter = mRoads.find(pRAINData->m_pRoads[i].m_NameID);
                    if (roadIter != mRoads.end())
                    {
                        RAIN::Road *pRoad = roadIter->second;
#line 389
                        XCORE_PRINT("Traffic", "Removing Road: %I64x\n", pRoad->GetID());
                        RAIN::SuperRoad *pSuperRoad = GetSuperRoad(pRoad->GetSuperRoadID());
#line 392
                        XCORE_ASSERT_MSG(pSuperRoad != NULL, "Super Road does not exist in the file!\n");
                        pSuperRoad->RemoveRoad(pRoad);
                        DisconnectItem(pRoad);
                        pRoad->Deinit();
                        pRoad->~Road();
                        mpMemory->FreeBlock(RAINMemory::eRAINMemStore_Roads, pRoad);
                        mRoads.erase(roadIter);
                    }
                }
            }

            {
#line 408
                PROFILE_SCOPE(Unload_Intersections);
                for (unsigned int i = 0, numIntersections = pRAINData->m_iNumIntersections; i < numIntersections; ++i)
                {
                    tIntersectionMap::iterator intersectionIter = mIntersections.find(pRAINData->m_pIntersections[i].m_NameID);
                    if (intersectionIter != mIntersections.end())
                    {
                        RAIN::Intersection *pIntersection = intersectionIter->second;
#line 420
                        XCORE_PRINT("Traffic", "Removing Intersection: %I64x\n", pIntersection->GetID());
                        DisconnectItem(pIntersection);
                        pIntersection->Deinit();
                        pIntersection->~Intersection();
                        mpMemory->FreeBlock(RAINMemory::eRAINMemStore_Intersections, pIntersection);
                        mIntersections.erase(intersectionIter);
                    }
                }
            }

            {
#line 435
                PROFILE_SCOPE(Unload_SuperRoads);
                for (unsigned int i = 0, numSuperRoads = pRAINData->m_iNumSuperRoads; i < numSuperRoads; ++i)
                {
                    pegasus::tRAINSuperRoad *pPegasusSuperRoad = &pRAINData->m_pSuperRoads[i];
                    if (pPegasusSuperRoad != NULL)
                    {
                        tSuperRoadMap::iterator superRoadIter = mSuperRoads.find(pPegasusSuperRoad->m_NameID);
                        if (superRoadIter != mSuperRoads.end())
                        {
                            // A super road shared with another chunk still has that chunk's roads.
                            RAIN::SuperRoad *pSuperRoad = superRoadIter->second;
                            if (pSuperRoad->GetNumRoads() == 0)
                            {
#line 452
                                XCORE_PRINT("Traffic", "Removing Super Road: %I64x\n", pSuperRoad->GetID());
                                pSuperRoad->Deinit();
                                pSuperRoad->~SuperRoad();
                                mpMemory->FreeBlock(RAINMemory::eRAINMemStore_SuperRoads, pSuperRoad);
                                mSuperRoads.erase(superRoadIter);
                            }
                        }
                    }
                }
            }
        }
        mRAINChunks.erase(RAINDataChunk);
    }

    RecalculateBoundingBox();

    {
#line 475
        PROFILE_SCOPE(Entities_Invalidate);
        tEntityList &entities = TheSimulation::Get().GetLivingWorldManager().mAllLivingWorldEntities;
        for (tEntityList::iterator it = entities.begin(); it != entities.end(); ++it)
        {
            (*it)->SetRAINData(NULL);
        }
    }

    // The KD-trees are rebuilt from the chunks that are left.
    ClearKDBuffers();
    mpMemory->Reset(RAINMemory::eRAINMemStore_ItemPoints);
    mRAINChunksPendingForKDTree.clear();

    if (TheSimulation::Get().GetLivingWorldManager().GetCensusMan().GetInitialSpawn())
    {
#line 499
        PROFILE_SCOPE(KDTree_Regenerate);
        for (tRAINChunkMap::iterator it = mRAINChunks.begin(), itEnd = mRAINChunks.end(); it != itEnd; ++it)
        {
#line 507
            PROFILE_SCOPE(KDTree_Insert);
            PopulateRAINZones(it->first);
        }
        BalanceRAINZones();
    }
    else
    {
#line 515
        PROFILE_SCOPE(KDTree_PendingInsert);
        mRAINChunksPendingForKDTree = mRAINChunks;
    }
}

/**
  \brief Recomputes the XZ bounding box of the loaded RAIN chunks: mRAINDataOffset is its corner, mRAINDataWidth its
         size.
*/
// 0x82AEE618
#line 522
void RAINMan::RecalculateBoundingBox()
{
    rw::math::vpu::Vector2 bounMin(0.0f, 0.0f);
    rw::math::vpu::Vector2 bounMax(0.0f, 0.0f);

    tRAINChunkMap::iterator it = mRAINChunks.begin();
    const tRAINChunkMap::iterator itEnd = mRAINChunks.end();
    if (it != itEnd)
    {
        const pegasus::tRAINData *pRAINData = it->second;
        if (pRAINData != NULL)
        {
            bounMin = rw::math::vpu::Vector2(pRAINData->m_BBox.m_Min.X(), pRAINData->m_BBox.m_Min.Z());
            bounMax = rw::math::vpu::Vector2(pRAINData->m_BBox.m_Max.X(), pRAINData->m_BBox.m_Max.Z());
        }

        for (++it; it != itEnd; ++it)
        {
            pRAINData = it->second;
            if (pRAINData != NULL)
            {
                if (bounMin.X() > pRAINData->m_BBox.m_Min.X())
                {
                    bounMin.SetX(pRAINData->m_BBox.m_Min.X());
                }
                if (bounMin.Y() > pRAINData->m_BBox.m_Min.Z())
                {
                    bounMin.SetY(pRAINData->m_BBox.m_Min.Z());
                }
                if (pRAINData->m_BBox.m_Max.X() > bounMax.X())
                {
                    bounMax.SetX(pRAINData->m_BBox.m_Max.X());
                }
                if (pRAINData->m_BBox.m_Max.Z() > bounMax.Y())
                {
                    bounMax.SetY(pRAINData->m_BBox.m_Max.Z());
                }
            }
        }
    }

    mRAINDataOffset = bounMin;
    mRAINDataWidth = bounMax - bounMin;
}

/**
  \brief Connects a road's pins to the items at its ends that are loaded, marking both sides valid.
  \param pRoad  The road.
*/
// 0x82B011B8
#line 575
void RAINMan::ConnectItem(RAIN::Road *pRoad)
{
    if (pRoad == NULL)
    {
        return;
    }

    RAIN::Pin &originPin = pRoad->GetOriginPin();
    switch (originPin.GetItemType())
    {
    case pegasus::RIT_INTERSECTION:
        if (RAIN::Intersection *pIntersection = GetIntersection(originPin.GetItemID()))
        {
            pIntersection->GetOutgoingPin(originPin.GetItemPinIndex()).SetValid(true);
            originPin.SetValid(true);
        }
        break;

    case pegasus::RIT_ROAD:
        if (RAIN::Road *pPrevRoad = GetRoad(originPin.GetItemID()))
        {
            pPrevRoad->GetDestPin().SetValid(true);
            originPin.SetValid(true);
        }
        break;
    }

    RAIN::Pin &destPin = pRoad->GetDestPin();
    switch (destPin.GetItemType())
    {
    case pegasus::RIT_INTERSECTION:
        if (RAIN::Intersection *pIntersection = GetIntersection(destPin.GetItemID()))
        {
            pIntersection->GetIncomingPin(destPin.GetItemPinIndex()).SetValid(true);
            destPin.SetValid(true);
        }
        break;

    case pegasus::RIT_ROAD:
        // Shipped bug, kept: the road at the destination end is looked up with the origin pin's item and its
        // destination pin (not its origin pin) is marked.
        if (RAIN::Road *pNextRoad = GetRoad(originPin.GetItemID()))
        {
            pNextRoad->GetDestPin().SetValid(true);
            destPin.SetValid(true);
        }
        break;
    }
}

/**
  \brief Disconnects a road's pins from the items at its ends, marking both sides invalid.
  \param pRoad  The road.
*/
// 0x82B012E8
#line 656
void RAINMan::DisconnectItem(RAIN::Road *pRoad)
{
    if (pRoad != NULL)
    {
        RAIN::Pin &originPin = pRoad->GetOriginPin();
        switch (originPin.GetItemType())
        {
        case pegasus::RIT_INTERSECTION:
            if (RAIN::Intersection *pIntersection = GetIntersection(originPin.GetItemID()))
            {
                pIntersection->GetOutgoingPin(originPin.GetItemPinIndex()).SetValid(false);
            }
            break;

        case pegasus::RIT_ROAD:
            if (RAIN::Road *pPrevRoad = GetRoad(originPin.GetItemID()))
            {
                pPrevRoad->GetDestPin().SetValid(false);
            }
            break;
        }
        originPin.SetValid(false);

        RAIN::Pin &destPin = pRoad->GetDestPin();
        switch (destPin.GetItemType())
        {
        case pegasus::RIT_INTERSECTION:
            if (RAIN::Intersection *pIntersection = GetIntersection(destPin.GetItemID()))
            {
                pIntersection->GetIncomingPin(destPin.GetItemPinIndex()).SetValid(false);
            }
            break;

        case pegasus::RIT_ROAD:
            // Shipped bug, kept: as in ConnectItem, the origin pin's road is looked up and its destination pin cleared.
            if (RAIN::Road *pNextRoad = GetRoad(originPin.GetItemID()))
            {
                pNextRoad->GetDestPin().SetValid(false);
            }
            break;
        }
        destPin.SetValid(false);
    }
}

/**
  \brief Connects an intersection's pins to the loaded roads they lead to and from, marking both sides valid.
  \param pIntersection  The intersection.
*/
// 0x82B01418
#line 728
void RAINMan::ConnectItem(RAIN::Intersection *pIntersection)
{
    if (pIntersection != NULL)
    {
        for (unsigned int i = 0; i < 4; ++i)
        {
            RAIN::Pin &outgoingPin = pIntersection->GetOutgoingPin(i);
            if (RAIN::Road *pRoad = GetRoad(outgoingPin.GetItemID()))
            {
                pRoad->GetOriginPin().SetValid(true);
                outgoingPin.SetValid(true);
            }

            RAIN::Pin &incomingPin = pIntersection->GetIncomingPin(i);
            if (RAIN::Road *pRoad = GetRoad(incomingPin.GetItemID()))
            {
                pRoad->GetDestPin().SetValid(true);
                incomingPin.SetValid(true);
            }
        }
    }
}

/**
  \brief Disconnects an intersection's pins from the roads they lead to and from, marking both sides invalid.
  \param pIntersection  The intersection.
*/
// 0x82B015C8
#line 755
void RAINMan::DisconnectItem(RAIN::Intersection *pIntersection)
{
    if (pIntersection != NULL)
    {
        for (unsigned int i = 0; i < 4; ++i)
        {
            RAIN::Pin &outgoingPin = pIntersection->GetOutgoingPin(i);
            if (RAIN::Road *pRoad = GetRoad(outgoingPin.GetItemID()))
            {
                pRoad->GetOriginPin().SetValid(false);
            }
            outgoingPin.SetValid(false);

            RAIN::Pin &incomingPin = pIntersection->GetIncomingPin(i);
            if (RAIN::Road *pRoad = GetRoad(incomingPin.GetItemID()))
            {
                pRoad->GetDestPin().SetValid(false);
            }
            incomingPin.SetValid(false);
        }
    }
}

/**
  \brief The loaded intersection with an id; generates its navigation targets on first use.
  \param intersectionID  The intersection's id.
  \return                The intersection, or NULL.
*/
// 0x82AF4478
#line 782
RAIN::Intersection *RAINMan::GetIntersection(unsigned __int64 intersectionID)
{
    tIntersectionMap::iterator intersectionIter = mIntersections.find(intersectionID);
    if (intersectionIter != mIntersections.end())
    {
        RAIN::Intersection *pIntersection = intersectionIter->second;
        if (pIntersection != NULL && !pIntersection->NavTargetsAreGenerated())
        {
            pIntersection->GenerateNavTargets();
        }
        return pIntersection;
    }
    return NULL;
}

/**
  \brief The loaded road with an id.
  \param roadID  The road's id.
  \return        The road, or NULL.
*/
// 0x82AF4538
#line 800
RAIN::Road *RAINMan::GetRoad(unsigned __int64 roadID)
{
    tRoadMap::iterator roadIter = mRoads.find(roadID);
    if (roadIter != mRoads.end())
    {
        return roadIter->second;
    }
    return NULL;
}

/**
  \brief The loaded super road with an id.
  \param superRoadID  The super road's id.
  \return             The super road, or NULL.
*/
// 0x82AF45D0
#line 811
RAIN::SuperRoad *RAINMan::GetSuperRoad(unsigned __int64 superRoadID)
{
    tSuperRoadMap::iterator superRoadIter = mSuperRoads.find(superRoadID);
    if (superRoadIter != mSuperRoads.end())
    {
        return superRoadIter->second;
    }
    return NULL;
}

/**
  \brief Allocates the node buffers of the intersection and road KD-trees.
*/
// 0x82B01778
#line 823
void RAINMan::AllocKDBuffers()
{
    PROFILE_FUNCTION();
    mIntersectionPoints.AllocBuffer(kMaxIntersectionKDNodes, kMemCategory_LivingWorld, "Intersection Points KDTree MemStore");
    mRoadPoints.AllocBuffer(kMaxRoadKDNodes, kMemCategory_LivingWorld, "Road Points KDTree MemStore");
}

/**
  \brief Frees the node buffers of the KD-trees.
*/
// 0x82B01810
#line 834
void RAINMan::DeAllocKDBuffers()
{
    PROFILE_FUNCTION();
    mIntersectionPoints.DeAllocBuffer();
    mRoadPoints.DeAllocBuffer();
}

/**
  \brief Empties the KD-trees (their buffers are kept).
*/
// 0x82B018A8
#line 843
void RAINMan::ClearKDBuffers()
{
    PROFILE_FUNCTION();
    mIntersectionPoints.Clear();
    mRoadPoints.Clear();
}

/**
  \brief Puts one pending RAIN chunk into the KD-trees, runs the traffic lights (and, with the console variables,
         every intersection and road), draws the statistics and gathers the points vehicles check.
  \param dT  Frame time.
*/
// 0x82B1E230
#line 852
void RAINMan::Update(float dT)
{
    PROFILE_FUNCTION();

    {
        // One chunk a frame: the KD-trees are rebalanced when the census needs them.
#line 857
        PROFILE_SCOPE(KDTree_Insert);
        tRAINChunkMap::iterator it = mRAINChunksPendingForKDTree.begin();
        if (it != mRAINChunksPendingForKDTree.end())
        {
            PopulateRAINZones(it->first);
            mRAINChunksPendingForKDTree.erase(it);
        }
    }

    for (unsigned int i = 0; i < 4; ++i)
    {
        mTrafficLights[i].Update(dT);
    }

    if (kUpdateAllIntersections)
    {
        for (tIntersectionMap::iterator it = mIntersections.begin(), itEnd = mIntersections.end(); it != itEnd; ++it)
        {
            it->second->Update(dT);
        }
    }

    unsigned int numSegments = 0;
    if (kUpdateAllRoads)
    {
        for (tRoadMap::iterator it = mRoads.begin(), itEnd = mRoads.end(); it != itEnd; ++it)
        {
            RAIN::Road *pRoad = it->second;
            pRoad->Update(dT);
            numSegments += pRoad->GetNumSegments();
        }
    }

    if (kDrawStatistics)
    {
        Debug::DebugOverlayScope scope(this, Debug::DebugOverlayScope::ET_Default);
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();

        // The largest counts seen so far.
        static unsigned int maxIntersections = 0;
        static unsigned int maxRoads = 0;
        static unsigned int maxSegments = 0;

        const unsigned int numIntersections = GetNumIntersections();
        const unsigned int numRoads = GetNumRoads();
        if (numIntersections > maxIntersections)
        {
            maxIntersections = numIntersections;
        }
        if (numRoads > maxRoads)
        {
            maxRoads = numRoads;
        }
        if (numSegments > maxSegments)
        {
            maxSegments = numSegments;
        }

        debugOverlay.DrawText2D(kStatisticsX, kStatisticsY, xcore::tRGBA(0.5f, 1.0f, 0.7f, 1.0f), true, "NumIntersections : %d/%d", numIntersections, maxIntersections);
        debugOverlay.DrawText2D(kStatisticsX, kStatisticsY + kStatisticsLineHeight, xcore::tRGBA(0.5f, 1.0f, 0.7f, 1.0f), true, "NumRoads : %d/%d", numRoads, maxRoads);
        debugOverlay.DrawText2D(kStatisticsX, kStatisticsY + 2 * kStatisticsLineHeight, xcore::tRGBA(0.5f, 1.0f, 0.7f, 1.0f), true, "NumTotalSegments : %d/%d", numSegments, maxSegments);
    }

    UpdateOnRoadPoints();
}

/**
  \brief Gathers the points on the road network that vehicles check ahead of them: the skaters' boards (and, while
         wiping out, their hips, head and feet, which force a stop) and the living world entities on the network.
         Not in network games.
*/
// 0x82B1B770
#line 941
void RAINMan::UpdateOnRoadPoints()
{
    if (!TheSimulation::Get().IsNetworkGame())
    {
#line 948
        PROFILE_FUNCTION();
        LivingWorld::Manager &livingMan = TheSimulation::Get().GetLivingWorldManager();

        mSkaterPointsOnRoadNetwork.clear();
        const SkaterManager &skaterMan = TheSimulation::Get().GetSkaterManager();
        const unsigned int numSkaters = skaterMan.GetCount();
        for (unsigned int i = 0; i < numSkaters; ++i)
        {
            const Physics::PhysOut *pPhysOut = skaterMan.GetActor(i)->GetPhysOut();
            const rw::math::vpu::Vector3 &deckPosition = GetPhysOutVar(pPhysOut, SkateboardReckoning, DeckPosition);
            const bool isWipingOut = GetPhysOutVar(pPhysOut, State, IsWipingOut);
            SK8_MOD_offboard(rw::math::vpu::Vector3 offBoardPoint; const int offBoardPoints = ::Mods::OffBoard::OffBoardRoadPoints(*skaterMan.GetActor(i), offBoardPoint); if ((offBoardPoints & 2) && PointOnRoadNetwork(offBoardPoint, true, 1.0f)) mSkaterPointsOnRoadNetwork.push_back(tVehicleVisionCheckingPoint(offBoardPoint, rw::math::vpu::VecFloat(0.0f), isWipingOut));)  // MOD(offboard) H53: the walking skater is seen
            if (SK8_MOD_offboard(!(offBoardPoints & 1) &&) PointOnRoadNetwork(deckPosition, true, 1.0f))  // MOD(offboard) H53: a held / hidden board is not
            {
                mSkaterPointsOnRoadNetwork.push_back(tVehicleVisionCheckingPoint(deckPosition, rw::math::vpu::VecFloat(0.0f), isWipingOut));
            }

            if (isWipingOut)
            {
                // A falling skater's body on the road stops the traffic.
                rw::math::vpu::Vector3 hipsPos = GetPhysOutVar(pPhysOut, Skeleton, SkeletonHipsPos);
                rw::math::vpu::Vector3 headPos = GetPhysOutVar(pPhysOut, Skeleton, SkeletonHeadPos);
                rw::math::vpu::Vector3 footLeftPos = GetPhysOutVar(pPhysOut, Skeleton, SkeletonFootLeftPos);
                rw::math::vpu::Vector3 footRightPos = GetPhysOutVar(pPhysOut, Skeleton, SkeletonFootRightPos);
                if (PointOnRoadNetwork(hipsPos, true, 1.0f))
                {
                    mSkaterPointsOnRoadNetwork.push_back(tVehicleVisionCheckingPoint(hipsPos, rw::math::vpu::VecFloat(0.0f), true));
                }
                if (PointOnRoadNetwork(headPos, true, 1.0f))
                {
                    mSkaterPointsOnRoadNetwork.push_back(tVehicleVisionCheckingPoint(headPos, rw::math::vpu::VecFloat(0.0f), true));
                }
                if (PointOnRoadNetwork(footLeftPos, true, 1.0f))
                {
                    mSkaterPointsOnRoadNetwork.push_back(tVehicleVisionCheckingPoint(footLeftPos, rw::math::vpu::VecFloat(0.0f), true));
                }
                if (PointOnRoadNetwork(footRightPos, true, 1.0f))
                {
                    mSkaterPointsOnRoadNetwork.push_back(tVehicleVisionCheckingPoint(footRightPos, rw::math::vpu::VecFloat(0.0f), true));
                }
            }
        }

        mEntityPointsOnRoadNetwork.clear();
        for (tEntityList::iterator it = livingMan.mAllLivingWorldEntities.begin(); it != livingMan.mAllLivingWorldEntities.end(); ++it)
        {
            ILivingEntity *pLivingEntity = *it;
            if (pLivingEntity->IsOnRoadNetwork())
            {
#line 1019
                XCORE_ASSERT(pLivingEntity->GetLivingWorldCollision() != 0);
                tVehicleVisionCheckingPoint tvvcp(pLivingEntity->GetCoreData()->m_transform.wAxis, pLivingEntity->GetLength() * 0.5f, pLivingEntity->GetLivingWorldCollision()->IsColliding());
                tvvcp.mPedestrianId = pLivingEntity->GetID();
                mEntityPointsOnRoadNetwork.push_back(tvvcp);
            }
        }
    }
}

/**
  \brief Rebalances the road and intersection KD-trees.
*/
// 0x82AF4668
#line 1031
void RAINMan::BalanceRAINZones()
{
    mRoadPoints.Balance();
    mIntersectionPoints.Balance();
}

/**
  \brief Puts the points of a RAIN chunk's roads and intersections into the KD-trees: the centroids of the two
         triangles of each road segment, and the four outer corners of each intersection (corners 0 and 1 for its
         first triangle fan half, 2 and 3 for the second). The trees are balanced by BalanceRAINZones.
  \param assetID  The RAIN chunk's asset.
*/
// 0x82B01930
#line 1041
void RAINMan::PopulateRAINZones(assman::cAssetID assetID)
{
    PROFILE_FUNCTION();

    pegasus::tRAINData *pRAINData = GameAssetManagerHolder::Get().GetRegistryObject<pegasus::tRAINData>(assetID);
    if (pRAINData != NULL)
    {
        {
#line 1052
            PROFILE_SCOPE(Populate_KDTree_Roads);
            for (unsigned int i = 0, numRoads = pRAINData->m_iNumRoads; i < numRoads; ++i)
            {
                RAIN::Road *pRoad = GetRoad(pRAINData->m_pRoads[i].m_NameID);
                if (pRoad != NULL)
                {
                    const int numSegments = pRoad->GetNumSegments();
                    for (int segmentIndex = 0; segmentIndex < numSegments; ++segmentIndex)
                    {
                        const RAIN::Segment *pSegment = pRoad->GetSegment(segmentIndex);
                        rw::math::vpu::Vector2 roadStrip[4];
                        for (int corner = 0; corner < 4; ++corner)
                        {
                            const rw::math::vpu::Vector3 &cornerPos = pSegment->GetCornerPos(corner);
                            roadStrip[corner] = rw::math::vpu::Vector2(cornerPos.X(), cornerPos.Z());
                        }

                        char *pItemData0Block = mpMemory->RequestBlock(RAINMemory::eRAINMemStore_ItemPoints);
                        if (pItemData0Block == NULL)
                        {
#line 1077
                            XCORE_PRINT("LivingWorld", "Could not allocate tRAINItemData for Road point\n");
                            break;
                        }
                        tRAINItemData *pItemData0 = new (pItemData0Block) tRAINItemData(pRoad, segmentIndex * 2);

                        char *pItemData1Block = mpMemory->RequestBlock(RAINMemory::eRAINMemStore_ItemPoints);
                        if (pItemData1Block == NULL)
                        {
#line 1087
                            XCORE_PRINT("LivingWorld", "Could not allocate tRAINItemData for Road point\n");
                            break;
                        }
                        tRAINItemData *pItemData1 = new (pItemData1Block) tRAINItemData(pRoad, segmentIndex * 2 + 1);

                        // The segment's strip is two triangles: corners 0-1-2 and 1-2-3.
                        const kdobject_t obj0((roadStrip[0] + roadStrip[1] + roadStrip[2]) * (1.0f / 3.0f), proxy_t(pItemData0));
                        const kdobject_t obj1((roadStrip[1] + roadStrip[2] + roadStrip[3]) * (1.0f / 3.0f), proxy_t(pItemData1));
                        mRoadPoints.Insert(obj0);
                        mRoadPoints.Insert(obj1);
                    }
                }
            }

            {
#line 1112
                PROFILE_SCOPE(Balance_KDTree_Roads);
            }
        }

        {
#line 1118
            PROFILE_SCOPE(Populate_KDTree_Intersections);
            for (unsigned int i = 0, numIntersections = pRAINData->m_iNumIntersections; i < numIntersections; ++i)
            {
                RAIN::Intersection *pIntersection = GetIntersection(pRAINData->m_pIntersections[i].m_NameID);
                if (pIntersection != NULL)
                {
                    const rw::math::vpu::Vector2 point0(pIntersection->GetOuterCornerPos(0).X(), pIntersection->GetOuterCornerPos(0).Z());
                    const rw::math::vpu::Vector2 point1(pIntersection->GetOuterCornerPos(1).X(), pIntersection->GetOuterCornerPos(1).Z());
                    const rw::math::vpu::Vector2 point2(pIntersection->GetOuterCornerPos(2).X(), pIntersection->GetOuterCornerPos(2).Z());
                    const rw::math::vpu::Vector2 point3(pIntersection->GetOuterCornerPos(3).X(), pIntersection->GetOuterCornerPos(3).Z());

                    char *pItemData0Block = mpMemory->RequestBlock(RAINMemory::eRAINMemStore_ItemPoints);
                    if (pItemData0Block == NULL)
                    {
#line 1145
                        XCORE_PRINT("LivingWorld", "Could not allocate tRAINItemData for Intersection points\n");
                        break;
                    }
                    tRAINItemData *pItemData0 = new (pItemData0Block) tRAINItemData(pIntersection, 0);

                    char *pItemData1Block = mpMemory->RequestBlock(RAINMemory::eRAINMemStore_ItemPoints);
                    if (pItemData1Block == NULL)
                    {
#line 1155
                        XCORE_PRINT("LivingWorld", "Could not allocate tRAINItemData for Intersection points\n");
                        break;
                    }
                    tRAINItemData *pItemData1 = new (pItemData1Block) tRAINItemData(pIntersection, 1);

                    const kdobject_t obj0(point0, proxy_t(pItemData0));
                    const kdobject_t obj1(point1, proxy_t(pItemData0));
                    const kdobject_t obj2(point2, proxy_t(pItemData1));
                    const kdobject_t obj3(point3, proxy_t(pItemData1));
                    mIntersectionPoints.Insert(obj0);
                    mIntersectionPoints.Insert(obj1);
                    mIntersectionPoints.Insert(obj2);
                    mIntersectionPoints.Insert(obj3);
                }
            }

            {
#line 1179
                PROFILE_SCOPE(Balance_KDTree_Intersections);
            }
        }
    }
}

/**
  \brief Debug check that no road lane, parking lane or intersection passage still lists a vehicle (asserts).
  \param VehicleID  The vehicle.
  \return           false.
*/
// 0x82B086F8
#line 1187
bool RAINMan::Debug_CheckThatVehicleDoesNotExists(const tEntityLivingWorldID &VehicleID)
{
    Sk8::Vehicle *pVehicle = GetVehicle(VehicleID);
    if (pVehicle != NULL)
    {
        for (tRoadMap::iterator it = mRoads.begin(); it != mRoads.end(); ++it)
        {
            RAIN::SuperRoad *pSuperRoad = GetSuperRoad(it->second->GetSuperRoadID());
            for (unsigned int lane = 0; lane < pSuperRoad->GetNumLanes(); ++lane)
            {
                for (eastl::list<unsigned int>::iterator vehicleIt = pSuperRoad->GetVehicleIndicesOnLanes()[lane].begin(); vehicleIt != pSuperRoad->GetVehicleIndicesOnLanes()[lane].end(); ++vehicleIt)
                {
#line 1206
                    XCORE_ASSERT_MSG(*vehicleIt != pVehicle->GetID(), "Vehicle was not removed from the roads properly!\n");
                }
            }

            for (eastl::list<unsigned int>::iterator vehicleIt = pSuperRoad->GetVehicleIndicesOnParkingLane().begin(); vehicleIt != pSuperRoad->GetVehicleIndicesOnParkingLane().end(); ++vehicleIt)
            {
#line 1212
                XCORE_ASSERT_MSG(*vehicleIt != pVehicle->GetID(), "Vehicle was not removed from a parking lane properly!\n");
            }
        }

        for (tIntersectionMap::iterator it = mIntersections.begin(); it != mIntersections.end(); ++it)
        {
            RAIN::Intersection *pIntersection = it->second;
            for (int passageIndex = 0; passageIndex < pIntersection->GetNumPassages(); ++passageIndex)
            {
                for (eastl::fixed_list<unsigned int,16,0,eastl::allocator>::iterator vehicleIt = pIntersection->GetPassage(passageIndex).GetVehicleList().begin(); vehicleIt != pIntersection->GetPassage(passageIndex).GetVehicleList().end(); ++vehicleIt)
                {
#line 1225
                    XCORE_ASSERT_MSG(*vehicleIt != pVehicle->GetID(), "Vehicle was not removed from an intersection properly!\n");
                }
            }
        }
    }
    return false;
}

/**
  \brief The living world vehicle with an index.
  \param index  The vehicle's id.
  \return       The vehicle, or NULL.
*/
// 0x82B02138
#line 1237
Sk8::Vehicle *RAINMan::GetVehicle(unsigned int index)
{
    return TheSimulation::Get().GetLivingWorldManager().GetVehicle(index);
}

/**
  \brief The living world pedestrian with an index.
  \param index  The pedestrian's id.
  \return       The pedestrian, or NULL.
*/
// 0x82B02228
#line 1247
Sk8::Pedestrian *RAINMan::GetPedestrian(unsigned int index)
{
    return TheSimulation::Get().GetLivingWorldManager().GetPedestrian(index);
}

/**
  \brief The RAIN item under a point: an intersection triangle, else a road triangle.
  \param point3D  The point (its XZ position counts).
  \return         The item's data, or NULL.
*/
// 0x82B17E18
#line 1254
const tRAINItemData *RAINMan::GetPointRAINData(const rw::math::vpu::Vector3 &point3D)
{
    rw::math::vpu::Vector2 vec2(point3D.X(), point3D.Z());
    const tRAINItemData *pRAINData = GetIntersectionData(vec2);
    if (pRAINData == NULL)
    {
        pRAINData = GetRoadData(vec2);
    }
    return pRAINData;
}

/**
  \brief The RAIN item under a point that is on the road network's navigation cells.
  \param point3D        The point.
  \param bCheckNavCells Check the navigation mesh cell under the point; otherwise fNavCellScore decides.
  \param fNavCellScore  The point's cell score when bCheckNavCells is false.
  \return               The item's data, or NULL.
*/
// 0x82B17E90
#line 1267
const tRAINItemData *RAINMan::GetPointRoadData(const rw::math::vpu::Vector3 &point3D, bool bCheckNavCells, float fNavCellScore)
{
    const bool onNavCells = bCheckNavCells ? PointOnRoadNetworkNavCells(point3D) : (fNavCellScore > 0.0f);
    if (onNavCells)
    {
        return GetPointRAINData(point3D);
    }
    return NULL;
}

/**
  \brief Whether a point is on a road or an intersection of the RAIN data.
  \param point3D  The point.
  \return         Whether it is.
*/
// 0x82B17F78
#line 1276
bool RAINMan::PointOnRAIN(const rw::math::vpu::Vector3 &point3D)
{
    bool onRAIN = false;
    const tRAINItemData *pRAINData = GetPointRAINData(point3D);
    if (pRAINData != NULL && pRAINData->mpRAINItem != NULL)
    {
        onRAIN = pRAINData->mpRAINItem->GetType() == eRAINItemType_Road || pRAINData->mpRAINItem->GetType() == eRAINItemType_Intersection;
    }
    return onRAIN;
}

/**
  \brief Whether a point is on the road network: on its navigation cells and on a RAIN item.
  \param point3D        The point.
  \param bCheckNavCells Check the navigation mesh cell under the point; otherwise fNavCellScore decides.
  \param fNavCellScore  The point's cell score when bCheckNavCells is false.
  \return               Whether it is.
*/
// 0x82B18078
#line 1292
bool RAINMan::PointOnRoadNetwork(const rw::math::vpu::Vector3 &point3D, bool bCheckNavCells, float fNavCellScore)
{
    const bool onNavCells = bCheckNavCells ? PointOnRoadNetworkNavCells(point3D) : (fNavCellScore > 0.0f);
    return onNavCells && PointOnRAIN(point3D);
}

/**
  \brief Whether the navigation mesh cell under a point is a road cell (valid, with a positive score).
  \param point3D  The point.
  \return         Whether it is.
*/
// 0x82AE2090
#line 1300
bool RAINMan::PointOnRoadNetworkNavCells(const rw::math::vpu::Vector3 &point3D)
{
    bool onNavCells = false;
    Pathogen::tMeshCell meshCell = TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore().GetMeshCell(point3D);
    if (meshCell.IsValid())
    {
        onNavCells = Pathogen::MeshStore::GetCellScore(meshCell, 0.0f) > 0.0f;
    }
    return onNavCells;
}

/**
  \brief Whether p and p_prime are on the same side of the line ab (the cross products with b - a point the same way).
  \param p        A point.
  \param p_prime  The other point.
  \param a        A point of the line.
  \param b        Another point of the line.
  \return         Whether they are.
*/
// 0x82AD6568
#line 1317
bool RAINMan::SameSide(const rw::math::vpu::Vector3 &p, const rw::math::vpu::Vector3 &p_prime, const rw::math::vpu::Vector3 &a, const rw::math::vpu::Vector3 &b)
{
    const rw::math::vpu::Vector3 toP = p - a;
    const rw::math::vpu::Vector3 toPPrime = p_prime - a;
    const rw::math::vpu::Vector3 line = b - a;
    const rw::math::vpu::Vector3 cp1 = rw::math::vpu::Cross(line, toP);
    const rw::math::vpu::Vector3 cp2 = rw::math::vpu::Cross(line, toPPrime);
    return rw::math::vpu::Dot(cp1, cp2) >= rw::math::vpu::GetVecFloat_Zero();
}

/**
  \brief Whether a point is inside a convex quad: on the inner side of all four edges.
  \param p          The point.
  \param pointList  The quad's four corners, in order.
  \return           Whether it is.
*/
// 0x82B02318
#line 1332
bool RAINMan::PointInQuad(const rw::math::vpu::Vector3 &p, const rw::math::vpu::Vector3 *pointList)
{
    PROFILE_FUNCTION();
    return SameSide(p, pointList[2], pointList[0], pointList[1])
        && SameSide(p, pointList[3], pointList[1], pointList[2])
        && SameSide(p, pointList[0], pointList[2], pointList[3])
        && SameSide(p, pointList[1], pointList[3], pointList[0]);
}

/**
  \brief Whether a point is inside at least three of the four edges of a quad (inside the cross its edges make).
  \param p          The point.
  \param pointList  The quad's four corners, in order.
  \return           Whether it is.
*/
// 0x82B025B8
#line 1342
bool RAINMan::PointInCross(const rw::math::vpu::Vector3 &p, const rw::math::vpu::Vector3 *pointList)
{
    PROFILE_FUNCTION();
    int insideCount = 0;
    if (SameSide(p, pointList[2], pointList[0], pointList[1]))
    {
        ++insideCount;
    }
    if (SameSide(p, pointList[3], pointList[1], pointList[2]))
    {
        ++insideCount;
    }
    if (SameSide(p, pointList[0], pointList[2], pointList[3]))
    {
        ++insideCount;
    }
    if (SameSide(p, pointList[1], pointList[3], pointList[0]))
    {
        ++insideCount;
    }
    return insideCount >= 3;
}

/**
  \brief Whether a circle touches a line segment, in the XZ plane.
  \param center      The circle's center.
  \param radius      The circle's radius.
  \param linePoint1  The segment's start.
  \param linePoint2  The segment's end.
  \return            Whether the segment's closest point to the center is within the radius.
*/
// 0x82B02880
#line 1359
bool RAINMan::CircleLineIntersection(const rw::math::vpu::Vector3 &center, float radius, const rw::math::vpu::Vector3 &linePoint1, const rw::math::vpu::Vector3 &linePoint2)
{
    PROFILE_FUNCTION();
    const rw::math::vpu::VecFloat kzero = rw::math::vpu::GetVecFloat_Zero();
    const rw::math::vpu::VecFloat kone = rw::math::vpu::GetVecFloat_One();

    const rw::math::vpu::Vector3 start(linePoint1.GetX(), 0.0f, linePoint1.GetZ());
    const rw::math::vpu::Vector3 end(linePoint2.GetX(), 0.0f, linePoint2.GetZ());
    const rw::math::vpu::Vector3 line = end - start;
    const rw::math::vpu::Vector3 point(center.GetX(), 0.0f, center.GetZ());
    const rw::math::vpu::VecFloat sqlineLength = rw::math::vpu::Dot(line, line);
    const rw::math::vpu::Vector3 toPoint = point - start;
#line 1374
    XCORE_ASSERT(sqlineLength > kzero);

    // The closest point of the segment, as a fraction of its length.
    const rw::math::vpu::VecFloat u = rw::math::vpu::Dot(toPoint, line) / sqlineLength;
    if (u < kzero || u > kone)
    {
        return false;
    }

    const rw::math::vpu::Vector3 toClosest = point - (start + line * u);
    const float distanceSq = rw::math::vpu::Dot(toClosest, toClosest) - radius * radius;
    return !(distanceSq > kzero);
}

/**
  \brief The intersection nearest a point (by its KD-tree points).
  \param point  The XZ point.
  \return       The intersection, or NULL.
*/
// 0x82B02B60
#line 1389
RAIN::Intersection *RAINMan::GetNearestIntersection(const rw::math::vpu::Vector2 &point)
{
    PROFILE_FUNCTION();
    kdobjectdistance_t intersectionData = mIntersectionPoints.FindNearestNeighbour(point);
    RAIN::Intersection *pIntersection = NULL;
    if (intersectionData.mObject.mData != NULL)
    {
        pIntersection = static_cast<RAIN::Intersection *>(intersectionData.mObject.mData->mpRAINItem);
    }
    return pIntersection;
}

/**
  \brief The road nearest a point (by its KD-tree points).
  \param point  The XZ point.
  \return       The road, or NULL.
*/
// 0x82B02C10
#line 1406
RAIN::Road *RAINMan::GetNearestRoad(const rw::math::vpu::Vector2 &point)
{
    PROFILE_FUNCTION();
    kdobjectdistance_t roadData = mRoadPoints.FindNearestNeighbour(point);
    RAIN::Road *pRoad = NULL;
    if (roadData.mObject.mData != NULL)
    {
        pRoad = static_cast<RAIN::Road *>(roadData.mObject.mData->mpRAINItem);
    }
    return pRoad;
}

/**
  \brief The intersection triangle under a point: the intersection points within 40 of it, each standing for the
         triangle fan half (outer corners 0, 1 + part, 2 + part) its item names.
  \param point  The XZ point.
  \return       The triangle's item data, or NULL.
*/
// 0x82B14E88
#line 1424
tRAINItemData *RAINMan::GetIntersectionData(const rw::math::vpu::Vector2 &point)
{
    PROFILE_FUNCTION();
    unsigned int numEntities = 0;
    float distanceArray[kMaxNearItems];
    mIntersectionPoints.FindNear(point, 40.0f, sproxyList, distanceArray, numEntities, kMaxNearItems);

    bool results[kMaxNearItems];
    const rw::math::vpu::Vector3 p3d(point.GetX(), 0.0f, point.GetY());
    rw::math::vpu::Vector3 pointList[kMaxNearItems * 3];
    for (unsigned int i = 0; i < numEntities; ++i)
    {
        const tRAINItemData *pItemData = sproxyList[i].mData;
        const RAIN::Intersection *pIntersection = static_cast<const RAIN::Intersection *>(pItemData->mpRAINItem);
        pointList[i * 3 + 0] = pIntersection->GetOuterCornerPos(0);
        pointList[i * 3 + 1] = pIntersection->GetOuterCornerPos(pItemData->mPartIndex + 1);
        pointList[i * 3 + 2] = pIntersection->GetOuterCornerPos(pItemData->mPartIndex + 2);
    }

    geotest::PointInTris_XZ(p3d, pointList, results, numEntities);
    for (unsigned int i = 0; i < numEntities; ++i)
    {
        if (results[i])
        {
            return sproxyList[i].mData;
        }
    }
    return NULL;
}

/**
  \brief The road triangle under a point: the road points within 10 of it, each standing for the triangle (corners
         part, part + 1, part + 2) of the segment its item names.
  \param point  The XZ point.
  \return       The triangle's item data, or NULL.
*/
// 0x82B15078
#line 1466
tRAINItemData *RAINMan::GetRoadData(const rw::math::vpu::Vector2 &point)
{
    PROFILE_FUNCTION();
    unsigned int numEntities = 0;
    float distanceArray[kMaxNearItems];
    mRoadPoints.FindNear(point, 10.0f, sproxyList, distanceArray, numEntities, kMaxNearItems);

    bool results[kMaxNearItems];
    const rw::math::vpu::Vector3 p3d(point.GetX(), 0.0f, point.GetY());
    rw::math::vpu::Vector3 pointList[kMaxNearItems * 3];
    for (unsigned int i = 0; i < numEntities; ++i)
    {
        const tRAINItemData *pItemData = sproxyList[i].mData;
        RAIN::Road *pRoad = static_cast<RAIN::Road *>(pItemData->mpRAINItem);
        const RAIN::Segment *pSegment = pRoad->GetSegment(pItemData->mPartIndex / 2);
        const int triangle = pItemData->mPartIndex % 2;
        pointList[i * 3 + 0] = pSegment->GetCornerPos(triangle);
        pointList[i * 3 + 1] = pSegment->GetCornerPos(triangle + 1);
        pointList[i * 3 + 2] = pSegment->GetCornerPos(triangle + 2);
    }

    geotest::PointInTris_XZ(p3d, pointList, results, numEntities);
    for (unsigned int i = 0; i < numEntities; ++i)
    {
        if (results[i])
        {
            return sproxyList[i].mData;
        }
    }
    return NULL;
}

/**
  \brief The data of the intersection point nearest a point.
  \param point  The XZ point.
  \return       A copy of the point's item data (the tree must not be empty).
*/
// 0x82AEE8B8
#line 1513
tRAINItemData RAINMan::GetNearestIntersectionData(const rw::math::vpu::Vector2 &point)
{
    kdobjectdistance_t intersectionData = mIntersectionPoints.FindNearestNeighbour(point);
    return *intersectionData.mObject.mData;
}

/**
  \brief The data of the road point nearest a point.
  \param point  The XZ point.
  \return       A copy of the point's item data (the tree must not be empty).
*/
// 0x82AEE918
#line 1520
tRAINItemData RAINMan::GetNearestRoadData(const rw::math::vpu::Vector2 &point)
{
    kdobjectdistance_t roadData = mRoadPoints.FindNearestNeighbour(point);
    return *roadData.mObject.mData;
}

} // namespace LivingWorld
} // namespace Sk8
