// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cTriggerVolumeManager: the trigger volumes of the loaded world, the standard and temporary groups
/// that test them, and their debug drawing.
#include "triggervolumemanager.h"

#include "triggervolumedebugmenu.h"
#include "triggervolumemessagegroup.h"
#include "triggervolumetemporarygroup.h"
#include "triggervolumeutils.h"
#include "assets/gameassetmanager.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "physics/physicsutility.h"
#include "rw/collision/capsule.h"
#include "scaffold/core/confman/consolevarman.h"
#include "sim/sim.h"

namespace Sk8 {

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;
typedef SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > > TheSimulation;
typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > TheDebugOverlay;

cTriggerVolumeManager::tTriggerGroupDefinition cTriggerVolumeManager::StandardGroupDefinitions[3] = { { "Challenge", cTriggerVolumeManager::eTriggerVolumeGroupType_Message }, { "Stairs", cTriggerVolumeManager::eTriggerVolumeGroupType_Query }, { "Camera", cTriggerVolumeManager::eTriggerVolumeGroupType_Query } };
// The PDB puts the first three of these on line 13 and the fourth on line 17.
static cVarBoolRef kShowChallengeTriggerVolumes("Challenge_TriggerVolumes_Challenge", "kShowChallengeTriggerVolumes", "Show Challenge Trigger Volumes", false, NULL);
static cVarBoolRef kShowStairsTriggerVolumes("Challenge_TriggerVolumes_Stairs", "kShowStairsTriggerVolumes", "Show Stairs Trigger Volumes", false, NULL);
static cVarBoolRef kShowCameraTriggerVolumes("Challenge_TriggerVolumes_Camera", "kShowCameraTriggerVolumes", "Show Camera Trigger Volumes", false, NULL);
static cVarBoolRef kShowCharacterTriggerVolume("Challenge_TriggerVolumes_", "kShowCharacterTriggerVolume", "Show Character Trigger Box", false, NULL);

// 0x83095460
cTriggerVolumeManager::cTriggerVolumeManager()
#line 31
{
    CollisionDebugVolume = NULL;

    for (int group = 0; group < eTriggerVolumeStandardGroup_Count; ++group)
        StandardTriggerGroups[group] = NULL;
}

/**
  \brief DeInit must have run (it frees the debug volume and the standard groups).
*/
// 0x830943D8
cTriggerVolumeManager::~cTriggerVolumeManager()
#line 39
{
    XCORE_ASSERT(this->CollisionDebugVolume == 0);
}

/**
  \brief Creates the standard groups over the world's bounding box (a box 1000 units around the
         origin when the world has none) and the capsule used to draw the characters' trigger
         volumes.
*/
// 0x83095BB0
void cTriggerVolumeManager::Init()
#line 45
{
    WorldBBox = TheGameAssetManager::Get().GetWorldBBox();

    if (WorldBBox.Min() == rw::math::vpu::GetVector3_Zero() && WorldBBox.Max() == rw::math::vpu::GetVector3_Zero())
    {
        WorldBBox = AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy>(rw::math::vpu::Vector3(-1.0f, -1.0f, -1.0f), rw::math::vpu::Vector3(1.0f, 1.0f, 1.0f));
        WorldBBox = WorldBBox.Scale(1000.0f);
    }

    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge);

    for (int group = 0; group < eTriggerVolumeStandardGroup_Count; ++group)
    {
        StandardTriggerGroups[group] = CreateTriggerVolumeGroup(StandardGroupDefinitions[group]);
        StandardTriggerGroups[group]->Init(WorldBBox, allocator);
    }

    LocalToInstanceMap.clear();
    CollisionDebugVolume = Physics::PhysicsUtility::CreateCollisionCapsule(allocator, 1.0f, 1.0f);
}

/**
  \brief Frees the debug volume and the standard groups. Every temporary group must have been
         destroyed.
*/
// 0x83093828
void cTriggerVolumeManager::DeInit()
#line 70
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge);

    allocator.Free(CollisionDebugVolume);
    CollisionDebugVolume = NULL;

    for (int group = 0; group < eTriggerVolumeStandardGroup_Count; ++group)
    {
        StandardTriggerGroups[group]->DeInit(allocator);
        delete StandardTriggerGroups[group];
        StandardTriggerGroups[group] = NULL;
    }

    LocalToInstanceMap.clear();
