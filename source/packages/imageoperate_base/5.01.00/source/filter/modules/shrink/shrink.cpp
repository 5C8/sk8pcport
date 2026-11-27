// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Shrink, the image filter that finds the bounds of the content of an image, and its About (ShrinkAbout).

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/shrink.h"
#include "rw/graphics/imageoperate/texelblock.h"
#include "rw/math/fpu/scalar.h"

namespace {

/// Alpha below which a pixel counts as transparent.
static const float EPSILON = 1.0e-6f;

/// The formats Shrink supports (ShrinkAbout::GetImageType).
const int NUMSHRINKSUPPORTEDFORMATS = 4;
static const rw::graphics::imageoperate::Image::Format SHRINKSUPPORTEDFORMATS[NUMSHRINKSUPPORTEDFORMATS] = {
    rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8, rw::graphics::imageoperate::Image::FORMAT_A8B8G8R8,
    rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F, rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F};

/// A rectangle of an image in pixels: left and top inclusive, right and bottom exclusive.
struct ImageRect
{
    int mLeft;
    int mRight;
    int mTop;
    int mBottom;
    ImageRect(int, int, int, int);
};

// 0x83450748
ImageRect::ImageRect(int left, int right, int top, int bottom)
: mLeft(left), mRight(right), mTop(top), mBottom(bottom)
{
}
/** \brief True when color1 and color2 have the same red, green, blue and alpha. */
// 0x8345B920: AreColorsSame<A8R8G8B8>; 0x8345B970: AreColorsSame<A32B32G32R32F>
template <typename T> bool AreColorsSame(const T &color1, const T &color2)
{
    return (color1.red == color2.red) && (color1.green == color2.green) && (color1.blue == color2.blue) &&
           (color1.alpha == color2.alpha);
}

/**
  \brief True when every pixel of a column between two rows is empty: transparent (checkTransparent)
         or of frameColor (checkFrameColor). pitch: bytes per row; pixelSize: sizeof(T).
*/
// 0x8346DB20: IsColumnEmpty<A8R8G8B8>
// 0x8346DD30: IsColumnEmpty<A32B32G32R32F>
template <typename T>
bool IsColumnEmpty(const unsigned char *pixels, unsigned int pitch, int column, int frameTop, int frameBottom,
                   T frameColor, bool checkTransparent, bool checkFrameColor, unsigned int pixelSize)

{
    const unsigned char *pixelData = &pixels[pitch * frameTop + column * pixelSize];

    for (int row = frameTop; row < frameBottom; ++row)
    {
        const T &pixel = *reinterpret_cast<const T *>(pixelData);
        const bool isEmpty = (checkTransparent && (rw::math::fpu::Abs<float>(pixel.alpha) < EPSILON)) ||
                             (checkFrameColor && AreColorsSame(frameColor, pixel));
        if (!isEmpty)
        {
            return false;
        }
        pixelData += pitch;
    }
    return true;
}

/**
  \brief True when every pixel of a row between two columns is empty: transparent (checkTransparent)
         or of frameColor (checkFrameColor).
  \param pitch      The bytes per pixel row.
  \param pixelSize  The bytes per pixel (sizeof(T)).
*/
// 0x8346DC28: IsRowEmpty<A8R8G8B8>
// 0x8346DE18: IsRowEmpty<A32B32G32R32F>
template <typename T>
bool IsRowEmpty(const unsigned char *pixels, int pitch, int row, int frameLeft, int frameRight, T frameColor,
                bool checkTransparent, bool checkFrameColor, unsigned int pixelSize)











{
    const unsigned char *pixelData = &pixels[pitch * row + frameLeft * pixelSize];

    for (int column = frameLeft; column < frameRight; ++column)
    {
        const T &pixel = *reinterpret_cast<const T *>(pixelData);
        const bool isEmpty = (checkTransparent && (rw::math::fpu::Abs<float>(pixel.alpha) < EPSILON)) ||
                             (checkFrameColor && AreColorsSame(frameColor, pixel));
        if (!isEmpty)
        {
            return false;
        }
        pixelData += pixelSize;
    }
    return true;
}

/**
  \brief Moves each side of imgRect inwards past the empty columns and rows (see IsColumnEmpty,
         IsRowEmpty): left, then right, then top, then bottom, each within the sides found so far.
         A fully empty image keeps its left and top; right and bottom stay where they were.
  \param pitch       The bytes per pixel row.
  \param imgRect     The rectangle to shrink, the whole image on entry.
  \param frameColor  The colour that counts as empty when checkFrameColor is set.
*/
// 0x834821E0: ShrinkFourSides<A8R8G8B8>
// 0x83482388: ShrinkFourSides<A32B32G32R32F>
template <typename T>
void ShrinkFourSides(const unsigned char *pixels, int pitch, ImageRect &imgRect, T frameColor, bool checkTransparent,
                     bool checkFrameColor)





{
    for (int column = imgRect.mLeft; column < imgRect.mRight; ++column)
    {
        if (!IsColumnEmpty(pixels, pitch, column, imgRect.mTop, imgRect.mBottom, frameColor, checkTransparent,
                           checkFrameColor, sizeof(T)))
        {
            imgRect.mLeft = column;
            break;
        }
    }

    for (int column = imgRect.mRight - 1; column >= imgRect.mLeft; --column)
    {
        if (!IsColumnEmpty(pixels, pitch, column, imgRect.mTop, imgRect.mBottom, frameColor, checkTransparent,
                           checkFrameColor, sizeof(T)))
        {
            imgRect.mRight = column + 1;
            break;
        }
    }

    for (int row = imgRect.mTop; row < imgRect.mBottom; ++row)
    {
        if (!IsRowEmpty(pixels, pitch, row, imgRect.mLeft, imgRect.mRight, frameColor, checkTransparent,
                        checkFrameColor, sizeof(T)))
        {
            imgRect.mTop = row;
            break;
        }
    }

    for (int row = imgRect.mBottom - 1; row >= imgRect.mTop; --row)
    {
        if (!IsRowEmpty(pixels, pitch, row, imgRect.mLeft, imgRect.mRight, frameColor, checkTransparent,
                        checkFrameColor, sizeof(T)))
        {
            imgRect.mBottom = row + 1;
            break;
        }
    }
}



































/// The About of the Shrink filter (gShrinkAbout): an official runtime filter that works in place
/// (no output image, no memory pool), for A8R8G8B8, A8B8G8R8, A32R32G32B32F and A32B32G32R32F.
class ShrinkAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    // 0x83465BD8
    virtual bool RequiresMemoryPool() const
    {
        return false;
    }

