// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MapRectangle, the image filter that draws a transformed rectangle of a source image into an
/// A8R8G8B8 image, its About (MapRectangleAbout) and its pixel helpers: color multiply, bounds and
/// clipping of rectangles, the two blend modes and point / bilinear sampling of the source.

#include <math.h>

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/maprectangle.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/matrix33_operation_platform_inline.h"
#include "source/filter/modules/blend/private_rectangle.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// 1/255: scales an 8-bit channel to [0, 1].
static const float OneOver255 = 1.0f / 255.0f;

/// How far the corners of the source rectangle are moved out before they are transformed, so the
/// destination bounds cover every pixel the bilinear filter touches.
static const float boundPadding = 1.0f;

/// The pixel writers of the blend modes, indexed by MapRectangle::BlendMode.
static void (*const gCopyPixelFunctions[MapRectangle::BLENDMODE_INTERNALNUMMODES])(ArgbTemplate<unsigned char,unsigned int,255> *,
                                                                                  const ArgbTemplate<unsigned char,unsigned int,255> *) =
{
    CopyPixelBlendModeOff,
    CopyPixelBlendModeComposite
};

/**
  \brief Multiplies two colors channel by channel, each channel as a fraction of 255.
  \param outColor  Receives the product.
  \param color1    The first color.
  \param color2    The second color.
*/
// 0x83463718
inline void MultARGB(ArgbTemplate<unsigned char,unsigned int,255> *outColor, ArgbTemplate<unsigned char,unsigned int,255> *color1,
              ArgbTemplate<unsigned char,unsigned int,255> *color2)










{
    // Both colors are read before outColor is written (outColor may be one of them).
    const unsigned char alpha1 = color1->GetA();
    const unsigned char red1 = color1->GetR();
    const unsigned char green1 = color1->GetG();
    const unsigned char blue1 = color1->GetB();
    const unsigned char alpha2 = color2->GetA();
    const unsigned char red2 = color2->GetR();
    const unsigned char green2 = color2->GetG();
    const unsigned char blue2 = color2->GetB();
    outColor->Set(static_cast<unsigned char>((alpha1 * OneOver255) * (alpha2 * OneOver255) * 255.0f),
              static_cast<unsigned char>((red1 * OneOver255) * (red2 * OneOver255) * 255.0f),
              static_cast<unsigned char>((green1 * OneOver255) * (green2 * OneOver255) * 255.0f),
              static_cast<unsigned char>((blue1 * OneOver255) * (blue2 * OneOver255) * 255.0f));
}

/**
  \brief Sets bound to the integer bounding rectangle (truncated) of four points.
*/
// 0x83476100
inline void createBound(const rw::math::vpu::Vector3 &tl, const rw::math::vpu::Vector3 &bl, const rw::math::vpu::Vector3 &tr,
                 const rw::math::vpu::Vector3 &br, Rectangle &bound)



{
    const rw::math::vpu::Vector3 maxCorner = rw::math::vpu::Max(rw::math::vpu::Max(rw::math::vpu::Max(tl, bl), tr), br);
    const rw::math::vpu::Vector3 minCorner = rw::math::vpu::Min(rw::math::vpu::Min(rw::math::vpu::Min(tl, bl), tr), br);
    const int maxY = static_cast<int>(maxCorner.GetY().GetFloat());
    const int minY = static_cast<int>(minCorner.GetY().GetFloat());
    const int maxX = static_cast<int>(maxCorner.GetX().GetFloat());
    const int minX = static_cast<int>(minCorner.GetX().GetFloat());
    bound.SetBounds(minX, maxX, minY, maxY);
}

/**
  \brief Tells whether a point lies in a rectangle (edges included).
  \param x        The point's x.
  \param y        The point's y.
  \param refRect  The rectangle (ordered).
  \return         True when the point is inside.
*/
// 0x8344EE10
inline bool PointInRect(const int x, const int y, const Rectangle &refRect)










{



    rwASSERT(refRect.Left() <= refRect.Right());
    rwASSERT(refRect.Top() <= refRect.Bottom());

    if ((x < refRect.Left()) || (x > refRect.Right()) || (y < refRect.Top()) || (y > refRect.Bottom()))
    {
        return false;
    }

    return true;
}

/**
  \brief Moves a point into a rectangle (edges included).
  \param x        The point's x, clamped in place.
  \param y        The point's y, clamped in place.
  \param refRect  The rectangle (ordered).
*/
// 0x83463860
inline void ClipPointToRect(int &x, int &y, const Rectangle &refRect)





