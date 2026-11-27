// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The TGA image reader module (module ID 1): reads Truevision Targa files (colour-mapped, true colour
/// and grey, raw or run-length encoded; 8, 15, 16, 24 and 32 bit pixels; any origin corner), and its
/// About (TgaAbout).
///
/// The asserts pass __LINE__: the functions that have them sit on their lines of the original source
/// (the PDB's), so the line numbers are the ones the game passes.

#include "rw/graphics/imageoperate/iabout.h"
#include "private_tgacommon.h"

#include "rw/core/debug/debug.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/imagereaderinternals.h"
#include "rw/graphics/imageoperate/detail/metabuilder.h"
#include "rw/graphics/imageoperate/detail/metaelements_inl.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/imagereader.h"

/// Number of formats in TgaAbout::mSupportedFormats (named so in the binary's assert text).
#define TGA_FORMATS 4

/// A 16 bit little-endian field of a TGAHeaderStruct (char arrays) as an integer.
#define TGA_FIELD16(field) ((unsigned short)(((unsigned char)(field)[1] << 8) | (unsigned char)(field)[0]))

namespace rw {
namespace graphics {
namespace imageoperate {



































/**
  \brief Reads one line of pixels: raw, or run-length packets (a count byte, then one pixel repeated
         or count literal pixels) until the line is full.
  \param d        Receives the pixels.
  \param linebuf  A scratch buffer (the packet header byte is read into it).
  \param bpp      Bits per pixel (8, 15, 16, 24 or 32).
  \param packed   Non-zero for run-length encoded data.
  \return         The result of the last read (non-zero while data is read).
*/
// 0x83455DE8
static int TgaReadLine(rw::core::filesys::IFileStream *file, unsigned char *d, unsigned char *linebuf, int width, int bpp, int packed, int /* alphabits */)
{
    unsigned char pixel[4];
    int count = 0;
    unsigned __int64 result;

    if (packed == 0)
    {
        return static_cast<int>(file->Read(d, (((bpp + 7) & ~7) * width) >> 3));
    }

    do
    {
        result = file->Read(linebuf, 1);
        const int packet = linebuf[0];
        if ((packet & 0x80) != 0)
        {
            // A run: one pixel, n times.
            const int n = (packet & 0x7F) + 1;
            count += n;
            switch (bpp)
            {
            case 8:
                result = file->Read(pixel, 1);
                for (int i = 0; i < n; ++i)
                {
                    *d++ = pixel[0];
                }
                break;

            case 15:
            case 16:
                result = file->Read(pixel, 2);
                for (int i = 0; i < n; ++i)
                {
                    d[0] = pixel[0];
                    d[1] = pixel[1];
                    d += 2;
                }
                break;

            case 24:
                result = file->Read(pixel, 3);
                for (int i = 0; i < n; ++i)
                {
                    d[0] = pixel[0];
                    d[1] = pixel[1];
                    d[2] = pixel[2];
                    d += 3;
                }
                break;

            case 32:
                result = file->Read(pixel, 4);
                for (int i = 0; i < n; ++i)
                {
                    d[0] = pixel[0];
                    d[1] = pixel[1];
                    d[2] = pixel[2];
                    d[3] = pixel[3];
                    d += 4;
                }
                break;

            default:
                break;
            }
        }
        else
        {
            // n literal pixels.
            const int n = (packet & 0x7F) + 1;
            const int size = (((bpp + 7) & ~7) * n) >> 3;
            count += n;
            result = file->Read(d, size);
            d += size;
        }
    }
    while (count < width);

    return static_cast<int>(result);
}

/// \brief Decodes the little-endian fields of a file header into the module state.
// 0x83456080
static void SwapHeader(TGAHeaderStruct &header, TGAModule &hdr)
{
    hdr.mWidth = TGA_FIELD16(header.mWidth);
    hdr.mHeight = TGA_FIELD16(header.mHeight);
    hdr.mColorMapStart = TGA_FIELD16(header.mColorMapStart);
    hdr.mColorMapLength = TGA_FIELD16(header.mColorMapLength);
    hdr.mXStart = TGA_FIELD16(header.mXStart);
    hdr.mYStart = TGA_FIELD16(header.mYStart);
    hdr.mColorMapType = header.mColorMapType;
    hdr.mColorMapBits = header.mColorMapBits;
    hdr.mIdentSize = header.mIdentSize;
    hdr.mDescriptor = header.mDescriptor;
    hdr.mBits = header.mBits;
    hdr.mImageType = header.mImageType;
}

// 0x83456130: mirrors a line of pixels (bpp bits each) left to right, for a right-to-left file.
static void TgaFlipLine(unsigned char *linebase, int width, int bpp)
{
    const int bypp = bpp >> 3;
    unsigned char *left = linebase;
    unsigned char *right = linebase + (width - 1) * bypp;

    for (int i = 0; i < (width >> 1); ++i)
    {
        // Both ends step before the swap, and the bytes of the left pixel are walked backwards: the
        // pixels are not mirrored exactly (binary bug, kept).
        left += bypp;
        right -= bypp;
        unsigned char *l = left;
        unsigned char *r = right;
        for (int j = 0; j < bypp; ++j)
        {
            const unsigned char t = *l;
            *l-- = *r;
            *r++ = t;
        }
    }
}




/// \brief Reads the colour map (15/16, 24 or 32 bit entries, as they are) into the palette; returns its size.
// 0x834561B0
static int ReadPalette(Image &image, TGAModule *hdr, rw::core::filesys::IFileStream *file)
{
    void *pal = image.GetPalette();

    rwASSERTM(pal != 0, ("Image palette pointer is null"));
    if (hdr->mBits >= 15)
    {
        return 0;
    }

    const int entries = hdr->mColorMapLength;
    if (hdr->mColorMapType == 0)
        return 0;

    int size;
    switch (hdr->mColorMapBits)
    {
    case 15:
    case 16:
        size = entries * 2;
        file->Read(pal, size);
        break;

    case 24:
        size = entries * 3;
        file->Read(pal, size);
        break;

    case 32:
        size = entries * 4;
        file->Read(pal, size);
        break;

    default:
        return 0;
    }

    return size;
}


/// The About of the TGA image module (Targa, Truevision Inc.): module ID 1, a streaming format; imports and exports
/// single images of mSupportedFormats, up to 65535 x 65535, no mipmaps; extensions "tga", "vda", "icb", "vst".
class TgaAbout : public IAbout
{
    static const Image::Format mSupportedFormats[4];
    virtual unsigned int GetModuleID() const { return 1; }                             // 0x83467560
    virtual int GetVersion() const { return 10000; }                                   // 0x83467568
    virtual IAbout::ModuleType GetModuleType() const { return TEXTURE; }               // 0x83467570
    virtual bool CanImport() const { return true; }                                    // 0x83467578
    virtual bool CanExport() const { return true; }                                    // 0x83467580
    virtual bool IsMultifile() const { return false; }                                 // 0x83467588
    virtual bool SupportsMultiframe() const { return false; }                          // 0x83467590
    virtual bool SupportsMultiSize() const { return true; }                            // 0x83467598
    virtual bool IsStreamingFormat() const { return true; }                            // 0x834675A0
    virtual bool SupportsMipmaps() const { return false; }                             // 0x834675A8
    virtual int MaxColours() const { return 0; }                                       // 0x834675B0
    virtual int MaxNameLength() const { return 0; }                                    // 0x834675B8
    virtual int DefaultQuality() const { return 100; }                                 // 0x834675C0
    virtual int MaxAlphaBits() const { return 8; }                                     // 0x834675C8
    virtual int MaxRedBits() const { return 8; }                                       // 0x834675D0
    virtual int MaxGreenBits() const { return 8; }                                     // 0x834675D8
    virtual int MaxBlueBits() const { return 8; }                                      // 0x834675E0
    virtual int MaxWidth() const { return 0xFFFF; }                                    // 0x834675E8
    virtual int MaxHeight() const { return 0xFFFF; }                                   // 0x834675F8
    virtual int GetExtensionCount() const { return 4; }                                // 0x83467608
    virtual const char *GetAuthor() const { return "Truevision Inc."; }                // 0x83467610
    virtual const char *GetAcronym() const { return "TGA"; }                           // 0x83467620
    virtual const char *GetName() const { return "Tga"; }                              // 0x83467630
    virtual const char *GetLongName() const { return "Targa"; }                        // 0x83467640

