// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CopyRectangle, the image filter that copies a rectangle of a source image into an image of the same
/// format in place (whole compression blocks), and its About (CopyRectangleAbout).

#include "rw/core/debug/debug.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/copyrectangle.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/math/fpu/scalar.h"
#include "source/filter/modules/blend/private_rectangle.h"
#include <eabase/eabase.h>
#include <string.h>

namespace {

/// Copies blocksHigh rows of blocksWide blocks of blockSize bytes from srcPixels to dstPixels (rows
/// srcPitch and dstPitch bytes apart); source and destination rows must not overlap.
// 0x8344DAC0
static void CopyRectangleImplementation(const unsigned char *srcPixels, unsigned char *dstPixels,
                                        unsigned int srcPitch, unsigned int dstPitch, unsigned int blocksWide,
                                        unsigned int blocksHigh, unsigned int blockSize)




{
    for (unsigned int row = 0; row < blocksHigh; ++row)
    {


        RwMemcpy(dstPixels, srcPixels, blocksWide * blockSize);
        srcPixels += srcPitch;
        dstPixels += dstPitch;
    }
}

} // namespace

/// The formats the copy filter copies (every format but the paletted ones' palettes need nothing
/// special: whole blocks are copied byte by byte).
static const rw::graphics::imageoperate::Image::Format COPYRECTANGLESUPPORTEDFORMATS[] = {
    rw::graphics::imageoperate::Image::FORMAT_A16B16G16R16,
    rw::graphics::imageoperate::Image::FORMAT_A16B16G16R16F,
    rw::graphics::imageoperate::Image::FORMAT_A16L16,
    rw::graphics::imageoperate::Image::FORMAT_A16R16G16B16,
    rw::graphics::imageoperate::Image::FORMAT_A1B5G5R5,
    rw::graphics::imageoperate::Image::FORMAT_A1R5G5B5,
    rw::graphics::imageoperate::Image::FORMAT_A2B10G10R10,
    rw::graphics::imageoperate::Image::FORMAT_A2R10G10B10,
    rw::graphics::imageoperate::Image::FORMAT_A2W10V10U10,
    rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F,
    rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F,
    rw::graphics::imageoperate::Image::FORMAT_A4L4,
    rw::graphics::imageoperate::Image::FORMAT_A4R4G4B4,
    rw::graphics::imageoperate::Image::FORMAT_A8,
    rw::graphics::imageoperate::Image::FORMAT_A8B8G8R8,
    rw::graphics::imageoperate::Image::FORMAT_A8L8,
    rw::graphics::imageoperate::Image::FORMAT_A8P8,
    rw::graphics::imageoperate::Image::FORMAT_A8R3G3B2,
    rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8,
    rw::graphics::imageoperate::Image::FORMAT_B8G8R8,
    rw::graphics::imageoperate::Image::FORMAT_B8G8R8A8,
    rw::graphics::imageoperate::Image::FORMAT_CxV8U8,
    rw::graphics::imageoperate::Image::FORMAT_D15S1,
    rw::graphics::imageoperate::Image::FORMAT_D16,
    rw::graphics::imageoperate::Image::FORMAT_D24FS8,
    rw::graphics::imageoperate::Image::FORMAT_D24S8,
    rw::graphics::imageoperate::Image::FORMAT_D24X4S4,
    rw::graphics::imageoperate::Image::FORMAT_D24X8,
    rw::graphics::imageoperate::Image::FORMAT_D32,
    rw::graphics::imageoperate::Image::FORMAT_DXN,
    rw::graphics::imageoperate::Image::FORMAT_DXT1,
    rw::graphics::imageoperate::Image::FORMAT_DXT1_SWAPPED,
    rw::graphics::imageoperate::Image::FORMAT_DXT2,
    rw::graphics::imageoperate::Image::FORMAT_DXT2_SWAPPED,
    rw::graphics::imageoperate::Image::FORMAT_DXT3,
    rw::graphics::imageoperate::Image::FORMAT_DXT3_SWAPPED,
    rw::graphics::imageoperate::Image::FORMAT_DXT4,
    rw::graphics::imageoperate::Image::FORMAT_DXT4_SWAPPED,
    rw::graphics::imageoperate::Image::FORMAT_DXT5,
    rw::graphics::imageoperate::Image::FORMAT_DXT5_SWAPPED,
    rw::graphics::imageoperate::Image::FORMAT_F16,
    rw::graphics::imageoperate::Image::FORMAT_F24S8,
    rw::graphics::imageoperate::Image::FORMAT_G16R16,
    rw::graphics::imageoperate::Image::FORMAT_G16R16F,
    rw::graphics::imageoperate::Image::FORMAT_G32R32F,
    rw::graphics::imageoperate::Image::FORMAT_G8B8,
    rw::graphics::imageoperate::Image::FORMAT_G8R8,
    rw::graphics::imageoperate::Image::FORMAT_G8R8_G8B8,
    rw::graphics::imageoperate::Image::FORMAT_INDEX16,
    rw::graphics::imageoperate::Image::FORMAT_INDEX32,
    rw::graphics::imageoperate::Image::FORMAT_L16,
    rw::graphics::imageoperate::Image::FORMAT_L1,
    rw::graphics::imageoperate::Image::FORMAT_L4,
    rw::graphics::imageoperate::Image::FORMAT_L6V5U5,
    rw::graphics::imageoperate::Image::FORMAT_L8,
    rw::graphics::imageoperate::Image::FORMAT_MULTI2_ARGB8,
    rw::graphics::imageoperate::Image::FORMAT_P4,
    rw::graphics::imageoperate::Image::FORMAT_P4HH,
    rw::graphics::imageoperate::Image::FORMAT_P4HL,
    rw::graphics::imageoperate::Image::FORMAT_P8,
    rw::graphics::imageoperate::Image::FORMAT_P8H,
    rw::graphics::imageoperate::Image::FORMAT_Q16W16V16U16,
    rw::graphics::imageoperate::Image::FORMAT_Q4W4V4U4,
    rw::graphics::imageoperate::Image::FORMAT_Q8W8V8U8,
    rw::graphics::imageoperate::Image::FORMAT_R16F,
    rw::graphics::imageoperate::Image::FORMAT_R32F,
    rw::graphics::imageoperate::Image::FORMAT_R3G3B2,
    rw::graphics::imageoperate::Image::FORMAT_R4G4B4,
    rw::graphics::imageoperate::Image::FORMAT_R4G4B4A4,
    rw::graphics::imageoperate::Image::FORMAT_R5G5B5A1,
    rw::graphics::imageoperate::Image::FORMAT_R5G6B5,
    rw::graphics::imageoperate::Image::FORMAT_R6G5B5,
    rw::graphics::imageoperate::Image::FORMAT_R8B8,
    rw::graphics::imageoperate::Image::FORMAT_R8G8_B8G8,
    rw::graphics::imageoperate::Image::FORMAT_R8G8B8,
    rw::graphics::imageoperate::Image::FORMAT_R8G8B8A8,
    rw::graphics::imageoperate::Image::FORMAT_UYVY,
    rw::graphics::imageoperate::Image::FORMAT_V16U16,
    rw::graphics::imageoperate::Image::FORMAT_V8U8,
    rw::graphics::imageoperate::Image::FORMAT_X1R5G5B5,
    rw::graphics::imageoperate::Image::FORMAT_X4R4G4B4,
    rw::graphics::imageoperate::Image::FORMAT_X8B8G8R8,
    rw::graphics::imageoperate::Image::FORMAT_X8L8V8U8,
    rw::graphics::imageoperate::Image::FORMAT_X8R8G8B8,
    rw::graphics::imageoperate::Image::FORMAT_Z16,
    rw::graphics::imageoperate::Image::FORMAT_Z24,
    rw::graphics::imageoperate::Image::FORMAT_Z32
};

