// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cTriggerVolumeGroup: a set of trigger volumes kept in an octree, queried for the volumes a
/// box touches, enters and leaves.

#ifndef TRIGGER_TRIGGERVOLUMEGROUP_H
#define TRIGGER_TRIGGERVOLUMEGROUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "triggervolumeocttree.h"

namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug
} // namespace Sk8

namespace rw {

class IResourceAllocator;

} // namespace rw

namespace xcore {

struct tRGBA;

} // namespace xcore

namespace Sk8 {

/// A group of trigger volumes (pegasus::tTriggerInstance) in a cTriggerVolumeTree: volumes are
/// inserted and removed by instance (Remove also drops them from the callers' lists of volumes
/// collided with before), and GetCollisions reports the volumes a box touches, and against a
/// previous list the ones it entered and left. The base of the message and temporary groups.
class cTriggerVolumeGroup
{
protected:
    cTriggerVolumeTree TriggerVolumeTree;

public:
    // 0x83095128
    cTriggerVolumeGroup()
    {
    }

    // 0x830941C0
    virtual ~cTriggerVolumeGroup()
    {
    }

    virtual void Init(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &boundingBox, rw::IResourceAllocator &allocator);

    virtual void DeInit(rw::IResourceAllocator &allocator);

    virtual unsigned int Insert(const pegasus::tTriggerInstance *instance);

    virtual unsigned int Remove(const pegasus::tTriggerInstance *instance);

    virtual unsigned int Remove(const pegasus::tTriggerInstance *instance, eastl::fixed_vector<unsigned int,256,1,eastl::allocator> &previousCollidingData, bool *removedFromPrevious);

    virtual unsigned int Remove(const pegasus::tTriggerInstance *instance, eastl::fixed_vector<unsigned int,256,1,eastl::allocator> previousCollidingData[], unsigned int count, bool *removedFromPrevious);

    /// Called for a volume a group forgets (none here; the message group resets its state).
    // 0x830941F0
    virtual void ResetTriggerVolumeState(const pegasus::tTriggerInstance *instance)
    {
    }

    unsigned int GetTriggerVolumeIndex(const pegasus::tTriggerInstance *instance);

    const pegasus::tTriggerInstance *GetTriggerVolumeFromID(float volumeID) const;

    virtual void GetCollisions(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox, cManagedOctTree<pegasus::tTriggerInstance const *,256>::tManagedOctTreeCollisionInfo &collidingData) const;

    virtual void GetCollisions(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox, const eastl::fixed_vector<unsigned int,256,1,eastl::allocator> previousCollidingData, cManagedOctTree<pegasus::tTriggerInstance const *,256>::tManagedOctTreeCollisionInfo &collidingData, cManagedOctTree<pegasus::tTriggerInstance const *,256>::tManagedOctTreeCollisionInfo &enteredData, cManagedOctTree<pegasus::tTriggerInstance const *,256>::tManagedOctTreeCollisionInfo &exitedData) const;

    /// Per-frame work of a group (none here).
    // 0x830941F8
    virtual void Update()
    {
    }

    void DebugDraw(Debug::DebugOverlay &debugOverlay, const xcore::tRGBA &colour) const;
};

} // namespace Sk8

#endif // TRIGGER_TRIGGERVOLUMEGROUP_H
