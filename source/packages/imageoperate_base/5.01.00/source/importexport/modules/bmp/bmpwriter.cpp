// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The BMP image writer module (module ID 5): writes P4, P8, A1R5G5B5, R5G6B5, R8G8B8 and A8R8G8B8
/// images as Windows 4.x bitmaps (BITMAPV4HEADER), bottom-up, P8 optionally RLE8 compressed.
///
/// The asserts pass __LINE__: the functions sit on their lines of the original source (the PDB's).

#include "private_bmpcommon.h"

#include "eabase/eabase.h"
#include "rw/core/debug/debug.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/bmpwriter.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagewriterinternals.h"
#include "rw/graphics/imageoperate/detail/metaelements_inl.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/imagewriter.h"

#include <string.h>

/// Stores an integer into a little-endian 16 or 32 bit field of a BMPHeaderStruct (char arrays); the
/// binary stores unsigned bytes, most significant first here (closest to its store order).
#define BMP_SETFIELD16(field, value) \
    (((unsigned char *)(field))[1] = (unsigned char)((unsigned int)(value) >> 8), ((unsigned char *)(field))[0] = (unsigned char)(value))
#define BMP_SETFIELD32(field, value) \
    (((unsigned char *)(field))[3] = (unsigned char)((unsigned int)(value) >> 24), ((unsigned char *)(field))[2] = (unsigned char)((unsigned int)(value) >> 16), \
     ((unsigned char *)(field))[1] = (unsigned char)((unsigned int)(value) >> 8), ((unsigned char *)(field))[0] = (unsigned char)(value))

