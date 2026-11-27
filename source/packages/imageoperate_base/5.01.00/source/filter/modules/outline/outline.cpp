// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Outline, the image filter that draws an outline of a given colour and thickness around the shapes
/// of an image (by the image's alpha), and its About (OutlineAbout).

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/outline.h"

namespace {

/// The formats Outline supports (OutlineAbout::IsSupported, GetImageType).
const int NUMOUTLINESUPPORTEDFORMATS = 2;
static const rw::graphics::imageoperate::Image::Format OUTLINESUPPORTEDFORMATS[NUMOUTLINESUPPORTEDFORMATS] = {
    rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8, rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F};

/// Draws srcPixel over dstPixel by srcPixel's alpha (one specialization per texel type).
template <typename T> void BlendPixel(T &dstPixel, const T &srcPixel);

/** \brief BlendPixel for A8R8G8B8: channels blended by the source alpha; alpha 1 - (1 - dst)(1 - src). */
// 0x8344F1E0
template <> void BlendPixel<rw::graphics::imageoperate::TexelBlock::A8R8G8B8>(
    rw::graphics::imageoperate::TexelBlock::A8R8G8B8 &dstPixel, const rw::graphics::imageoperate::TexelBlock::A8R8G8B8 &srcPixel)
{
    const int srcAlpha = srcPixel.alpha;
    const unsigned char invSrcAlpha = static_cast<unsigned char>(255 - srcAlpha);
    const unsigned char alpha = static_cast<unsigned char>(255 - ((255 - dstPixel.alpha) * (255 - srcAlpha)) / 255);
    dstPixel.red = static_cast<unsigned char>((srcPixel.red * srcAlpha + dstPixel.red * invSrcAlpha) / 255);
    dstPixel.green = static_cast<unsigned char>((srcPixel.green * srcAlpha + dstPixel.green * invSrcAlpha) / 255);
    dstPixel.blue = static_cast<unsigned char>((srcPixel.blue * srcAlpha + dstPixel.blue * invSrcAlpha) / 255);
    dstPixel.alpha = alpha;
}

/** \brief BlendPixel for A32R32G32B32F, as the A8R8G8B8 one with channels from 0 to 1. */
// 0x8344F2C8
template <> void BlendPixel<rw::graphics::imageoperate::TexelBlock::A32R32G32B32F>(
    rw::graphics::imageoperate::TexelBlock::A32R32G32B32F &dstPixel, const rw::graphics::imageoperate::TexelBlock::A32R32G32B32F &srcPixel)
{
    const float srcAlpha = srcPixel.alpha;
    const float alpha = 1.0f - (1.0f - dstPixel.alpha) * (1.0f - srcAlpha);

    dstPixel.red = srcPixel.red * srcAlpha + dstPixel.red * (1.0f - srcAlpha);
    dstPixel.green = srcPixel.green * srcAlpha + dstPixel.green * (1.0f - srcAlpha);
    dstPixel.blue = srcPixel.blue * srcAlpha + dstPixel.blue * (1.0f - srcAlpha);
    dstPixel.alpha = alpha;
}

/**
  \brief Stamps the shape of an image in one colour: every pixel of the source rectangle blends
         color, with the source pixel's alpha, over the destination at (destx, desty).
  \param src    The source pixels (only their alpha is used); the pitches are in pixels.
  \param color  The colour (its alpha is replaced by each source pixel's).
*/
// 0x8345B230: OutlineBlend<A8R8G8B8>
// 0x8345B3B0: OutlineBlend<A32R32G32B32F>
template <typename T>
void OutlineBlend(T *dst, const T *src, unsigned int srcWidth, unsigned int srcHeight, unsigned int srcPixelPitch,
                  unsigned int dstPixelPitch, unsigned int destx, unsigned int desty, T color)




{
    T *dstRow = dst + desty * dstPixelPitch + destx;
    for (unsigned int y = 0; y < srcHeight; ++y)
    {
        T *dstPixel = dstRow;
        const T *srcPixel = src;
        for (unsigned int x = 0; x < srcWidth; ++x)
        {
            color.alpha = srcPixel->alpha;
            BlendPixel(*dstPixel, color);
            ++srcPixel;
            ++dstPixel;
        }
        dstRow += dstPixelPitch;
        src += srcPixelPitch;
    }
}

/**
  \brief Draws the source rectangle over the destination at (destx, desty), each pixel blended by
         its alpha (pitches in pixels).
*/
// 0x8345B2C0: OutlineBlend<A8R8G8B8>
// 0x8345B620: OutlineBlend<A32R32G32B32F>
template <typename T>
void OutlineBlend(T *dst, const T *src, unsigned int srcWidth, unsigned int srcHeight, unsigned int srcPixelPitch,
                  unsigned int dstPixelPitch, unsigned int destx, unsigned int desty)


{
    T *dstRow = dst + desty * dstPixelPitch + destx;
    for (unsigned int y = 0; y < srcHeight; ++y)
    {
        T *dstPixel = dstRow;
        const T *srcPixel = src;
        for (unsigned int x = 0; x < srcWidth; ++x)
        {
            BlendPixel(*dstPixel, *srcPixel);
            ++srcPixel;
            ++dstPixel;
        }
        dstRow += dstPixelPitch;
        src += srcPixelPitch;
    }
}

/**
  \brief Fills a rectangle of pixels with one colour.
  \param pixelPitch  Pixels from one row to the next.
*/
// 0x8345B1C8: Fill<A8R8G8B8>
// 0x8345B348: Fill<A32R32G32B32F>
template <typename T> void Fill(T *dst, unsigned int width, unsigned int height, unsigned int pixelPitch, const T &color)
{
    for (unsigned int y = 0; y < height; ++y)
    {
        for (unsigned int x = 0; x < width; ++x)
        {
            dst[x] = color;
        }

        dst += pixelPitch;
    }
}

/// The fully transparent black of a texel type (one specialization per type).
template <typename T> T GetTransparent();

/** \brief GetTransparent for A8R8G8B8. */
// 0x8344F330
template <>
rw::graphics::imageoperate::TexelBlock::A8R8G8B8 GetTransparent<rw::graphics::imageoperate::TexelBlock::A8R8G8B8>()



{
    rw::graphics::imageoperate::TexelBlock::A8R8G8B8 colorTransparent;
    colorTransparent.alpha = colorTransparent.red = colorTransparent.green = colorTransparent.blue = 0;
    return colorTransparent;
}
// 0x8344F350
template <> rw::graphics::imageoperate::TexelBlock::A32R32G32B32F GetTransparent<rw::graphics::imageoperate::TexelBlock::A32R32G32B32F>()
{
    rw::graphics::imageoperate::TexelBlock::A32R32G32B32F colorTransparent;
    colorTransparent.alpha = colorTransparent.red = colorTransparent.green = colorTransparent.blue = 0.0f;
    return colorTransparent;
}

/**
  \brief Draws the outlined image: the destination (thickness pixels bigger than the source on
         every side) is cleared to transparent, the source's shape is stamped in color at every
         offset within thickness pixels (a disc), then the source is drawn over it, centred.
         The pitches are in pixels.
*/
// 0x8346D608: DoOutline<A8R8G8B8>
// 0x8346D710: DoOutline<A32R32G32B32F>
template <typename T> void DoOutline(const T *srcPixels, T *dstPixels, unsigned int srcPixelPitch, unsigned int dstPixelPitch,
               unsigned int srcWidth, unsigned int srcHeight, unsigned int dstWidth, unsigned int dstHeight,
               int thickness, const T &color)
{
    const T colorTransparent = GetTransparent<T>();
    Fill(dstPixels, dstWidth, dstHeight, dstPixelPitch, colorTransparent);

    if (thickness > 0)
    {
        const int thicknessSquared = thickness * thickness;
        for (int y = -thickness; y <= thickness; ++y)
        {
            for (int x = -thickness; x <= thickness; ++x)
            {
                if (x * x + y * y <= thicknessSquared)
                {
                    OutlineBlend(dstPixels, srcPixels, srcWidth, srcHeight, srcPixelPitch, dstPixelPitch,
                                 x + thickness, y + thickness, color);
                }
            }
        }
    }

    OutlineBlend(dstPixels, srcPixels, srcWidth, srcHeight, srcPixelPitch, dstPixelPitch, thickness, thickness);
}





































/// The About of the Outline filter (gOutlineAbout): an official runtime filter that writes to an
/// output image (no memory pool), for A8R8G8B8 and A32R32G32B32F.
class OutlineAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    // 0x83464998
    virtual bool RequiresMemoryPool() const
    {
        return false;
    }