{



    rwASSERT(refRect.Left() <= refRect.Right());
    rwASSERT(refRect.Top() <= refRect.Bottom());

    x = rw::math::fpu::Max(x, refRect.Left());
    x = rw::math::fpu::Min(x, refRect.Right());
    y = rw::math::fpu::Max(y, refRect.Top());
    y = rw::math::fpu::Min(y, refRect.Bottom());
}

/**
  \brief Clips a rectangle to another one.
  \param rect     The rectangle (ordered), clipped in place.
  \param refRect  The rectangle to clip to (ordered).
  \return         False (rect unchanged) when the rectangles do not overlap.
*/
// 0x83463988
inline bool ClipRectToRect(Rectangle &rect, const Rectangle &refRect)



{



    rwASSERT(rect.Left() <= rect.Right());
    rwASSERT(rect.Top() <= rect.Bottom());
    rwASSERT(refRect.Left() <= refRect.Right());
    rwASSERT(refRect.Top() <= refRect.Bottom());

    if ((rect.Right() < refRect.Left()) || (rect.Left() > refRect.Right()) ||
        (rect.Bottom() < refRect.Top()) || (rect.Top() > refRect.Bottom()))
    {
        return false;
    }

    int left = rect.Left();
    int right = rect.Right();
    int top = rect.Top();
    int bottom = rect.Bottom();
    ClipPointToRect(left, top, refRect);
    ClipPointToRect(right, bottom, refRect);
    rect.SetBounds(left, right, top, bottom);
    return true;
}

/**
  \brief BLENDMODE_OFF: the detail pixel replaces the base pixel.
*/
// 0x83463BC0
inline void CopyPixelBlendModeOff(ArgbTemplate<unsigned char,unsigned int,255> *base, const ArgbTemplate<unsigned char,unsigned int,255> *detail)

















{
    base->FromUInt(detail->AsUInt());
}

/**
  \brief BLENDMODE_COMPOSITE: composites the detail pixel over the base pixel ("over" with
         straight alpha: the colors are premultiplied, blended and divided by the new alpha).
*/
// 0x83463BD0
inline void CopyPixelBlendModeComposite(ArgbTemplate<unsigned char,unsigned int,255> *base,
                                 const ArgbTemplate<unsigned char,unsigned int,255> *detail)




{
    ArgbTemplate<unsigned char,unsigned int,255> premultipliedDetailColor;
    ArgbTemplate<unsigned char,unsigned int,255> premultipliedBaseColor;

    const float detailAlpha = detail->GetA() * OneOver255;
    const float baseAlpha = base->GetA() * OneOver255;
    const float invDetailAlpha = (255 - detail->GetA()) * OneOver255;
    const float alpha = invDetailAlpha * baseAlpha + detailAlpha;

    base->SetA(static_cast<unsigned char>(alpha * 255.0));
    if (!rw::math::fpu::IsZero(alpha, rw::math::fpu::EPSILON))
    {
        const float invAlpha = 1.0f / alpha;

        premultipliedDetailColor = *detail * detailAlpha;
        premultipliedBaseColor = *base * baseAlpha;
        base->SetR(static_cast<unsigned char>((premultipliedBaseColor.GetR() * invDetailAlpha + premultipliedDetailColor.GetR()) * invAlpha));
        base->SetG(static_cast<unsigned char>((premultipliedBaseColor.GetG() * invDetailAlpha + premultipliedDetailColor.GetG()) * invAlpha));
        base->SetB(static_cast<unsigned char>((premultipliedBaseColor.GetB() * invDetailAlpha + premultipliedDetailColor.GetB()) * invAlpha));
    }
}

/**
  \brief Reads the pixel (x, y) of a locked image as A8R8G8B8.
  \param outColor            Receives the pixel.
  \param lock                The locked image.
  \param width               The image width (for the assert).
  \param height              The image height (for the assert).
  \param srcDepth            Bits per pixel of the image.
  \param pixelMoverFromBase  Converts the image's format to A8R8G8B8; NULL for an A8R8G8B8 image.
*/
// 0x83463DE8
inline void SampleTextureInt32(ArgbTemplate<unsigned char,unsigned int,255> *outColor, Image::Locked &lock, int width, int height, int x, int y,
                        signed char srcDepth, int (*pixelMoverFromBase)(void *, const void *, unsigned int))





































