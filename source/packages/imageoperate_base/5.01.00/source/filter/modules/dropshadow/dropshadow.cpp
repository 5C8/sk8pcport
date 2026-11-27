// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DropShadow, the image filter that draws an image over its own shadow (the alpha spread, blurred,
/// tinted and offset) into a bigger output image, its helpers and its About (DropShadowAbout).

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/dropshadow.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/fpu/trig.h"

#include <math.h>
#include <string.h>

namespace {

/// The alpha of a texel, 0 to 1 (specialized per texel type).
template <class T> float GetAlpha(const T &color);

/// Sets the alpha of a texel from 0 to 1 (specialized per texel type).
template <class T> void SetAlpha(T &color, float alpha);

// 0x83460A48
template <>
float GetAlpha<rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> >(
    const rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> &color)
{
    return color.GetA() * (1.0f / 255.0f);
}

// 0x8344DEC8
template <>
float GetAlpha<rw::graphics::imageoperate::TexelBlock::A32R32G32B32F>(
    const rw::graphics::imageoperate::TexelBlock::A32R32G32B32F &color)
{
    return color.alpha;
}

// 0x83460A70
template <>
void SetAlpha<rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> >(
    rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> &color, float alpha)
{
    color.SetA(static_cast<unsigned char>(alpha * 255.0f));
}

// 0x8344DED0
template <>
void SetAlpha<rw::graphics::imageoperate::TexelBlock::A32R32G32B32F>(
    rw::graphics::imageoperate::TexelBlock::A32R32G32B32F &color, float alpha)
{
    color.alpha = alpha;
}

/**
  \brief Spreads the alpha of a bitmap into a shadow buffer: every bitmap texel raises each shadow
         texel within radius of its position (offset by the origin and by dx, dy) to its alpha.
  \param shadow         The width x height shadow buffer (cleared by the caller).
  \param bitmap         The bitmap's texels.
  \param srcPixelPitch  The distance between bitmap rows in texels.
  \param bitmapWidth    The bitmap's width.
  \param bitmapHeight   The bitmap's height.
  \param width          The shadow buffer's width.
  \param height         The shadow buffer's height.
  \param originX        The left edge of the output relative to the bitmap (its absolute value is used).
  \param originY        The top edge of the output relative to the bitmap (its absolute value is used).
  \param dx             The shadow's horizontal offset.
  \param dy             The shadow's vertical offset.
  \param radius         The spread in texels.
*/
// 0x8345AF88: Spread<rw::graphics::imageoperate::TexelBlock::A32R32G32B32F>
// 0x8346D8C8: Spread<rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> >
template <class T>
void Spread(float *shadow, const T *bitmap, unsigned int srcPixelPitch, int bitmapWidth, int bitmapHeight, int width,
            int height, int originX, int originY, int dx, int dy, int radius)








{


    rwASSERTM(shadow != 0, ("Shadow buffer is NULL"));
    rwASSERTM(bitmap != 0, ("Input bitmap is NULL"));

    if ((width >= 1) && (height >= 1) && (bitmapWidth >= 1) && (bitmapHeight >= 1))
    {
        originX = rw::math::fpu::Max(originX, -originX);
        originY = rw::math::fpu::Max(originY, -originY);

        for (int y = 0; y < bitmapHeight; ++y)
        {
            for (int x = 0; x < bitmapWidth; ++x)
            {
                const float alpha = GetAlpha(bitmap[y * srcPixelPitch + x]);

                // Every shadow texel of the disc of radius around the texel's shadow position.
                for (int j = -radius; j <= radius; ++j)
                {
                    for (int i = -radius; i <= radius; ++i)
                    {
                        if (rw::math::fpu::Sqrt(i * i + j * j) <= radius)
                        {
                            const int sx = x + originX + dx + i;
                            const int sy = y + j + originY + dy;

                            if ((sx >= 0) && (sx < width) && (sy >= 0) && (sy < height))
                            {
                                shadow[sy * width + sx] = rw::math::fpu::Max(shadow[sy * width + sx], alpha);
                            }
                        }
                    }
                }
            }
        }
    }
}

/**
  \brief Blurs a shadow buffer with a cone filter: each output texel is the average of the input
         texels closer than radius, each weighted 1 - distance / radius.
  \param outputShadow  Receives the blurred width x height buffer.
  \param shadow        The width x height buffer to blur (not outputShadow).
  \param width         The buffers' width.
  \param height        The buffers' height.
  \param radius        The blur radius in texels.
*/
// 0x8344DED8
void ShadowBlur(float *outputShadow, float *shadow, int width, int height, int radius)








{


    rwASSERTM(outputShadow != 0, ("Output shadow buffer is NULL"));
    rwASSERTM(shadow != 0, ("Input shadow buffer is NULL"));
    rwASSERTM(outputShadow != shadow, ("Input and output shadow buffers for blurring must be different"));

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            float totalWeight = 0.0f;
            float total = 0.0f;

            for (int j = -radius; j <= radius; ++j)
            {
                for (int i = -radius; i <= radius; ++i)
                {
                    const float distance = rw::math::fpu::Sqrt(static_cast<float>(i * i + j * j));
                    const int sx = x + i;
                    const int sy = y + j;

                    if ((distance < static_cast<float>(radius)) && (sx >= 0) && (sx < width) && (sy >= 0) &&
                        (sy < height))
                    {
                        const float weight = 1.0f - distance / static_cast<float>(radius);

                        totalWeight += weight;
                        total += shadow[sy * width + sx] * weight;
                    }
                }
            }

            outputShadow[y * width + x] = total / totalWeight;
        }
    }
}

