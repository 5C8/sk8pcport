// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The capsule collision volume.
///
/// Written as the reference (rwcollision_volumes 6.14.00 capsule.h) where this version matches;
/// here the Volume constructor takes only the type, and the radius is set after it.

#ifndef RW_COLLISION_CAPSULE_H
#define RW_COLLISION_CAPSULE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "volume.h"
#include "rw/core/resource/resourcetarget.h"

#include <time.h>

namespace rw {
namespace collision {

/// The volume function table of the capsule volume (defined in rwccapsule.cpp).
extern Volume::VTable globalCapsuleVTable;

/**
The CapsuleVolume is a cylinder with rounded end caps: a Volume of type VOLUMETYPECAPSULE whose axis
segment runs along the Z axis of its transform, centered on its origin, with the radius in
Volume::radius and the half height (center to the center of one end cap) in capsuleData.hh.
*/
class CapsuleVolume : public Volume
{
protected:
    /**
    \brief Capsule volume constructor.
    \param r   The radius.
    \param hh  The half height.
    */
    // 0x83410A10
    CapsuleVolume(float r, float hh)
        : Volume(VOLUMETYPECAPSULE)
    {
        radius = r;
        capsuleData.hh = hh;
    }

    CapsuleVolume();

public:
    /**
    \brief Get the resource requirements of the volume.
    \return The size and alignment of a capsule volume.
    */
    // 0x82D1DE88
    static rw::ResourceDescriptor GetResourceDescriptor(float /*r*/, float /*hh*/)
    {
        return rw::ResourceDescriptor(sizeof(Volume), rwcVOLUMEALIGNMENT);
    }

    static CapsuleVolume *Initialize(const rw::Resource &resource, float r, float hh);

    /**
    \brief Get the capsule's half height: the distance from the center of the capsule to the center
           of one of its end caps, not including the radius.
    \return The half height.
    */
    // 0x82A1CBE8
    const float &GetHalfHeight() const
    {
        return capsuleData.hh;
    }

    void SetHalfHeight(const float);

    unsigned int GetBBox(const rw::math::vpu::Matrix44Affine *tm, unsigned int tight, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bBox) const;

    rw::math::vpu::Vector3 GetBBoxDiag() const;

    unsigned int CreateGPInstance(GPInstance &instance, const rw::math::vpu::Matrix44Affine *tm) const;

    unsigned int GetInterval(const rw::math::vpu::Vector3 &, Interval &) const;

    unsigned int GetMaximumFeature(unsigned int, const rw::math::vpu::Vector3 &, Feature &feature) const;

    unsigned int LineSegIntersect(const rw::math::vpu::Vector3 &inPt1, const rw::math::vpu::Vector3 &inPt2, const rw::math::vpu::Matrix44Affine *tm, VolumeLineSegIntersectResult &result, const float fatness) const;

    // 0x83410A68
    void Release()
    {
    }
};

int rwcCylinderLineSegIntersect(Fraction *dist, const rw::math::vpu::Vector3 &orig, const rw::math::vpu::Vector3 &seg, const rw::math::vpu::Vector3 &center, const rw::math::vpu::Vector3 &axis, float axisLengthSq, float radius, unsigned int invert, unsigned int ignoreInside);

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_CAPSULE_H
