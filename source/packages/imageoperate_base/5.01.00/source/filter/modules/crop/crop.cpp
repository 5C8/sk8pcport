// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Crop, the image filter that copies a rectangle of an image (which may reach outside it: filled,
/// clamped, wrapped or mirrored per axis) into an output image, and its About (CropAbout).

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/crop.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/math/fpu/scalar.h"

namespace {

/**
  \brief CROPMODE_FILL: leaves the index as it is (Implement* fill the pixels outside the image with
         the fill colour).
*/
// 0x8344DBF8
void SampleFill(int & /* sindex */, int /* maxsindex */)
{
}

/**
  \brief CROPMODE_CLAMP: limits the index to the image (0 to maxsindex - 1).
  \param sindex     The source index along the axis; receives the clamped one.
  \param maxsindex  The number of pixels along the axis.
*/
// 0x83460730
void SampleClamp(int &sindex, int maxsindex)
{
    sindex = rw::math::fpu::Max(0, rw::math::fpu::Min(maxsindex - 1, sindex));
}

/**
  \brief CROPMODE_WRAP: repeats the image along the axis.
  \param sindex     The source index along the axis; receives the wrapped one.
  \param maxsindex  The number of pixels along the axis.
*/
// 0x8344DC00
void SampleWrap(int &sindex, int maxsindex)
{
    if (sindex < 0)
    {
        // Counted back from the far edge (-1 lands on maxsindex - 2, as the binary computes it).
        sindex = maxsindex - (-sindex % maxsindex) - 1;
    }
    else
    {
        sindex = sindex % maxsindex;
    }
}

/**
  \brief CROPMODE_MIRROR: repeats the image along the axis, mirrored on every other repetition.
  \param sindex     The source index along the axis; receives the mirrored one.
  \param maxsindex  The number of pixels along the axis.
*/
// 0x8344DC68
void SampleMirror(int &sindex, int maxsindex)
{
    // The repetition the index falls in (rounded towards zero); the odd ones are mirrored.
    const int repetition = sindex / maxsindex;

    if (sindex < 0)
    {
        if (repetition & 1)
        {
            sindex = maxsindex - (-sindex % maxsindex) - 1;
        }
        else
        {
            sindex = -sindex % maxsindex;
        }
    }
    else
    {
        int index = sindex % maxsindex;
        if (repetition & 1)
        {
            index = maxsindex - index - 1;
        }
        sindex = index;
    }
}

/**
  \brief Crops one slice of an A8R8G8B8 or L8 (32 bits per texel) image: each destination pixel
         (x, y) reads the source pixel (destPosX + x, destPosY + y), its coordinates mapped by SampleX
         and SampleY; one that is still outside the source gets the fill colour.
  \param source          The source slice's pixels.
  \param dest            The destination slice's pixels.
  \param color           The fill colour.
  \param destPosX        The left edge of the rectangle in the source.
  \param destPosY        The top edge of the rectangle in the source.
  \param srcWidth        The source's width.
  \param destWidth       The rectangle's (destination's) width.
  \param srcHeight       The source's height.
  \param destHeight      The rectangle's (destination's) height.
  \param srcPixelPitch   The distance between source rows in pixels.
  \param destPixelPitch  The distance between destination rows in pixels.
*/
// 0x83458CF8: <SampleFill, SampleFill>
// 0x83458DB0: <SampleFill, SampleWrap>
// 0x83458EB8: <SampleFill, SampleMirror>
// 0x83458FA8: <SampleWrap, SampleFill>
// 0x834590B8: <SampleWrap, SampleWrap>
// 0x83459218: <SampleWrap, SampleMirror>
// 0x83459360: <SampleMirror, SampleFill>
// 0x83459450: <SampleMirror, SampleWrap>
// 0x83459590: <SampleMirror, SampleMirror>
// 0x8346C180: <SampleFill, SampleClamp>
// 0x8346C258: <SampleClamp, SampleFill>
// 0x8346C328: <SampleClamp, SampleClamp>
// 0x8346C420: <SampleClamp, SampleWrap>
// 0x8346C548: <SampleClamp, SampleMirror>
// 0x8346C658: <SampleWrap, SampleClamp>
// 0x8346C788: <SampleMirror, SampleClamp>
template <void (*SampleX)(int &, int), void (*SampleY)(int &, int)>
void ImplementCrop(rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> *source,
                   rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> *dest,
                   const rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> &color,
                   int destPosX, int destPosY, int srcWidth, int destWidth, int srcHeight, int destHeight,
                   unsigned int srcPixelPitch, unsigned int destPixelPitch)
{
    for (int y = 0; y < destHeight; ++y)
    {
        rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> *destPixel = dest;

        for (int x = 0; x < destWidth; ++x)
        {
            int sx = destPosX + x;
            int sy = destPosY + y;

            SampleX(sx, srcWidth);
            SampleY(sy, srcHeight);

            if ((sx < 0) || (sx >= srcWidth) || (sy < 0) || (sy >= srcHeight))
            {
                *destPixel = color;
            }
            else
            {
                *destPixel = source[sy * srcPixelPitch + sx];
            }

            ++destPixel;
        }

        dest += destPixelPitch;
    }
}

/**
  \brief Crops one slice of an A32B32G32R32F image, as ImplementCrop.
  \param source          The source slice's pixels.
  \param dest            The destination slice's pixels.
  \param color           The fill colour.
  \param destPosX        The left edge of the rectangle in the source.
  \param destPosY        The top edge of the rectangle in the source.
  \param srcWidth        The source's width.
  \param destWidth       The rectangle's (destination's) width.
  \param srcHeight       The source's height.
  \param destHeight      The rectangle's (destination's) height.
  \param srcPixelPitch   The distance between source rows in pixels.
  \param destPixelPitch  The distance between destination rows in pixels.
*/
// 0x83459690: <SampleFill, SampleFill>
// 0x83459768: <SampleFill, SampleWrap>
// 0x83459890: <SampleFill, SampleMirror>
// 0x834599A0: <SampleWrap, SampleFill>
// 0x83459AD0: <SampleWrap, SampleWrap>
// 0x83459C50: <SampleWrap, SampleMirror>
// 0x83459DB8: <SampleMirror, SampleFill>
// 0x83459EC8: <SampleMirror, SampleWrap>
// 0x8345A028: <SampleMirror, SampleMirror>
// 0x8346C898: <SampleFill, SampleClamp>
// 0x8346C990: <SampleClamp, SampleFill>
// 0x8346CA80: <SampleClamp, SampleClamp>
// 0x8346CB98: <SampleClamp, SampleWrap>
// 0x8346CCE0: <SampleClamp, SampleMirror>
// 0x8346CE10: <SampleWrap, SampleClamp>
// 0x8346CF60: <SampleMirror, SampleClamp>
template <void (*SampleX)(int &, int), void (*SampleY)(int &, int)>
void ImplementCropFour32BitFloat(rw::graphics::imageoperate::TexelBlock::A32B32G32R32F *source,
                                 rw::graphics::imageoperate::TexelBlock::A32B32G32R32F *dest,
                                 const rw::graphics::imageoperate::TexelBlock::A32B32G32R32F &color,
                                 int destPosX, int destPosY, int srcWidth, int destWidth, int srcHeight,
                                 int destHeight, unsigned int srcPixelPitch, unsigned int destPixelPitch)
{
    for (int y = 0; y < destHeight; ++y)
    {
        rw::graphics::imageoperate::TexelBlock::A32B32G32R32F *destPixel = dest;

        for (int x = 0; x < destWidth; ++x)
        {
            int sx = destPosX + x;
            int sy = destPosY + y;

            SampleX(sx, srcWidth);
            SampleY(sy, srcHeight);

            if ((sx < 0) || (sx >= srcWidth) || (sy < 0) || (sy >= srcHeight))
            {
                *destPixel = color;
            }
            else
            {
                *destPixel = source[sy * srcPixelPitch + sx];
            }

            ++destPixel;
        }

        dest += destPixelPitch;
    }
}

/// The About of the Crop filter (gCropAbout): an official runtime filter that needs an output image
/// and no memory pool, for A8R8G8B8, L8 and A32B32G32R32F images (Apply itself rejects L8).
class CropAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    // 0x83460778
    virtual bool RequiresMemoryPool() const
























