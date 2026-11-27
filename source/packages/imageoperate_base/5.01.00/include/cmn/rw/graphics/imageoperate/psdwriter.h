// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers of the PSD image writer (psdwriter.cpp): the formats a PSD file can store and the writing of layers and channels.

#ifndef RW_GRAPHICS_IMAGEOPERATE_PSDWRITER_H
#define RW_GRAPHICS_IMAGEOPERATE_PSDWRITER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"

namespace rw {
namespace graphics {
namespace imageoperate {

class Meta;
struct PSDINFO;
class WriterHandle;

// Helpers of psdwriter.cpp (anonymous namespace): CheckFormatForPSD accepts A8R8G8B8 and R8G8B8, the two formats
// IdentifyPSDFormat knows (4 or 3 channels of 8 bits, color mode 3 = RGB); ProcessLine copies one row of one channel of a locked
// image into a buffer and ProcessChannelData all the rows of a channel (a layer's channel starts with a two byte zero
// compression tag); PSDAddLayer adds the image as a layer of the PSDINFO (name, offset, blend mode, opacity and visibility from the
// meta data) and PSDAddCompositeData adds the flattened composite image. The parameters the PDB leaves unnamed (unused in the
// binary: the last argument of ProcessLine, the second format of IdentifyPSDFormat, the meta data and last argument of
// PSDAddCompositeData) are named psd, unused, meta and unused.
namespace {

struct PSDBuffers;

bool CheckFormatForPSD(Image::Format format);

void ProcessLine(int channel, PSDBuffers &buf, int width, int row, int bypp, Image::Locked &lock, PSDINFO *psd);

void ProcessChannelData(int chan, unsigned char *&running, int width, int height, int bypp, Image::Locked &lock, PSDINFO *psd, bool islayer, bool hasAlpha);

void IdentifyPSDFormat(Image::Format format, Image::Format unused, int &channels, int &depth, int &mode);

bool PSDAddLayer(PSDINFO *psd, Meta *meta, Image &image, int framenum, int framecount);

bool PSDAddCompositeData(WriterHandle &handle, PSDINFO *psd, Meta *meta, Image &image, int unused);

} // namespace
} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_PSDWRITER_H
