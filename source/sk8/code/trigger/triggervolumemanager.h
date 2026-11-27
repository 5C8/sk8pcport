// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The trigger volume manager: the trigger volumes of the loaded world and the groups that test them.

#ifndef TRIGGER_TRIGGERVOLUMEMANAGER_H
#define TRIGGER_TRIGGERVOLUMEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_map.h"
#include "EASTL/fixed_vector.h"
#include "rw/collision/aabbox.h"
#include "xcore/impl/assert.h"

namespace assman {

class cAssetID;

} // namespace assman

namespace pegasus {

struct tTriggerInstance;

} // namespace pegasus

namespace Sk8 {

class cTriggerVolumeGroup;
class cTriggerVolumeTemporaryGroup;

} // namespace Sk8

namespace rw {
namespace collision {

class Volume;

} // namespace collision
} // namespace rw

namespace Sk8 {

/// Owner of the trigger volumes of the loaded world (8448 bytes): adds and removes the trigger
/// instances of the world assets, maps local asset IDs to them, and keeps the standard groups
/// (challenge, stairs, camera) and the temporary groups created at run time that test them.
class cTriggerVolumeManager
{
public:
    /// Whether a group sends messages for its volumes or is only queried.
    enum eTriggerVolumeGroupType
    {
        eTriggerVolumeGroupType_Message = 0,
        eTriggerVolumeGroupType_Query = 1,
    };

    /// The standard groups every manager creates.
    enum eTriggerVolumeStandardGroup
    {
        eTriggerVolumeStandardGroup_Challenge = 0,
        eTriggerVolumeStandardGroup_Stairs = 1,
        eTriggerVolumeStandardGroup_Camera = 2,
        eTriggerVolumeStandardGroup_Count = 3,
    };

    typedef eastl::fixed_vector<cTriggerVolumeTemporaryGroup *,16,1,eastl::allocator> tTemporaryTriggerGroupList;
    typedef eastl::fixed_map<unsigned __int64,pegasus::tTriggerInstance const *,256,1,eastl::less<unsigned __int64>,eastl::allocator> tLocalToInstanceMap;
    /// Name and type of a standard group.
    struct tTriggerGroupDefinition
    {
        const char *Name;
        cTriggerVolumeManager::eTriggerVolumeGroupType Type;
    };

private:
    eastl::fixed_vector<cTriggerVolumeTemporaryGroup *,16,1,eastl::allocator> TemporaryTriggerGroupList;
    eastl::fixed_map<unsigned __int64,pegasus::tTriggerInstance const *,256,1,eastl::less<unsigned __int64>,eastl::allocator> LocalToInstanceMap;
    cTriggerVolumeGroup *StandardTriggerGroups[3];
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> WorldBBox;
    rw::collision::Volume *CollisionDebugVolume;
    static cTriggerVolumeManager::tTriggerGroupDefinition StandardGroupDefinitions[3];

public:
    cTriggerVolumeManager();

    virtual ~cTriggerVolumeManager();

    void Init();

    void DeInit();

    void AddTriggerVolume(const pegasus::tTriggerInstance *instance);

    void RemoveTriggerVolume(const pegasus::tTriggerInstance *instance);

    void Update(float dT);

    const cTriggerVolumeGroup &GetStandardTriggerGroup(cTriggerVolumeManager::eTriggerVolumeStandardGroup groupType) const;

    cTriggerVolumeTemporaryGroup *CreateTemporaryGroup(const char *groupName);

    void DestroyTemporaryGroup(cTriggerVolumeTemporaryGroup *tempGroup);

    void AddTriggerVolumeToGroup(cTriggerVolumeTemporaryGroup *tempGroup, const pegasus::tTriggerInstance *instance);

    void AddTriggerVolumeToGroup(cTriggerVolumeTemporaryGroup *tempGroup, float volumeID);

    void RemoveTriggerVolumeFromGroup(cTriggerVolumeTemporaryGroup *tempGroup, const pegasus::tTriggerInstance *instance);

    void RemoveTriggerVolumeFromGroup(cTriggerVolumeTemporaryGroup *tempGroup, float volumeID);

    void ResetTriggerVolumeCollisionState(const pegasus::tTriggerInstance *instance);

    void ResetTriggerVolumeCollisionState(float volumeID);

    // 0x83090480
    unsigned int GetNumTemoraryGroups() const
    {
        return TemporaryTriggerGroupList.size();
    }

    // 0x830904A0 (the assert reports line 96 of the original header)
#line 94
    cTriggerVolumeTemporaryGroup *GetTemporaryGroup(unsigned int index)
    {
        XCORE_ASSERT(index < this->TemporaryTriggerGroupList.size());
        return TemporaryTriggerGroupList[index];
    }

    const pegasus::tTriggerInstance *GetTriggerInstance(assman::cAssetID assetID) const;

    const pegasus::tTriggerInstance *GetTriggerInstance(float volumeID) const;

    const pegasus::tTriggerInstance *GetTriggerInstanceFromLocalAssetID(assman::cAssetID assetID) const;

    const pegasus::tTriggerInstance *GetTriggerInstanceFromFullPathAssetID(assman::cAssetID assetID) const;

    static cTriggerVolumeGroup *CreateTriggerVolumeGroup(const cTriggerVolumeManager::tTriggerGroupDefinition &definition);
};

} // namespace Sk8

#endif // TRIGGER_TRIGGERVOLUMEMANAGER_H
