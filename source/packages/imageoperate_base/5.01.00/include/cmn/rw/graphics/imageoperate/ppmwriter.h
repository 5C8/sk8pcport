// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers of the PPM image writer (ppmwriter.cpp, anonymous namespace): which image formats a PPM
/// file can hold and the maximum sample value written for a format.

#ifndef RW_GRAPHICS_IMAGEOPERATE_PPMWRITER_H
#define RW_GRAPHICS_IMAGEOPERATE_PPMWRITER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"

namespace rw {
namespace graphics {
namespace imageoperate {
namespace {

bool CheckFormatForPPM(Image::Format format);

int GetMaxVal(Image::Format format);

} // namespace
} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_PPMWRITER_H
