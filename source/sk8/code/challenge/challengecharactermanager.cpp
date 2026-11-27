// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cChallengeCharacterManager: the living world characters challenges place in the
/// world (GlobalLivingWorldEntity at locations, GlobalPathedLivingWorldEntity on way points). Their
/// spawn data sits in an oct tree; characters spawn when the local skater comes near and are culled
/// when he leaves or their challenge's prerequisites fail.
/// Asserts, prints and profile scopes pass __LINE__: functions and those statements sit on their
/// shipped lines (a #line directive where the shipped file had no room for the comments; laid out by
/// Rewrite\_tests\game89_layout.py).

#include "challengecharactermanager.h"

#include "activityutils.h"
#include "locationmanager.h"
#include "be/be_game.h"
#include "challenge/stategraph/activity.h"
#include "EASTL/algorithm.h"
#include "EASTL/sort.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/attribsys/classes/livingworld_entities.h"
#include "generated/attribsys/classes/livingworld_models.h"
#include "generated/eventsys/messages/cmsgassetsimdreglwschema.h"
#include "generated/eventsys/messages/cmsglocationadded.h"
#include "generated/eventsys/messages/cmsgrequestcull.h"
#include "generated/eventsys/messages/cmsgwaypointgroupadded.h"
#include "generated/eventsys/messages/cmsgwaypointgroupremoved.h"
#include "debug/debugoverlay.h"
#include "livingworld/censusman.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/livingworldrecipemanager.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "livingworld_ai/waypoint/waypoint.h"
#include "livingworld_ai/waypoint/waypointgroup.h"
#include "main/simpres/simthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "scaffold/singletons/thexallocator.h"
#include "sim/sim.h"
#include "trigger/managedocttree.h"
#include "trigger/triggervolumeutils.h"

namespace Sk8 {
namespace Challenge {

const tLivingWorldSpawnData tLivingWorldSpawnData::kInvalidLivingWorldSpawnData;

#line 28
static cVarBoolRef kShowLivingWorldSpawnBBoxes("Challenge_ActivityManager", "kShowLivingWorldSpawnBBoxes", "Show Living World Spawn BBoxes", false, NULL);

static cVarBoolRef kEnableChallengeSpawn("Challenge_ActivityManager", "kEnableChallengeSpawn", "Enable Spawn", true, NULL);

static cVarBoolRef kKillPrereqFailedCharacters("Challenge_ActivityManager", "kKillPrereqFailedCharacters", "Kill Prereq Failed Characters", true, NULL);

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlaySingleton;
typedef SingletonHolder<Sk8::LivingWorld::LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<Sk8::LivingWorld::LivingWorldRecipeManager> > LivingWorldRecipeManagerSingleton;

/// A list of activities (the type of the living world activity lists and the prerequisite results).
typedef eastl::fixed_vector<ChallengeRuntime::cActivity *, 128, true> tActivityList;
/// A list of spawn tree indices.
typedef eastl::fixed_vector<unsigned int, 64, true> tSpawnIndexList;

/**
  \brief Creates the manager and starts listening to cull requests, added locations, added and
         removed way point groups (simulation) and unregistered living world schemas (sim thread).
  \param activityController  The activity manager, which knows the main challenge.
*/
// 0x829DAB18
#line 38
cChallengeCharacterManager::cChallengeCharacterManager(ActivityUtils::IActivityController &activityController)
    : LocationManager(NULL),
      LivingWorldSpawnTree(tLivingWorldSpawnData::kInvalidLivingWorldSpawnData),
      UpdatePendingSpawnsNextFrame(false),
      ActivityController(activityController),
      Initialized(false),
      GameLoaded(false)
{
    RequestCullHandler = SimulationSingleton::Get().GetBroadcaster().AddHandler(this, &cChallengeCharacterManager::ReceiveRequestCullMessage, 0);
    LocationAddedHandler = SimulationSingleton::Get().GetBroadcaster().AddHandler(this, &cChallengeCharacterManager::ReceiveLocationAddedMessage, 0);
    WaypointGroupAddedHandler = SimulationSingleton::Get().GetBroadcaster().AddHandler(this, &cChallengeCharacterManager::ReceiveWaypointGroupAddedMessage, 0);
    WaypointGroupRemovedHandler = SimulationSingleton::Get().GetBroadcaster().AddHandler(this, &cChallengeCharacterManager::ReceiveWaypointGroupRemovedMessage, 0);
    DRegLWSchemaHandle = SK8App->GetSimThreadBroadcaster().AddHandler(this, &cChallengeCharacterManager::ReceiveDRegLWSchemaMsg, 0);
}

/**
  \brief Destroys the manager (deinitialized, unloaded, no character spawned).
*/
// 0x829CF638
#line 53
cChallengeCharacterManager::~cChallengeCharacterManager()
{
    XCORE_ASSERT(this->Initialized == false);
    XCORE_ASSERT(this->GameLoaded == false);

    XCORE_ASSERT(this->CharacterTreeMap.empty() == true);
    XCORE_ASSERT(this->WaypointGUIDMap.empty() == true);
    XCORE_ASSERT(this->RecipeTreeMap.empty() == true);
}

/**
  \brief Keeps the level's living world activities and sets up the spawn tree over the world.
  \param livingWorldSpawnVector  The living world activities of the level.
  \param worldBBox               The world's bounding box.
*/
// 0x829D7DB8
#line 64
void cChallengeCharacterManager::Init(eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &livingWorldSpawnVector, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &worldBBox)
{
    XCORE_ASSERT(this->Initialized == false);
    XCORE_ASSERT(this->GameLoaded == false);
    Initialized = true;

    AllLivingWorldActivities.resize(livingWorldSpawnVector.size());
    eastl::copy(livingWorldSpawnVector.begin(), livingWorldSpawnVector.end(), AllLivingWorldActivities.begin());

    LivingWorldSpawnTree.Init(worldBBox, TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge));
    Reset();
}

/**
  \brief Releases the spawn tree and forgets the living world activities.
*/
// 0x829BF588
void cChallengeCharacterManager::DeInit()
{
    XCORE_ASSERT(this->Initialized == true);
    XCORE_ASSERT(this->GameLoaded == false);
    Initialized = false;

    LivingWorldSpawnTree.DeInit(TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge));
    AllLivingWorldActivities.clear();
}

