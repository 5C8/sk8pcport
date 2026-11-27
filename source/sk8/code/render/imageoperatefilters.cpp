// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render image filters: format conversion and fixed-setting wrappers around the imageoperate
/// filters (crop, grey, blend, drop shadow, outline, resize, blur, gamma, contrast, clear, flip,
/// shrink, rotate, mipmaps), each writing its result into a new output image.

#include "imageoperatefilters.h"

#include <string.h>

#include "eabase/eabase.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/resource/resourceallocatorregistry.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/blend.h"
#include "rw/graphics/imageoperate/blur.h"
#include "rw/graphics/imageoperate/clear.h"
#include "rw/graphics/imageoperate/contrast.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/crop.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/dropshadow.h"
#include "rw/graphics/imageoperate/flip.h"
#include "rw/graphics/imageoperate/gamma.h"
#include "rw/graphics/imageoperate/grey.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/mipmapscreate.h"
#include "rw/graphics/imageoperate/outline.h"
#include "rw/graphics/imageoperate/resize.h"
#include "rw/graphics/imageoperate/rotate.h"
#include "rw/graphics/imageoperate/shrink.h"

namespace Sk8 {
namespace Render {

using rw::graphics::imageoperate::Image;

/** \brief Constructs the timer with all counts 0. */
// 0x82EEBCD8
Timer::Timer() : start(0), stop(0), accumulated(0) {}
// 0x82EEBCF8: Start, 0x82EEBD00: Stop (empty: the timing was compiled out).
void Timer::Start() {}
void Timer::Stop() {}

// 0x82EEBD08
void Timer::Write(const char * /* string */) {}

/**
  \brief Converts an image into a new image of another format (same size and levels; palettized
         formats get an A8R8G8B8 palette of 16 or 256 entries), through a Convert whose memory comes
         from the default allocator.
  \param image     The image to convert.
  \param outImage  Receives the converted image (its buffers are created here).
  \param format    The new format.
  \return          True when the conversion succeeded.
*/
// 0x82F10680
bool ConvertImageFormat(rw::graphics::imageoperate::Image *image, rw::graphics::imageoperate::Image &outImage,
                        rw::graphics::imageoperate::Image::Format format)
{
    Image::Descriptor imageDesc;
    rw::ResourceDescriptor desc;
    rw::Resource resource;

    imageDesc = image->GetImageDescriptor();
    imageDesc.SetFormat(format);
    if (format == Image::FORMAT_P4)
    {
        imageDesc.SetPaletteFormat(Image::FORMAT_A8R8G8B8);
        imageDesc.SetNumPaletteEntries(16);
    }
    else if (format == Image::FORMAT_P8)
    {
        imageDesc.SetPaletteFormat(Image::FORMAT_A8R8G8B8);
        imageDesc.SetNumPaletteEntries(256);
    }
    if (!rw::graphics::imageoperate::ImageFormatInfo::IsIndexed(format))
    {
        imageDesc.SetPaletteFormat(Image::FORMAT_NA);
    }
    imageDesc.SetPitch(rw::graphics::imageoperate::ImageFormatInfo::GetPitch(format, imageDesc.GetWidth(), 0));

    outImage.SetImageDescriptor(imageDesc);
    Image::CreateBuffers(outImage, NULL);

    desc = rw::graphics::imageoperate::Convert::GetResourceDescriptor(outImage, *image);
    resource = rw::ResourceAllocatorRegistry::GetDefaultAllocator().Allocate(desc, "imageoperate");
    rw::graphics::imageoperate::Convert *convert = rw::graphics::imageoperate::Convert::Initialize(resource, outImage,
                                                                                                    *image);
    const int result = convert->Apply();
    convert->Release();
    rw::ResourceAllocatorRegistry::GetDefaultAllocator().Free(resource);

    return result >= 0;
}

/**
  \brief Crops the top left quarter of the first source image.
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result (its buffers are created here, as in every filter below).
*/
// 0x82EFEF18
void ApplyCropFilter_25(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                        rw::graphics::imageoperate::Image &outImage)
{
    rwASSERT(numSrcImages >= 1);
    Image::Descriptor outImageDescriptor;
    rw::graphics::imageoperate::Crop crop;

    crop.SetWidth(srcImages[0].GetWidth() >> 1);
    crop.SetHeight(srcImages[0].GetHeight() >> 1);
    crop.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    crop.Apply(outImage, srcImages[0]);
}

/**
  \brief Crops a region four times the size of the first source image, mirrored outside it.
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EFF058
void ApplyCropFilter_Mirror(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                            rw::graphics::imageoperate::Image &outImage)


{
    rwASSERT(numSrcImages >= 1);
    Image::Descriptor outImageDescriptor;
    rw::graphics::imageoperate::Crop crop;

    crop.SetWidth(4 * srcImages[0].GetWidth());
    crop.SetHeight(4 * srcImages[0].GetHeight());
    crop.SetXMode(rw::graphics::imageoperate::Crop::CROPMODE_MIRROR);
    crop.SetYMode(rw::graphics::imageoperate::Crop::CROPMODE_MIRROR);
    crop.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    crop.Apply(outImage, srcImages[0]);
}

/**
  \brief Crops a region four times the size of the first source image, wrapped around outside it.
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EFF1A8
void ApplyCropFilter_Wrap(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                          rw::graphics::imageoperate::Image &outImage)


{
    rwASSERT(numSrcImages >= 1);
    Image::Descriptor outImageDescriptor;
    rw::graphics::imageoperate::Crop crop;

    crop.SetWidth(4 * srcImages[0].GetWidth());
    crop.SetHeight(4 * srcImages[0].GetHeight());
    crop.SetXMode(rw::graphics::imageoperate::Crop::CROPMODE_WRAP);
    crop.SetYMode(rw::graphics::imageoperate::Crop::CROPMODE_WRAP);
    crop.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    crop.Apply(outImage, srcImages[0]);
}

/**
  \brief Crops a region four times the size of the first source image, edges clamped outside it.
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EFF2F8
void ApplyCropFilter_Clamp(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                           rw::graphics::imageoperate::Image &outImage)


{
    rwASSERT(numSrcImages >= 1);
    Image::Descriptor outImageDescriptor;
    rw::graphics::imageoperate::Crop crop;

    crop.SetWidth(4 * srcImages[0].GetWidth());
    crop.SetHeight(4 * srcImages[0].GetHeight());
    crop.SetXMode(rw::graphics::imageoperate::Crop::CROPMODE_CLAMP);
    crop.SetYMode(rw::graphics::imageoperate::Crop::CROPMODE_CLAMP);
    crop.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    crop.Apply(outImage, srcImages[0]);
}

/**
  \brief Crops a region four times the size of the first source image, filled outside it.
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EFF448
void ApplyCropFilter_Fill(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                          rw::graphics::imageoperate::Image &outImage)


{
    rwASSERT(numSrcImages >= 1);
    Image::Descriptor outImageDescriptor;
    rw::graphics::imageoperate::Crop crop;

    crop.SetWidth(4 * srcImages[0].GetWidth());
    crop.SetHeight(4 * srcImages[0].GetHeight());
    crop.SetXMode(rw::graphics::imageoperate::Crop::CROPMODE_FILL);
    crop.SetYMode(rw::graphics::imageoperate::Crop::CROPMODE_FILL);
    crop.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    crop.Apply(outImage, srcImages[0]);
}

/**
  \brief Copies the first source image and turns the copy grey.
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EEBD10
void ApplyGreyFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                     rw::graphics::imageoperate::Image &outImage)


{
    rwASSERT(numSrcImages >= 1);
    rw::graphics::imageoperate::Grey grey;
    const Image &image = srcImages[0];

    outImage.SetImageDescriptor(image.GetImageDescriptor());
    Image::CreateBuffers(outImage, NULL);
    const unsigned int size = image.GetPixelBufferSize();

    RwMemcpy(outImage.GetPixelBuffer(), image.GetPixelBuffer(), size);
    grey.Apply(outImage);
}

/**
  \brief Copies the first source image and composites the second one over it at (75, 50).
  \param srcImages     The source images: base and detail.
  \param numSrcImages  The number of source images (at least 2).
  \param outImage      Receives the result.
*/
// 0x82F10940
void ApplyBlendFilter_Composite(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                                rw::graphics::imageoperate::Image &outImage)
{
    rwASSERT(numSrcImages >= 2);
    const Image &baseImage = srcImages[0];

    outImage.SetImageDescriptor(baseImage.GetImageDescriptor());
    Image::CreateBuffers(outImage, NULL);
    const unsigned int size = baseImage.GetPixelBufferSize();




    RwMemcpy(outImage.GetPixelBuffer(), baseImage.GetPixelBuffer(), size);

    rw::graphics::imageoperate::Blend blend;
    blend.SetX(75);
    blend.SetY(50);
    blend.SetDetailImage(srcImages[1]);
    blend.SetBlendMode(rw::graphics::imageoperate::Blend::BLENDMODE_COMPOSITE);

    // The blend's memory pool, from the default allocator when it needs one.
    rw::ResourceDescriptor memPoolDesc;
    rw::Resource memPoolResource;
    blend.GetMemoryPoolDescriptor(&memPoolDesc, baseImage);
    if (memPoolDesc.GetMemoryResourceDescriptor().GetSize() != 0)
    {
        memPoolResource = rw::ResourceAllocatorRegistry::GetDefaultAllocator().Allocate(memPoolDesc, "imageoperate");
    }

    blend.Apply(outImage, memPoolResource);
    if (memPoolDesc.GetMemoryResourceDescriptor().GetSize() != 0)
    {
        rw::ResourceAllocatorRegistry::GetDefaultAllocator().Free(memPoolResource);
    }
}

/**
  \brief Draws the second source image with a drop shadow (blue, 80% opaque, angle 120, distance 5,
         spread 0.1, size 3).
  \param srcImages     The source images (the second one is used).
  \param numSrcImages  The number of source images (at least 2).
  \param outImage      Receives the result.
*/
// 0x82F10BE8
void ApplyDropShadowFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                           rw::graphics::imageoperate::Image &outImage)




{
    rwASSERT(numSrcImages >= 2);
    Image::Descriptor outImageDescriptor;
    const Image &image = srcImages[1];
    rw::graphics::imageoperate::DropShadow dropShadow;

    dropShadow.SetShadowColor(rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255>(255, 0, 0, 255));
    dropShadow.SetOpacity(0.8f);
    dropShadow.SetAngle(120.0f);
    dropShadow.SetDistance(5.0f);
    dropShadow.SetSpread(0.1f);
    dropShadow.SetSize(3);
    dropShadow.GetOutputImageDescriptor(&outImageDescriptor, image);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);

