// (c) Electronic Arts. All Rights Reserved.
/// \file
/// CensusMan: spawns and culls the living world's pedestrians, ped groups, vehicles and props around the camera.
#include "censusman.h"

#include "livingworldmanager.h"
#include "livingworldrecipemanager.h"
#include "be/be.h"
#include "be/be_fe.h"
#include "be/be_game.h"
#include "entity/actor.h"
#include "generated/attribsys/classes/livingworld_categorygroups.h"
#include "generated/attribsys/classes/livingworld_entitycategories.h"
#include "generated/attribsys/classes/livingworld_models.h"
#include "generated/eventsys/messages/cmsgrequestcull.h"
#include "generated/eventsys/messages/cmsgworldpainter_keychange.h"
#include "interfaces/ibehavioursource.h"
#include "juice/juicehookmanager.h"
#include "livingworld/entity/pedestrian/bigblack.h"
#include "livingworld/entity/pedestrian/securityguard.h"
#include "livingworld/entity/pedgroup/pedgroup.h"
#include "livingworld/entity/prop/arealock.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/rain/irainitem.h"
#include "livingworld/rain/road.h"
#include "livingworld/rain/superroad.h"
#include "livingworld/util/geotests.h"
#include "livingworld_ai/pathogen/meshstore.h"
#include "livingworld_ai/prop/actortracker.h"
#include "livingworld_ai/prop/gatheringarea.h"
#include "livingworld_ai/waypoint/waypoint.h"
#include "livingworld_ai/waypoint/waypointgroup.h"
#include "scaffold/core/math/math.h"
#include "scaffold/core/memory/eastl_allocator.h"
#include "sim/sim.h"
#include "util/kdtree.h"
#include "util/WorldPainter/layerman.h"

// The collection keys the census attribute instances start on (the binary has them as constants).
#define LIVINGWORLD_COLLECTION_KEY 0xF97B9086CAA50C53ull    // Attrib::StringToKey("livingworld")
#define DEFAULT_COLLECTION_KEY     0xD7EDBD362D7D2152ull    // Attrib::StringToKey("default")

