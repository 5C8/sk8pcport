// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Resize, the image filter that resamples an image to a new size (point sampling, bilinear filtering
/// or a convolution with one of eight filter kernels), and its About (ResizeAbout). The convolution
/// follows Dale Schumacher's "General Filtered Image Rescaling" (Graphics Gems III).
///
/// The asserts and messages pass __LINE__: the functions that have them sit on their lines of the
/// original source (the PDB's), so the line numbers are the ones the game passes.

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/texelblock_inl.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/resize.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/fpu/vector4.h"
#include "rw/math/fpu/vector4_operation.h"
#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "source/private_vectorutil.h"
#include <math.h>
#include <string.h>

/// The formats Resize can resample (ResizeAbout::IsSupported, GetImageType).
static const rw::graphics::imageoperate::Image::Format ResizeSupportedFormats[12] = {
    rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F,
    rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F,
    rw::graphics::imageoperate::Image::FORMAT_A8,
    rw::graphics::imageoperate::Image::FORMAT_A8B8G8R8,
    rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8,
    rw::graphics::imageoperate::Image::FORMAT_B8G8R8A8,
    rw::graphics::imageoperate::Image::FORMAT_INDEX32,
    rw::graphics::imageoperate::Image::FORMAT_L8,
    rw::graphics::imageoperate::Image::FORMAT_P8,
    rw::graphics::imageoperate::Image::FORMAT_R8G8B8A8,
    rw::graphics::imageoperate::Image::FORMAT_X8B8G8R8,
    rw::graphics::imageoperate::Image::FORMAT_X8R8G8B8
};

