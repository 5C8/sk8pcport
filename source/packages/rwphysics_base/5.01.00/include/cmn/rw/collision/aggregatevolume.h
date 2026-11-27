// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The aggregate collision volume: a volume whose shape is given by an Aggregate object.
///
/// Written as the reference (rwcollision_volumes 6.14.00 aggregatevolume.h) where this version
/// matches; here the Volume constructor takes only the type. The #line directive gives the assert
/// the line number the binary passes (its place in the original header).

#ifndef RW_COLLISION_AGGREGATEVOLUME_H
#define RW_COLLISION_AGGREGATEVOLUME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "volume.h"
#include "rw/core/resource/resourcetarget.h"

#include <time.h>

namespace rw {
namespace collision {

class Aggregate;

/// The volume function table of the aggregate volume (defined in rwcaggregatevolume.cpp).
extern Volume::VTable globalAggregateVolumeVTable;

/**
The AggregateVolume represents any volume type that can have compound shape: a Volume of type
VOLUMETYPEAGGREGATE that holds a pointer to an Aggregate (the base of all compound shapes, such as
clustered meshes and kd-tree triangle meshes) and implements the volume methods mostly by delegating
them to it. Many aggregate volumes can share the same aggregate object.
*/
class AggregateVolume : public Volume
{
protected:
    /**
    \brief Aggregate volume constructor.
    \param agg  The aggregate that gives the volume its shape.
    */
    // 0x8340EFA8
    AggregateVolume(Aggregate *agg)
        : Volume(VOLUMETYPEAGGREGATE)
    {
        SetAggregate(agg);
    }

public:
    /**
    \brief Get the resource requirements of the volume.
    \return The size and alignment of an aggregate volume.
    */
    // 0x829F0870
    static rw::ResourceDescriptor GetResourceDescriptor(Aggregate * /*agg*/)
    {
        return rw::ResourceDescriptor(sizeof(Volume), rwcVOLUMEALIGNMENT);
    }

    static AggregateVolume *Initialize(const rw::Resource &resource, Aggregate *agg);

    /**
    \brief Set the aggregate object that provides the implementation for this volume.
    \param agg  A pointer to a valid aggregate object (it can be shared by many aggregate volumes).
    */
    // 0x8340EEF0
    void SetAggregate(Aggregate *agg)
    {
#line 98
        rwASSERTM(agg, ("The aggregate pointer cannot be NULL."));
        aggregateData.agg = agg;
    }

    /**
    \brief Get the aggregate object that provides the implementation for this volume.
    \return A pointer to the aggregate object.
    */
    // 0x82A24978
    Aggregate *GetAggregate() const
    {
        return aggregateData.agg;
    }

    unsigned int GetBBox(const rw::math::vpu::Matrix44Affine *tm, unsigned int tight, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bBox) const;

    rw::math::vpu::Vector3 GetBBoxDiag() const;

    unsigned int CreateGPInstance(GPInstance &instance, const rw::math::vpu::Matrix44Affine *tm) const;

    unsigned int GetMaximumFeature(unsigned int, const rw::math::vpu::Vector3 &, Feature &feature) const;

    // 0x8340EF90
    void Release()
    {
    }
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_AGGREGATEVOLUME_H