namespace Sk8 {
namespace LivingWorld {

typedef SingletonHolder<LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<LivingWorldRecipeManager> > RecipeManagerSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;
typedef KDObject<Sk8::util::tListProxy<Sk8::ILivingEntity>, rw::math::vpu::Vector2, 2> tEntityKDObject;
typedef eastl::fixed_list<Sk8::Pedestrian *, 60, 0, eastl::allocator> tPedestrianList;
typedef eastl::fixed_hash_map<unsigned int, Sk8::Pedestrian *, 60, 61, 0, eastl::hash<unsigned int>, eastl::equal_to<unsigned int>, 0, eastl::allocator> tPedestrianMap;
typedef eastl::fixed_list<Sk8::ILivingEntity *, 340, 0, eastl::allocator> tEntityList;
typedef eastl::fixed_hash_map<unsigned int, Sk8::ILivingEntity *, 340, 341, 0, eastl::hash<unsigned int>, eastl::equal_to<unsigned int>, 0, eastl::allocator> tEntityMap;

enum
{
    kForceSpawnReserveFrames = 4,           ///< Frames a ReserveForceSpawnSlots reserve is kept.
    kMaxPropEntities = 255,                 ///< SpawnByType creates no prop beyond this many.
    kMaxNearPedestrians = 2,                ///< Pedestrians SpawnByType looks for around a pedestrian spawn.
    kMaxPropsForPropDrivenSpawn = 256,      ///< Props EvaluativePropDrivenSpawnByType looks at.
    kMaxVehiclesToClear = 4,                ///< Vehicles ClearPoint looks at.
    kInitialSpawnsPerEvaluation = 600,      ///< Spawns per evaluation in an initial spawn (else 1).
    kSpawnAttempts = 2,                     ///< Random positions EvaluativeSpawnByType tries (initial spawn: kInitialSpawnAttempts).
    kInitialSpawnAttempts = 6000,
    kCensusMinEntitiesForPropSpawn = 30     ///< See EvaluativePropDrivenSpawnByType.
};

/**
  \brief Sets up the census: the attributes, the frame saver targets of the initial spawn, and the skater observer.
*/
// 0x82B13040
CensusMan::CensusMan()
    : mDebugAttribs(LIVINGWORLD_COLLECTION_KEY, 0)
    , mCensusAttribs(DEFAULT_COLLECTION_KEY, 0)
    , mPedestriansEntityAttribs(Attrib::StringToKey("pedestrians"), 0)
    , mPedGroupsEntityAttribs(Attrib::StringToKey("pedgroups"), 0)
    , mVehiclesEntityAttribs(Attrib::StringToKey("vehicles"), 0)
    , mPropEntityAttribs(Attrib::StringToKey("props"), 0)
    , mNumPedestrians(0)
    , mNumPedGroups(0)
    , mNumVehicles(0)
    , mNumProps(0)
    , mFRAMESAVER_MaxVehicles(kInitialSpawnVehicleCount)
    , mFRAMESAVER_MaxPedestrians(kInitialSpawnPedestrianCount)
    , mPedestrianForceSpawnReserve(0)
    , mNumFramesToMaintainReserve(0)
    , mInitialSpawn(false)
    , mFirstActorCreated(false)
    , mAllowLivingWorld(true)
    , mbEnableSpawner(true)
    , mbHasSampledFEToggleSettings(false)
{
    TheSimulation::Get().GetSkaterManager().AddObserver(this);
    mFEPedestrianSliderSetting = 1.0f;
    mFEVehicleSliderSetting = 1.0f;
}

/**
  \brief Stops observing the skaters.
*/
// 0x82AF9A38
CensusMan::~CensusMan()
{
    TheSimulation::Get().GetSkaterManager().RmvObserver(this);
}

/**
  \brief Runs down the force spawn reserve and samples the front end's pedestrian and traffic sliders.
  \param cameraPosition  The camera position (unused).
*/
// 0x82ACAFC0
void CensusMan::Update(const rw::math::vpu::Vector3 &cameraPosition)
{
    if (mNumFramesToMaintainReserve <= 0)
        mPedestrianForceSpawnReserve = 0;
    else
        --mNumFramesToMaintainReserve;

    const BE::CommonBackEnd::GameInfo &gameInfo = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo();
    if (gameInfo.gameMode == BE::CommonBackEnd::GM_ProfileFreeSkate)
    {
        // Free skate with a profile: the front end's sliders, limited to [0, 1].
        mFEPedestrianSliderSetting = rw::math::vpu::Clamp(gameInfo.pedestrianSetting, 0.0f, 1.0f);
        mbHasSampledFEToggleSettings = true;
        mFEVehicleSliderSetting = rw::math::vpu::Clamp(gameInfo.trafficSetting, 0.0f, 1.0f);
    }
    else
    {
        mFEPedestrianSliderSetting = 0.5f;
        mFEVehicleSliderSetting = 0.5f;
        mbHasSampledFEToggleSettings = true;
    }
}

/**
  \brief Keeps pedestrian slots free for forced spawns for the next few frames.
  \param numSlotsToReserve  The slots to keep free (the larger of this and the current reserve is kept).
*/
// 0x82ACB088
void CensusMan::ReserveForceSpawnSlots(unsigned int numSlotsToReserve)
{
    mPedestrianForceSpawnReserve = ((int)numSlotsToReserve > mPedestrianForceSpawnReserve) ? (int)numSlotsToReserve : mPedestrianForceSpawnReserve;
    mNumFramesToMaintainReserve = kForceSpawnReserveFrames;
}

/**
  \brief Raises the frame saver's vehicle and pedestrian targets by one (the frame time allows more entities).
*/
// 0x82ACB0B0
void CensusMan::IncrementFrameSaverTargets()
{
    if (kEnableAdaptiveLivingWorldCensus)
    {
        const int minVehicleTarget = mMinVehicleSpawnTarget;

        // Vehicles grow first, up to their minimum target; beyond it only while the vehicle ratio per pedestrian
        // is above a tenth of the configured ratio.
        if (mFRAMESAVER_MaxVehicles <= minVehicleTarget
            || kFRAMESAVER_VehiclePedRatio / (float)mFRAMESAVER_MaxPedestrians > kFRAMESAVER_VehiclePedRatio * 0.1f)
        {
            ++mFRAMESAVER_MaxVehicles;
            const int maxVehicles = kMAXVEHICLES;
            mFRAMESAVER_MaxVehicles = (mFRAMESAVER_MaxVehicles < maxVehicles) ? mFRAMESAVER_MaxVehicles : maxVehicles;
        }

        // Pedestrians grow once the vehicles are past their minimum.
        if (mFRAMESAVER_MaxVehicles > minVehicleTarget)
        {
            ++mFRAMESAVER_MaxPedestrians;
            const int maxPedestrians = kMAXPEDESTRIANS;
            mFRAMESAVER_MaxPedestrians = (mFRAMESAVER_MaxPedestrians < maxPedestrians) ? mFRAMESAVER_MaxPedestrians : maxPedestrians;
        }
    }
    else
    {
        mFRAMESAVER_MaxPedestrians = kMAXPEDESTRIANS;
        mFRAMESAVER_MaxVehicles = kMAXVEHICLES;
    }
}

/**
  \brief Lowers the frame saver's vehicle and pedestrian targets by one, not below zero (the frame time is too long).
*/
// 0x82ACB1E8
void CensusMan::DecrementFrameSaverTargets()
{
    if (kEnableAdaptiveLivingWorldCensus)
    {
        --mFRAMESAVER_MaxVehicles;
        mFRAMESAVER_MaxVehicles = (mFRAMESAVER_MaxVehicles > 0) ? mFRAMESAVER_MaxVehicles : 0;
        --mFRAMESAVER_MaxPedestrians;
        mFRAMESAVER_MaxPedestrians = (mFRAMESAVER_MaxPedestrians > 0) ? mFRAMESAVER_MaxPedestrians : 0;
    }
    else
    {
        mFRAMESAVER_MaxPedestrians = kMAXPEDESTRIANS;
        mFRAMESAVER_MaxVehicles = kMAXVEHICLES;
    }
}

/**
  \brief Evaluates the census around the local skater (or a point high above the origin when there is none).
*/
// 0x82B1ED58
void CensusMan::EvaluateCensus()
{
#line 228
    PROFILE_FUNCTION();
    if (mAllowLivingWorld)
    {
        rw::math::vpu::Vector3 position(0.0f, 10000.0f, 0.0f);
        const Sk8::Actor *pLocalSkater = TheSimulation::Get().GetSkaterManager().GetLocal();
        if (pLocalSkater != NULL)
            position = pLocalSkater->GetPosition();

#line 242
        XCORE_ASSERT(!Math::IsAnyNaN(position));
        if (!Math::IsZero(position))
            EvaluateCensus(position);
    }
}

/**
  \brief Culls the entities that are out of range, then spawns pedestrians, ped groups and vehicles up to the census.
  \param position  The point the census is evaluated around.
*/
// 0x82B1DA78
void CensusMan::EvaluateCensus(const rw::math::vpu::Vector3 &position)
{
    Manager &livingMan = TheSimulation::Get().GetLivingWorldManager();
#line 259
    XCORE_ASSERT(!Math::IsAnyNaN(position));

    if (!mbHasSampledFEToggleSettings)
        Update(position);

    const bool bInitialSpawn = mInitialSpawn;
    rw::math::vpu::VecFloat innerRadius(0.0f);
    rw::math::vpu::VecFloat outerRadius(0.0f);

    if (kEnableCull)
    {
        {
#line 280
            PROFILE_SCOPE(Pedestrians);
            EvaluativeCull(livingMan.mAllPedestrianEntities, livingMan.mPedestrianMap, mNumPedestrians, mPedestriansEntityAttribs.Cull_Radius(), true);
            mNumPedestrians = (mNumPedestrians > 0) ? mNumPedestrians : 0;
        }
        {
#line 285
            PROFILE_SCOPE(Props);
            EvaluativeCull(livingMan.mAllPropEntities, livingMan.mPropMap, mNumProps, mPropEntityAttribs.Cull_Radius(), true);
            mNumProps = (mNumProps > 0) ? mNumProps : 0;
        }
        {
#line 290
            PROFILE_SCOPE(Vehicles);
            EvaluativeCull(livingMan.mAllVehicles, livingMan.mVehicleMap, mNumVehicles, mVehiclesEntityAttribs.Cull_Radius(), true);
            mNumVehicles = (mNumVehicles > 0) ? mNumVehicles : 0;
        }
    }

    // Spawning runs in game, or for the initial spawn.
    const bool bInGame = static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE))->GetFEState() == BE::FEBackEnd::eFE_STATE_IN_GAME;
    if (kEnableSpawn && mbEnableSpawner && (bInGame || bInitialSpawn))
    {
        if (kEnableSpawn_Pedestrians)
        {
            BE::GameBackEnd *pGameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
            const bool bEnableLivingWorld = mDebugAttribs.EnableLivingWorld();
            const bool bPartyPlay = pGameBackEnd->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay;
            const bool bGhostSystemEnabled = pGameBackEnd->GetGhostSystemEnabled();
            const bool bNetworkGame = TheSimulation::Get().IsNetworkGame();

            // No pedestrians with ghosts, in network games or in party play.
            if (bEnableLivingWorld && !bGhostSystemEnabled && !bNetworkGame && !bPartyPlay)
            {
                innerRadius.SetFloat(mPedestriansEntityAttribs.No_Spawn_Radius());
                outerRadius.SetFloat(mPedestriansEntityAttribs.Spawn_Radius());
                EvaluativePropDrivenSpawnByType(eBaseEntityType_PEDESTRIANTYPE, mNumPedestrians, innerRadius, outerRadius, &position, 1, bInitialSpawn);
                EvaluativeSpawnByType(eBaseEntityType_PEDESTRIANTYPE, mNumPedestrians, innerRadius, outerRadius, &position, 1, bInitialSpawn);
                JuiceHookManagerSingleton::Get().NpcLogging(mNumPedestrians);
            }
        }

        // Ped groups spawn under the props switch.
        if (kEnableSpawn_Props)
        {
            innerRadius.SetFloat(mPedGroupsEntityAttribs.No_Spawn_Radius());
            outerRadius.SetFloat(mPedGroupsEntityAttribs.Spawn_Radius());
            EvaluativeSpawnByType(eBaseEntityType_PEDGROUPTYPE, mNumPedGroups, innerRadius, outerRadius, &position, 1, bInitialSpawn);
        }

        if (kEnableSpawn_Vehicles)
        {
            innerRadius.SetFloat(mVehiclesEntityAttribs.No_Spawn_Radius());
            outerRadius.SetFloat(mVehiclesEntityAttribs.Spawn_Radius());
            EvaluativeSpawnByType(eBaseEntityType_VEHICLETYPE, mNumVehicles, innerRadius, outerRadius, &position, 1, bInitialSpawn);
            JuiceHookManagerSingleton::Get().VehicleLogging(mNumVehicles);
        }
    }
}

