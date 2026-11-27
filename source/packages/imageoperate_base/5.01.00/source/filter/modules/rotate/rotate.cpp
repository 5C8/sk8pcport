// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Rotate, the image filter that rotates an image into a new image that holds all of it, and its About.

#include <math.h>
#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/texelblock_inl.h"
#include "rw/graphics/imageoperate/rotate.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/fpu/vector4.h"
#include "rw/math/fpu/vector4_operation.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/matrix33_operation_platform_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "source/private_vectorutil.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Reads the 8 bit texel at an integer position, or the background colour outside the image.
*/
// 0x83481F28: SampleTextureInt32Four8bitUInt<rw::math::fpu::Vector4Template<unsigned char> >
template <typename T>
static void SampleTextureInt32Four8bitUInt(T *outColor, const ArgbTemplate<unsigned char,unsigned int,255> &backgroundColor,
                                           TexelBlock::RandomIterator &srcIt, int width, int height, int x, int y)

{
    if ((x < 0) || (y < 0) || (x >= width) || (y >= height))
    {
        // In the order of the texel's bytes: alpha, red, green, blue.
        *outColor = T(backgroundColor.GetA(), backgroundColor.GetR(), backgroundColor.GetG(), backgroundColor.GetB());
    }
    else
    {
        *outColor = *static_cast<T *>(srcIt.GetPixel(x, y));
    }
}



















/**
  \brief Reads the float texel at an integer position, or the background colour (red, green, blue,
         alpha from 0 to 1) outside the image.
*/
// 0x834820F8: SampleTextureInt32Four32bitFloat<rw::math::vpu::Vector4>
template <typename T>
static void SampleTextureInt32Four32bitFloat(T *outColor, const ArgbTemplate<unsigned char,unsigned int,255> &backgroundColor,
                                             TexelBlock::RandomIterator &srcIt, int width, int height, int x, int y)
{
    T color;

    if ((x < 0) || (y < 0) || (x >= width) || (y >= height))
    {
        // Red, green, blue and alpha from 0 to 1.
        color = T(backgroundColor.GetR() * (1.0f / 255.0f), backgroundColor.GetG() * (1.0f / 255.0f),
                  backgroundColor.GetB() * (1.0f / 255.0f), backgroundColor.GetA() * (1.0f / 255.0f));
    }
    else
    {
        color = *static_cast<T *>(srcIt.GetPixel(x, y));
    }

    *outColor = color;
}











