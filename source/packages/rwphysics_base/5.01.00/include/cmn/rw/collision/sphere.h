// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The sphere collision volume.
///
/// Written as the reference (rwcollision_volumes 6.14.00 sphere.h) where this version matches; here
/// the Volume constructor takes only the type, and the radius is set after it.

#ifndef RW_COLLISION_SPHERE_H
#define RW_COLLISION_SPHERE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "volume.h"
#include "rw/core/resource/resourcetarget.h"

#include <time.h>

namespace rw {
namespace collision {

/// The volume function table of the sphere volume (defined in rwcsphere.cpp).
extern Volume::VTable globalSphereVTable;

/// A sphere volume: a Volume of type VOLUMETYPESPHERE, centered on the origin of its transform,
/// with the radius in Volume::radius.
class SphereVolume : public Volume
{
protected:
    /**
    \brief Sphere volume constructor.
    \param rad  The sphere radius.
    */
    // 0x834208D8
    SphereVolume(float rad)
        : Volume(VOLUMETYPESPHERE)
    {
        radius = rad;
    }

public:
    /**
    \brief Get the resource requirements of the volume.
    \return The size and alignment of a sphere volume.
    */
    // 0x82D1DE40
    static rw::ResourceDescriptor GetResourceDescriptor(float /*r*/)
    {
        return rw::ResourceDescriptor(sizeof(Volume), rwcVOLUMEALIGNMENT);
    }

    static SphereVolume *Initialize(const rw::Resource &resource, float r);

    unsigned int GetBBox(const rw::math::vpu::Matrix44Affine *tm, unsigned int tight, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bBox) const;

    rw::math::vpu::Vector3 GetBBoxDiag() const;

    unsigned int CreateGPInstance(GPInstance &instance, const rw::math::vpu::Matrix44Affine *tm) const;

    unsigned int GetInterval(const rw::math::vpu::Vector3 &, Interval &) const;

    unsigned int GetMaximumFeature(unsigned int, const rw::math::vpu::Vector3 &, Feature &feature) const;

    unsigned int LineSegIntersect(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, const rw::math::vpu::Matrix44Affine *mtx, VolumeLineSegIntersectResult &result, const float fatness) const;

    // 0x83420920
    void Release()
    {
    }
};

int rwcSphereLineSegIntersect(Fraction *dist, const rw::math::vpu::Vector3 &orig, const rw::math::vpu::Vector3 &seg, const rw::math::vpu::Vector3 &center, const float radius);

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_SPHERE_H
