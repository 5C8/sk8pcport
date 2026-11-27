// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IPhysical, the UCOM interface of a physically simulated player (PhysicalPlayerHiLOD).

#ifndef PHYSICS_IPHYSICAL_H
#define PHYSICS_IPHYSICAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"

#include <xtl.h>
#include <xobjbase.h>
#include "util/collector.h"

namespace rw {
namespace math {
namespace vpu {

class Matrix44Affine;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {
namespace Physics {

struct AnimOutPhysIn;
class GrindManager;
struct PhysOut;
struct PhysOutConditionerExternalInput;
class Skateboard;
class Skeleton;

} // namespace Physics

class PhysicalCollection;
class SyncLog;

enum SimulationFlags : int;  // command/commanddata.h

namespace Physics {

/// UCOM interface of a physically simulated player: the stages of its per-frame physics update
/// (input, system logic, state, post-engine adjustment, output), its conditioners, and access to its
/// grind manager, physics output, skateboard, skeleton and pose buffers.
struct IPhysical : public UCOM::IUnknown
{
    // 0x82962E98
    static const char *_IName()
    {
        return "IPhysical";
    }

    // 0x82962EA8
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82D12638
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IPhysical()
    {
    }

protected:
    // 0x82D12658
    // Registers the interface with owner under _IName.
    IPhysical(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

public:
    virtual void SetPhysUpdateData(AnimOutPhysIn *) = 0;

    virtual void Update1_ProcessInput(Sk8::PhysicalCollection &) = 0;

    virtual void Update2_SystemLogic() = 0;

    virtual void Update3_State() = 0;

    virtual void Update4_PostEngineAdjust() = 0;

    virtual void Update5_ProcessOutput() = 0;

    virtual void UpdateConditioners(const PhysOutConditionerExternalInput &) = 0;

    virtual GrindManager *GetGrindManager() = 0;

    virtual const PhysOut *GetPhysOut() const = 0;

    virtual void DebugDraw() const = 0;

    virtual Sk8::SimulationFlags GetFlags() const = 0;

    virtual int GetPlayerID() const = 0;

    virtual Skateboard *GetSkateboard() = 0;

    virtual const Skateboard *GetSkateboard() const = 0;

    virtual Skeleton *GetSkeleton() = 0;

    virtual const Skeleton *GetSkeleton() const = 0;

    virtual rw::math::vpu::Matrix44Affine *GetPoseBuffer() = 0;

    virtual const rw::math::vpu::Matrix44Affine *GetPoseBuffer() const = 0;

    virtual rw::math::vpu::Matrix44Affine *GetLocalPoseBuffer() = 0;

    virtual const rw::math::vpu::Matrix44Affine *GetLocalPoseBuffer() const = 0;

    virtual void GetSyncLog(Sk8::SyncLog &) const = 0;
};

} // namespace Physics
} // namespace Sk8

namespace Sk8 {

/// The IPhysical objects the physics world updates (PhysicsWorld::mPhysicalCollection, at most 7).
class PhysicalCollection : public Collector<Physics::IPhysical,7>
{
};

} // namespace Sk8

#endif // PHYSICS_IPHYSICAL_H
