// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Contrast, the image filter that adjusts the contrast and brightness of an image in place, and its
/// About (ContrastAbout).

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/contrast.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/math/fpu/scalar.h"

namespace {

/**
  \brief Scales a channel value centred on 0 by a contrast level.
  \param value     The value (the channel minus its mid value).
  \param contrast  The level, -100 (flat) to below 100; 0 keeps the value.
  \return          value * 100 / (100 - contrast) for levels from 0 up, else value * (contrast + 100) / 100.
*/
// 0x8344D548
float AdjustContrast(float value, float contrast)

{
    if (contrast < 0.0f)
    {
        return (contrast + 100.0f) * value * 0.01f;
    }
    return value * 100.0f / (100.0f - contrast);
}

/**
  \brief Moves an 8 bit channel value (centred on 0) back to 0..255, offset by a brightness level.
  \param value       The value from AdjustContrast.
  \param brightness  The level, -100 to 100 (1.28 steps of the channel per level).
  \return            The channel value, clamped to 0..255.
*/
// 0x8344D588
float AdjustBrightness(float value, float brightness)





{
    const float result = brightness * 1.28f + value + 128.0f;

    if (result < 0.0f)
        return 0.0f;
    if (result > 255.0f)
        return 255.0f;
    return result;
}

/**
  \brief Moves a float channel value (centred on 0) back to the 0..1 range, offset by a brightness
         level (not clamped).
  \param value       The value from AdjustContrast.
  \param brightness  The level, -100 to 100 (0.005 per level).
  \return            The channel value.
*/
// 0x8344D5C8
float AdjustBrightnessFour32BitFloat(float value, float brightness)

{
    return brightness * 0.005f + value + 0.5f;
}

/**
  \brief Adjusts the colour channels of A8R8G8B8 texels (alpha is kept).
  \param pixels           The first row.
  \param pitch            The bytes from one row to the next.
  \param width            The texels per row.
  \param height           The rows.
  \param contrastLevel    The contrast level (at most 99 is used).
  \param brightnessLevel  The brightness level.
*/
// 0x834601B0
void ApplyContrastBrightness(unsigned char *srcRow, unsigned int pitch, unsigned int width, unsigned int height,
                             float contrastLevel, float brightnessLevel)

{
    // 100 would divide by zero in AdjustContrast.
    if (contrastLevel > 99.0f)
        contrastLevel = 99.0f;

    for (unsigned int y = 0; y < height; ++y)
    {
        unsigned char *texel = srcRow;

        for (unsigned int x = 0; x < width; ++x)
        {
            // The colour channels, centred on 0 (alpha, texel[0], is kept).
            float red = texel[1] - 128.0f;
            float green = texel[2] - 128.0f;
            float blue = texel[3] - 128.0f;

            red = AdjustContrast(red, contrastLevel);
            green = AdjustContrast(green, contrastLevel);
            blue = AdjustContrast(blue, contrastLevel);

            // AdjustBrightness, written out.
            red = (brightnessLevel * 1.28f + red) + 128.0f;
            red = (red < 0.0f) ? 0.0f : ((red > 255.0f) ? 255.0f : red);
            green = (brightnessLevel * 1.28f + green) + 128.0f;
            green = (green < 0.0f) ? 0.0f : ((green > 255.0f) ? 255.0f : green);
            blue = (brightnessLevel * 1.28f + blue) + 128.0f;
            blue = (blue < 0.0f) ? 0.0f : ((blue > 255.0f) ? 255.0f : blue);

            texel[1] = static_cast<unsigned char>(red);
            texel[2] = static_cast<unsigned char>(green);
            texel[3] = static_cast<unsigned char>(blue);
            texel += 4;
        }

        srcRow += pitch;
    }
}

/// ApplyContrastBrightness for 128 bit float texels (channels 0..2 around 0.5; the fourth is kept,
/// nothing is clamped).
// 0x8344D5E8
void ApplyContrastBrightnessFour32BitFloat(unsigned char *srcRow, unsigned int pitch, unsigned int width,
                                           unsigned int height, float contrastLevel, float brightnessLevel)





{
    if (contrastLevel > 99.0f)
        contrastLevel = 99.0f;

    for (unsigned int y = 0; y < height; ++y)
    {
        float *texel = reinterpret_cast<float *>(srcRow);

        for (unsigned int x = 0; x < width; ++x)
        {
            float channel0 = texel[0] - 0.5f;
            float channel1 = texel[1] - 0.5f;
            float channel2 = texel[2] - 0.5f;

            channel0 = AdjustContrast(channel0, contrastLevel);
            channel1 = AdjustContrast(channel1, contrastLevel);
            channel2 = AdjustContrast(channel2, contrastLevel);

            // AdjustBrightnessFour32BitFloat, written out.
            channel0 = (brightnessLevel * 0.005f + channel0) + 0.5f;
            channel1 = (brightnessLevel * 0.005f + channel1) + 0.5f;
            channel2 = (brightnessLevel * 0.005f + channel2) + 0.5f;

            texel[0] = channel0;
            texel[1] = channel1;
            texel[2] = channel2;
            texel += 4;
        }

        srcRow += pitch;
    }
}

/// The About of the Contrast filter (gContrastAbout): an official pipeline (tool) filter that works in
/// place without a memory pool, for A8R8G8B8 and A32B32G32R32F images.
class ContrastAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    // 0x834603C8
    virtual bool RequiresMemoryPool() const


















