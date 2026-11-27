// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DxtCompress, the image filter that compresses A8R8G8B8 images to DXTn or DXN, and its About
/// (DxtCompressAbout). Functions sit on their PDB lines: the asserts and messages pass __LINE__.

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/dxtcompress.h"
#include "rw/graphics/imageoperate/result.h"

#include "private_dxtcommon.h"




namespace {
/**
  \brief Compresses an A8R8G8B8 image into a DXTn or DXN image of the same size, block by block.
  \param out           The output image (dxtFormat, the input's size, mipmap levels and slices).
  \param in            The A8R8G8B8 input image.
  \param dxtFormat     The format of out.
  \param dxtBlockSize  The size of a compressed 4x4 block: 8 bytes (DXT1) or 16.
  \return              0.
*/
// 0x83475100
int A8R8G8B8_to_DXT(rw::graphics::imageoperate::Image &out, const rw::graphics::imageoperate::Image &in, rw::graphics::imageoperate::Image::Format dxtFormat, unsigned int dxtBlockSize)
{
    using namespace rw::graphics::imageoperate;

    typedef ArgbTemplate<unsigned char, unsigned int, 255> Argb;

    // The 4x4 block for the partial blocks at the right and bottom edges of a level whose width or
    // height is not a multiple of 4: RwDxtExpandToBlockSize copies the texels the level has into
    // it and fills the rest of the block with their average colour.
    Argb edgeBlock[16];
    const unsigned int edgeBlockPitch = 4 * sizeof(Argb);

    Image::Locked inLock;
    Image::Locked outLock;
    int result;

    // Each mipmap level is compressed on its own. Input rows are inLock.pitch bytes apart, output
    // rows of blocks outLock.pitch bytes; volume slices sliceOffset bytes. Only the first face of a
    // cube map is compressed.
    for (unsigned int mipLevel = 0; mipLevel < in.GetNumMipmapLevels(); ++mipLevel)
    {
        result = in.Lock(Image::LOCK_READ, inLock, mipLevel, Image::CUBEFACES_FIRST);
        rwASSERT(RW_SUCCEEDED(result));
        result = out.Lock(Image::LOCK_WRITE, outLock, mipLevel, Image::CUBEFACES_FIRST);
        rwASSERT(RW_SUCCEEDED(result));

        // The level's size (at least one texel each way) in whole blocks and leftover texels.
        unsigned int width = in.GetWidth() >> mipLevel;
        width = (width > 1) ? width : 1;
        unsigned int height = in.GetHeight() >> mipLevel;
        height = (height > 1) ? height : 1;

        const unsigned int numBlockRows = height / 4;
        const unsigned int numExtraRows = height % 4;
        const unsigned int numBlockColumns = width / 4;
        const unsigned int numExtraColumns = width % 4;

        const unsigned char *srcSlice = static_cast<const unsigned char *>(inLock.pixels);
        unsigned char *dstSlice = static_cast<unsigned char *>(outLock.pixels);

        for (unsigned int slice = 0; slice < inLock.volumeDepth; ++slice)
        {
            const unsigned char *srcRow = srcSlice;
            unsigned char *dstRow = dstSlice;

            // The rows of whole blocks, each ending with a partial block when the width is not a
            // multiple of 4.
            for (unsigned int blockRow = 0; blockRow < numBlockRows; ++blockRow)
            {
                const Argb *src = reinterpret_cast<const Argb *>(srcRow);
                unsigned char *dst = dstRow;

                for (unsigned int blockColumn = 0; blockColumn < numBlockColumns; ++blockColumn)
                {
                    RwDxtCompress(dxtFormat, reinterpret_cast<void **>(dst), src, inLock.pitch);
                    dst += dxtBlockSize;
                    src += 4;
                }

                if (numExtraColumns != 0)
                {
                    RwDxtExpandToBlockSize(edgeBlock, edgeBlockPitch, src, inLock.pitch, numExtraColumns, 4);
                    RwDxtCompress(dxtFormat, reinterpret_cast<void **>(dst), edgeBlock, edgeBlockPitch);
                }

                // The next row of blocks starts four texel rows down.
                srcRow += 4 * inLock.pitch;
                dstRow += outLock.pitch;
            }

            // The partial row of blocks at the bottom, when the height is not a multiple of 4.
            if (numExtraRows != 0)
            {
                const Argb *src = reinterpret_cast<const Argb *>(srcRow);
                unsigned char *dst = dstRow;

                for (unsigned int blockColumn = 0; blockColumn < numBlockColumns; ++blockColumn)
                {
                    RwDxtExpandToBlockSize(edgeBlock, edgeBlockPitch, src, inLock.pitch, 4, numExtraRows);
                    RwDxtCompress(dxtFormat, reinterpret_cast<void **>(dst), edgeBlock, edgeBlockPitch);
                    dst += dxtBlockSize;
                    src += 4;
                }

                if (numExtraColumns != 0)
                {
                    RwDxtExpandToBlockSize(edgeBlock, edgeBlockPitch, src, inLock.pitch, numExtraColumns, numExtraRows);
                    RwDxtCompress(dxtFormat, reinterpret_cast<void **>(dst), edgeBlock, edgeBlockPitch);
                }
            }

            srcSlice += inLock.sliceOffset;
            dstSlice += outLock.sliceOffset;
        }

        in.Unlock(inLock);
        out.Unlock(outLock);
    }

    return 0;
}
























/// The About of the DxtCompress filter (gDxtCompressAbout): an official pipeline filter that writes
/// to an output image, needs no memory pool and compresses A8R8G8B8 images only.
class DxtCompressAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    /// Destroys the About (nothing to release).
    virtual ~DxtCompressAbout()
    {
    }


