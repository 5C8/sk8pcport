// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Volume, the base class of the collision volumes: the function tables of the volume types and of
/// the generalized primitives, and the arena callbacks that store a volume's function table pointer
/// as its type.
///
/// RenderWare Physics 5.01. Written as the reference (rwcollision_volumes 6.14.00 rwcvolume.cpp)
/// where this version matches; the arena callbacks have no reference. Each function's opening
/// brace is on its line in the original source (blank stretches keep that layout).

#include "rw/collision/aggregate.h"
#include "rw/collision/sphere.h"
#include "rw/collision/capsule.h"
#include "rw/collision/triangle.h"
#include "rw/collision/box.h"
#include "rw/collision/cylinder.h"
#include "rw/collision/aggregatevolume.h"
#include "rw/core/arena/typereg.h"

namespace rw {
namespace collision {

/// The methods of the generalized primitive types, indexed by GPInstance::VolumeType. The members
/// are const and the table's slots are not: only a reinterpret_cast converts them.
GPInstance::VolumeMethods GPInstance::sVolumeMethods[GPInstance::NUMINTERNALTYPES] =
{
    { NULL, NULL, NULL, NULL },                                                                 // GPInstance::UNUSED
    {
        reinterpret_cast<GPInstance::GetMaximumFeatureFn>(&GPSphere::GetMaximumFeature),
        reinterpret_cast<GPInstance::GetIntervalFn>(&GPSphere::GetInterval),
        reinterpret_cast<GPInstance::GetIntervalsFn>(&GPSphere::GetIntervals),
        reinterpret_cast<GPInstance::GetBBoxFn>(&GPSphere::GetBBox)
    },                                                                                          // GPInstance::SPHERE
    {
        reinterpret_cast<GPInstance::GetMaximumFeatureFn>(&GPCapsule::GetMaximumFeature),
        reinterpret_cast<GPInstance::GetIntervalFn>(&GPCapsule::GetInterval),
        reinterpret_cast<GPInstance::GetIntervalsFn>(&GPCapsule::GetIntervals),
        reinterpret_cast<GPInstance::GetBBoxFn>(&GPCapsule::GetBBox)
    },                                                                                          // GPInstance::CAPSULE
    {
        reinterpret_cast<GPInstance::GetMaximumFeatureFn>(&GPTriangle::GetMaximumFeature),
        reinterpret_cast<GPInstance::GetIntervalFn>(&GPTriangle::GetInterval),
        reinterpret_cast<GPInstance::GetIntervalsFn>(&GPTriangle::GetIntervals),
        reinterpret_cast<GPInstance::GetBBoxFn>(&GPTriangle::GetBBox)
    },                                                                                          // GPInstance::TRIANGLE
    {
        reinterpret_cast<GPInstance::GetMaximumFeatureFn>(&GPBox::GetMaximumFeature),
        reinterpret_cast<GPInstance::GetIntervalFn>(&GPBox::GetInterval),
        reinterpret_cast<GPInstance::GetIntervalsFn>(&GPBox::GetIntervals),
        reinterpret_cast<GPInstance::GetBBoxFn>(&GPBox::GetBBox)
    },                                                                                          // GPInstance::BOX
    {
        reinterpret_cast<GPInstance::GetMaximumFeatureFn>(&GPCylinder::GetMaximumFeature),
        reinterpret_cast<GPInstance::GetIntervalFn>(&GPCylinder::GetInterval),
        reinterpret_cast<GPInstance::GetIntervalsFn>(&GPCylinder::GetIntervals),
        reinterpret_cast<GPInstance::GetBBoxFn>(&GPCylinder::GetBBox)
    }                                                                                           // GPInstance::CYLINDER
};

/// The function tables of the volume types, indexed by VolumeType (filled by InitializeVTable).
Volume::VTable *Volume::vTableArray[VOLUMETYPENUMINTERNALTYPES];

/**
  \brief Arena unfix callback: replaces a volume's function table pointer with its type and, for an
         aggregate volume, the aggregate's address with its arena id.
  \param ptr     The volume.
  \param offset  The size and alignment of the unfix pass (holds the arena iterator).
  \return        offset.
*/
// 0x8340EC50


























rw::core::arena::SizeAndAlignment *Volume::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    Volume *volume = static_cast<Volume *>(ptr);
    VolumeType type = volume->GetType();