/**
  \brief The game is loaded: the characters of the activities that pass their prerequisites go in
         the spawn tree.
*/
// 0x829E4040
#line 92
void cChallengeCharacterManager::GameLoad()
{
    XCORE_ASSERT(this->Initialized == true);
    XCORE_ASSERT(this->GameLoaded == false);
    GameLoaded = true;
    ReevaluateLivingWorldBBoxes();
}

/**
  \brief The game is unloading: every character is released.
*/
// 0x829D7F00
#line 101
void cChallengeCharacterManager::GameUnload()
{
    XCORE_ASSERT(this->Initialized == true);
    if (GameLoaded == true)
    {
        GameLoaded = false;
        Reset();
    }
}

/**
  \brief Releases every spawned character and empties the spawn tree and the lists.
*/
// 0x829D59E0
#line 113
void cChallengeCharacterManager::Reset()
{
    GameLoaded = false;

    tSpawnIndexList removeList;
    for (unsigned int i = 0; i < LivingWorldSpawnTree.GetFillCount(); ++i)
    {
        if (LivingWorldSpawnTree.IsValidEntry(LivingWorldSpawnTree.GetDataEntry(i)))
            removeList.push_back(i);
    }

    for (tSpawnIndexList::iterator iter = removeList.begin(); iter != removeList.end(); ++iter)
    {
        const unsigned int index = *iter;
        ReleaseSpawnData(LivingWorldSpawnTree.GetDataEntry(index), index);
    }











    XCORE_ASSERT(this->CharacterTreeMap.empty() == true);
    XCORE_ASSERT(this->WaypointGUIDMap.empty() == true);
    XCORE_ASSERT(this->RecipeTreeMap.empty() == true);

    UpdatePendingSpawnsNextFrame = false;
    LivingWorldActivitiesPassedPrereq.clear();
    LivingWorldSpawnPendingLocation.clear();
    LivingWorldSpawnTree.Reset();
    PreviousCollisionIndicies.clear();
}

/**
  \brief Tests the local skater against the spawn tree, adds the spawn data whose location or way
         point arrived (UpdatePendingSpawnsNextFrame), and draws the spawn boxes.
*/
// 0x829E40F0
#line 154
void cChallengeCharacterManager::Update()
{
    PROFILE_FUNCTION();
    if (GameLoaded == true)
    {
        PerformBBoxTests();

        if (UpdatePendingSpawnsNextFrame)
            UpdatePendingBBoxCreation();

        DebugDrawBBoxes();
    }
}

/**
  \brief Adds an activity that passed its prerequisites (unless it is listed already) and its
         characters.
  \param activity  The activity.
*/
// 0x829E2C58
void cChallengeCharacterManager::AddActivityToPassedList(ChallengeRuntime::cActivity *activity)
{
    if (GameLoaded)
    {
        if (eastl::find(LivingWorldActivitiesPassedPrereq.begin(), LivingWorldActivitiesPassedPrereq.end(), activity) == LivingWorldActivitiesPassedPrereq.end())
        {
            LivingWorldActivitiesPassedPrereq.push_back(activity);
            AddActivityEntries(activity);
        }
    }
}