namespace rw {
namespace graphics {
namespace imageoperate {




/**
  \brief Rounds a filtered channel value to the nearest integer (halves up) and clamps it to 0..255.
  \param value  The filtered value.
  \return       The channel value.
*/
// 0x83477460
static unsigned char fsize_clamp(float value)
{
    int rounded = (int)(value + 0.5f);

    if (rounded < 0)
    {
        rounded = 0;
    }
    else if (rounded > 255)
    {
        rounded = 255;
    }

    return (unsigned char)rounded;
}

/**
  \brief Copies column x of one volume slice and cube face of a locked image into a buffer, top to
         bottom. Nothing is copied when x is right of the image.
  \param column     The buffer: room for as many texels as the image is high.
  \param imageLock  The lock of the image; its pitch steps from one row to the next.
  \param x          The column.
  \param vs         The volume slice.
  \param cf         The cube face.
*/
// 0x83486588: get_column<unsigned char>
// 0x83486670: get_column<TexelBlock::A8R8G8B8>
// 0x83486778: get_column<TexelBlock::A32R32G32B32F>
template <typename T>
static void get_column(T *column, Image::Locked imageLock, int x, int vs, int cf)
{
    if (x < (int)imageLock.image->GetWidth())
    {
        TexelBlock::RandomIterator it(imageLock.image, Image::LOCK_READ);
        int height = (int)imageLock.image->GetHeight();
        const unsigned char *pixel = static_cast<const unsigned char *>(it.GetPixel(x, 0, vs, cf));

        while (height-- > 0)
        {
            *column++ = *reinterpret_cast<const T *>(pixel);
            pixel += imageLock.pitch;
        }
    }
}

/**
  \brief Gets the support of the filter kernel of a convolution sample mode: the distance from the
         centre beyond which its weights are 0.
  \param mode  The sample mode (a convolution mode; point and bilinear sampling assert).
  \return      The support, in pixels.
*/
// 0x8344F4F0
float GetFilterSupport(Resize::SampleMode mode)
{
    float support;
    switch (mode)
    {
    case Resize::SAMPLEMODE_BOX:
        support = 0.5f;
        break;

    case Resize::SAMPLEMODE_TRIANGLE:
    case Resize::SAMPLEMODE_CUBIC:
        support = 1.0f;
        break;

    case Resize::SAMPLEMODE_QUADRATIC:
    case Resize::SAMPLEMODE_BELL:
        support = 1.5f;
        break;

    case Resize::SAMPLEMODE_BSPLINE:
    case Resize::SAMPLEMODE_MITCHELL:
        support = 2.0f;
        break;

    case Resize::SAMPLEMODE_LANCZOS3:
        support = 3.0f;
        break;

    default:
        rwASSERTM(0, ("Unknown sampling mode; No filter support."));
        support = 0.0f;
        break;
    }

    return support;
}

/**
  \brief Maps the index of a source pixel outside the image back into it.
  \param in       The index (negative left of or above the image, wrapLen or more past it).
  \param wrapLen  The number of pixels on the axis.
  \param mode     SAMPLEWRAPMODE_CLAMP clamps to the first or last pixel. Before the start,
                  SAMPLEWRAPMODE_WRAP counts back from the end (wrapLen - 1 - |in|, 2 * wrapLen - 1 - |in|
                  more than wrapLen away) and SAMPLEWRAPMODE_MIRROR leaves an index within wrapLen of the
                  start unchanged (still negative), clamping only further ones to the last pixel; past the
                  end both reflect the index about the last pixel (WRAP falls through to MIRROR). These are
                  the binary's results, not a true wrap and mirror.
  \return         The index to sample.
*/
// 0x8344F628
static int SampleWrapModeApply(int in, int wrapLen, Resize::SampleWrapMode mode)
{
    switch (mode)
    {
    case Resize::SAMPLEWRAPMODE_CLAMP:
        if (in < 0)
        {
            return 0;
        }
        if (in >= wrapLen)
        {
            return wrapLen - 1;
        }
        return in;

    case Resize::SAMPLEWRAPMODE_MIRROR:
        if (in < 0)
        {
            if (-in >= wrapLen)
            {
                return wrapLen - 1;
            }
            return in;
        }
        if (in >= wrapLen)
        {
            in = 2 * wrapLen - in - 1;
            if (in < 0)
            {
                return 0;
            }
        }
        return in;

    case Resize::SAMPLEWRAPMODE_WRAP:
        if (in < 0)
        {
            const int distance = -in;

            if (distance <= wrapLen)
            {
                return wrapLen - distance - 1;
            }
            return 2 * wrapLen - distance - 1;
        }
        if (in >= wrapLen)
        {
            in = 2 * wrapLen - in - 1;
            if (in < 0)
            {
                return 0;
            }
        }
        return in;
    }

    return in;
}

/**
  \brief Precomputes the horizontal filter: output column i is the sum over k < contrib[i].n of
         contrib[i].p[k].weight times source column contrib[i].p[k].pixel. The weights of each column
         are normalized to add up to 1.
  \param srcWidth    The width of the source image.
  \param dstWidth    The width of the output image.
  \param mode        The sample mode (gives the filter support).
  \param wrapMode    How source columns outside the image are mapped back into it.
  \param filterfunc  The filter kernel.
  \return            dstWidth lists, allocated from the manager's allocator (the caller frees each list's
                     pixels and then the lists).
*/
// 0x834774A8
static ContribStructList *PreComputeContribX(int srcWidth, int dstWidth, Resize::SampleMode mode,
                                             Resize::SampleWrapMode wrapMode,
                                             rw::math::vpu::VecFloat (*filterfunc)(const rw::math::vpu::VecFloat &))
{
    const float scale = (float)srcWidth / (float)dstWidth;
    const float support = GetFilterSupport(mode);

    Resource contribListResource = Manager::GetAllocator()->Allocate(
        ResourceDescriptor(dstWidth * sizeof(ContribStructList), 4), RW_DEFAULT_NAMESTR);
    ContribStructList *contrib = static_cast<ContribStructList *>(contribListResource.GetMemoryResource());

    if (scale > 1.0f)
    {
        // Minifying: the kernel is stretched over scale source pixels (but no wider than the image)
        // and its weights scaled down to match.
        const float width = rw::math::fpu::Min(support * scale, (float)srcWidth - 1.0f);
        const float fscale = support / width;

        for (int i = 0; i < dstWidth; ++i)
        {
            float total = 0.0f;
            int n = 0;

            Resource contribPointerResource = Manager::GetAllocator()->Allocate(
                ResourceDescriptor((int)(width * 2.0f + 1.0f) * sizeof(ContribStruct), 4), RW_DEFAULT_NAMESTR);
            contrib[i].p = static_cast<ContribStruct *>(contribPointerResource.GetMemoryResource());

            const float center = ((float)i + 0.5f) * scale;
            const float left = rw::math::fpu::Ceil(center - width);
            const float right = rw::math::fpu::Floor(center + width);

            for (int j = (int)left; (float)j <= right; ++j)
            {
                contrib[i].p[n].pixel = SampleWrapModeApply(j, srcWidth, wrapMode);

                const float weight = filterfunc(rw::math::vpu::VecFloat((center - (float)j) * fscale)) * fscale;

                contrib[i].p[n].weight = weight;
                total += weight;
                ++n;
            }
            contrib[i].n = n;

            for (int j = (int)left, k = 0; (float)j <= right; ++j, ++k)
            {
                contrib[i].p[k].weight *= 1.0f / total;
            }
        }
    }
    else
    {
        // Magnifying (or the same size): the kernel at its own size.
        for (int i = 0; i < dstWidth; ++i)
        {
            float total = 0.0f;
            int n = 0;

            Resource contribPointerResource = Manager::GetAllocator()->Allocate(
                ResourceDescriptor((int)(support * 2.0f + 1.0f) * sizeof(ContribStruct), 4), RW_DEFAULT_NAMESTR);
            contrib[i].p = static_cast<ContribStruct *>(contribPointerResource.GetMemoryResource());

            // Same size: the output pixels sit on the source pixels.
            float center;
            if (scale == 1.0f)
            {
                center = (float)i * scale;
            }
            else
            {
                center = (float)i * scale - 0.5f;
            }

            const float left = rw::math::fpu::Ceil(center - support);
            const float right = rw::math::fpu::Floor(center + support);

            for (int j = (int)left; (float)j <= right; ++j)
            {
                contrib[i].p[n].pixel = SampleWrapModeApply(j, srcWidth, wrapMode);

                const float weight = filterfunc(rw::math::vpu::VecFloat(center - (float)j));

                contrib[i].p[n].weight = weight;
                total += weight;
                ++n;
            }
            contrib[i].n = n;

            for (int j = (int)left, k = 0; (float)j <= right; ++j, ++k)
            {
                contrib[i].p[k].weight *= 1.0f / total;
            }
        }
    }

    return contrib;
}




/**
  \brief Precomputes the vertical filter, as PreComputeContribX does the horizontal one: output row i
         is the sum over k < contrib[i].n of contrib[i].p[k].weight times source row
         contrib[i].p[k].pixel.
  \param srcHeight   The height of the source image.
  \param dstHeight   The height of the output image.
  \param mode        The sample mode (gives the filter support).
  \param wrapMode    How source rows outside the image are mapped back into it.
  \param filterfunc  The filter kernel.
  \return            dstHeight lists, allocated from the manager's allocator (the caller frees each list's
                     pixels and then the lists).
*/
// 0x83477B40
static ContribStructList *PreComputeContribY(int srcHeight, int dstHeight, Resize::SampleMode mode,
                                             Resize::SampleWrapMode wrapMode,
                                             rw::math::vpu::VecFloat (*filterfunc)(const rw::math::vpu::VecFloat &))
{
    const float scale = (float)srcHeight / (float)dstHeight;
    const float support = GetFilterSupport(mode);

    Resource contribListResourceColumn = Manager::GetAllocator()->Allocate(
        ResourceDescriptor(dstHeight * sizeof(ContribStructList), 4), RW_DEFAULT_NAMESTR);
    ContribStructList *contrib = static_cast<ContribStructList *>(contribListResourceColumn.GetMemoryResource());

    if (scale > 1.0f)
    {
        // Minifying: the kernel is stretched over scale source pixels (but no taller than the image)
        // and its weights scaled down to match.
        const float width = rw::math::fpu::Min(support * scale, (float)srcHeight - 1.0f);
        const float fscale = support / width;

        for (int i = 0; i < dstHeight; ++i)
        {
            float total = 0.0f;
            int n = 0;

            Resource contribPointerResource = Manager::GetAllocator()->Allocate(
                ResourceDescriptor((int)(width * 2.0f + 1.0f) * sizeof(ContribStruct), 4), RW_DEFAULT_NAMESTR);
            contrib[i].p = static_cast<ContribStruct *>(contribPointerResource.GetMemoryResource());

            const float center = ((float)i + 0.5f) * scale;
            const float left = rw::math::fpu::Ceil(center - width);
            const float right = rw::math::fpu::Floor(center + width);

            for (int j = (int)left; (float)j <= right; ++j)
            {
                contrib[i].p[n].pixel = SampleWrapModeApply(j, srcHeight, wrapMode);

                const float weight = filterfunc(rw::math::vpu::VecFloat((center - (float)j) * fscale)) * fscale;

                contrib[i].p[n].weight = weight;
                total += weight;
                ++n;
            }
            contrib[i].n = n;

            for (int j = (int)left, k = 0; (float)j <= right; ++j, ++k)
            {
                contrib[i].p[k].weight *= 1.0f / total;
            }
        }
    }
    else
    {
        // Magnifying (or the same size): the kernel at its own size.
        for (int i = 0; i < dstHeight; ++i)
        {
            float total = 0.0f;
            int n = 0;

            Resource contribPointerResource = Manager::GetAllocator()->Allocate(
                ResourceDescriptor((int)(support * 2.0f + 1.0f) * sizeof(ContribStruct), 4), RW_DEFAULT_NAMESTR);
            contrib[i].p = static_cast<ContribStruct *>(contribPointerResource.GetMemoryResource());

            // Same size: the output pixels sit on the source pixels.
            float center;
            if (scale == 1.0f)
            {
                center = (float)i * scale;
            }
            else
            {
                center = (float)i * scale - 0.5f;
            }

            // Unlike PreComputeContribX, the C library floor.
            const float left = rw::math::fpu::Ceil(center - support);
            const float right = (float)floor(center + support);

            for (int j = (int)left; (float)j <= right; ++j)
            {
                contrib[i].p[n].pixel = SampleWrapModeApply(j, srcHeight, wrapMode);

                const float weight = filterfunc(rw::math::vpu::VecFloat(center - (float)j));

                contrib[i].p[n].weight = weight;
                total += weight;
                ++n;
            }
            contrib[i].n = n;

            for (int j = (int)left, k = 0; (float)j <= right; ++j, ++k)
            {
                contrib[i].p[k].weight = (1.0f / total) * contrib[i].p[k].weight;
            }
        }
    }

    return contrib;
}

/// Iterator traversals of the resampling functions (TexelBlock::TraversalType flags), all within the top
/// mipmap level.
enum
{
    /// Every texel of every row, volume slice and cube face.
    kResizeTraverseTexels = TexelBlock::TRAVERSE_TEXEL | TexelBlock::TRAVERSE_ROW |
                            TexelBlock::TRAVERSE_VOLUMESLICE | TexelBlock::TRAVERSE_CUBEFACE,
    /// The first texel of every row, volume slice and cube face.
    kResizeTraverseRows = TexelBlock::TRAVERSE_ROW | TexelBlock::TRAVERSE_VOLUMESLICE |
                          TexelBlock::TRAVERSE_CUBEFACE,
    /// The texels of the first row of every volume slice and cube face (one per column).
    kResizeTraverseColumns = TexelBlock::TRAVERSE_TEXEL | TexelBlock::TRAVERSE_VOLUMESLICE |
                             TexelBlock::TRAVERSE_CUBEFACE
};

/**
  \brief Resamples with point sampling: every output texel takes the source texel its position falls
         in, or the average of that texel and the output texel when blending.
  \param src            The source image.
  \param dst            The output image; its size sets the scale.
  \param mode           Not used (SAMPLEMODE_POINT).
  \param wrapMode       Not used (every sampled position is inside the source).
  \param blendWithDest  Non-zero to average with the output texels (BLENDMODE_LINEAR).
*/
// 0x8348DA08: ApplySampleModePoint<unsigned char>
// 0x834915C0: ApplySampleModePoint<rw::math::fpu::Vector4Template<unsigned char>>
// 0x834A1150: ApplySampleModePoint<unsigned int>
// 0x834A1400: ApplySampleModePoint<rw::math::vpu::Vector4>
template <typename T>
static void ApplySampleModePoint(const Image &src, Image &dst, Resize::SampleMode /* mode */,
                                 Resize::SampleWrapMode /* wrapMode */, int blendWithDest)
{
    TexelBlock::RandomIterator sIt(const_cast<Image *>(&src), Image::LOCK_READ);
    TexelBlock::Iterator<T, TexelBlock::IteratorBase> dIt(&dst, Image::LOCK_WRITE, kResizeTraverseTexels);

    // The source texels per output texel.
    const float dU = (float)sIt.WidthInBlocks() / (float)dIt.WidthInBlocks();
    const float dV = (float)sIt.HeightInBlocks() / (float)dIt.HeightInBlocks();
    const unsigned int numVolumeSlices = src.GetNumVolumeSlices(0);
    const unsigned int numCubeFaces = src.GetNumCubeFaces(0);

    for (unsigned int volumeSlice = 0; volumeSlice < numVolumeSlices; ++volumeSlice)
    {
        for (unsigned int cubeFace = 0; cubeFace < numCubeFaces; ++cubeFace)
        {
            float v = 0.0f;

            for (int y = 0; y < dIt.HeightInBlocks(); ++y)
            {
                const int floorV = (int)rw::math::fpu::Floor(v);
                float u = 0.0f;

                for (int x = 0; x < dIt.WidthInBlocks(); ++x)
                {
                    const T *srcTexel = static_cast<const T *>(
                        sIt.GetPixel((int)rw::math::fpu::Floor(u), floorV, volumeSlice, cubeFace));

                    if (blendWithDest)
                    {
                        *dIt = (*dIt + *srcTexel) / 2;
                    }
                    else
                    {
                        *dIt = *srcTexel;
                    }

                    ++dIt;
                    u += dU;
                }

                v += dV;
            }
        }
    }
}

/**
  \brief Resamples a one-channel 8 bit image with bilinear filtering: every output texel is the
         average of the four source texels around its position, weighted by distance (texel centres
         at half coordinates) and clamped to 0..255, or the average of that and the output texel when
         blending.
  \param src            The source image.
  \param dst            The output image; its size sets the scale.
  \param mode           Not used (SAMPLEMODE_BILINEAR).
  \param wrapMode       Not used (the iterator clamps positions outside the source to its edges).
  \param blendWithDest  Non-zero to average with the output texels (BLENDMODE_LINEAR).
*/
// 0x8349F318
static void ApplySampleModeBilinearOne8BitUInt(const Image &src, Image &dst, Resize::SampleMode /* mode */,
                                               Resize::SampleWrapMode /* wrapMode */, int blendWithDest)
{
    TexelBlock::RandomIterator sIt(const_cast<Image *>(&src), Image::LOCK_READ);
    TexelBlock::Iterator<unsigned char, TexelBlock::IteratorBase> dIt(&dst, Image::LOCK_WRITE,
                                                                      kResizeTraverseTexels);

    // The source texels per output texel.
    const float dU = (float)sIt.WidthInBlocks() / (float)dIt.WidthInBlocks();
    const float dV = (float)sIt.HeightInBlocks() / (float)dIt.HeightInBlocks();
    const unsigned int numVolumeSlices = src.GetNumVolumeSlices(0);
    const unsigned int numCubeFaces = src.GetNumCubeFaces(0);

    for (unsigned int volumeSlice = 0; volumeSlice < numVolumeSlices; ++volumeSlice)
    {
        for (unsigned int cubeFace = 0; cubeFace < numCubeFaces; ++cubeFace)
        {
            float v = 0.0f;

            for (int y = 0; y < dIt.HeightInBlocks(); ++y)
            {
                // The texel centres are half a texel in: the horizontal position starts there, the
                // vertical one is moved below.
                float u = -0.5f;

                for (int x = 0; x < dIt.WidthInBlocks(); ++x)
                {
                    const float centreV = v - 0.5f;
                    const float floorV = rw::math::fpu::Floor(centreV);
                    const float fracV = centreV - floorV;
                    const float invFracV = 1.0f - fracV;
                    const int y0 = (int)floorV;
                    const int y1 = y0 + 1;

                    const float floorU = rw::math::fpu::Floor(u);
                    const float fracU = u - floorU;
                    const float invFracU = 1.0f - fracU;
                    const int x0 = (int)floorU;
                    const int x1 = x0 + 1;

                    const float value =
                        (float)*static_cast<const unsigned char *>(sIt.GetPixel(x1, y1, volumeSlice, cubeFace)) * (fracV * fracU) +
                        (float)*static_cast<const unsigned char *>(sIt.GetPixel(x0, y1, volumeSlice, cubeFace)) * (fracV * invFracU) +
                        (float)*static_cast<const unsigned char *>(sIt.GetPixel(x1, y0, volumeSlice, cubeFace)) * (invFracV * fracU) +
                        (float)*static_cast<const unsigned char *>(sIt.GetPixel(x0, y0, volumeSlice, cubeFace)) * (invFracV * invFracU);

                    if (blendWithDest)
                    {
                        *dIt = ((unsigned char)rw::math::fpu::Clamp(value, 0.0f, 255.0f) + *dIt) / 2;
                    }
                    else
                    {
                        *dIt = (unsigned char)rw::math::fpu::Clamp(value, 0.0f, 255.0f);
                    }

                    ++dIt;
                    u += dU;
                }

                v += dV;
            }
        }
    }
}











/**
  \brief Resamples a four-channel 8 bit image with bilinear filtering, channel by channel as
         ApplySampleModeBilinearOne8BitUInt does.
  \param src            The source image.
  \param dst            The output image; its size sets the scale.
  \param mode           Not used (SAMPLEMODE_BILINEAR).
  \param wrapMode       Not used (the iterator clamps positions outside the source to its edges).
  \param blendWithDest  Non-zero to average with the output texels (BLENDMODE_LINEAR).
*/
// 0x8349F6E8
static void ApplySampleModeBilinearFour8BitUInt(const Image &src, Image &dst, Resize::SampleMode /* mode */,
                                                Resize::SampleWrapMode /* wrapMode */, int blendWithDest)
{
    typedef rw::math::fpu::Vector4Template<unsigned char> Texel;
    typedef rw::math::fpu::Vector4Template<float> FloatTexel;

    TexelBlock::RandomIterator sIt(const_cast<Image *>(&src), Image::LOCK_READ);
    TexelBlock::Iterator<Texel, TexelBlock::IteratorBase> dIt(&dst, Image::LOCK_WRITE, kResizeTraverseTexels);

    // The source texels per output texel.
    const float dU = (float)sIt.WidthInBlocks() / (float)dIt.WidthInBlocks();
    const float dV = (float)sIt.HeightInBlocks() / (float)dIt.HeightInBlocks();
    const unsigned int numVolumeSlices = src.GetNumVolumeSlices(0);
    const unsigned int numCubeFaces = src.GetNumCubeFaces(0);

    for (unsigned int volumeSlice = 0; volumeSlice < numVolumeSlices; ++volumeSlice)
    {
        for (unsigned int cubeFace = 0; cubeFace < numCubeFaces; ++cubeFace)
        {
            float v = 0.0f;

            for (int y = 0; y < dIt.HeightInBlocks(); ++y)
            {
                // The texel centres are half a texel in: the horizontal position starts there, the
                // vertical one is moved below.
                float u = -0.5f;

                for (int x = 0; x < dIt.WidthInBlocks(); ++x)
                {
                    const float centreV = v - 0.5f;
                    const float floorV = rw::math::fpu::Floor(centreV);
                    const float fracV = centreV - floorV;
                    const float invFracV = 1.0f - fracV;
                    const int y0 = (int)floorV;
                    const int y1 = y0 + 1;

                    const float floorU = rw::math::fpu::Floor(u);
                    const int x0 = (int)floorU;
                    const int x1 = x0 + 1;

                    const Texel &p00 = *static_cast<const Texel *>(sIt.GetPixel(x0, y0, volumeSlice, cubeFace));
                    const Texel &p10 = *static_cast<const Texel *>(sIt.GetPixel(x1, y0, volumeSlice, cubeFace));
                    const Texel &p01 = *static_cast<const Texel *>(sIt.GetPixel(x0, y1, volumeSlice, cubeFace));
                    const Texel &p11 = *static_cast<const Texel *>(sIt.GetPixel(x1, y1, volumeSlice, cubeFace));

                    const float fracU = u - floorU;
                    const float invFracU = 1.0f - fracU;

                    // The channels are filtered as floats, then clamped to 0..255.
                    const FloatTexel value = FloatTexel(p00.x, p00.y, p00.z, p00.w) * (invFracV * invFracU) +
                                             FloatTexel(p10.x, p10.y, p10.z, p10.w) * (invFracV * fracU) +
                                             FloatTexel(p01.x, p01.y, p01.z, p01.w) * (fracV * invFracU) +
                                             FloatTexel(p11.x, p11.y, p11.z, p11.w) * (fracV * fracU);

                    if (blendWithDest)
                    {
                        *dIt = (Texel(rw::math::fpu::Clamp(value, FloatTexel(0.0f), FloatTexel(255.0f))) + *dIt) / 2;
                    }
                    else
                    {
                        *dIt = Texel(rw::math::fpu::Clamp(value, FloatTexel(0.0f), FloatTexel(255.0f)));
                    }

                    ++dIt;
                    u += dU;
                }

                v += dV;
            }
        }
    }
}











/**
  \brief Resamples a four-channel 32 bit float image with bilinear filtering, as
         ApplySampleModeBilinearOne8BitUInt does but without clamping.
  \param src            The source image.
  \param dst            The output image; its size sets the scale.
  \param mode           Not used (SAMPLEMODE_BILINEAR).
  \param wrapMode       Not used (the iterator clamps positions outside the source to its edges).
  \param blendWithDest  Non-zero to average with the output texels (BLENDMODE_LINEAR).
*/
// 0x8349FD98
static void ApplySampleModeBilinearFour32BitFloat(const Image &src, Image &dst, Resize::SampleMode /* mode */,
                                                  Resize::SampleWrapMode /* wrapMode */, int blendWithDest)
{
    typedef rw::math::fpu::Vector4Template<float> Texel;

    TexelBlock::RandomIterator sIt(const_cast<Image *>(&src), Image::LOCK_READ);
    TexelBlock::Iterator<Texel, TexelBlock::IteratorBase> dIt(&dst, Image::LOCK_WRITE, kResizeTraverseTexels);

    // The source texels per output texel.
    const float dU = (float)sIt.WidthInBlocks() / (float)dIt.WidthInBlocks();
    const float dV = (float)sIt.HeightInBlocks() / (float)dIt.HeightInBlocks();
    const unsigned int numVolumeSlices = src.GetNumVolumeSlices(0);
    const unsigned int numCubeFaces = src.GetNumCubeFaces(0);

    for (unsigned int volumeSlice = 0; volumeSlice < numVolumeSlices; ++volumeSlice)
    {
        for (unsigned int cubeFace = 0; cubeFace < numCubeFaces; ++cubeFace)
        {
            float v = 0.0f;

            for (int y = 0; y < dIt.HeightInBlocks(); ++y)
            {
                // The texel centres are half a texel in: the horizontal position starts there, the
                // vertical one is moved below.
                float u = -0.5f;

                for (int x = 0; x < dIt.WidthInBlocks(); ++x)
                {
                    const float centreV = v - 0.5f;
                    const float floorV = rw::math::fpu::Floor(centreV);
                    const float fracV = centreV - floorV;
                    const float invFracV = 1.0f - fracV;
                    const int y0 = (int)floorV;
                    const int y1 = y0 + 1;

                    const float floorU = rw::math::fpu::Floor(u);
                    const int x0 = (int)floorU;
                    const int x1 = x0 + 1;

                    const Texel &p00 = *static_cast<const Texel *>(sIt.GetPixel(x0, y0, volumeSlice, cubeFace));
                    const Texel &p10 = *static_cast<const Texel *>(sIt.GetPixel(x1, y0, volumeSlice, cubeFace));
                    const Texel &p01 = *static_cast<const Texel *>(sIt.GetPixel(x0, y1, volumeSlice, cubeFace));
                    const Texel &p11 = *static_cast<const Texel *>(sIt.GetPixel(x1, y1, volumeSlice, cubeFace));

                    const float fracU = u - floorU;
                    const float invFracU = 1.0f - fracU;

                    const Texel texel = p00 * (invFracV * invFracU) + p10 * (invFracV * fracU) +
                                        p01 * (fracV * invFracU) + p11 * (fracV * fracU);

                    if (blendWithDest)
                    {
                        *dIt = (texel + *dIt) / 2.0f;
                    }
                    else
                    {
                        *dIt = texel;
                    }

                    ++dIt;
                    u += dU;
                }

                v += dV;
            }
        }
    }
}
















/**
  \brief Resamples a one-channel 8 bit image with a convolution filter: the source rows are filtered
         into a temporary image of the output width and the source height, whose columns are then
         filtered into the output image (blended 50/50 with the output texels when blending).
  \tparam filterfunc     The filter kernel.
  \param src             The source image.
  \param dst             The output image; its size sets the scale.
  \param mode            The sample mode (gives the filter support).
  \param wrapMode        How texels outside the source are mapped back into it.
  \param blendWithDest   Non-zero to average with the output texels (BLENDMODE_LINEAR).
*/
// 0x8348DCC0: ApplyConvolutionOne8BitUInt<&ConvoluteBox>
// 0x8348E3E0: ApplyConvolutionOne8BitUInt<&ConvoluteTriangle>
// 0x8348EB00: ApplyConvolutionOne8BitUInt<&ConvoluteCubic>
// 0x8348F220: ApplyConvolutionOne8BitUInt<&ConvoluteQuadratic>
// 0x8348F940: ApplyConvolutionOne8BitUInt<&ConvoluteBell>
// 0x83490060: ApplyConvolutionOne8BitUInt<&ConvoluteBspline>
// 0x83490780: ApplyConvolutionOne8BitUInt<&ConvoluteMitchell>
// 0x83490EA0: ApplyConvolutionOne8BitUInt<&ConvoluteLanczos3>
template <rw::math::vpu::VecFloat (*filterfunc)(const rw::math::vpu::VecFloat &)>
static void ApplyConvolutionOne8BitUInt(const Image &src, Image &dst, Resize::SampleMode mode,
                                        Resize::SampleWrapMode wrapMode, int blendWithDest)
{
    typedef TexelBlock::Iterator<unsigned char, TexelBlock::IteratorBase> TexelIterator;

    const int dstWidth = (int)dst.GetWidth();
    const int dstHeight = (int)dst.GetHeight();
    const int srcWidth = (int)src.GetWidth();
    const int srcHeight = (int)src.GetHeight();
    const int numVolumeSlices = (int)src.GetNumVolumeSlices(0);
    const int numCubeFaces = (int)src.GetNumCubeFaces(0);

    // The source filtered horizontally: dstWidth x srcHeight.
    Image tempImage;
    tempImage.GetImageDescriptor().SetWidth(dstWidth);
    tempImage.GetImageDescriptor().SetHeight(srcHeight);
    tempImage.GetImageDescriptor().SetFormat(Image::FORMAT_L8);
    tempImage.GetImageDescriptor().SetNumVolumeSlices(numVolumeSlices);
    tempImage.GetImageDescriptor().SetNumCubeFaces(numCubeFaces);
    Image::CreateBuffers(tempImage, NULL);

    ContribStructList *contribX = PreComputeContribX(srcWidth, dstWidth, mode, wrapMode, filterfunc);
    ContribStructList *contribY = PreComputeContribY(srcHeight, dstHeight, mode, wrapMode, filterfunc);

    Image::Locked tempImageLock;
    tempImage.Lock(Image::LOCK_READWRITE, tempImageLock, 0, Image::CUBEFACES_FIRST);

    // Horizontal pass: every source row into a row of the temporary image.
    TexelIterator srcRowIt(const_cast<Image *>(&src), Image::LOCK_READ, kResizeTraverseRows);
    TexelIterator tmpIt(&tempImage, Image::LOCK_READ, kResizeTraverseTexels);
    {
        const TexelIterator end;

        for (; srcRowIt != end; ++srcRowIt)
        {
            const unsigned char *srcRow = &*srcRowIt;

            for (int i = 0; i < dstWidth; ++i)
            {
                float weight = 0.0f;
                float total = 0.0f;

                for (int j = 0; j < contribX[i].n; ++j)
                {
                    total += contribX[i].p[j].weight;
                    weight += (float)srcRow[contribX[i].p[j].pixel] * contribX[i].p[j].weight;
                }

                *tmpIt = fsize_clamp((1.0f / total) * weight);
                ++tmpIt;
            }
        }
    }

    // Vertical pass: every column of the temporary image into a column of the output. The output
    // iterator steps along the first row; the column is written through its pointer, a row being
    // dstWidth texels (the output's pitch is not used). The iterator also steps down the rows, so
    // after the first volume slice or cube face it is no longer at the start of the next one.
    TexelIterator dstIt(&dst, Image::LOCK_WRITE, kResizeTraverseTexels);

    Resource colResource = Manager::GetAllocator()->Allocate(
        ResourceDescriptor(tempImage.GetHeight() * sizeof(unsigned char), 4), RW_DEFAULT_NAMESTR);
    unsigned char *column = static_cast<unsigned char *>(colResource.GetMemoryResource());

    for (int volumeSlice = 0; volumeSlice < numVolumeSlices; ++volumeSlice)
    {
        for (int cubeFace = 0; cubeFace < numCubeFaces; ++cubeFace)
        {
            for (int k = 0; k < dstWidth; ++k)
            {
                get_column(column, tempImageLock, k, volumeSlice, cubeFace);

                unsigned char *dstPixel = &*dstIt;

                for (int i = 0; i < dstHeight; ++i)
                {
                    float weight = 0.0f;
                    float total = 0.0f;

                    for (int j = 0; j < contribY[i].n; ++j)
                    {
                        total += contribY[i].p[j].weight;
                        weight += (float)column[contribY[i].p[j].pixel] * contribY[i].p[j].weight;
                    }

                    if (blendWithDest)
                    {
                        *dstPixel = (fsize_clamp((1.0f / total) * weight) + *dstPixel) / 2;
                    }
                    else
                    {
                        *dstPixel = fsize_clamp((1.0f / total) * weight);
                    }

                    dstPixel += dstWidth;
                }

                ++dstIt;
            }
        }
    }

    tempImage.Unlock(tempImageLock);
    Image::DestroyBuffers(tempImage, NULL);

    if (column != NULL)
    {
        Manager::GetAllocator()->Free(Resource(column));
    }

    for (int i = 0; i < dstWidth; ++i)
    {
        if (contribX[i].p != NULL)
        {
            Manager::GetAllocator()->Free(Resource(contribX[i].p));
        }
    }
    if (contribX != NULL)
    {
        Manager::GetAllocator()->Free(Resource(contribX));
    }

    for (int i = 0; i < dstHeight; ++i)
    {
        if (contribY[i].p != NULL)
        {
            Manager::GetAllocator()->Free(Resource(contribY[i].p));
        }
    }
    if (contribY != NULL)
    {
        Manager::GetAllocator()->Free(Resource(contribY));
    }
}


























/**
  \brief Resamples a four-channel 8 bit image (A8R8G8B8 layout) with a convolution filter, channel by
         channel as ApplyConvolutionOne8BitUInt does.
  \tparam filterfunc     The filter kernel.
  \param src             The source image.
  \param dst             The output image; its size sets the scale.
  \param mode            The sample mode (gives the filter support).
  \param wrapMode        How texels outside the source are mapped back into it.
  \param blendWithDest   Non-zero to average with the output texels (BLENDMODE_LINEAR).
*/
// 0x83491948: ApplyConvolutionFour8BitUInt<&ConvoluteBox>
// 0x83492358: ApplyConvolutionFour8BitUInt<&ConvoluteTriangle>
// 0x83492D68: ApplyConvolutionFour8BitUInt<&ConvoluteCubic>
// 0x83493778: ApplyConvolutionFour8BitUInt<&ConvoluteQuadratic>
// 0x83494188: ApplyConvolutionFour8BitUInt<&ConvoluteBell>
// 0x83494B98: ApplyConvolutionFour8BitUInt<&ConvoluteBspline>
// 0x834955A8: ApplyConvolutionFour8BitUInt<&ConvoluteMitchell>
// 0x83495FB8: ApplyConvolutionFour8BitUInt<&ConvoluteLanczos3>
template <rw::math::vpu::VecFloat (*filterfunc)(const rw::math::vpu::VecFloat &)>
static void ApplyConvolutionFour8BitUInt(const Image &src, Image &dst, Resize::SampleMode mode,
                                         Resize::SampleWrapMode wrapMode, int blendWithDest)
{
    typedef TexelBlock::Iterator<TexelBlock::A8R8G8B8, TexelBlock::IteratorBase> TexelIterator;

    const int dstWidth = (int)dst.GetWidth();
    const int dstHeight = (int)dst.GetHeight();
    const int srcWidth = (int)src.GetWidth();
    const int srcHeight = (int)src.GetHeight();
    const int numVolumeSlices = (int)src.GetNumVolumeSlices(0);
    const int numCubeFaces = (int)src.GetNumCubeFaces(0);

    // The source filtered horizontally: dstWidth x srcHeight.
    Image tempImage;
    tempImage.GetImageDescriptor().SetWidth(dstWidth);
    tempImage.GetImageDescriptor().SetHeight(srcHeight);
    tempImage.GetImageDescriptor().SetFormat(Image::FORMAT_A8R8G8B8);
    tempImage.GetImageDescriptor().SetNumVolumeSlices(numVolumeSlices);
    tempImage.GetImageDescriptor().SetNumCubeFaces(numCubeFaces);
    Image::CreateBuffers(tempImage, NULL);

    ContribStructList *contribX = PreComputeContribX(srcWidth, dstWidth, mode, wrapMode, filterfunc);
    ContribStructList *contribY = PreComputeContribY(srcHeight, dstHeight, mode, wrapMode, filterfunc);

    Image::Locked tempImageLock;
    tempImage.Lock(Image::LOCK_READWRITE, tempImageLock, 0, Image::CUBEFACES_FIRST);

    // Horizontal pass: every source row into a row of the temporary image.
    TexelIterator srcRowIt(const_cast<Image *>(&src), Image::LOCK_READ, kResizeTraverseRows);
    TexelIterator tmpIt(&tempImage, Image::LOCK_READ, kResizeTraverseTexels);
    {
        const TexelIterator end;

        for (; srcRowIt != end && tmpIt != end; ++srcRowIt)
        {
            const TexelBlock::A8R8G8B8 *srcRow = &*srcRowIt;

            for (int i = 0; i < dstWidth; ++i)
            {
                float alpha = 0.0f;
                float red = 0.0f;
                float green = 0.0f;
                float blue = 0.0f;
                float total = 0.0f;

                for (int j = 0; j < contribX[i].n; ++j)
                {
                    const float weight = contribX[i].p[j].weight;
                    const TexelBlock::A8R8G8B8 srcPixel = srcRow[contribX[i].p[j].pixel];

                    total += weight;
                    alpha += (float)srcPixel.alpha * weight;
                    red += (float)srcPixel.red * weight;
                    green += (float)srcPixel.green * weight;
                    blue += (float)srcPixel.blue * weight;
                }

                TexelBlock::A8R8G8B8 &tmpPixel = *tmpIt;

                tmpPixel.alpha = fsize_clamp((1.0f / total) * alpha);
                tmpPixel.red = fsize_clamp((1.0f / total) * red);
                tmpPixel.green = fsize_clamp((1.0f / total) * green);
                tmpPixel.blue = fsize_clamp((1.0f / total) * blue);
                ++tmpIt;
            }
        }
    }

    // Vertical pass: every column of the temporary image into a column of the output. The output
    // iterator steps along the first row of each volume slice and cube face; the column is written
    // through its pointer, a row being dstWidth texels (the output's pitch is not used).
    TexelIterator dstIt(&dst, Image::LOCK_WRITE, kResizeTraverseColumns);

    Resource colResource = Manager::GetAllocator()->Allocate(
        ResourceDescriptor(tempImage.GetHeight() * sizeof(TexelBlock::A8R8G8B8), 4), RW_DEFAULT_NAMESTR);
    TexelBlock::A8R8G8B8 *column = static_cast<TexelBlock::A8R8G8B8 *>(colResource.GetMemoryResource());

    for (int volumeSlice = 0; volumeSlice < numVolumeSlices; ++volumeSlice)
    {
        for (int cubeFace = 0; cubeFace < numCubeFaces; ++cubeFace)
        {
            for (int k = 0; k < dstWidth; ++k)
            {
                get_column(column, tempImageLock, k, volumeSlice, cubeFace);

                TexelBlock::A8R8G8B8 *dstPixel = &*dstIt;

                for (int i = 0; i < dstHeight; ++i)
                {
                    float alpha = 0.0f;
                    float red = 0.0f;
                    float green = 0.0f;
                    float blue = 0.0f;
                    float total = 0.0f;

                    for (int j = 0; j < contribY[i].n; ++j)
                    {
                        const float weight = contribY[i].p[j].weight;
                        const TexelBlock::A8R8G8B8 srcPixel = column[contribY[i].p[j].pixel];

                        total += weight;
                        alpha += (float)srcPixel.alpha * weight;
                        red += (float)srcPixel.red * weight;
                        green += (float)srcPixel.green * weight;
                        blue += (float)srcPixel.blue * weight;
                    }

                    if (blendWithDest)
                    {
                        dstPixel->alpha = (fsize_clamp((1.0f / total) * alpha) + dstPixel->alpha) / 2;
                        dstPixel->red = (fsize_clamp((1.0f / total) * red) + dstPixel->red) / 2;
                        dstPixel->green = (fsize_clamp((1.0f / total) * green) + dstPixel->green) / 2;
                        dstPixel->blue = (fsize_clamp((1.0f / total) * blue) + dstPixel->blue) / 2;
                    }
                    else
                    {
                        dstPixel->alpha = fsize_clamp((1.0f / total) * alpha);
                        dstPixel->red = fsize_clamp((1.0f / total) * red);
                        dstPixel->green = fsize_clamp((1.0f / total) * green);
                        dstPixel->blue = fsize_clamp((1.0f / total) * blue);
                    }

                    dstPixel += dstWidth;
                }

                ++dstIt;
            }
        }
    }

    tempImage.Unlock(tempImageLock);
    Image::DestroyBuffers(tempImage, NULL);

    if (column != NULL)
    {
        Manager::GetAllocator()->Free(Resource(column));
    }

    for (int i = 0; i < dstWidth; ++i)
    {
        if (contribX[i].p != NULL)
        {
            Manager::GetAllocator()->Free(Resource(contribX[i].p));
        }
    }
    if (contribX != NULL)
    {
        Manager::GetAllocator()->Free(Resource(contribX));
    }

    for (int i = 0; i < dstHeight; ++i)
    {
        if (contribY[i].p != NULL)
        {
            Manager::GetAllocator()->Free(Resource(contribY[i].p));
        }
    }
    if (contribY != NULL)
    {
        Manager::GetAllocator()->Free(Resource(contribY));
    }
}















/**
  \brief Resamples a four-channel 32 bit float image (A32R32G32B32F layout) with a convolution filter,
         channel by channel as ApplyConvolutionOne8BitUInt does. As in the binary, the horizontal pass
         rounds the channels and clamps them to 0..255 (fsize_clamp) before storing them as floats in
         the temporary image; only the vertical pass keeps the float values.
  \tparam filterfunc     The filter kernel.
  \param src             The source image.
  \param dst             The output image; its size sets the scale.
  \param mode            The sample mode (gives the filter support).
  \param wrapMode        How texels outside the source are mapped back into it.
  \param blendWithDest   Non-zero to average with the output texels (BLENDMODE_LINEAR).
*/
// 0x834969C8: ApplyConvolutionFour32BitFloat<&ConvoluteBox>
// 0x83497248: ApplyConvolutionFour32BitFloat<&ConvoluteTriangle>
// 0x83497AC8: ApplyConvolutionFour32BitFloat<&ConvoluteCubic>
// 0x83498348: ApplyConvolutionFour32BitFloat<&ConvoluteQuadratic>
// 0x83498BC8: ApplyConvolutionFour32BitFloat<&ConvoluteBell>
// 0x83499448: ApplyConvolutionFour32BitFloat<&ConvoluteBspline>
// 0x83499CC8: ApplyConvolutionFour32BitFloat<&ConvoluteMitchell>
// 0x8349A548: ApplyConvolutionFour32BitFloat<&ConvoluteLanczos3>
template <rw::math::vpu::VecFloat (*filterfunc)(const rw::math::vpu::VecFloat &)>
static void ApplyConvolutionFour32BitFloat(const Image &src, Image &dst, Resize::SampleMode mode,
                                           Resize::SampleWrapMode wrapMode, int blendWithDest)
{
    typedef TexelBlock::Iterator<TexelBlock::A32R32G32B32F, TexelBlock::IteratorBase> TexelIterator;

    const int dstWidth = (int)dst.GetWidth();
    const int dstHeight = (int)dst.GetHeight();
    const int srcWidth = (int)src.GetWidth();
    const int srcHeight = (int)src.GetHeight();
    const int numVolumeSlices = (int)src.GetNumVolumeSlices(0);
    const int numCubeFaces = (int)src.GetNumCubeFaces(0);

    // The source filtered horizontally: dstWidth x srcHeight.
    Image tempImage;
    tempImage.GetImageDescriptor().SetWidth(dstWidth);
    tempImage.GetImageDescriptor().SetHeight(srcHeight);
    tempImage.GetImageDescriptor().SetFormat(Image::FORMAT_A32R32G32B32F);
    tempImage.GetImageDescriptor().SetNumVolumeSlices(numVolumeSlices);
    tempImage.GetImageDescriptor().SetNumCubeFaces(numCubeFaces);
    Image::CreateBuffers(tempImage, NULL);

    ContribStructList *contribX = PreComputeContribX(srcWidth, dstWidth, mode, wrapMode, filterfunc);
    ContribStructList *contribY = PreComputeContribY(srcHeight, dstHeight, mode, wrapMode, filterfunc);

    Image::Locked tempImageLock;
    tempImage.Lock(Image::LOCK_READWRITE, tempImageLock, 0, Image::CUBEFACES_FIRST);

    // Horizontal pass: every source row into a row of the temporary image.
    TexelIterator srcRowIt(const_cast<Image *>(&src), Image::LOCK_READ, kResizeTraverseRows);
    TexelIterator tmpIt(&tempImage, Image::LOCK_READ, kResizeTraverseTexels);
    {
        const TexelIterator end;

        for (; srcRowIt != end; ++srcRowIt)
        {
            const TexelBlock::A32R32G32B32F *srcRow = &*srcRowIt;

            for (int i = 0; i < dstWidth; ++i)
            {
                float alpha = 0.0f;
                float red = 0.0f;
                float green = 0.0f;
                float blue = 0.0f;
                float total = 0.0f;

                for (int j = 0; j < contribX[i].n; ++j)
                {
                    const float weight = contribX[i].p[j].weight;
                    const TexelBlock::A32R32G32B32F srcPixel = srcRow[contribX[i].p[j].pixel];

                    total += weight;
                    alpha += srcPixel.alpha * weight;
                    red += srcPixel.red * weight;
                    green += srcPixel.green * weight;
                    blue += srcPixel.blue * weight;
                }

                TexelBlock::A32R32G32B32F &tmpPixel = *tmpIt;

                tmpPixel.alpha = fsize_clamp((1.0f / total) * alpha);
                tmpPixel.red = fsize_clamp((1.0f / total) * red);
                tmpPixel.green = fsize_clamp((1.0f / total) * green);
                tmpPixel.blue = fsize_clamp((1.0f / total) * blue);
                ++tmpIt;
            }
        }
    }

    // Vertical pass: every column of the temporary image into a column of the output. The output
    // iterator steps along the first row; the column is written through its pointer, a row being
    // dstWidth texels (the output's pitch is not used). The iterator also steps down the rows, so
    // after the first volume slice or cube face it is no longer at the start of the next one.
    TexelIterator dstIt(&dst, Image::LOCK_WRITE, kResizeTraverseTexels);

    Resource colResource = Manager::GetAllocator()->Allocate(
        ResourceDescriptor(tempImage.GetHeight() * sizeof(TexelBlock::A32R32G32B32F), 4), RW_DEFAULT_NAMESTR);
    TexelBlock::A32R32G32B32F *column = static_cast<TexelBlock::A32R32G32B32F *>(colResource.GetMemoryResource());

    for (int volumeSlice = 0; volumeSlice < numVolumeSlices; ++volumeSlice)
    {
        for (int cubeFace = 0; cubeFace < numCubeFaces; ++cubeFace)
        {
            for (int k = 0; k < dstWidth; ++k)
            {
                get_column(column, tempImageLock, k, volumeSlice, cubeFace);

                TexelBlock::A32R32G32B32F *dstPixel = &*dstIt;

                for (int i = 0; i < dstHeight; ++i)
                {
                    float alpha = 0.0f;
                    float red = 0.0f;
                    float green = 0.0f;
                    float blue = 0.0f;
                    float total = 0.0f;

                    for (int j = 0; j < contribY[i].n; ++j)
                    {
                        const float weight = contribY[i].p[j].weight;
                        const TexelBlock::A32R32G32B32F srcPixel = column[contribY[i].p[j].pixel];

                        total += weight;
                        alpha += srcPixel.alpha * weight;
                        red += srcPixel.red * weight;
                        green += srcPixel.green * weight;
                        blue += srcPixel.blue * weight;
                    }

                    if (blendWithDest)
                    {
                        dstPixel->alpha = ((1.0f / total) * alpha + dstPixel->alpha) * 0.5f;
                        dstPixel->red = ((1.0f / total) * red + dstPixel->red) * 0.5f;
                        dstPixel->green = ((1.0f / total) * green + dstPixel->green) * 0.5f;
                        dstPixel->blue = ((1.0f / total) * blue + dstPixel->blue) * 0.5f;
                    }
                    else
                    {
                        dstPixel->alpha = (1.0f / total) * alpha;
                        dstPixel->red = (1.0f / total) * red;
                        dstPixel->green = (1.0f / total) * green;
                        dstPixel->blue = (1.0f / total) * blue;
                    }

                    dstPixel += dstWidth;
                }

                ++dstIt;
            }
        }
    }

    tempImage.Unlock(tempImageLock);
    Image::DestroyBuffers(tempImage, NULL);

    if (column != NULL)
    {
        Manager::GetAllocator()->Free(Resource(column));
    }

    for (int i = 0; i < dstWidth; ++i)
    {
        if (contribX[i].p != NULL)
        {
            Manager::GetAllocator()->Free(Resource(contribX[i].p));
        }
    }
    if (contribX != NULL)
    {
        Manager::GetAllocator()->Free(Resource(contribX));
    }

    for (int i = 0; i < dstHeight; ++i)
    {
        if (contribY[i].p != NULL)
        {
            Manager::GetAllocator()->Free(Resource(contribY[i].p));
        }
    }
    if (contribY != NULL)
    {
        Manager::GetAllocator()->Free(Resource(contribY));
    }
}















/**
  \brief The box filter: 1 in (-0.5, 0.5], 0 elsewhere (support 0.5).
  \param t  The distance from the centre, in every element.
  \return   The weight, in every element.
*/
// 0x8344F6C0
rw::math::vpu::VecFloat ConvoluteBox(const rw::math::vpu::VecFloat &t)
{
    return ((t > -0.5f) && (t <= 0.5f)) ? 1.0f : 0.0f;
}

/**
  \brief The triangle (tent) filter: 1 - |t| inside the support of 1.
  \param t  The distance from the centre, in every element.
  \return   The weight, in every element.
*/
// 0x8344F770
rw::math::vpu::VecFloat ConvoluteTriangle(const rw::math::vpu::VecFloat &t)
{
    rw::math::vpu::VecFloat _t = t;

    if (_t < 0.0f)
    {
        _t = -_t;
    }
    if (_t < 1.0f)
    {
        return 1.0f - _t;
    }

    return 0.0f;
}

/**
  \brief The cubic filter: 2|t|^3 - 3|t|^2 + 1 inside the support of 1.
  \param t  The distance from the centre, in every element.
  \return   The weight, in every element.
*/
// 0x8344F840
rw::math::vpu::VecFloat ConvoluteCubic(const rw::math::vpu::VecFloat &t)
{
    rw::math::vpu::VecFloat _t = t;

    if (_t < 0.0f)
    {
        _t = -_t;
    }
    if (_t < 1.0f)
    {
        return (2.0f * _t - 3.0f) * _t * _t + 1.0f;
    }

    return 0.0f;
}

/**
  \brief Dodgson's quadratic filter with r = 0.8 (support 1.5): -2r t^2 + (r + 1) / 2 up to 0.5,
         r t^2 - (2r + 1/2) |t| + 3 (r + 1) / 4 up to 1.5.
  \param origT  The distance from the centre, in every element.
  \return       The weight, in every element.
*/
// 0x8344F970
rw::math::vpu::VecFloat ConvoluteQuadratic(const rw::math::vpu::VecFloat &origT)
{
    const float r = 0.8f;
    rw::math::vpu::VecFloat t = origT;

    if (t < 0.0f)
    {
        t = -t;
    }
    if (t <= 0.5f)
    {
        return (t * t) * (r * -2.0f) + (r + 1.0f) * 0.5f;
    }
    if (t <= 1.5f)
    {
        return (t * t) * r - t * (r * 2.0f + 0.5f) + (r + 1.0f) * 0.75f;
    }

    return 0.0f;
}

/**
  \brief The bell filter (box * box * box): 0.75 - t^2 up to 0.5, (|t| - 1.5)^2 / 2 up to 1.5.
  \param origT  The distance from the centre, in every element.
  \return       The weight, in every element.
*/
// 0x8344FB60
rw::math::vpu::VecFloat ConvoluteBell(const rw::math::vpu::VecFloat &origT)
{
    rw::math::vpu::VecFloat t = origT;

    if (t < 0.0f)
    {
        t = -t;
    }
    if (t < 0.5f)
    {
        return 0.75f - (t * t);
    }
    if (t < 1.5f)
    {
        t = t - 1.5f;
        return 0.5f * (t * t);
    }

    return 0.0f;
}

/**
  \brief The cubic B-spline filter (box * box * box * box): |t|^3 / 2 - t^2 + 2/3 up to 1,
         (2 - |t|)^3 / 6 up to 2.
  \param origT  The distance from the centre, in every element.
  \return       The weight, in every element.
*/
// 0x8344FCC8
rw::math::vpu::VecFloat ConvoluteBspline(const rw::math::vpu::VecFloat &origT)
{
    rw::math::vpu::VecFloat tt;
    rw::math::vpu::VecFloat t = origT;

    if (t < 0.0f)
    {
        t = -t;
    }
    if (t < 1.0f)
    {
        tt = t * t;
        return (0.5f * tt * t) - tt + (2.0f / 3.0f);
    }
    else if (t < 2.0f)
    {
        t = rw::math::vpu::VecFloat(2.0f) - t;
        return (1.0f / 6.0f) * (t * t * t);
    }

    return 0.0f;
}

/**
  \brief The Mitchell-Netravali cubic filter with B = C = 1/3 (support 2).
  \param origT  The distance from the centre, in every element.
  \return       The weight, in every element.
*/
// 0x8344FE68
rw::math::vpu::VecFloat ConvoluteMitchell(const rw::math::vpu::VecFloat &origT)
{
    rw::math::vpu::VecFloat t = origT;
    const rw::math::vpu::VecFloat tt = t * t;
    const rw::math::vpu::VecFloat B(1.0f / 3.0f);
    const rw::math::vpu::VecFloat C(1.0f / 3.0f);

    if (t < 0.0f)
    {
        t = -t;
    }
    if (t < 1.0f)
    {
        t = ((12.0f - 9.0f * B - 6.0f * C) * (t * tt)) +
            ((-18.0f + 12.0f * B + 6.0f * C) * tt) +
            (6.0f - 2.0f * B);
        return t / 6.0f;
    }
    else if (t < 2.0f)
    {
        t = ((-1.0f * B - 6.0f * C) * (t * tt)) +
            ((6.0f * B + 30.0f * C) * tt) +
            ((-12.0f * B - 48.0f * C) * t) +
            (8.0f * B + 24.0f * C);
        return t / 6.0f;
    }

    return 0.0f;
}

/**
  \brief The Lanczos filter of 3 lobes: sinc(t) sinc(t / 3) inside the support of 3, with
         sinc(x) = sin(pi x) / (pi x).
  \param origT  The distance from the centre, in every element.
  \return       The weight, in every element.
*/
// 0x83450308
rw::math::vpu::VecFloat ConvoluteLanczos3(const rw::math::vpu::VecFloat &origT)
{
    rw::math::vpu::VecFloat t = origT;

    if (t == 0.0f)
    {
        return 1.0f;
    }
    if (t < 0.0f)
    {
        t = -t;
    }
    if (t < 3.0f)
    {
        // sin(pi t) / (pi t) * sin(pi t / 3) / (pi t / 3), returned through a float as in the binary.
        const rw::math::vpu::VecFloat x = t * rw::math::fpu::PI;
        return (float)(rw::math::vpu::Sin(x) / x * rw::math::vpu::Sin(x / 3.0f) * 3.0f / x);
    }

    return 0.0f;
}

namespace {

/// The number of formats in ResizeSupportedFormats.
const int NumResizeSupportedFormats = 12;

/// The About of the Resize filter (gResizeAbout): an official runtime filter that resamples into an
/// output image (no memory pool), for the 12 formats of ResizeSupportedFormats.
class ResizeAbout : public IFilterAbout
{
public:
    /// The filter needs no memory pool.
    // 0x834656E8
    virtual bool RequiresMemoryPool() const
    {
        return false;
    }