/**
  \brief Takes the minimum vehicle target of a new vehicle census painted at the camera.
  \param msg  The world painter key change.
*/
// 0x82AD78D0
void CensusMan::WorldPainterKeyChangeMessageHandler(const cMsgWorldPainter_KeyChange &msg)
{
    if (msg.GetLayerID() == WorldPainter::eVehicle_Census && msg.GetKey() != 0)
    {
        Attrib::Gen::livingworld_census census(msg.GetKey(), 0);
        mMinVehicleSpawnTarget = census.MinVehicleTarget();
    }
}

/**
  \brief Resets the census, registers the entity factories and listens to the world painter's key changes.
*/
// 0x82B0F9E0
void CensusMan::Init()
{
    Reset();
    InitCallBackMap();
    WorldPainterMessageHandler = TheSimulation::Get().GetWorldPainter().GetBroadcaster().AddHandler(this, &CensusMan::WorldPainterKeyChangeMessageHandler, 0);
    mMinVehicleSpawnTarget = kFRAMESAVER_MinVehicleTarget;
}

/**
  \brief Registers the factories of the living entities that are not plain pedestrians, vehicles, props or ped groups,
         by entity key (the spawn points only when their console variables allow them).
*/
// 0x82B0ACD0
void CensusMan::InitCallBackMap()
{
    mCallBackMap[Attrib::StringToKey("actortracker_spectator")] = Sk8::ActorTracker::Create;
    mCallBackMap[Attrib::StringToKey("security01")] = Sk8::SecurityGuard::Create;
    mCallBackMap[Attrib::StringToKey("big_black")] = Sk8::BigBlack::Create;

    if (kEnableSpectatorPointSpawn)
        mCallBackMap[Attrib::StringToKey("waypoint_spectator")] = Sk8::WaypointGroup::Create;

    if (kEnablePatrolPointSpawn)
        mCallBackMap[Attrib::StringToKey("waypoint_patrol")] = Sk8::WaypointGroup::Create;

    if (kEnableSitPointSpawn)
        mCallBackMap[Attrib::StringToKey("waypoint_sit")] = Sk8::WaypointGroup::Create;

    if (kEnableLookAtPointSpawn)
        mCallBackMap[Attrib::StringToKey("waypoint_lookat")] = Sk8::WaypointGroup::Create;

    if (kEnableGatherPointSpawn)
        mCallBackMap[Attrib::StringToKey("gathering_01")] = GatheringArea::Create;

    if (kEnableAreaLockSpawn)
        mCallBackMap[Attrib::StringToKey("prop_area_lock01")] = Sk8::AreaLock::Create;
}

/**
  \brief Whether an entity key has a registered factory (operator[] adds an empty entry for an unknown key).
  \param key  The livingworld_entities collection key.
*/
// 0x82B0AF70
bool CensusMan::IsSimWaypoint(unsigned __int64 key)
{
    return mCallBackMap[key] != NULL;
}

/**
  \brief Takes whether the simulation allows living world spawns; the next spawn is no initial spawn.
*/
// 0x82AE4668
void CensusMan::Reset()
{
    mAllowLivingWorld = TheSimulation::Get().IsLWSpawnEnabled();
    mInitialSpawn = false;
}

/**
  \brief Drops the entity factories and the world painter handler.
*/
// 0x82AEEF60
void CensusMan::DeInit()
{
    mCallBackMap.clear();
    WorldPainterMessageHandler.Release();
    mbHasSampledFEToggleSettings = false;
}

/**
  \brief Adds a vehicle to the living world manager.
*/
// 0x82B0AFC0
void CensusMan::AddToManager(Sk8::Vehicle &vehicle)
{
    TheSimulation::Get().GetLivingWorldManager().AddToManager(vehicle);
}

/**
  \brief Adds a pedestrian to the living world manager.
*/
// 0x82B0B060
void CensusMan::AddToManager(Sk8::Pedestrian &ped)
{
    TheSimulation::Get().GetLivingWorldManager().AddToManager(ped);
}

/**
  \brief Adds a prop to the living world manager.
*/
// 0x82B0B100
void CensusMan::AddToManager(Sk8::Prop &prop)
{
    TheSimulation::Get().GetLivingWorldManager().AddToManager(prop);
}

/**
  \brief Adds a ped group to the living world manager.
*/
// 0x82B0B1A0
void CensusMan::AddToManager(Sk8::PedGroup &group)
{
    TheSimulation::Get().GetLivingWorldManager().AddToManager(group);
}

/**
  \brief De-initializes and destroys an entity and gives its block back to the store it came from.
  \param pEntity  The entity (CreateLivingEntity's).
*/
// 0x82AE46F8
void CensusMan::FreeEntityMemory(Sk8::ILivingEntity *pEntity)
{
    Manager &livingMan = TheSimulation::Get().GetLivingWorldManager();
    Sk8::IVehicle *pVehicle;
    const bool bIsVehicle = pEntity->QueryInterface(&pVehicle);
    Sk8::IProp *pProp;
    const bool bIsProp = pEntity->QueryInterface(&pProp);

    pEntity->OnDeInitalize();
    pEntity->~ILivingEntity();

    if (bIsVehicle)
        livingMan.GetLWMemory().FreeBlock(Memory::eMemStore_Vehicle, pEntity);
    else if (bIsProp)
        livingMan.GetLWMemory().FreeBlock(Memory::eMemStore_Prop, pEntity);
    else
        livingMan.GetLWMemory().FreeBlock(Memory::eMemStore_Main, pEntity);
}

/**
  \brief Creates a living entity in a block of the store for its type: through the factory registered for its entity
         key, else as a plain pedestrian, vehicle, prop or ped group.
  \param type              The entity type.
  \param entityKey         The livingworld_entities collection key.
  \param modelKey          The livingworld_models collection key.
  \param pedAnimInfo  The animation setup for pedestrians.
  \return                  The entity, or NULL when the store is full or the type unknown.
*/
// 0x82B0B240
Sk8::ILivingEntity *CensusMan::CreateLivingEntity(eBaseEntityType type, unsigned __int64 entityKey, unsigned __int64 modelKey, const Sk8::tPedestrianAnimConstructInfo &pedAnimInfo)
{
#line 518
    PROFILE_FUNCTION();

    char *pBlock;
    if (type == eBaseEntityType_VEHICLETYPE)
        pBlock = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(Memory::eMemStore_Vehicle);
    else if (type == eBaseEntityType_PROPTYPE)
        pBlock = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(Memory::eMemStore_Prop);
    else
        pBlock = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(Memory::eMemStore_Main);

#line 535
    XCORE_ASSERT(pBlock);
    if (pBlock == NULL)
        return NULL;

    const tEntityCreateCallBack createCallBack = TheSimulation::Get().GetLivingWorldManager().GetCensusMan().mCallBackMap[entityKey];
    if (createCallBack != NULL)
    {
#line 549
        PROFILE_SCOPE(FACTORY_CREATE);
        return createCallBack(pBlock, entityKey, modelKey, &pedAnimInfo);
    }

    switch (type)
    {
        case eBaseEntityType_PEDGROUPTYPE:
            return new (pBlock) Sk8::PedGroup(entityKey, modelKey, pedAnimInfo);

        case eBaseEntityType_PEDESTRIANTYPE:
            return new (pBlock) Sk8::Pedestrian(entityKey, modelKey, pedAnimInfo);

        case eBaseEntityType_VEHICLETYPE:
            return new (pBlock) Sk8::Vehicle(entityKey, modelKey);

        case eBaseEntityType_PROPTYPE:
            return new (pBlock) Sk8::Prop(entityKey, modelKey);

        default:
#line 590
            XCORE_ASSERT(false && "Unhandled ILivingEntity Type");
            return NULL;
    }
}