{



    rwASSERT((x >= 0) && (y >= 0) && (x < width) && (y < height));

    ArgbTemplate<unsigned char,unsigned int,255> srcColor;
    unsigned char *pixels = static_cast<unsigned char *>(lock.pixels);
    if (pixelMoverFromBase != NULL)
    {
        pixelMoverFromBase(&srcColor, pixels + y * lock.pitch + x * (srcDepth / 8), 1);
    }
    else
    {
        srcColor = *reinterpret_cast<ArgbTemplate<unsigned char,unsigned int,255> *>(pixels + y * lock.pitch + x * 4);
    }

    *outColor = srcColor;
}

/**
  \brief Samples a locked image at a float position: the nearest pixel (SAMPLEMODE_POINT) or the
         bilinear mix of the four pixels around it (SAMPLEMODE_BILINEAR; the weight of pixels
         outside the image goes to the ones inside).
  \param sampleX     The position's x, in pixels.
  \param sampleY     The position's y, in pixels.
  \param sampleMode  The sampling mode (the other parameters are those of SampleTextureInt32).
*/
// 0x83463F08
inline void SampleTextureReal32(int (*pixelMoverFromBase)(void *, const void *, unsigned int), ArgbTemplate<unsigned char,unsigned int,255> *outColor,
                         Image::Locked &lock, int width, int height, float sampleX, float sampleY, signed char srcDepth,
                         const MapRectangle::SampleMode &sampleMode)



{
    switch (sampleMode)
    {
    case MapRectangle::SAMPLEMODE_POINT:
        {
            const int x = static_cast<int>(rw::math::fpu::Round(sampleX));
            const int y = static_cast<int>(rw::math::fpu::Round(sampleY));
            SampleTextureInt32(outColor, lock, width, height, x, y, srcDepth, pixelMoverFromBase);
        }
        break;

    case MapRectangle::SAMPLEMODE_BILINEAR:
        {
            ArgbTemplate<unsigned char,unsigned int,255> c11;
            ArgbTemplate<unsigned char,unsigned int,255> c01;
            ArgbTemplate<unsigned char,unsigned int,255> c10;
            ArgbTemplate<unsigned char,unsigned int,255> c00;

            // The four pixels around the position: columns x0 and x1, rows y0 and y1.
            const float x0 = rw::math::vpu::Floor(rw::math::vpu::VecFloat(sampleX)).GetFloat();
            const float y0 = rw::math::vpu::Floor(rw::math::vpu::VecFloat(sampleY)).GetFloat();
            const float x1 = rw::math::vpu::Ceil(rw::math::vpu::VecFloat(sampleX)).GetFloat();
            const float y1 = rw::math::vpu::Ceil(rw::math::vpu::VecFloat(sampleY)).GetFloat();
            const float fracX = sampleX - x0;
            const float fracY = sampleY - y0;

            float w11 = fracY * fracX;
            float w10 = (1.0f - fracY) * fracX;
            float w00 = (1.0f - fracX) * (1.0f - fracY);
            float w01 = (1.0f - fracX) * fracY;

            // A column or row outside the image gives its weight to the other one.
            if (x0 < 0.0f)
            {
                w10 += w00;
                w11 += w01;
                w00 = 0.0f;
                w01 = 0.0f;
            }
            else if (x0 >= static_cast<float>(width))
            {
                w00 += w10;
                w01 += w11;
                w10 = 0.0f;
                w11 = 0.0f;
            }

            if (y0 < 0.0f)
            {
                w01 += w00;
                w11 += w10;
                w00 = 0.0f;
                w10 = 0.0f;
            }
            else
            {
                if (y0 >= static_cast<float>(height))
                {
                    w00 += w01;
                    w10 += w11;
                    w01 = 0.0f;
                    w11 = 0.0f;
                }

                if (w00 != 0.0f)
                {
                    SampleTextureInt32(&c00, lock, width, height, static_cast<int>(x0), static_cast<int>(y0), srcDepth, pixelMoverFromBase);
                }
                if (w10 != 0.0f)
                {
                    SampleTextureInt32(&c10, lock, width, height, static_cast<int>(x1), static_cast<int>(y0), srcDepth, pixelMoverFromBase);
                }
            }

            if (w01 != 0.0f)
            {
                SampleTextureInt32(&c01, lock, width, height, static_cast<int>(x0), static_cast<int>(y1), srcDepth, pixelMoverFromBase);
            }
            if (w11 != 0.0f)
            {
                SampleTextureInt32(&c11, lock, width, height, static_cast<int>(x1), static_cast<int>(y1), srcDepth, pixelMoverFromBase);
            }

            outColor->SetA(static_cast<unsigned char>(rw::math::fpu::Clamp(
                c10.GetA() * w10 + c11.GetA() * w11 + c01.GetA() * w01 + c00.GetA() * w00, 0.0f, 255.0f)));
            outColor->SetR(static_cast<unsigned char>(rw::math::fpu::Clamp(
                c10.GetR() * w10 + c11.GetR() * w11 + c01.GetR() * w01 + c00.GetR() * w00, 0.0f, 255.0f)));
            outColor->SetG(static_cast<unsigned char>(rw::math::fpu::Clamp(
                c10.GetG() * w10 + c11.GetG() * w11 + c01.GetG() * w01 + c00.GetG() * w00, 0.0f, 255.0f)));
            outColor->SetB(static_cast<unsigned char>(rw::math::fpu::Clamp(
                c10.GetB() * w10 + c11.GetB() * w11 + c01.GetB() * w01 + c00.GetB() * w00, 0.0f, 255.0f)));
        }
        break;

    default:















        rwASSERTM(0, ("Unknown sample mode specified: %d.", sampleMode));
        break;
    }
}

