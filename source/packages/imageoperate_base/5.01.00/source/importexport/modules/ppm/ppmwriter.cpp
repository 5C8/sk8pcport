// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The PPM image writer module (module ID 4): writes L8 and L16 images as portable graymaps (P5, or
/// ASCII P2) and A8R8G8B8 images as portable pixmaps (P6, or ASCII P3); the PPM encoding meta element
/// chooses binary (the default) or ASCII.
///
/// The asserts pass __LINE__: the functions sit on their lines of the original source (the PDB's), so
/// the line numbers are the ones the game passes.

#include "private_ppmcommon.h"

#include "rw/core/debug/debug.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagewriterinternals.h"
#include "rw/graphics/imageoperate/imagewriter.h"
#include "rw/graphics/imageoperate/meta.h"
#include "rw/graphics/imageoperate/ppmmeta.h"
#include "rw/graphics/imageoperate/ppmwriter.h"

#include <stdio.h>
#include <string.h>

/// Write<4> results: the image's format has no PPM form; a second frame.
enum { PPMWRITE_ERROR_FORMAT = -1500, PPMWRITE_ERROR_FRAMES = -1501 };

namespace rw {
namespace graphics {
namespace imageoperate {

namespace {

/**
  \brief Tells whether a PPM file can hold a format.
  \param format  The format.
  \return        True for A8R8G8B8, L16 and L8.
*/
// 0x83454508
bool CheckFormatForPPM(Image::Format format)

{
    switch (format)
    {
    case Image::FORMAT_A8R8G8B8:
    case Image::FORMAT_L16:
    case Image::FORMAT_L8:
        return true;
    default:
        return false;
    }
}



// 0x83454548: gets the maximum sample value the header gives: 0xFFFF for A16R16G16B16 and L16, else 255.
int GetMaxVal(Image::Format format)
{
    if ((format == Image::FORMAT_A16R16G16B16) || (format == Image::FORMAT_L16))
    {
        return 0xFFFF;
    }

    return 255;
}

} // namespace





/// \brief Opens the writer on file: a PPM file holds a single frame (framecount 1, or -1 for unknown).
// 0x83454580
template <>
int WriteOpen<4>(rw::core::filesys::IFileStream *file, int framecount, WriterHandle *handle)
{

    rwASSERTM(framecount==1||framecount==-1, ("PPM: Framecount out of range"));
    handle->SetStream(file);
    handle->SetModuleState(NULL);
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(1);
    return 0;
}

// 0x8348AE60: writes image (byte swapped to little endian meanwhile) as a PPM file; meta may give the encoding.
template <>
int Write<4>(WriterHandle &handle, Image &image, Meta *meta)

{
    if (!CheckFormatForPPM(image.GetFormat()))
    {
        return PPMWRITE_ERROR_FORMAT;
    }

    // The frame count (1 after WriteOpen) counts the frames written, so a second Write fails.
    if (handle.GetFrameCount() > 1)
    {
        return PPMWRITE_ERROR_FRAMES;
    }
    rw::core::filesys::IFileStream *file = handle.GetStream();
    bool binary = true;
    handle.SetFrameCount(handle.GetFrameCount() + 1);

    char header[4] = "P6\n";
    int width = image.GetWidth();
    int height = image.GetHeight();
    Image::Format format = image.GetFormat();

    if (meta != NULL)
    {
        MetaElementPPMEncoding *encoding =
            static_cast<MetaElementPPMEncoding *>(meta->GetMetaElement(METANAME_PPMENCODING));
        if (encoding != NULL)
        {
            binary = (encoding->encodingType == MetaElementPPMEncoding::BINARY);
        }
    }

    // The magic number: P5 / P2 for a graymap, P6 / P3 for a pixmap (binary / ASCII).
    if (binary)
    {
        header[1] = ((format == Image::FORMAT_L16) || (format == Image::FORMAT_L8)) ? '5' : '6';
    }
    else
    {
        header[1] = ((format == Image::FORMAT_L16) || (format == Image::FORMAT_L8)) ? '2' : '3';
    }
    file->Write(header, strlen(header));

    char buffer[100];
    sprintf(buffer, "%d\n", width);
    file->Write(buffer, strlen(buffer));
    sprintf(buffer, "%d\n", height);
    file->Write(buffer, strlen(buffer));
    sprintf(buffer, "%d\n", GetMaxVal(image.GetFormat()));
    file->Write(buffer, strlen(buffer));

    Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_LITTLE);
    Image::Locked lock;
    image.Lock(Image::LOCK_READ, lock, 0);

    if (binary)
    {
        unsigned char c = 0;
        unsigned char *row = static_cast<unsigned char *>(lock.pixels);
        for (int y = 0; y < height; ++y)
        {
            unsigned char *p = row;
            for (int x = 0; x < width; ++x)
            {
                switch (format)
                {
                case Image::FORMAT_L8:
                    file->Write(p, 1);
                    p += 1;
                    break;

                case Image::FORMAT_L16:
                    file->Write(p, 2);
                    p += 2;
                    break;

                case Image::FORMAT_A8R8G8B8:
                    // Red, green and blue; the alpha byte is dropped.
                    c = p[1];
                    file->Write(&c, 1);
                    c = p[2];
                    file->Write(&c, 1);
                    c = p[3];
                    file->Write(&c, 1);
                    p += 4;
                    break;

                case Image::FORMAT_A16R16G16B16:
                    // Binary bug, kept: writes two bytes at c three times instead of the channels
                    // (CheckFormatForPPM rejects the format, so this never runs).
                    file->Write(&c, 2);
                    file->Write(&c, 2);
                    file->Write(&c, 2);
                    p += 8;
                    break;

                default:
                    break;
                }
            }
            row += lock.pitch;
        }
    }
    else
    {
        unsigned char *row = static_cast<unsigned char *>(lock.pixels);
        for (int y = 0; y < height; ++y)
        {
            unsigned char *p = row;
            for (int x = 0; x < width; ++x)
            {
                switch (format)
                {
                case Image::FORMAT_L8:
                    sprintf(buffer, "%d ", p[0]);
                    file->Write(buffer, strlen(buffer));
                    p += 1;
                    break;

                case Image::FORMAT_L16:
                    // Binary bug, kept: prints only the first byte of the sample.
                    sprintf(buffer, "%u ", p[0]);
                    file->Write(buffer, strlen(buffer));
                    p += 2;
                    break;

                case Image::FORMAT_A8R8G8B8:
                    sprintf(buffer, "%d %d %d ", p[1], p[2], p[3]);
                    file->Write(buffer, strlen(buffer));
                    p += 4;
                    break;

                case Image::FORMAT_A16R16G16B16:
                    {
                        unsigned short *channels = reinterpret_cast<unsigned short *>(p);
                        sprintf(buffer, "%d %d %d ", channels[2], channels[1], channels[0]);
                        file->Write(buffer, strlen(buffer));
                        p += 8;
                    }
                    break;

                default:
                    break;
                }
            }
            row += lock.pitch;
        }
    }

    image.Unlock(lock);
    Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_HOST);
    return 0;
}




































/// \brief Closes the writer: nothing to release.
// 0x83454618
template <>
int WriteClose<4>(WriterHandle & /* handle */)
{
    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