    /// The filter needs no memory pool.
    virtual bool RequiresMemoryPool() const
    {
        return false;
    }

    /// The filter writes to an output image.
    virtual bool RequiresOutputImage() const
    {
        return true;
    }

    /// The filter is an official pipeline (tools-side) filter.
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_PIPELINE;
    }

    /// Only A8R8G8B8 images can be compressed.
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
};

DxtCompressAbout gDxtCompressAbout;  ///< The About that every DxtCompress returns.

} // namespace






namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter with its default format, FORMAT_DXT1.
*/
// 0x8344E8B8
DxtCompress::DxtCompress()
: mDxtFormat(Image::FORMAT_DXT1)
{
}





/**
  \brief Constructs a copy of a filter (its format).
  \param other  The filter to copy.
*/
// 0x8344E8C8
DxtCompress::DxtCompress(const DxtCompress &other)
: mDxtFormat(other.mDxtFormat)
{
}



/**
  \brief Destroys the filter (nothing to release).
*/
// 0x8344E8D8
DxtCompress::~DxtCompress()
{
}





/**
  \brief Copies the format of another filter.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x8344E8E0
DxtCompress &DxtCompress::operator=(const DxtCompress &other)
{
    if (this != &other)
    {
        mDxtFormat = other.mDxtFormat;
    }

    return *this;
}






// The results of the filter functions besides 0 (success) and -1 (a bad argument) are the shared
// kResult* codes of rw/graphics/imageoperate/result.h.








/**
  \brief Describes the image Apply makes of an input image: the input's size, mipmap levels and
         type in the filter's format, at the default pitch.
  \param desc   Gets the description.
  \param image  The input image.
  \return       0; -1 when desc is NULL; kResultUnsupportedFormat when the input is not A8R8G8B8.
*/
// 0x83462DA8
int DxtCompress::GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image) const
{
    if (desc == NULL)
    {
        return -1;
    }

    if (!About().IsSupported(image.GetFormat()))
    {
        return kResultUnsupportedFormat;
    }

    *desc = image.GetImageDescriptor();
    desc->SetPitch(0);
    desc->SetFormat(mDxtFormat);

    return 0;
}








/**
  \brief Gets the About of the filter.
  \return  gDxtCompressAbout.
*/
// 0x8344E8F8
const IFilterAbout &DxtCompress::About() const
{
    return gDxtCompressAbout;
}






