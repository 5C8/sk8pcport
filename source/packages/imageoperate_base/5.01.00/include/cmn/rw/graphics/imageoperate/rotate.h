// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Rotate: image filter that rotates an image by an angle into a new image.

#ifndef RW_GRAPHICS_IMAGEOPERATE_ROTATE_H
#define RW_GRAPHICS_IMAGEOPERATE_ROTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/math/vpu/matrix33.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that rotates an image by an angle into a new image big enough for the rotated bounding box
/// (CalculateBoundingBox): SetAngleRad turns mTransform into a rotation about z by minus the angle, GetAngleRad reads the angle
/// back with an arc cosine. The pixels of the output the source does not cover get mColor; the source is read as mSampleMode
/// says. Defaults (ctor 0x83465A38): identity transform, SAMPLEMODE_BILINEAR, transparent black. Its About is the
/// anonymous-namespace class RotateAbout (rotate.cpp).
class Rotate
{
public:
    /// How the source is read at a position: the nearest pixel or a bilinear mix of the four around it.
    enum SampleMode
    {
        SAMPLEMODE_POINT = 0,
        SAMPLEMODE_BILINEAR = 1,
        SAMPLEMODE_FORCEENUMSIZEINT = 2147483647,
    };

private:
    rw::math::vpu::Matrix33 mTransform;
    Rotate::SampleMode mSampleMode;
    ArgbTemplate<unsigned char,unsigned int,255> mColor;

public:
    Rotate(const Rotate &other);

    Rotate();

    ~Rotate();

    Rotate &operator=(const Rotate &other);

    int GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image);

    const IFilterAbout &About() const;

    int Apply(Image &out, const Image &in);

    float GetAngleRad() const;

    Rotate::SampleMode GetSampleMode() const;

    const ArgbTemplate<unsigned char,unsigned int,255> &GetColor() const;

    int SetAngleRad(float radians);

    int SetSampleMode(Rotate::SampleMode sampleMode);

    int SetColor(const ArgbTemplate<unsigned char,unsigned int,255> &color);
};

// RotateAbout, the filter's IFilterAbout (an anonymous-namespace class of this namespace), is defined in rotate.cpp.
} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_ROTATE_H