/**
  \brief Writes the 8 bit texel of the source at a float position to the destination iterator's
         texel: the nearest texel (SAMPLEMODE_POINT) or the bilinear mix of the four around it
         (SAMPLEMODE_BILINEAR; texels outside the image are the background colour).
  \param dstIt            The destination texel.
  \param backgroundColor  The colour outside the source.
  \param srcIt            The source.
  \param width            The source's width.
  \param height           The source's height.
  \param sampleX          The position's x, in source texels.
  \param sampleY          The position's y, in source texels.
  \param sampleMode       How to sample.
*/
// 0x83488E60
static void SampleTextureReal32Four8bitUInt(TexelBlock::Iterator<rw::math::fpu::Vector4Template<unsigned char>,TexelBlock::IteratorBase> &dstIt,
                                            const ArgbTemplate<unsigned char,unsigned int,255> &backgroundColor,
                                            TexelBlock::RandomIterator &srcIt, int width, int height, float sampleX,
                                            float sampleY, const Rotate::SampleMode &sampleMode)
{
    typedef rw::math::fpu::Vector4Template<unsigned char> Texel;
    typedef rw::math::fpu::Vector4Template<float> FloatTexel;

    switch (sampleMode)
    {
    case Rotate::SAMPLEMODE_POINT:
        SampleTextureInt32Four8bitUInt(&*dstIt, backgroundColor, srcIt, width, height,
                                       static_cast<int>(rw::math::fpu::Round(sampleX)),
                                       static_cast<int>(rw::math::fpu::Round(sampleY)));
        break;

    case Rotate::SAMPLEMODE_BILINEAR:
        {
            Texel c11;
            Texel c01;
            Texel c10;
            Texel c00;

            // The four texels around the position: columns x0 and x1, rows y0 and y1.
            const float x0 = rw::math::fpu::Floor(sampleX);
            const float y0 = rw::math::fpu::Floor(sampleY);
            const float x1 = rw::math::fpu::Ceil(sampleX);
            const float y1 = rw::math::fpu::Ceil(sampleY);
            const float fracX = sampleX - x0;
            const float fracY = sampleY - y0;

            const float w11 = fracY * fracX;
            const float w01 = (1.0f - fracX) * fracY;
            const float w00 = (1.0f - fracY) * (1.0f - fracX);
            const float w10 = (1.0f - fracY) * fracX;

            SampleTextureInt32Four8bitUInt(&c00, backgroundColor, srcIt, width, height, static_cast<int>(x0),
                                           static_cast<int>(y0));
            SampleTextureInt32Four8bitUInt(&c10, backgroundColor, srcIt, width, height, static_cast<int>(x1),
                                           static_cast<int>(y0));
            SampleTextureInt32Four8bitUInt(&c01, backgroundColor, srcIt, width, height, static_cast<int>(x0),
                                           static_cast<int>(y1));
            SampleTextureInt32Four8bitUInt(&c11, backgroundColor, srcIt, width, height, static_cast<int>(x1),
                                           static_cast<int>(y1));

            const FloatTexel color = w00 * c00 + w10 * c10 + w01 * c01 + w11 * c11;
            *dstIt = Texel(static_cast<unsigned char>(rw::math::fpu::Clamp(color.x, 0.0f, 255.0f)),
                            static_cast<unsigned char>(rw::math::fpu::Clamp(color.y, 0.0f, 255.0f)),
                            static_cast<unsigned char>(rw::math::fpu::Clamp(color.z, 0.0f, 255.0f)),
                            static_cast<unsigned char>(rw::math::fpu::Clamp(color.w, 0.0f, 255.0f)));
        }
        break;

    default:
























        rwASSERTM(0, ("Unknown sample mode specified: %d.", sampleMode));
        break;
    }
}






