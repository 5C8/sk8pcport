// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CensusMan, the living world census: spawns and culls pedestrians, ped groups, vehicles and props around the camera.

#ifndef LIVINGWORLD_CENSUSMAN_H
#define LIVINGWORLD_CENSUSMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "populationcriteria.h"
#include "EASTL/fixed_hash_map.h"
#include "EASTL/fixed_list.h"
#include "EASTL/hash_map.h"
#include "EASTL/vector.h"
#include "entity/SkaterManager.h"
#include "eventsys/runtime/hermes.h"
#include "generated/attribsys/classes/debugmanager.h"
#include "generated/attribsys/classes/livingworld_census.h"
#include "generated/attribsys/classes/livingworld_entities.h"

namespace Sk8 {

class Actor;
class ILivingEntity;
class PedGroup;
class Pedestrian;
class Prop;
class Vehicle;
struct tPedestrianAnimConstructInfo;

} // namespace Sk8

class cMsgWorldPainter_KeyChange;

namespace Sk8 {
namespace LivingWorld {

struct tLWCensusEntry;

/// The living world census: from the census attributes and the world painter keys it keeps the number of
/// pedestrians, ped groups, vehicles and props near the camera at their targets (EvaluateCensus spawns,
/// EvaluativeCull removes), creating entities through per-type callbacks; a skater observer, so it knows when
/// the first skater exists.
class CensusMan : private Sk8::ISkaterObserver
{
    friend class Manager;   // Manager::Reset culls through EvaluativeCull and clamps the entity counts
    typedef Sk8::ILivingEntity *(*tEntityCreateCallBack)(char *, unsigned __int64, unsigned __int64, const Sk8::tPedestrianAnimConstructInfo *);
    typedef eastl::hash_map<unsigned __int64,Sk8::ILivingEntity * (__cdecl*)(char *,unsigned __int64,unsigned __int64,Sk8::tPedestrianAnimConstructInfo const *),eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,eastl::allocator,0> tEntityCreateCallBackMap;
    Hermes::SmartHandle WorldPainterMessageHandler;
    eastl::hash_map<unsigned __int64,Sk8::ILivingEntity * (__cdecl*)(char *,unsigned __int64,unsigned __int64,Sk8::tPedestrianAnimConstructInfo const *),eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,eastl::allocator,0> mCallBackMap;
    eastl::vector<tCensusControlNode *,eastl::allocator> mControlNodes;
    tPopulationCriteria mPopulationCriteria;
    Attrib::Gen::debugmanager mDebugAttribs;
    Attrib::Gen::livingworld_census mCensusAttribs;
    Attrib::Gen::livingworld_entities mPedestriansEntityAttribs;
    Attrib::Gen::livingworld_entities mPedGroupsEntityAttribs;
    Attrib::Gen::livingworld_entities mVehiclesEntityAttribs;
    Attrib::Gen::livingworld_entities mPropEntityAttribs;
    float mFEPedestrianSliderSetting;
    float mFEVehicleSliderSetting;
    int mNumPedestrians;
    int mNumPedGroups;
    int mNumVehicles;
    int mNumProps;
    int mMinVehicleSpawnTarget;
    int mFRAMESAVER_MaxVehicles;
    int mFRAMESAVER_MaxPedestrians;
    int mPedestrianForceSpawnReserve;
    int mNumFramesToMaintainReserve;
    bool mInitialSpawn;
    bool mFirstActorCreated;
    bool mAllowLivingWorld;
    bool mbEnableSpawner;
    bool mbHasSampledFEToggleSettings;

public:
    CensusMan();

    virtual ~CensusMan();

    void Init();

    void DeInit();

    void Reset();

    // 0x82AC8D08
    bool GetInitialSpawn() const
    {
        return mInitialSpawn;
    }

    // 0x82AC8D18
    void SetInitialSpawn(bool nextSpawnIsInitial)
    {
        mInitialSpawn = nextSpawnIsInitial;
    }

    void Update(const rw::math::vpu::Vector3 &cameraPosition);

    void EvaluateCensus(const rw::math::vpu::Vector3 &position);

    void EvaluateCensus();

    static Sk8::ILivingEntity *CreateLivingEntity(eBaseEntityType type, unsigned __int64 entityKey, unsigned __int64 modelKey, const Sk8::tPedestrianAnimConstructInfo &pedAnimInfo);