/**
  \brief Reevaluates the living world activities' prerequisites: the characters of activities that
         newly fail them are released (or just dropped while their location is pending), those of
         newly passed ones are added.
*/
// 0x829E2D30
void cChallengeCharacterManager::ReevaluateLivingWorldBBoxes()
{
    if (GameLoaded)
    {
        tActivityList passedPrereqs;
        tActivityList newlyFailedPrereqs;
        tActivityList newlyPassedPrereqs;
        ActivityUtils::EvaluateActivitiesForPrereqs(AllLivingWorldActivities, LivingWorldActivitiesPassedPrereq, passedPrereqs, newlyPassedPrereqs, newlyFailedPrereqs, "IgnorePrereqForLivingWorld");

        for (tActivityList::iterator iter = newlyFailedPrereqs.begin(); iter != newlyFailedPrereqs.end(); ++iter)
        {
            ChallengeRuntime::cActivity *activity = *iter;










            XCORE_PRINT("Challenge", "Removing Living World Characters from %s\n", activity->Name());

            // The characters are numbered across both lists, located ones first.
            int characterIndex = 0;
            for (unsigned int i = 0; i < activity->Num_GlobalLivingWorldEntity(); ++i)
            {
                tLivingWorldSpawnData treeEntry(activity, &activity->GlobalLivingWorldEntity(i), characterIndex++);

                eastl::fixed_vector<tLivingWorldSpawnData,256,1,eastl::allocator>::iterator pendingIter = eastl::find(LivingWorldSpawnPendingLocation.begin(), LivingWorldSpawnPendingLocation.end(), treeEntry);
                if (pendingIter == LivingWorldSpawnPendingLocation.end())
                {
                    const unsigned int index = LivingWorldSpawnTree.GetEntryIndex(treeEntry);
                    ReleaseSpawnData(LivingWorldSpawnTree.GetDataEntry(index), index);
                    LivingWorldSpawnTree.Remove(index, &PreviousCollisionIndicies, 1, NULL);
                }
                else
                {
                    LivingWorldSpawnPendingLocation.erase(pendingIter);
                }
            }

            for (unsigned int i = 0; i < activity->Num_GlobalPathedLivingWorldEntity(); ++i)
            {
                tLivingWorldSpawnData treeEntry(activity, &activity->GlobalPathedLivingWorldEntity(i), characterIndex++);

                eastl::fixed_vector<tLivingWorldSpawnData,256,1,eastl::allocator>::iterator pendingIter = eastl::find(LivingWorldSpawnPendingLocation.begin(), LivingWorldSpawnPendingLocation.end(), treeEntry);
                if (pendingIter == LivingWorldSpawnPendingLocation.end())
                {
                    const unsigned int index = LivingWorldSpawnTree.GetEntryIndex(treeEntry);
                    ReleaseSpawnData(LivingWorldSpawnTree.GetDataEntry(index), index);
                    LivingWorldSpawnTree.Remove(index, &PreviousCollisionIndicies, 1, NULL);
                }
                else
                {
                    LivingWorldSpawnPendingLocation.erase(pendingIter);
                }
            }
        }

        for (tActivityList::iterator iter = newlyPassedPrereqs.begin(); iter != newlyPassedPrereqs.end(); ++iter)
            AddActivityEntries(*iter);

        LivingWorldActivitiesPassedPrereq.resize(passedPrereqs.size());
        eastl::copy(passedPrereqs.begin(), passedPrereqs.end(), LivingWorldActivitiesPassedPrereq.begin());
    }
}





















/**
  \brief Adds the characters of an activity: to the spawn tree when their location or way point
         group is loaded, to the pending list otherwise.
  \param activity  The activity.
*/
// 0x829E16C8
void cChallengeCharacterManager::AddActivityEntries(const ChallengeRuntime::cActivity *activity)
{
    XCORE_PRINT("Challenge", "Adding Living World Characters from %s\n", activity->Name());

    // The characters are numbered across both lists, located ones first.
    int characterIndex = 0;
    for (unsigned int i = 0; i < activity->Num_GlobalLivingWorldEntity(); ++i)
    {
        const tGlobalSpawnCharacterInfo &info = activity->GlobalLivingWorldEntity(i);
        tLivingWorldSpawnData treeEntry(activity, &info, characterIndex++);

        if (info.Location.LocationName != NULL)
        {
            if (LocationManager->IsValidLocation(info.Location.LocationName))
                AddLivingWorldSpawnDataToTree(treeEntry);
            else
                LivingWorldSpawnPendingLocation.push_back(treeEntry);
        }
    }

    for (unsigned int i = 0; i < activity->Num_GlobalPathedLivingWorldEntity(); ++i)
    {
        const tSpawnLivingWorldOnWaypointInfo &info = activity->GlobalPathedLivingWorldEntity(i);
        tLivingWorldSpawnData treeEntry(activity, &info, characterIndex++);

        if (info.Waypoint.WaypointID != 0)
        {
            if (SimulationSingleton::Get().GetLivingWorldManager().GetWaypointByGUID(info.Waypoint.WaypointID) != NULL)
                AddLivingWorldSpawnDataToTree(treeEntry);
            else
                LivingWorldSpawnPendingLocation.push_back(treeEntry);
        }
    }
}









/**
  \brief The spawn box of a living world entity: a cube around its spawn point, its cull radius in
         each direction (10 m more for marquee pedestrians).
  \param entityInfo  The living world entity.
  \param location    Its spawn point.
  \param bbox        Receives the box.
*/
// 0x829B9B08
void cChallengeCharacterManager::GenerateLivingWorldSpawnActivityBBox(const Attrib::RefSpec &entityInfo, const rw::math::vpu::Vector3 &location, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox)
{
    Attrib::Gen::livingworld_entities entity(entityInfo, 0);
    float halfExtent = entity.Cull_Radius();

    Attrib::Gen::livingworld_models model(entity.Model(), 0);
    if (model.Model_Type() == LivingWorld::eLivingWorldModelCategory_MarqueePedestrian)
        halfExtent += 10.0f;

    const rw::math::vpu::Vector3 extent(halfExtent, halfExtent, halfExtent);
    const rw::math::vpu::Vector3 bboxMax = location + extent;
    const rw::math::vpu::Vector3 bboxMin = location - extent;
    bbox.m_min = bboxMin;
    bbox.m_max = bboxMax;
}