/**
  \brief Spawns an entity at a position (identity orientation); see the transform overload.
*/
// 0x82B1A330
Sk8::ILivingEntity *CensusMan::SpawnByType(eBaseEntityType type, unsigned __int64 entityKey, const rw::math::vpu::Vector3 &spawnPos, bool bInitialSpawn, bool bAllowCull, bool bForceSpawn, bool bAllowWorldCollisions)
{
    rw::math::vpu::Matrix44Affine transform = rw::math::vpu::GetMatrix44Affine_Identity();
    transform.SetW(spawnPos);
    return SpawnByType(type, entityKey, transform, bInitialSpawn, bAllowCull, bForceSpawn, bAllowWorldCollisions);
}

/**
  \brief Spawns one living entity: picks a sub model of the entity, checks the census limits and the spot (pedestrians:
         free of other pedestrians and on the nav mesh; vehicles: on a free lane of a road), then creates, places and
         initializes the entity and adds it to the manager.
  \param type                       The entity type (ped groups are not spawned here).
  \param entityKey                  The livingworld_entities collection key.
  \param spawnTransform             Where to spawn.
  \param bInitialSpawn              Initial spawn: the frame saver's initial spawn counts apply.
  \param bAllowCull                 Whether the entity may be culled.
  \param bForceSpawn                Pedestrians: ignore the force spawn reserve and the checks of the spot.
  \param bAllowWorldCollisions  Pedestrians: AddModelsToWorld's world collision flag.
  \return                           The entity, or NULL when nothing was spawned.
*/
// 0x82B15D80
Sk8::ILivingEntity *CensusMan::SpawnByType(eBaseEntityType type, unsigned __int64 entityKey, const rw::math::vpu::Matrix44Affine &spawnTransform, bool bInitialSpawn, bool bAllowCull, bool bForceSpawn, bool bAllowWorldCollisions)
{
#line 623
    PROFILE_FUNCTION();
    Manager &livingMan = TheSimulation::Get().GetLivingWorldManager();

    if (TheSimulation::Get().GetLivingWorldManager().GetDebugHarness().ShouldCullAllButSelectedEntity() || !livingMan.GetCensusMan().AllowLivingWorldSpawn())
        return NULL;

    Attrib::Gen::livingworld_entities entityattribs(entityKey, 0);
    if (!entityattribs.IsValid())
        return NULL;

    LivingWorldRecipeManager &recipeManager = RecipeManagerSingleton::Get();
    const unsigned __int64 modelKey = recipeManager.GetRandomSubModelKey(entityattribs.Model().GetCollectionKey());
    Attrib::Gen::livingworld_models livingWorldModel(modelKey, 0);
    if (!livingWorldModel.IsValid())
        return NULL;

    // An entity with a model can only spawn once the model manager has its model.
    const bool bHasModel = livingWorldModel.Load_Model();
    const assman::cAssetID recipeID = recipeManager.GenerateModelAssetID(modelKey);
    if (bHasModel && recipeID != assman::kNullAssetID && livingMan.GetModelMan().GetModel(recipeID) == NULL)
        return NULL;

    Sk8::ILivingEntity *pEntity = NULL;
    switch (type)
    {
        case eBaseEntityType_PROPTYPE:
        {
#line 672
            PROFILE_SCOPE(eBaseEntityType_PROPTYPE);
            if (livingMan.mAllPropEntities.size() >= kMaxPropEntities)
                return NULL;

            pEntity = CreateLivingEntity(type, entityKey, modelKey, livingMan.mPedAnimConstructInfo);
            if (pEntity != NULL)
            {
                livingMan.AddToLOSList(*pEntity);
                Sk8::Prop *pProp = static_cast<Sk8::Prop *>(pEntity);
                if (bHasModel)
                {
                    pEntity->InitModels(recipeID);
                    pEntity->SetTargetTransform(spawnTransform);
                    pProp->SetPropPosition(spawnTransform.GetW());
                    pEntity->AddModelsToWorld(true);
                }
                else
                {
                    pEntity->SetTargetTransform(spawnTransform);
                    pProp->SetPropPosition(spawnTransform.GetW());
                }

                pEntity->SetAllowCull(bAllowCull);
                pEntity->InitContainedProps();
                pEntity->OnInitialize();
                AddToManager(*pProp);
            }

            break;
        }

        case eBaseEntityType_PEDESTRIANTYPE:
        {
#line 728
            PROFILE_SCOPE(eBaseEntityType_PEDESTRIANTYPE);
            int maxPedestrians = TheSimulation::Get().GetLivingWorldManager().GetCensusMan().GetFrameSaverPedTarget();
            if (bInitialSpawn)
                maxPedestrians = kInitialSpawnPedestrianCount;

            // A forced spawn may take every slot; the others leave the slots reserved for forced spawns free.
            int numAllowed;
            if (bForceSpawn)
                numAllowed = kMAXPEDESTRIANS;
            else
                numAllowed = maxPedestrians - TheSimulation::Get().GetLivingWorldManager().GetCensusMan().mPedestrianForceSpawnReserve;

            if (numAllowed <= 0 || numAllowed - 1 <= (int)livingMan.mAllPedestrianEntities.size())
                return NULL;

            // Unless forced: not next to another pedestrian, and only on a free cell of the nav mesh.
            unsigned int numEntities = 0;
            Sk8::ILivingEntity *pNearEntities[kMaxNearPedestrians];
            float distance[kMaxNearPedestrians];
            livingMan.GetPedestriansWithinRange(rw::math::vpu::Vector2(spawnTransform.GetW().X(), spawnTransform.GetW().Z()), kPedestrianSpawnDensity, kMaxNearPedestrians, pNearEntities, distance, numEntities);
            if (numEntities != 0 && !bForceSpawn)
                return NULL;

            Pathogen::tMeshCell meshCell = livingMan.GetMeshMan().GetMeshStore().GetMeshCell(spawnTransform.GetW());
            if (!meshCell.IsValid() && !bForceSpawn)
                return NULL;

            if (Pathogen::MeshStore::GetCellScore(meshCell, 0.0f) > 0.0f && !bForceSpawn)
                return NULL;

            // Put the pedestrian on the ground of its nav mesh cell.
            rw::math::vpu::Matrix44Affine adjustedTransform = spawnTransform;
            bool bComputationValid = false;
            if (meshCell.IsValid())
            {
                const rw::math::vpu::VecFloat baryCentricY = Sk8::geotest::ComputeBarycentricY(bComputationValid, spawnTransform.GetW(), meshCell.GetPoint(0), meshCell.GetPoint(1), meshCell.GetPoint(2));
                if (bComputationValid)
                    adjustedTransform.GetW().SetY(baryCentricY);
            }

            pEntity = CreateLivingEntity(type, entityKey, modelKey, livingMan.mPedAnimConstructInfo);
            // Consecutive pedestrians take their motion graphs from pools 2 and 3 in turn.
            livingMan.mPedAnimConstructInfo.MotionGraphPool = (livingMan.mPedAnimConstructInfo.MotionGraphPool - 1) % 2 + 2;
            pEntity->InitModels(recipeID);
#line 794
            XCORE_ASSERT(pEntity->GetLivingWorldCollision() != 0);
            if (pEntity->GetLivingWorldCollision()->GetLivingWorldModel() == NULL)
            {
                FreeEntityMemory(pEntity);
                return NULL;
            }

            livingMan.AddToLOSList(*pEntity);
            Sk8::Pedestrian *pPedestrian = static_cast<Sk8::Pedestrian *>(pEntity);
            AddToManager(*pPedestrian);
            if (meshCell.IsValid())
                pPedestrian->SetPathogenCell(meshCell);

            pEntity->SetTargetTransform(adjustedTransform);
            pEntity->AddModelsToWorld(bAllowWorldCollisions);
            pEntity->SetAllowCull(bAllowCull);
            pEntity->InitContainedProps();
            pEntity->OnInitialize();

            const tEntityKDObject obj(pEntity->GetPositionXZ(), pEntity);
#line 817
            XCORE_ASSERT(pEntity->IsInitialized());
            TheSimulation::Get().GetLivingWorldManager().m_pedestriantree.Insert(obj);
            livingMan.GetLiveDev().SendMsg_PedestrianCreated(pPedestrian);
            break;
        }

        case eBaseEntityType_VEHICLETYPE:
        {
#line 827
            PROFILE_SCOPE(eBaseEntityType_VEHICLETYPE);
            int maxVehicles = TheSimulation::Get().GetLivingWorldManager().GetCensusMan().GetFrameSaverVehicleTarget();
            if (bInitialSpawn)
                maxVehicles = kInitialSpawnVehicleCount;

            if (maxVehicles <= 0 || maxVehicles - 1 <= (int)livingMan.mAllVehicles.size())
                return NULL;

            // Vehicles spawn on a lane of the road under the spawn position.
            const rw::math::vpu::Vector3 spawnPos = spawnTransform.GetW();
            tRAINItemData *pRoadData = livingMan.GetRAINMan().GetRoadData(rw::math::vpu::Vector2(spawnPos.X(), spawnPos.Z()));
            if (pRoadData == NULL || pRoadData->mpRAINItem == NULL || pRoadData->mpRAINItem->GetType() != eRAINItemType_Road)
                return NULL;

            RAIN::Road *pRoad = static_cast<RAIN::Road *>(pRoadData->mpRAINItem);
            RAIN::SuperRoad *pSuperRoad = livingMan.GetRAINMan().GetSuperRoad(pRoad->GetSuperRoadID());
            if (pSuperRoad == NULL)
                return NULL;

            // Where the road's segment starts on the super road (each segment is two parts of the road data).
            const int segmentIndex = pRoadData->mPartIndex / 2;
            const float superRoadPos = (pRoad->GetSegment(segmentIndex)->GetAggregateLength() - pRoad->GetSegment(segmentIndex)->GetCurve().GetLength())
                                     + (pRoad->GetAggregateLength() - pRoad->GetLength());

            // Keep a vehicle length away from both ends of the super road.
            const float kVehicleSpawnLength = 15.0f;
            if (superRoadPos < kVehicleSpawnLength || superRoadPos > pSuperRoad->GetLength() - kVehicleSpawnLength)
                return NULL;

            const unsigned int numLanes = pSuperRoad->GetNumLanes();
            eastl::vector<unsigned int, xcore::eastl_flag_alloc<26, 0> > SelectableLanes;
            SelectableLanes.reserve(numLanes);
            unsigned int lane;
            for (lane = 0; lane < numLanes; ++lane)
            {
                if (pSuperRoad->IsGoodToPutVehicleOnPos(superRoadPos, lane, kVehicleSpawnLength, 0.0f, false))
                    SelectableLanes.push_back(lane);
            }

            if (SelectableLanes.empty())
                return NULL;

            {
#line 891
                PROFILE_SCOPE(CreateLivingEntity);
                pEntity = CreateLivingEntity(type, entityKey, modelKey, livingMan.mPedAnimConstructInfo);
            }
            {
#line 896
                PROFILE_SCOPE(pEntity_InitModels);
                pEntity->InitModels(recipeID);
            }
#line 900
            XCORE_ASSERT(pEntity->GetLivingWorldCollision() != 0);
            if (pEntity->GetLivingWorldCollision()->GetLivingWorldModel() == NULL)
            {
                FreeEntityMemory(pEntity);
                return NULL;
            }

            Sk8::Vehicle *pVehicle = static_cast<Sk8::Vehicle *>(pEntity);
            {
#line 910
                PROFILE_SCOPE(ADD_TO_MANAGER);
                livingMan.AddToLOSList(*pEntity);
                AddToManager(*pVehicle);
            }

            const int rand = (int)(Manager::LWRand() * 100.0f);
            lane = SelectableLanes[rand % SelectableLanes.size()];
            {
#line 919
                PROFILE_SCOPE(ADD_TO_RoadNetwork);
                pVehicle->AddToRoadNetwork(pRoad->GetID(), lane, superRoadPos);
            }
            {
#line 924
                PROFILE_SCOPE(ADD_TO_World);
                pEntity->AddModelsToWorld(true);
            }
            {
#line 929
                PROFILE_SCOPE(DO_REST_OF_INIT);
                pEntity->SetAllowCull(bAllowCull);
                pEntity->InitContainedProps();
                pEntity->OnInitialize();
            }
            break;
        }

        case eBaseEntityType_PEDGROUPTYPE:
            // Ped groups are created by their own spawner (PedGroup), not here.
            return NULL;

        default:
            break;
    }

    return pEntity;
}

