// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Entity: the base of every object in the simulated world (transform, velocity, update task, flags).

#ifndef ENTITY_ENTITY_H
#define ENTITY_ENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "resource.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/impl/assert.h"

#include <stddef.h>

namespace Sk8 {

class IScheduler;
namespace Input {

class InputSK8;

} // namespace Input

namespace Physics {

class Island;

} // namespace Physics

class SyncLog;

/// Whether something applies to the simulation, the visuals or both (Entity::GetFlags returns it).
enum SimulationFlags : int
{
    FLAG_Invalid = 0,
    FLAG_Simulation = 1,
    FLAG_Visual = 2,
    FLAG_Both = 3,
};

/**
  \brief The base of the objects of the simulated world (actors, skaters, props): position,
         velocity and transform, a per-frame task, the player that owns it and its simulation
         flags. The defaults describe a visual-only entity of no player.
*/
class Entity : public Resource
{
    unsigned int mHandle;

public:
    Entity();

    virtual ~Entity();

    virtual void Reload() = 0;

    virtual rw::math::vpu::Vector3 GetPosition() const = 0;

    // 0x82A43FF8
    virtual rw::math::vpu::Vector3 GetVelocity() const { return rw::math::vpu::GetVector3_Zero(); }

    virtual rw::math::vpu::Matrix44Affine GetTransform() const = 0;

    virtual void SetTransform(const rw::math::vpu::Matrix44Affine &) = 0;

    // (#line: on the line of the original header; the assert reports it.)
    // 0x82A43F40
#line 36
    virtual unsigned int GetRandomInt() { XCORE_ASSERT_MSG(false, "Random Not Implemented"); return 0; }

    // 0x82A43FA0
    virtual void OnTask(const float dT, IScheduler *scheduler, unsigned int taskhandle) {}

    // 0x82A43FA8
    virtual int GetPlayerID() const { return -1; }
    // 0x82A43FB8
    virtual Input::InputSK8 *GetInput() { return NULL; }
    // 0x82A43FC8
    virtual void GetSyncLog(SyncLog &log) const {}
    // 0x82A43FD0
    virtual SimulationFlags GetFlags() const { return FLAG_Visual; }
    // 0x82A43FE0
    virtual bool IsLocalPlayer() const { return false; }

    // 0x82A43FF0
    virtual void DebugDraw() const {}

    float GetHeading() const;

    Physics::Island &GetPhysicsIsland() const;
};

} // namespace Sk8

#endif // ENTITY_ENTITY_H
