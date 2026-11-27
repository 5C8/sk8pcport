// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cTriggerVolumeGroup: a group of trigger volumes kept in an octree (cTriggerVolumeTree).
#include "triggervolumegroup.h"

#include "triggervolumeutils.h"
#include "pegasus/raindata.h"

namespace Sk8 {

// 0x8308F8F0
void cTriggerVolumeGroup::Init(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &boundingBox, rw::IResourceAllocator &allocator)
{
    TriggerVolumeTree.Init(boundingBox, allocator);
}

// 0x8308F910
void cTriggerVolumeGroup::DeInit(rw::IResourceAllocator &allocator)
{
    TriggerVolumeTree.DeInit(allocator);
}

/**
  \brief Adds a trigger volume, under its bounding box.
  \param instance  The volume (not NULL).
  \return          Its index in the tree.
*/
// 0x830917F0
unsigned int cTriggerVolumeGroup::Insert(const pegasus::tTriggerInstance *instance)
#line 22
{
    XCORE_ASSERT(instance != 0);
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox(rw::math::vpu::Vector3(instance->m_BBox.m_Min), rw::math::vpu::Vector3(instance->m_BBox.m_Max));
    return TriggerVolumeTree.Insert(instance, bbox);
}

// 0x83096948
unsigned int cTriggerVolumeGroup::Remove(const pegasus::tTriggerInstance *instance)
#line 30
{
    XCORE_ASSERT(instance != 0);
    return TriggerVolumeTree.Remove(instance);
}

/**
  \brief Removes a trigger volume, and its index from one previous collision result.
  \param instance               The volume (not NULL).
  \param previousCollidingData  The previous result.
  \param removedFromPrevious    Receives whether the result had the volume; may be NULL.
  \return                       The volume's index, or 256 if the group does not have it.
*/
// 0x830969C8
unsigned int cTriggerVolumeGroup::Remove(const pegasus::tTriggerInstance *instance, eastl::fixed_vector<unsigned int,256,1,eastl::allocator> &previousCollidingData, bool *removedFromPrevious)
#line 40
{
    XCORE_ASSERT(instance != 0);
    return TriggerVolumeTree.Remove(instance, previousCollidingData, removedFromPrevious);
}

/**
  \brief Removes a trigger volume, and its index from several previous collision results.
  \param instance               The volume (not NULL).
  \param previousCollidingData  The previous results.
  \param count                  Number of results.
  \param removedFromPrevious    Receives, per result, whether it had the volume; may be NULL.
  \return                       The volume's index, or 256 if the group does not have it.
*/
// 0x83096A40
unsigned int cTriggerVolumeGroup::Remove(const pegasus::tTriggerInstance *instance, eastl::fixed_vector<unsigned int,256,1,eastl::allocator> previousCollidingData[], unsigned int count, bool *removedFromPrevious)
#line 51
{
    XCORE_ASSERT(instance != 0);
    return TriggerVolumeTree.Remove(instance, previousCollidingData, count, removedFromPrevious);
}

/**
  \brief Finds a trigger volume's index in the tree.
  \param instance  The volume (not NULL).
  \return          Its index, or 256 if the group does not have it.
*/
// 0x830903D0
unsigned int cTriggerVolumeGroup::GetTriggerVolumeIndex(const pegasus::tTriggerInstance *instance)
#line 58
{
    XCORE_ASSERT(instance != 0);
    return TriggerVolumeTree.GetEntryIndex(instance);
}

/**
  \brief Finds a trigger volume by its GUID, as scripts pass it (a float).
  \param volumeID  The GUID or the local GUID of the volume.
  \return          The volume, or NULL if the group has none with that ID.
*/
// 0x830918A0
const pegasus::tTriggerInstance *cTriggerVolumeGroup::GetTriggerVolumeFromID(float volumeID) const
#line 64
{
    for (unsigned int index = 0; index < TriggerVolumeTree.GetFillCount(); ++index)
    {
        const pegasus::tTriggerInstance *const &volume = TriggerVolumeTree.GetDataEntry(index);

        if (TriggerVolumeTree.IsValidEntry(volume))
        {
            if (TriggerVolumeUtils::IsTriggerVolume(*volume, volumeID))
                return volume;
        }
    }

    return NULL;
}

// 0x83097C28
void cTriggerVolumeGroup::GetCollisions(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox, cManagedOctTree<pegasus::tTriggerInstance const *,256>::tManagedOctTreeCollisionInfo &collidingData) const
#line 83
{
    TriggerVolumeTree.GetCollisions(bbox, collidingData);
}

/**
  \brief Finds the trigger volumes a box touches, and against a previous result the ones it
         entered and left.
  \param bbox                   The box.
  \param previousCollidingData  The indices of the volumes the box touched before.
  \param collidingData          Receives the volumes the box touches.
  \param enteredData            Receives the volumes new in collidingData.
  \param exitedData             Receives the volumes of the previous result no longer touched.
*/
// 0x83098088
void cTriggerVolumeGroup::GetCollisions(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox, const eastl::fixed_vector<unsigned int,256,1,eastl::allocator> previousCollidingData, cManagedOctTree<pegasus::tTriggerInstance const *,256>::tManagedOctTreeCollisionInfo &collidingData, cManagedOctTree<pegasus::tTriggerInstance const *,256>::tManagedOctTreeCollisionInfo &enteredData, cManagedOctTree<pegasus::tTriggerInstance const *,256>::tManagedOctTreeCollisionInfo &exitedData) const
#line 96
{
    TriggerVolumeTree.GetCollisions(bbox, previousCollidingData, collidingData, enteredData, exitedData);
}

// 0x830919C8
void cTriggerVolumeGroup::DebugDraw(Debug::DebugOverlay &debugOverlay, const xcore::tRGBA &colour) const
#line 102
{
    TriggerVolumeTree.DebugDraw(debugOverlay, colour);
}

} // namespace Sk8
