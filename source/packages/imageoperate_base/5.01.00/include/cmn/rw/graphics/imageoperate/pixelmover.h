// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::MoverContainer: a pixel mover or an image mover (format converter).

#ifndef RW_GRAPHICS_IMAGEOPERATE_PIXELMOVER_H
#define RW_GRAPHICS_IMAGEOPERATE_PIXELMOVER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace graphics {
namespace imageoperate {

class Image;

/// A format converter as the converter factories hand it out: either a pixel mover (converts a row of
/// pixels) or an image mover (converts a whole image, with the resource it needs and whether it can
/// work in place).
struct MoverContainer
{
    /// Which of the two movers the container holds.
    enum MoverType
    {
        MOVER_INVALID = 0,
        MOVER_PIXEL = 1,
        MOVER_IMAGE = 2,
        MOVER_FORCEENUMSIZEINT = 2147483647,
    };

    MoverContainer::MoverType moverType;
    struct
    {
        int (*mover)(void *, const void *, unsigned int);
    } pixelMover;
    struct
    {
        rw::ResourceDescriptor (*getResourceDescriptor)(const Image &, const Image &);
        int (*mover)(const rw::Resource &, Image &, const Image &);
        bool inPlace;
    } imageMover;

    // 0x83445130
    MoverContainer(rw::ResourceDescriptor (*getResourceDescriptor)(const Image &, const Image &), int (*mover)(const rw::Resource &, Image &, const Image &), bool inPlace)
    {
        moverType = MOVER_IMAGE;
        imageMover.getResourceDescriptor = getResourceDescriptor;
        imageMover.mover = mover;
        imageMover.inPlace = inPlace;
    }

    // 0x83445120
    MoverContainer(int (*mover)(void *, const void *, unsigned int))
    {
        moverType = MOVER_PIXEL;
        pixelMover.mover = mover;
    }
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_PIXELMOVER_H