/**
  \brief Writes the float texel of the source at a float position to the destination iterator's
         texel, as SampleTextureReal32Four8bitUInt; the bilinear mix is clamped to 0..255 like
         the 8 bit one.
*/
// 0x83489370
static void SampleTextureReal32Four32bitFloat(TexelBlock::Iterator<rw::math::vpu::Vector4,TexelBlock::IteratorBase> &dstIt,
                                              const ArgbTemplate<unsigned char,unsigned int,255> &backgroundColor,
                                              TexelBlock::RandomIterator &srcIt, int width, int height, float sampleX,
                                              float sampleY, const Rotate::SampleMode &sampleMode)
{
    switch (sampleMode)
    {
    case Rotate::SAMPLEMODE_POINT:
        SampleTextureInt32Four32bitFloat(&*dstIt, backgroundColor, srcIt, width, height,
                                         static_cast<int>(rw::math::fpu::Round(sampleX)),
                                         static_cast<int>(rw::math::fpu::Round(sampleY)));
        break;

    case Rotate::SAMPLEMODE_BILINEAR:
        {
            rw::math::vpu::Vector4 c11;
            rw::math::vpu::Vector4 c01;
            rw::math::vpu::Vector4 c10;
            rw::math::vpu::Vector4 c00;

            // The four texels around the position: columns x0 and x1, rows y0 and y1.
            const float x0 = rw::math::fpu::Floor(sampleX);
            const float y0 = rw::math::fpu::Floor(sampleY);
            const float x1 = rw::math::fpu::Ceil(sampleX);
            const float y1 = rw::math::fpu::Ceil(sampleY);
            const float fracX = sampleX - x0;
            const float fracY = sampleY - y0;

            SampleTextureInt32Four32bitFloat(&c00, backgroundColor, srcIt, width, height, static_cast<int>(x0),
                                             static_cast<int>(y0));
            SampleTextureInt32Four32bitFloat(&c10, backgroundColor, srcIt, width, height, static_cast<int>(x1),
                                             static_cast<int>(y0));
            SampleTextureInt32Four32bitFloat(&c01, backgroundColor, srcIt, width, height, static_cast<int>(x0),
                                             static_cast<int>(y1));
            SampleTextureInt32Four32bitFloat(&c11, backgroundColor, srcIt, width, height, static_cast<int>(x1),
                                             static_cast<int>(y1));

            const float w11 = fracY * fracX;
            const float w10 = (1.0f - fracY) * fracX;
            const float w00 = (1.0f - fracY) * (1.0f - fracX);
            const float w01 = (1.0f - fracX) * fracY;

            const rw::math::vpu::Vector4 interpolatedValue = c00 * w00 + c10 * w10 + c01 * w01 + c11 * w11;

            // Clamped to 0..255 as the 8 bit texels are, though float channels run from 0 to 1.
            *dstIt = rw::math::vpu::Vector4(rw::math::fpu::Clamp(interpolatedValue.mV.x, 0.0f, 255.0f),
                                             rw::math::fpu::Clamp(interpolatedValue.mV.y, 0.0f, 255.0f),
                                             rw::math::fpu::Clamp(interpolatedValue.mV.z, 0.0f, 255.0f),
                                             rw::math::fpu::Clamp(interpolatedValue.mV.w, 0.0f, 255.0f));
        }
        break;

    default:

























        rwASSERTM(0, ("Unknown sample mode specified: %d.", sampleMode));
        break;
    }
}






/**
  \brief The bounding box of four transformed corners in x and y.
  \param transformedCorner  The four corners.
*/
// 0x834781A8
static void CalculateBoundingBox(const rw::math::vpu::Vector3 *transformedCorner, float &minX, float &minY, float &maxX,
                                 float &maxY)
{
    minX = transformedCorner[0].GetX().GetFloat();
    minX = rw::math::fpu::Min(minX, transformedCorner[1].GetX().GetFloat());
    minX = rw::math::fpu::Min(minX, transformedCorner[2].GetX().GetFloat());
    minX = rw::math::fpu::Min(minX, transformedCorner[3].GetX().GetFloat());

    maxX = transformedCorner[0].GetX().GetFloat();
    maxX = rw::math::fpu::Max(maxX, transformedCorner[1].GetX().GetFloat());
    maxX = rw::math::fpu::Max(maxX, transformedCorner[2].GetX().GetFloat());
    maxX = rw::math::fpu::Max(maxX, transformedCorner[3].GetX().GetFloat());

    minY = transformedCorner[0].GetY().GetFloat();
    minY = rw::math::fpu::Min(minY, transformedCorner[1].GetY().GetFloat());
    minY = rw::math::fpu::Min(minY, transformedCorner[2].GetY().GetFloat());
    minY = rw::math::fpu::Min(minY, transformedCorner[3].GetY().GetFloat());

    maxY = transformedCorner[0].GetY().GetFloat();
    maxY = rw::math::fpu::Max(maxY, transformedCorner[1].GetY().GetFloat());
    maxY = rw::math::fpu::Max(maxY, transformedCorner[2].GetY().GetFloat());
    maxY = rw::math::fpu::Max(maxY, transformedCorner[3].GetY().GetFloat());
}






















