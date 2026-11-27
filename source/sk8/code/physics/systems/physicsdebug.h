// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The physics debug system: compiled out in this build (every member is empty).

#ifndef PHYSICS_SYSTEMS_PHYSICSDEBUG_H
#define PHYSICS_SYSTEMS_PHYSICSDEBUG_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

class Entity;
namespace Physics {

struct PhysOut;
struct ProcessedPhysIn;
class Skateboard;

/// The physics debug system of a physical player; an empty stand-in in this build (its debug
/// display and camera interpolation are compiled out).
class PhysicsDebugSystem
{
public:
    // 0x82D0C358
    PhysicsDebugSystem(Sk8::Entity *owner, ProcessedPhysIn *processedPhysIn, Skateboard *skateboard)
    {
    }

    // 0x82D0C360
    ~PhysicsDebugSystem()
    {
    }

    // 0x82D0C368
    void Update()
    {
    }

    // 0x82D0C370
    void FillPhysOut(PhysOut *physOut_outArg) const
    {
    }

    /// Whether the camera interpolates (always).
    // 0x82E48568
    static bool InterpolateCamera()
    {
        return true;
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_PHYSICSDEBUG_H