/**
  \brief The census of a type at a point: the world painter's census entry (scaled by the front end slider unless
         kIgnoreFECensusSliders) and its category group.
  \param type              The entity type.
  \param position          The point.
  \param result            Receives the census entry (SpawnMinCount 0 when nothing is painted).
  \param categoryGroupKey  Receives the painted category group (pedestrians and vehicles only).
*/
// 0x82AF9BE0
void CensusMan::GetPointCensusInfo(eBaseEntityType type, const rw::math::vpu::Vector3 &position, tLWCensusEntry &result, unsigned __int64 &categoryGroupKey)
{
#line 951
    PROFILE_FUNCTION();
    const rw::math::vpu::Vector2 xzPos(position.X(), position.Z());
    result.SpawnMinCount = 0;

    switch (type)
    {
        case eBaseEntityType_PEDESTRIANTYPE:
        {
            // 0 is no census, ~0 an unpainted spot.
            const unsigned __int64 censusKey = TheSimulation::Get().GetWorldPainter().GetAttribData(WorldPainter::eNPC_Census, xzPos, NULL);
            if (censusKey != 0 && censusKey != ~0ull)
            {
                Attrib::Gen::livingworld_census census(censusKey, 0);
                census.Pedestrians(result);
            }

            if (!kIgnoreFECensusSliders)
                result.SpawnMinCount = (unsigned int)(mFEPedestrianSliderSetting * (float)result.SpawnMinCount);

            categoryGroupKey = TheSimulation::Get().GetWorldPainter().GetAttribData(WorldPainter::eNPC_ClassProbabilities, xzPos, NULL);
            break;
        }

        case eBaseEntityType_PEDGROUPTYPE:
            mCensusAttribs.PedGroups(result);
            break;

        case eBaseEntityType_VEHICLETYPE:
        {
            const unsigned __int64 censusKey = TheSimulation::Get().GetWorldPainter().GetAttribData(WorldPainter::eVehicle_Census, xzPos, NULL);
            if (censusKey != 0)
            {
                Attrib::Gen::livingworld_census census(censusKey, 0);
                census.Vehicles(result);
            }

            if (!kIgnoreFECensusSliders)
                result.SpawnMinCount = (unsigned int)(mFEVehicleSliderSetting * (float)result.SpawnMinCount);

            categoryGroupKey = TheSimulation::Get().GetWorldPainter().GetAttribData(WorldPainter::eVehicle_ClassProbabilities, xzPos, NULL);
            break;
        }

        default:
            result.SpawnMinCount = 0;
            break;
    }
}