/**
  \brief Puts the spawn data of a character in the spawn tree, with the spawn box at its location
         or at the first way point of its way point group (whose GUID then maps to the entry).
  \param data  The character's spawn data.
*/
// 0x829DB090
void cChallengeCharacterManager::AddLivingWorldSpawnDataToTree(const tLivingWorldSpawnData &data)
{
    if (data.LocationInfo != NULL)
    {


        XCORE_ASSERT(this->LocationManager->IsValidLocation( data.LocationInfo->Location.LocationName ));
        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox;
        const rw::math::vpu::Vector3 location = LocationManager->GetLocationPosition(data.LocationInfo->Location.LocationName);
        GenerateLivingWorldSpawnActivityBBox(data.LocationInfo->LivingWorldEntity, location, bbox);

        XCORE_ASSERT(this->LivingWorldSpawnTree.HasEntry( data ) == false);
        LivingWorldSpawnTree.Insert(data, bbox);
    }
    else if (data.WaypointInfo != NULL)
    {
        WaypointGroup *waypointGroup = SimulationSingleton::Get().GetLivingWorldManager().GetWaypointByGUID(data.WaypointInfo->Waypoint.WaypointID);




        XCORE_ASSERT(waypointGroup != 0);

        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox;
        XCORE_ASSERT(waypointGroup->GetNumWaypoints() > 0);
        const rw::math::vpu::Vector3 location = waypointGroup->GetWaypoint(0)->GetLocation();
        GenerateLivingWorldSpawnActivityBBox(data.WaypointInfo->LivingWorldEntity, location, bbox);



        XCORE_ASSERT(this->LivingWorldSpawnTree.HasEntry( data ) == false);
        const unsigned int index = LivingWorldSpawnTree.Insert(data, bbox);

        XCORE_ASSERT(this->WaypointGUIDMap.find( data.WaypointInfo->Waypoint.WaypointID ) == this->WaypointGUIDMap.end());
        WaypointGUIDMap[data.WaypointInfo->Waypoint.WaypointID] = index;
    }
}

/**
  \brief Moves the pending spawn data whose location or way point group is loaded now into the
         spawn tree.
*/
// 0x829DB390
#line 400
void cChallengeCharacterManager::UpdatePendingBBoxCreation()
{
    if (GameLoaded == true)
    {
        XCORE_ASSERT(this->LocationManager != 0);

        eastl::fixed_vector<tLivingWorldSpawnData,256,1,eastl::allocator>::iterator iter = LivingWorldSpawnPendingLocation.begin();
        while (iter != LivingWorldSpawnPendingLocation.end())
        {
            if (iter->LocationInfo != NULL)
            {
                const tLocationID &locationID = iter->LocationInfo->Location;


                XCORE_ASSERT(locationID.LocationName != 0);

                if (LocationManager->IsValidLocation(locationID.LocationName))
                {
                    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> globalBBox;
                    const rw::math::vpu::Vector3 location = LocationManager->GetLocationPosition(locationID.LocationName);
                    GenerateLivingWorldSpawnActivityBBox(iter->LocationInfo->LivingWorldEntity, location, globalBBox);
                    LivingWorldSpawnTree.Insert(*iter, globalBBox);
                    iter = LivingWorldSpawnPendingLocation.erase(iter);
                    continue;
                }

                ++iter;
            }
            else if (iter->WaypointInfo != NULL)
            {
                const tWaypointInstanceID &waypointID = iter->WaypointInfo->Waypoint;
                WaypointGroup *waypointGroup = SimulationSingleton::Get().GetLivingWorldManager().GetWaypointByGUID(waypointID.WaypointID);
                if (waypointGroup != NULL)
                {







                    XCORE_ASSERT(waypointGroup->GetNumWaypoints() > 0);
                    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> globalBBox;
                    GenerateLivingWorldSpawnActivityBBox(iter->WaypointInfo->LivingWorldEntity, waypointGroup->GetWaypoint(0)->GetLocation(), globalBBox);
                    const unsigned int index = LivingWorldSpawnTree.Insert(*iter, globalBBox);



                    XCORE_ASSERT(this->WaypointGUIDMap.find( waypointID.WaypointID ) == this->WaypointGUIDMap.end());
                    WaypointGUIDMap[waypointID.WaypointID] = index;
                    iter = LivingWorldSpawnPendingLocation.erase(iter);
                    continue;
                }

                ++iter;
            }
            // (Spawn data with neither is never added to the pending list.)
        }
    }

    UpdatePendingSpawnsNextFrame = false;
}

/**
  \brief Tests the local skater against the spawn tree.
*/
// 0x829E34C0
#line 465
void cChallengeCharacterManager::PerformBBoxTests()
{
    PROFILE_FUNCTION();
    SpotTestCharactersAgainstLocalPlayer();
}

/**
  \brief Tests the local skater's bounding box against the spawn tree.
*/
// 0x829E1BC0
#line 473
void cChallengeCharacterManager::SpotTestCharactersAgainstLocalPlayer()
{
    SkaterManager &skaterManager = SimulationSingleton::Get().GetSkaterManager();
    const Actor *localSkater = skaterManager.GetLocal();

    if (localSkater != NULL && (localSkater->GetFlags() & FLAG_Simulation) != 0)
    {
        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox;
        TriggerVolumeUtils::GenerateActorBBox(localSkater, bbox);
        TestBBoxAgainstTree(bbox);
    }
}


