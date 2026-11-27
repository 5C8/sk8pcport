// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The box collision volume.
///
/// Written as the reference (rwcollision_volumes 6.14.00 box.h) where this version matches; here
/// the Volume constructor takes only the type, and the box has no radius parameter. The #line
/// directives give the asserts the line numbers the binary passes.

#ifndef RW_COLLISION_BOX_H
#define RW_COLLISION_BOX_H

#if defined _MSC_VER
    #pragma once
#endif

#include "volume.h"
#include "rw/core/resource/resourcetarget.h"

#include <time.h>

namespace rw {
namespace collision {

/// The volume function table of the box volume (defined in rwcbox.cpp).
extern Volume::VTable globalBoxVTable;

/**
The BoxVolume is a rectangular six-sided prism: a Volume of type VOLUMETYPEBOX centered on the
origin of its transform, with its faces perpendicular to the transform's axes. Its dimensions, in
boxData, are the distances from the center to the faces along X, Y and Z (the half lengths).
*/
class BoxVolume : public Volume
{
protected:
    /**
    \brief Box volume constructor.
    \param dimensions  A vector containing the box X, Y, Z half lengths.
    */
    // 0x83420550
    BoxVolume(const rw::math::vpu::Vector3 &dimensions)
        : Volume(VOLUMETYPEBOX)
    {
#line 61
        rwASSERT(static_cast<float>(dimensions.X()) >= 0);
        rwASSERT(static_cast<float>(dimensions.Y()) >= 0);
        rwASSERT(static_cast<float>(dimensions.Z()) >= 0);
        boxData.hx = dimensions.X();
        boxData.hy = dimensions.Y();
        boxData.hz = dimensions.Z();
    }

public:
    /**
    \brief Gets the dimensions of the box volume: the distances from the center of the box to its
           faces along each axis.
    \param dimensions  Filled with the box X, Y, Z half lengths.
    */
    // 0x82A1D160
    void GetDimensions(rw::math::vpu::Vector3 &dimensions) const
    {
        dimensions.Set(boxData.hx, boxData.hy, boxData.hz);
    }

protected:
    /**
    \brief Returns the dimensions of the box volume.
    \return The box X, Y, Z half lengths.
    */
    // 0x8341EBC0
    rw::math::vpu::Vector3 GetDimensions() const
    {
        rw::math::vpu::Vector3 dimensions(rw::math::vpu::VecFloat(boxData.hx), rw::math::vpu::VecFloat(boxData.hy), rw::math::vpu::VecFloat(boxData.hz));
        return dimensions;
    }

public:
    /**
    \brief Gets the resource requirements of the volume.
    \return The size and alignment of a box volume.
    */
    // 0x82D1DF18
    static rw::ResourceDescriptor GetResourceDescriptor(float /*halfX*/, float /*halfY*/, float /*halfZ*/)
    {
        return rw::ResourceDescriptor(sizeof(Volume), rwcVOLUMEALIGNMENT);
    }

    /**
    \brief Gets the resource requirements of the volume.
    \return The size and alignment of a box volume.
    */
    // 0x82D1DED0
    static rw::ResourceDescriptor GetResourceDescriptor(const rw::math::vpu::Vector3 & /*dimensions*/)
    {
        return rw::ResourceDescriptor(sizeof(Volume), rwcVOLUMEALIGNMENT);
    }

    static BoxVolume *Initialize(const rw::Resource &resource, float halfX, float halfY, float halfZ);

    static BoxVolume *Initialize(const rw::Resource &resource, const rw::math::vpu::Vector3 &dimensions);

    /**
    \brief Sets the dimensions of the box volume.
    \param dimensions  A vector containing the box X, Y, Z half lengths.
    */
    // 0x83090C00
    void SetDimensions(const rw::math::vpu::Vector3 &dimensions)
    {
#line 147
        rwASSERT(static_cast<float>(dimensions.X()) >= 0);
        rwASSERT(static_cast<float>(dimensions.Y()) >= 0);
        rwASSERT(static_cast<float>(dimensions.Z()) >= 0);
        boxData.hx = dimensions.X();
        boxData.hy = dimensions.Y();
        boxData.hz = dimensions.Z();
    }

    unsigned int GetBBox(const rw::math::vpu::Matrix44Affine *tm, unsigned int tight, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bBox) const;

    rw::math::vpu::Vector3 GetBBoxDiag() const;

    unsigned int CreateGPInstance(GPInstance &instance, const rw::math::vpu::Matrix44Affine *tm) const;

    unsigned int GetInterval(const rw::math::vpu::Vector3 &, Interval &) const;

    unsigned int GetMaximumFeature(unsigned int, const rw::math::vpu::Vector3 &, Feature &feature) const;

    unsigned int LineSegIntersect(const rw::math::vpu::Vector3 &inPt1, const rw::math::vpu::Vector3 &inPt2, const rw::math::vpu::Matrix44Affine *tm, VolumeLineSegIntersectResult &result, const float fatness) const;

    // 0x8341E778
    void Release()
    {
    }
};

int rwcPlaneLineSegIntersect(Fraction *dist, float orig_i, float seg_i, float sign, float disp);

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_BOX_H