namespace {

/// The About of the MapRectangle filter (gMapRectangleAbout): an official runtime filter that works
/// in place without a memory pool, for A8R8G8B8 destination images.
class MapRectangleAbout : public IFilterAbout
{
public:
    // 0x83464580
    virtual bool RequiresMemoryPool() const












    {
        return false;
    }

    // 0x83464588
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    // 0x83464590
    virtual IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x83464598
    virtual bool IsSupported(const Image::Format &type) const
    {
        return type == Image::FORMAT_A8R8G8B8;
    }

    // 0x834645B8
    virtual int GetNumImageTypes() const




    {
        return 1;
    }

    // 0x834645C0
    virtual Image::Format GetImageType(int index) const
    {

        rwASSERT(index == 0);
        return Image::FORMAT_A8R8G8B8;
    }

    // 0x83464560
    virtual ~MapRectangleAbout()
    {
    }
};

/// The About that every MapRectangle returns (0x841FBE48: its dynamic initializer).
MapRectangleAbout gMapRectangleAbout;

} // namespace

/**
  \brief Constructs the filter: identity transform, no source image, empty source rectangle,
         opaque white shade, BLENDMODE_OFF, SAMPLEMODE_BILINEAR.
*/
// 0x834761E8
MapRectangle::MapRectangle()
: mTransform(rw::math::vpu::GetMatrix33_Identity()),
  mLeft(0),
  mTop(0),
  mRight(0),
  mBottom(0),
  mShadeColor(255, 255, 255, 255),
  mBlendMode(BLENDMODE_OFF),
  mSampleMode(SAMPLEMODE_BILINEAR)

















{
}

/**
  \brief Copies a filter (the source image is shared, not owned).
  \param other  The filter to copy.
*/
// 0x83464678
MapRectangle::MapRectangle(const MapRectangle &other)
: mTransform(other.mTransform),
  mSource(other.mSource),
  mLeft(other.mLeft),
  mTop(other.mTop),
  mRight(other.mRight),
  mBottom(other.mBottom),
  mShadeColor(other.mShadeColor),
  mBlendMode(other.mBlendMode),
  mSampleMode(other.mSampleMode)





{
}

/**
  \brief Destroys the filter.
*/
// 0x83464778
MapRectangle::~MapRectangle()



{
}

/**
  \brief Assigns another filter's settings (the source image is shared, not owned).
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x83464780
MapRectangle &MapRectangle::operator=(const MapRectangle &other)



{
    if (this != &other)
    {
        mTransform = other.mTransform;
        mSource = other.mSource;
        mLeft = other.mLeft;
        mTop = other.mTop;
        mRight = other.mRight;
        mBottom = other.mBottom;
        mShadeColor = other.mShadeColor;
        mBlendMode = other.mBlendMode;
        mSampleMode = other.mSampleMode;
    }

    return *this;
}

/**
  \brief Draws the source rectangle, transformed by mTransform, into the image: every destination
         pixel inside the transformed bounds whose inverse-transformed position falls in the source
         rectangle gets the sampled source color times mShadeColor, written as mBlendMode says.
         Only the first mipmap level and cube face are used.
  \param dest  The destination image (A8R8G8B8).
  \return      0 on success (also when nothing is drawn), the Lock result when a lock fails; -3000
               when the destination has no pixels or is not A8R8G8B8, -3040 when there is no
               source image or the blend or sample mode is invalid.
*/
// 0x834762C0
int MapRectangle::Apply(Image &dest)




