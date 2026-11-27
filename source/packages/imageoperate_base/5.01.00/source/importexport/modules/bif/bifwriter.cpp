// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The BIF image writer module (module ID 10): writes a BIF text header (Handmade Software's Binary
/// Information File, "field value" lines) to the output stream and the pixels, converted to 8 bit RGB
/// or 32 bit float ABGR rows, to a separate raw file named by the image's name meta element.
///
/// WriteOpen's assert passes __LINE__: the functions sit on their lines of the original source (the
/// PDB's), so the line number is the one the game passes.

#include "rw/core/debug/debug.h"
#include "rw/core/filesys/async.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/imagewriterinternals.h"
#include "rw/graphics/imageoperate/detail/metaelements_inl.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/imagewriter.h"
#include "rw/core/filesys/ifilestream.h"

#include <stdio.h>
#include <string.h>

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Writes one line of the BIF header: the text, then (when donum is set) n in decimal, then a
         newline.
  \param file   The stream the header goes to.
  \param str    The text (a field name padded with blanks, or a whole line).
  \param n      The number to append.
  \param donum  Nonzero to append n.
  \return       What the stream's Write returns (the bytes written).
*/
// 0x83451BE0
static int BifWriteLine(rw::core::filesys::IFileStream *file, char *str, int n, int donum)













{
    char tempstr[256];
    int seenDigit = 0;

    strcpy(tempstr, str);
    char *end = tempstr + strlen(tempstr);

    if (donum != 0)
    {
        int divisor = 1000000000;
        if (n < 0)
        {
            n = -n;
            *end++ = '-';
        }

        // One digit per power of ten, leading zeros skipped (the units digit is always written).
        do
        {
            int digit = n / divisor;

            if ((digit != 0) || (divisor == 1))
            {
                seenDigit = 1;
            }
            if (seenDigit != 0)
            {
                *end++ = static_cast<char>('0' + digit);
            }

            n -= digit * divisor;
            divisor /= 10;
        }
        while (divisor != 0);
    }

    end[0] = '\n';
    end[1] = '\0';
    return static_cast<int>(file->Write(tempstr, strlen(tempstr)));
}

/// \brief Tells the user that the image has no name meta element, so the pixels go to bifPixelData.raw.
// 0x83451D30
void PrintNoFileNameMsg()

{
    printf("----------------------------------------------------------\n");
    printf(" Name for pixel data format not specified - pass in a Meta::METANAME_NAME element to specify a file name\n");
    printf(" Using default filename: bifPixelData.raw\n");
}

/// \brief Opens the writer on file: a BIF file holds a single frame (framecount 1, or -1 for unknown).
// 0x83451D78
template <>
int WriteOpen<10>(rw::core::filesys::IFileStream *file, int framecount, WriterHandle *handle)



