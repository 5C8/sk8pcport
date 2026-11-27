// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The best separating direction queries of the primitive pair tests that involve a cylinder.
///
/// Written as the reference (rwcollision_volumes 6.14.00 cylinderquery.h).

#ifndef RW_COLLISION_CYLINDERQUERY_H
#define RW_COLLISION_CYLINDERQUERY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "volume.h"

namespace rw {
namespace collision {

struct GPCylinder;
struct GPInstance;

rw::math::vpu::VecFloat FindBestSepDirWithCylinder(rw::math::vpu::Vector3 &bestSepDir, const GPCylinder &gp1, const GPInstance &gp2);

/**
\brief Finds the best separating direction of a cylinder and another primitive.
\param bestSepDir  Receives the best separating direction.
\param gpCylinder  The cylinder.
\param gpOther     The other primitive.
\return            The separation along the direction.
*/
// 0x83416968
inline rw::math::vpu::VecFloat FindBestSeparatingDirCylVol(rw::math::vpu::Vector3 &bestSepDir, const GPInstance &gpCylinder, const GPInstance &gpOther)
{
    return FindBestSepDirWithCylinder(bestSepDir, static_cast<const GPCylinder &>(gpCylinder), gpOther);
}

/**
\brief Finds the best separating direction of a primitive and a cylinder.
\param bestSepDir  Receives the best separating direction (that of the cylinder and the other
                   primitive, reversed).
\param gpOther     The other primitive.
\param gpCylinder  The cylinder.
\return            The separation along the direction.
*/
// 0x83416998
inline rw::math::vpu::VecFloat FindBestSeparatingDirVolCyl(rw::math::vpu::Vector3 &bestSepDir, const GPInstance &gpOther, const GPInstance &gpCylinder)
{
    rw::math::vpu::VecFloat ret = FindBestSepDirWithCylinder(bestSepDir, static_cast<const GPCylinder &>(gpCylinder), gpOther);

    // The query is made for the cylinder against the other primitive: reverse its direction.
    bestSepDir = -bestSepDir;
    return ret;
}

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_CYLINDERQUERY_H