namespace {

/// The formats Rotate supports (RotateAbout::IsSupported, GetImageType).
const int NUMROTATESUPPORTEDFORMATS = 3;
static const Image::Format ROTATESUPPORTEDFORMATS[NUMROTATESUPPORTEDFORMATS] = {
    Image::FORMAT_A8R8G8B8, Image::FORMAT_A32B32G32R32F, Image::FORMAT_A32R32G32B32F};

/// The About of the Rotate filter (gRotateAbout): an official runtime filter that writes to an
/// output image (no memory pool), for A8R8G8B8, A32B32G32R32F and A32R32G32B32F.
class RotateAbout : public IFilterAbout
{
public:
    // 0x83465908
    virtual bool RequiresMemoryPool() const
    {
        return false;
    }

    // 0x83465910
    virtual bool RequiresOutputImage() const
    {
        return true;
    }

    // 0x83465918
    virtual IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    // 0x83465920
    virtual bool IsSupported(const Image::Format &type) const
    {
        for (int i = 0; i < NUMROTATESUPPORTEDFORMATS; ++i)
        {
            if (ROTATESUPPORTEDFORMATS[i] == type)
            {
                return true;
            }
        }
        return false;
    }

    // 0x83465960
    virtual int GetNumImageTypes() const
    {
        return NUMROTATESUPPORTEDFORMATS;
    }

    // 0x83465968
    virtual Image::Format GetImageType(int index) const
    {

        rwASSERT((index >= 0) && (index < NUMROTATESUPPORTEDFORMATS));
        return ROTATESUPPORTEDFORMATS[index];
    }

    // 0x834658E8
    virtual ~RotateAbout()
    {
    }
};

/// The About that every Rotate returns (0x841FBE98: its dynamic initializer).
RotateAbout gRotateAbout;

} // namespace

/// The traversal of Apply's output: every texel of every row and cube face.
enum
{
    kRotateTraverseTexels = TexelBlock::TRAVERSE_TEXEL | TexelBlock::TRAVERSE_ROW | TexelBlock::TRAVERSE_CUBEFACE
};









/**
  \brief Constructs the filter: no rotation, bilinear sampling, transparent black background.
*/
// 0x83465A38
Rotate::Rotate()
: mSampleMode(SAMPLEMODE_BILINEAR),
  mColor(0, 0, 0, 0)
{
    mTransform.SetIdentity();
}




/**
  \brief Copy constructor.
  \param other  The filter to copy.
*/
// 0x83465A90
Rotate::Rotate(const Rotate &other)
: mTransform(other.mTransform),
  mSampleMode(other.mSampleMode),
  mColor(other.mColor)
{
}




/**
  \brief Destructor (nothing to release).
*/
// 0x83465AC8
Rotate::~Rotate()
{
}





/**
  \brief Copies the settings of another filter.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x83465AD0
Rotate &Rotate::operator=(const Rotate &other)
{
    if (this != &other)
    {
        mTransform = other.mTransform;
        mSampleMode = other.mSampleMode;
        mColor = other.mColor;
    }
    return *this;
}












/**
  \brief Gets the descriptor of the output image of rotating an image: the image's descriptor,
         sized to the bounding box of the rotated image, with one mipmap level and the default
         pitch.
  \param desc   Receives the descriptor.
  \param image  The image to rotate.
  \return       0; -1 for no desc.
*/
// 0x83478368
int Rotate::GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image)
{
    if (desc == NULL)
    {
        return -1;
    }

    // The centres of the image's corner texels, as homogeneous 2D points.
    const float lastX = static_cast<float>(image.GetWidth() - 1);
    const float lastY = static_cast<float>(image.GetHeight() - 1);
    const rw::math::vpu::Vector3 corner[4] = {
        rw::math::vpu::Vector3(0.0f, 0.0f, 1.0f), rw::math::vpu::Vector3(lastX, 0.0f, 1.0f),
        rw::math::vpu::Vector3(0.0f, lastY, 1.0f), rw::math::vpu::Vector3(lastX, lastY, 1.0f)};

    // mTransform maps output positions to source ones: its inverse rotates the corners.
    rw::math::vpu::Vector3 transformedCorner[4];
    rw::math::vpu::Transform(corner, 4, rw::math::vpu::InverseOrthonormal(mTransform), transformedCorner);

    float minX;
    float minY;
    float maxX;
    float maxY;
    CalculateBoundingBox(transformedCorner, minX, minY, maxX, maxY);

    // The box spans (max - min) + 1 texels; the format is kept.
    const float width = rw::math::fpu::Round(maxX - minX);
    const float height = rw::math::fpu::Round(maxY - minY);
    const Image::Format format = image.GetFormat();
    *desc = image.GetImageDescriptor();
    desc->SetWidth(static_cast<unsigned int>(width + 1.0f));
    desc->SetHeight(static_cast<unsigned int>(height + 1.0f));
    desc->SetFormat(format);
    desc->SetPitch(0);
    desc->SetNumMipmapLevels(1);
    return 0;
}




