    rw::ResourceDescriptor memPoolDesc;
    rw::Resource memPoolResource;
    dropShadow.GetMemoryPoolDescriptor(&memPoolDesc, image);
    if (memPoolDesc.GetMemoryResourceDescriptor().GetSize() != 0)
    {
        memPoolResource = rw::ResourceAllocatorRegistry::GetDefaultAllocator().Allocate(memPoolDesc, "imageoperate");
    }

    dropShadow.Apply(outImage, image, memPoolResource);
    if (memPoolDesc.GetMemoryResourceDescriptor().GetSize() != 0)
    {
        rw::ResourceAllocatorRegistry::GetDefaultAllocator().Free(memPoolResource);
    }
}

/**
  \brief Draws the second source image with a red outline 2 pixels thick.
  \param srcImages     The source images (the second one is used).
  \param numSrcImages  The number of source images (at least 2).
  \param outImage      Receives the result.
*/
// 0x82EFF598
void ApplyOutlineFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                        rw::graphics::imageoperate::Image &outImage)







{
    rwASSERT(numSrcImages >= 2);
    Image::Descriptor outImageDescriptor;
    const Image &image = srcImages[1];
    rw::graphics::imageoperate::Outline outline;

    outline.SetOutlineColor(rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255>(255, 255, 0, 0));
    outline.SetThickness(2);
    outline.GetOutputImageDescriptor(&outImageDescriptor, image);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    outline.Apply(outImage, image);
}