/**
  \brief Tests an actor-sized box at a point against the spawn tree.
  \param location  The point.
*/
// 0x829E1CA8
void cChallengeCharacterManager::SpotTestCharactersAgainstPoint(const rw::math::vpu::Vector3 &location)
{
    if (GameLoaded == true)
    {
        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox;
        TriggerVolumeUtils::GenerateActorBBox(location, bbox);
        TestBBoxAgainstTree(bbox);
    }
}

/**
  \brief Tests a box against the spawn tree: characters whose box it left are released (unless
         the challenge system may not cull them: they stay colliding), and the characters whose
         box it is in are spawned when the challenge state allows it (security guards only with
         security on in profile free skate; marquee pedestrians once their model is loaded).
  \param bbox  The box.
*/
// 0x829DB748
#line 504
void cChallengeCharacterManager::TestBBoxAgainstTree(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox)
{
    cLivingWorldSpawnTree::tManagedOctTreeCollisionInfo collidingData;
    cLivingWorldSpawnTree::tManagedOctTreeCollisionInfo exitedData;
    cLivingWorldSpawnTree::tManagedOctTreeCollisionInfo enteredData;
    LivingWorldSpawnTree.GetCollisions(bbox, PreviousCollisionIndicies, collidingData, enteredData, exitedData);

    {






        PROFILE_SCOPE(ExitedVolumes);

        bool resortCollidingData = false;
        for (cLivingWorldSpawnTree::tManagedOctTreeIndexVector::iterator it = exitedData.Indices.begin(); it != exitedData.Indices.end(); ++it)
        {
            unsigned int index = *it;
            tLivingWorldSpawnData &spawnData = LivingWorldSpawnTree.GetDataEntry(index);

            bool canCull = true;
            if (spawnData.Entity != NULL)
                canCull = spawnData.Entity->ChallengeSystemCanCull();

            if (canCull)
            {
                ReleaseSpawnData(spawnData, index);
            }
            else
            {
                // The character stays: its entry still counts as colliding.
                resortCollidingData = true;
                collidingData.Indices.push_back(index);
            }
        }

        if (resortCollidingData)
            eastl::quick_sort(collidingData.Indices.begin(), collidingData.Indices.end());
    }

    {





        PROFILE_SCOPE(CollidingVolumes);

        for (cLivingWorldSpawnTree::tManagedOctTreeIndexVector::iterator it = collidingData.Indices.begin(); it != collidingData.Indices.end(); ++it)
        {
            const unsigned int index = *it;
            tLivingWorldSpawnData &spawnData = LivingWorldSpawnTree.GetDataEntry(index);
            if (spawnData.Entity != NULL)
                continue;

            const ChallengeRuntime::cActivity *mainActivity = ActivityController.GetMainChallenge();
            const Attrib::RefSpec *entityInfo = NULL;
            Waypoint *waypoint = NULL;
            rw::math::vpu::Matrix44Affine spawnTransform = rw::math::vpu::GetMatrix44Affine_Identity();

            if (spawnData.LocationInfo != NULL)
            {
                entityInfo = &spawnData.LocationInfo->LivingWorldEntity;

                // A character moved for the main challenge spawns at its alternate location.
                if (spawnData.UseAlternateLocation == true && mainActivity == spawnData.Activity)
                    spawnTransform = LocationManager->GetLocationOrientation(spawnData.LocationInfo->AlternateLocation.LocationName);
                else
                    spawnTransform = LocationManager->GetLocationOrientation(spawnData.LocationInfo->Location.LocationName);
            }
            else if (spawnData.WaypointInfo != NULL)
            {
                entityInfo = &spawnData.WaypointInfo->LivingWorldEntity;

                WaypointGroup *waypointGroup = SimulationSingleton::Get().GetLivingWorldManager().GetWaypointByGUID(spawnData.WaypointInfo->Waypoint.WaypointID);
                if (waypointGroup == NULL)
                    continue;
















                XCORE_ASSERT(waypointGroup->GetNumWaypoints() > 0);
                waypoint = waypointGroup->GetWaypoint(0);
                spawnTransform.Pos() = waypoint->GetLocation();
            }


            XCORE_ASSERT(entityInfo != 0);

            if (entityInfo->GetClassKey() != Attrib::Gen::livingworld_entities::ClassKey())
                continue;

            Attrib::Gen::livingworld_entities entity(*entityInfo, 0);
            Attrib::Gen::livingworld_models model(entity.Model(), 0);

            bool allowedToSpawn = IsAllowedToSpawnWithCurrentChallengeState(spawnData, mainActivity);
            if (allowedToSpawn == true)
            {
                // Without security, profile free skate spawns no security guard.
                const BE::CommonBackEnd::GameInfo &gameInfo = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo();
                if (gameInfo.gameMode == BE::CommonBackEnd::GM_ProfileFreeSkate && !gameInfo.securitySetting)
                {
                    Attrib::Gen::livingworld_entities securityGuard(Attrib::StringToKey("security01"), 0);
                    if (entity.GetBase() == securityGuard.GetBase())
                        allowedToSpawn = false;
                }

                if (allowedToSpawn)
                {
                    rw::math::vpu::Vector3 groundNormal = rw::math::vpu::GetVector3_YAxis();
                    spawnTransform.Pos() = LivingWorld::Manager::ValidateYWithPhysicsLineTest(spawnTransform.Pos(), 40.0f, groundNormal, allowedToSpawn, true);

                    // A marquee pedestrian's model loads before he spawns.
                    if (!spawnData.RequestedModelLoad && model.Model_Type() == LivingWorld::eLivingWorldModelCategory_MarqueePedestrian)
                    {
                        const bool modelLoaded = LivingWorldRecipeManagerSingleton::Get().LoadLivingWorldModel(model);
                        allowedToSpawn = modelLoaded & allowedToSpawn;
                        spawnData.RequestedModelLoad = modelLoaded;
                    }
                }
            }

            if (allowedToSpawn && kEnableChallengeSpawn)
            {
                spawnData.Entity = LivingWorld::CensusMan::SpawnByType(LivingWorld::eBaseEntityType_PEDESTRIANTYPE, entityInfo->GetCollectionKey(), spawnTransform, false, false, true, false);
                if (spawnData.Entity != NULL)
                {
                    tCharacterTreeMap::iterator iter = CharacterTreeMap.find(spawnData.Entity);






























                    XCORE_ASSERT(iter == this->CharacterTreeMap.end());


                    XCORE_ASSERT(spawnData.Entity->GetEntityType() == Sk8::LivingWorld::eBaseEntityType_PEDESTRIANTYPE);
                    Pedestrian *pedestrian = static_cast<Pedestrian *>(spawnData.Entity);
                    pedestrian->SetChallengeOwner(spawnData.Activity);
                    if (waypoint != NULL)
                        pedestrian->SetCurrentWaypoint(*waypoint);

                    CharacterTreeMap[spawnData.Entity] = index;
                    RecipeTreeMap.insert(eastl::pair<assman::cAssetID, unsigned int>(pedestrian->GetRecipeID(), index));

                    if (spawnData.UseAlternateLocation == true)
                        pedestrian->GetAIStateStorage().mbProChallengeStarted = true;
                }
            }
        }
    }

    PreviousCollisionIndicies.resize(collidingData.Indices.size());
    eastl::copy(collidingData.Indices.begin(), collidingData.Indices.end(), PreviousCollisionIndicies.begin());
}