/// Draws a source texel over an output texel ("over" compositing; specialized per texel type).
template <class T>
void OverlayShadow(const T *sourceImage, T *outputBitmap, int x, int y, int originX, int originY, int finalWidth,
                   int finalHeight, int sourcePixelPitch, int destPixelPitch);

/**
  \brief Draws the source texel (x, y) over the output texel (x + originX, y + originY): the colours
         mix by the source alpha and the output alpha, the alphas add up as "over" does.
  \param sourceImage       The source image's texels.
  \param outputBitmap      The output image's texels.
  \param x                 The source texel's column.
  \param y                 The source texel's row.
  \param originX           The source's left edge in the output.
  \param originY           The source's top edge in the output.
  \param finalWidth        The output's width (the row length the result is stored with).
  \param finalHeight       The output's height (unused).
  \param sourcePixelPitch  The distance between source rows in texels.
  \param destPixelPitch    The distance between output rows in texels (for reading the output texel).
*/
// 0x83460A90
template <>
void OverlayShadow<rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> >(
    const rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> *sourceImage,
    rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> *outputBitmap, int x, int y,
    int originX, int originY, int finalWidth, int /* finalHeight */, int sourcePixelPitch, int destPixelPitch)
{
    const unsigned int color = sourceImage[y * sourcePixelPitch + x].AsUInt();
    const unsigned int color2 = outputBitmap[(y + originY) * destPixelPitch + x + originX].AsUInt();

    const float alpha = (color >> 24) * (1.0f / 255.0f);
    const float alpha2 = (color2 >> 24) * (1.0f / 255.0f);
    const float oneMinusAlpha = 1.0f - alpha;
    const float blendedAlpha = oneMinusAlpha * alpha2 + alpha;

    // Blue, green and red, one byte each.
    unsigned int blendedColor = 0;

    for (int shift = 0; shift <= 16; shift += 8)
    {
        float channel = ((color >> shift) & 0xFF) * (1.0f / 255.0f);

        if (blendedAlpha > 0.0f)
        {
            const float channel2 = ((color2 >> shift) & 0xFF) * (1.0f / 255.0f);

            channel = (channel2 * oneMinusAlpha * alpha2 + channel * alpha) / blendedAlpha;
        }

        blendedColor |= static_cast<int>(channel * 255.0f) << shift;
    }

    outputBitmap[(y + originY) * finalWidth + x + originX] =
        rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255>(
            (static_cast<int>(blendedAlpha * 255.0f) << 24) | blendedColor);
}

