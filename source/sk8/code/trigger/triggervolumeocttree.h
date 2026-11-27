// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cTriggerVolumeTree: the octree that holds the trigger volumes of a trigger volume group.

#ifndef TRIGGER_TRIGGERVOLUMEOCTTREE_H
#define TRIGGER_TRIGGERVOLUMEOCTTREE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "managedocttree.h"
#include "trigger/triggervolumemanager.h"

namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug
} // namespace Sk8

namespace pegasus {

struct tTriggerInstance;

} // namespace pegasus

namespace rw {

class IResourceAllocator;
namespace collision {

class BoxVolume;
class Volume;

} // namespace collision
} // namespace rw

namespace xcore {

struct tRGBA;

} // namespace xcore

namespace Sk8 {

/// The octree a trigger volume group keeps its trigger volumes (pegasus::tTriggerInstance) in. A cManagedOctTree whose broad
/// phase hits are confirmed against the trigger volume itself (CollisionValid, skipped while the console variable kDoOBBTest is
/// off; Init creates the unit collision box the box-query version of that test uses, DeInit releases it) and whose
/// CustomDebugDraw draws the volume, its collision mesh, GUIDs and direction as the Challenge_TriggerVolumes console variables ask.
class cTriggerVolumeTree : public cManagedOctTree<pegasus::tTriggerInstance const *,256>
{
    rw::collision::BoxVolume *CollisionTestVolume;

public:
    cTriggerVolumeTree();

    virtual ~cTriggerVolumeTree();

    virtual void Init(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &boundingBox, rw::IResourceAllocator &allocator);

    virtual void DeInit(rw::IResourceAllocator &allocator);

    virtual bool CollisionValid(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &testerBBox, const pegasus::tTriggerInstance *const &volume) const;

    virtual bool CollisionValid(const rw::collision::Volume &testerVolume, const rw::math::vpu::Matrix44Affine &transform, const pegasus::tTriggerInstance *const &volume) const;

    virtual bool CustomDebugDraw(Debug::DebugOverlay &debugOverlay, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, const pegasus::tTriggerInstance *const &entry, xcore::tRGBA &colour) const;
};

} // namespace Sk8

#endif // TRIGGER_TRIGGERVOLUMEOCTTREE_H