    {
        return false;
    }

    // 0x83460780
    virtual bool RequiresOutputImage() const
    {
        return true;
    }

    // 0x83460788
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x83460790
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        if ((type == rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8) ||
            (type == rw::graphics::imageoperate::Image::FORMAT_L8) ||
            (type == rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F))
            return true;
        return false;
    }

    // 0x834607D0
    virtual int GetNumImageTypes() const
    {
        return 3;
    }

    // 0x834607D8
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {

        rwASSERT(index >= 0 && index <= 2);
        if (index == 0)
        {
            return rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8;
        }
        if (index == 1)
        {
            return rw::graphics::imageoperate::Image::FORMAT_L8;
        }

        return rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F;
    }

    // 0x83460758
    virtual ~CropAbout()


    {
    }
};

/// The About that every Crop returns (0x841FBBA0: its dynamic initializer).
CropAbout gCropAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter with an empty rectangle at (0, 0), CROPMODE_FILL on both axes, opaque
         black as the fill colour and zero as the float fill colour.
*/
// 0x834608E8
Crop::Crop()
: mX(0),
  mY(0),
  mWidth(0),
  mHeight(0),
  mColor(0xFF, 0, 0, 0)













{
    mColorFloat.blue = 0.0f;
    mColorFloat.green = 0.0f;
    mXMode = CROPMODE_FILL;
    mColorFloat.red = 0.0f;
    mYMode = CROPMODE_FILL;
    mColorFloat.alpha = 0.0f;
}

