// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::MetaBuilder: builds the elements of a Meta in a caller-supplied memory block.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DETAIL_METABUILDER_H
#define RW_GRAPHICS_IMAGEOPERATE_DETAIL_METABUILDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/graphics/imageoperate/meta.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Builds the elements of a Meta into one memory block of totalSize bytes (16 bytes). GetNextElementHeader takes the
/// next element header of the given size off the remaining block; Finish links the elements into the Meta and returns
/// it (or frees the block when no element was taken). The destructor asserts that Finish was called.
class MetaBuilder
{
    Meta *mMeta;
    Meta::Element *mCurrent;
    Meta::Element *mHead;
    unsigned int mSizeLeft;

    MetaBuilder(const MetaBuilder &);

    MetaBuilder &operator=(const MetaBuilder &);

public:
    MetaBuilder(Meta *meta, unsigned int totalSize, void *memoryBlock);

    ~MetaBuilder();

    Meta::Element *GetNextElementHeader(unsigned int elementSize);

    Meta *Finish();
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DETAIL_METABUILDER_H
