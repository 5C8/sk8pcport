// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::SurfacePhysics: picks the physics surface parameters for the ground the skater is on.

#ifndef PHYSICS_SYSTEMS_SURFACEPHYSICS_H
#define PHYSICS_SYSTEMS_SURFACEPHYSICS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/physics_surfaces.h"
#include "rw/physics/material.h"
#include "pegasus/raindata.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;
struct ProcessedPhysIn;

/// Per-surface-type physics settings: for each surface type (smooth, rough, slow, slippery, veryslow) it holds the
/// physics_surfaces attributes and the wheel material built from them (restitution of physicswheels_default,
/// friction from the surface). Update looks up the surface type under the skater (and, with kShowSurfaceType,
/// prints its name on screen) and Dispatch stores the matching set in the ProcessedPhysIn.
class SurfacePhysics
{
    const PhysOut *mPhysOut;
    ProcessedPhysIn *mProcessedPhysIn;
    Attrib::Gen::physics_surfaces mAttribSurfaces;
    Attrib::Gen::physics_surfaces mAttribSurfaces_smooth;
    Attrib::Gen::physics_surfaces mAttribSurfaces_rough;
    Attrib::Gen::physics_surfaces mAttribSurfaces_slow;
    Attrib::Gen::physics_surfaces mAttribSurfaces_slippery;
    Attrib::Gen::physics_surfaces mAttribSurfaces_veryslow;
    rw::physics::Material mWheelMaterial_smooth;
    rw::physics::Material mWheelMaterial_rough;
    rw::physics::Material mWheelMaterial_slow;
    rw::physics::Material mWheelMaterial_slippery;
    rw::physics::Material mWheelMaterial_veryslow;

public:
    SurfacePhysics(const PhysOut *physOut, ProcessedPhysIn *processedPhysIn);

    ~SurfacePhysics();

    void Update();

    static bool ShowSurfaceType();

private:
    void Dispatch(pegasus::tPhysicsSurfaceType surfaceType);

    void SetInputParams(Attrib::Gen::physics_surfaces *attribSurface, rw::physics::Material *wheelMaterial);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_SURFACEPHYSICS_H