/**
  \brief Draws the source texel (x, y) over the output texel (x + originX, y + originY), as the
         ArgbTemplate version does.
  \param sourceImage       The source image's texels.
  \param outputBitmap      The output image's texels.
  \param x                 The source texel's column.
  \param y                 The source texel's row.
  \param originX           The source's left edge in the output.
  \param originY           The source's top edge in the output.
  \param finalWidth        The output's width (the row length the result is stored with).
  \param finalHeight       The output's height (unused).
  \param sourcePixelPitch  The distance between source rows in texels.
  \param destPixelPitch    The distance between output rows in texels (for reading the output texel).
*/
// 0x8344E120
template <>
void OverlayShadow<rw::graphics::imageoperate::TexelBlock::A32R32G32B32F>(
    const rw::graphics::imageoperate::TexelBlock::A32R32G32B32F *sourceImage,
    rw::graphics::imageoperate::TexelBlock::A32R32G32B32F *outputBitmap, int x, int y, int originX, int originY,
    int finalWidth, int /* finalHeight */, int sourcePixelPitch, int destPixelPitch)
{
    const rw::graphics::imageoperate::TexelBlock::A32R32G32B32F color = sourceImage[y * sourcePixelPitch + x];
    const rw::graphics::imageoperate::TexelBlock::A32R32G32B32F color2 =
        outputBitmap[(y + originY) * destPixelPitch + x + originX];

    const float alpha = GetAlpha(color);
    const float oneMinusAlpha = 1.0f - alpha;
    const float blendedAlpha = oneMinusAlpha * GetAlpha(color2) + alpha;

    rw::graphics::imageoperate::TexelBlock::A32R32G32B32F blendedColor;

    if (blendedAlpha > 0.0f)
    {
        const float scale = 1.0f / blendedAlpha;

        blendedColor.red = (oneMinusAlpha * color2.red * color2.alpha + color.red * alpha) * scale;
        blendedColor.green = (oneMinusAlpha * color2.green * color2.alpha + color.green * alpha) * scale;
        blendedColor.blue = (oneMinusAlpha * color2.blue * color2.alpha + color.blue * alpha) * scale;
    }
    else
    {
        blendedColor.red = color.red;
        blendedColor.green = color.green;
        blendedColor.blue = color.blue;
    }

    SetAlpha(blendedColor, blendedAlpha);
    outputBitmap[(y + originY) * finalWidth + x + originX] = blendedColor;
}

/**
  \brief Draws one slice of the drop shadow: spreads and blurs the source alpha into the shadow
         buffers, fills the output with the shadow colour at the blurred alpha times opacity, then
         draws the source over it.
  \param shadow             The finalWidth x finalHeight spread buffer (cleared by the caller).
  \param blurShadow         The finalWidth x finalHeight blurred buffer.
  \param bitmapSrc          The source slice's texels.
  \param bitmapDest         The output slice's texels.
  \param sourceImageWidth   The source's width.
  \param sourceImageHeight  The source's height.
  \param finalWidth         The output's width.
  \param finalHeight        The output's height.
  \param finalLeft          The output's left edge relative to the source (0 or less).
  \param finalTop           The output's top edge relative to the source (0 or less).
  \param dx                 The shadow's horizontal offset.
  \param dy                 The shadow's vertical offset.
  \param radius             The spread in texels.
  \param shadowColor        The shadow's colour (its alpha scales the shadow).
  \param sourcePixelPitch   The distance between source rows in texels.
  \param destPixelPitch     The distance between output rows in texels.
  \param size               The blur radius in texels.
  \param opacity            The shadow's opacity, 0 to 1.
*/
// 0x8346D090: GenerateShadow<rw::graphics::imageoperate::TexelBlock::A32R32G32B32F>
// 0x83481258: GenerateShadow<rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> >
template <class T>
void GenerateShadow(float *shadow, float *blurShadow, const T *bitmapSrc, T *bitmapDest, int sourceImageWidth,
                    int sourceImageHeight, int finalWidth, int finalHeight, int finalLeft, int finalTop, int dx,
                    int dy, int radius, T shadowColor, unsigned int sourcePixelPitch, unsigned int destPixelPitch,
                    int size, float opacity)
{
    Spread(shadow, bitmapSrc, sourcePixelPitch, sourceImageWidth, sourceImageHeight, finalWidth, finalHeight,
           finalLeft, finalTop, dx, dy, radius);
    ShadowBlur(blurShadow, shadow, finalWidth, finalHeight, size);

    for (int y = 0; y < finalHeight; ++y)
    {
        for (int x = 0; x < finalWidth; ++x)
        {
            const float alpha = GetAlpha(shadowColor) * (blurShadow[y * finalWidth + x] * opacity);
            T &texel = bitmapDest[y * destPixelPitch + x];

            texel = shadowColor;
            SetAlpha(texel, alpha);
        }
    }

    const int originX = rw::math::fpu::Max(finalLeft, -finalLeft);
    const int originY = rw::math::fpu::Max(finalTop, -finalTop);

    for (int y = 0; y < sourceImageHeight; ++y)
    {
        for (int x = 0; x < sourceImageWidth; ++x)
        {
            OverlayShadow(bitmapSrc, bitmapDest, x, y, originX, originY, finalWidth, finalHeight, sourcePixelPitch,
                          destPixelPitch);
        }
    }
}

} // namespace