/**
  \brief Debug display (kShowLivingWorldSpawnBBoxes): the spawn boxes.
*/
// 0x829CB258
void cChallengeCharacterManager::DebugDrawBBoxes()
{
    PROFILE_FUNCTION();
    if (kShowLivingWorldSpawnBBoxes)
    {
        xcore::tRGBA colour = xcore::tRGBA::kPurple;
        colour.Alpha() = 0.5f;

        LivingWorldSpawnTree.DebugDraw(DebugOverlaySingleton::Get(), colour);
    }
}

/**
  \brief The living world culls one of the challenge characters: its spawn data forgets it.
  \param msg  The message, with the entity.
*/
// 0x829CF8A0
#line 725
void cChallengeCharacterManager::ReceiveRequestCullMessage(const cMsgRequestCull &msg)
{
    tCharacterTreeMap::iterator iter = CharacterTreeMap.find(msg.GetEntity());
    if (iter != CharacterTreeMap.end())
    {
        const unsigned int index = iter->second;
        tLivingWorldSpawnData &spawnData = LivingWorldSpawnTree.GetDataEntry(index);


        XCORE_ASSERT(spawnData.Entity == msg.GetEntity());

        ReleaseMapData(spawnData, index);
        ReleaseModelData(spawnData);
    }
}

/**
  \brief A living world schema (recipe) was unregistered: the characters made from it are released.
  \param msg  The message, with the recipe.
*/
// 0x829D5D00
#line 740
void cChallengeCharacterManager::ReceiveDRegLWSchemaMsg(const cMsgAssetSimDRegLWSchema &msg)
{
    tSpawnIndexList dregSchemaRemoveList;

    tRecipeTreeFindResult range = RecipeTreeMap.equal_range(msg.GetRecipeID());
    for (tRecipeTreeMap::iterator iter = range.first; iter != range.second; ++iter)
        dregSchemaRemoveList.push_back(iter->second);

    for (tSpawnIndexList::iterator iter = dregSchemaRemoveList.begin(); iter != dregSchemaRemoveList.end(); ++iter)
    {
        const unsigned int index = *iter;
        tLivingWorldSpawnData &spawnData = LivingWorldSpawnTree.GetDataEntry(index);







        XCORE_ASSERT(spawnData.Entity != 0);
        XCORE_ASSERT(spawnData.Entity->GetRecipeID() == msg.GetRecipeID());

        ReleaseSpawnData(spawnData, index);
    }
}

/**
  \brief A location was added: pending spawn data may go in the tree next frame.
  \param msg  The message (no data used).
*/
// 0x829B3548
#line 766
void cChallengeCharacterManager::ReceiveLocationAddedMessage(const cMsgLocationAdded &msg)
{
    UpdatePendingSpawnsNextFrame = true;
}

/**
  \brief A way point group was added: pending spawn data may go in the tree next frame.
  \param msg  The message (no data used).
*/
// 0x829B3558
#line 771
void cChallengeCharacterManager::ReceiveWaypointGroupAddedMessage(const cMsgWaypointGroupAdded &msg)
{
    UpdatePendingSpawnsNextFrame = true;
}

