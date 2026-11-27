// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Screenshots: the back buffer (or the downsampled screen) saved as a TGA or JPG file, and TGA files read as textures.
#include "screenshot.h"

#include "jpeg.h"
#include "renderman.h"
#include "renderengine/pixelbuffer.h"
#include "tga/tga.h"
#include "renderengine/texture2d.h"
#include "renderengine/texturehelper.h"
#include "rw/core/stdc/string.h"
#include "scaffold/singletons/thexallocator.h"
#include "scaffold/util/fixfilepath.h"
#include "source/helpers/target/xbox2/rwgtexturehelper.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"

#include <stdio.h>
#include <string.h>

typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > TheFileLoader;

static cVarIntRef kScreenShotJegQuality("Render", "kScreenShotJegQuality", "Screen Shot JPEG Quality", 80, 0, 100, NULL);

namespace Sk8 {
namespace Render {

/// TGA image type of uncompressed true-colour images.
enum { kTgaImageTypeTrueColour = 2 };
/// TGA descriptor: 8 alpha bits, rows stored top to bottom.
enum { kTgaDescriptorTopLeft32 = 0x28 };

/**
  \brief Writes an uncompressed true-colour TGA file.
  \param file_name  The file (FixFopenPath makes the full path).
  \param width      The width in pixels.
  \param height     The height in pixels.
  \param rowpitch   The bytes per row of pBits.
  \param bpp        The bits per pixel.
  \param pBits      The pixels (BGRA bytes for 32 bits), top row first.
  \return           Whether the file could be opened.
*/
// 0x82EE7F08
#line 56
static bool TGA_Write(const char *file_name, int width, int height, int rowpitch, int bpp, void *pBits)
{
    sTgaHeader tgaHeader;
    rw::core::stdc::MemClear(&tgaHeader, sizeof(tgaHeader));
    tgaHeader.mImageIDLength = 0;
    tgaHeader.mImageType = kTgaImageTypeTrueColour;
    // Little-endian 16-bit sizes, each written as one byte-swapped halfword.
    *reinterpret_cast<unsigned short *>(tgaHeader.mWidth) = (unsigned short)((width << 8) | ((width >> 8) & 0xFF));
    *reinterpret_cast<unsigned short *>(tgaHeader.mHeight) = (unsigned short)((height << 8) | ((height >> 8) & 0xFF));
    tgaHeader.mPixelDepth = (unsigned char)bpp;
    tgaHeader.mDescriptor = kTgaDescriptorTopLeft32;

    char szFileName[320];
    FixFopenPath(file_name, szFileName);
    FILE *file = fopen(szFileName, "wb");
    if (file == NULL)
    {
        return false;
    }

    fwrite(&tgaHeader, sizeof(tgaHeader), 1, file);
    fwrite(pBits, rowpitch, height, file);
    fclose(file);
    return true;
}

/**
  \brief Reads a TGA file into a texture.
  \param image_name      The file name.
  \param directory_name  Its directory (the two together under 128 characters).
  \param ppTexture       Receives the texture, NULL on failure.
  \return                Whether the file was read.
*/
// 0x82F0CA48
#line 97
bool TextureRead(const char *image_name, const char *directory_name, renderengine::Texture **ppTexture)
{
    char file_name[128];

    *ppTexture = NULL;

    // The file name buffer holds 128 characters.
    XCORE_ASSERT(strlen(directory_name)+strlen(image_name) < 128);
    sprintf(file_name, "%s%s", directory_name, image_name);

    renderengine::Texture2D *texture = TgaFile_ToTexture2D(&TheFileLoader::Get(), file_name, NULL);
    if (texture == NULL)
    {
        return false;
    }

    *ppTexture = texture;
    return true;
}

/**
  \brief Saves the screen: the back buffer for a full-screen shot, the downsampled screen texture of post FX
         otherwise; as a TGA (pixels byte-swapped to BGRA) or as a JPG of quality kScreenShotJegQuality.
  \param file_name     The file.
  \param image_format  TGA or JPG.
  \param eLevel        Full screen or a downsampled shot.
*/
// 0x82F1CE70
#line 120
void ScreenShotPlatform(const char *file_name, eSaveImageFormat image_format, ENUM_SCREENSHOT_LEVEL eLevel)
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render);

    renderengine::PixelBuffer::Parameters pixel_buffer_parameters;
    renderengine::Device::GetBackBuffer()->GetParameters(pixel_buffer_parameters);

    rw::Resource buffer_resource;
    unsigned int width;
    unsigned int height;