/// The formats the drop shadow filter works on.
static const rw::graphics::imageoperate::Image::Format DROPSHADOWSUPPORTEDFORMATS[2] = {
    rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8,
    rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F
};
const int NUMDROPSHADOWSUPPORTEDFORMATS = sizeof(DROPSHADOWSUPPORTEDFORMATS) / sizeof(DROPSHADOWSUPPORTEDFORMATS[0]);

namespace {

/// The About of the DropShadow filter (gDropShadowAbout): an official pipeline filter that needs an
/// output image and a memory pool, for the DROPSHADOWSUPPORTEDFORMATS.
class DropShadowAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    // 0x83460C18
    virtual bool RequiresMemoryPool() const





















    {
        return true;
    }

    // 0x83460C20
    virtual bool RequiresOutputImage() const
    {
        return true;
    }

    // 0x83460C28
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_PIPELINE;
    }

    // 0x83460C30
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        if ((type == rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8) ||
            (type == rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F))
            return true;
        return false;
    }

    // 0x83460C60
    virtual int GetNumImageTypes() const

    {
        return NUMDROPSHADOWSUPPORTEDFORMATS;
    }

    // 0x83460C68
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {

        rwASSERT((index >= 0) && (index < NUMDROPSHADOWSUPPORTEDFORMATS));
        return DROPSHADOWSUPPORTEDFORMATS[index];
    }

    // 0x83460BF8
    virtual ~DropShadowAbout()
    {
    }
};

/// The About that every DropShadow returns (0x841FBBB0: its dynamic initializer).
DropShadowAbout gDropShadowAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter with its defaults: opaque white shadow, opacity 1, angle, distance
         and spread 0, size 1.
*/
// 0x83460D38
DropShadow::DropShadow()
: mShadowColor(0xFF, 0xFF, 0xFF, 0xFF),
  mOpacity(1.0f),
  mAngle(0.0f),
  mDistance(0.0f),
  mSpread(0.0f),
  mSize(1)












{
    mShadowColorFloat.blue = 1.0f;
    mShadowColorFloat.green = 1.0f;
    mShadowColorFloat.red = 1.0f;
    mShadowColorFloat.alpha = 1.0f;
}

/**
  \brief Copies a filter's settings.
  \param other  The filter to copy.
*/
// 0x83460D88
DropShadow::DropShadow(const DropShadow &other)
: mShadowColor(other.mShadowColor),
  mOpacity(other.mOpacity),
  mAngle(other.mAngle),
  mDistance(other.mDistance),
  mSpread(other.mSpread),
  mSize(other.mSize)

{
    mShadowColorFloat.alpha = other.mShadowColorFloat.alpha;
    mShadowColorFloat.red = other.mShadowColorFloat.red;
    mShadowColorFloat.green = other.mShadowColorFloat.green;
    mShadowColorFloat.blue = other.mShadowColorFloat.blue;
}

/**
  \brief Destroys the filter (nothing to release).
*/
// 0x83460DE0
DropShadow::~DropShadow()



{
}