/**
  \brief Compresses an A8R8G8B8 image into the output image, made as GetOutputImageDescriptor
         describes.
  \param out  The output image.
  \param in   The A8R8G8B8 input image.
  \return     0; kResultNoSourceImage or kResultNoDestinationImage when an image is not valid,
              kResultUnsupportedFormat when in is not A8R8G8B8, kResultBadOutputImage when out
              does not fit, -1 for an unknown filter format.
*/
// 0x83475450
int DxtCompress::Apply(Image &out, const Image &in) const
{
    Image::Descriptor validOutputDescriptor;

    // The images are checked first. The problems are reported as messages and results, not
    // asserted: they depend on the caller's images.




    if (!in.IsValid())
    {
        rwMESSAGE(("Attempt to compress a non existent source image"));
        return kResultNoSourceImage;
    }
    if (!out.IsValid())
    {
        rwMESSAGE(("Attempt to compress into a non existent destination image"));
        return kResultNoDestinationImage;
    }
    if (in.GetFormat() != Image::FORMAT_A8R8G8B8)
    {
        rwMESSAGE(("Attempt to compress from an unsupported image format"));
        return kResultUnsupportedFormat;
    }

    // The output must be exactly what GetOutputImageDescriptor makes of the input.

    if ((GetOutputImageDescriptor(&validOutputDescriptor, in) < 0) || (validOutputDescriptor != out.GetImageDescriptor()))
    {
        rwMESSAGE(("Attempt to compress into an unsupported image"));
        return kResultBadOutputImage;
    }













    // The block size of the format: 8 bytes for DXT1 (two colours and 16 2-bit indices), 16 for
    // the others (an alpha block and a colour block, or DXN's two single-channel blocks).
    switch (mDxtFormat)
    {
    case Image::FORMAT_DXT1:
    case Image::FORMAT_DXT1_SWAPPED:
        return A8R8G8B8_to_DXT(out, in, mDxtFormat, 8);

    case Image::FORMAT_DXN:
    case Image::FORMAT_DXT2:
    case Image::FORMAT_DXT2_SWAPPED:
    case Image::FORMAT_DXT3:
    case Image::FORMAT_DXT3_SWAPPED:
    case Image::FORMAT_DXT4:
    case Image::FORMAT_DXT4_SWAPPED:
    case Image::FORMAT_DXT5:
    case Image::FORMAT_DXT5_SWAPPED:
        return A8R8G8B8_to_DXT(out, in, mDxtFormat, 16);

    default:
        // SetDxtFormat asserts on other formats but still stores them.
        rwASSERTM(0, ("Unknown image format specified: %d.", mDxtFormat));
        return -1;
    }
}





/**
  \brief Gets the format the filter compresses to.
  \return  The format (FORMAT_DXT1 by default).
*/
// 0x8344E908
Image::Format DxtCompress::GetDxtFormat() const
{
    return mDxtFormat;
}



/**
  \brief Sets the format the filter compresses to.
  \param dxtFormat  A DXTn or DXN format, plain or byte-swapped.
*/
// 0x8344E910
void DxtCompress::SetDxtFormat(Image::Format dxtFormat)
{
    // Another format is stored all the same (Apply then fails).
    rwASSERT((dxtFormat == Image::FORMAT_DXN) ||
             (dxtFormat == Image::FORMAT_DXT1) ||
             (dxtFormat == Image::FORMAT_DXT1_SWAPPED) ||
             (dxtFormat == Image::FORMAT_DXT2) ||
             (dxtFormat == Image::FORMAT_DXT2_SWAPPED) ||
             (dxtFormat == Image::FORMAT_DXT3) ||
             (dxtFormat == Image::FORMAT_DXT3_SWAPPED) ||
             (dxtFormat == Image::FORMAT_DXT4) ||
             (dxtFormat == Image::FORMAT_DXT4_SWAPPED) ||
             (dxtFormat == Image::FORMAT_DXT5) ||
             (dxtFormat == Image::FORMAT_DXT5_SWAPPED));
    mDxtFormat = dxtFormat;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