/**
  \brief Copies a filter's settings.
  \param other  The filter to copy.
*/
// 0x83460938
Crop::Crop(const Crop &other)
: mX(other.mX),
  mY(other.mY),
  mWidth(other.mWidth),
  mHeight(other.mHeight),
  mColor(other.mColor),
  mColorFloat(other.mColorFloat),
  mXMode(other.mXMode),
  mYMode(other.mYMode)
{
}

/**
  \brief Destroys the filter (nothing to release).
*/
// 0x834609A0
Crop::~Crop()



{
}

/**
  \brief Assigns another filter's settings.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x834609A8
Crop &Crop::operator=(const Crop &other)




{
    if (this != &other)
    {
        mX = other.mX;
        mY = other.mY;
        mWidth = other.mWidth;
        mHeight = other.mHeight;
        mColor = other.mColor;
        mColorFloat = other.mColorFloat;
        mXMode = other.mXMode;
        mYMode = other.mYMode;
    }

    return *this;
}

/**
  \brief Gets the descriptor the output image of Apply must have: the source's, with the rectangle's
         size, one mipmap level, default pitch, L8 for an L8 source, A8R8G8B8 for an A8R8G8B8 one
         and A32B32G32R32F for any other.
  \param desc   Receives the descriptor.
  \param image  The source image.
  \return       0; -1 when desc is NULL, kResultBadSize when the rectangle is empty.
*/
// 0x8344DD18
int Crop::GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image)