/**
  \brief Picks what to spawn at a position: below the census count of the spot, a category of its category group
         (weighted by the categories' spawn probabilities), then a random member of that category.
  \param pos          The spawn position.
  \param type         The entity type.
  \param numEntities  How many entities of the type there are.
  \param targetKey    Receives the entity key to spawn.
  \return             Whether an entity is to be spawned.
*/
// 0x82B0B618
bool CensusMan::GetCensusTargetInfo(const rw::math::vpu::Vector3 &pos, eBaseEntityType type, unsigned int numEntities, unsigned __int64 &targetKey)
{
#line 1034
    PROFILE_FUNCTION();
#line 1036
    XCORE_ASSERT(!Math::IsAnyNaN(pos));

    // SpawnMinCount is left as it is (GetPointCensusInfo sets it).
    tLWCensusEntry censusInfo;
    unsigned __int64 categoryGroupKey = 0;
    GetPointCensusInfo(type, pos, censusInfo, categoryGroupKey);

    // A non-negative console override replaces the census count.
    int censusOverride = -1;
    if (type == eBaseEntityType_PEDESTRIANTYPE)
        censusOverride = kPedestrianCensusOverride;
    else if (type == eBaseEntityType_VEHICLETYPE)
        censusOverride = kVehicleCensusOverride;

    if (censusOverride >= 0)
        censusInfo.SpawnMinCount = censusOverride;

    {
#line 1061
        PROFILE_SCOPE(Mark1);
        if (censusInfo.SpawnMinCount == 0 || (int)numEntities >= (int)censusInfo.SpawnMinCount)
            return false;
    }

    Attrib::Gen::livingworld_categorygroups categoryGroupAttribs(categoryGroupKey, 0);
    const unsigned int numMembers = categoryGroupAttribs.Num_Members();
    if (numMembers == 0)
    {
        // An empty group falls back to the business people. numMembers stays 0, so nothing is picked from the
        // fallback below (binary bug, kept).
        categoryGroupAttribs = Attrib::Gen::livingworld_categorygroups(Attrib::StringToKey("ped_class_business"), 0);
    }

    tLWGroupEntry categoryGroupInfo;
    eastl::vector<rw::math::vpu::VecFloat, xcore::eastl_flag_alloc<26, 0> > groupProbabilities;
    groupProbabilities.reserve(numMembers);
    {
#line 1083
        PROFILE_SCOPE(Mark2);
        for (unsigned int i = 0; i < numMembers; ++i)
        {
            // A missing member repeats the previous member's probability.
            categoryGroupAttribs.Members(categoryGroupInfo, i);
            groupProbabilities.push_back(rw::math::vpu::VecFloat(categoryGroupInfo.SpawnProbability));
        }
    }

    const int categoryIndex = Math::DiscreteRandom(groupProbabilities);
    groupProbabilities.clear();
    if (categoryIndex < 0)
        return false;

    categoryGroupAttribs.Members(categoryGroupInfo, categoryIndex);
    Attrib::Gen::livingworld_entitycategories categoryAttribs(categoryGroupInfo.Category.GetCollectionKey(), 0);
    const unsigned int numCategoryMembers = categoryAttribs.Num_Members();
    if (numCategoryMembers == 0)
        return false;

    {
#line 1112
        PROFILE_SCOPE(Mark3);
    }

    Attrib::RefSpec entityRef;
    const int rand = (int)(Manager::LWRand() * 100.0f);
    categoryAttribs.Members(entityRef, rand % numCategoryMembers);
    targetKey = entityRef.GetCollectionKey();
    {
#line 1125
        PROFILE_SCOPE(Mark4);
    }

    return true;
}

/**
  \brief Spawns pedestrians at the free waypoints of the active waypoint groups around the camera and hands each one a
         behaviour of its group; a pedestrian that takes none is removed again.
  \param type                The entity type (pedestrians only).
  \param numEntities         The number of pedestrians, counted up per spawn.
  \param innerSpawnRadius    Props closer than this are skipped (unless kIgnoreMinDistForPropSpawn, outside an initial spawn).
  \param outerSpawnRadius    How far props are looked for.
  \param cameraPositionList  The camera position.
  \param numPositions        Positions in cameraPositionList (only the first is used).
  \param bInitialSpawn       Initial spawn: up to kInitialSpawnsPerEvaluation spawns, else one.
*/
// 0x82B1A3C8
void CensusMan::EvaluativePropDrivenSpawnByType(eBaseEntityType type, int &numEntities, rw::math::vpu::VecFloat innerSpawnRadius, rw::math::vpu::VecFloat outerSpawnRadius, const rw::math::vpu::Vector3 *cameraPositionList, unsigned int numPositions, bool bInitialSpawn)
{
#line 1135
    PROFILE_SCOPE(EvaluativePropDrivenSpawnByType);
    XCORE_ASSERT(type == eBaseEntityType_PEDESTRIANTYPE);
    const rw::math::vpu::Vector2 posXZ(cameraPositionList->GetComponent(0), cameraPositionList->GetComponent(2));
#line 1139
    XCORE_ASSERT(!Math::IsAnyNaN(posXZ));

    unsigned int numProps = 0;
    int numEntitiesPerSpawn = 1;
    if (bInitialSpawn)
        numEntitiesPerSpawn = kInitialSpawnsPerEvaluation;

    Sk8::ILivingEntity *propList[kMaxPropsForPropDrivenSpawn];
    float distanceArray[kMaxPropsForPropDrivenSpawn];
    TheSimulation::Get().GetLivingWorldManager().GetPropsWithinRange(posXZ, outerSpawnRadius.GetFloat(), kMaxPropsForPropDrivenSpawn, propList, distanceArray, numProps);

    if (!kIgnoreMinDistForPropSpawn || bInitialSpawn)
    {
        for (unsigned int i = 0; i < numProps; ++i)
        {
            if (innerSpawnRadius > distanceArray[i])
                propList[i] = NULL;
        }
    }

    // The loop runs while numEntitiesPerSpawn >= 0, so it spawns one more than numEntitiesPerSpawn.
    for (unsigned int i = 0; i < numProps && numEntitiesPerSpawn >= 0; ++i)
    {
        if (propList[i] == NULL)
            continue;

        Sk8::WaypointGroup *pWaypointGroup = static_cast<Sk8::WaypointGroup *>(UCOM::QueryInterface<Sk8::IWaypointGroup>(propList[i]));
        if (pWaypointGroup == NULL || !pWaypointGroup->IsActive())
            continue;

        unsigned __int64 targetKey = 0;
        // The binary calls WaypointGroup::GetFirstUnlockedWaypoint directly (the only implementation).
        Sk8::Waypoint *pWaypoint = pWaypointGroup->GetFirstUnlockedWaypoint();
        if (pWaypoint == NULL)
            continue;

        // Below kCensusMinEntitiesForPropSpawn pedestrians the census sees none (the count minus 30, then limited to
        // 0); from there on the real count (shipped code, kept).
        int numEntitiesForCensus = numEntities;
        if (numEntitiesForCensus < kCensusMinEntitiesForPropSpawn)
            numEntitiesForCensus -= kCensusMinEntitiesForPropSpawn;
        if (numEntitiesForCensus < 0)
            numEntitiesForCensus = 0;

        if (!GetCensusTargetInfo(pWaypoint->GetLocation(), type, numEntitiesForCensus, targetKey))
            continue;

        Sk8::Pedestrian *pPed = static_cast<Sk8::Pedestrian *>(SpawnByType(type, targetKey, pWaypoint->GetLocation(), bInitialSpawn, true, true, true));
        if (pPed == NULL)
            continue;

        // The pedestrian takes the first behaviour of the group that can be handed to it.
        IBehaviourSource *pSource = pWaypointGroup;
        bool bTransferred = false;
        if (pSource->CanTransferBehaviourPlugin())
        {
            Manager &livingMan = TheSimulation::Get().GetLivingWorldManager();
            for (unsigned int behaviourIndex = 0; behaviourIndex < pSource->GetNumTransferableBehaviours(); ++behaviourIndex)
            {
                eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> ptr = pSource->GetTransferableBehaviour(behaviourIndex);
                bTransferred = livingMan.DoBehaviourPluginTransfer(pSource, ptr.get(), pPed);
                if (bTransferred)
                {
                    --numEntitiesPerSpawn;
                    break;
                }
            }
        }

        if (bTransferred)
        {
            ++numEntities;
            pWaypoint->LockWaypoint(pPed);
            pPed->SetCurrentWaypoint(*pWaypoint);
        }
        else
        {
            // Nothing to do for it: take the pedestrian out of the manager again and free it.
            Manager &livingMan = TheSimulation::Get().GetLivingWorldManager();
            if (UCOM::QueryInterface<Sk8::IPedestrian>(pPed) != NULL)
                TheSimulation::Get().GetLivingWorldManager().GetLiveDev().SendMsg_PedestrianDestroyed(pPed);

            livingMan.mAllLivingWorldEntities.remove(pPed);
            livingMan.mAllPedestrianEntities.remove(pPed);
            tPedestrianMap::iterator pedMapIter = livingMan.mPedestrianMap.find(pPed->GetID());
            if (pedMapIter != livingMan.mPedestrianMap.end())
                livingMan.mPedestrianMap.erase(pedMapIter);

            livingMan.RemoveFromLOSList(*pPed);
            FreeEntityMemory(pPed);
        }
    }
}