{
    // Apply's results besides 0 and the Lock results (the names are this file's).
    enum { kResultNoDestImage = -3000, kResultInvalidSettings = -3040 };

    Rectangle srcMapRect;
    Rectangle srcImageRect;
    Rectangle destBoundRect;
    Rectangle destImageRect;
    ArgbTemplate<unsigned char,unsigned int,255> sampledColor;
    ArgbTemplate<unsigned char,unsigned int,255> finalSrcColor;

    if (!dest.IsValid())
    {














        rwMESSAGE(("Attempt to map to a non-existent destination image"));
        return kResultNoDestImage;
    }
    if (dest.GetFormat() != Image::FORMAT_A8R8G8B8)
    {
        rwMESSAGE(("Attempt to map to a destination image that is not supprted by MapRectangle."));
        return kResultNoDestImage;
    }
    if (!mSource.IsValid())
    {
        rwMESSAGE(("Attempt to blend to a non-existent detail image"));
        return kResultInvalidSettings;
    }
    if ((mBlendMode != BLENDMODE_OFF) && (mBlendMode != BLENDMODE_COMPOSITE))
    {

        rwMESSAGE(("Invalid blending mode"));
        return kResultInvalidSettings;
    }
    if ((mSampleMode < SAMPLEMODE_POINT) || (mSampleMode > SAMPLEMODE_INTERNALNUMMODES))
    {
        rwMESSAGE(("Invalid sampling mode"));
        return kResultInvalidSettings;
    }

    const unsigned int destHeight = rw::math::fpu::Max(dest.GetImageDescriptor().GetHeight(), 1u);
    const unsigned int destWidth = rw::math::fpu::Max(dest.GetImageDescriptor().GetWidth(), 1u);
    const unsigned int srcHeight = rw::math::fpu::Max(mSource.GetImageDescriptor().GetHeight(), 1u);
    const unsigned int srcWidth = rw::math::fpu::Max(mSource.GetImageDescriptor().GetWidth(), 1u);

    // The source rectangle, clipped to the source image.
    srcMapRect.SetRect(mLeft, mTop, mRight - mLeft, mBottom - mTop);
    srcImageRect.SetRect(0, 0, srcWidth, srcHeight);
    if (!ClipRectToRect(srcMapRect, srcImageRect))
    {
        return 0;
    }

    // Its corners, padded and transformed, bound the destination pixels to visit.
    rw::math::vpu::Vector3 rectBR(srcMapRect.Left() - boundPadding, srcMapRect.Top() - boundPadding, 1.0f);
    rw::math::vpu::Vector3 rectTL(srcMapRect.Left() - boundPadding, srcMapRect.Bottom() + boundPadding, 1.0f);
    rw::math::vpu::Vector3 rectTR(srcMapRect.Right() + boundPadding, srcMapRect.Top() - boundPadding, 1.0f);
    rw::math::vpu::Vector3 rectBL(srcMapRect.Right() + boundPadding, srcMapRect.Bottom() + boundPadding, 1.0f);
    rectTL = rectTL * mTransform;
    rectBL = rectBL * mTransform;
    rectTR = rectTR * mTransform;
    rectBR = rectBR * mTransform;
    createBound(rectTL, rectBL, rectTR, rectBR, destBoundRect);

    destImageRect.SetRect(0, 0, destWidth - 1, destHeight - 1);
    if (!ClipRectToRect(destBoundRect, destImageRect))
    {
        return 0;
    }

    int (*pixelMoverFromBase)(void *, const void *, unsigned int);
    if (mSource.GetFormat() == Image::FORMAT_A8R8G8B8)
    {
        pixelMoverFromBase = NULL;
    }
    else
    {
        pixelMoverFromBase = Convert::FindPixelMover(mSource.GetFormat(), Image::FORMAT_A8R8G8B8);










        rwASSERT(pixelMoverFromBase != NULL);
    }

    Image::Locked inLock;
    int result = mSource.Lock(Image::LOCK_READ, inLock, 0, Image::CUBEFACES_FIRST);
    if (result < 0)
    {
        return result;
    }
    Image::Locked outLock;
    result = dest.Lock(Image::LOCK_READWRITE, outLock, 0, Image::CUBEFACES_FIRST);
    if (result < 0)
    {
        return result;
    }

    // Each destination pixel is mapped back into the source.
    rw::math::vpu::VecFloat determinant;
    const rw::math::vpu::Matrix33 inverseTransform = rw::math::vpu::Inverse(mTransform, determinant);

    unsigned char *destRow = static_cast<unsigned char *>(outLock.pixels) + destBoundRect.Top() * outLock.pitch;
    for (int y = destBoundRect.Top(); y <= destBoundRect.Bottom(); ++y)
    {
        ArgbTemplate<unsigned char,unsigned int,255> *destPixel =
            reinterpret_cast<ArgbTemplate<unsigned char,unsigned int,255> *>(destRow) + destBoundRect.Left();
        for (int x = destBoundRect.Left(); x <= destBoundRect.Right(); ++x)
        {
            const rw::math::vpu::Vector3 srcPos =
                rw::math::vpu::Vector3(static_cast<float>(x), static_cast<float>(y), 1.0f) * inverseTransform;
            if (PointInRect(static_cast<int>(rw::math::fpu::Round(srcPos.GetX().GetFloat())),
                            static_cast<int>(rw::math::fpu::Round(srcPos.GetY().GetFloat())), srcMapRect))
            {
                SampleTextureReal32(pixelMoverFromBase, &sampledColor, inLock, srcWidth, srcHeight, srcPos.GetX().GetFloat(),
                                    srcPos.GetY().GetFloat(), static_cast<signed char>(mSource.GetDepth()), mSampleMode);
                MultARGB(&finalSrcColor, &sampledColor, &mShadeColor);
                gCopyPixelFunctions[mBlendMode](destPixel, &finalSrcColor);
            }
            ++destPixel;
        }

        destRow += outLock.pitch;
    }

    mSource.Unlock(inLock);
    dest.Unlock(outLock);
    return 0;
}