{
    // The result besides 0 and -1 (the name is this file's; the other filters share the value).
    enum { kResultBadSize = -3040 };

    if (desc == NULL)
    {
        return -1;
    }

    if ((mWidth < 1) || (mHeight < 1))
    {
        return kResultBadSize;
    }

    Image::Format format;

    if (image.GetFormat() == Image::FORMAT_L8)
    {
        format = Image::FORMAT_L8;
    }
    else if (image.GetFormat() == Image::FORMAT_A8R8G8B8)
    {
        format = Image::FORMAT_A8R8G8B8;
    }
    else
    {
        format = Image::FORMAT_A32B32G32R32F;
    }

    *desc = image.GetImageDescriptor();
    desc->SetWidth(mWidth);
    desc->SetHeight(mHeight);
    desc->SetFormat(format);
    desc->SetPitch(0);
    desc->SetNumMipmapLevels(1);

    return 0;
}

/**
  \brief Gets the filter's About.
  \return  gCropAbout.
*/
// 0x8344DDE0
const IFilterAbout &Crop::About() const





{
    return gCropAbout;
}

/**
  \brief Crops the mWidth x mHeight rectangle at (mX, mY) of the top mipmap level (cube face 0, every
         volume slice) of in into out, reading outside in as mXMode and mYMode say.
  \param out  The output image: it must match GetOutputImageDescriptor's descriptor for in.
  \param in   The source image (A8R8G8B8 or A32B32G32R32F).
  \return     The result of the Locks (0 on success); -3000 when in has no pixels, -3010 when out has
              none, -3020 when in's format is not supported, -3030 when out does not match, -3040
              for a crop mode that is not a CropMode (that slice is skipped).
*/
// 0x83473450
int Crop::Apply(Image &out, const Image &in)








