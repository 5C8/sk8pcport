// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ColorReduce: image filter that reduces an image to a palette of its most representative colours.

#ifndef RW_GRAPHICS_IMAGEOPERATE_COLORREDUCE_H
#define RW_GRAPHICS_IMAGEOPERATE_COLORREDUCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ifilterabout.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"

namespace rw {
namespace graphics {
namespace imageoperate {

class ImageList;

/// Image filter that fills a palette image with the colours that best represent an image list: 256 entries of format
/// A8R8G8B8 (the only palette format supported) by default, chosen by the PQ technique (QuantizePQ clusters the pixels
/// with Gst::Cluster4DVectors). The filter's About is the anonymous-namespace class ColorReduceAbout.
class ColorReduce
{
public:
    /// Quantization technique; TECHNIQUE_PQ is the only one, the second value only forces a 32-bit enum.
    enum Technique
    {
        TECHNIQUE_PQ = 0,
        TECHNIQUE_FORCEENUMSIZEINT = 2147483647,
    };

private:
    unsigned int mNumPaletteEntries;
    Image::Format mPaletteFormat;
    ColorReduce::Technique mTechnique;

public:
    ColorReduce(const ColorReduce &other);

    ColorReduce();

    ~ColorReduce();

    ColorReduce &operator=(const ColorReduce &other);

    int GetMemoryPoolDescriptor(rw::ResourceDescriptor *desc, const ImageList &formal);

    int GetOutputImageDescriptor(Image::Descriptor *desc, const ImageList &formal);

    const IFilterAbout &About() const;

    int Apply(Image &out, const ImageList &in, const rw::Resource &formal);

    unsigned int GetNumPaletteEntries() const;

    const Image::Format &GetPaletteFormat() const;

    const ColorReduce::Technique &GetTechnique() const;

    int SetNumPaletteEntries(unsigned int numEntries);

    int SetPaletteFormat(const Image::Format &paletteFormat);

    int SetTechnique(const ColorReduce::Technique &technique);

private:
    static int QuantizePQ(ArgbTemplate<unsigned char,unsigned int,255> *palette, unsigned int paletteSize, const ImageList &imageList);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

namespace {

// Smallest power of two that is not less than num.
unsigned int CeilPow2(unsigned int num);

}

#endif // RW_GRAPHICS_IMAGEOPERATE_COLORREDUCE_H
