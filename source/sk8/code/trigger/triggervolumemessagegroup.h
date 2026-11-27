// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cTriggerVolumeMessageGroup: the trigger volume group that sends a message when a skater enters or leaves a volume.

#ifndef TRIGGER_TRIGGERVOLUMEMESSAGEGROUP_H
#define TRIGGER_TRIGGERVOLUMEMESSAGEGROUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "triggervolumegroup.h"
#include "physics/output/data/physout_skeleton.h"

namespace pegasus {

struct tTriggerInstance;

} // namespace pegasus

namespace rw {

class IResourceAllocator;
namespace collision {

class Volume;

} // namespace collision
} // namespace rw

namespace Sk8 {

/// A trigger volume group that tells the challenge system which skaters are inside its volumes. Update fits the capsule
/// CollisionTestVolume (created by Init) to every skater that takes part in the simulation (FLAG_Simulation), queries the
/// group's octree with it and compares the volumes found with those of the last update (PreviousCollisionIndicies, one
/// list per skater). For each volume entered or left it enqueues two Hermes messages (one for the volume's full path GUID,
/// one for its local GUID, both with the player ID) on the challenge system's event broadcaster: cMsgTriggerEnterCollision
/// and cMsgTriggerExitCollision. Remove sends the exit messages of a volume that is taken out while skaters are inside it;
/// ResetTriggerVolumeState forgets a volume without messages.
class cTriggerVolumeMessageGroup : public cTriggerVolumeGroup
{
    eastl::fixed_vector<unsigned int,256,1,eastl::allocator> PreviousCollisionIndicies[7];
    rw::collision::Volume *CollisionTestVolume;

public:
    cTriggerVolumeMessageGroup();

    virtual ~cTriggerVolumeMessageGroup();

    virtual void Init(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &boundingBox, rw::IResourceAllocator &allocator);

    virtual void DeInit(rw::IResourceAllocator &allocator);

    virtual unsigned int Remove(const pegasus::tTriggerInstance *instance);

    virtual void ResetTriggerVolumeState(const pegasus::tTriggerInstance *instance);

    virtual void Update();
};

} // namespace Sk8

#endif // TRIGGER_TRIGGERVOLUMEMESSAGEGROUP_H
