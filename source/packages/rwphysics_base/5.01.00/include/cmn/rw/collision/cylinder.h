// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The cylinder collision volume.
///
/// Written as the reference (rwcollision_volumes 6.14.00 cylinder.h) where this version matches;
/// here the Volume constructor takes only the type, and the outer radius is set after it.

#ifndef RW_COLLISION_CYLINDER_H
#define RW_COLLISION_CYLINDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "volume.h"
#include "rw/core/resource/resourcetarget.h"

#include <time.h>

namespace rw {
namespace collision {

/// The volume function table of the cylinder volume (defined in rwccylinder.cpp).
extern Volume::VTable globalCylinderVTable;

/**
\brief The CylinderVolume represents a simple collision shape for a cylinder with rounded end-caps.

The origin of the cylinder volume is the center of the axis segment; the axis is the Z axis of its
transform. The size of the cylinder is defined by the half-height, the inner radius (the radius of
the flat face at each end, in cylinderData) and the outer radius (Volume::radius, which rounds the
rims). The total radius is the sum of the inner and outer radii.
*/
class CylinderVolume : public Volume
{
protected:
    /**
    \brief Cylinder ctor.
    \param innerRadius  inner radius
    \param hh           Cylinder's half-height
    \param outerRadius  outer radius (fatness)
    */
    // 0x834231F0
    CylinderVolume(float innerRadius, float hh, float outerRadius)
        : Volume(VOLUMETYPECYLINDER)
    {
        SetRadius(outerRadius);
        cylinderData.innerRadius = innerRadius;
        cylinderData.hh = hh;
    }

    CylinderVolume();

public:
    static rw::ResourceDescriptor GetResourceDescriptor(float, float, float);

    static CylinderVolume *Initialize(const rw::Resource &resource, float innerRadius, float hh, float outerRadius);

    /**
    \brief Gets the cylinder's half-height: the distance from the center of the cylinder to the
           center of one end face.
    */
    // 0x83423260
    float GetHalfHeight() const
    {
        return cylinderData.hh;
    }

    void SetHalfHeight(const float);

    /**
    \brief Gets the cylinder's inner radius: the radius of the flat part of the end cap.
    */
    // 0x83423268
    float GetInnerRadius() const
    {
        return cylinderData.innerRadius;
    }

    void SetInnerRadius(const float);

    unsigned int GetBBox(const rw::math::vpu::Matrix44Affine *tm, unsigned int tight, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bBox) const;

    rw::math::vpu::Vector3 GetBBoxDiag() const;

    unsigned int CreateGPInstance(GPInstance &instance, const rw::math::vpu::Matrix44Affine *tm) const;

    unsigned int GetInterval(const rw::math::vpu::Vector3 &, Interval &) const;

    unsigned int GetMaximumFeature(unsigned int, const rw::math::vpu::Vector3 &, Feature &feature) const;

    unsigned int LineSegIntersect(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, const rw::math::vpu::Matrix44Affine *tm, VolumeLineSegIntersectResult &result, float fatness) const;

    unsigned int ThinLineSegIntersect(const rw::math::vpu::Vector3 &inPt1, const rw::math::vpu::Vector3 &inPt2, const rw::math::vpu::Matrix44Affine *tm, VolumeLineSegIntersectResult &result) const;

    unsigned int FatLineSegIntersect(const rw::math::vpu::Vector3 &inPt1, const rw::math::vpu::Vector3 &inPt2, const rw::math::vpu::Matrix44Affine *tm, VolumeLineSegIntersectResult &result, float fatness) const;

    /**
    \brief Releases the volume (a cylinder holds nothing to release).
    */
    // 0x83423270
    void Release()
    {
    }
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_CYLINDER_H
