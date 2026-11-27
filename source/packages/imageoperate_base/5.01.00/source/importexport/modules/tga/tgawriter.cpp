// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The TGA image writer module (module ID 1): writes L8, R8G8B8, A1R5G5B5 and A8R8G8B8 images (and
/// colour-mapped ones through their palette) as Truevision Targa files, top-left origin, raw or
/// run-length encoded (the compression meta element), with the image offset meta element. Functions sit on
/// their PDB lines (the assert passes __LINE__).

#include "private_tgacommon.h"

#include "rw/core/debug/debug.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagewriterinternals.h"
#include "rw/graphics/imageoperate/detail/metaelements_inl.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/imagewriter.h"

/// A pixel of 2, 3 or 4 bytes as a little-endian integer.
#define TGA_PIXEL16(p) (((p)[1] << 8) | (p)[0])
#define TGA_PIXEL24(p) (((((p)[2] << 8) | (p)[1]) << 8) | (p)[0])
#define TGA_PIXEL32(p) (((((((p)[3] << 8) | (p)[2]) << 8) | (p)[1]) << 8) | (p)[0])

namespace rw {
namespace graphics {
namespace imageoperate {

/// \brief Counts the pixels (pixsize bytes) equal to the first, up to maxcount and at most 128 (one run packet).
// 0x83456668
static int TgaRleCount(void *s, int maxcount, int pixsize)
{
    const unsigned char *first = static_cast<unsigned char *>(s), *p = first;
    int count = 0;
    if (maxcount > 128) maxcount = 128;
    for (; count < maxcount; ++count, p += pixsize)
    {
        if ((pixsize == 1) && (first[0] != p[0])) break;
        if ((pixsize == 2) && (TGA_PIXEL16(first) != TGA_PIXEL16(p))) break;
        if ((pixsize == 3) && (TGA_PIXEL24(first) != TGA_PIXEL24(p))) break;
        if ((pixsize == 4) && (TGA_PIXEL32(first) != TGA_PIXEL32(p))) break;
    }
    return count;
}

/// \brief Encodes count pixels (bpp bits, 15 counted as 16) as run-length packets in dest (runs of 3, or 2 before
///        another run or over 8 bits; literals up to 128; 8 bit pixels through xlat); returns the packed size.
// 0x83456798
static int TgaWriteLine(void *src, void *dest, int count, int bpp, char *xlat, int /* alphabits */)
{
    unsigned char *s = static_cast<unsigned char *>(src);
    unsigned char *d = static_cast<unsigned char *>(dest);
    if (bpp == 15)
        bpp = 16;

    const int pixsize = bpp >> 3;
    while (count > 0)
    {
        const int run = TgaRleCount(s, count, pixsize);
        if ((run >= 3) || ((run >= 2) && ((TgaRleCount(s + run * pixsize, count - run, pixsize) >= 2) || (bpp > 8))))
        {
            // A run packet: the count, then the pixel once.
            *d++ = static_cast<unsigned char>(((run - 1) & 0x7F) | 0x80);
            switch (bpp)
            {
            case 32:
                *reinterpret_cast<unsigned int *>(d) = *reinterpret_cast<unsigned int *>(s);
                s += 4 * run;
                d += 4;
                break;

            case 24:
                d[0] = s[0];
                d[1] = s[1];
                d[2] = s[2];
                d += 3;
                s += 3 * run;
                break;

            case 16:
                d[0] = s[0];
                d[1] = s[1];
                s += 2 * run;
                d += 2;
                break;

            case 8:
                *d++ = xlat[*s];
                s += run;
                break;

            default: break;
            }

            count -= run;
        }
        else
        {
            int n = 1;
            unsigned char *p = s + pixsize;
            int rest = count - 1;
            while (n < count)
            {
                if (n >= 128)
                    break;
                const int nextRun = TgaRleCount(p, rest, pixsize);
                if ((nextRun >= 3) || ((nextRun >= 2) && (bpp > 8)))
                    break;
                ++n;
                --rest;
                p += pixsize;
            }

            if (n >= count - 3)
                n = count;
            if (n > 128)
                n = 128;

            // A literal packet up to the next worthwhile run (the whole rest when at most 3 pixels would be left).
            *d++ = static_cast<unsigned char>(n - 1);
            count -= n;
            for (; n != 0; --n)
            {
                switch (bpp)
                {
                case 32:
                    *reinterpret_cast<unsigned int *>(d) = *reinterpret_cast<unsigned int *>(s);
                    s += 4;
                    d += 4;
                    break;

                case 24:
                    d[2] = s[2];
                    d[1] = s[1];
                    d[0] = s[0];
                    s += 3;
                    d += 3;
                    break;

                case 16:
                    d[0] = s[0];
                    d[1] = s[1];
                    s += 2;
                    d += 2;
                    break;

                case 8:
                    *d++ = xlat[*s];
                    s += 1;
                    break;

                default: break;
                }
            }
        }
    }

    return static_cast<int>(d - static_cast<unsigned char *>(dest));
}

/// \brief Gets the alpha bits of a format (of the palette format for P8): 1 for A1R5G5B5, 8 for A8R8G8B8, else 0.
// 0x834569F8
static int GetAlphaBits(Image::Format format, Image::Format palFormat)
{
    if (format == Image::FORMAT_P8)
        format = palFormat;

    switch (format)
    {
    case Image::FORMAT_L8: return 0;
    case Image::FORMAT_R8G8B8: return 0;
    case Image::FORMAT_A1R5G5B5: return 1;
    case Image::FORMAT_A8R8G8B8: return 8;
    default: return 0;
    }
}




/// \brief Opens the writer: one frame (framecount 1, or -1 for "unknown"), no module state.
// 0x83456A60
template <>
int WriteOpen<1>(rw::core::filesys::IFileStream *file, int framecount, WriterHandle *handle)
{
    // The frame count is fixed to 1.
    rwASSERTM(framecount==1||framecount==-1, ("TGA: Framecount out of range"));
    handle->SetStream(file);
    handle->SetModuleState(NULL);
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(1);
    return 0;
}

/**
  \brief Writes the image: the header (top-left origin, the offset from meta), the palette, then the lines,
         raw or run-length encoded when meta asks for COMPRESSION_RLEPIXEL. The pixels are swapped to
         little-endian for writing and back to the host order after.
  \return  0; -1500 for a format the writer cannot store, -1 when a write or a swap fails.
*/
// 0x8348C118
template <>
int Write<1>(WriterHandle &handle, Image &image, Meta *meta)
{
    TGAHeaderStruct tgaheader;
    char xlat[256];

    switch (image.GetFormat())
    {
    case Image::FORMAT_L8:
    case Image::FORMAT_P8:
    case Image::FORMAT_R8G8B8:
    case Image::FORMAT_A1R5G5B5:
    case Image::FORMAT_A8R8G8B8:
        break;
    default:
        return -1500;
    }

    rw::core::filesys::IFileStream *file = handle.GetStream();
    unsigned char *src = static_cast<unsigned char *>(image.GetPixelBuffer());
    Meta::Element *compressionElement = NULL;
    Meta::Element *offsetElement = NULL;
    if (meta != NULL)
    {
        compressionElement = meta->GetMetaElement(Meta::METANAME_COMPRESSION);
        offsetElement = meta->GetMetaElement(Meta::METANAME_IMAGEOFFSET);
    }

    const unsigned int numPaletteEntries = image.GetImageDescriptor().GetNumPaletteEntries();
    const int height = image.GetImageDescriptor().GetHeight();
    const int width = image.GetImageDescriptor().GetWidth();
    const int rle = ((compressionElement != NULL) &&
                     (static_cast<MetaElementCompressionType *>(compressionElement)->compression == COMPRESSION_RLEPIXEL));
    // The alpha bits, and the top-left origin.
    const int descriptor = GetAlphaBits(image.GetFormat(), image.GetPaletteFormat()) | TGA_DESC_TOP;
    const int lineSize = (image.GetDepth() * image.GetWidth(0)) >> 3;

    int colorMapType = (numPaletteEntries != 0);
    const bool grey = (image.GetFormat() == Image::FORMAT_L8);
    int imageType = (image.GetDepth() <= 8) ? TGA_TYPE_COLOURMAPPED : TGA_TYPE_TRUECOLOUR;

    // 8 bit pixels are written as they are.
    for (int i = 0; i < 256; ++i)
    {
        xlat[i] = static_cast<char>(i);
    }

    if (grey)
    {
        imageType = TGA_TYPE_GREY;
        colorMapType = 0;
    }

    if (rle != 0)
    {
        imageType |= TGA_TYPE_RLE;
    }

    tgaheader.mImageType = static_cast<char>(imageType);
    tgaheader.mIdentSize = 0;
    tgaheader.mColorMapType = static_cast<char>(colorMapType);
    tgaheader.mColorMapStart[0] = 0;
    tgaheader.mColorMapStart[1] = 0;
    tgaheader.mColorMapLength[1] = static_cast<char>(numPaletteEntries >> 8);
    tgaheader.mColorMapLength[0] = static_cast<char>(numPaletteEntries);
    tgaheader.mWidth[0] = static_cast<char>(width);
    tgaheader.mColorMapBits = 32;
    tgaheader.mWidth[1] = static_cast<char>(width >> 8);
    tgaheader.mHeight[1] = static_cast<char>(height >> 8);
    tgaheader.mHeight[0] = static_cast<char>(height);
    tgaheader.mDescriptor = static_cast<char>(descriptor);
    tgaheader.mBits = static_cast<char>(image.GetDepth());
    if (offsetElement != NULL)
    {
        // The offset counts down from the top: Targa's y counts up.
        const MetaElementImageOffset *offset = static_cast<MetaElementImageOffset *>(offsetElement);
        tgaheader.mXStart[1] = static_cast<char>(offset->xOffset >> 8);
        tgaheader.mXStart[0] = static_cast<char>(offset->xOffset);
        tgaheader.mYStart[0] = static_cast<char>(-offset->yOffset);
        tgaheader.mYStart[1] = static_cast<char>(-offset->yOffset >> 8);
    }
    else
    {
        tgaheader.mXStart[0] = 0;
        tgaheader.mXStart[1] = 0;
        tgaheader.mYStart[0] = 0;
        tgaheader.mYStart[1] = 0;
    }

    int ok = static_cast<int>(file->Write(&tgaheader, sizeof(TGAHeaderStruct)));
    const unsigned int paletteSize = (image.GetPaletteEntryDepth() * numPaletteEntries) >> 3;
    if (ok)
    {
        if (paletteSize != 0)
        {
            ok = static_cast<int>(file->Write(image.GetPalette(), paletteSize));
        }

        if (ok)
        {
            ok = Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_LITTLE) >= 0;
        }
    }

