// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JPEG::ReadJPEG: decodes a JPEG file or memory image with the IJG library into 32-bit ARGB pixels.

#include "jpeg.h"
#include "coreallocator/icoreallocator.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/memory.h"
#include "3rdparty/jpeg/jeamem.h"
#include "3rdparty/jpeg/jpeglib.h"

namespace JPEG {

/**
  \brief Converts one decoded scan line to ARGB pixels (alpha 0xFF).
  \param source       The scan line, three bytes (R, G, B) per pixel.
  \param dest         Receives four bytes (A, R, G, B) per pixel.
  \param width        Number of pixels.
  \param channels     Components per pixel of source (unused; what the caller passes is not in the binary,
                      which inlined the call).
  \param colourspace  Colour space of the scan line; only JCS_RGB is supported.
*/
// 0x82EE8350
static void JPGreadline(char *source, char *dest, int width, int channels, int colourspace)
{
    switch (colourspace)
    {
    case JCS_RGB:
        for (int x = 0; x < width; ++x)
        {
#if !defined(EA_PLATFORM_XENON)
            // PC: A8R8G8B8 textures are B, G, R, A bytes in memory (the console's big-endian word
            // 0xAARRGGBB is A, R, G, B): the pixels are memcpy'd into such textures.
            dest[0] = source[2];
            dest[1] = source[1];
            dest[2] = source[0];
            dest[3] = (char)0xFF;
#else
            dest[0] = (char)0xFF;
            dest[2] = source[1];
            dest[1] = source[0];
            dest[3] = source[2];
#endif
            source += 3;
            dest += 4;
        }
        break;

    default:
        // The binary's assert passes line 42.
#line 42
        XCORE_ASSERT_MSG(false, "Only RGB Jpegs are supported");
        break;
    }
}

/**
  \brief Loads a JPEG file and decodes it (see the memory overload).
  \param pathname   The file.
  \param imageData  Receives the image.
  \param allocator  Allocator for the file data and the pixels.
  \param bAllocate  Whether to allocate the pixels (else imageData must already describe a buffer of the
                    image's size).
  \return           Whether the image was loaded and decoded.
*/
// 0x82F0CCA8
bool ReadJPEG(const char *pathname, tImageData &imageData, EA::Allocator::ICoreAllocator &allocator, bool bAllocate)
{
    unsigned int srcImageDataSize = 0;
    const char *srcImageData = (const char *)SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncLoad(
        pathname, &srcImageDataSize, 0, 16, &allocator);
    if (srcImageData == NULL)
        return false;

    const bool result = ReadJPEG(srcImageData, srcImageDataSize, imageData, allocator, bAllocate);
    delete[] srcImageData;
    return result;
}

/**
  \brief Decodes a JPEG image in memory into 32-bit ARGB pixels.
  \param srcImageData      The JPEG data.
  \param srcImageDataSize  Its size in bytes.
  \param imageData         Receives the image: with bAllocate, its size, pitch, 32 bpp and a new pixel
                           buffer; without, it must already be a 32 bpp image of the JPEG's size.
  \param allocator         Allocator for the decoder and the pixels.
  \param bAllocate         Whether to allocate the pixels.
  \return                  false when imageData does not fit the image (bAllocate false), else true.
*/
// 0x82EE8428
bool ReadJPEG(const char *srcImageData, unsigned int srcImageDataSize, tImageData &imageData, EA::Allocator::ICoreAllocator &allocator, bool bAllocate)
{
    struct jpeg_decompress_struct cinfo;
    struct jpeg_error_mgr jerr;

    EAJPEGSetAllocator(&allocator);
    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_decompress(&cinfo);
    jpeg_inmem_src(&cinfo, (JOCTET *)srcImageData, srcImageDataSize);
    jpeg_read_header(&cinfo, TRUE);
    cinfo.out_color_space = JCS_RGB;
    jpeg_start_decompress(&cinfo);

    const int width = cinfo.output_width;
    const int height = cinfo.output_height;
    const int rowpitch = width * 4;
    const int row_stride = cinfo.output_width * cinfo.output_components;

    if (bAllocate)
    {
        void *data = new ("JPEG Read Image Buffer", 1, &allocator) char[rowpitch * height];
        imageData.width = width;
        imageData.height = height;
        imageData.rowpitch = rowpitch;
        imageData.data = data;
        imageData.bpp = 32;
    }
    else
    {
        const bool imageFits = imageData.bpp == 32 && imageData.width == width && imageData.height == height
                            && imageData.rowpitch == rowpitch && imageData.data != NULL;
        if (!imageFits)
            return false;
    }

    char *dest = (char *)imageData.data;
    JSAMPARRAY buffer = (*cinfo.mem->alloc_sarray)((j_common_ptr)&cinfo, JPOOL_IMAGE, row_stride, 1);

    for (int y = 0; y < (int)cinfo.output_height; ++y)
    {
        jpeg_read_scanlines(&cinfo, buffer, 1);
        if (y < height)
        {
            JPGreadline((char *)buffer[0], dest, width, cinfo.output_components, cinfo.out_color_space);
            dest += rowpitch;
        }
    }

    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
    return true;
}

} // namespace JPEG