namespace {

/// The About of the CopyRectangle filter (gCopyRectangleAbout): an official runtime filter that works
/// in place without a memory pool, for the COPYRECTANGLESUPPORTEDFORMATS.
class CopyRectangleAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    /// The number of COPYRECTANGLESUPPORTEDFORMATS.
    static const int sNumSupportedFormats =
        sizeof(COPYRECTANGLESUPPORTEDFORMATS) / sizeof(COPYRECTANGLESUPPORTEDFORMATS[0]);

    // 0x83460500
    virtual ~CopyRectangleAbout()




    {
    }

    // 0x83460520
    virtual bool RequiresMemoryPool() const

    {
        return false;
    }

    // 0x83460528
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    // 0x83460530
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x83460538
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        for (int i = 0; i < sNumSupportedFormats; ++i)
        {
            if (COPYRECTANGLESUPPORTEDFORMATS[i] == type)
            {
                return true;
            }
        }

        return false;
    }

    // 0x83460578
    virtual int GetNumImageTypes() const

    {
        return sNumSupportedFormats;
    }

    // 0x83460580
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {
        // GetNumImageTypes is sNumSupportedFormats.
        rwASSERT((index >= 0) && (index < sNumSupportedFormats));
        return COPYRECTANGLESUPPORTEDFORMATS[index];
    }
};