#line 87
    XCORE_ASSERT(this->TemporaryTriggerGroupList.size() == 0);
}

/**
  \brief Adds a trigger volume of the world to the standard group of its type, and maps its local
         GUID to it.
  \param instance  The volume (not NULL).
*/
// 0x83097C38
void cTriggerVolumeManager::AddTriggerVolume(const pegasus::tTriggerInstance *instance)
#line 101
{
    XCORE_ASSERT(instance != 0);

    eTriggerVolumeStandardGroup group;

    switch (instance->m_TriggerType)
    {
    case pegasus::eTriggerInstanceType_Stairs:
        group = eTriggerVolumeStandardGroup_Stairs;
        break;

    case pegasus::eTriggerInstanceType_Camera:
        group = eTriggerVolumeStandardGroup_Camera;
        break;

    default:
        group = eTriggerVolumeStandardGroup_Challenge;
        break;
    }

#line 129
    XCORE_ASSERT(this->StandardTriggerGroups[ group ] != 0);
    StandardTriggerGroups[group]->Insert(instance);
    LocalToInstanceMap[instance->m_uiGuidLocal] = instance;
}

/**
  \brief Removes a trigger volume from every standard group and from the local GUID map.
  \param instance  The volume (not NULL).
*/
// 0x830939B8
void cTriggerVolumeManager::RemoveTriggerVolume(const pegasus::tTriggerInstance *instance)
#line 137
{
    XCORE_ASSERT(instance != 0);

    for (int i = 0; i < eTriggerVolumeStandardGroup_Count; ++i)
    {
#line 142
        XCORE_ASSERT(this->StandardTriggerGroups[ i ] != 0);
        StandardTriggerGroups[i]->Remove(instance);
    }

    LocalToInstanceMap.erase(instance->m_uiGuidLocal);
}

// 0x8308F930
const cTriggerVolumeGroup &cTriggerVolumeManager::GetStandardTriggerGroup(cTriggerVolumeManager::eTriggerVolumeStandardGroup groupType) const
#line 150
{
    XCORE_ASSERT(groupType < eTriggerVolumeStandardGroup_Count);
    XCORE_ASSERT(this->StandardTriggerGroups[ groupType ] != 0);
    return *StandardTriggerGroups[groupType];
}

/**
  \brief Finds a trigger volume of the standard groups by its GUID, as scripts pass it.
  \param volumeID  The GUID or the local GUID of the volume.
  \return          The volume, or NULL.
*/
// 0x830919D8
const pegasus::tTriggerInstance *cTriggerVolumeManager::GetTriggerInstance(float volumeID) const
#line 157
{
    const pegasus::tTriggerInstance *instance;

    for (int i = 0; i < eTriggerVolumeStandardGroup_Count; ++i)
    {
#line 160
        XCORE_ASSERT(this->StandardTriggerGroups[ i ] != 0);
        instance = StandardTriggerGroups[i]->GetTriggerVolumeFromID(volumeID);

        if (instance != NULL)
            break;
    }

    return instance;
}

/**
  \brief Finds a trigger volume by asset ID.
  \param assetID  The asset ID.
  \return         NULL when assetID is no local GUID of the map; otherwise the volume the asset
                  manager registered under assetID as a full path asset ID.
*/
// 0x83093AB8
const pegasus::tTriggerInstance *cTriggerVolumeManager::GetTriggerInstance(assman::cAssetID assetID) const
#line 173
{
    const pegasus::tTriggerInstance *instance = GetTriggerInstanceFromLocalAssetID(assetID);

    // The local GUID lookup only gates the full path lookup (the binary does this).
    if (instance != NULL)
        instance = GetTriggerInstanceFromFullPathAssetID(assetID);

    return instance;
}

/**
  \brief Finds a trigger volume by its local GUID.
  \param assetID  The local GUID.
  \return         The volume, or NULL.
*/
// 0x83092E50
const pegasus::tTriggerInstance *cTriggerVolumeManager::GetTriggerInstanceFromLocalAssetID(assman::cAssetID assetID) const
#line 185
{
    tLocalToInstanceMap::const_iterator it = LocalToInstanceMap.find(assetID);

    if (it != LocalToInstanceMap.end())
        return it->second;

    return NULL;
}

// 0x83091A70
const pegasus::tTriggerInstance *cTriggerVolumeManager::GetTriggerInstanceFromFullPathAssetID(assman::cAssetID assetID) const
#line 198
{
    return TheGameAssetManager::Get().GetRegistryObject<pegasus::tTriggerInstance>(assetID);
}