/**
  \brief Gets the description of the filter.
  \return  gRotateAbout.
*/
// 0x83450630
const IFilterAbout &Rotate::About() const
{
    return gRotateAbout;
}







/**
  \brief Rotates in into out (see GetOutputImageDescriptor): every output texel samples the source
         at its position mapped by mTransform, moved so that the rotated bounding box starts at
         the output's origin.
  \param out  The output image (32 or 128 bits per texel; other depths are left as they are).
  \param in   The input image.
  \return     0; -3000 when the input has no pixels, -3010 when the output has none, -3020 for an
              unsupported input format, -3030 for an unsupported output format or an output that
              is a cube map or volume.
*/
// 0x834A0220
int Rotate::Apply(Image &out, const Image &in)
{
    // The output to source transform; its third row becomes the translation below.
    rw::math::vpu::Matrix33 transform(mTransform);

    if (!in.IsValid())
    {


















        rwMESSAGE(("Attempt to rotate from a non existent image"));
        return -3000;
    }
    if (!out.IsValid())
    {
        rwMESSAGE(("Attempt to rotate into a non existent image"));
        return -3010;
    }
    if (!About().IsSupported(in.GetFormat()))
    {
        rwMESSAGE(("Attempt to rotate from an unsupported image format"));
        return -3020;
    }
    if (!About().IsSupported(out.GetFormat()))
    {
        rwMESSAGE(("Attempt to rotate into an unsupported image format"));
        return -3030;
    }
    if (out.GetType() != Image::NORMAL)
    {
        rwMESSAGE(("Only normal textures can be rotated, not cube or volume"));
        return -3030;
    }

    TexelBlock::RandomIterator srcIt(const_cast<Image *>(&in), Image::LOCK_READ);

    // At least 1 (GetWidth and GetHeight already are; the binary tests again).
    const unsigned int destWidth = rw::math::fpu::Max(out.GetWidth(), 1u);
    const unsigned int destHeight = rw::math::fpu::Max(out.GetHeight(), 1u);
    const int srcWidth = rw::math::fpu::Max(in.GetWidth(), 1u);
    const int srcHeight = rw::math::fpu::Max(in.GetHeight(), 1u);

    // The source's corner texel centres, as homogeneous 2D points, rotated into the output.
    const rw::math::vpu::Vector3 corner[4] = {
        rw::math::vpu::Vector3(0.0f, 0.0f, 1.0f),
        rw::math::vpu::Vector3(static_cast<float>(srcWidth - 1), 0.0f, 1.0f),
        rw::math::vpu::Vector3(0.0f, static_cast<float>(srcHeight - 1), 1.0f),
        rw::math::vpu::Vector3(static_cast<float>(srcWidth - 1), static_cast<float>(srcHeight - 1), 1.0f)};
    rw::math::vpu::Vector3 transformedCorner[4];
    rw::math::vpu::Transform(corner, 4, rw::math::vpu::InverseOrthonormal(transform), transformedCorner);

    float minX;
    float minY;
    float maxX;
    float maxY;
    CalculateBoundingBox(transformedCorner, minX, minY, maxX, maxY);

    // The output's origin is the bounding box's corner: its source position is the translation.
    transform.zAxis = rw::math::vpu::Vector3(minX, minY, 1.0f) * transform;

    switch (out.GetDepth())
    {
    case 32:
        {
            TexelBlock::Iterator<rw::math::fpu::Vector4Template<unsigned char>,TexelBlock::IteratorBase> destIt(
                &out, Image::LOCK_WRITE, kRotateTraverseTexels);

            float destY = 0.0f;
            for (unsigned int y = 0; y < destHeight; ++y)
            {
                float destX = 0.0f;
                for (unsigned int x = 0; x < destWidth; ++x)
                {
                    const rw::math::vpu::Vector3 srcPos = rw::math::vpu::Vector3(destX, destY, 1.0f) * transform;
                    SampleTextureReal32Four8bitUInt(destIt, mColor, srcIt, srcWidth, srcHeight, srcPos.GetX().GetFloat(),
                                                    srcPos.GetY().GetFloat(), mSampleMode);
                    ++destIt;
                    destX += 1.0f;
                }
                destY += 1.0f;
            }
        }
        break;

    case 128:
        {
            TexelBlock::Iterator<rw::math::vpu::Vector4,TexelBlock::IteratorBase> destIt(&out, Image::LOCK_WRITE,
                                                                                       kRotateTraverseTexels);

            float destY = 0.0f;
            for (unsigned int y = 0; y < destHeight; ++y)
            {
                float destX = 0.0f;
                for (unsigned int x = 0; x < destWidth; ++x)
                {
                    const rw::math::vpu::Vector3 srcPos = rw::math::vpu::Vector3(destX, destY, 1.0f) * transform;
                    SampleTextureReal32Four32bitFloat(destIt, mColor, srcIt, srcWidth, srcHeight,
                                                      srcPos.GetX().GetFloat(), srcPos.GetY().GetFloat(), mSampleMode);
                    ++destIt;
                    destX += 1.0f;
                }
                destY += 1.0f;
            }
        }
        break;
    }

    return 0;
}

























































