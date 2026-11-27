// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ColorReduce, the image filter that fills a palette image with the colours that best represent an
/// image list, and its About (ColorReduceAbout).
///
/// The asserts and messages pass __LINE__: the functions sit on their lines of the original source
/// (the PDB's), so the line numbers are the ones the game passes.

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/colorreduce.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/imagelist.h"
#include "rw/graphics/imageoperate/result.h"








namespace {

/// The About of the ColorReduce filter (gColorReduceAbout): a pre-release filter that needs a
/// memory pool and an output image (the palette) and reduces A8R8G8B8 images only.
class ColorReduceAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    /// The filter takes a memory pool (GetMemoryPoolDescriptor gives its size).
    virtual bool RequiresMemoryPool() const
    {
        return true;
    }

    /// The filter writes to an output image (the palette).
    virtual bool RequiresOutputImage() const
    {
        return true;
    }

    /// The filter is not an official release.
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_PRERELEASE;
    }



    /// Only A8R8G8B8 images can be reduced.
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        return type == rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8;
    }





    /// One image type is supported (see GetImageType).
    virtual int GetNumImageTypes() const
    {
        return 1;
    }

    /// The supported image types: FORMAT_A8R8G8B8 only (index 0).
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {
        // GetNumImageTypes is 1.
        rwASSERT(index == 0);
        return rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8;
    }

    /// Destroys the About (nothing to release).
    virtual ~ColorReduceAbout()
    {
    }
};

/// The About that every ColorReduce returns.
ColorReduceAbout gColorReduceAbout;








/**
  \brief Gets the smallest power of two that is not less than num (num 0 shifts by 32: 0 on this
         CPU). The game does not call it.
  \param num  The number to round up.
  \return     The power of two.
*/
// 0x8344B458
unsigned int CeilPow2(unsigned int num)
{
    unsigned int shift = 0;

    for (unsigned int bits = num - 1; bits != 0; bits >>= 1)
    {
        ++shift;
    }

    return 1u << shift;
}

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/// The output image has no pixels: this file's name for the filters' -3010 (the other results are
/// the shared ones of rw/graphics/imageoperate/result.h).
enum
{
    kResultBadPixelBuffer = -3010
};


/**
  \brief Constructs the filter with its defaults: a palette of 256 A8R8G8B8 entries, chosen by
         TECHNIQUE_PQ.
*/
// 0x8344B488
ColorReduce::ColorReduce()
: mNumPaletteEntries(256),
  mPaletteFormat(Image::FORMAT_A8R8G8B8),
  mTechnique(TECHNIQUE_PQ)
{
}






/**
  \brief Copies a filter's settings.
  \param other  The filter to copy.
*/
// 0x8344B4A8
ColorReduce::ColorReduce(const ColorReduce &other)
: mNumPaletteEntries(other.mNumPaletteEntries),
  mPaletteFormat(other.mPaletteFormat),
  mTechnique(other.mTechnique)
{
}




/**
  \brief Destroys the filter (nothing to release).
*/
// 0x8344B4C8
ColorReduce::~ColorReduce()
{
}





/**
  \brief Assigns another filter's settings.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x8344B4D0
ColorReduce &ColorReduce::operator=(const ColorReduce &other)
{
    if (this != &other)
    {
        mNumPaletteEntries = other.mNumPaletteEntries;
        mPaletteFormat = other.mPaletteFormat;
        mTechnique = other.mTechnique;
    }
    return *this;
}




















/**
  \brief Gets the memory pool Apply needs: none, since QuantizePQ allocates its own working memory.
  \param desc  Receives the pool's resource descriptor (size 0, alignment 1).
  \return      0, or -1 when desc is NULL.
*/
// 0x83472548
int ColorReduce::GetMemoryPoolDescriptor(rw::ResourceDescriptor *desc, const ImageList &)
{
    // The image list does not change the pool: the quantizer allocates the working memory for
    // its vectors itself, sized by the images, so every technique so far needs an empty pool
    // (RequiresMemoryPool is true all the same).

    if (desc == NULL)
    {
        rwMESSAGE(("Desc must point to a valid image descriptor."));
        return -1;
    }

    switch (mTechnique)
    {
    case TECHNIQUE_PQ:
        // QuantizePQ: no pool.
        break;

    default:
        // A new technique has to give its pool size here; the empty pool below
        // is returned anyway.

        rwASSERTM(0, ("Unknown quantization technique"));
        break;
    }

    *desc = rw::ResourceDescriptor(0, 1);

    return 0;
}















/**
  \brief Gets the descriptor of the output image Apply fills: the palette, one row of
         mNumPaletteEntries texels of the palette format.
  \param desc  Receives the descriptor.
  \return      0; -1 when desc is NULL; kResultBadParameter when the palette has no entries or no
               format.
*/
// 0x83460060
int ColorReduce::GetOutputImageDescriptor(Image::Descriptor *desc, const ImageList &)
{
    if (desc == NULL)
    {
        return -1;
    }

    const unsigned int numPaletteEntries = mNumPaletteEntries;
    int result;

    if (numPaletteEntries < 1)
    {
        result = kResultBadParameter;
    }
    else if (mPaletteFormat == Image::FORMAT_NA)
    {
        result = kResultBadParameter;
    }
    else
    {
        *desc = Image::Descriptor();
        desc->SetWidth(numPaletteEntries);
        desc->SetHeight(1);
        desc->SetFormat(mPaletteFormat);
        result = 0;
    }

    return result;
}