/// The About that every CopyRectangle returns (0x841FBB90: its dynamic initializer).


CopyRectangleAbout gCopyRectangleAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter with an empty rectangle at (0, 0) and no source image.
*/
// 0x83472D00
CopyRectangle::CopyRectangle()
: mDstX(0),
  mDstY(0),
  mSrcX(0),
  mSrcY(0),
  mWidth(0),
  mHeight(0)



















{
}

/**
  \brief Copies a filter's settings (the source image refers to the same pixels).
  \param other  The filter to copy.
*/
// 0x83472D70
CopyRectangle::CopyRectangle(const CopyRectangle &other)
: mDstX(other.mDstX),
  mDstY(other.mDstY),
  mSrcX(other.mSrcX),
  mSrcY(other.mSrcY),
  mWidth(other.mWidth),
  mHeight(other.mHeight)




{
    mSourceImage = other.mSourceImage;
}

/**
  \brief Destroys the filter (the source pixels are not owned).
*/
// 0x8344DB78
CopyRectangle::~CopyRectangle()






{
}

/**
  \brief Assigns another filter's settings (the source image refers to the same pixels).
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x83460650
CopyRectangle &CopyRectangle::operator=(const CopyRectangle &other)



{
    if (this != &other)
    {
        mDstX = other.mDstX;
        mDstY = other.mDstY;
        mSrcX = other.mSrcX;
        mSrcY = other.mSrcY;
        mWidth = other.mWidth;
        mHeight = other.mHeight;
        mSourceImage = other.mSourceImage;
    }

    return *this;
}

/**
  \brief Gets the filter's About.
  \return  gCopyRectangleAbout.
*/
// 0x8344DB80
const IFilterAbout &CopyRectangle::About() const


{
    return gCopyRectangleAbout;
}

/**
  \brief Copies the mWidth x mHeight rectangle at (mSrcX, mSrcY) of the source image to (mDstX, mDstY)
         of image (top mipmap level, cube face 0, first volume slice); both rectangles are clipped to
         their images and the smaller size is copied. The rectangles must be aligned to the format's
         blocks (asserted only).
  \param image  The destination image (the source image's format).
  \return       The result of the Locks (0 on success, also when nothing is left after clipping);
                -3000 when image has no pixels, -3040 without a source image or with a different
                format.
*/
// 0x83472E50
int CopyRectangle::Apply(Image &image)


{
    // Apply's results besides 0 and the Lock results (the names are this file's).
    enum { kResultNoDestinationImage = -3000, kResultBadSourceImage = -3040 };

    Rectangle srcRect(mSrcX, mSrcY, mWidth, mHeight);
    Rectangle dstRect(mDstX, mDstY, mWidth, mHeight);

    if (!image.IsValid())
    {







        rwMESSAGE(("Attempt to copy to a non-existent destination image"));
        return kResultNoDestinationImage;
    }
    if (!mSourceImage.IsValid())
    {
        rwMESSAGE(("Attempt to copy from a non-existent source image"));
        return kResultBadSourceImage;
    }
    if (image.GetFormat() != mSourceImage.GetFormat())
    {
        rwMESSAGE(("Source and destination images must have the same Image::Format"));
        return kResultBadSourceImage;
    }

    // Clip each rectangle to its image and copy the size both allow.
    srcRect.ClipToRectangle(Rectangle(0, 0, mSourceImage.GetWidth(0), mSourceImage.GetHeight(0)));
    dstRect.ClipToRectangle(Rectangle(0, 0, image.GetWidth(0), image.GetHeight(0)));

    const unsigned int width = rw::math::fpu::Min(srcRect.Width(), dstRect.Width());
    const unsigned int height = rw::math::fpu::Min(srcRect.Height(), dstRect.Height());

    if ((width == 0) || (height == 0))
    {
        return 0;
    }

    // Compressed formats are copied in whole blocks.
    ImageFormatInfo::BlockDesc blockDesc;
    ImageFormatInfo::GetBlockDescription(&blockDesc, image.GetFormat());





    rwASSERTM(width % blockDesc.numHorizontalPixels == 0, ("Rectangle width must be a multiple of the block width"));
    rwASSERTM(height % blockDesc.numVerticalPixels == 0, ("Rectangle height must be a multiple of the block height"));
    rwASSERTM(srcRect.X() % blockDesc.numHorizontalPixels == 0, ("Left edge of source rectangle must be aligned to the block width"));
    rwASSERTM(srcRect.Y() % blockDesc.numVerticalPixels == 0, ("Top edge of source rectangle must be aligned to the block height"));
    rwASSERTM(dstRect.X() % blockDesc.numHorizontalPixels == 0, ("Left edge of destination rectangle must be aligned to the block width"));
    rwASSERTM(dstRect.Y() % blockDesc.numVerticalPixels == 0, ("Top edge of destination rectangle must be aligned to the block height"));

    Image::Locked srcLock;
    int result = mSourceImage.Lock(Image::LOCK_READ, srcLock, 0, Image::CUBEFACES_FIRST);
    if (result >= 0)
    {
        Image::Locked dstLock;

        result = image.Lock(Image::LOCK_WRITE, dstLock, 0, Image::CUBEFACES_FIRST);
        if (result >= 0)
        {
            const unsigned char *srcPixels = static_cast<const unsigned char *>(srcLock.pixels) +
                                             (srcRect.Y() / blockDesc.numVerticalPixels) * srcLock.pitch +
                                             (srcRect.X() / blockDesc.numHorizontalPixels) * blockDesc.sizeInBytes;
            unsigned char *dstPixels = static_cast<unsigned char *>(dstLock.pixels) +
                                       (dstRect.Y() / blockDesc.numVerticalPixels) * dstLock.pitch +
                                       (dstRect.X() / blockDesc.numHorizontalPixels) * blockDesc.sizeInBytes;

            CopyRectangleImplementation(srcPixels, dstPixels, srcLock.pitch, dstLock.pitch,
                                        width / blockDesc.numHorizontalPixels, height / blockDesc.numVerticalPixels,
                                        blockDesc.sizeInBytes);

            image.Unlock(dstLock);
        }

        mSourceImage.Unlock(srcLock);
    }

    return result;
}