/**
  \brief Assigns another filter's settings.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x83460DE8
DropShadow &DropShadow::operator=(const DropShadow &other)




{
    if (&other != this)
    {
        mShadowColor = other.mShadowColor;
        mShadowColorFloat = other.mShadowColorFloat;
        mOpacity = other.mOpacity;
        mAngle = other.mAngle;
        mDistance = other.mDistance;
        mSpread = other.mSpread;
        mSize = other.mSize;
    }

    return *this;
}

/**
  \brief Gets the memory pool Apply needs: two float buffers of the output image's size.
  \param desc   Receives the descriptor.
  \param image  The source image.
  \return       0; -1 when desc is NULL.
*/
// 0x83474068
int DropShadow::GetMemoryPoolDescriptor(rw::ResourceDescriptor *desc, const Image &image) const











{
    if (desc == NULL)
    {
        return -1;
    }

    int left = 0;
    int top = 0;
    int width = 0;
    int height = 0;
    int dx = 0;
    int dy = 0;

    GetOutputImageDimensions(left, top, width, height, dx, dy, image.GetImageDescriptor());

    // The spread shadow and the blurred one.
    *desc = rw::ResourceDescriptor(2 * width * height * sizeof(float), 4);

    return 0;
}

/**
  \brief Gets the descriptor the output image of Apply must have: the source's, with the size
         GetOutputImageDimensions gives, one mipmap level and default pitch.
  \param desc   Receives the descriptor.
  \param image  The source image.
  \return       0; -1 when desc is NULL, kResultUnsupportedFormat when the source format is not
                supported.
*/
// 0x83474130
int DropShadow::GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image) const



















{
    // The result besides 0 and -1 (the name is this file's; the other filters share the value).
    enum { kResultUnsupportedFormat = -3020 };

    if (desc == NULL)
    {
        return -1;
    }

    if (!About().IsSupported(image.GetFormat()))
    {
        return kResultUnsupportedFormat;
    }

    int left = 0;
    int top = 0;
    int width = 0;
    int height = 0;
    int dx = 0;
    int dy = 0;

    GetOutputImageDimensions(left, top, width, height, dx, dy, image.GetImageDescriptor());

    *desc = image.GetImageDescriptor();
    desc->SetWidth(width);
    desc->SetHeight(height);
    desc->SetNumMipmapLevels(1);
    desc->SetPitch(0);

    return 0;
}

/**
  \brief Gets the filter's About.
  \return  gDropShadowAbout.
*/
// 0x8344E278
const IFilterAbout &DropShadow::About() const

{
    return gDropShadowAbout;
}

/**
  \brief Draws the top mipmap level (cube face 0, every volume slice) of in over its drop shadow
         into out.
  \param out         The output image: it must match GetOutputImageDescriptor's descriptor for in.
  \param in          The source image (A8R8G8B8 or A32R32G32B32F).
  \param memoryPool  The memory GetMemoryPoolDescriptor asks for.
  \return            0 on success, else the result of a Lock; -3000 when in has no pixels, -3010
                     when out has none, -3020 when in's format is not supported, -3030 when out's
                     format is not supported or differs from in's or out does not match, -3050
                     without a memory pool.
*/
// 0x83487CB0
int DropShadow::Apply(Image &out, const Image &in, const rw::Resource &memoryPool)