{

    rwASSERTM(framecount==1||framecount==-1, ("BIF: Framecount out of range"));
    handle->SetStream(file);
    handle->SetModuleState(NULL);
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(1);
    return 0;
}
/// \brief Writes the BIF header for image to the stream and its pixels to the raw file (see the file comment).
// 0x83479778
template <>
int Write<10>(WriterHandle &handle, Image &image, Meta *meta)
{
    // Bytes per source texel; the 8 bit formats are written as RGB, the float ones as ABGR.
    int texelSize;
    Image::Format format = image.GetFormat();

    switch (format)
    {
        case Image::FORMAT_A32B32G32R32F:
        case Image::FORMAT_A32R32G32B32F:
            texelSize = 16;
            break;
        case Image::FORMAT_A8R8G8B8:
        case Image::FORMAT_B8G8R8A8:
        case Image::FORMAT_R8G8B8A8:
            texelSize = 4;
            break;
        case Image::FORMAT_B8G8R8:
        case Image::FORMAT_R8G8B8:
            texelSize = 3;
            break;
        case Image::FORMAT_L8:
            texelSize = 1;
            break;
        default:
            return -1500;
    }

    rw::core::filesys::IFileStream *file = handle.GetStream();
    unsigned char *pixels = static_cast<unsigned char *>(image.GetPixelBuffer());

    // The raw pixel file is named by the name meta element.
    const char *pixelFileName;
    if (meta != NULL)
    {
        MetaElementName *nameElement = static_cast<MetaElementName *>(meta->GetMetaElement(Meta::METANAME_NAME));
        if (nameElement == NULL)
        {
            PrintNoFileNameMsg();
            pixelFileName = "bifPixelData.raw";
        }
        else
        {
            pixelFileName = nameElement->name;
        }
    }
    else
    {
        PrintNoFileNameMsg();
        pixelFileName = "bifPixelData.raw";
    }

    char fnamepixeldata[256];
    strncpy(fnamepixeldata, pixelFileName, 256);

    int width = image.GetImageDescriptor().GetWidth();
    int height = image.GetImageDescriptor().GetHeight();

    char fnamestr[256];
    strcpy(fnamestr, "filename  ");
    strcat(fnamestr, fnamepixeldata);

    char channeltypestr[32];
    strcpy(channeltypestr, "channeltype  ");

    BifWriteLine(file, "BIF", -1, 0);
    BifWriteLine(file, fnamestr, -1, 0);
    BifWriteLine(file, "width    ", width, 1);
    BifWriteLine(file, "height   ", height, 1);
    BifWriteLine(file, "header   ", 4, 1);

    if (texelSize == 16)
    {
        strcat(channeltypestr, "float32");
        BifWriteLine(file, channeltypestr, -1, 0);
        BifWriteLine(file, "channels ", 4, 1);
        BifWriteLine(file, "order    abgr", -1, 0);
    }
    else
    {
        strcat(channeltypestr, "uint8");
        BifWriteLine(file, channeltypestr, -1, 0);
        BifWriteLine(file, "channels ", 3, 1);
        BifWriteLine(file, "order    rgb", -1, 0);
    }

    BifWriteLine(file, "leftpadding  ", 0, 1);
    BifWriteLine(file, "rightpadding ", 0, 1);

    rw::core::filesys::DefaultFileStream fs;
    if (fs.Open(fnamepixeldata, rw::core::filesys::AsyncOp::FOPEN_READWRITE | rw::core::filesys::AsyncOp::FOPEN_CREATE |
                                    rw::core::filesys::AsyncOp::FOPEN_OVERWRITE) != 0)
    {
        return -1;
    }

    // Raw file rows: 32 bit floats (4 channels) or 24 bit RGB texels.
    int rawBits;
    int srcPitch;
    unsigned int rowSize;
    if (texelSize == 16)
    {
        rawBits = 32;
        srcPitch = width * 16;
        rowSize = width * 16;
    }
    else
    {
        srcPitch = width * texelSize;
        rawBits = 24;
        rowSize = width * 3;
    }

    // The raw file starts with the width and height as little-endian 16 bit values (the "header 4" line).
    unsigned char rawheader[4];
    rawheader[0] = static_cast<unsigned char>(width);
    rawheader[1] = static_cast<unsigned char>(width >> 8);
    rawheader[2] = static_cast<unsigned char>(height);
    rawheader[3] = static_cast<unsigned char>(height >> 8);
    // The binary truncates each Write result to int and keeps it widened to 64 bits (extsw, cmpldi).
    unsigned __int64 written = static_cast<int>(fs.Write(rawheader, 4));

    rw::ResourceDescriptor linebufDesc(rowSize, 4);
    rw::Resource linebufResource = Manager::GetAllocator()->Allocate(linebufDesc, "imageoperate");
    unsigned char *linebuf = static_cast<unsigned char *>(linebufResource.GetMemoryResource());

    if (linebuf != NULL)
    {
        // One row at a time, until a write fails.
        for (int y = 0; (y < height) && (written != 0); ++y)
        {
            unsigned char *dst = linebuf;
            unsigned char *src = pixels;

            if (rawBits == 24)
            {
                for (int x = 0; x < width; ++x)
                {
                    // Source bytes to red, green, blue.
                    switch (format)
                    {
                        case Image::FORMAT_B8G8R8A8:
                            dst[0] = src[1];
                            dst[1] = src[2];
                            dst[2] = src[3];
                            src += texelSize;
                            dst += 3;
                            break;
                        case Image::FORMAT_B8G8R8:
                            dst[0] = src[0];
                            dst[1] = src[1];
                            dst[2] = src[2];
                            src += texelSize;
                            dst += 3;
                            break;
                        case Image::FORMAT_L8:
                            dst[0] = src[0];
                            dst[1] = src[0];
                            dst[2] = src[0];
                            src += texelSize;
                            dst += 3;
                            break;
                        case Image::FORMAT_A8R8G8B8:
                        case Image::FORMAT_R8G8B8:
                            dst[0] = src[2];
                            dst[1] = src[1];
                            dst[2] = src[0];
                            src += texelSize;
                            dst += 3;
                            break;
                        case Image::FORMAT_R8G8B8A8:
                            dst[0] = src[3];
                            dst[1] = src[2];
                            dst[2] = src[1];
                            src += texelSize;
                            dst += 3;
                            break;
                        default:
                            // Not reached (the format was checked above); the texel is not stepped over.
                            break;
                    }
                }
            }
            else if (rawBits == 32)
            {
                for (int x = 0; x < width; ++x)
                {
                    const float *srcChannels = reinterpret_cast<const float *>(src);
                    float *dstChannels = reinterpret_cast<float *>(dst);

                    // Source channels to alpha, blue, green, red.
                    switch (format)
                    {
                        case Image::FORMAT_A32B32G32R32F:
                            dstChannels[3] = srcChannels[3];
                            dstChannels[0] = srcChannels[0];
                            dstChannels[1] = srcChannels[1];
                            dstChannels[2] = srcChannels[2];
                            src += texelSize;
                            dst += 4 * sizeof(float);
                            break;
                        case Image::FORMAT_A32R32G32B32F:
                            dstChannels[3] = srcChannels[3];
                            dstChannels[0] = srcChannels[2];
                            dstChannels[1] = srcChannels[1];
                            dstChannels[2] = srcChannels[0];
                            src += texelSize;
                            dst += 4 * sizeof(float);
                            break;
                        default:
                            // Not reached (the format was checked above).
                            break;
                    }
                }
            }

            written = static_cast<int>(fs.Write(linebuf, rowSize));
            pixels += srcPitch;
        }

        Manager::GetAllocator()->FreeMemoryResource(linebuf);
    }

    return 0;
}

/// \brief Closes the writer (nothing to do: Write wrote everything).
// 0x83451E10
template <>
int WriteClose<10>(WriterHandle & /* handle */)



















{
    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