/**
  \brief Gets the left edge of the source rectangle.
  \return  The x coordinate.
*/
// 0x8344DB90
int CopyRectangle::GetSourceX() const
















{
    return mSrcX;
}

/**
  \brief Gets the top edge of the source rectangle.
  \return  The y coordinate.
*/
// 0x8344DB98
int CopyRectangle::GetSourceY() const

{
    return mSrcY;
}

/**
  \brief Gets the left edge of the destination rectangle.
  \return  The x coordinate.
*/
// 0x8344DBA0
int CopyRectangle::GetDestinationX() const

{
    return mDstX;
}

/**
  \brief Gets the top edge of the destination rectangle.
  \return  The y coordinate.
*/
// 0x8344DBA8
int CopyRectangle::GetDestinationY() const

{
    return mDstY;
}

/**
  \brief Gets the width of the rectangle.
  \return  The width in pixels.
*/
// 0x8344DBB0
unsigned int CopyRectangle::GetWidth() const

{
    return mWidth;
}

/**
  \brief Gets the height of the rectangle.
  \return  The height in pixels.
*/
// 0x8344DBB8
unsigned int CopyRectangle::GetHeight() const

{
    return mHeight;
}

/**
  \brief Gets the source image.
  \return  The image (referring to the caller's pixels).
*/
// 0x8344DBC0
const Image &CopyRectangle::GetSourceImage() const

{
    return mSourceImage;
}

/**
  \brief Sets the left edge of the source rectangle.
  \param x  The x coordinate.
*/
// 0x8344DBC8
void CopyRectangle::SetSourceX(int x)

{
    mSrcX = x;
}

/**
  \brief Sets the top edge of the source rectangle.
  \param y  The y coordinate.
*/
// 0x8344DBD0
void CopyRectangle::SetSourceY(int y)


{
    mSrcY = y;
}

/**
  \brief Sets the left edge of the destination rectangle.
  \param x  The x coordinate.
*/
// 0x8344DBD8
void CopyRectangle::SetDestinationX(int x)


{
    mDstX = x;
}

/**
  \brief Sets the top edge of the destination rectangle.
  \param y  The y coordinate.
*/
// 0x8344DBE0
void CopyRectangle::SetDestinationY(int y)


{
    mDstY = y;
}

/**
  \brief Sets the width of the rectangle.
  \param width  The width in pixels.
*/
// 0x8344DBE8
void CopyRectangle::SetWidth(unsigned int width)



{
    mWidth = width;
}

/**
  \brief Sets the height of the rectangle.
  \param height  The height in pixels.
*/
// 0x8344DBF0
void CopyRectangle::SetHeight(unsigned int height)


{
    mHeight = height;
}

/**
  \brief Sets the source image (its pixels are referred to, not copied).
  \param sourceImage  The image to copy from.
*/
// 0x834606E8
void CopyRectangle::SetSourceImage(const Image &sourceImage)


{
    mSourceImage = sourceImage;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