{
    // Apply's results besides 0 and the Lock results (the names are this file's).
    enum { kResultNoSourceImage = -3000, kResultNoDestinationImage = -3010, kResultUnsupportedFormat = -3020,
           kResultUnsupportedOutputImage = -3030, kResultNoMemoryPool = -3050 };

    if (!in.IsValid())
    {

        rwMESSAGE(("DropShadow input image pixels are NULL"));
        return kResultNoSourceImage;
    }
    if (!out.IsValid())
    {
        rwMESSAGE(("DropShadow output image pixels are NULL"));
        return kResultNoDestinationImage;
    }
    if ((in.GetFormat() != Image::FORMAT_A8R8G8B8) && (in.GetFormat() != Image::FORMAT_A32R32G32B32F))
    {
        rwMESSAGE(("DropShadow input image format not supported"));
        return kResultUnsupportedFormat;
    }
    if ((out.GetFormat() != Image::FORMAT_A8R8G8B8) && (out.GetFormat() != Image::FORMAT_A32R32G32B32F))
    {
        rwMESSAGE(("DropShadow output image format not supported"));
        return kResultUnsupportedOutputImage;
    }
    if (in.GetFormat() != out.GetFormat())
    {
        rwMESSAGE(("DropShadow's input image format and output image format are not the same."));
        return kResultUnsupportedOutputImage;
    }
    if (memoryPool.GetMemoryResource() == NULL)
    {
        rwMESSAGE(("DropShadow memory pool is NULL"));
        return kResultNoMemoryPool;
    }

    Image::Descriptor validOutputDescriptor;

    if ((GetOutputImageDescriptor(&validOutputDescriptor, in) < 0) ||
        (validOutputDescriptor != out.GetImageDescriptor()))
    {
        rwMESSAGE(("Attempt to perform a drop shadow into an unsupported image"));
        return kResultUnsupportedOutputImage;
    }

    const int sourceImageWidth = in.GetWidth(0);
    const int sourceImageHeight = in.GetHeight(0);

    int finalLeft = 0;
    int finalTop = 0;
    int finalWidth = 0;
    int finalHeight = 0;
    int dx = 0;
    int dy = 0;

    GetOutputImageDimensions(finalLeft, finalTop, finalWidth, finalHeight, dx, dy, in.GetImageDescriptor());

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

    // The row pitches in texels.
    const unsigned int sourcePixelPitch = (srcLock.pitch * 8) / in.GetDepth();
    const unsigned int destPixelPitch = (dstLock.pitch * 8) / out.GetDepth();

    // GetOutputImageDescriptor gives out the source's number of slices.





    rwASSERT(srcLock.volumeDepth == dstLock.volumeDepth);

    // The spread in texels.
    const int radius = static_cast<int>(mSpread * mSize);

    for (unsigned int slice = 0; slice < srcLock.volumeDepth; ++slice)
    {
        const unsigned char *srcPixels = static_cast<const unsigned char *>(srcLock.pixels) + slice * srcLock.sliceOffset;
        unsigned char *dstPixels = static_cast<unsigned char *>(dstLock.pixels) + slice * dstLock.sliceOffset;

        // The memory pool holds the spread shadow, then the blurred one.
        float *shadow = static_cast<float *>(memoryPool.GetMemoryResource());
        memset(shadow, 0, finalWidth * finalHeight * sizeof(float));
        float *blurShadow = static_cast<float *>(memoryPool.GetMemoryResource()) + finalWidth * finalHeight;

        if (in.GetDepth() == 32)
        {
            GenerateShadow(shadow, blurShadow, reinterpret_cast<const ArgbTemplate<unsigned char, unsigned int, 255> *>(srcPixels),
                           reinterpret_cast<ArgbTemplate<unsigned char, unsigned int, 255> *>(dstPixels), sourceImageWidth,
                           sourceImageHeight, finalWidth, finalHeight, finalLeft, finalTop, dx, dy, radius, mShadowColor,
                           sourcePixelPitch, destPixelPitch, mSize, mOpacity);
        }
        else if (in.GetDepth() == 128)
        {
            GenerateShadow(shadow, blurShadow, reinterpret_cast<const TexelBlock::A32R32G32B32F *>(srcPixels),
                           reinterpret_cast<TexelBlock::A32R32G32B32F *>(dstPixels), sourceImageWidth,
                           sourceImageHeight, finalWidth, finalHeight, finalLeft, finalTop, dx, dy, radius,
                           mShadowColorFloat, sourcePixelPitch, destPixelPitch, mSize, mOpacity);
        }
    }

    in.Unlock(srcLock);
    out.Unlock(dstLock);

    return 0;
}

/**
  \brief Gets where and how big the output image is: the shadow is offset by distance in the
         direction of the angle (x = -cos, y = sin) and reaches size texels further; the output
         covers the source and the shadow.
  \param outLeft    Receives the output's left edge relative to the source (0 or less).
  \param outTop     Receives the output's top edge relative to the source (0 or less).
  \param outWidth   Receives the output's width.
  \param outHeight  Receives the output's height.
  \param outDeltaX  Receives the shadow's horizontal offset.
  \param outDeltaY  Receives the shadow's vertical offset.
  \param desc       The source image's descriptor.
*/
// 0x83460E50
void DropShadow::GetOutputImageDimensions(int &outLeft, int &outTop, int &outWidth, int &outHeight, int &outDeltaX,
                                          int &outDeltaY, const Image::Descriptor &desc) const