    // 0x834649A0
    virtual bool RequiresOutputImage() const
    {
        return true;
    }

    // 0x834649A8
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x834649B0
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        if ((type == rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8) ||
            (type == rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F))
            return true;
        return false;
    }

    // 0x834649E0
    virtual int GetNumImageTypes() const

    {
        return NUMOUTLINESUPPORTEDFORMATS;
    }

    // 0x834649E8
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {

        rwASSERT((index >= 0) && (index < NUMOUTLINESUPPORTEDFORMATS));
        return OUTLINESUPPORTEDFORMATS[index];
    }

    // 0x83464978
    virtual ~OutlineAbout()
    {
    }
};

/// The About that every Outline returns (0x841FBE58: its dynamic initializer).
OutlineAbout gOutlineAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter: opaque white, thickness 1.
*/
// 0x83464AB8
Outline::Outline()
: mOutlineColor(255, 255, 255, 255),
  mThickness(1)









{
    mOutlineColorFloat.blue = 1.0f;
    mOutlineColorFloat.green = 1.0f;
    mOutlineColorFloat.red = 1.0f;
    mOutlineColorFloat.alpha = 1.0f;
}

/**
  \brief Copy constructor.
  \param other  The filter to copy.
*/
// 0x83464AF0
Outline::Outline(const Outline &other)
: mOutlineColor(other.mOutlineColor),
  mOutlineColorFloat(other.mOutlineColorFloat),
  mThickness(other.mThickness)