/**
  \brief Gets the About of the filter.
  \return  gColorReduceAbout.
*/
// 0x8344B4F8
const IFilterAbout &ColorReduce::About() const
{
    return gColorReduceAbout;
}










/**
  \brief Fills the output image, a palette made as GetOutputImageDescriptor describes, with the
         mNumPaletteEntries colours that best represent the images of the list.
  \param out  The palette image: at least mNumPaletteEntries texels wide, one high, of the palette
              format.
  \param in   The images to reduce.
  \return     The quantizer's result; kResultBadPixelBuffer when out has no pixels,
              kResultBadOutputImage when out does not fit the palette, kResultBadParameter for an
              unsupported palette size, format or technique.
*/
// 0x83487AA8
int ColorReduce::Apply(Image &out, const ImageList &in, const rw::Resource &)
{
    Image::Locked lock;
    int result;

    // The memory pool is not used (see GetMemoryPoolDescriptor). The output is checked first,
    // then the settings: the palette has to fit in one row of the output and have the output's
    // format, it needs at least one entry, and only A8R8G8B8 palettes can be made. These are
    // reported as messages and results, not asserted: they depend on the caller's images and
    // settings.

    if (out.GetPixelBuffer() == NULL)
    {
        rwMESSAGE(("Attempt to fill null palette"));
        return kResultBadPixelBuffer;
    }

    if ((out.GetWidth(0) < mNumPaletteEntries) || (out.GetHeight(0) > 1))
    {
        rwMESSAGE(("Output image dimensions to not match that of the desired palette"));
        return kResultBadOutputImage;
    }
    if (out.GetFormat() != mPaletteFormat)
    {
        rwMESSAGE(("Output image format does not match that of the desired palette"));
        return kResultBadOutputImage;
    }
    if (mNumPaletteEntries == 0)
    {
        rwMESSAGE(("Invalid palette size"));
        return kResultBadParameter;
    }
    if (mPaletteFormat != Image::FORMAT_A8R8G8B8)
    {
        rwMESSAGE(("Only A8R8G8B8 palette format is currently supported"));
        return kResultBadParameter;
    }

    // The palette entries are the pixels of the output's first face and mipmap level.
    out.SetActiveFace(Image::CUBEFACES_FIRST);
    out.Lock(Image::LOCK_WRITE, lock, 0);

    switch (mTechnique)
    {
    case TECHNIQUE_PQ:
        // Clusters the pixels of the images into mNumPaletteEntries colours.
        result = QuantizePQ(static_cast<ArgbTemplate<unsigned char, unsigned int, 255> *>(lock.pixels),
                            mNumPaletteEntries,
                            in);
        break;

    default:
        // SetTechnique accepts any value.

        rwMESSAGE(("Unsupported quantization technique"));
        result = kResultBadParameter;
        break;
    }

    out.Unlock(lock);

    return result;
}








/**
  \brief Gets the number of palette entries.
  \return  The number of entries (256 by default).
*/
// 0x8344B508
unsigned int ColorReduce::GetNumPaletteEntries() const
{
    return mNumPaletteEntries;
}






/**
  \brief Gets the palette format.
  \return  The format (FORMAT_A8R8G8B8, the only one supported).
*/
// 0x8344B510
const Image::Format &ColorReduce::GetPaletteFormat() const
{
    return mPaletteFormat;
}






/**
  \brief Gets the quantization technique.
  \return  The technique (TECHNIQUE_PQ, the only one).
*/
// 0x8344B518
const ColorReduce::Technique &ColorReduce::GetTechnique() const
{
    return mTechnique;
}













/**
  \brief Sets the number of palette entries.
  \param numEntries  The number of entries; 0 is refused.
  \return            0, or -1 for 0 entries.
*/
// 0x8344B520
int ColorReduce::SetNumPaletteEntries(unsigned int numEntries)
{
    if (numEntries == 0)
    {
        return -1;
    }

    mNumPaletteEntries = numEntries;

    return 0;
}













/**
  \brief Sets the palette format.
  \param paletteFormat  The format; only FORMAT_A8R8G8B8 is accepted.
  \return               0, or -1 for another format.
*/
// 0x8344B540
int ColorReduce::SetPaletteFormat(const Image::Format &paletteFormat)
{
    switch (paletteFormat)
    {
    default:
        rwMESSAGE(("Unsupported palette format"));
        return -1;

    case Image::FORMAT_A8R8G8B8:
        mPaletteFormat = paletteFormat;
        return 0;
    }
}











/**
  \brief Sets the quantization technique (not checked here: Apply refuses an unknown one).
  \param technique  The technique.
  \return           0.
*/
// 0x8344B5C0
int ColorReduce::SetTechnique(const ColorReduce::Technique &technique)
{
    mTechnique = technique;

    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