/**
  \brief Updates the standard groups and draws the groups and the characters' trigger volumes
         whose console variables are on (standard groups green, red and purple, temporary groups
         green, all half transparent).
  \param dT  Frame time (unused).
*/
// 0x83094478
void cTriggerVolumeManager::Update(float dT)
#line 204
{
    PROFILE_FUNCTION();
    Debug::DebugOverlayScope scope(this, Debug::DebugOverlayScope::ET_Default);

    for (int i = 0; i < eTriggerVolumeStandardGroup_Count; ++i)
    {
#line 211
        XCORE_ASSERT(this->StandardTriggerGroups[ i ] != 0);
        StandardTriggerGroups[i]->Update();
    }

    Debug::DebugOverlay &debugOverlay = TheDebugOverlay::Get();

    xcore::tRGBA debugColour = xcore::tRGBA::kGreen;
    debugColour.Alpha() = 0.5f;

    // The binary reports line 228 for each of the three standard group asserts.
    if (kShowChallengeTriggerVolumes)
    {
#line 228
        XCORE_ASSERT(this->StandardTriggerGroups[ eTriggerVolumeStandardGroup_Challenge ] != 0);
        StandardTriggerGroups[eTriggerVolumeStandardGroup_Challenge]->DebugDraw(debugOverlay, debugColour);
    }

    debugColour = xcore::tRGBA::kRed;
    debugColour.Alpha() = 0.5f;

    if (kShowStairsTriggerVolumes)
    {
#line 228
        XCORE_ASSERT(this->StandardTriggerGroups[ eTriggerVolumeStandardGroup_Stairs ] != 0);
        StandardTriggerGroups[eTriggerVolumeStandardGroup_Stairs]->DebugDraw(debugOverlay, debugColour);
    }

    debugColour = xcore::tRGBA::kPurple;
    debugColour.Alpha() = 0.5f;

    if (kShowCameraTriggerVolumes)
    {
#line 228
        XCORE_ASSERT(this->StandardTriggerGroups[ eTriggerVolumeStandardGroup_Camera ] != 0);
        StandardTriggerGroups[eTriggerVolumeStandardGroup_Camera]->DebugDraw(debugOverlay, debugColour);
    }

    for (tTemporaryTriggerGroupList::iterator it = TemporaryTriggerGroupList.begin(); it != TemporaryTriggerGroupList.end(); ++it)
    {
        cTriggerVolumeTemporaryGroup *group = *it;

        debugColour = xcore::tRGBA::kGreen;
        debugColour.Alpha() = 0.5f;

        if (group->IsRenderDebug())
            group->DebugDraw(debugOverlay, debugColour);
    }

    if (kShowCharacterTriggerVolume)
    {
        const SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
        unsigned int skaterCount = skaterManager.GetCount();

        // Each simulated character's trigger test volume, in the colour of the last group drawn.
        for (unsigned int i = 0; i < skaterCount; ++i)
        {
            const Actor *actor = skaterManager.GetActor(i);

            if (actor->GetFlags() & FLAG_Simulation)
            {
                rw::math::vpu::Matrix44Affine mtx = rw::math::vpu::GetMatrix44Affine_Identity();

#line 257
                XCORE_ASSERT(this->CollisionDebugVolume != 0);
                TriggerVolumeUtils::GenerateActorVolume(actor, *CollisionDebugVolume, mtx);
                debugOverlay.DrawPhysicsVolume(mtx, *CollisionDebugVolume, debugColour, debugColour, 1);
            }
        }
    }
}

/**
  \brief Creates a standard group.
  \param definition  Its name and type.
  \return            A message group or a query group (cTriggerVolumeGroup).
*/
// 0x830955A0
cTriggerVolumeGroup *cTriggerVolumeManager::CreateTriggerVolumeGroup(const cTriggerVolumeManager::tTriggerGroupDefinition &definition)
#line 269
{
    switch (definition.Type)
    {
    case eTriggerVolumeGroupType_Message:
        return new (kMemCategory_Challenge, "Challenge Message Group", 1) cTriggerVolumeMessageGroup();

    default:
        return new (kMemCategory_Challenge, "Challenge Query Group", 1) cTriggerVolumeGroup();
    }
}