{
}

/**
  \brief Destructor (nothing to release).
*/
// 0x83464B30
Outline::~Outline()



{
}

/**
  \brief Copies the settings of another filter.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x83464B38
Outline &Outline::operator=(const Outline &other)




{
    if (&other != this)
    {
        mOutlineColor = other.mOutlineColor;
        mOutlineColorFloat = other.mOutlineColorFloat;
        mThickness = other.mThickness;
    }
    return *this;
}

/**
  \brief Gets the descriptor of the output image of outlining an image: the image's descriptor,
         2 x thickness pixels wider and higher, with one mipmap level and the default pitch.
  \param desc   Receives the descriptor.
  \param image  The image to outline.
  \return       0; -1 for no desc, -3020 for an unsupported format.
*/
// 0x83464B80
int Outline::GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image) const











{
    enum { kResultUnsupportedFormat = -3020 };

    if (desc == NULL)
    {
        return -1;
    }

    if (!About().IsSupported(image.GetFormat()))
    {
        return kResultUnsupportedFormat;
    }

    const unsigned int width = image.GetWidth() + 2 * mThickness;
    const unsigned int height = image.GetHeight() + 2 * mThickness;

    *desc = image.GetImageDescriptor();
    desc->SetWidth(width);
    desc->SetHeight(height);
    desc->SetPitch(0);
    desc->SetNumMipmapLevels(1);
    return 0;
}

/**
  \brief Gets the description of the filter.
  \return  gOutlineAbout.
*/
// 0x8344F370
const IFilterAbout &Outline::About() const




{
    return gOutlineAbout;
}

/**
  \brief Draws the outlined input into the output image (see GetOutputImageDescriptor), every
         volume slice of the top level: 32 bit images in mOutlineColor, 128 bit images in
         mOutlineColorFloat.
  \param out  The output image, of the input's format.
  \param in   The input image.
  \return     The result of the locks (0 on success); -3000 when the input has no pixels, -3010
              when the output has none, -3020 for an unsupported input format, -3030 for an
              unsupported output format or one that differs from the input's. The output format
              test reads the input's format in its second half, as in the binary; the next test
              catches what it lets through.
*/
// 0x83476AE0
int Outline::Apply(Image &out, const Image &in)