    /// The filter writes to an output image (of the size set on the filter).
    // 0x834656F0
    virtual bool RequiresOutputImage() const
    {
        return true;
    }

    /// The filter is an official runtime release.
    // 0x834656F8
    virtual IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    /// The formats of ResizeSupportedFormats can be resized.
    // 0x83465700
    virtual bool IsSupported(const Image::Format &type) const
    {
        for (int i = 0; i < NumResizeSupportedFormats; ++i)
        {
            if (ResizeSupportedFormats[i] == type)
            {
                return true;
            }
        }

        return false;
    }

    /// The number of supported image types (see GetImageType).
    // 0x83465740
    virtual int GetNumImageTypes() const
    {
        return NumResizeSupportedFormats;
    }

    /// The supported image types: ResizeSupportedFormats[index].
    // 0x83465748
    virtual Image::Format GetImageType(int index) const
    {
        // index counts from 0 to GetNumImageTypes() - 1.
        rwASSERT((index >= 0) && (index < NumResizeSupportedFormats));
        return ResizeSupportedFormats[index];
    }

    /// Destroys the About (nothing to release).
    // 0x834656C8
    virtual ~ResizeAbout()
    {
    }
};

/// The About that every Resize returns.
// 0x841FBE88: dynamic initializer
ResizeAbout gResizeAbout;

} // namespace










/**
  \brief Constructs the filter: size 0 x 0, point sampling, clamped edges, no blending.
*/
// 0x83450540
Resize::Resize()
: mWidth(0),
  mHeight(0),
  mSampleMode(SAMPLEMODE_POINT),
  mSampleWrapMode(SAMPLEWRAPMODE_CLAMP),
  mBlendMode(BLENDMODE_OFF)
{
}





/**
  \brief Copy constructor.
  \param other  The filter to copy.
*/
// 0x83450560
Resize::Resize(const Resize &other)
: mWidth(other.mWidth),
  mHeight(other.mHeight),
  mSampleMode(other.mSampleMode),
  mSampleWrapMode(other.mSampleWrapMode),
  mBlendMode(other.mBlendMode)
{
}



/**
  \brief Destructor (nothing to release).
*/
// 0x83450590
Resize::~Resize()
{
}




/**
  \brief Copies the settings of another filter.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x83450598
Resize &Resize::operator=(const Resize &other)
{
    if (this != &other)
    {
        mWidth = other.mWidth;
        mHeight = other.mHeight;
        mSampleMode = other.mSampleMode;
        mSampleWrapMode = other.mSampleWrapMode;
        mBlendMode = other.mBlendMode;
    }

    return *this;
}









/**
  \brief Gets the descriptor of the output image of resizing an image: the image's descriptor with
         the filter's size, one mipmap level and the default pitch.
  \param desc   Receives the descriptor.
  \param image  The image to resize.
  \return       0; -1 for no desc, -3040 when the filter's size is not set, -3020 for an unsupported
                format.
*/
// 0x83465818
int Resize::GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image)
{
    enum
    {
        kResultUnsupportedFormat = -3020,  ///< The image's format cannot be resized.
        kResultBadParameter = -3040        ///< The output size is not set.
    };

    if (desc == NULL)
    {
        return -1;
    }
    if ((mWidth < 1) || (mHeight < 1))
    {
        return kResultBadParameter;
    }
    if (!About().IsSupported(image.GetFormat()))
    {
        return kResultUnsupportedFormat;
    }

    *desc = image.GetImageDescriptor();
    desc->SetWidth(mWidth);
    desc->SetHeight(mHeight);
    desc->SetPitch(0);
    desc->SetNumMipmapLevels(1);

    return 0;
}





/**
  \brief Gets the description of the filter.
  \return  The filter's About.
*/
// 0x834505D0
const IFilterAbout &Resize::About() const
{
    return gResizeAbout;
}










/**
  \brief Resamples an image into the output image (see GetOutputImageDescriptor): palettized images
         are point sampled and their palette copied, the others are sampled as the sample mode says,
         by the function for their texel depth.
  \param out  The output image.
  \param in   The image to resize.
  \return     0, or -1 for a format of no supported depth.
*/
// 0x834A16D8
int Resize::Apply(Image &out, const Image &in)
{
    typedef void (*ApplyFunction)(const Image &src, Image &dst, Resize::SampleMode mode,
                                  Resize::SampleWrapMode wrapMode, int blendWithDest);

    // Every image but a palettized one is sampled by the function of its texel depth and the sample
    // mode: the 8 bit functions round and clamp the filtered channels to 0..255, the float ones keep
    // them (and load the texels as vectors, so their rows must be 16 byte aligned). Blending averages
    // the result with the output's texels (BLENDMODE_LINEAR). The output image has the size set on
    // the filter (see GetOutputImageDescriptor).

    // The low byte of the format is its depth in bits per texel: 8 for the one-channel formats, 32 for
    // the 8888 formats and INDEX32, 128 for the 32 bit float formats.
    const unsigned int formatDepth = in.GetFormat() & 0xFF;

    rwASSERTM(in.IsValid(), ("Attempt to resize from a non existent image"));
    rwASSERTM(out.IsValid(), ("Attempt to resize into a non existent image"));
    rwASSERTM(About().IsSupported(in.GetFormat()), ("Attempt to resize an unsupported image format"));
    rwASSERTM((formatDepth != 128) || ((in.GetAlignment() & 0xF) == 0), ("Floating point input image must have an alignment that is a multiple of 16"));
    rwASSERTM((formatDepth != 128) || ((out.GetAlignment() & 0xF) == 0), ("Floating point output image must have an alignment that is a multiple of 16"));

    const int blendWithDest = (mBlendMode == BLENDMODE_LINEAR);

    if (in.GetFormat() == Image::FORMAT_INDEX32)
    {
        // Palette indices are point sampled: filtering would mix unrelated palette entries.
        // Blending averages the indices, which gives a matching colour only where the palette is a
        // ramp.
        ApplySampleModePoint<unsigned int>(in, out, mSampleMode, mSampleWrapMode, blendWithDest);

        // The output gets a copy of the input's palette. The output's descriptor comes from
        // GetOutputImageDescriptor, which keeps the input's palette format and number of entries,
        // so the two palettes are the same size.
        //
        // RwMemcpy asserts that the palettes do not overlap: the output must have a palette of its
        // own, not the input's.


        rwASSERT(in.GetPaletteSize() == out.GetPaletteSize());
        RwMemcpy(out.GetPalette(), in.GetPalette(), in.GetPaletteSize());
        return 0;
    }

    if (in.GetFormat() == Image::FORMAT_P8)
    {
        // As for FORMAT_INDEX32, with 8 bit indices.
        ApplySampleModePoint<unsigned char>(in, out, mSampleMode, mSampleWrapMode, blendWithDest);


        rwASSERT(in.GetPaletteSize() == out.GetPaletteSize());
        RwMemcpy(out.GetPalette(), in.GetPalette(), in.GetPaletteSize());
        return 0;
    }

    if (formatDepth == 8)
    {
        ApplyFunction applyFunction = NULL;

        // The one-channel formats: A8 and L8 (P8 is handled above).
        switch (mSampleMode)
        {
        case SAMPLEMODE_POINT:
            applyFunction = ApplySampleModePoint<unsigned char>;
            break;
        case SAMPLEMODE_BILINEAR:
            applyFunction = ApplySampleModeBilinearOne8BitUInt;
            break;
        case SAMPLEMODE_BOX:
            applyFunction = ApplyConvolutionOne8BitUInt<&ConvoluteBox>;
            break;
        case SAMPLEMODE_TRIANGLE:
            applyFunction = ApplyConvolutionOne8BitUInt<&ConvoluteTriangle>;
            break;
        case SAMPLEMODE_CUBIC:
            applyFunction = ApplyConvolutionOne8BitUInt<&ConvoluteCubic>;
            break;
        case SAMPLEMODE_QUADRATIC:
            applyFunction = ApplyConvolutionOne8BitUInt<&ConvoluteQuadratic>;
            break;
        case SAMPLEMODE_BELL:
            applyFunction = ApplyConvolutionOne8BitUInt<&ConvoluteBell>;
            break;
        case SAMPLEMODE_BSPLINE:
            applyFunction = ApplyConvolutionOne8BitUInt<&ConvoluteBspline>;
            break;
        case SAMPLEMODE_MITCHELL:
            applyFunction = ApplyConvolutionOne8BitUInt<&ConvoluteMitchell>;
            break;
        case SAMPLEMODE_LANCZOS3:
            applyFunction = ApplyConvolutionOne8BitUInt<&ConvoluteLanczos3>;
            break;
        default:
            rwASSERTM(0, ("Unknown sampling mode"));
            break;
        }

        // An unknown sample mode calls NULL, as in the binary.
        applyFunction(in, out, mSampleMode, mSampleWrapMode, blendWithDest);
        return 0;
    }
    else if (formatDepth == 32)
    {
        ApplyFunction applyFunction = NULL;

        // The 8888 formats, filtered as A8R8G8B8 (the channels of the other layouts are filtered alike,
        // in their own order).
        switch (mSampleMode)
        {
        case SAMPLEMODE_POINT:
            applyFunction = ApplySampleModePoint<rw::math::fpu::Vector4Template<unsigned char> >;
            break;
        case SAMPLEMODE_BILINEAR:
            applyFunction = ApplySampleModeBilinearFour8BitUInt;
            break;
        case SAMPLEMODE_BOX:
            applyFunction = ApplyConvolutionFour8BitUInt<&ConvoluteBox>;
            break;
        case SAMPLEMODE_TRIANGLE:
            applyFunction = ApplyConvolutionFour8BitUInt<&ConvoluteTriangle>;
            break;
        case SAMPLEMODE_CUBIC:
            applyFunction = ApplyConvolutionFour8BitUInt<&ConvoluteCubic>;
            break;
        case SAMPLEMODE_QUADRATIC:
            applyFunction = ApplyConvolutionFour8BitUInt<&ConvoluteQuadratic>;
            break;
        case SAMPLEMODE_BELL:
            applyFunction = ApplyConvolutionFour8BitUInt<&ConvoluteBell>;
            break;
        case SAMPLEMODE_BSPLINE:
            applyFunction = ApplyConvolutionFour8BitUInt<&ConvoluteBspline>;
            break;
        case SAMPLEMODE_MITCHELL:
            applyFunction = ApplyConvolutionFour8BitUInt<&ConvoluteMitchell>;
            break;
        case SAMPLEMODE_LANCZOS3:
            applyFunction = ApplyConvolutionFour8BitUInt<&ConvoluteLanczos3>;
            break;
        default:
            rwASSERTM(0, ("Unknown sampling mode"));
            break;
        }

        // INDEX32, also 32 bits deep, is handled above: only the 8888 formats come here. An unknown
        // sample mode calls NULL after the assert, as in the binary.

        rwASSERT(in.GetFormat() == Image::FORMAT_A8B8G8R8 ||
                 in.GetFormat() == Image::FORMAT_A8R8G8B8 ||
                 in.GetFormat() == Image::FORMAT_B8G8R8A8 ||
                 in.GetFormat() == Image::FORMAT_R8G8B8A8 ||
                 in.GetFormat() == Image::FORMAT_X8B8G8R8 ||
                 in.GetFormat() == Image::FORMAT_X8R8G8B8);
        applyFunction(in, out, mSampleMode, mSampleWrapMode, blendWithDest);
        return 0;
    }
    else if (formatDepth == 128)
    {
        ApplyFunction applyFunction = NULL;

        // The 32 bit float formats. Point sampling copies whole vectors; the bilinear and convolution
        // functions work in the A32R32G32B32F layout (the channels of A32B32G32R32F are filtered
        // alike). The convolutions round and clamp the horizontal pass to 0..255 (fsize_clamp), as in
        // the binary.
        switch (mSampleMode)
        {
        case SAMPLEMODE_POINT:
            applyFunction = ApplySampleModePoint<rw::math::vpu::Vector4>;
            break;
        case SAMPLEMODE_BILINEAR:
            applyFunction = ApplySampleModeBilinearFour32BitFloat;
            break;
        case SAMPLEMODE_BOX:
            applyFunction = ApplyConvolutionFour32BitFloat<&ConvoluteBox>;
            break;
        case SAMPLEMODE_TRIANGLE:
            applyFunction = ApplyConvolutionFour32BitFloat<&ConvoluteTriangle>;
            break;
        case SAMPLEMODE_CUBIC:
            applyFunction = ApplyConvolutionFour32BitFloat<&ConvoluteCubic>;
            break;
        case SAMPLEMODE_QUADRATIC:
            applyFunction = ApplyConvolutionFour32BitFloat<&ConvoluteQuadratic>;
            break;
        case SAMPLEMODE_BELL:
            applyFunction = ApplyConvolutionFour32BitFloat<&ConvoluteBell>;
            break;
        case SAMPLEMODE_BSPLINE:
            applyFunction = ApplyConvolutionFour32BitFloat<&ConvoluteBspline>;
            break;
        case SAMPLEMODE_MITCHELL:
            applyFunction = ApplyConvolutionFour32BitFloat<&ConvoluteMitchell>;
            break;
        case SAMPLEMODE_LANCZOS3:
            applyFunction = ApplyConvolutionFour32BitFloat<&ConvoluteLanczos3>;
            break;
        default:
            rwASSERTM(0, ("Unknown sampling mode"));
            break;
        }

        rwASSERT(in.GetFormat() == Image::FORMAT_A32B32G32R32F ||
                 in.GetFormat() == Image::FORMAT_A32R32G32B32F);
        applyFunction(in, out, mSampleMode, mSampleWrapMode, blendWithDest);
        return 0;
    }

    // No supported format has another depth.
    rwASSERTM(0, ("Invalid image format"));
    return -1;
}





/**
  \brief Gets the width of the output image.
  \return  The width.
*/
// 0x834505E0
unsigned int Resize::GetWidth() const
{
    return mWidth;
}



/**
  \brief Gets the height of the output image.
  \return  The height.
*/
// 0x834505E8
unsigned int Resize::GetHeight() const
{
    return mHeight;
}



/**
  \brief Gets the sample mode.
  \return  The sample mode.
*/
// 0x834505F0
Resize::SampleMode Resize::GetSampleMode() const
{
    return mSampleMode;
}



/**
  \brief Gets how texels outside the source are sampled.
  \return  The sample wrap mode.
*/
// 0x834505F8
Resize::SampleWrapMode Resize::GetSampleWrapMode() const
{
    return mSampleWrapMode;
}



/**
  \brief Gets the blend mode.
  \return  The blend mode.
*/
// 0x83450600
Resize::BlendMode Resize::GetBlendMode() const
{
    return mBlendMode;
}



/**
  \brief Sets the width of the output image.
  \param width  The width.
*/
// 0x83450608
void Resize::SetWidth(unsigned int width)
{
    mWidth = width;
}




/**
  \brief Sets the height of the output image.
  \param height  The height.
*/
// 0x83450610
void Resize::SetHeight(unsigned int height)
{
    mHeight = height;
}




/**
  \brief Sets the sample mode.
  \param mode  The sample mode.
*/
// 0x83450618
void Resize::SetSampleMode(Resize::SampleMode mode)
{
    mSampleMode = mode;
}




/**
  \brief Sets how texels outside the source are sampled.
  \param mode  The sample wrap mode.
*/
// 0x83450620
void Resize::SetSampleWrapMode(Resize::SampleWrapMode mode)
{
    mSampleWrapMode = mode;
}




/**
  \brief Sets the blend mode.
  \param mode  The blend mode.
*/
// 0x83450628
void Resize::SetBlendMode(Resize::BlendMode mode)
{
    mBlendMode = mode;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