namespace rw {
namespace graphics {
namespace imageoperate {

namespace {

/// Write<5> errors: the image format cannot be written as BMP; more than the one frame a BMP file holds.
enum { BMPWRITE_ERROR_FORMAT = -1500, BMPWRITE_ERROR_FRAMES = -1501 };

/**
  \brief Tells whether an image format can be written as BMP.
  \param format  The image format.
  \return        True for P4, P8, A1R5G5B5, R5G6B5, R8G8B8 and A8R8G8B8.
*/
// 0x834530C0
bool CheckFormatForBMP(Image::Format format)
{
    switch (format)
    {
        case Image::FORMAT_P4:
        case Image::FORMAT_P8:
        case Image::FORMAT_A1R5G5B5:
        case Image::FORMAT_R5G6B5:
        case Image::FORMAT_R8G8B8:
        case Image::FORMAT_A8R8G8B8:
            return true;
        default:
            return false;
    }
}

/**
  \brief Fills the colour masks and colour space of a BITMAPV4HEADER for an image's format.
  \param bmpheader      The header (zeroed by the caller).
  \param image          The image.
  \param biCompression  Set to BI_BITFIELDS for the 16 bit formats; left alone for the others.
*/
// 0x83453130
void SetupHeaderFromType(BMPHeaderStruct &bmpheader, Image &image, int &biCompression)





{
    const Image::Format format = image.GetFormat();

    if (format == Image::FORMAT_A1R5G5B5)
    {
        biCompression = BMP_BI_BITFIELDS;
        // The alpha bit gets no mask.
        BMP_SETFIELD32(bmpheader.bmi.win.biRedMask, 0x00007C00);
        BMP_SETFIELD32(bmpheader.bmi.win.biGreenMask, 0x000003E0);
        BMP_SETFIELD32(bmpheader.bmi.win.biBlueMask, 0x0000001F);
        BMP_SETFIELD32(bmpheader.bmi.win.biAlphaMask, 0x00000000);
    }
    else if (format == Image::FORMAT_R5G6B5)
    {
        biCompression = BMP_BI_BITFIELDS;
        BMP_SETFIELD32(bmpheader.bmi.win.biRedMask, 0x0000F800);
        BMP_SETFIELD32(bmpheader.bmi.win.biGreenMask, 0x000007E0);
        BMP_SETFIELD32(bmpheader.bmi.win.biBlueMask, 0x0000001F);
        BMP_SETFIELD32(bmpheader.bmi.win.biAlphaMask, 0x00000000);
    }
    else if (format == Image::FORMAT_R8G8B8)
    {
        BMP_SETFIELD32(bmpheader.bmi.win.biRedMask, 0x00FF0000);
        BMP_SETFIELD32(bmpheader.bmi.win.biGreenMask, 0x0000FF00);
        BMP_SETFIELD32(bmpheader.bmi.win.biBlueMask, 0x000000FF);
        BMP_SETFIELD32(bmpheader.bmi.win.biAlphaMask, 0x00000000);
    }
    else if (format == Image::FORMAT_A8R8G8B8)
    {
        BMP_SETFIELD32(bmpheader.bmi.win.biRedMask, 0x00FF0000);
        BMP_SETFIELD32(bmpheader.bmi.win.biGreenMask, 0x0000FF00);
        BMP_SETFIELD32(bmpheader.bmi.win.biBlueMask, 0x000000FF);
        BMP_SETFIELD32(bmpheader.bmi.win.biAlphaMask, 0xFF000000);
    }

    // Colour space 1, no endpoints, no gamma.
    BMP_SETFIELD32(bmpheader.bmi.win.biCSType, 1);
    BMP_SETFIELD32(bmpheader.bmi.win.biRedX, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biRedY, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biRedZ, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biGreenX, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biGreenY, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biGreenZ, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biBlueX, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biBlueY, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biBlueZ, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biGammaRed, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biGammaGreen, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biGammaBlue, 0);
}

/**
  \brief Counts how many bytes from p on repeat the first one (an RLE8 run).
  \param p         The bytes.
  \param maxcount  Bytes available (a run is at most 255 long).
  \return          The run length (0 when maxcount is 0 or less).
*/
// 0x834533C0
static int BMPrlecount(void *p, int maxcount)
{
    unsigned char *bytes = static_cast<unsigned char *>(p);
    int count = 0;

    if (maxcount > 255)
        maxcount = 255;
    for (; count < maxcount; ++count)
    {
        if (bytes[0] != bytes[count])
            break;
    }
    return count;
}

/**
  \brief Encodes one row of pixels for the file.
  \param src    The row.
  \param dest   Where the encoded row goes.
  \param count  Pixels in the row.
  \param bpp    Bits per pixel.
  \param pack   Nonzero to RLE8 compress the row (8 bit indices).
  \param image  The image (its depth gives the row size).
  \return       Bytes written to dest.
*/
// 0x834660A8
static int BMPwriteline(void *src, void *dest, int count, int bpp, int pack, Image &image)



{
    float bytesPerPixel = image.GetDepth() / 8.0f;

    if (pack == 0)
    {
        // Uncompressed: a copy of the row, 4 bit pixels with their nibbles swapped.
        int size = (int)(count * bytesPerPixel);



        RwMemcpy(dest, src, size);

        if (bpp == 4)
        {
            unsigned char *d = static_cast<unsigned char *>(dest);
            for (int i = 0; i < (count + 1) / 2; ++i)
            {
                *d = (unsigned char)((*d << 4) | (*d >> 4));
                ++d;
            }
        }
        return size;
    }

    // RLE8: encoded runs (count, index) and absolute runs (0, length, indices, padded to a word).
    unsigned char *s = static_cast<unsigned char *>(src);
    unsigned char *d = static_cast<unsigned char *>(dest);
    while (count > 0)
    {
        int run = BMPrlecount(s, count);
        int nextRun = BMPrlecount(s + run, count - run);

        if ((count >= 3) && (run + nextRun < 4))
        {
            // Absolute run: extend it two pixels at a time until a worthwhile encoded run starts.
            int literal;
            for (literal = 4; (literal < count) && (literal < 254); literal += 2)
            {
                int ahead = BMPrlecount(s + literal, count - literal);
                // Binary bug, kept: the run after it is measured from s + ahead, not s + literal + ahead.
                int afterAhead = BMPrlecount(s + ahead, count - ahead - literal);
                if (((ahead >= 3) && (afterAhead >= 2)) || (ahead >= 5))
                    break;
            }
            if (literal >= count - 2)
                literal = count;
            if (literal > 254)
                literal = 254;
            if (literal >= 3)
            {
                *d++ = 0;
                *d++ = (unsigned char)literal;
                count -= literal;
                for (; literal != 0; --literal)
                    *d++ = *s++;
                if (((unsigned int)d & 1) != 0)
                    *d++ = 0;
            }
        }
        else
        {
            // Encoded run (a short tail is one or two pixels).
            if (count < 3)
            {
                run = 1;
                if ((count == 2) && (s[0] == s[1]))
                    run = 2;
            }
            *d++ = (unsigned char)run;
            *d++ = *s;
            s += run;
            count -= run;
        }
    }

    // End of line.
    *d++ = 0;
    *d++ = 0;
    return (int)(d - static_cast<unsigned char *>(dest));
}

} // namespace

/// \brief Opens the writer on file: a BMP file holds a single frame (framecount 1, or -1 for unknown).
// 0x83453400
template <>
int WriteOpen<5>(rw::core::filesys::IFileStream *file, int framecount, WriterHandle *handle)





























{

    rwASSERTM(framecount==1||framecount==-1, ("BMP: Framecount out of range"));
    handle->SetStream(file);
    handle->SetModuleState(NULL);
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(1);
    return 0;
}

/**
  \brief Writes image as a BMP file: file header and BITMAPV4HEADER, the palette (P4, P8) as B, G, R, 0
         entries, then the rows bottom-up, each padded to a word (RLE8 when the compression meta element
         asks for COMPRESSION_RLEPIXEL on an indexed image).
  \param handle  The writer handle.
  \param image   The image (byte swapped to little endian while it is written).
  \param meta    Meta elements, or NULL.
  \return        0, BMPWRITE_ERROR_FORMAT or BMPWRITE_ERROR_FRAMES.
*/
// 0x83489E88
template <>
int Write<5>(WriterHandle &handle, Image &image, Meta *meta)

{
    if (!CheckFormatForBMP(image.GetFormat()))
        return BMPWRITE_ERROR_FORMAT;

    // The frame count (1 after WriteOpen) counts the frames written, so a second Write fails.
    if (handle.GetFrameCount() > 1)
        return BMPWRITE_ERROR_FRAMES;
    rw::core::filesys::IFileStream *file = handle.GetStream();
    handle.SetFrameCount(handle.GetFrameCount() + 1);

    Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_LITTLE);
    Image::Locked lock;
    image.Lock(Image::LOCK_READ, lock, 0);
    int width = image.GetWidth();
    int height = image.GetHeight();