    if (rle != 0)
    {
        rw::ResourceDescriptor linebufDesc(lineSize * 3 + 16, 4);
        rw::Resource linebufResource = Manager::GetAllocator()->Allocate(linebufDesc, "imageoperate");
        unsigned char *linebuf = static_cast<unsigned char *>(linebufResource.GetMemoryResource());
        if (linebuf != NULL)
        {
            const unsigned int pitch = image.GetPitch(0);
            // The writes' results are not checked (ok only stops the loop for a failed header).
            for (int y = 0; (y < height) && ok; ++y, src += pitch)
            {
                const int size = TgaWriteLine(src, linebuf, width, image.GetDepth(), xlat, descriptor);
                file->Write(linebuf, size);
            }

            Manager::GetAllocator()->Free(rw::Resource(linebuf));
        }
    }
    else
    {
        const unsigned int pitch = image.GetPitch(0);
        for (int y = 0; y < height; ++y)
        {
            file->Write(src, (image.GetDepth() * width) >> 3);
            src += pitch;
        }
    }

    if (!ok)
    {
        return -1;
    }

    return (Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_HOST) < 0) ? -1 : 0;
}




































// 0x83456AF8: closes the writer (nothing to free).
template <>
int WriteClose<1>(WriterHandle & /* handle */)
{
    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
