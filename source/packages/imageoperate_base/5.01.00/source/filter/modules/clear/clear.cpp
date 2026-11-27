// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Clear, the image filter that fills every level and slice of an image with one colour, and its
/// About (ClearAbout).

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/clear.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/math/fpu/scalar.h"


/**
  \brief Fills the rows of an image with one texel value.
  \param pixels           The first texel.
  \param width            The texels per row.
  \param height           The rows.
  \param pixelRowPadding  The texels added to the pointer after each row.
  \param color            The texel to store.
*/
// 0x83458C48: ClearImage<rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> >
// 0x83458C98: ClearImage<rw::graphics::imageoperate::TexelBlock::A32R32G32B32F>
template <class T>
static void ClearImage(T *pixels, unsigned int width, unsigned int height, unsigned int pixelRowPadding, const T &color)
{
    while (height != 0)
    {
        for (unsigned int x = 0; x < width; ++x)
        {
            *pixels = color;
            ++pixels;
        }

        pixels += pixelRowPadding;
        --height;
    }
}







/// The formats the clear filter fills.
static const rw::graphics::imageoperate::Image::Format CLEARSUPPORTEDFORMATS[2] = {
    rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8,
    rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F
};
const int NUMCLEARSUPPORTEDFORMATS = sizeof(CLEARSUPPORTEDFORMATS) / sizeof(CLEARSUPPORTEDFORMATS[0]);

namespace {

/// The About of the Clear filter (gClearAbout): an official runtime filter that works in place
/// without a memory pool, for the CLEARSUPPORTEDFORMATS (GetImageType gives them by index).
class ClearAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    // 0x8345FD48
    virtual bool RequiresMemoryPool() const
    {
        return false;
    }

    // 0x8345FD50
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    // 0x8345FD58
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x8345FD60
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        if ((type == rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8) ||
            (type == rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F))
        {
            return true;
        }
        return false;
    }
    // 0x8345FD90
    virtual int GetNumImageTypes() const
    {
        return NUMCLEARSUPPORTEDFORMATS;
    }

    // 0x8345FD98
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {
        // GetNumImageTypes is NUMCLEARSUPPORTEDFORMATS.
        rwASSERT((index >= 0) && (index < NUMCLEARSUPPORTEDFORMATS));
        return CLEARSUPPORTEDFORMATS[index];
    }

    // 0x8345FD28
    virtual ~ClearAbout()
    {
    }
};

/// The About that every Clear returns (0x841FBB60: its dynamic initializer).
ClearAbout gClearAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {





/**
  \brief Constructs the filter with its defaults: transparent black in both colours.
*/
// 0x8345FE68
Clear::Clear()
: mColor(0, 0, 0, 0)
{
    mColorFloat.blue = 0.0f;
    mColorFloat.green = 0.0f;
    mColorFloat.red = 0.0f;
    mColorFloat.alpha = 0.0f;
}



/**
  \brief Copies a filter's settings.
  \param other  The filter to copy.
*/
// 0x8345FE98
Clear::Clear(const Clear &other)
: mColor(other.mColor),
  mColorFloat(other.mColorFloat)
{
}




/**
  \brief Destroys the filter (nothing to release).
*/
// 0x8345FED0
Clear::~Clear()
{
}





/**
  \brief Assigns another filter's settings.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x8345FED8
Clear &Clear::operator=(const Clear &other)
{
    if (this != &other)
    {
        mColor = other.mColor;
        mColorFloat = other.mColorFloat;
    }

    return *this;
}



/**
  \brief Gets the filter's About.
  \return  gClearAbout.
*/
// 0x8344B418
const IFilterAbout &Clear::About() const
{
    return gClearAbout;
}

/**
  \brief Fills every mipmap level, cube face 0 and every volume slice of the image in place: 32 bit
         formats with mColor, 128 bit formats with mColorFloat.
  \param image  The image to clear.
  \return       The result of the last level's Lock (0 on success); kResultNoSourceImage when the
                image has no pixels, kResultUnsupportedFormat when ClearAbout does not support its
                format.
*/
// 0x834722A8
int Clear::Apply(Image &image)
{
    // Apply's results besides 0 and the Lock results (the names are this file's).
    enum { kResultNoSourceImage = -3000, kResultUnsupportedFormat = -3020 };



    if (!image.IsValid())
    {
        rwMESSAGE(("Attempt to clear NULL pixel data"));
        return kResultNoSourceImage;
    }
    if (!About().IsSupported(image.GetFormat()))
    {
        rwMESSAGE(("Attempt to clear an unsupported image format"));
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
            // Row padding in texels; the game subtracts the wrong way round (unpadded rows only).
            const unsigned int pixelRowPadding = width - (lock.pitch * 8) / image.GetDepth();
            const unsigned int numSlices = lock.volumeDepth;
            const unsigned int sliceOffset = lock.sliceOffset;

            for (unsigned int slice = 0; slice < numSlices; ++slice)
            {
                if (image.GetDepth() > 32)
                {
                    if (image.GetDepth() == 128)
                    {
                        ClearImage(reinterpret_cast<TexelBlock::A32R32G32B32F *>(slicePixels), width, height,
                                   pixelRowPadding, mColorFloat);
                    }
                }
                else
                {
                    ClearImage(reinterpret_cast<ArgbTemplate<unsigned char,unsigned int,255> *>(slicePixels), width,
                               height, pixelRowPadding, mColor);
                }
                slicePixels += sliceOffset;
            }
            image.Unlock(lock);
        }
    }

    return result;
}

/**
  \brief Gets the colour 32 bit formats are filled with.
  \param outColor  Receives the colour.
*/
// 0x8345FF18
void Clear::GetColor(ArgbTemplate<unsigned char,unsigned int,255> &outColor) const
{
    outColor = mColor;
}


/**
  \brief Gets the colour 128 bit float formats are filled with.
  \return  The colour.
*/
// 0x8344B428
const TexelBlock::A32R32G32B32F &Clear::GetColorFloat() const
{
    return mColorFloat;
}


/**
  \brief Sets the colour 32 bit formats are filled with.
  \param color  The colour.
*/
// 0x8345FF30
void Clear::SetColor(const ArgbTemplate<unsigned char,unsigned int,255> &color)
{
    mColor = color;
}

/**
  \brief Sets the colour 128 bit float formats are filled with.
  \param color  The colour.
*/
// 0x8344B430
void Clear::SetColorFloat(const TexelBlock::A32R32G32B32F &color)
{
    mColorFloat = color;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