/**
  \brief Gets the filter's About.
  \return  gMapRectangleAbout.
*/
// 0x8344EF10
const IFilterAbout &MapRectangle::About() const


























{
    return gMapRectangleAbout;
}

/**
  \brief Sets the source image (shared, not owned).
  \return  0.
*/
// 0x83464838
int MapRectangle::SetSourceImage(const Image &source)



{
    mSource = source;
    return 0;
}

/**
  \brief Sets the source rectangle by its edges.
  \return  0.
*/
// 0x8344EF20
int MapRectangle::SetSourceRectCoords(int left, int top, int right, int bottom)






{
    mLeft = left;
    mTop = top;
    mRight = right;
    mBottom = bottom;
    return 0;
}

/**
  \brief Sets the transform from source to destination positions.
  \return  0.
*/
// 0x8344EF40
int MapRectangle::SetTransform(const rw::math::vpu::Matrix33 &transform)



{
    mTransform = transform;
    return 0;
}

/**
  \brief Sets the color the sampled source colors are multiplied by.
  \return  0.
*/
// 0x83464880
int MapRectangle::SetShadeColor(const ArgbTemplate<unsigned char,unsigned int,255> &shadeColor)



{
    mShadeColor = shadeColor;
    return 0;
}

/**
  \brief Sets how the sampled pixels are written.
  \return  0.
*/
// 0x8344EF70
int MapRectangle::SetBlendMode(const MapRectangle::BlendMode &blendMode)



{
    mBlendMode = blendMode;
    return 0;
}

/**
  \brief Sets how the source is sampled.
  \return  0.
*/
// 0x8344EF88
int MapRectangle::SetSampleMode(const MapRectangle::SampleMode &sampleMode)



{
    mSampleMode = sampleMode;
    return 0;
}

/// Gets the source image.
// 0x8344EFA0
const Image &MapRectangle::GetSourceImage() const





{
    return mSource;
}

/// Gets the source rectangle's edges.
// 0x8344EFA8
void MapRectangle::GetSourceRectCoords(int &left, int &top, int &right, int &bottom) const








{
    left = mLeft;
    top = mTop;
    right = mRight;
    bottom = mBottom;
}

/// Gets the transform.
// 0x8344EFD0
const rw::math::vpu::Matrix33 &MapRectangle::GetTransform() const








{
    return mTransform;
}

/// Gets the shade color.
// 0x834648A0
ArgbTemplate<unsigned char,unsigned int,255> MapRectangle::GetShadeColor() const





{
    return mShadeColor;
}

/// Gets the blend mode.
// 0x8344EFD8
MapRectangle::BlendMode MapRectangle::GetBlendMode() const





{
    return mBlendMode;
}

/// Gets the sample mode.
// 0x8344EFE0
MapRectangle::SampleMode MapRectangle::GetSampleMode() const





{
    return mSampleMode;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