{
    // Apply's results besides 0 and the Lock results (the names are this file's).
    enum { kResultNoSourceImage = -3000, kResultNoDestinationImage = -3010, kResultUnsupportedFormat = -3020,
           kResultUnsupportedOutputImage = -3030, kResultBadCropMode = -3040 };

    typedef ArgbTemplate<unsigned char, unsigned int, 255> Argb;

    Image::Descriptor validOutputDescriptor;

    if (!in.IsValid())
    {




        rwMESSAGE(("Attempt to crop from a non existent image"));
        return kResultNoSourceImage;
    }
    if (!out.IsValid())
    {
        rwMESSAGE(("Attempt to crop into a non existent image"));
        return kResultNoDestinationImage;
    }
    if ((in.GetFormat() != Image::FORMAT_A8R8G8B8) && (in.GetFormat() != Image::FORMAT_A32B32G32R32F))
    {

        rwMESSAGE(("Attempt to crop from an unsupported image format"));
        return kResultUnsupportedFormat;
    }
    if ((GetOutputImageDescriptor(&validOutputDescriptor, in) < 0) ||
        (validOutputDescriptor != out.GetImageDescriptor()))
    {


        rwMESSAGE(("Attempt to crop into an unsupported image"));
        return kResultUnsupportedOutputImage;
    }

    const int destWidth = mWidth;
    const int destHeight = mHeight;
    const int srcWidth = in.GetWidth(0);
    const int srcHeight = in.GetHeight(0);

    Image::Locked srcLock;
    int result = in.Lock(Image::LOCK_READ, srcLock, 0, Image::CUBEFACES_FIRST);
    if (result < 0)
    {
        return result;
    }

    Image::Locked dstLock;
    result = out.Lock(Image::LOCK_WRITE, dstLock, 0, Image::CUBEFACES_FIRST);
    if (result < 0)
    {
        in.Unlock(srcLock);
        return result;
    }

    // GetOutputImageDescriptor gives out the source's number of slices.

















    rwASSERT(srcLock.volumeDepth == dstLock.volumeDepth);

    // The row pitches in pixels.
    const unsigned int srcPixelPitch = (in.GetPitch(0) * 8) / in.GetDepth();
    const unsigned int destPixelPitch = (out.GetPitch(0) * 8) / out.GetDepth();

    for (unsigned int slice = 0; slice < srcLock.volumeDepth; ++slice)
    {
        unsigned char *srcPixels = static_cast<unsigned char *>(srcLock.pixels) + slice * srcLock.sliceOffset;
        unsigned char *dstPixels = static_cast<unsigned char *>(dstLock.pixels) + slice * dstLock.sliceOffset;

        if (in.GetFormat() == Image::FORMAT_A8R8G8B8)
        {
            Argb *source = reinterpret_cast<Argb *>(srcPixels);
            Argb *dest = reinterpret_cast<Argb *>(dstPixels);

            switch (mXMode)
            {
            case CROPMODE_FILL:
                switch (mYMode)
                {
                case CROPMODE_FILL:
                    ImplementCrop<SampleFill, SampleFill>(source, dest, mColor, mX, mY, srcWidth, destWidth,
                                                          srcHeight, destHeight, srcPixelPitch,
                                                          destPixelPitch);
                    break;
                case CROPMODE_CLAMP:
                    ImplementCrop<SampleFill, SampleClamp>(source, dest, mColor, mX, mY, srcWidth, destWidth,
                                                           srcHeight, destHeight, srcPixelPitch,
                                                           destPixelPitch);
                    break;
                case CROPMODE_WRAP:
                    ImplementCrop<SampleFill, SampleWrap>(source, dest, mColor, mX, mY, srcWidth, destWidth,
                                                          srcHeight, destHeight, srcPixelPitch,
                                                          destPixelPitch);
                    break;
                case CROPMODE_MIRROR:
                    ImplementCrop<SampleFill, SampleMirror>(source, dest, mColor, mX, mY, srcWidth,
                                                            destWidth, srcHeight, destHeight, srcPixelPitch,
                                                            destPixelPitch);
                    break;
                default:
                    result = kResultBadCropMode;
                    break;
                }
                break;
            case CROPMODE_CLAMP:
                switch (mYMode)
                {
                case CROPMODE_FILL:
                    ImplementCrop<SampleClamp, SampleFill>(source, dest, mColor, mX, mY, srcWidth, destWidth,
                                                           srcHeight, destHeight, srcPixelPitch,
                                                           destPixelPitch);
                    break;
                case CROPMODE_CLAMP:
                    ImplementCrop<SampleClamp, SampleClamp>(source, dest, mColor, mX, mY, srcWidth,
                                                            destWidth, srcHeight, destHeight, srcPixelPitch,
                                                            destPixelPitch);
                    break;
                case CROPMODE_WRAP:
                    ImplementCrop<SampleClamp, SampleWrap>(source, dest, mColor, mX, mY, srcWidth, destWidth,
                                                           srcHeight, destHeight, srcPixelPitch,
                                                           destPixelPitch);
                    break;
                case CROPMODE_MIRROR:
                    ImplementCrop<SampleClamp, SampleMirror>(source, dest, mColor, mX, mY, srcWidth,
                                                             destWidth, srcHeight, destHeight, srcPixelPitch,
                                                             destPixelPitch);
                    break;
                default:
                    result = kResultBadCropMode;
                    break;
                }
                break;
            case CROPMODE_WRAP:
                switch (mYMode)
                {
                case CROPMODE_FILL:
                    ImplementCrop<SampleWrap, SampleFill>(source, dest, mColor, mX, mY, srcWidth, destWidth,
                                                          srcHeight, destHeight, srcPixelPitch,
                                                          destPixelPitch);
                    break;
                case CROPMODE_CLAMP:
                    ImplementCrop<SampleWrap, SampleClamp>(source, dest, mColor, mX, mY, srcWidth, destWidth,
                                                           srcHeight, destHeight, srcPixelPitch,
                                                           destPixelPitch);
                    break;
                case CROPMODE_WRAP:
                    ImplementCrop<SampleWrap, SampleWrap>(source, dest, mColor, mX, mY, srcWidth, destWidth,
                                                          srcHeight, destHeight, srcPixelPitch,
                                                          destPixelPitch);
                    break;
                case CROPMODE_MIRROR:
                    ImplementCrop<SampleWrap, SampleMirror>(source, dest, mColor, mX, mY, srcWidth,
                                                            destWidth, srcHeight, destHeight, srcPixelPitch,
                                                            destPixelPitch);
                    break;
                default:
                    result = kResultBadCropMode;
                    break;
                }
                break;
            case CROPMODE_MIRROR:
                switch (mYMode)
                {
                case CROPMODE_FILL:
                    ImplementCrop<SampleMirror, SampleFill>(source, dest, mColor, mX, mY, srcWidth,
                                                            destWidth, srcHeight, destHeight, srcPixelPitch,
                                                            destPixelPitch);
                    break;
                case CROPMODE_CLAMP:
                    ImplementCrop<SampleMirror, SampleClamp>(source, dest, mColor, mX, mY, srcWidth,
                                                             destWidth, srcHeight, destHeight, srcPixelPitch,
                                                             destPixelPitch);
                    break;
                case CROPMODE_WRAP:
                    ImplementCrop<SampleMirror, SampleWrap>(source, dest, mColor, mX, mY, srcWidth,
                                                            destWidth, srcHeight, destHeight, srcPixelPitch,
                                                            destPixelPitch);
                    break;
                case CROPMODE_MIRROR:
                    ImplementCrop<SampleMirror, SampleMirror>(source, dest, mColor, mX, mY, srcWidth,
                                                              destWidth, srcHeight, destHeight, srcPixelPitch,
                                                              destPixelPitch);
                    break;
                default:
                    result = kResultBadCropMode;
                    break;
                }
                break;
            default:
                result = kResultBadCropMode;
                break;
            }
        }
        else if (in.GetFormat() == Image::FORMAT_A32B32G32R32F)
        {
            TexelBlock::A32B32G32R32F *source = reinterpret_cast<TexelBlock::A32B32G32R32F *>(srcPixels);
            TexelBlock::A32B32G32R32F *dest = reinterpret_cast<TexelBlock::A32B32G32R32F *>(dstPixels);

            switch (mXMode)
            {
            case CROPMODE_FILL:
                switch (mYMode)
                {
                case CROPMODE_FILL:
                    ImplementCropFour32BitFloat<SampleFill, SampleFill>(source, dest, mColorFloat, mX, mY,
                                                                        srcWidth, destWidth, srcHeight,
                                                                        destHeight, srcPixelPitch,
                                                                        destPixelPitch);
                    break;
                case CROPMODE_CLAMP:
                    ImplementCropFour32BitFloat<SampleFill, SampleClamp>(source, dest, mColorFloat, mX, mY,
                                                                         srcWidth, destWidth, srcHeight,
                                                                         destHeight, srcPixelPitch,
                                                                         destPixelPitch);
                    break;
                case CROPMODE_WRAP:
                    ImplementCropFour32BitFloat<SampleFill, SampleWrap>(source, dest, mColorFloat, mX, mY,
                                                                        srcWidth, destWidth, srcHeight,
                                                                        destHeight, srcPixelPitch,
                                                                        destPixelPitch);
                    break;
                case CROPMODE_MIRROR:
                    ImplementCropFour32BitFloat<SampleFill, SampleMirror>(source, dest, mColorFloat, mX, mY,
                                                                          srcWidth, destWidth, srcHeight,
                                                                          destHeight, srcPixelPitch,
                                                                          destPixelPitch);
                    break;
                default:
                    result = kResultBadCropMode;
                    break;
                }
                break;
            case CROPMODE_CLAMP:
                switch (mYMode)
                {
                case CROPMODE_FILL:
                    ImplementCropFour32BitFloat<SampleClamp, SampleFill>(source, dest, mColorFloat, mX, mY,
                                                                         srcWidth, destWidth, srcHeight,
                                                                         destHeight, srcPixelPitch,
                                                                         destPixelPitch);
                    break;
                case CROPMODE_CLAMP:
                    ImplementCropFour32BitFloat<SampleClamp, SampleClamp>(source, dest, mColorFloat, mX, mY,
                                                                          srcWidth, destWidth, srcHeight,
                                                                          destHeight, srcPixelPitch,
                                                                          destPixelPitch);
                    break;
                case CROPMODE_WRAP:
                    ImplementCropFour32BitFloat<SampleClamp, SampleWrap>(source, dest, mColorFloat, mX, mY,
                                                                         srcWidth, destWidth, srcHeight,
                                                                         destHeight, srcPixelPitch,
                                                                         destPixelPitch);
                    break;
                case CROPMODE_MIRROR:
                    ImplementCropFour32BitFloat<SampleClamp, SampleMirror>(source, dest, mColorFloat, mX, mY,
                                                                           srcWidth, destWidth, srcHeight,
                                                                           destHeight, srcPixelPitch,
                                                                           destPixelPitch);
                    break;
                default:
                    result = kResultBadCropMode;
                    break;
                }
                break;
            case CROPMODE_WRAP:
                switch (mYMode)
                {
                case CROPMODE_FILL:
                    ImplementCropFour32BitFloat<SampleWrap, SampleFill>(source, dest, mColorFloat, mX, mY,
                                                                        srcWidth, destWidth, srcHeight,
                                                                        destHeight, srcPixelPitch,
                                                                        destPixelPitch);
                    break;
                case CROPMODE_CLAMP:
                    ImplementCropFour32BitFloat<SampleWrap, SampleClamp>(source, dest, mColorFloat, mX, mY,
                                                                         srcWidth, destWidth, srcHeight,
                                                                         destHeight, srcPixelPitch,
                                                                         destPixelPitch);
                    break;
                case CROPMODE_WRAP:
                    ImplementCropFour32BitFloat<SampleWrap, SampleWrap>(source, dest, mColorFloat, mX, mY,
                                                                        srcWidth, destWidth, srcHeight,
                                                                        destHeight, srcPixelPitch,
                                                                        destPixelPitch);
                    break;
                case CROPMODE_MIRROR:
                    ImplementCropFour32BitFloat<SampleWrap, SampleMirror>(source, dest, mColorFloat, mX, mY,
                                                                          srcWidth, destWidth, srcHeight,
                                                                          destHeight, srcPixelPitch,
                                                                          destPixelPitch);
                    break;
                default:
                    result = kResultBadCropMode;
                    break;
                }
                break;
            case CROPMODE_MIRROR:
                switch (mYMode)
                {
                case CROPMODE_FILL:
                    ImplementCropFour32BitFloat<SampleMirror, SampleFill>(source, dest, mColorFloat, mX, mY,
                                                                          srcWidth, destWidth, srcHeight,
                                                                          destHeight, srcPixelPitch,
                                                                          destPixelPitch);
                    break;
                case CROPMODE_CLAMP:
                    ImplementCropFour32BitFloat<SampleMirror, SampleClamp>(source, dest, mColorFloat, mX, mY,
                                                                           srcWidth, destWidth, srcHeight,
                                                                           destHeight, srcPixelPitch,
                                                                           destPixelPitch);
                    break;
                case CROPMODE_WRAP:
                    ImplementCropFour32BitFloat<SampleMirror, SampleWrap>(source, dest, mColorFloat, mX, mY,
                                                                          srcWidth, destWidth, srcHeight,
                                                                          destHeight, srcPixelPitch,
                                                                          destPixelPitch);
                    break;
                case CROPMODE_MIRROR:
                    ImplementCropFour32BitFloat<SampleMirror, SampleMirror>(source, dest, mColorFloat, mX,
                                                                            mY, srcWidth, destWidth,
                                                                            srcHeight, destHeight,
                                                                            srcPixelPitch, destPixelPitch);
                    break;
                default:
                    result = kResultBadCropMode;
                    break;
                }
                break;
            default:
                result = kResultBadCropMode;
                break;
            }
        }

    }

    in.Unlock(srcLock);
    out.Unlock(dstLock);

    return result;
}