/**
  \brief Copies the first source image and composites the second one, converted to A8R8G8B8, over
         its top left corner.
  \param srcImages     The source images: base and detail.
  \param numSrcImages  The number of source images (at least 2).
  \param outImage      Receives the result.
*/
// 0x82F10E60
void ApplyBlendFilter_ConvertDetail(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                                    rw::graphics::imageoperate::Image &outImage)




{
    rwASSERT(numSrcImages >= 2);
    Image detailImage;
    ConvertImageFormat(&srcImages[1], detailImage, Image::FORMAT_A8R8G8B8);

    const Image &baseImage = srcImages[0];
    outImage.SetImageDescriptor(baseImage.GetImageDescriptor());
    Image::CreateBuffers(outImage, NULL);
    const unsigned int size = baseImage.GetPixelBufferSize();





    RwMemcpy(outImage.GetPixelBuffer(), baseImage.GetPixelBuffer(), size);

    rw::graphics::imageoperate::Blend blend;
    blend.SetX(0);
    blend.SetY(0);
    blend.SetDetailImage(detailImage);
    blend.SetBlendMode(rw::graphics::imageoperate::Blend::BLENDMODE_COMPOSITE);

    rw::ResourceDescriptor memPoolDesc;
    rw::Resource memPoolResource;
    blend.GetMemoryPoolDescriptor(&memPoolDesc, baseImage);
    if (memPoolDesc.GetMemoryResourceDescriptor().GetSize() != 0)
    {
        memPoolResource = rw::ResourceAllocatorRegistry::GetDefaultAllocator().Allocate(memPoolDesc, "imageoperate");
    }

    blend.Apply(outImage, memPoolResource);
    if (memPoolDesc.GetMemoryResourceDescriptor().GetSize() != 0)
    {
        rw::ResourceAllocatorRegistry::GetDefaultAllocator().Free(memPoolResource);
    }

    Image::DestroyBuffers(detailImage, NULL);
}