/**
  \brief Clears a point: culls the pedestrians within 1 m and the vehicles within 2 m of the player, and requests the
         cull of the vehicles whose quad holds the point.
  \param position  The point.
*/
// 0x82B16E38
void CensusMan::ClearPoint(rw::math::vpu::Vector3 position)
{
    Manager &livingMan = TheSimulation::Get().GetLivingWorldManager();
    livingMan.ClearSpacialLookups();
    {
#line 1257
        PROFILE_SCOPE(Pedestrians);
        EvaluativeCull(livingMan.mAllPedestrianEntities, livingMan.mPedestrianMap, mNumPedestrians, 1.0f, false);
        mNumPedestrians = (mNumPedestrians > 0) ? mNumPedestrians : 0;
    }
    {
#line 1263
        PROFILE_SCOPE(Vehicles);
        EvaluativeCull(livingMan.mAllVehicles, livingMan.mVehicleMap, mNumVehicles, 2.0f, false);
        mNumVehicles = (mNumVehicles > 0) ? mNumVehicles : 0;
    }

    livingMan.UpdateSpacialLookups();

    Sk8::ILivingEntity *pEntityList[kMaxVehiclesToClear];
    float distance[kMaxVehiclesToClear];
    unsigned int numEntities = 0;
    livingMan.GetVehiclesWithinRange(rw::math::vpu::Vector2(position.X(), position.Z()), 4.0f, kMaxVehiclesToClear, pEntityList, distance, numEntities);
    for (unsigned int i = 0; i < numEntities; ++i)
    {
        Sk8::Vehicle *pVehicle = static_cast<Sk8::Vehicle *>(pEntityList[i]);
        if (pVehicle != NULL && pVehicle->PointInVehicleQuad(position))
            pVehicle->RequestExplicitCull();
    }
}

/**
  \brief Spawns entities of a type at random positions around the camera up to the census (not with ghosts or in
         network games).
  \param type                The entity type.
  \param numEntities         The number of entities of the type, counted up per spawn.
  \param innerSpawnRadius    The nearest distance to spawn at (initial spawn: 8 m).
  \param outerSpawnRadius    The farthest distance to spawn at (initial spawn: 80 m).
  \param cameraPositionList  The camera position.
  \param numPositions        Positions in cameraPositionList (only the first is used).
  \param bInitialSpawn       Initial spawn: up to kInitialSpawnsPerEvaluation spawns in kInitialSpawnAttempts tries.
*/
// 0x82B1AAA8
void CensusMan::EvaluativeSpawnByType(eBaseEntityType type, int &numEntities, rw::math::vpu::VecFloat innerSpawnRadius, rw::math::vpu::VecFloat outerSpawnRadius, const rw::math::vpu::Vector3 *cameraPositionList, unsigned int numPositions, bool bInitialSpawn)
{
#line 1310
    PROFILE_SCOPE(EvaluativeSpawnByType);
    const bool bEnableLivingWorld = mDebugAttribs.EnableLivingWorld();
    const bool bGhostSystemEnabled = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGhostSystemEnabled();
    const bool bNetworkGame = TheSimulation::Get().IsNetworkGame();

    if (bEnableLivingWorld && !bGhostSystemEnabled && !bNetworkGame)
    {
        int numToSpawn = 1;
        int numAttempts = kSpawnAttempts;
        if (bInitialSpawn)
        {
            numAttempts = kInitialSpawnAttempts;
            numToSpawn = kInitialSpawnsPerEvaluation;
            innerSpawnRadius.SetFloat(8.0f);
            outerSpawnRadius.SetFloat(80.0f);
        }

        while (numAttempts-- > 0)
        {
            rw::math::vpu::Vector3 spawnPos = Manager::RandomPosition(*cameraPositionList, innerSpawnRadius.GetFloat(), outerSpawnRadius.GetFloat());
            unsigned __int64 targetKey = 0;
            if (GetCensusTargetInfo(spawnPos, type, numEntities, targetKey)
                && SpawnByType(type, targetKey, spawnPos, bInitialSpawn, true, false, true) != NULL)
            {
                --numToSpawn;
                ++numEntities;
            }

            if (numToSpawn <= 0)
                break;
        }
    }
}

/**
  \brief Culls the pedestrians that EvaluativeCullOneEntity lets go: out of the map and the list, then tells the
         pedestrians about the culls.
  \param list                The pedestrians.
  \param map                 The pedestrians by id.
  \param numEntities         The number of pedestrians, counted down per cull.
  \param cullRadius          The cull distance from the player.
  \param bCullOutsideRadius  Cull beyond the radius (else within it).
*/
// 0x82B035B0
void CensusMan::EvaluativeCull(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &list, eastl::fixed_hash_map<unsigned int,Sk8::Pedestrian *,60,61,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator> &map, int &numEntities, rw::math::vpu::VecFloat cullRadius, bool bCullOutsideRadius)
{
#line 1365
    PROFILE_FUNCTION();
    tPedestrianList::iterator it = list.begin();
    while (it != list.end())
    {
        Sk8::Pedestrian *pEntity = *it;
        // A NULL entry is never stepped over: the loop does not end (shipped code, kept).
        if (pEntity == NULL)
            continue;

        const unsigned int entityID = pEntity->GetID();
        if (EvaluativeCullOneEntity(pEntity, numEntities, cullRadius, bCullOutsideRadius))
        {
            ++it;
        }
        else
        {
            tPedestrianMap::iterator mapIter = map.find(entityID);
            if (mapIter != map.end())
                mapIter = map.erase(mapIter);

            it = list.erase(it);
        }
    }

    NotifyManagerAboutCulls(list);
}