    static Sk8::ILivingEntity *SpawnByType(eBaseEntityType type, unsigned __int64 entityKey, const rw::math::vpu::Matrix44Affine &spawnTransform, bool bInitialSpawn, bool bAllowCull, bool bForceSpawn, bool bAllowWorldCollisions);

    static Sk8::ILivingEntity *SpawnByType(eBaseEntityType type, unsigned __int64 entityKey, const rw::math::vpu::Vector3 &spawnPos, bool bInitialSpawn, bool bAllowCull, bool bForceSpawn, bool bAllowWorldCollisions);

    void ClearPoint(rw::math::vpu::Vector3 position);

    // 0x829B2E18
    void EnableCensusSpawner(bool bEnabled)
    {
        mbEnableSpawner = bEnabled;
    }

    // 0x82AC8D28
    bool AllowLivingWorldSpawn() const
    {
        return mAllowLivingWorld;
    }

    void ReserveForceSpawnSlots(unsigned int numSlotsToReserve);

    void IncrementFrameSaverTargets();

    void DecrementFrameSaverTargets();

    // 0x82AC8D38
    int GetFrameSaverPedTarget() const
    {
        return mFRAMESAVER_MaxPedestrians;
    }

    // 0x82AC8D48
    int GetFrameSaverVehicleTarget() const
    {
        return mFRAMESAVER_MaxVehicles;
    }

    void WorldPainterKeyChangeMessageHandler(const cMsgWorldPainter_KeyChange &msg);

private:
    void InitCallBackMap();

    // 0x82AF9BC0
    virtual void OnSkaterCreated(const Sk8::Actor *actor)
    {
        mFirstActorCreated = true;
    }

    // 0x82AF9BD0
    virtual void OnSkaterDestroyed(const Sk8::Actor *actor)
    {
    }

    // 0x82AF9BD8
    virtual void OnLocalSkaterChanged(const Sk8::Actor *actor)
    {
    }

    bool IsSimWaypoint(unsigned __int64 key);

    static void AddToManager(Sk8::Prop &prop);

    static void AddToManager(Sk8::PedGroup &group);

    static void AddToManager(Sk8::Pedestrian &ped);

    static void AddToManager(Sk8::Vehicle &vehicle);

    static void FreeEntityMemory(Sk8::ILivingEntity *pEntity);

    void AddControlNode(tCensusControlNode *pNode);

    void AddHardCodedSpawnControlPoints();

    tPopulationCriteria &GetPopulationCriteria();

    void GetPointCensusInfo(eBaseEntityType type, const rw::math::vpu::Vector3 &position, tLWCensusEntry &result, unsigned __int64 &categoryGroupKey);

    bool GetCensusTargetInfo(const rw::math::vpu::Vector3 &pos, eBaseEntityType type, unsigned int numEntities, unsigned __int64 &targetKey);

    void EvaluativePropDrivenSpawnByType(eBaseEntityType type, int &numEntities, rw::math::vpu::VecFloat innerSpawnRadius, rw::math::vpu::VecFloat outerSpawnRadius, const rw::math::vpu::Vector3 *cameraPositionList, unsigned int numPositions, bool bInitialSpawn);

    void EvaluativeSpawnByType(eBaseEntityType type, int &numEntities, rw::math::vpu::VecFloat innerSpawnRadius, rw::math::vpu::VecFloat outerSpawnRadius, const rw::math::vpu::Vector3 *cameraPositionList, unsigned int numPositions, bool bInitialSpawn);

    void EvaluativeCull(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &list, eastl::fixed_hash_map<unsigned int,Sk8::Pedestrian *,60,61,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator> &map, int &numEntities, rw::math::vpu::VecFloat cullRadius, bool bCullOutsideRadius);

    void EvaluativeCull(eastl::fixed_list<Sk8::ILivingEntity *,340,0,eastl::allocator> &list, eastl::fixed_hash_map<unsigned int,Sk8::ILivingEntity *,340,341,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator> &map, int &numEntities, rw::math::vpu::VecFloat cullRadius, bool bCullOutsideRadius);

    bool EvaluativeCullOneEntity(Sk8::ILivingEntity *pEntity, int &numEntities, rw::math::vpu::VecFloat cullRadius, bool bCullOutsideRadius);

    void NotifyManagerAboutCulls(eastl::fixed_list<Sk8::ILivingEntity *,340,0,eastl::allocator> &list) const;

    void NotifyManagerAboutCulls(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &list) const;
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_CENSUSMAN_H