/**
  \brief Converts the first source image to A8R8G8B8 and composites the second one over its top
         left corner.
  \param srcImages     The source images: base and detail.
  \param numSrcImages  The number of source images (at least 2).
  \param outImage      Receives the result.
*/
// 0x82F11140
void ApplyBlendFilter_ConvertBase(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                                  rw::graphics::imageoperate::Image &outImage)






{
    rwASSERT(numSrcImages >= 2);
    ConvertImageFormat(srcImages, outImage, Image::FORMAT_A8R8G8B8);

    rw::graphics::imageoperate::Blend blend;
    blend.SetX(0);
    blend.SetY(0);
    blend.SetDetailImage(srcImages[1]);
    blend.SetBlendMode(rw::graphics::imageoperate::Blend::BLENDMODE_COMPOSITE);

    rw::ResourceDescriptor memPoolDesc;
    rw::Resource memPoolResource;
    blend.GetMemoryPoolDescriptor(&memPoolDesc, outImage);
    if (memPoolDesc.GetMemoryResourceDescriptor().GetSize() != 0)
    {
        memPoolResource = rw::ResourceAllocatorRegistry::GetDefaultAllocator().Allocate(memPoolDesc, "imageoperate");
    }

    blend.Apply(outImage, memPoolResource);
    if (memPoolDesc.GetMemoryResourceDescriptor().GetSize() != 0)
    {
        rw::ResourceAllocatorRegistry::GetDefaultAllocator().Free(memPoolResource);
    }
}

