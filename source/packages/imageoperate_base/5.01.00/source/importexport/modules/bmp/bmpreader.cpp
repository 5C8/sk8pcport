// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The BMP image reader module (module ID 5): reads Windows Bitmap files (OS/2 1.x, Windows 3.x with
/// or without bit field masks, and Windows 4.x headers; 1, 4, 8, 15/16, 24 and 32 bit pixels, RLE
/// compressed or not), and its About (BmpAbout).
///
/// The asserts pass __LINE__: the functions that have them sit on their lines of the original source
/// (the PDB's), so the line numbers are the ones the game passes.

#include "rw/graphics/imageoperate/iabout.h"
#include "private_bmpcommon.h"

#include "eabase/eabase.h"
#include "rw/core/debug/debug.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/bmpreader.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/imagereaderinternals.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/imagereader.h"

#include <string.h>

/// Number of formats in BmpAbout::mSupportedFormats (named so in the binary's assert text).
#define BMP_FORMATS 6

/// A little-endian 16 or 32 bit field of a BMPHeaderStruct (char arrays) as an integer.
#define BMP_FIELD16(field) \
    ((unsigned short)(((unsigned char)(field)[1] << 8) | (unsigned char)(field)[0]))
#define BMP_FIELD32(field) \
    ((((((((unsigned char)(field)[3] << 8) | (unsigned char)(field)[2]) << 8) | (unsigned char)(field)[1]) << 8) | \
      (unsigned char)(field)[0]))

namespace rw {
namespace graphics {
namespace imageoperate {

namespace {

/// BMPInfo::type: which info header the file has.
enum
{
    BMPTYPE_WINDOWS = 0,            ///< Windows 3.x BITMAPINFOHEADER.
    BMPTYPE_OS2 = 1,                ///< OS/2 1.x BITMAPCOREHEADER (16 bit sizes, RGB palette).
    BMPTYPE_WINDOWS4 = 2,           ///< Windows 4.x BITMAPV4HEADER (masks, colour space).
    BMPTYPE_WINDOWSBITFIELDS = 3    ///< Windows 3.x header followed by the three colour masks.
};

} // namespace





















































/// The About of the BMP image module (Windows Bitmap): module ID 5, a streaming format; imports and exports single
/// images of the 6 formats in mSupportedFormats, up to 32767 x 32767, no mipmaps; extension "bmp".
class BmpAbout : public IAbout
{
public:
    static const Image::Format mSupportedFormats[6];
    virtual unsigned int GetModuleID() const { return 5; }                             // 0x83465EF8
    virtual int GetVersion() const { return 10000; }                                   // 0x83465F00
    virtual IAbout::ModuleType GetModuleType() const { return TEXTURE; }               // 0x83465F08
    virtual bool CanImport() const { return true; }                                    // 0x83465F10
    virtual bool CanExport() const { return true; }                                    // 0x83465F18
    virtual bool IsMultifile() const { return false; }                                 // 0x83465F20
    virtual bool SupportsMultiframe() const { return false; }                          // 0x83465F28
    virtual bool SupportsMultiSize() const { return true; }                            // 0x83465F30
    virtual bool IsStreamingFormat() const { return true; }                            // 0x83465F38
    virtual bool SupportsMipmaps() const { return false; }                             // 0x83465F40
    virtual int MaxColours() const { return 0; }                                       // 0x83465F48
    virtual int MaxNameLength() const { return 0; }                                    // 0x83465F50
    virtual int DefaultQuality() const { return 100; }                                 // 0x83465F58
    virtual int MaxAlphaBits() const { return 8; }                                     // 0x83465F60
    virtual int MaxRedBits() const { return 8; }                                       // 0x83465F68
    virtual int MaxGreenBits() const { return 8; }                                     // 0x83465F70
    virtual int MaxBlueBits() const { return 8; }                                      // 0x83465F78
    virtual int MaxWidth() const { return 0x7FFF; }                                    // 0x83465F80
    virtual int MaxHeight() const { return 0x7FFF; }                                   // 0x83465F88
    virtual int GetExtensionCount() const { return 1; }                                // 0x83465F90
    virtual const char *GetAuthor() const { return "Microsoft"; }                      // 0x83465F98
    virtual const char *GetAcronym() const { return "BMP"; }                           // 0x83465FA8
    virtual const char *GetName() const { return "Bmp"; }                              // 0x83465FB8
    virtual const char *GetLongName() const { return "Windows Bitmap"; }               // 0x83465FC8
    // 0x83465FD8
    virtual const char *GetExtension(int /* index */) const { return "bmp"; }