    virtual const char *GetExtension(int index) const;

    virtual bool IsSupported(const Image::Format &type) const;

    virtual int GetNumImageTypes() const;

    virtual Image::Format GetImageType(int index) const;
};

/// The formats the module reads and writes.
const Image::Format TgaAbout::mSupportedFormats[4] = { Image::FORMAT_L8, Image::FORMAT_R8G8B8, Image::FORMAT_A1R5G5B5, Image::FORMAT_A8R8G8B8 };


/// \brief Gets one of the module's file extensions (index 0 to 3; NULL for 4).
// 0x83456348
const char *TgaAbout::GetExtension(int index) const
{
    // 4 passes the check and gives NULL.
    rwASSERT(index>=0&&index<=4);
    switch (index)
    {
    case 0: return "tga";
    case 1: return "vda";
    case 2: return "icb";
    case 3: return "vst";
    default: return NULL;
    }
}

/// \brief Tells whether the module reads and writes a format (one of mSupportedFormats).
// 0x83456418
bool TgaAbout::IsSupported(const Image::Format &type) const
{
    for (int i = 0; i < TGA_FORMATS; ++i)
    {
        if (type == mSupportedFormats[i])
        {
            return true;
        }
    }

    return false;
}

// 0x83456458: gets the number of formats the module reads and writes.
int TgaAbout::GetNumImageTypes() const
{
    return TGA_FORMATS;
}

/// \brief Gets a format the module reads and writes (index 0 to TGA_FORMATS - 1).
// 0x83456460
Image::Format TgaAbout::GetImageType(int index) const
{
    // index counts from 0 to GetNumImageTypes() - 1.
    rwASSERT(index>=0&&index<TGA_FORMATS);
    return mSupportedFormats[index];
}

static TgaAbout ModuleTgaAboutObject;  // 0x841FBF18: dynamic initializer. The About of the module (About<1>).





/// \brief Opens a TGA file: allocates the module state (the decoded header).
// 0x8347C8C8
template <>
int ReadOpen<1>(rw::core::filesys::IFileStream * /* file */, ReaderHandle *handle)
{
    rw::ResourceDescriptor stateDesc(sizeof(TGAModule), 4);
    rw::Resource stateResource = Manager::GetAllocator()->Allocate(stateDesc, "imageoperate");
    handle->SetModuleState(stateResource.GetMemoryResource());
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(0);
    return 0;
}





/// \brief Gets the number of frames: a TGA file has one.
// 0x834564E0
template <>
int ReadFrameCount<1>(ReaderHandle & /* handle */, int *framecount)
{
    *framecount = 1;
    return 0;
}











/**
  \brief Reads the file header into the module state (packing, origin, alpha bits) and describes the
         image: size, format and palette format; meta gets the image offset and the compression.
  \param framenum         The frame (0).
  \param imageDescriptor  Receives the description of the image.
  \param meta             Receives the meta elements, or NULL.
  \return                 0; -1 when the header cannot be read; -1000 for a frame other than 0.
*/
// 0x8347C930
template <>
int ReadMeta<1>(ReaderHandle &handle, int framenum, Image::Descriptor *imageDescriptor, Meta *meta)
{
    TGAHeaderStruct header;
    TGAModule *hdr = static_cast<TGAModule *>(handle.GetModuleState());
    Image::Format format = Image::FORMAT_NA;
    Image::Format palformat = Image::FORMAT_NA;

    if (framenum != 0)
        return -1000;

    rw::core::filesys::IFileStream *file = handle.GetStream();

    rwASSERTM(file != 0, ("TGA: File stream is null"));
    file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    if (file->Read(&header, sizeof(TGAHeaderStruct)) == 0)
    {
        return -1;
    }

    SwapHeader(header, *hdr);

    // Image type bit 3: run-length encoded.
    hdr->mPacked = (hdr->mImageType & TGA_TYPE_RLE) != 0;

    // The image offset counts from the origin corner the descriptor gives.
    if ((hdr->mDescriptor & TGA_DESC_TOP) == 0)
    {
        hdr->mYStart = -hdr->mYStart;
    }

    if (hdr->mDescriptor & TGA_DESC_RIGHT)
    {
        hdr->mXStart = -hdr->mXStart;
    }

    hdr->mAlphaBits = hdr->mBits - 24;
    if ((hdr->mBits == 15) || (hdr->mBits == 16) ||
        ((hdr->mBits == 8) && (hdr->mColorMapType != 0) && ((hdr->mColorMapBits == 15) || (hdr->mColorMapBits == 16))))
    {
        // The descriptor's alpha bit count: 1 for an attribute bit.
        format = Image::FORMAT_A1R5G5B5;
        hdr->mAlphaBits = ((hdr->mDescriptor & TGA_DESC_ALPHABITS) == 1);
    }
    else if (hdr->mAlphaBits > 0)
    {
        if (hdr->mAlphaBits >= 8)
        {
            hdr->mAlphaBits = 8;
            format = Image::FORMAT_A8R8G8B8;
        }
    }
    else
    {
        hdr->mAlphaBits = 0;
        format = Image::FORMAT_R8G8B8;
    }

    if ((hdr->mImageType & 7) == TGA_TYPE_COLOURMAPPED)
    {
        format = Image::FORMAT_P8;
    }
    else if ((hdr->mImageType & 7) == TGA_TYPE_GREY)
    {
        format = Image::FORMAT_L8;
    }

    if ((hdr->mBits < 15) && (hdr->mColorMapType != 0))
    {
        switch (hdr->mColorMapBits)
        {
        case 15:
        case 16:
            hdr->mAlphaBits = 1;
            palformat = Image::FORMAT_A1R5G5B5;
            break;

        case 24:
            hdr->mAlphaBits = 0;
            palformat = Image::FORMAT_R8G8B8;
            break;

        case 32:
            hdr->mAlphaBits = 8;
            palformat = Image::FORMAT_A8R8G8B8;
            break;

        default:
            break;
        }
    }

    imageDescriptor->SetWidth(hdr->mWidth);
    imageDescriptor->SetHeight(hdr->mHeight);
    imageDescriptor->SetFormat(format);
    imageDescriptor->SetType(Image::NORMAL);
    imageDescriptor->SetNumVolumeSlices(1);
    imageDescriptor->SetNumMipmapLevels(1);
    imageDescriptor->SetNumPaletteEntries(hdr->mColorMapLength);
    imageDescriptor->SetPaletteFormat(palformat);

    if (meta != NULL)
    {
        MetaBuilder builder(meta, sizeof(MetaElementImageOffset) + sizeof(MetaElementCompressionType), NULL);
        static_cast<MetaElementImageOffset *>(builder.GetNextElementHeader(sizeof(MetaElementImageOffset)))
            ->Initialize(hdr->mXStart, hdr->mYStart);
        static_cast<MetaElementCompressionType *>(builder.GetNextElementHeader(sizeof(MetaElementCompressionType)))
            ->Initialize(hdr->mPacked ? COMPRESSION_RLEPIXEL : COMPRESSION_NONE);
        builder.Finish();
    }

    return 0;
}

/**
  \brief Reads the pixels (after the ident field and the colour map, which goes to the palette) line by
         line from the bottom up or the top down as the origin says, mirroring right-to-left lines.
  \return  0; -1 when a line cannot be read or the byte order swap fails.
*/
// 0x8348BE88
template <>
int Read<1>(ReaderHandle &handle, int /* framenum */, Image &image)
{
    rw::core::filesys::IFileStream *file = handle.GetStream();
    TGAModule *hdr = static_cast<TGAModule *>(handle.GetModuleState());
    int ok = 1;
    unsigned char *d = static_cast<unsigned char *>(image.GetPixelBuffer());

    file->Seek(sizeof(TGAHeaderStruct), rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    const int width = image.GetImageDescriptor().GetWidth();
    const int height = image.GetImageDescriptor().GetHeight();
    const int bits = hdr->mBits;
    const int alphabits = hdr->mAlphaBits;
    const int pitch = image.GetPitch(0);

    int offset = hdr->mIdentSize + sizeof(TGAHeaderStruct);
    if (hdr->mColorMapType != 0)
    {
        offset += ReadPalette(image, hdr, file);
    }

    file->Seek(offset, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);

    // A bottom-up file fills the image from its last line.
    int step;
    if (hdr->mDescriptor & TGA_DESC_TOP)
    {
        step = pitch;
    }
    else
    {
        step = -pitch;
        d += (height - 1) * pitch;
    }

    rw::ResourceDescriptor linebufDesc((((bits + 7) & ~7) * width) >> 3, 4);
    rw::Resource linebufResource = Manager::GetAllocator()->Allocate(linebufDesc, "imageoperate");
    unsigned char *linebuf = static_cast<unsigned char *>(linebufResource.GetMemoryResource());
    if (linebuf != NULL)
    {
        for (int y = 0; (y < height) && ok; ++y, d += step)
        {
            ok = TgaReadLine(file, d, linebuf, width, bits, hdr->mPacked, alphabits);
            if (hdr->mDescriptor & TGA_DESC_RIGHT)
            {
                TgaFlipLine(d, width, (bits == 15) ? 16 : bits);
            }
        }

        Manager::GetAllocator()->Free(rw::Resource(linebuf));
        if (!ok)
        {
            return -1;
        }
    }

    // The file's pixels are little-endian.
    image.GetImageDescriptor().SetEndianness(Image::ENDIAN_LITTLE);
    return (Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_HOST) < 0) ? -1 : 0;
}













/// \brief Closes the reader: frees the module state.
// 0x834676A8
template <>
int ReadClose<1>(ReaderHandle &handle)
{
    void *state = handle.GetModuleState();
    if (state != NULL)
    {
        Manager::GetAllocator()->Free(rw::Resource(state));
    }

    return 0;
}


/// \brief Gets the About of the module (ModuleTgaAboutObject).
// 0x834564F0
template <>
const IAbout *About<1>()
{
    return &ModuleTgaAboutObject;
}

/// \brief Confidence that a stream is a TGA file: 100 for a valid header with plausible fields, 60 for a valid one.
// 0x83456500
template <>
int ReadMatch<1>(rw::core::filesys::IFileStream *file)
{
    TGAHeaderStruct header;
    int confidence = 0;

    file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    if (file->Read(&header, sizeof(TGAHeaderStruct)) != 0)
    {
        const int colorMapStart = TGA_FIELD16(header.mColorMapStart);
        const int colorMapLength = TGA_FIELD16(header.mColorMapLength);
        const int xStart = TGA_FIELD16(header.mXStart);
        const int yStart = TGA_FIELD16(header.mYStart);
        const int width = TGA_FIELD16(header.mWidth);
        const int height = TGA_FIELD16(header.mHeight);
        const unsigned char imageType = header.mImageType;
        if ((static_cast<unsigned char>(header.mColorMapType) <= 1) &&
            (((imageType >= 1) && (imageType <= 3)) || ((imageType >= 9) && (imageType <= 11))) &&
            ((header.mBits == 8) || (header.mBits == 15) || (header.mBits == 16) || (header.mBits == 24) ||
             (header.mBits == 32)))
        {
            confidence = 60;
            if ((width >= 1) && (width <= 4096) && (height >= 1) && (height <= 2048) && (colorMapStart <= 255) &&
                (colorMapLength <= 256) && (static_cast<unsigned char>(header.mColorMapBits) <= 32) &&
                (xStart >= -2048) && (xStart <= 4096) && (yStart >= -1024) && (yStart <= 2048))
            {
                return 100;
            }
        }
    }

    return confidence;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
