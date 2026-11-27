// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cChallengeCharacterManager: spawns and culls the living world characters of challenges.
///
/// Inline members sit on their original lines (#line; PDB lines and the AttachLocationManager assert).

#ifndef CHALLENGE_CHALLENGECHARACTERMANAGER_H
#define CHALLENGE_CHALLENGECHARACTERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"
#include "EASTL/fixed_map.h"
#include "EASTL/fixed_vector.h"
#include "eventsys/runtime/hermes.h"
#include "rw/collision/aabbox.h"
#include "rw/math/vpu/vector3.h"
#include "trigger/managedocttree.h"
#include "xcore/impl/assert.h"

class cMsgAssetSimDRegLWSchema;
class cMsgLocationAdded;
class cMsgRequestCull;
class cMsgWaypointGroupAdded;
class cMsgWaypointGroupRemoved;

namespace Attrib {

class RefSpec;

} // namespace Attrib

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {
namespace Challenge {
namespace ActivityUtils {

class IActivityController;

} // namespace ActivityUtils
} // namespace Challenge

class ILivingEntity;
class cLocationManager;

namespace Challenge {

struct tGlobalSpawnCharacterInfo;
struct tSpawnLivingWorldOnWaypointInfo;

/// One living world character a challenge wants spawned: the activity, its character index, where it
/// spawns (a location's spawn info or a way point), and the entity once spawned.
struct tLivingWorldSpawnData
{
    const ChallengeRuntime::cActivity *Activity;
    int ActivityCharacterIndex;
    const tGlobalSpawnCharacterInfo *LocationInfo;
    bool UseAlternateLocation;
    const tSpawnLivingWorldOnWaypointInfo *WaypointInfo;
    bool RequestedModelLoad;
    Sk8::ILivingEntity *Entity;
    static const tLivingWorldSpawnData kInvalidLivingWorldSpawnData;

    // 0x829B14D8
#line 47
    tLivingWorldSpawnData()
    : Activity(NULL),
      ActivityCharacterIndex(-1),
      LocationInfo(NULL),
      UseAlternateLocation(false),
      WaypointInfo(NULL),
      RequestedModelLoad(false),
      Entity(NULL)
    {
    }

    // 0x829B1510
#line 59
    tLivingWorldSpawnData(const ChallengeRuntime::cActivity *activity, const tGlobalSpawnCharacterInfo *info, int index)
    : Activity(activity),
      ActivityCharacterIndex(index),
      LocationInfo(info),
      UseAlternateLocation(false),
      WaypointInfo(NULL),
      RequestedModelLoad(false),
      Entity(NULL)
    {
    }

    // 0x829B1540
#line 71
    tLivingWorldSpawnData(const ChallengeRuntime::cActivity *activity, const tSpawnLivingWorldOnWaypointInfo *info, int index)
    : Activity(activity), ActivityCharacterIndex(index), LocationInfo(NULL), UseAlternateLocation(false), WaypointInfo(info),
      RequestedModelLoad(false), Entity(NULL) {}

    // 0x829B1570
#line 74
    bool operator==(const tLivingWorldSpawnData &other) const { return Activity == other.Activity && ActivityCharacterIndex == other.ActivityCharacterIndex; }
    // 0x829B15B0
#line 75
    bool operator!=(const tLivingWorldSpawnData &other) const { return !(*this == other); }
#line 111
};

/// Spawns the living world characters that challenges place in the world (at locations or on way points)
/// when the player comes near them: keeps their spawn data in an oct tree tested against the player each
/// frame, tracks the spawned entities and their recipes, and culls them when challenges change.
class cChallengeCharacterManager
{
    typedef Sk8::cManagedOctTree<tLivingWorldSpawnData,256> cLivingWorldSpawnTree;
public:
    enum
    {
        kMaxTrackedPedestrians = 64,
    };

    typedef eastl::fixed_map<Sk8::ILivingEntity *,unsigned int,64,1,eastl::less<Sk8::ILivingEntity *>,eastl::allocator> tCharacterTreeMap;
    typedef eastl::fixed_map<unsigned __int64,unsigned int,64,1,eastl::less<unsigned __int64>,eastl::allocator> tWaypointGUIDMap;
    typedef eastl::fixed_multimap<assman::cAssetID,unsigned int,64,1,eastl::less<assman::cAssetID> > tRecipeTreeMap;
    typedef eastl::pair<eastl::rbtree_iterator<eastl::pair<assman::cAssetID const ,unsigned int>,eastl::pair<assman::cAssetID const ,unsigned int> *,eastl::pair<assman::cAssetID const ,unsigned int> &>,eastl::rbtree_iterator<eastl::pair<assman::cAssetID const ,unsigned int>,eastl::pair<assman::cAssetID const ,unsigned int> *,eastl::pair<assman::cAssetID const ,unsigned int> &> > tRecipeTreeFindResult;
private:
    Hermes::SmartHandle RequestCullHandler;
    Hermes::SmartHandle LocationAddedHandler;
    Hermes::SmartHandle WaypointGroupAddedHandler;
    Hermes::SmartHandle WaypointGroupRemovedHandler;
    Hermes::SmartHandle DRegLWSchemaHandle;
    Sk8::cLocationManager *LocationManager;
    Sk8::cManagedOctTree<tLivingWorldSpawnData,256> LivingWorldSpawnTree;
    eastl::fixed_vector<tLivingWorldSpawnData,256,1,eastl::allocator> LivingWorldSpawnPendingLocation;
    bool UpdatePendingSpawnsNextFrame;
    eastl::fixed_vector<unsigned int,256,1,eastl::allocator> PreviousCollisionIndicies;
    eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> AllLivingWorldActivities;
    eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> LivingWorldActivitiesPassedPrereq;
    eastl::fixed_map<Sk8::ILivingEntity *,unsigned int,64,1,eastl::less<Sk8::ILivingEntity *>,eastl::allocator> CharacterTreeMap;
    eastl::fixed_map<unsigned __int64,unsigned int,64,1,eastl::less<unsigned __int64>,eastl::allocator> WaypointGUIDMap;
    eastl::fixed_multimap<assman::cAssetID,unsigned int,64,1,eastl::less<assman::cAssetID> > RecipeTreeMap;
    ActivityUtils::IActivityController &ActivityController;
    bool Initialized;
    bool GameLoaded;

public:
    cChallengeCharacterManager(ActivityUtils::IActivityController &activityController);

    virtual ~cChallengeCharacterManager();

    // 0x829B15F8
#line 112
    void AttachLocationManager(Sk8::cLocationManager &locationManager) { XCORE_ASSERT(this->LocationManager == 0); LocationManager = &locationManager; }
    // 0x829B1670
#line 113
    void ClearLocationManager() { LocationManager = NULL; }
#line 161

    void Init(eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &livingWorldSpawnVector, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &worldBBox);

    void DeInit();

    void GameLoad();

    void GameUnload();

private:
    void Reset();

public:
    void Update();

    void PerformBBoxTests();

    void SpotTestCharactersAgainstLocalPlayer();

    void SpotTestCharactersAgainstPoint(const rw::math::vpu::Vector3 &location);

    void TestBBoxAgainstTree(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox);

    Sk8::ILivingEntity *GetChallengeCharacter(const ChallengeRuntime::cActivity *activity, int characterIndex);

    bool IsChallengeCharacter(Sk8::ILivingEntity *pEntity) const;

    void ReevaluateLivingWorldBBoxes();

    void AddActivityToPassedList(ChallengeRuntime::cActivity *activity);

    static void GenerateLivingWorldSpawnActivityBBox(const Attrib::RefSpec &entityInfo, const rw::math::vpu::Vector3 &location, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox);

private:
    void AddActivityEntries(const ChallengeRuntime::cActivity *activity);

public:
    void ForceCullChallengeSpawnedLivingWorld(const ChallengeRuntime::cActivity *activity);

    void ResetAlternateLocationCharacters(const ChallengeRuntime::cActivity *activity);

    void ReleaseSpawnData(tLivingWorldSpawnData &spawnData, unsigned int index);

    void ReleaseModelData(tLivingWorldSpawnData &spawnData);

    void ReleaseMapData(tLivingWorldSpawnData &spawnData, unsigned int index);

private:
    void AddLivingWorldSpawnDataToTree(const tLivingWorldSpawnData &data);

public:
    void ReceiveRequestCullMessage(const cMsgRequestCull &msg);

private:
    void DebugDrawBBoxes();

    void UpdatePendingBBoxCreation();

    bool IsAllowedToSpawnWithCurrentChallengeState(const tLivingWorldSpawnData &spawnData, const ChallengeRuntime::cActivity *activeActivity);

public:
    void ReceiveLocationAddedMessage(const cMsgLocationAdded &msg);

    void ReceiveWaypointGroupAddedMessage(const cMsgWaypointGroupAdded &msg);

    void ReceiveWaypointGroupRemovedMessage(const cMsgWaypointGroupRemoved &msg);

    void ReceiveDRegLWSchemaMsg(const cMsgAssetSimDRegLWSchema &msg);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_CHALLENGECHARACTERMANAGER_H