/**
  \brief Converts both source images to A8R8G8B8 and composites the second over the first at
         (iX, iY).
  \param srcImages     The source images: base and detail.
  \param numSrcImages  The number of source images (at least 2).
  \param outImage      Receives the result.
  \param iX            The detail image's left edge in the base image.
  \param iY            The detail image's top edge in the base image.
*/
// 0x82F11348
void ApplyBlendFilter_ConvertBaseDetail(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                                        rw::graphics::imageoperate::Image &outImage, unsigned int iX, unsigned int iY)








{
    rwASSERT(numSrcImages >= 2);
    Image detailImage;
    ConvertImageFormat(srcImages, outImage, Image::FORMAT_A8R8G8B8);
    ConvertImageFormat(&srcImages[1], detailImage, Image::FORMAT_A8R8G8B8);

    rw::graphics::imageoperate::Blend blend;
    blend.SetX(iX);
    blend.SetY(iY);
    blend.SetDetailImage(detailImage);
    blend.SetBlendMode(rw::graphics::imageoperate::Blend::BLENDMODE_COMPOSITE);

    rw::ResourceDescriptor memPoolDesc;
    rw::Resource memPoolResource;
    blend.GetMemoryPoolDescriptor(&memPoolDesc, outImage);
    if (memPoolDesc.GetMemoryResourceDescriptor().GetSize() != 0)
    {
        memPoolResource = rw::ResourceAllocatorRegistry::GetDefaultAllocator().Allocate(memPoolDesc, "imageoperate");
    }

    blend.Apply(outImage, memPoolResource);
    if (memPoolDesc.GetMemoryResourceDescriptor().GetSize() != 0)
    {
        rw::ResourceAllocatorRegistry::GetDefaultAllocator().Free(memPoolResource);
    }

    Image::DestroyBuffers(detailImage, NULL);
}

/**
  \brief Resizes the first source image bilinearly to the size the output image already has.
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result (its descriptor gives the size).
*/
// 0x82EFF6B8
void ApplyResizeFilter_Bilinear(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                                rw::graphics::imageoperate::Image &outImage)












{
    rwASSERT(numSrcImages >= 1);
    Image::Descriptor outImageDescriptor;
    rw::graphics::imageoperate::Resize resize;

    resize.SetWidth(outImage.GetWidth());
    resize.SetHeight(outImage.GetHeight());
    resize.SetSampleMode(rw::graphics::imageoperate::Resize::SAMPLEMODE_BILINEAR);
    resize.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    resize.Apply(outImage, srcImages[0]);
}