/**
  \brief Gets the rotation angle: the angle between the x axis and the x axis transformed by
         mTransform (0 to pi, so the sign of the angle is lost).
  \return  The angle in radians.
*/
// 0x83450640
float Rotate::GetAngleRad() const
{
    const rw::math::vpu::Vector3 xAxis(1.0f, 0.0f, 0.0f);

    return rw::math::vpu::AngleBetweenVectors(xAxis, xAxis * mTransform).GetFloat();
}


























/**
  \brief Gets the sampling mode.
  \return  The mode.
*/
// 0x83450728
Rotate::SampleMode Rotate::GetSampleMode() const
{
    return mSampleMode;
}




/**
  \brief Gets the background colour.
  \return  The colour of the output texels the source does not cover.
*/
// 0x83450730
const ArgbTemplate<unsigned char,unsigned int,255> &Rotate::GetColor() const
{
    return mColor;
}




/**
  \brief Sets the rotation angle: mTransform becomes the rotation about z by minus the angle.
  \param radians  The angle in radians.
  \return         0.
*/
// 0x83465B20
int Rotate::SetAngleRad(float radians)
{
    mTransform = rw::math::vpu::Matrix33FromZRotationAngle(-radians);
    return 0;
}































/**
  \brief Sets the sampling mode.
  \param sampleMode  The mode.
  \return            0.
*/
// 0x83450738
int Rotate::SetSampleMode(Rotate::SampleMode sampleMode)
{
    mSampleMode = sampleMode;
    return 0;
}




/**
  \brief Sets the background colour.
  \param color  The colour of the output texels the source does not cover.
  \return       0.
*/
// 0x83465B98
int Rotate::SetColor(const ArgbTemplate<unsigned char,unsigned int,255> &color)
{
    mColor = color;
    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