    int biCompression = BMP_BI_RGB;
    BMPHeaderStruct bmpheader;
    memset(&bmpheader, 0, sizeof(bmpheader));
    SetupHeaderFromType(bmpheader, image, biCompression);

    int bpp = image.GetDepth();
    int colours = image.GetNumPaletteEntries();
    int imageSize = 0;
    int paletteSize = colours * 4;

    // Line buffer: a row (word aligned) three times over, plus slack, room for the worst RLE8 case.
    unsigned int linebufSize = 3 * (((image.GetDepth() * width + 31) >> 5) << 2) + 44;
    rw::ResourceDescriptor desc(linebufSize, 4);
    rw::Resource res = Manager::GetAllocator()->Allocate(desc, "imageoperate");
    unsigned char *linebuf = static_cast<unsigned char *>(res.GetMemoryResource());

    int pack = 0;
    if ((meta != NULL) && image.IsIndexed())
    {
        MetaElementCompressionType *compressionElement =
            static_cast<MetaElementCompressionType *>(meta->GetMetaElement(Meta::METANAME_COMPRESSION));
        pack = (compressionElement != NULL) && (compressionElement->compression == COMPRESSION_RLEPIXEL);
    }

    unsigned int pitch = lock.pitch;
    unsigned char *pixels = static_cast<unsigned char *>(lock.pixels);