    virtual bool IsSupported(const Image::Format &type) const;

    virtual int GetNumImageTypes() const;

    virtual Image::Format GetImageType(int index) const;
};

/// The formats the module reads and writes.
const Image::Format BmpAbout::mSupportedFormats[6] = {
    Image::FORMAT_P4, Image::FORMAT_P8, Image::FORMAT_A1R5G5B5, Image::FORMAT_R5G6B5, Image::FORMAT_R8G8B8,
    Image::FORMAT_A8R8G8B8
};










/**
  \brief Tells whether the module reads and writes a format.
  \param type  The format.
  \return      True for the formats of mSupportedFormats.
*/
// 0x83451E18
bool BmpAbout::IsSupported(const Image::Format &type) const
{
    for (int i = 0; i < BMP_FORMATS; ++i)
    {
        if (type == mSupportedFormats[i])
        {
            return true;
        }
    }

    return false;
}

/**
  \brief Gets the number of formats the module reads and writes.
  \return  BMP_FORMATS.
*/
// 0x83451E58
int BmpAbout::GetNumImageTypes() const

{
    return BMP_FORMATS;
}

/**
  \brief Gets a format the module reads and writes.
  \param index  The index, 0 to BMP_FORMATS - 1.
  \return       mSupportedFormats[index].
*/
// 0x83451E60
Image::Format BmpAbout::GetImageType(int index) const


{

    rwASSERT(index>=0&&index<BMP_FORMATS);
    return mSupportedFormats[index];
}
static BmpAbout ModuleBmpAboutObject;  // 0x841FBEC8: dynamic initializer. The About of the module (About<5>).

namespace {

/**
  \brief Decodes the little-endian fields of a file header into integers: the file header, then the
         OS/2 info header (type BMPTYPE_OS2) or the Windows one, with the masks and the colour space
         of a Windows 4.x header (or the masks after a bit field header) for type 2 or more.
  \param h       The header as read.
  \param header  Receives the fields (bfType and the reserved fields are not copied).
  \param type    The BMPTYPE_* of the header.
*/
// 0x83451EE0
void SwapHeader(BMPHeaderStruct &h, BMPHeader &header, int type)


{
    header.bfSize = BMP_FIELD32(h.bfSize);
    header.bfOffbits = BMP_FIELD32(h.bfOffbits);
    header.bmi.win.biSize = BMP_FIELD32(h.bmi.win.biSize);

    if (type == BMPTYPE_OS2)
    {
        header.bmi.os2.bcWidth = BMP_FIELD16(h.bmi.os2.bcWidth);
        header.bmi.os2.bcHeight = BMP_FIELD16(h.bmi.os2.bcHeight);
        header.bmi.os2.bcPlanes = BMP_FIELD16(h.bmi.os2.bcPlanes);
        header.bmi.os2.bcBitCount = BMP_FIELD16(h.bmi.os2.bcBitCount);
    }
    else
    {
        header.bmi.win.biWidth = BMP_FIELD32(h.bmi.win.biWidth);
        header.bmi.win.biHeight = BMP_FIELD32(h.bmi.win.biHeight);
        header.bmi.win.biPlanes = BMP_FIELD16(h.bmi.win.biPlanes);
        header.bmi.win.biBitCount = BMP_FIELD16(h.bmi.win.biBitCount);
        header.bmi.win.biCompression = BMP_FIELD32(h.bmi.win.biCompression);
        header.bmi.win.biSizeImage = BMP_FIELD32(h.bmi.win.biSizeImage);
        header.bmi.win.biXPelsPerMeter = BMP_FIELD32(h.bmi.win.biXPelsPerMeter);
        header.bmi.win.biYPelsPerMeter = BMP_FIELD32(h.bmi.win.biYPelsPerMeter);
        header.bmi.win.biClrUsed = BMP_FIELD32(h.bmi.win.biClrUsed);
        header.bmi.win.biClrImportant = BMP_FIELD32(h.bmi.win.biClrImportant);

        if (type >= BMPTYPE_WINDOWS4)
        {
            header.bmi.win.biRedMask = BMP_FIELD32(h.bmi.win.biRedMask);
            header.bmi.win.biGreenMask = BMP_FIELD32(h.bmi.win.biGreenMask);
            header.bmi.win.biBlueMask = BMP_FIELD32(h.bmi.win.biBlueMask);
            header.bmi.win.biAlphaMask = BMP_FIELD32(h.bmi.win.biAlphaMask);
            header.bmi.win.biCSType = BMP_FIELD32(h.bmi.win.biCSType);
            header.bmi.win.biRedX = BMP_FIELD32(h.bmi.win.biRedX);
            header.bmi.win.biRedY = BMP_FIELD32(h.bmi.win.biRedY);
            header.bmi.win.biRedZ = BMP_FIELD32(h.bmi.win.biRedZ);
            header.bmi.win.biGreenX = BMP_FIELD32(h.bmi.win.biGreenX);
            header.bmi.win.biGreenY = BMP_FIELD32(h.bmi.win.biGreenY);
            header.bmi.win.biGreenZ = BMP_FIELD32(h.bmi.win.biGreenZ);
            header.bmi.win.biBlueX = BMP_FIELD32(h.bmi.win.biBlueX);
            header.bmi.win.biBlueY = BMP_FIELD32(h.bmi.win.biBlueY);
            header.bmi.win.biBlueZ = BMP_FIELD32(h.bmi.win.biBlueZ);
            header.bmi.win.biGammaRed = BMP_FIELD32(h.bmi.win.biGammaRed);
            header.bmi.win.biGammaGreen = BMP_FIELD32(h.bmi.win.biGammaGreen);
            header.bmi.win.biGammaBlue = BMP_FIELD32(h.bmi.win.biGammaBlue);
        }
    }
}

/**
  \brief Reads the palette that follows the header into ARGB palette entries: an OS/2 file has 3 byte
         entries (alpha set to 255); a Windows file 4 byte ones, whose alpha is set to 255 when every
         entry has 0 there (the fourth byte is reserved in most files).
  \param info     The file's layout (type, colours).
  \param file     The file, at the palette.
  \param palette  Receives info->colours 4 byte entries.
*/
// 0x83452440
void BMPReadPalette(BMPInfo *info, rw::core::filesys::IFileStream *file, unsigned char *palette)




{
    if (info->colours != 0)
    {
        if (info->type == BMPTYPE_OS2)
        {
            unsigned char pal[256 * 3];

            file->Read(pal, info->colours * 3);
            for (int i = 0; i < info->colours; ++i)
            {
                palette[i * 4 + 0] = pal[i * 3 + 0];
                palette[i * 4 + 1] = pal[i * 3 + 1];
                palette[i * 4 + 2] = pal[i * 3 + 2];
                palette[i * 4 + 3] = 0xFF;
            }
        }
        else
        {
            bool noAlpha = true;

            file->Read(palette, info->colours * 4);
            for (int i = 0; i < info->colours; ++i)
            {
                if (palette[i * 4 + 3] != 0)
                {
                    noAlpha = false;
                }
            }

            if (noAlpha)
            {
                for (int i = 0; i < info->colours; ++i)
                {
                    palette[i * 4 + 3] = 0xFF;
                }
            }
        }
    }
}

/**
  \brief Reads one scan line into d: plain lines are copied (1 bit pixels expanded to 4 bit ones and
         4 bit pixels nibble-swapped, so that the first pixel of each byte is in its low nibble), RLE
         lines are decoded run by run; then the padding to 4 bytes is skipped.
  \param file     The file, at the line.
  \param d        Receives the pixels.
  \param linebuf  Scratch buffer for the bytes read (a padded line plus 32 bytes).
  \param bpp      Bits per pixel (15 for a 5:5:5 16 bit file).
  \param info     The file's layout (width, packed).
  \return         True when the last read succeeded.
*/
// 0x83452578: defined inline (the binary addresses its assert literals one by one, as in COMDAT code;
// Read<5> still calls it).
inline bool BMPreadline(rw::core::filesys::IFileStream *file, unsigned char *d, unsigned char *linebuf, int bpp,
                        BMPInfo *info)





















































{
    // s walks the bytes read; x counts the pixels decoded, count the bytes read (the file pads each
    // line to 4 bytes).
    unsigned char *s = linebuf;
    int x = 0;
    int count = 0;
    unsigned __int64 result;






    int width = info->width;
    int packed = info->packed;
    int bits = bpp;
    if (bpp == 15)
        bits = 16;

    if (packed == 0)
    {

        int rowbytes = (bits * width + 7) >> 3;


        result = file->Read(s, rowbytes);



        if (bpp == 1)  // 8 pixels of 1 bit to 4 bytes of two 4 bit pixels, the first of each pair low
        {
            for (int i = 0; i < rowbytes; ++i)
            {
                *d++ = ((*s >> 7) & 0x01) | ((*s >> 2) & 0x10);
                *d++ = ((*s >> 5) & 0x01) | (*s & 0x10);
                *d++ = ((*s >> 3) & 0x01) | ((*s << 2) & 0x10);
                *d++ = ((*s >> 1) & 0x01) | ((*s & 0x01) << 4);
                ++s;
            }
        }
        else
        {

            RwMemcpy(d, s, rowbytes);
        }

        count = rowbytes;


        if (bpp == 4)
        {
            // The first pixel of each byte goes to the low nibble.
            for (int i = 0; i < (width + 1) / 2; ++i)
            {

                *d = (*d << 4) | (*d >> 4);
                ++d;
            }
        }
    }
    else
    {
        // RLE: each run is a count byte, then the pixel value (an encoded run of count pixels) or, for a
        // count of 0, an escape: 0, 1 and 2 (end of line, end of bitmap, delta) end the line once
        // pixels were decoded, 3 or more give that many literal pixels, padded to 16 bits.





        do
        {
            file->Read(s, 1);
            ++count;

            int n = s[0];
            int literal;

            if (n != 0)
            {
                result = file->Read(s, 1);
                ++count;
                literal = 0;
            }
            else
            {
                result = file->Read(s, 1);
                ++count;
                n = s[0];

                if (n < 3)
                {
                    if (x != 0)
                    {
                        break;
                    }
                    continue;
                }

                int bytes = (n * bpp + 7) >> 3;
                bytes += bytes & 1;
                result = file->Read(s, bytes);
                count += bytes;
                literal = 1;
            }

            // s steps through a literal run's bytes; an encoded run repeats s[0].
            switch (bpp)
            {
                case 1:
                    // As in the binary: the source bit is bit (1 - i) & 1 of the byte, unmasked, and the
                    // destination bit 7 - x, not 7 - (x & 7).
                    for (int i = 0; i < n; ++i)
                    {
                        int shift = 7 - x;
                        *d = (unsigned char)((*d & ~(1 << shift)) | ((*s >> ((1 - i) & 1)) << shift));
                        d += ((x & 7) == 7);
                        s += ((i & 7) == 7) ? literal : 0;
                        ++x;
                    }
                    break;

                case 4:
                    // High nibble first in the file; low nibble first in d.
                    for (int i = 0; i < n; ++i)
                    {
                        unsigned char pixel = (*s >> ((4 - i * 4) & 4)) & 0x0F;
                        s += literal & i & 1;
                        *d = (unsigned char)((*d & (0x0F << ((4 - x * 4) & 4))) | (pixel << (4 * (x & 1))));
                        d += x & 1;
                        ++x;
                    }
                    break;

                case 8:
                    for (int i = 0; i < n; ++i)
                    {
                        *d++ = *s;
                        s += literal;
                        ++x;
                    }
                    break;

                case 24:
                    // The other two bytes of the first texel (also after a literal run, as in the binary).
                    result = file->Read(s + 1, 2);
                    count += 2;
                    for (int i = 0; i < n; ++i)
                    {
                        *d++ = s[2];
                        *d++ = s[1];
                        *d++ = s[0];
                        s += 3 * literal;
                        // As in the binary: 3 more, so a 24 bit run fills every other texel.
                        d += 3;
                        ++x;
                    }
                    break;

                default:
                    break;
            }
        }

























        while (x < width);
    }

    if (count & 3)
    {
        file->Read(s, -count & 3);
    }
    return result > 0;
}

/**
  \brief Chooses the image and palette formats for a file's pixel depth: P4 or P8 with an A8R8G8B8
         palette for 8 bits or less with colours, else A1R5G5B5 (15 bits, or 16 with a 5:5:5 green
         mask), R5G6B5, R8G8B8 or A8R8G8B8; another depth leaves format unchanged.
*/
// 0x83452A70
void IdentifyFormat(Image::Format &format, Image::Format &palformat, int bpp, int colours, unsigned int greenmask)




{
    palformat = Image::FORMAT_NA;
    if ((bpp <= 8) && (colours > 0))
    {
        if (bpp <= 4)
        {
            format = Image::FORMAT_P4;
        }
        else
        {
            format = Image::FORMAT_P8;
        }
        palformat = Image::FORMAT_A8R8G8B8;
    }
    else
    {
        switch (bpp)
        {
            case 15:
                format = Image::FORMAT_A1R5G5B5;
                break;
            case 16:
                if (greenmask == 0x3E0)
                {
                    format = Image::FORMAT_A1R5G5B5;
                }
                else
                {
                    format = Image::FORMAT_R5G6B5;
                }
                break;
            case 24:
                format = Image::FORMAT_R8G8B8;
                break;
            case 32:
                format = Image::FORMAT_A8R8G8B8;
                break;
        }
    }
}

} // namespace

/**
  \brief Opens the module for a BMP file: allocates its state (a BMPInfo, filled by ReadMeta).
  \param file    The BMP file (read by ReadMeta).
  \param handle  The reader's handle.
  \return        0.
*/
// 0x83479EA0
template <>
int ReadOpen<5>(rw::core::filesys::IFileStream * /* file */, ReaderHandle *handle)





{
    rw::ResourceDescriptor stateDesc(sizeof(BMPInfo), 4);
    rw::Resource stateResource = Manager::GetAllocator()->Allocate(stateDesc, "imageoperate");
    handle->SetModuleState(stateResource.GetMemoryResource());
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(0);
    return 0;
}

/**
  \brief Gets the number of frames: a BMP file has one.
  \param handle      The reader's handle.
  \param framecount  Receives 1.
  \return            0.
*/
// 0x83452B80
template <>
int ReadFrameCount<5>(ReaderHandle & /* handle */, int *framecount)





{
    *framecount = 1;
    return 0;
}

/**
  \brief Reads the file and info headers into the module state (type, depth, size, compression,
         masks, pixel offset, orientation) and describes the image: size, format, palette format and
         palette size.
  \param handle           The reader's handle.
  \param framenum         The frame (0).
  \param imageDescriptor  Receives the description of the image.
  \param meta             Not used.
  \return                 0; -1 when the header cannot be read; -1000 for a frame other than 0.
*/
// 0x83452B90
template <>
int ReadMeta<5>(ReaderHandle &handle, int framenum, Image::Descriptor *imageDescriptor, Meta * /* meta */)






{
    BMPHeader header;
    BMPHeaderStruct hs;
    if (framenum > 0)
        return -1000;

    rw::core::filesys::IFileStream *file = handle.GetStream();
    rwASSERTM(file != 0, ("BMP: File stream is null"));
    file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    BMPInfo *info = static_cast<BMPInfo *>(handle.GetModuleState());
    info->type = BMPTYPE_WINDOWS;
    // The file header and the info header's size, then the rest of the info header.
    if (file->Read(&hs, BMP_FILEHEADERSIZE + 4) != 0)
    {
        int headerSize = BMP_FIELD32(hs.bmi.win.biSize);
        if (file->Read(hs.bmi.win.biWidth, headerSize - 4) != 0)
        {
            if (headerSize == BMP_OS2HEADERSIZE)
            {
                SwapHeader(hs, header, BMPTYPE_OS2);
                info->packed = 0;
                info->type = BMPTYPE_OS2;
                info->width = header.bmi.os2.bcWidth;
                info->height = header.bmi.os2.bcHeight;
                info->colours = 1 << header.bmi.os2.bcBitCount;
                info->bpp = header.bmi.os2.bcBitCount;
            }
            else
            {
                if ((BMP_FIELD32(hs.bmi.win.biCompression) == BMP_BI_BITFIELDS) && (headerSize == BMP_WINDOWSHEADERSIZE))
                {
                    // The three colour masks follow the header.
                    file->Read(hs.bmi.win.biRedMask, BMP_BITFIELDSSIZE);
                    SwapHeader(hs, header, BMPTYPE_WINDOWSBITFIELDS);
                    info->type = BMPTYPE_WINDOWSBITFIELDS;
                }
                else if (headerSize == BMP_WINDOWS4HEADERSIZE)
                {
                    SwapHeader(hs, header, BMPTYPE_WINDOWS4);
                    info->type = BMPTYPE_WINDOWS4;
                }
                else
                {
                    SwapHeader(hs, header, BMPTYPE_WINDOWS);
                    info->type = BMPTYPE_WINDOWS;
                }

                info->bpp = header.bmi.win.biBitCount;
                info->width = header.bmi.win.biWidth;
                info->height = header.bmi.win.biHeight;
                info->colours = header.bmi.win.biClrUsed;
                unsigned int compression = header.bmi.win.biCompression;
                info->packed = (compression == BMP_BI_RLE8) || (compression == BMP_BI_RLE4);
                info->dpm = header.bmi.win.biXPelsPerMeter;

                // A plain 16 bit Windows 3.x file is 5:5:5.
                if ((info->type == BMPTYPE_WINDOWS) && (info->bpp == 16) && (compression == BMP_BI_RGB))
                {
                    info->bpp = 15;
                }
            }
            // The colour masks: from the header, else the defaults for 15 and 32 bits.
            if (info->type >= BMPTYPE_WINDOWS4)
            {
                info->biRedMask = header.bmi.win.biRedMask;
                info->biGreenMask = header.bmi.win.biGreenMask;
                info->biBlueMask = header.bmi.win.biBlueMask;
                if ((info->type == BMPTYPE_WINDOWS4) && (info->bpp == 32))
                {
                    info->biAlphaMask = header.bmi.win.biAlphaMask;
                }
                else
                {
                    info->biAlphaMask = 0;
                }
            }
            else if (info->bpp == 15)
            {
                info->biRedMask = 0x7C00;
                info->biGreenMask = 0x03E0;
                info->biBlueMask = 0x001F;
                info->biAlphaMask = 0;
            }
            else if (info->bpp == 32)
            {
                info->biRedMask = 0x00FF0000;
                info->biGreenMask = 0x0000FF00;
                info->biBlueMask = 0x000000FF;
                info->biAlphaMask = 0;
            }

            if ((info->bpp <= 8) && (info->colours == 0))
            {
                info->colours = 1 << info->bpp;
            }

            // The pixels follow the headers and the palette when the file does not say where they are.
            info->offset = header.bfOffbits;
            if (info->offset == 0)
            {
                if (info->type == BMPTYPE_OS2)
                {
                    info->offset = BMP_FILEHEADERSIZE + BMP_OS2HEADERSIZE;
                    if (info->bpp <= 8)
                    {
                        info->offset += 3 * info->colours;
                    }
                }
                else if (info->type == BMPTYPE_WINDOWS4)
                {
                    info->offset = BMP_FILEHEADERSIZE + BMP_WINDOWS4HEADERSIZE;
                }
                else if (info->type == BMPTYPE_WINDOWSBITFIELDS)
                {
                    info->offset = BMP_FILEHEADERSIZE + BMP_WINDOWSHEADERSIZE + BMP_BITFIELDSSIZE;
                }
                else
                {
                    info->offset = BMP_FILEHEADERSIZE + BMP_WINDOWSHEADERSIZE;
                    if (info->bpp <= 8)
                    {
                        info->offset += 4 * info->colours;
                    }
                }
            }

            // A positive height is a bottom-up file.
            info->isUpsideDown = true;
            if (info->height < 0)
            {
                info->isUpsideDown = false;
                info->height = -info->height;
            }

            imageDescriptor->SetWidth(info->width);
            imageDescriptor->SetHeight(info->height);
            IdentifyFormat(info->format, info->palformat, info->bpp, info->colours, info->biGreenMask);
            if (ImageFormatInfo::GetDataType(info->format) == Image::DATATYPE_INDEXED)
            {
                imageDescriptor->SetNumPaletteEntries(info->colours);
            }
            imageDescriptor->SetFormat(info->format);
            imageDescriptor->SetPaletteFormat(info->palformat);

            // Read starts at the palette.
            info->pos = file->Tell();
            return 0;
        }
    }

    return -1;
}

/**
  \brief Reads the palette and the pixels (bottom-up files from the last row up), then converts the
         little-endian pixels to the host's order and sets the alpha of A8R8G8B8 and A1R5G5B5 images
         without an alpha mask to opaque.
  \param handle  The reader's handle.
  \param image   Receives the pixels (allocated from the descriptor ReadMeta gave).
  \return        0; -1 when the byte swap fails; -1004 when the image cannot be locked.
*/
// 0x83489B28
template <>
int Read<5>(ReaderHandle &handle, int /* framenum */, Image &image)
{
    Image::Locked lock;

    rw::core::filesys::IFileStream *file = handle.GetStream();
    BMPInfo *info = static_cast<BMPInfo *>(handle.GetModuleState());

    if (image.Lock(Image::LOCK_WRITE, lock, 0) < 0)
    {
        return -1004;
    }

    file->Seek(info->pos, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    if (image.IsIndexed())
    {
        BMPReadPalette(info, file, static_cast<unsigned char *>(lock.palette));
    }
    file->Seek(info->offset, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);

    int bits = info->bpp;
    if (bits == 15)
        bits = 16;

    // A padded line, with room for the RLE decoder's overrun.
    rw::ResourceDescriptor linebufDesc((((info->width * bits + 31) >> 3) & ~3) + 32, 4);
    rw::Resource linebufResource = Manager::GetAllocator()->Allocate(linebufDesc, "imageoperate");
    unsigned char *linebuf = static_cast<unsigned char *>(linebufResource.GetMemoryResource());
    unsigned int pitch = image.GetPitch(0);

    if (linebuf != NULL)
    {
        // Once a line fails, the rest are not read.
        int ok = 1;

        if (info->isUpsideDown)
        {
            unsigned char *d = static_cast<unsigned char *>(lock.pixels) + (info->height - 1) * pitch;
            for (int y = 0; y < info->height; ++y)
            {
                if (ok)
                {
                    ok = BMPreadline(file, d, linebuf, info->bpp, info);
                }
                d -= pitch;
            }
        }
        else
        {
            unsigned char *d = static_cast<unsigned char *>(lock.pixels);
            for (int y = info->height; y > 0; --y)
            {
                if (ok)
                {
                    ok = BMPreadline(file, d, linebuf, info->bpp, info);
                }
                d += pitch;
            }
        }

        Manager::GetAllocator()->FreeMemoryResource(linebuf);
    }

    image.Unlock(lock);

    // The file's pixels are little-endian.
    image.GetImageDescriptor().SetEndianness(Image::ENDIAN_LITTLE);
    bool swapped = Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_HOST) >= 0;
    if (swapped)
    {
        if (image.Lock(Image::LOCK_WRITE, lock, 0) < 0)
        {
            return -1004;
        }

        unsigned char *pixels = static_cast<unsigned char *>(lock.pixels);
        if ((image.GetFormat() == Image::FORMAT_A8R8G8B8) && (info->biAlphaMask == 0))
        {
            unsigned char *p = pixels;
            for (int i = info->height * info->width; i != 0; --i)
            {
                *p = 0xFF;
                p += 4;
            }
        }
        if ((image.GetFormat() == Image::FORMAT_A1R5G5B5) && (info->biAlphaMask == 0))
        {
            unsigned char *p = pixels;
            for (int i = info->height * info->width; i != 0; --i)
            {
                *reinterpret_cast<unsigned short *>(p) |= 0x8000;
                p += 2;
            }
        }

        image.Unlock(lock);
    }

    return swapped ? 0 : -1;
}

/**
  \brief Closes the module: frees its state.
  \param handle  The reader's handle.
  \return        0.
*/
// 0x83466040
template <>
int ReadClose<5>(ReaderHandle &handle)






{
    void *state = handle.GetModuleState();

    if (state != NULL)
    {
        Manager::GetAllocator()->Free(rw::Resource(state));
    }

    return 0;
}

/**
  \brief Gets the About of the module.
  \return  ModuleBmpAboutObject.
*/
// 0x83452FC0
template <>
const IAbout *About<5>()

{
    return &ModuleBmpAboutObject;
}

/**
  \brief Tells whether a file is a BMP file: it starts with "BM", and its size field is at least the
         stream's size less the header read.
  \param file  The file.
  \return      The confidence: 100 for a BMP file, 80 when only "BM" matches, else 0.
*/
// 0x83452FD0
template <>
int ReadMatch<5>(rw::core::filesys::IFileStream *file)



{
    BMPHeaderStruct hs;
    BMPHeader bmpheader;

    int confidence = 0;

    file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    if ((file->Read(&hs, BMP_FILEHEADERSIZE + 4) != 0) && (hs.bfType[0] == 'B') && (hs.bfType[1] == 'M'))
    {
        confidence = 80;
        SwapHeader(hs, bmpheader, BMP_FIELD32(hs.bmi.win.biSize) == BMP_OS2HEADERSIZE);
        if (bmpheader.bfSize >= file->Size() - (BMP_FILEHEADERSIZE + 4))
        {
            confidence = 100;
        }
    }

    return confidence;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