/**
  \brief Resizes the first source image by point sampling to 4/3 of its width and 3/4 of its height.
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EFF808
void ApplyResizeFilter_Point(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                             rw::graphics::imageoperate::Image &outImage)



{
    rwASSERT(numSrcImages >= 1);
    Image::Descriptor outImageDescriptor;
    rw::graphics::imageoperate::Resize resize;

    resize.SetWidth(4 * srcImages[0].GetWidth() / 3);
    resize.SetHeight(3 * srcImages[0].GetHeight() / 4);
    resize.SetSampleMode(rw::graphics::imageoperate::Resize::SAMPLEMODE_POINT);
    resize.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    resize.Apply(outImage, srcImages[0]);
}

/**
  \brief Blurs the first source image with a separated 5 tap Gaussian (1 x 5, then 5 x 1 through
         a temporary image).
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EEBE60
void ApplyBlurFilter_Gauss1x5x5x1(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                                  rw::graphics::imageoperate::Image &outImage)








































{
    rwASSERT(numSrcImages >= 1);
    float kernel[5];
    Image::Descriptor outImageDescriptor;
    Image tempImage;

    rw::graphics::imageoperate::Blur::MakeSeparatedGaussianKernel1D(kernel, 5);
    rw::graphics::imageoperate::Blur blur;
    blur.SetKernel(kernel, 1, 5);
    blur.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    outImage.SetImageDescriptor(outImageDescriptor);
    tempImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    Image::CreateBuffers(tempImage, NULL);
    blur.Apply(tempImage, srcImages[0]);
    blur.SetKernel(kernel, 5, 1);
    blur.Apply(outImage, tempImage);
    Image::DestroyBuffers(tempImage, NULL);
}

/**
  \brief Sharpens the first source image (3 x 3 kernel).
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EEBFF0
void ApplyBlurFilter_Sharpen(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                             rw::graphics::imageoperate::Image &outImage)










{
    rwASSERT(numSrcImages >= 1);
    float kernel[9];
    Image::Descriptor outImageDescriptor;

    rw::graphics::imageoperate::Blur::MakeSharpenKernel3x3(kernel);
    rw::graphics::imageoperate::Blur blur;
    blur.SetKernel(kernel, 3, 3);
    blur.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    blur.Apply(outImage, srcImages[0]);
}

/**
  \brief Sharpens the first source image more strongly (3 x 3 kernel).
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EEC110
void ApplyBlurFilter_SuperSharpen(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                                  rw::graphics::imageoperate::Image &outImage)






{
    rwASSERT(numSrcImages >= 1);
    float kernel[9];
    Image::Descriptor outImageDescriptor;

    rw::graphics::imageoperate::Blur::MakeSuperSharpenKernel3x3(kernel);
    rw::graphics::imageoperate::Blur blur;
    blur.SetKernel(kernel, 3, 3);
    blur.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    blur.Apply(outImage, srcImages[0]);
}

/**
  \brief Copies the first source image and gamma corrects the copy (powers A 1, R 0.75, G 0.85,
         B 1.2).
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EEC230
void ApplyGammaFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                      rw::graphics::imageoperate::Image &outImage)






{
    rwASSERT(numSrcImages >= 1);
    const Image &image = srcImages[0];

    outImage.SetImageDescriptor(image.GetImageDescriptor());
    Image::CreateBuffers(outImage, NULL);
    const unsigned int size = image.GetPixelBufferSize();


    RwMemcpy(outImage.GetPixelBuffer(), image.GetPixelBuffer(), size);

    rw::graphics::imageoperate::Gamma gammaFilter;
    gammaFilter.SetPowerARGB(1.0f, 0.75f, 0.85f, 1.2f);
    gammaFilter.Apply(outImage);
}

/**
  \brief Copies the first source image and changes the copy's contrast (+45) and brightness (-40).
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EEC3B8
void ApplyContrastFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                         rw::graphics::imageoperate::Image &outImage)

{
    rwASSERT(numSrcImages >= 1);
    const Image &image = srcImages[0];

    outImage.SetImageDescriptor(image.GetImageDescriptor());
    Image::CreateBuffers(outImage, NULL);
    const unsigned int size = image.GetPixelBufferSize();


    RwMemcpy(outImage.GetPixelBuffer(), image.GetPixelBuffer(), size);

    rw::graphics::imageoperate::Contrast contrast;
    contrast.SetContrastLevel(45.0f);
    contrast.SetBrightnessLevel(-40.0f);
    contrast.Apply(outImage);
}

/**
  \brief Copies the first source image and clears the copy to one colour (A 255, R 30, G 60, B 220).
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EFF978
void ApplyClearFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                      rw::graphics::imageoperate::Image &outImage)

{
    rwASSERT(numSrcImages >= 1);
    const Image &image = srcImages[0];

    outImage.SetImageDescriptor(image.GetImageDescriptor());
    Image::CreateBuffers(outImage, NULL);
    const unsigned int size = image.GetPixelBufferSize();


    RwMemcpy(outImage.GetPixelBuffer(), image.GetPixelBuffer(), size);

    rw::graphics::imageoperate::Clear clear;
    clear.SetColor(rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255>(255, 30, 60, 220));
    clear.Apply(outImage);
}

/**
  \brief Copies the first source image and flips the copy horizontally and vertically.
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EEC530
void ApplyFlipFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                     rw::graphics::imageoperate::Image &outImage)

{
    rwASSERT(numSrcImages >= 1);
    const Image &image = srcImages[0];

    outImage.SetImageDescriptor(image.GetImageDescriptor());
    Image::CreateBuffers(outImage, NULL);
    const unsigned int size = image.GetPixelBufferSize();


    RwMemcpy(outImage.GetPixelBuffer(), image.GetPixelBuffer(), size);

    rw::graphics::imageoperate::Flip flip;
    flip.SetHorizontalFlip(true);
    flip.SetVerticalFlip(true);
    flip.Apply(outImage);
}

/**
  \brief Crops the first source image to its non-transparent part (found with a Shrink).
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EEC6A0
void ApplyShrinkFilter(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                       rw::graphics::imageoperate::Image &outImage)

{
    rwASSERT(numSrcImages >= 1);
    Image::Descriptor outImageDescriptor;
    rw::graphics::imageoperate::Shrink shrink;

    shrink.SetRemoveTransparent(true);
    shrink.SetRemoveUpperLeft(true);
    shrink.Apply(srcImages[0]);

    rw::graphics::imageoperate::Crop crop;
    crop.SetX(shrink.GetNewXOrigin());
    crop.SetY(shrink.GetNewYOrigin());
    crop.SetWidth(shrink.GetNewWidth());
    crop.SetHeight(shrink.GetNewHeight());
    crop.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    crop.Apply(outImage, srcImages[0]);
}

/**
  \brief Rotates the first source image by 30 degrees (bilinear) into an image whose sides are
         rounded up to powers of two.
  \param srcImages     The source images.
  \param numSrcImages  The number of source images (at least 1).
  \param outImage      Receives the result.
*/
// 0x82EEC840
void ApplyRotateFilter_30(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                          rw::graphics::imageoperate::Image &outImage)