    rwASSERT((ptr != NULL) && (offset != NULL));


    if (type == VOLUMETYPEAGGREGATE)
    {

        // The aggregate is another arena object.
        offset->iterator->GetArena()->ReplaceObjectWithId(volume->aggregateData.agg);
    }












































    *reinterpret_cast<VolumeType *>(&volume->vTable) = type;
    return offset;
}

/**
  \brief Arena refix callback: restores a volume's function table pointer from the type stored in
         its place by Unfix and, for an aggregate volume, the aggregate's address from its id.
  \param ptr       The volume.
  \param base      Unused.
  \param iterator  The arena iterator.
*/
// 0x8340ECE0





void Volume::Refix(void *ptr, void * /*base*/, rw::core::arena::ArenaIterator *iterator)
{
    Volume *volume = static_cast<Volume *>(ptr);


    rwASSERT((ptr != NULL) && (iterator != NULL));










































    volume->vTable = vTableArray[*reinterpret_cast<VolumeType *>(&volume->vTable)];


    if (volume->vTable->typeID == VOLUMETYPEAGGREGATE)
    {


        iterator->GetArena()->ReplaceIdWithObject(volume->aggregateData.agg);
    }
}

/**
  \brief Arena fixup callback: replaces a loaded volume's type with the function table of that
         type and, for an aggregate volume, the aggregate's id with its address.
  \param ptr       The volume.
  \param iterator  The arena iterator.
  \return          TRUE always.
*/
// 0x8340ED98












unsigned int Volume::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    Volume *volume = static_cast<Volume *>(ptr);
    rwASSERT((ptr != NULL) && (iterator != NULL));











































    volume->vTable = vTableArray[*reinterpret_cast<VolumeType *>(&volume->vTable)];


    if (volume->vTable->typeID == VOLUMETYPEAGGREGATE)
    {


        iterator->GetArena()->ReplaceIdWithObject(volume->aggregateData.agg);
    }




    return TRUE;
}

/**
  \brief Registers the arena fixup callback of volumes.
*/
// 0x8340EE58





void Volume::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeRegGetType(RWCOBJECTTYPE_VOLUME)->fixupCB = Volume::Fixup;
}

/**
  \brief Registers the arena unfix and refix callbacks of volumes.
*/
// 0x8340EE90











void Volume::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWCOBJECTTYPE_VOLUME);
    typeReg->unfixCB = Volume::Unfix;
    typeReg->refixCB = Volume::Refix;
}

/**
  \brief Initializes the volume class vtable array.

  You must call this function one time only for any application that will use volumes. Usually
  you would call this during application initialization.

  \return TRUE always.
*/
// 0x8340EB30



















unsigned int Volume::InitializeVTable()
{
    // Fill in the internal types by hand
    vTableArray[VOLUMETYPENULL] = 0;
    vTableArray[VOLUMETYPEAGGREGATE] = &globalAggregateVolumeVTable;
    vTableArray[VOLUMETYPESPHERE] = &globalSphereVTable;
    vTableArray[VOLUMETYPECAPSULE] = &globalCapsuleVTable;
    vTableArray[VOLUMETYPETRIANGLE] = &globalTriangleVTable;
    vTableArray[VOLUMETYPEBOX] = &globalBoxVTable;
    vTableArray[VOLUMETYPECYLINDER] = &globalCylinderVTable;

    return TRUE;
}

/**
  \brief Release the volume class and reset the vtable array.

  This only resets the volume class vtable list to zeros so that you cannot create any more
  volumes. No memory is released by this method.

  \return TRUE always.
*/
// 0x8340EB90





unsigned int Volume::ReleaseVTable()
{
    // Fill in the internal types by hand
    vTableArray[VOLUMETYPENULL] = 0;
    vTableArray[VOLUMETYPESPHERE] = 0;
    vTableArray[VOLUMETYPECAPSULE] = 0;
    vTableArray[VOLUMETYPETRIANGLE] = 0;
    vTableArray[VOLUMETYPEBOX] = 0;
    vTableArray[VOLUMETYPECYLINDER] = 0;
    vTableArray[VOLUMETYPEAGGREGATE] = 0;

    return TRUE;
}

} // namespace collision
} // namespace rw
