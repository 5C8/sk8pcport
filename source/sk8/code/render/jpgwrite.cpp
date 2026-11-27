// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JPEG::WriteJPEG: encodes a 32-bit ARGB (or paletted 8-bit) image as JPEG with the IJG library, into
/// memory or a file.

#include "jpeg.h"
#include "coreallocator/icoreallocator.h"
#include "rw/core/stdc/string.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/memory.h"
#include "3rdparty/jpeg/jeamem.h"
#include "3rdparty/jpeg/jpeglib.h"

namespace JPEG {

/// The JPEG output buffer of WriteJPEG (JPGDataCallback's context): the buffer, how much of it is
/// written, and whether the encoder produced more than fits.
struct tJPEGWriteBuffer
{
    bool overFlow;
    unsigned int offset;
    tImageBuffer imageBuffer;
};

/**
  \brief Converts one image row to the encoder's input format.
  \param source            The row: 32-bit A, R, G, B pixels, or 8-bit indices into source_colourtbl.
  \param dest              Receives the converted row.
  \param width             Number of pixels.
  \param dest_colourspace  Output format: JCS_UNKNOWN keeps all four bytes (A, R, G, B), JCS_GRAYSCALE
                           takes the green byte, JCS_RGB the R, G, B bytes; others write nothing.
  \param source_colourtbl  Colour table of a paletted row.
  \param source_bpp        Bits per pixel of source (32: direct colour, else paletted).
*/
// 0x82EE8030
void JPGwriteline(char *source, char *dest, int width, int dest_colourspace, ARGB *source_colourtbl, int source_bpp)
{
    switch (dest_colourspace)
    {
    case JCS_UNKNOWN:
        if (source_bpp == 32)
        {
            for (int x = 0; x < width; ++x)
            {
                dest[0] = source[0];
                dest[1] = source[1];
                dest[2] = source[2];
                dest[3] = source[3];
                source += 4;
                dest += 4;
            }
        }
        else
        {
            for (int x = 0; x < width; ++x)
            {
                dest[0] = source_colourtbl[(unsigned char)*source].a;
                dest[1] = source_colourtbl[(unsigned char)*source].r;
                dest[2] = source_colourtbl[(unsigned char)*source].g;
                dest[3] = source_colourtbl[(unsigned char)*source].b;
                ++source;
                dest += 4;
            }
        }
        break;

    case JCS_GRAYSCALE:
        if (source_bpp == 32)
        {
            for (int x = 0; x < width; ++x)
            {
#if !defined(EA_PLATFORM_XENON)
                *dest = source[1];   // PC: 32-bit pixels are B, G, R, A bytes (see JCS_RGB)
#else
                *dest = source[2];
#endif
                source += 4;
                ++dest;
            }
        }
        else
        {
            for (int x = 0; x < width; ++x)
                dest[x] = source_colourtbl[(unsigned char)source[x]].g;
        }
        break;

    case JCS_RGB:
        if (source_bpp == 32)
        {
            for (int x = 0; x < width; ++x)
            {
#if !defined(EA_PLATFORM_XENON)
                // PC: the 32-bit pixels come from A8R8G8B8 textures / pixel buffers: B, G, R, A bytes.
                dest[0] = source[2];
                dest[1] = source[1];
                dest[2] = source[0];
#else
                dest[0] = source[1];
                dest[1] = source[2];
                dest[2] = source[3];
#endif
                source += 4;
                dest += 3;
            }
        }
        else
        {
            for (int x = 0; x < width; ++x)
            {
                dest[0] = source_colourtbl[(unsigned char)*source].r;
                dest[1] = source_colourtbl[(unsigned char)*source].g;
                dest[2] = source_colourtbl[(unsigned char)*source].b;
                ++source;
                dest += 3;
            }
        }
        break;
    }
}

/**
  \brief Encoder output callback (jpeg_inmem_dest): appends the data to the tJPEGWriteBuffer, or flags an
         overflow when it does not fit.
  \param data      Encoded bytes.
  \param numbytes  Their count.
  \param userdata  The tJPEGWriteBuffer.
*/
// 0x82EE8298
void JPGDataCallback(unsigned char *data, unsigned int numbytes, void *userdata)
{
    tJPEGWriteBuffer *writeBuffer = (tJPEGWriteBuffer *)userdata;

    if (writeBuffer != NULL)
    {
        if (writeBuffer->offset + numbytes > writeBuffer->imageBuffer.size)
        {
            writeBuffer->overFlow = true;
        }
        else
        {
            rw::core::stdc::MemCopy((char *)writeBuffer->imageBuffer.buffer + writeBuffer->offset, data, numbytes);
            writeBuffer->offset += numbytes;
        }
    }
}

/**
  \brief Encodes an image as JPEG and saves it to a file.
  \param pathname   The file.
  \param imageData  The image (32-bit pixels).
  \param allocator  Allocator for the encoder and the temporary buffer.
  \param quality    JPEG quality, 0-100.
  \return           Whether the image was encoded and saved.
*/
// 0x82F0CB90
bool WriteJPEG(const char *pathname, const tImageData &imageData, EA::Allocator::ICoreAllocator &allocator, int quality)
{
    // One byte per pixel plus headers is assumed to be enough for the encoded image.
    tImageBuffer imageBuffer;
    imageBuffer.size = imageData.width * imageData.height + 1024;
    imageBuffer.buffer = new ("JPEG temp buffer", 0, &allocator) char[imageBuffer.size];

    if (!WriteJPEG(imageData, allocator, quality, imageBuffer, false))
    {
        delete[] (char *)imageBuffer.buffer;
        return false;
    }

    const bool saved = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncSave(
        pathname, imageBuffer.buffer, imageBuffer.size, xcore::FileLoader::kSaveMode_Overwrite);
    delete[] (char *)imageBuffer.buffer;
    return saved;
}

/**
  \brief Encodes an image as JPEG (RGB, the given quality) into memory.
  \param imageData    The image (32-bit pixels).
  \param allocator    Allocator for the encoder and the buffers.
  \param quality      JPEG quality, 0-100.
  \param imageBuffer  With bAllocate: receives a new buffer of the encoded image. Without: a buffer and its
                      capacity to encode into; its size becomes the encoded size.
  \param bAllocate    Whether to allocate the output buffer.
  \return             false when imageBuffer has no buffer (bAllocate false) or the encoded image does not
                      fit, else true.
*/
// 0x82EF8A98
bool WriteJPEG(const tImageData &imageData, EA::Allocator::ICoreAllocator &allocator, int quality, tImageBuffer &imageBuffer, bool bAllocate)
{
    tJPEGWriteBuffer writeBuffer;
    JSAMPROW row_pointer[1];
    struct jpeg_compress_struct cinfo;
    struct jpeg_error_mgr jerr;

    if (bAllocate)
    {
        // One byte per pixel plus headers is assumed to be enough for the encoded image.
        writeBuffer.imageBuffer.size = imageData.width * imageData.height + 1024;
        writeBuffer.imageBuffer.buffer = new ("JPEG work buffer", 0, &allocator) char[writeBuffer.imageBuffer.size];
    }
    else
    {
        if (imageBuffer.size == 0 || imageBuffer.buffer == NULL)
            return false;
        writeBuffer.imageBuffer.size = imageBuffer.size;
        writeBuffer.imageBuffer.buffer = imageBuffer.buffer;
    }

    writeBuffer.overFlow = false;
    writeBuffer.offset = 0;
    EAJPEGSetAllocator(&allocator);

    const int width = imageData.width;
    const int height = imageData.height;

    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_compress(&cinfo);
    jpeg_inmem_dest(&cinfo, JPGDataCallback, &writeBuffer);

    cinfo.image_width = width;
    cinfo.image_height = height;
    cinfo.input_components = 3;
    cinfo.in_color_space = JCS_RGB;
    jpeg_set_defaults(&cinfo);
    jpeg_set_quality(&cinfo, quality, TRUE);
    cinfo.density_unit = 0;     // no unit: X_density:Y_density is the pixel aspect ratio, 1:1
    cinfo.X_density = 1;
    cinfo.Y_density = 1;
    jpeg_start_compress(&cinfo, TRUE);

    char *lineBuffer = new ("JPEG temp line buffer", 0, &allocator) char[imageData.rowpitch];
    if (lineBuffer != NULL)
    {
        for (int y = 0; y < (int)cinfo.image_height; ++y)
        {
            JPGwriteline((char *)imageData.data + imageData.rowpitch * y, lineBuffer, width, JCS_RGB, NULL, imageData.bpp);
            row_pointer[0] = (JSAMPROW)lineBuffer;
            jpeg_write_scanlines(&cinfo, row_pointer, 1);
        }

        delete[] lineBuffer;
    }

    jpeg_finish_compress(&cinfo);
    jpeg_destroy_compress(&cinfo);

    if (writeBuffer.overFlow)
    {
        if (bAllocate)
            delete[] (char *)writeBuffer.imageBuffer.buffer;
        return false;
    }

    imageBuffer.size = writeBuffer.offset;
    if (bAllocate)
    {
        imageBuffer.buffer = new ("JPEG image", 1, &allocator) char[imageBuffer.size];
        rw::core::stdc::MemCopy(imageBuffer.buffer, writeBuffer.imageBuffer.buffer, imageBuffer.size);
        delete[] (char *)writeBuffer.imageBuffer.buffer;
    }

    return true;
}

} // namespace JPEG