/**
  \brief A way point group was removed: the character spawned on it is released and its spawn data
         waits in the pending list again.
  \param msg  The message, with the group's GUID.
*/
// 0x829D7F88
#line 776
void cChallengeCharacterManager::ReceiveWaypointGroupRemovedMessage(const cMsgWaypointGroupRemoved &msg)
{
    tWaypointGUIDMap::iterator it = WaypointGUIDMap.find(msg.GetGuid());
    if (it != WaypointGUIDMap.end())
    {
        const unsigned int index = it->second;
        tLivingWorldSpawnData &spawnData = LivingWorldSpawnTree.GetDataEntry(index);
        ReleaseSpawnData(spawnData, index);

        LivingWorldSpawnPendingLocation.push_back(spawnData);
        LivingWorldSpawnTree.Remove(index, &PreviousCollisionIndicies, 1, NULL);
    }
}


/**
  \brief Releases a spawned character: it is culled (kKillPrereqFailedCharacters) or left to the
         living world's culling, and its map and model data are released.
  \param spawnData  The character's spawn data.
  \param index      Its spawn tree index.
*/
// 0x829CF968
void cChallengeCharacterManager::ReleaseSpawnData(tLivingWorldSpawnData &spawnData, unsigned int index)
{
    if (spawnData.Entity != NULL)
    {
        if (kKillPrereqFailedCharacters)
            spawnData.Entity->RequestExplicitCull();
        else
            spawnData.Entity->SetAllowCull(true);
    }

    ReleaseMapData(spawnData, index);
    ReleaseModelData(spawnData);
}

/**
  \brief Removes a character from the maps: its way point group GUID, its entity and its recipe,
         and forgets the entity.
  \param spawnData  The character's spawn data.
  \param index      Its spawn tree index.
*/
// 0x829CB398
#line 818
void cChallengeCharacterManager::ReleaseMapData(tLivingWorldSpawnData &spawnData, unsigned int index)
{
    if (spawnData.WaypointInfo != NULL)
    {
        tWaypointGUIDMap::iterator waypointIt = WaypointGUIDMap.find(spawnData.WaypointInfo->Waypoint.WaypointID);
        if (waypointIt != WaypointGUIDMap.end())
            WaypointGUIDMap.erase(waypointIt);
    }

    if (spawnData.Entity != NULL)
    {
        tCharacterTreeMap::iterator iter = CharacterTreeMap.find(spawnData.Entity);


        XCORE_ASSERT(iter != this->CharacterTreeMap.end());
        CharacterTreeMap.erase(iter);

        tRecipeTreeFindResult range = RecipeTreeMap.equal_range(spawnData.Entity->GetRecipeID());
        for (tRecipeTreeMap::iterator recipeIt = range.first; recipeIt != range.second; ++recipeIt)
        {
            if (recipeIt->second == index)
            {
                RecipeTreeMap.erase(recipeIt);
                break;
            }
        }

        spawnData.Entity = NULL;
    }
}

/**
  \brief Unloads the model of a marquee pedestrian whose load the spawn data requested.
  \param spawnData  The character's spawn data.
*/
// 0x829BF688
#line 852
void cChallengeCharacterManager::ReleaseModelData(tLivingWorldSpawnData &spawnData)
{
    if (spawnData.RequestedModelLoad == true)
    {
        const Attrib::RefSpec *entityInfo = NULL;
        if (spawnData.LocationInfo != NULL)
            entityInfo = &spawnData.LocationInfo->LivingWorldEntity;
        else if (spawnData.WaypointInfo != NULL)
            entityInfo = &spawnData.WaypointInfo->LivingWorldEntity;








        XCORE_ASSERT(entityInfo != 0);

        Attrib::Gen::livingworld_entities entity(*entityInfo, 0);
        Attrib::Gen::livingworld_models model(entity.Model(), 0);
        if (model.Model_Type() == LivingWorld::eLivingWorldModelCategory_MarqueePedestrian)
        {
            LivingWorldRecipeManagerSingleton::Get().UnloadLivingWorldModel(model);
            spawnData.RequestedModelLoad = false;
        }
    }
}