    // 0x83465BE0
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    // 0x83465BE8
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x83465BF0
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        if ((type == rw::graphics::imageoperate::Image::FORMAT_A8B8G8R8) ||
            (type == rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8) ||
            (type == rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F) ||
            (type == rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F))
            return true;
        return false;
    }

    // 0x83465C40
    virtual int GetNumImageTypes() const
    {
        return NUMSHRINKSUPPORTEDFORMATS;
    }

    // 0x83465C48
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {

        rwASSERT((index >= 0) && (index < NUMSHRINKSUPPORTEDFORMATS));
        return SHRINKSUPPORTEDFORMATS[index];
    }

    // 0x83465BB8
    virtual ~ShrinkAbout()
    {
    }
};

/// The About that every Shrink returns (0x841FBEA8: its dynamic initializer).
ShrinkAbout gShrinkAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {









/**
  \brief Constructs the filter: removes transparent borders, not borders of the upper left colour.
*/
// 0x83450760
Shrink::Shrink()
: mRemoveTransparent(true),
  mRemoveUpperLeft(false),
  mLeft(0),
  mTop(0),
  mRight(0),
  mBottom(0)
{
}







/**
  \brief Copy constructor.
  \param other  The filter to copy.
*/
// 0x83450788
Shrink::Shrink(const Shrink &other)
: mRemoveTransparent(other.mRemoveTransparent),
  mRemoveUpperLeft(other.mRemoveUpperLeft),
  mLeft(other.mLeft),
  mTop(other.mTop),
  mRight(other.mRight),
  mBottom(other.mBottom)
{
}




/**
  \brief Destructor (nothing to release).
*/
// 0x834507C0
Shrink::~Shrink()
{
}





/**
  \brief Copies the settings and the last result of another filter.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x834507C8
Shrink &Shrink::operator=(const Shrink &other)
{
    if (this != &other)
    {
        mRemoveTransparent = other.mRemoveTransparent;
        mRemoveUpperLeft = other.mRemoveUpperLeft;
        mLeft = other.mLeft;
        mTop = other.mTop;
        mRight = other.mRight;
        mBottom = other.mBottom;
    }
    return *this;
}




/**
  \brief Gets the description of the filter.
  \return  gShrinkAbout.
*/
// 0x83450808
const IFilterAbout &Shrink::About() const
{
    return gShrinkAbout;
}






/**
  \brief Finds the content rectangle of the top mipmap level (read with GetNewXOrigin, GetNewYOrigin,
         GetNewWidth, GetNewHeight); the image is not changed. With neither removal set the result
         is the whole image.
  \param image  The image to examine.
  \return       0 or the result of the lock; -3000 for an invalid image, -3020 for an unsupported
                format.
*/
// 0x83489760
int Shrink::Apply(const Image &image)
{
    // Apply's results besides 0 and the Lock results (the names are this file's).
    enum { kResultInvalidImage = -3000, kResultUnsupportedFormat = -3020 };

    if (!image.IsValid())
    {


        rwMESSAGE(("Attempt to shrink an invalid image"));
        return kResultInvalidImage;
    }
    if (!About().IsSupported(image.GetFormat()))
    {
        rwMESSAGE(("Attempt to half alpha an unsupported image format")); // HalfAlpha's text, kept from the binary
        return kResultUnsupportedFormat;
    }

    mLeft = 0;
    mTop = 0;
    mRight = static_cast<int>(image.GetWidth());
    mBottom = static_cast<int>(image.GetHeight());
    ImageRect imgRect(mLeft, mRight, mTop, mBottom);

    if (!mRemoveTransparent && !mRemoveUpperLeft)
    {
        return 0;
    }

    Image::Locked lock;
    const int result = image.Lock(Image::LOCK_READ, lock, 0);
    if (result >= 0)
    {
        // The upper left pixel gives the frame colour.
        if (image.GetDepth() <= 32)
        {
            ShrinkFourSides(static_cast<const unsigned char *>(lock.pixels), lock.pitch, imgRect,
                            *static_cast<const TexelBlock::A8R8G8B8 *>(lock.pixels), mRemoveTransparent,
                            mRemoveUpperLeft);
        }
        else if (image.GetDepth() == 128)
        {
            ShrinkFourSides(static_cast<const unsigned char *>(lock.pixels), lock.pitch, imgRect,
                            *static_cast<const TexelBlock::A32B32G32R32F *>(lock.pixels), mRemoveTransparent,
                            mRemoveUpperLeft);
        }
        image.Unlock(lock);

        mLeft = imgRect.mLeft;
        mTop = imgRect.mTop;
        mRight = imgRect.mRight;
        mBottom = imgRect.mBottom;







        rwASSERT(mLeft >= 0);
        rwASSERT(mTop >= 0);
        rwASSERT(mRight >= mLeft);
        rwASSERT(mBottom >= mTop);
        rwASSERT(mRight <= static_cast<int>(image.GetWidth()));
        rwASSERT(mBottom <= static_cast<int>(image.GetHeight()));
    }

    return result;
}

/**
  \brief Whether Apply treats transparent pixels as empty.
  \return  The setting.
*/
// 0x83450818
bool Shrink::GetRemoveTransparent() const
{
    return mRemoveTransparent;
}



/**
  \brief Whether Apply treats pixels of the upper left pixel's colour as empty.
  \return  The setting.
*/
// 0x83450820
bool Shrink::GetRemoveUpperLeft() const
{
    return mRemoveUpperLeft;
}





/**
  \brief The left of the content found by the last Apply.
  \return  The column.
*/
// 0x83450828
int Shrink::GetNewXOrigin() const
{
    return mLeft;
}




/**
  \brief The top of the content found by the last Apply.
  \return  The row.
*/
// 0x83450830
int Shrink::GetNewYOrigin() const
{
    return mTop;
}




/**
  \brief The width of the content found by the last Apply.
  \return  The width in pixels.
*/
// 0x83450838
int Shrink::GetNewWidth() const
{
    return mRight - mLeft;
}




/**
  \brief The height of the content found by the last Apply.
  \return  The height in pixels.
*/
// 0x83450848
int Shrink::GetNewHeight() const
{
    return mBottom - mTop;
}

/**
  \brief Sets whether Apply treats transparent pixels as empty.
  \param removeTransparent  The setting.
*/
// 0x83450858
void Shrink::SetRemoveTransparent(bool removeTransparent)
{
    mRemoveTransparent = removeTransparent;
}




/**
  \brief Sets whether Apply treats pixels of the upper left pixel's colour as empty.
  \param removeUpperLeft  The setting.
*/
// 0x83450860
void Shrink::SetRemoveUpperLeft(bool removeUpperLeft)
{
    mRemoveUpperLeft = removeUpperLeft;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