{
    rwASSERT(numSrcImages >= 1);
    Image::Descriptor outImageDescriptor;
    rw::graphics::imageoperate::Rotate rotate;

    rotate.SetSampleMode(rw::graphics::imageoperate::Rotate::SAMPLEMODE_BILINEAR);
    rotate.SetAngleRad(0.5235988f);
    rotate.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    // Round each side up to a power of two: set every bit below the top one, then add 1.
    unsigned int widthMask = outImageDescriptor.GetWidth() - 1;
    while (((widthMask + 1) & widthMask) != 0)
        widthMask |= widthMask + 1;
    outImageDescriptor.SetWidth(widthMask + 1);
    unsigned int heightMask = outImageDescriptor.GetHeight() - 1;
    while (((heightMask + 1) & heightMask) != 0)
        heightMask |= heightMask + 1;
    outImageDescriptor.SetHeight(heightMask + 1);

    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    rotate.Apply(outImage, srcImages[0]);
}

/**
  \brief Makes the full mipmap chain of the first source image (numSrcImages at least 1).
*/
// 0x82EEC9F0
void ApplyMipmapsCreate(rw::graphics::imageoperate::Image *srcImages, int numSrcImages,
                        rw::graphics::imageoperate::Image &outImage)
{
    rwASSERT(numSrcImages >= 1);
    Image::Descriptor outImageDescriptor;
    rw::graphics::imageoperate::MipmapsCreate mipmapsCreate;

    mipmapsCreate.ChooseNumLevels(srcImages[0], 0, 0, 0, false);
    mipmapsCreate.GetOutputImageDescriptor(&outImageDescriptor, srcImages[0]);
    outImage.SetImageDescriptor(outImageDescriptor);
    Image::CreateBuffers(outImage, NULL);
    mipmapsCreate.Apply(outImage, srcImages[0]);
}

} // namespace Render
} // namespace Sk8