/**
  \brief A challenge starts: the spawned characters its state does not allow are released, those
         it keeps are marked as in a started pro challenge, and those it moves to their alternate
         location are culled so they respawn there.
  \param activity  The challenge.
*/
// 0x829D5F98
#line 884
void cChallengeCharacterManager::ForceCullChallengeSpawnedLivingWorld(const ChallengeRuntime::cActivity *activity)
{
    XCORE_ASSERT(activity != 0);

    tSpawnIndexList forceCullRemoveList;
    tSpawnIndexList alternateLocationList;
    for (tCharacterTreeMap::iterator iter = CharacterTreeMap.begin(); iter != CharacterTreeMap.end(); ++iter)
    {
        unsigned int index = iter->second;
        tLivingWorldSpawnData &spawnData = LivingWorldSpawnTree.GetDataEntry(index);

        if (!IsAllowedToSpawnWithCurrentChallengeState(spawnData, activity))
        {
            forceCullRemoveList.push_back(index);
        }
        else
        {
            if (spawnData.Activity == activity && spawnData.LocationInfo != NULL
                && spawnData.LocationInfo->OnStartType == eChallengeEntityOnStartType_AlternateLocation)
            {
                alternateLocationList.push_back(index);
            }

            IPedestrian *pedestrianInterface = UCOM::QueryInterface<IPedestrian>(spawnData.Entity);
            Pedestrian *pedestrian = static_cast<Pedestrian *>(pedestrianInterface);
            if (pedestrian != NULL)
                pedestrian->GetAIStateStorage().mbProChallengeStarted = true;
        }
    }

    for (tSpawnIndexList::iterator iter = forceCullRemoveList.begin(); iter != forceCullRemoveList.end(); ++iter)
    {
        const unsigned int index = *iter;
        ReleaseSpawnData(LivingWorldSpawnTree.GetDataEntry(index), index);
    }

    for (tSpawnIndexList::iterator iter = alternateLocationList.begin(); iter != alternateLocationList.end(); ++iter)
    {
        const unsigned int index = *iter;
        tLivingWorldSpawnData &spawnData = LivingWorldSpawnTree.GetDataEntry(index);

















        XCORE_ASSERT(spawnData.Activity == activity);
        XCORE_ASSERT(spawnData.Entity != 0);
        XCORE_ASSERT(spawnData.LocationInfo != 0);
        XCORE_ASSERT(spawnData.LocationInfo->OnStartType == eChallengeEntityOnStartType_AlternateLocation);

        if (LocationManager->IsValidLocation(spawnData.LocationInfo->AlternateLocation.LocationName))
        {
            spawnData.Entity->RequestExplicitCull();
            spawnData.UseAlternateLocation = true;
            ReleaseMapData(spawnData, index);
        }
    }
}

/**
  \brief A challenge ended: its characters moved to their alternate location are culled so they
         respawn at their own location.
  \param activity  The challenge.
*/
// 0x829D6540
#line 958
void cChallengeCharacterManager::ResetAlternateLocationCharacters(const ChallengeRuntime::cActivity *activity)
{
    XCORE_ASSERT(activity != 0);

    tSpawnIndexList alternateLocationList;
    for (tCharacterTreeMap::iterator iter = CharacterTreeMap.begin(); iter != CharacterTreeMap.end(); ++iter)
    {
        unsigned int index = iter->second;
        const tLivingWorldSpawnData &spawnData = LivingWorldSpawnTree.GetDataEntry(index);
        if (spawnData.UseAlternateLocation == true && spawnData.Activity == activity)
            alternateLocationList.push_back(index);
    }

    for (tSpawnIndexList::iterator iter = alternateLocationList.begin(); iter != alternateLocationList.end(); ++iter)
    {
        const unsigned int index = *iter;
        tLivingWorldSpawnData &spawnData = LivingWorldSpawnTree.GetDataEntry(index);








        XCORE_ASSERT(spawnData.Activity == activity);

        if (spawnData.Entity != NULL)
        {
            spawnData.Entity->RequestExplicitCull();
            ReleaseMapData(spawnData, index);
        }

        spawnData.UseAlternateLocation = false;
    }
}

/**
  \brief Says whether a character may be (or stay) spawned while a challenge runs: the challenge's
         own characters by their OnStartType (not Remove; on a way point not AlternateLocation
         either), others unless the challenge disables challenge entities on start.
  \param spawnData       The character's spawn data.
  \param activeActivity  The running challenge, or NULL.
  \return                True when the character may be spawned.
*/
// 0x829B3568
#line 996
bool cChallengeCharacterManager::IsAllowedToSpawnWithCurrentChallengeState(const tLivingWorldSpawnData &spawnData, const ChallengeRuntime::cActivity *activeActivity)
{
    bool allowed = true;
    if (activeActivity != NULL)
    {
        if (spawnData.Activity == activeActivity)
        {
            if (spawnData.LocationInfo != NULL)
                return spawnData.LocationInfo->OnStartType != eChallengeEntityOnStartType_Remove;

            if (spawnData.WaypointInfo == NULL)
                return false;

            switch (spawnData.WaypointInfo->OnStartType)
            {
            case eChallengeEntityOnStartType_Remove:
            case eChallengeEntityOnStartType_AlternateLocation:
                return false;
            default:
                break;
            }
        }
        else
        {
            return activeActivity->DisableChallengeEntitiesOnStart() == false;
        }
    }

    return allowed;
}





















/**
  \brief The entity spawned for a challenge character.
  \param activity        The challenge.
  \param characterIndex  The character.
  \return                The entity, NULL when it is not in the spawn tree or not spawned.
*/
// 0x829BF860
Sk8::ILivingEntity *cChallengeCharacterManager::GetChallengeCharacter(const ChallengeRuntime::cActivity *activity, int characterIndex)
{
    tLivingWorldSpawnData treeEntry(activity, static_cast<const tGlobalSpawnCharacterInfo *>(NULL), characterIndex);
    const unsigned int index = LivingWorldSpawnTree.GetEntryIndex(treeEntry);
    if (index != 256)    // GetEntryIndex returns the tree size (256) for no entry.
        return LivingWorldSpawnTree.GetDataEntry(index).Entity;

    return NULL;
}




/**
  \brief Says whether an entity is a challenge character.
  \param pEntity  The entity.
  \return         True when it is.
*/
// 0x829C67F8
bool cChallengeCharacterManager::IsChallengeCharacter(Sk8::ILivingEntity *pEntity) const
{
    return CharacterTreeMap.find(pEntity) != CharacterTreeMap.end();
}

} // namespace Challenge
} // namespace Sk8