/**
  \brief Gets the left edge of the rectangle.
  \return  The x coordinate in the input image.
*/
// 0x8344DDF0
int Crop::GetX() const
{
    return mX;
}

/**
  \brief Gets the top edge of the rectangle.
  \return  The y coordinate in the input image.
*/
// 0x8344DDF8
int Crop::GetY() const
{
    return mY;
}

/**
  \brief Gets the rectangle's (output image's) width.
  \return  The width in pixels.
*/
// 0x8344DE00
int Crop::GetWidth() const
{
    return mWidth;
}

/**
  \brief Gets the rectangle's (output image's) height.
  \return  The height in pixels.
*/
// 0x8344DE08
int Crop::GetHeight() const
{
    return mHeight;
}

/**
  \brief Gets the fill colour of 32 bit images.
  \return  The colour.
*/
// 0x8344DE10
const ArgbTemplate<unsigned char,unsigned int,255> &Crop::GetColor() const
{
    return mColor;
}

/**
  \brief Gets the fill colour of A32B32G32R32F images.
  \return  The colour.
*/
// 0x8344DE18
const TexelBlock::A32B32G32R32F &Crop::GetColorFloat() const
{
    return mColorFloat;
}

/**
  \brief Gets how pixels left or right of the input image are read.
  \return  The crop mode.
*/
// 0x8344DE20
const Crop::CropMode &Crop::GetXMode() const
{
    return mXMode;
}

