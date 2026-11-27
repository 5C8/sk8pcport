// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Invert: image filter that inverts channels of an image, and the row helper it uses.

#ifndef RW_GRAPHICS_IMAGEOPERATE_INVERT_H
#define RW_GRAPHICS_IMAGEOPERATE_INVERT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Image filter that inverts channels of an A8R8G8B8 image in place: a channel whose flag (mInvA, mInvR, mInvG, mInvB) is not
/// 0 becomes 255 - value. Defaults (ctor 0x8344ED40): red, green and blue inverted, alpha kept. Its About is the
/// anonymous-namespace class InvertAbout (invert.cpp).
class Invert
{
    unsigned int mInvA;
    unsigned int mInvR;
    unsigned int mInvG;
    unsigned int mInvB;

public:
    Invert(const Invert &other);

    Invert();

    ~Invert();

    Invert &operator=(const Invert &other);

    const IFilterAbout &About() const;

    int Apply(Image &image);

    unsigned int GetInvertAlpha() const;

    unsigned int GetInvertRed() const;

    unsigned int GetInvertGreen() const;

    unsigned int GetInvertBlue() const;

    void SetInvertAlpha(unsigned int invA);

    void SetInvertRed(unsigned int invR);

    void SetInvertGreen(unsigned int invG);

    void SetInvertBlue(unsigned int invB);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

// Helper of invert.cpp (anonymous namespace): inverts the flagged channels of height rows of width A8R8G8B8 pixels, pitch bytes
// apart, starting at srcRow. InvertAbout, the filter's IFilterAbout, is defined in invert.cpp.
namespace {

void InvertAdjust(unsigned char *srcRow, unsigned int pitch, unsigned int width, unsigned int height, unsigned int mInvA, unsigned int mInvR, unsigned int mInvG, unsigned int mInvB);

} // namespace

#endif // RW_GRAPHICS_IMAGEOPERATE_INVERT_H