{

    rwASSERTM(mThickness >= 0, ("Outline thickness shouldn't be negative"));

    if (!in.IsValid())
    {

        rwMESSAGE(("Outline input image pixels are NULL"));
        return -3000;
    }
    if (!out.IsValid())
    {
        rwMESSAGE(("Outline output image pixels are NULL"));
        return -3010;
    }
    if ((in.GetFormat() != Image::FORMAT_A8R8G8B8) && (in.GetFormat() != Image::FORMAT_A32R32G32B32F))
    {
        rwMESSAGE(("Outline input image format not supported"));
        return -3020;
    }
    if ((out.GetFormat() != Image::FORMAT_A8R8G8B8) && (in.GetFormat() != Image::FORMAT_A32R32G32B32F))
    {
        rwMESSAGE(("Outline output image format not supported"));
        return -3030;
    }
    if (in.GetFormat() != out.GetFormat())
    {
        rwMESSAGE(("Outline's input image format and output image format are not the same."));
        return -3030;
    }

    // The pitches in pixels; the output is thickness pixels bigger on every side.
    const unsigned int srcWidth = in.GetWidth();
    const unsigned int srcHeight = in.GetHeight();
    const unsigned int srcPixelPitch = (in.GetPitch(0) * 8) / in.GetDepth();
    const unsigned int dstWidth = srcWidth + 2 * mThickness;
    const unsigned int dstHeight = srcHeight + 2 * mThickness;
    const unsigned int dstPixelPitch = (out.GetPitch(0) * 8) / out.GetDepth();

    Image::Locked srcLock;
    int result = in.Lock(Image::LOCK_READ, srcLock, 0, Image::CUBEFACES_FIRST);
    if (result >= 0)
    {
        Image::Locked dstLock;
        result = out.Lock(Image::LOCK_WRITE, dstLock, 0, Image::CUBEFACES_FIRST);
        if (result >= 0)
        {


            rwASSERT(srcLock.volumeDepth == dstLock.volumeDepth);

            unsigned char *srcPixels = static_cast<unsigned char *>(srcLock.pixels);
            unsigned char *dstPixels = static_cast<unsigned char *>(dstLock.pixels);
            for (unsigned int slice = 0; slice < srcLock.volumeDepth; ++slice)
            {
                if (in.GetDepth() <= 32)
                {
                    TexelBlock::A8R8G8B8 outline32Color;
                    outline32Color.alpha = mOutlineColor.GetA();
                    outline32Color.red = mOutlineColor.GetR();
                    outline32Color.green = mOutlineColor.GetG();
                    outline32Color.blue = mOutlineColor.GetB();
                    DoOutline(reinterpret_cast<const TexelBlock::A8R8G8B8 *>(srcPixels),
                              reinterpret_cast<TexelBlock::A8R8G8B8 *>(dstPixels), srcPixelPitch, dstPixelPitch,
                              srcWidth, srcHeight, dstWidth, dstHeight, mThickness, outline32Color);
                }
                else if (in.GetDepth() == 128)
                {
                    DoOutline(reinterpret_cast<const TexelBlock::A32R32G32B32F *>(srcPixels),
                              reinterpret_cast<TexelBlock::A32R32G32B32F *>(dstPixels), srcPixelPitch, dstPixelPitch,
                              srcWidth, srcHeight, dstWidth, dstHeight, mThickness, mOutlineColorFloat);
                }

                srcPixels += srcLock.sliceOffset;
                dstPixels += dstLock.sliceOffset;
            }

            out.Unlock(dstLock);
        }

        in.Unlock(srcLock);
    }

    return result;
}

/**
  \brief Gets the outline colour of 32 bit images.
  \return  The colour.
*/
// 0x8344F380
const ArgbTemplate<unsigned char, unsigned int, 255> &Outline::GetOutlineColor() const









{
    return mOutlineColor;
}

/**
  \brief Gets the outline colour of 128 bit images.
  \return  The colour.
*/
// 0x8344F388
const TexelBlock::A32R32G32B32F &Outline::GetColorFloat() const

{
    return mOutlineColorFloat;
}

/** \brief Gets the outline's thickness in pixels. \return The thickness. */
// 0x8344F390
int Outline::GetThickness() const


{
    return mThickness;
}

/**
  \brief Sets the outline colour of 32 bit images.
  \param color  The colour.
*/
// 0x83464C60
void Outline::SetOutlineColor(const ArgbTemplate<unsigned char, unsigned int, 255> &color)
{
    mOutlineColor = color;
}

/**
  \brief Sets the outline colour of 128 bit images.
  \param color  The colour.
*/
// 0x8344F398
void Outline::SetColorFloat(const TexelBlock::A32R32G32B32F &color)
{
    mOutlineColorFloat = color;
}

/**
  \brief Sets the outline's thickness.
  \param thickness  The thickness in pixels; negative values give 0.
*/
// 0x83464C78
void Outline::SetThickness(int thickness)





{
    if (thickness > 0)
    {
        mThickness = thickness;
    }
    else
    {
        mThickness = 0;
    }
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