    {
        return false;
    }

    // 0x834603D0
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    // 0x834603D8
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_PIPELINE;
    }

    // 0x834603E0
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        if ((type == rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8) ||
            (type == rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F))
            return true;
        return false;
    }

    // 0x83460410
    virtual int GetNumImageTypes() const

    {
        return 2;
    }

    // 0x83460418
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {
        // The two formats IsSupported accepts.
        rwASSERT(index >= 0 && index <= 1);
        if (index == 0)
        {
            return rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8;
        }
        return rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F;
    }

    // 0x834603A8
    virtual ~ContrastAbout()



    {
    }
};

/// The About that every Contrast returns (0x841FBB80: its dynamic initializer).
ContrastAbout gContrastAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter with levels 0 (no change).
*/
// 0x8344D9F8
Contrast::Contrast()
: mContrast(0.0f),
  mBrightness(0.0f)





{
}

/**
  \brief Copies a filter's settings.
  \param other  The filter to copy.
*/
// 0x8344DA10
Contrast::Contrast(const Contrast &other)
: mContrast(other.mContrast),
  mBrightness(other.mBrightness)


{
}

/**
  \brief Destroys the filter (nothing to release).
*/
// 0x8344DA28
Contrast::~Contrast()



{
}

/**
  \brief Assigns another filter's settings.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x8344DA30
Contrast &Contrast::operator=(const Contrast &other)



{
    if (this != &other)
    {
        mContrast = other.mContrast;
        mBrightness = other.mBrightness;
    }

    return *this;
}

/**
  \brief Gets the filter's About.
  \return  gContrastAbout.
*/
// 0x8344DA50
const IFilterAbout &Contrast::About() const


{
    return gContrastAbout;
}

/**
  \brief Adjusts the contrast and brightness of every mipmap level, cube face 0 and every volume slice
         of the image in place.
  \param image  The image (A8R8G8B8 or A32B32G32R32F).
  \return       The result of the last level's Lock (0 on success); -3000 when the image has no
                pixels, -3020 when ContrastAbout does not support its format.
*/
// 0x83472B20
int Contrast::Apply(Image &image)

{
    // Apply's results besides 0 and the Lock results (the names are this file's).
    enum { kResultNoSourceImage = -3000, kResultUnsupportedFormat = -3020 };

    if (!image.IsValid())
    {


        rwMESSAGE(("Attempt to contrast adjust NULL pixel data"));
        return kResultNoSourceImage;
    }
    if (!About().IsSupported(image.GetFormat()))
    {
        rwMESSAGE(("Attempt to contrast adjust an unsupported image format"));
        return kResultUnsupportedFormat;
    }

    int result = 0;
    for (unsigned int level = 0; level < image.GetNumMipmapLevels(); ++level)
    {
        // The level's size, at least 1.
        const unsigned int width = rw::math::fpu::Max(image.GetWidth(0) >> level, 1u);
        const unsigned int height = rw::math::fpu::Max(image.GetHeight(0) >> level, 1u);

        Image::Locked lock;
        result = image.Lock(Image::LOCK_READWRITE, lock, level, Image::CUBEFACES_FIRST);
        if (result >= 0)
        {
            unsigned char *slicePixels = static_cast<unsigned char *>(lock.pixels);
            const unsigned int numSlices = lock.volumeDepth;
            const unsigned int sliceOffset = lock.sliceOffset;

            for (unsigned int slice = 0; slice < numSlices; ++slice)
            {
                if (image.GetFormat() == Image::FORMAT_A8R8G8B8)
                {
                    ApplyContrastBrightness(slicePixels, lock.pitch, width, height, mContrast, mBrightness);
                }
                else
                {
                    ApplyContrastBrightnessFour32BitFloat(slicePixels, lock.pitch, width, height, mContrast,
                                                          mBrightness);
                }

                slicePixels += sliceOffset;
            }
            image.Unlock(lock);
        }
    }

    return result;
}

/**
  \brief Gets the contrast level.
  \return  The level, -100 to 100.
*/
// 0x8344DA60
float Contrast::GetContrastLevel() const








{
    return mContrast;
}

/**
  \brief Gets the brightness level.
  \return  The level, -100 to 100.
*/
// 0x8344DA68
float Contrast::GetBrightnessLevel() const







{
    return mBrightness;
}

/**
  \brief Sets the contrast level: -100 flattens the image to grey, 0 keeps it, levels towards 100
         stretch it (Apply uses at most 99).
  \param contrastLevel  The level, clamped to -100..100.
*/
// 0x8344DA70
void Contrast::SetContrastLevel(float contrastLevel)







{
    mContrast = rw::math::fpu::Min(rw::math::fpu::Max(contrastLevel, -100.0f), 100.0f);
}

/**
  \brief Sets the brightness level: -100 darkens by 128 steps of an 8 bit channel (0.5 of a float one),
         100 brightens by as much.
  \param brightnessLevel  The level, clamped to -100..100.
*/
// 0x8344DA98
void Contrast::SetBrightnessLevel(float brightnessLevel)














{
    mBrightness = rw::math::fpu::Min(rw::math::fpu::Max(brightnessLevel, -100.0f), 100.0f);
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
