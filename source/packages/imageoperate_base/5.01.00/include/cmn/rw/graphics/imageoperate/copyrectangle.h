// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CopyRectangle: image filter that copies a rectangle of a source image into an image.

#ifndef RW_GRAPHICS_IMAGEOPERATE_COPYRECTANGLE_H
#define RW_GRAPHICS_IMAGEOPERATE_COPYRECTANGLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that copies the mWidth x mHeight rectangle at (mSrcX, mSrcY) of mSourceImage to (mDstX, mDstY)
/// of an image, in place. Defaults: all zero and no source image (ctor 0x83472D00). The filter's About is the
/// anonymous-namespace class CopyRectangleAbout (copyrectangle.cpp).
class CopyRectangle
{
    int mDstX;
    int mDstY;
    int mSrcX;
    int mSrcY;
    unsigned int mWidth;
    unsigned int mHeight;
    Image mSourceImage;

public:
    CopyRectangle(const CopyRectangle &other);

    CopyRectangle();

    ~CopyRectangle();

    CopyRectangle &operator=(const CopyRectangle &other);

    const IFilterAbout &About() const;

    int Apply(Image &image);

    int GetSourceX() const;

    int GetSourceY() const;

    int GetDestinationX() const;

    int GetDestinationY() const;

    unsigned int GetWidth() const;

    unsigned int GetHeight() const;

    const Image &GetSourceImage() const;

    void SetSourceX(int x);

    void SetSourceY(int y);

    void SetDestinationX(int x);

    void SetDestinationY(int y);

    void SetWidth(unsigned int width);

    void SetHeight(unsigned int height);

    void SetSourceImage(const Image &sourceImage);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_COPYRECTANGLE_H