    if (eLevel == ENUM_SCREENSHOT_LEVEL_FULLSCREEN)
    {
        renderengine::Device::GetBackBuffer()->GetParameters(pixel_buffer_parameters);
        renderengine::PixelBufferHelper *pBackBuffer = static_cast<renderengine::PixelBufferHelper *>(renderengine::Device::GetBackBuffer());
        const unsigned int bufferSize = pBackBuffer->GetLinearBufferSize();
        rw::ResourceDescriptor resDesc(rw::MemoryResourceDescriptor(bufferSize, 16));
        buffer_resource = allocator.Allocate(resDesc, __FUNCTION__);
#line 176
        bool bExtracted = pBackBuffer->Extract(buffer_resource.GetMemoryResource(), bufferSize);
        XCORE_ASSERT(bExtracted);
        width = pixel_buffer_parameters.width;
        height = pixel_buffer_parameters.height;
    }
    else
    {
        renderengine::TextureHelper *pTexture = static_cast<renderengine::TextureHelper *>(RenderMan::Get()->GetPostFX().GetDownSampledScreenTexture());
#line 186
        XCORE_ASSERT(pTexture);
        const unsigned int bufferSize = pTexture->GetLinearBufferSize(0);
        rw::ResourceDescriptor resDesc(rw::MemoryResourceDescriptor(bufferSize, 16));
        buffer_resource = allocator.Allocate(resDesc, __FUNCTION__);
#line 198
        bool bExtracted = pTexture->Extract(buffer_resource.GetMemoryResource(), bufferSize, 0, 0);
        XCORE_ASSERT(bExtracted);
        width = pTexture->GetWidth();
        height = pTexture->GetHeight();
    }

    void *pBits = buffer_resource.GetMemoryResource();
    if (pBits != NULL)
    {
#line 220
        XCORE_ASSERT_MSG(!(pixel_buffer_parameters.format != renderengine::PIXELFORMAT_LIN_A8R8G8B8 && pixel_buffer_parameters.format != renderengine::PIXELFORMAT_A8R8G8B8), "screen capture does not support pixel buffer format %d\n", pixel_buffer_parameters.format);

        unsigned int *pixel = static_cast<unsigned int *>(pBits);
        unsigned int numPixels = (width * 4 * height) / sizeof(unsigned int);

        switch (image_format)
        {
        case eSaveImageFormat_TGA:
            // ARGB as the GPU stores it (big-endian words) to the BGRA bytes TGA wants.
            while (numPixels != 0)
            {
                --numPixels;
                const unsigned int argb = *pixel;
                *pixel = (argb >> 24) | ((argb >> 8) & 0xFF00) | ((argb << 8) & 0xFF0000) | (argb << 24);
                ++pixel;
            }

            TGA_Write(file_name, width, height, width * 4, 32, pBits);
            break;

        case eSaveImageFormat_JPG:
        {
            JPEG::tImageData writeImage;
            writeImage.width = width;
            writeImage.height = height;
            writeImage.rowpitch = width * 4;
            writeImage.bpp = 32;
            writeImage.data = pBits;
            JPEG::WriteJPEG(file_name, writeImage, TheXAllocator::Get().GetCoreAllocator(kMemCategory_Render), (int)kScreenShotJegQuality);
            break;
        }

        default:
#line 262
            XCORE_ASSERT_MSG(false, "unsupported image format %d\n", image_format);
            break;
        }
    }

    if (buffer_resource)
    {
        allocator.Free(buffer_resource);
    }
}

/**
  \brief Takes a screenshot: directory_name + image_name, as a JPG when the extension is ".jpg", else as a TGA.
  \param image_name      The file name.
  \param directory_name  Its directory (the two together under 128 characters).
  \param eLevel          Full screen or a downsampled shot.
*/
// 0x82F1D3C0
#line 425
void ScreenShot(const char *image_name, const char *directory_name, ENUM_SCREENSHOT_LEVEL eLevel)
{
    char file_name[128];

    // The file name buffer holds 128 characters.
    XCORE_ASSERT(strlen(directory_name)+strlen(image_name) < 128);
    sprintf(file_name, "%s%s", directory_name, image_name);

    eSaveImageFormat image_format = eSaveImageFormat_TGA;
    XCORE_SPAM("Writing screenshot to %s\n", file_name);

    const char *extension = strstr(file_name, ".");
    if (extension != NULL && xcore::stricmp(extension, ".tga") != 0)
    {
        // Any extension but ".jpg" stays TGA.
        if (xcore::stricmp(extension, ".jpg") == 0)
        {
            image_format = eSaveImageFormat_JPG;
        }
    }

    ScreenShotPlatform(file_name, image_format, eLevel);
}

} // namespace Render
} // namespace Sk8
