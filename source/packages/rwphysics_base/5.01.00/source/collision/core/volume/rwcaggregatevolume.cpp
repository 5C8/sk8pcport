// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The aggregate volume: a collision volume whose shape is an Aggregate (shared by any number of
/// aggregate volumes), and its volume function table.
///
/// Written as the reference (rwcollision_volumes 6.14.00 rwcaggregatevolume.cpp) where this
/// version matches. Each function's opening brace is on its line in the original source (blank
/// stretches keep that layout).

#include "rw/collision/aggregate.h"
#include "rw/collision/aggregatevolume.h"
#include "rw/collision/volumebboxquery.h"
#include "rw/collision/volumelinequery.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"

#include <new>
#include <time.h>

namespace rw {
namespace collision {

/// The bounding box of the collision library (the template has no shorter name in this version).
typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> AABBox;

























/**
  \brief Constructs an aggregate volume in a resource.
  \param resource  The memory (16-byte aligned, the size of a Volume).
  \param agg       The aggregate that gives the volume its shape.
  \return          The volume, or NULL when the resource has no memory.
*/
// 0x8340EFF8
AggregateVolume *AggregateVolume::Initialize(const rw::Resource &resource, Aggregate *agg)
{

    rwASSERTALIGN(resource.GetMemoryResource(), rwcVOLUMEALIGNMENT);
    return new (resource.GetMemoryResource()) AggregateVolume(agg);
}










/**
  \brief Gets the bounding box of the aggregate volume: the aggregate's cached box transformed by
  the volume's relative transform and, when given, the parent transform.
  \param tm    The parent transform, or NULL.
  \param tight Unused (the aggregate's box is always used).
  \param bBox  Receives the bounding box.
  \return      TRUE.
*/
// 0x8340F1F8
unsigned int AggregateVolume::GetBBox(const rw::math::vpu::Matrix44Affine *tm, unsigned int /*tight*/, AABBox &bBox) const
{
    const Aggregate *agg = GetAggregate();
    AABBox bb = agg->GetBBox();

    if (tm)
    {
        rw::math::vpu::Matrix44Affine mtx = rw::math::vpu::Mult(transform, *tm);
        bBox = bb.Transform(&mtx);
    }
    else
    {
        bBox = bb.Transform(&transform);
    }
    return TRUE;
}

/**
  \brief Gets the diagonal of the volume's bounding box in the parent space.
  \return The extent of the aggregate's box transformed by the volume's relative transform.
*/
// 0x8340F290
rw::math::vpu::Vector3 AggregateVolume::GetBBoxDiag() const
{
    const Aggregate *agg = GetAggregate();

    AABBox bb = agg->GetBBox();
    bb = bb.Transform(&transform);

    return bb.m_max - bb.m_min;
}











/**
  \brief Creates the generalized primitive instance data: not supported, an aggregate volume is
  not a primitive.
  \return FALSE.
*/
// 0x8340EF98
unsigned int AggregateVolume::CreateGPInstance(GPInstance & /*instance*/, const rw::math::vpu::Matrix44Affine * /*tm*/) const
{
    return FALSE;
}













/**
  \brief Gets the maximum feature of the volume in a direction: not supported, an aggregate volume
  is not a primitive.
  \return FALSE.
*/
// 0x8340EFA0
unsigned int AggregateVolume::GetMaximumFeature(unsigned int /*index*/, const rw::math::vpu::Vector3 & /*direction*/, Feature & /*feature*/) const
{
    return FALSE;
}

/// The volume function table of the aggregate volume (Volume::vTableArray[VOLUMETYPEAGGREGATE]).
/// The member functions are const and the table's slots are not: only a reinterpret_cast converts them
/// (the slot typedefs of Volume are not accessible here).
Volume::VTable globalAggregateVolumeVTable =
{
    VOLUMETYPEAGGREGATE,
    reinterpret_cast<unsigned int (Volume::*)(const rw::math::vpu::Matrix44Affine *, unsigned int, AABBox &)>(&AggregateVolume::GetBBox),
    reinterpret_cast<rw::math::vpu::Vector3 (Volume::*)()>(&AggregateVolume::GetBBoxDiag),
    NULL,
    reinterpret_cast<unsigned int (Volume::*)(unsigned int, const rw::math::vpu::Vector3 &, Feature &)>(&AggregateVolume::GetMaximumFeature),
    reinterpret_cast<unsigned int (Volume::*)(GPInstance &, const rw::math::vpu::Matrix44Affine *)>(&AggregateVolume::CreateGPInstance),
    NULL,
    static_cast<void (Volume::*)()>(&AggregateVolume::Release),
    "AggregateVolume",
    0
};

} // namespace collision
} // namespace rw