{
    const float angle = rw::math::fpu::DegToRad(mAngle);

    outDeltaX = static_cast<int>(-static_cast<float>(cos(angle)) * mDistance);
    outDeltaY = static_cast<int>(static_cast<float>(sin(angle)) * mDistance);

    const int width = desc.GetWidth();
    const int height = desc.GetHeight();

    outLeft = rw::math::fpu::Min(0, outDeltaX - mSize);
    outTop = rw::math::fpu::Min(0, outDeltaY - mSize);

    const int right = rw::math::fpu::Max(width, outDeltaX + mSize + width);
    const int bottom = rw::math::fpu::Max(height, outDeltaY + mSize + height);

    outWidth = right - outLeft;
    outHeight = bottom - outTop;
}

/**
  \brief Gets the shadow colour of 32 bit images.
  \return  The colour.
*/
// 0x8344E288
const ArgbTemplate<unsigned char,unsigned int,255> &DropShadow::GetShadowColor() const
{
    return mShadowColor;
}

/**
  \brief Gets the shadow colour of A32R32G32B32F images.
  \return  The colour.
*/
// 0x8344E290
const TexelBlock::A32R32G32B32F &DropShadow::GetShadowColorFloat() const
{
    return mShadowColorFloat;
}

/**
  \brief Gets the shadow's opacity.
  \return  0 to 1.
*/
// 0x8344E298
float DropShadow::GetOpacity() const
{
    return mOpacity;
}

/**
  \brief Gets the direction the shadow falls in.
  \return  The angle in degrees.
*/
// 0x8344E2A0
float DropShadow::GetAngle() const
{
    return mAngle;
}

/**
  \brief Gets how far the shadow falls.
  \return  The distance in texels.
*/
// 0x8344E2A8
float DropShadow::GetDistance() const
{
    return mDistance;
}

/**
  \brief Gets the spread, the part of the size the alpha is spread over before the blur.
  \return  0 to 1.
*/
// 0x8344E2B0
float DropShadow::GetSpread() const
{
    return mSpread;
}

/**
  \brief Gets the shadow's size (blur radius).
  \return  The size in texels.
*/
// 0x8344E2B8
int DropShadow::GetSize() const
{
    return mSize;
}

/**
  \brief Sets the shadow colour of 32 bit images.
  \param color  The colour (its alpha scales the shadow).
*/
// 0x83460F68
void DropShadow::SetShadowColor(const ArgbTemplate<unsigned char,unsigned int,255> &color)
{
    mShadowColor = color;
}

/**
  \brief Sets the shadow's opacity.
  \param opacity  The opacity, clamped to 0 to 1.
*/
// 0x8344E2C0
void DropShadow::SetOpacity(float opacity)
{
    mOpacity = rw::math::fpu::Max(0.0f, rw::math::fpu::Min(1.0f, opacity));
}

/**
  \brief Sets the direction the shadow falls in.
  \param angle  The angle in degrees.
*/
// 0x8344E2E8
void DropShadow::SetAngle(float angle)
{
    mAngle = angle;
}

/**
  \brief Sets how far the shadow falls.
  \param distance  The distance in texels.
*/
// 0x8344E2F0
void DropShadow::SetDistance(float distance)
{
    mDistance = distance;
}

/**
  \brief Sets the spread, the part of the size the alpha is spread over before the blur.
  \param spread  The spread, clamped to 0 to 1.
*/
// 0x8344E2F8
void DropShadow::SetSpread(float spread)
{
    mSpread = rw::math::fpu::Max(rw::math::fpu::Min(1.0f, spread), 0.0f);
}

/**
  \brief Sets the shadow's size (blur radius).
  \param size  The size in texels (a negative one is 0).
*/
// 0x83460F80
void DropShadow::SetSize(int size)
{
    mSize = rw::math::fpu::Max(size, 0);
}

/**
  \brief Sets the shadow colour of A32R32G32B32F images.
  \param color  The colour (its alpha scales the shadow).
*/
// 0x8344E320
void DropShadow::SetShadowColorFloat(const TexelBlock::A32R32G32B32F &color)
{
    mShadowColorFloat = color;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