/**
  \brief Creates a temporary group over the world's bounding box.
  \param groupName  Name of the group (for its debug render console variable).
  \return           The group; DestroyTemporaryGroup frees it.
*/
// 0x83095E40
cTriggerVolumeTemporaryGroup *cTriggerVolumeManager::CreateTemporaryGroup(const char *groupName)
#line 288
{
    cTriggerVolumeTemporaryGroup *group = new (kMemCategory_Challenge, "Challenge Temporary Group", 1) cTriggerVolumeTemporaryGroup(groupName);

    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge);

    group->Init(WorldBBox, allocator);
    TemporaryTriggerGroupList.push_back(group);
    return group;
}

/**
  \brief Destroys a temporary group CreateTemporaryGroup made.
  \param tempGroup  The group.
*/
// 0x83094AB0
void cTriggerVolumeManager::DestroyTemporaryGroup(cTriggerVolumeTemporaryGroup *tempGroup)
#line 301
{
    tTemporaryTriggerGroupList::iterator it = eastl::find(TemporaryTriggerGroupList.begin(), TemporaryTriggerGroupList.end(), tempGroup);

#line 304
    XCORE_ASSERT(it != this->TemporaryTriggerGroupList.end());
    TemporaryTriggerGroupList.erase(it);
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge);

    tempGroup->DeInit(allocator);
    delete tempGroup;
}

/**
  \brief Adds a trigger volume of the standard groups to a temporary group.
  \param tempGroup  The group.
  \param volumeID   The GUID or local GUID of the volume; nothing happens if no volume has it.
*/
// 0x83091AF8
void cTriggerVolumeManager::AddTriggerVolumeToGroup(cTriggerVolumeTemporaryGroup *tempGroup, float volumeID)
#line 316
{
    AddTriggerVolumeToGroup(tempGroup, GetTriggerInstance(volumeID));
}

// 0x8308F9B8
void cTriggerVolumeManager::AddTriggerVolumeToGroup(cTriggerVolumeTemporaryGroup *tempGroup, const pegasus::tTriggerInstance *instance)
#line 322
{
    if (instance != NULL)
        tempGroup->Insert(instance);
}

/**
  \brief Removes a trigger volume from a temporary group.
  \param tempGroup  The group.
  \param volumeID   The GUID or local GUID of the volume; nothing happens if the group has none.
*/
// 0x83091B58
void cTriggerVolumeManager::RemoveTriggerVolumeFromGroup(cTriggerVolumeTemporaryGroup *tempGroup, float volumeID)
#line 331
{
    RemoveTriggerVolumeFromGroup(tempGroup, tempGroup->GetTriggerVolumeFromID(volumeID));
}

// 0x8308F9E8
void cTriggerVolumeManager::RemoveTriggerVolumeFromGroup(cTriggerVolumeTemporaryGroup *tempGroup, const pegasus::tTriggerInstance *instance)
#line 337
{
    if (instance != NULL)
        tempGroup->Remove(instance);
}

/**
  \brief Resets the collision state of a trigger volume of the standard groups in every group.
  \param volumeID  The GUID or local GUID of the volume.
*/
// 0x83091BC0
void cTriggerVolumeManager::ResetTriggerVolumeCollisionState(float volumeID)
#line 346
{
    const pegasus::tTriggerInstance *instance = GetTriggerInstance(volumeID);

    if (instance != NULL)
        ResetTriggerVolumeCollisionState(instance);
}

/**
  \brief Resets a trigger volume's collision state in every standard and temporary group, so
         that the message groups report it as entered again.
  \param instance  The volume; nothing happens if it is NULL.
*/
// 0x83090560
void cTriggerVolumeManager::ResetTriggerVolumeCollisionState(const pegasus::tTriggerInstance *instance)
#line 355
{
    if (instance != NULL)
    {
        for (int i = 0; i < eTriggerVolumeStandardGroup_Count; ++i)
        {
#line 360
            XCORE_ASSERT(this->StandardTriggerGroups[ i ] != 0);
            StandardTriggerGroups[i]->ResetTriggerVolumeState(instance);
        }

        for (tTemporaryTriggerGroupList::iterator it = TemporaryTriggerGroupList.begin(); it != TemporaryTriggerGroupList.end(); ++it)
        {
            cTriggerVolumeTemporaryGroup *group = *it;
#line 367
            XCORE_ASSERT(group != 0);
            group->ResetTriggerVolumeState(instance);
        }
    }
}

} // namespace Sk8