/**
  \brief Culls the entities of a list that EvaluativeCullOneEntity lets go; see the pedestrian overload.
*/
// 0x82B03768
void CensusMan::EvaluativeCull(eastl::fixed_list<Sk8::ILivingEntity *,340,0,eastl::allocator> &list, eastl::fixed_hash_map<unsigned int,Sk8::ILivingEntity *,340,341,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator> &map, int &numEntities, rw::math::vpu::VecFloat cullRadius, bool bCullOutsideRadius)
{
#line 1400
    PROFILE_FUNCTION();
    tEntityList::iterator it = list.begin();
    while (it != list.end())
    {
        Sk8::ILivingEntity *pEntity = *it;
        // A NULL entry is never stepped over: the loop does not end (shipped code, kept).
        if (pEntity == NULL)
            continue;

        const unsigned int entityID = pEntity->GetID();
        if (EvaluativeCullOneEntity(pEntity, numEntities, cullRadius, bCullOutsideRadius))
        {
            ++it;
        }
        else
        {
            tEntityMap::iterator mapIter = map.find(entityID);
            if (mapIter != map.end())
                mapIter = map.erase(mapIter);

            it = list.erase(it);
        }
    }

    NotifyManagerAboutCulls(list);
}

/**
  \brief Moves one entity through the cull: an entity out of range (and cullable) is requested, a requested one sends
         cMsgRequestCull and is completed, a completed one is removed and freed. Entities that source behaviours or
         are contained in another entity are kept (a sourcing one releases its sinks).
  \param pEntity             The entity.
  \param numEntities         The number of entities of its type, counted down when it is freed.
  \param cullRadius          The cull distance from the player.
  \param bCullOutsideRadius  Cull beyond the radius (else within it).
  \return                    false when the entity was freed (or has an unknown cull status), else true.
*/
// 0x82AF9FA0
bool CensusMan::EvaluativeCullOneEntity(Sk8::ILivingEntity *pEntity, int &numEntities, rw::math::vpu::VecFloat cullRadius, bool bCullOutsideRadius)
{
    const bool bIsSourcing = pEntity->IsSourcingPluginBehaviours();
    const bool bIsContained = pEntity->GetContainingEntity() != NULL;
    const bool bKeep = bIsSourcing || bIsContained;

    const rw::math::vpu::VecFloat &playerDistance = pEntity->GetCoreData()->mPlayerDistance.mMagnitude[0];
    const bool bInCullRange = bCullOutsideRadius ? (playerDistance > cullRadius) : (cullRadius > playerDistance);
    const tCoreEntityData::eCullStatus cullStatus = pEntity->m_pCoreData->mCullStatus;

    // The debug harness keeps only its selected entity (and the props).
    LivingWorldDebugHarness &debugHarness = TheSimulation::Get().GetLivingWorldManager().GetDebugHarness();
    if (debugHarness.ShouldCullAllButSelectedEntity())
    {
        if (pEntity->GetID() == debugHarness.GetSelectedEntityID())
            return true;

        if (cullStatus == tCoreEntityData::eCullStatus_Normal && UCOM::QueryInterface<Sk8::IProp>(pEntity) == NULL)
            pEntity->m_pCoreData->mCullStatus = tCoreEntityData::eCullStatus_Requested;
    }

    // The status read above decides (a request by the debug harness takes effect next time).
    switch (cullStatus)
    {
        case tCoreEntityData::eCullStatus_Normal:
            if (!bInCullRange || !pEntity->GetAllowCull())
                return true;

            if (bKeep)
            {
                if (bIsSourcing)
                    pEntity->RequestAllSinksDeRegister();

                return true;
            }

            // Requested now, and handled as requested right away.
            pEntity->m_pCoreData->mCullStatus = tCoreEntityData::eCullStatus_Requested;
            // fall through

        case tCoreEntityData::eCullStatus_Requested:
        {
#line 1514
            PROFILE_SCOPE(Requested);
            if (!bKeep)
            {
                cMsgRequestCull msg(pEntity);
                TheSimulation::Get().GetBroadcaster().SendMsg(msg);
                pEntity->m_pCoreData->mCullStatus = tCoreEntityData::eCullStatus_Completed;
            }

            return true;
        }

        case tCoreEntityData::eCullStatus_Completed:
        {
#line 1528
            PROFILE_SCOPE(Completed);
            if (!bKeep)
            {
                if (UCOM::QueryInterface<Sk8::IPedestrian>(pEntity) != NULL)
                    TheSimulation::Get().GetLivingWorldManager().GetLiveDev().SendMsg_PedestrianDestroyed(static_cast<Sk8::Pedestrian *>(pEntity));

                Manager &livingMan = TheSimulation::Get().GetLivingWorldManager();
                livingMan.mAllLivingWorldEntities.remove(pEntity);
                livingMan.RemoveFromLOSList(*pEntity);
                FreeEntityMemory(pEntity);
                --numEntities;
                return false;
            }

            // Kept: back to requested.
            pEntity->m_pCoreData->mCullStatus = tCoreEntityData::eCullStatus_Requested;
            return true;
        }

        default:
            return false;
    }
}

/**
  \brief Adds a census control node.
  \param pNode  The node (NULL is ignored).
*/
// 0x82B110F0
void CensusMan::AddControlNode(tCensusControlNode *pNode)
{
    if (pNode != NULL)
        mControlNodes.push_back(pNode);
}

/**
  \brief Tells every pedestrian about the entities of a list whose cull completed.
  \param list  The culled list.
*/
// 0x82AE4880
void CensusMan::NotifyManagerAboutCulls(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &list) const
{
    tPedestrianList &pedestrians = TheSimulation::Get().GetLivingWorldManager().GetAllPedestrianList();
    for (tPedestrianList::iterator pedIt = pedestrians.begin(); pedIt != pedestrians.end(); ++pedIt)
    {
        Sk8::Pedestrian *pedestrian = *pedIt;
#line 1578
        XCORE_ASSERT(pedestrian != 0);
        for (tPedestrianList::iterator it = list.begin(); it != list.end(); ++it)
        {
            if ((*it)->GetCoreData()->mCullStatus == tCoreEntityData::eCullStatus_Completed)
                pedestrian->NotifyEntityCulled(*it);
        }
    }
}

/**
  \brief Tells every pedestrian about the entities of a list whose cull completed.
  \param list  The culled list.
*/
// 0x82AE49A8
void CensusMan::NotifyManagerAboutCulls(eastl::fixed_list<Sk8::ILivingEntity *,340,0,eastl::allocator> &list) const
{
    tPedestrianList &pedestrians = TheSimulation::Get().GetLivingWorldManager().GetAllPedestrianList();
    for (tPedestrianList::iterator pedIt = pedestrians.begin(); pedIt != pedestrians.end(); ++pedIt)
    {
        Sk8::Pedestrian *pedestrian = *pedIt;
#line 1603
        XCORE_ASSERT(pedestrian != 0);
        for (tEntityList::iterator it = list.begin(); it != list.end(); ++it)
        {
            if ((*it)->GetCoreData()->mCullStatus == tCoreEntityData::eCullStatus_Completed)
                pedestrian->NotifyEntityCulled(*it);
        }
    }
}

} // namespace LivingWorld
} // namespace Sk8