/**
  \brief Gets how pixels above or below the input image are read.
  \return  The crop mode.
*/
// 0x8344DE28
const Crop::CropMode &Crop::GetYMode() const
{
    return mYMode;
}

/**
  \brief Sets the left edge of the rectangle.
  \param x  The x coordinate in the input image (may be outside it).
  \return   0.
*/
// 0x8344DE30
int Crop::SetX(int x)
{
    mX = x;
    return 0;
}

/**
  \brief Sets the top edge of the rectangle.
  \param y  The y coordinate in the input image (may be outside it).
  \return   0.
*/
// 0x8344DE40
int Crop::SetY(int y)
{
    mY = y;
    return 0;
}

/**
  \brief Sets the rectangle's (output image's) width.
  \param width  The width in pixels (GetOutputImageDescriptor rejects one below 1).
  \return       0.
*/
// 0x8344DE50
int Crop::SetWidth(int width)
{
    mWidth = width;
    return 0;
}

/**
  \brief Sets the rectangle's (output image's) height.
  \param height  The height in pixels (GetOutputImageDescriptor rejects one below 1).
  \return        0.
*/
// 0x8344DE60
int Crop::SetHeight(int height)
{
    mHeight = height;
    return 0;
}

/**
  \brief Sets the fill colour of 32 bit images.
  \param color  The colour.
  \return       0.
*/
// 0x83460A28
int Crop::SetColor(const ArgbTemplate<unsigned char,unsigned int,255> &color)
{
    mColor = color;
    return 0;
}

/**
  \brief Sets the fill colour of A32B32G32R32F images.
  \param color  The colour.
*/
// 0x8344DE70
void Crop::SetColorFloat(const TexelBlock::A32B32G32R32F &color)
{
    mColorFloat = color;
}

/**
  \brief Sets how pixels left or right of the input image are read.
  \param xMode  The crop mode.
  \return       0.
*/
// 0x8344DE98
int Crop::SetXMode(const Crop::CropMode &xMode)
{
    mXMode = xMode;
    return 0;
}

/**
  \brief Sets how pixels above or below the input image are read.
  \param yMode  The crop mode.
  \return       0.
*/
// 0x8344DEB0
int Crop::SetYMode(const Crop::CropMode &yMode)
{
    mYMode = yMode;
    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