    // First pass: the size of the encoded rows, for the header.
    if (linebuf != NULL)
    {
        unsigned char *row = pixels + (height - 1) * pitch;
        for (int y = 0; y < height; ++y)
        {
            int written = BMPwriteline(row, linebuf, width, bpp, pack, image);
            row -= pitch;
            imageSize += (written + 3) & ~3;
        }
    }

    bmpheader.bfType[0] = 'B';
    bmpheader.bfType[1] = 'M';
    BMP_SETFIELD32(bmpheader.bfSize, BMP_FILEHEADERSIZE + BMP_WINDOWS4HEADERSIZE + paletteSize + imageSize);
    BMP_SETFIELD16(bmpheader.bfReserved1, 0);
    BMP_SETFIELD16(bmpheader.bfReserved2, 0);
    BMP_SETFIELD32(bmpheader.bfOffbits, BMP_FILEHEADERSIZE + BMP_WINDOWS4HEADERSIZE + paletteSize);
    BMP_SETFIELD32(bmpheader.bmi.win.biSize, BMP_WINDOWS4HEADERSIZE);
    BMP_SETFIELD32(bmpheader.bmi.win.biWidth, width);
    BMP_SETFIELD32(bmpheader.bmi.win.biHeight, height);
    BMP_SETFIELD16(bmpheader.bmi.win.biPlanes, 1);
    BMP_SETFIELD16(bmpheader.bmi.win.biBitCount, image.GetDepth());
    BMP_SETFIELD32(bmpheader.bmi.win.biCompression, biCompression);
    BMP_SETFIELD32(bmpheader.bmi.win.biSizeImage, imageSize);
    BMP_SETFIELD32(bmpheader.bmi.win.biXPelsPerMeter, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biYPelsPerMeter, 0);
    BMP_SETFIELD32(bmpheader.bmi.win.biClrUsed, colours);
    BMP_SETFIELD32(bmpheader.bmi.win.biClrImportant, 0);
    file->Write(&bmpheader, sizeof(bmpheader));

    if (((image.GetFormat() == Image::FORMAT_P8) || (image.GetFormat() == Image::FORMAT_P4)) && (colours != 0))
    {
        // Palette entries A, R, G, B in memory become B, G, R, A.
        unsigned char palbuf[256 * 4];
        unsigned char *palette = static_cast<unsigned char *>(image.GetPalette());
        for (int i = 0; i < colours; ++i)
        {
            palbuf[i * 4 + 0] = palette[i * 4 + 3];
            palbuf[i * 4 + 1] = palette[i * 4 + 2];
            palbuf[i * 4 + 2] = palette[i * 4 + 1];
            palbuf[i * 4 + 3] = palette[i * 4 + 0];
        }
        file->Write(palbuf, paletteSize);
    }

    // Second pass: encode and write the rows, bottom-up.
    if (linebuf != NULL)
    {
        memset(linebuf, 0, linebufSize);
        unsigned char *row = pixels + (height - 1) * pitch;
        for (int y = 0; y < height; ++y)
        {
            int written = BMPwriteline(row, linebuf, width, bpp, pack, image);
            file->Write(linebuf, (written + 3) & ~3);
            row -= pitch;
        }
        Manager::GetAllocator()->Free(res);
    }

    image.Unlock(lock);
    Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_HOST);
    return 0;
}

/// \brief Closes the writer: nothing to do.
// 0x83453498
template <>
int WriteClose<5>(WriterHandle & /* handle */)




























{
    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
