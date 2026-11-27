// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::SurfacePhysics: the physics_surfaces attributes and wheel material of each rideable surface type, and
/// the selection of the set for the surface under the skater each frame.
#include "surfacephysics.h"

#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physicswheels.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_state.h"
#include "physics/privatephysdata.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

/// physics_surfaces collection keys (Attrib::StringHash64 of the collection names).
#define PHYSICS_SURFACES_DEFAULT 0xD7EDBD362D7D2152ull    ///< "default"
#define PHYSICS_SURFACES_SMOOTH 0x8E61E92E89225FBEull     ///< "smooth"
#define PHYSICS_SURFACES_ROUGH 0xA28A048ADA290408ull      ///< "rough"
#define PHYSICS_SURFACES_SLOW 0xCB955AF8908F2D65ull       ///< "slow"
#define PHYSICS_SURFACES_SLIPPERY 0x960909A8602B4070ull   ///< "slippery"
#define PHYSICS_SURFACES_VERYSLOW 0x4AD0CD3497683AECull   ///< "veryslow"

namespace Sk8 {
namespace Physics {

/**
  \brief Constructor: loads the attributes of each surface type and builds its wheel material (the wheels'
         restitution, the surface's wheel friction).
  \param physOut          The physics output.
  \param processedPhysIn  The processed physics input (gets the selected set).
*/
// 0x82DDB918
#line 46
SurfacePhysics::SurfacePhysics(const PhysOut *physOut, ProcessedPhysIn *processedPhysIn)
: mPhysOut(physOut),
  mProcessedPhysIn(processedPhysIn),
  mAttribSurfaces(PHYSICS_SURFACES_DEFAULT, 0),
  mAttribSurfaces_smooth(PHYSICS_SURFACES_SMOOTH, 0),
  mAttribSurfaces_rough(PHYSICS_SURFACES_ROUGH, 0),
  mAttribSurfaces_slow(PHYSICS_SURFACES_SLOW, 0),
  mAttribSurfaces_slippery(PHYSICS_SURFACES_SLIPPERY, 0),
  mAttribSurfaces_veryslow(PHYSICS_SURFACES_VERYSLOW, 0)
{
    mWheelMaterial_smooth.SetRestitution(TheGlobalAttributeCollection::Get().physicswheels_default->WheelRestitution());
    mWheelMaterial_rough.SetRestitution(TheGlobalAttributeCollection::Get().physicswheels_default->WheelRestitution());
    mWheelMaterial_slow.SetRestitution(TheGlobalAttributeCollection::Get().physicswheels_default->WheelRestitution());
    mWheelMaterial_slippery.SetRestitution(TheGlobalAttributeCollection::Get().physicswheels_default->WheelRestitution());
    mWheelMaterial_veryslow.SetRestitution(TheGlobalAttributeCollection::Get().physicswheels_default->WheelRestitution());

    mWheelMaterial_smooth.SetFriction(mAttribSurfaces_smooth.WheelStaticFriction(), mAttribSurfaces_smooth.WheelDynamicFriction());
    mWheelMaterial_rough.SetFriction(mAttribSurfaces_rough.WheelStaticFriction(), mAttribSurfaces_rough.WheelDynamicFriction());
    mWheelMaterial_slow.SetFriction(mAttribSurfaces_slow.WheelStaticFriction(), mAttribSurfaces_slow.WheelDynamicFriction());
    mWheelMaterial_slippery.SetFriction(mAttribSurfaces_slippery.WheelStaticFriction(), mAttribSurfaces_slippery.WheelDynamicFriction());
    mWheelMaterial_veryslow.SetFriction(mAttribSurfaces_veryslow.WheelStaticFriction(), mAttribSurfaces_veryslow.WheelDynamicFriction());
}

/**
  \brief Destructor.
*/
// 0x82DCFC28
#line 72
SurfacePhysics::~SurfacePhysics()
{
}

#line 77
static cVarBoolRef kShowSurfaceType("Physics_Surfaces", "kShowSurfaceType", "Show Surface Type", true, NULL);

/**
  \brief Whether the surface type is shown on screen (kShowSurfaceType).
  \return The console variable.
*/
// 0x82DD2958
#line 80
bool SurfacePhysics::ShowSurfaceType()
{
    return kShowSurfaceType;
}

/**
  \brief Selects the set of the surface under the skater (shown on screen with kShowSurfaceType, except grinding).
*/
// 0x82DDBCB8
#line 90
void SurfacePhysics::Update()
{
    static const char *surfaceTypeNames[pegasus::kPhysicsSurfaceTypeCount] =
    {
        "undefined", "smooth", "rough", "slow", "slippery", "very slow", "unrideable", "do not align", "Stairs"
    };

    const pegasus::tPhysicsSurfaceType surfaceType = GetPhysOutVar(mPhysOut, Collision, PhysicsSurfaceType);
    if (kShowSurfaceType && surfaceType >= 0 && surfaceType < pegasus::kPhysicsSurfaceTypeCount && GetPhysOutVar(mPhysOut, State, PhysicsStateCategory) != PHYSICS_CATEGORY_GRIND)
    {
        TheDebugOverlay::Get().DrawText2D(40, 540, xcore::tRGBA(0.5f, 1.0f, 0.7f, 1.0f), true, "Surface Type : %s", surfaceTypeNames[surfaceType]);
    }

    Dispatch(surfaceType);
}

/**
  \brief Stores the surface type and its attributes and wheel material in the ProcessedPhysIn. Unrideable surfaces
         ride as slow ones, the others without a set of their own as smooth ones.
  \param surfaceType  The surface type.
*/
// 0x82DD2978
#line 113
void SurfacePhysics::Dispatch(pegasus::tPhysicsSurfaceType surfaceType)
{
    mProcessedPhysIn->mPhysicsSurfaceType = surfaceType;
    switch (mProcessedPhysIn->mPhysicsSurfaceType)
    {
    case pegasus::ePhysicsSurfaceType_Smooth:
        SetInputParams(&mAttribSurfaces_smooth, &mWheelMaterial_smooth);
        break;
    case pegasus::ePhysicsSurfaceType_Rough:
        SetInputParams(&mAttribSurfaces_rough, &mWheelMaterial_rough);
        break;
    case pegasus::ePhysicsSurfaceType_Slow:
        SetInputParams(&mAttribSurfaces_slow, &mWheelMaterial_slow);
        break;
    case pegasus::ePhysicsSurfaceType_Slippery:
        SetInputParams(&mAttribSurfaces_slippery, &mWheelMaterial_slippery);
        break;
    case pegasus::ePhysicsSurfaceType_VerySlow:
        SetInputParams(&mAttribSurfaces_veryslow, &mWheelMaterial_veryslow);
        break;
    case pegasus::ePhysicsSurfaceType_Unrideable:
        Dispatch(pegasus::ePhysicsSurfaceType_Slow);
        break;
    default:
        Dispatch(pegasus::ePhysicsSurfaceType_Smooth);
        break;
    }
}

/**
  \brief Stores a surface's attributes and wheel material in the ProcessedPhysIn.
  \param attribSurface  The surface attributes.
  \param wheelMaterial  The wheel material.
*/
// 0x82DCFC98
#line 141
void SurfacePhysics::SetInputParams(Attrib::Gen::physics_surfaces *attribSurface, rw::physics::Material *wheelMaterial)
{
    mProcessedPhysIn->mSurfacePhysicsCollection = attribSurface;
    mProcessedPhysIn->mSurfacePhysicsWheelMaterial = wheelMaterial;
}

} // namespace Physics
} // namespace Sk8
