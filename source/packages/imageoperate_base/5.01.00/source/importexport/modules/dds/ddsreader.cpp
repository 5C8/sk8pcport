// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The DDS image reader module (module ID 3): reads DirectDraw Surface files (2D textures with their
/// mipmaps, cube maps face by face, volume textures; the pixel formats of ddscommon.cpp's table, P8
/// with its palette), and its About (DdsAbout).
///
/// The asserts and messages pass __LINE__: the functions sit on their lines of the original source
/// (the PDB's), so the line numbers are the ones the game passes.

#include "rw/graphics/imageoperate/iabout.h"
#include "rw/graphics/imageoperate/image.h"
#include "private_ddscommon.h"

#include "rw/core/debug/debug.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/ddsreader.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/imagereaderinternals.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/imagereader.h"

/// Byte swaps a little-endian 32 bit field of a DDS_HEADER in place.
#define DDS_SWAP32(field)                                                                                  \
    ((field) = ((((((unsigned int)((unsigned char *)&(field))[3] << 8) | ((unsigned char *)&(field))[2]) << 8) | \
                 ((unsigned char *)&(field))[1]) << 8) | ((unsigned char *)&(field))[0])

/// The signatures a DDS file starts with: "DDS ", and a second one the module also accepts.
/// Swaps two bytes in place (exclusive-or swap).
#define DDS_XORSWAP(a, b) ((a) ^= (b), (b) ^= (a), (a) ^= (b))

#define DDS_MAGIC 0x44445320u
#define DDS_MAGIC_ALT 0x91910000u

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Decodes the little-endian fields of a DDS header read from a file (the reserved words stay
         as read).
  \param header  The header.
*/
// 0x83453700
void SwapHeader(DDS_HEADER &header)

















































{
    DDS_SWAP32(header.dwSize);
    DDS_SWAP32(header.dwHeaderFlags);
    DDS_SWAP32(header.dwHeight);
    DDS_SWAP32(header.dwWidth);
    DDS_SWAP32(header.dwPitchOrLinearSize);
    DDS_SWAP32(header.dwDepth);
    DDS_SWAP32(header.dwMipMapCount);
    DDS_SWAP32(header.dwSurfaceFlags);
    DDS_SWAP32(header.dwCubemapFlags);
    DDS_SWAP32(header.ddspf.dwSize);
    DDS_SWAP32(header.ddspf.dwFlags);
    DDS_SWAP32(header.ddspf.dwFourCC);
    DDS_SWAP32(header.ddspf.dwRGBBitCount);
    DDS_SWAP32(header.ddspf.dwRBitMask);
    DDS_SWAP32(header.ddspf.dwGBitMask);
    DDS_SWAP32(header.ddspf.dwBBitMask);
    DDS_SWAP32(header.ddspf.dwABitMask);
}

/// The About of the DDS image module (DirectDraw Surface, author Microsoft, extension .dds): module ID 3,
/// version 10000, a streaming TEXTURE format with mipmaps and several sizes, import and export of the
/// formats of gImageFormatDDSData, no size limit.
class DdsAbout : public IAbout
{




    virtual unsigned int GetModuleID() const { return 3; }                             // 0x83466430
    virtual int GetVersion() const { return 10000; }                                   // 0x83466438
    virtual IAbout::ModuleType GetModuleType() const { return TEXTURE; }               // 0x83466440
    virtual bool CanImport() const { return true; }                                    // 0x83466448
    virtual bool CanExport() const { return true; }                                    // 0x83466450
    virtual bool IsMultifile() const { return false; }                                 // 0x83466458
    virtual bool SupportsMultiframe() const { return false; }                          // 0x83466460
    virtual bool SupportsMultiSize() const { return true; }                            // 0x83466468
    virtual bool IsStreamingFormat() const { return true; }                            // 0x83466470
    virtual bool SupportsMipmaps() const { return true; }                              // 0x83466478
    virtual int MaxColours() const { return 0; }                                       // 0x83466480
    virtual int MaxNameLength() const { return 0; }                                    // 0x83466488
    virtual int DefaultQuality() const { return 100; }                                 // 0x83466490
    virtual int MaxAlphaBits() const { return 8; }                                     // 0x83466498
    virtual int MaxRedBits() const { return 8; }                                       // 0x834664A0
    virtual int MaxGreenBits() const { return 8; }                                     // 0x834664A8
    virtual int MaxBlueBits() const { return 8; }                                      // 0x834664B0
    virtual int MaxWidth() const { return 0x7FFFFFFF; }                                // 0x834664B8
    virtual int MaxHeight() const { return 0x7FFFFFFF; }                               // 0x834664C8
    virtual int GetExtensionCount() const { return 1; }                                // 0x834664D8
    virtual const char *GetAuthor() const { return "Microsoft"; }                      // 0x834664E0
    virtual const char *GetAcronym() const { return "DDS"; }                           // 0x834664F0
    virtual const char *GetName() const { return "Dds"; }                              // 0x83466500
    virtual const char *GetLongName() const { return "DirectDraw Surface"; }           // 0x83466510
    virtual const char *GetExtension(int /* index */) const { return ".dds"; }         // 0x83466520

    // 0x83466530: tells whether the module reads and writes a format (one of gImageFormatDDSData's).
    virtual bool IsSupported(const Image::Format &type) const { return DDS_IsSupported(type); }





    // 0x83466570: gets the number of formats the module reads and writes.
    virtual int GetNumImageTypes() const
    {
        return DDS_GetNumImageTypes();
    }

    /// \brief Gets a format the module reads and writes (index 0 to GetNumImageTypes() - 1).
    // 0x83466578
    virtual Image::Format GetImageType(int index) const
    {

        rwASSERT(index >=0 && index < DDS_GetNumImageTypes());
        return DDS_GetImageType(index);
    }
};
static DdsAbout ModuleDdsAboutObject;  // 0x841FBED8: dynamic initializer. The About of the module (About<3>).
/**
  \brief Reads the palette of a P8 image: 256 entries, red and blue swapped into the image's order.
  \param file   The stream, at the palette.
  \param image  The image.
  \return       0, or -1002 when the palette cannot be read.
*/
// 0x834539F0
int DDSReadPalette(rw::core::filesys::IFileStream *file, Image &image)
{
    if (image.GetFormat() == Image::FORMAT_P8)
    {
        if (file->Read(image.GetPalette(), 256 * 4) == 0)
            return -1002;
        // DDS palette entries have red and blue the other way round.
        unsigned char *palette = static_cast<unsigned char *>(image.GetPalette());
        for (int i = 0; i < 256; ++i, palette += 4)
        {
            DDS_XORSWAP(palette[0], palette[2]);
        }
    }
    return 0;
}

/**
  \brief Reads the pixel data of every mipmap level (every slice of a volume, every face of a cube
         map) into the image, one row of blocks at a time.
  \param file    The stream, at the pixel data.
  \param image   The image (its descriptor set up by ReadMeta).
  \param header  The decoded header; its cube map flags are used up face by face.
  \return        0.
*/
// 0x8348A3C8
int DDSReadFrameBuffer(rw::core::filesys::IFileStream *file, Image &image, DDS_HEADER &header)



{
    do
    {
        if (image.GetType() == Image::CUBEMAP)
        {
            // Each pass reads the next face the file has, in DDS order, and clears its flag.
            if (header.dwCubemapFlags & DDS_CUBEMAP_POSITIVEX)
            {
                image.SetActiveFace(Image::POSITIVE_X);
                header.dwCubemapFlags &= ~DDS_CUBEMAP_POSITIVEX;
            }
            else if (header.dwCubemapFlags & DDS_CUBEMAP_NEGATIVEX)
            {
                image.SetActiveFace(Image::NEGATIVE_X);
                header.dwCubemapFlags &= ~DDS_CUBEMAP_NEGATIVEX;
            }
            else if (header.dwCubemapFlags & DDS_CUBEMAP_POSITIVEY)
            {
                image.SetActiveFace(Image::POSITIVE_Y);
                header.dwCubemapFlags &= ~DDS_CUBEMAP_POSITIVEY;
            }
            else if (header.dwCubemapFlags & DDS_CUBEMAP_NEGATIVEY)
            {
                image.SetActiveFace(Image::NEGATIVE_Y);
                header.dwCubemapFlags &= ~DDS_CUBEMAP_NEGATIVEY;
            }
            else if (header.dwCubemapFlags & DDS_CUBEMAP_POSITIVEZ)
            {
                image.SetActiveFace(Image::POSITIVE_Z);
                header.dwCubemapFlags &= ~DDS_CUBEMAP_POSITIVEZ;
            }
            else if (header.dwCubemapFlags & DDS_CUBEMAP_NEGATIVEZ)
            {
                // The last face: the binary clears every flag here.
                image.SetActiveFace(Image::NEGATIVE_Z);
                header.dwCubemapFlags = 0;
            }
            else
            {
                return 0;
            }
        }

        ImageFormatInfo::BlockDesc blockDesc;
        ImageFormatInfo::GetBlockDescription(&blockDesc, image.GetFormat());

        int numLevels = image.GetNumMipmapLevels();
        for (int level = 0; level < numLevels; ++level)
        {
            unsigned int numBlockRows =
                ((image.GetHeight() >> level) + blockDesc.numVerticalPixels - 1) / blockDesc.numVerticalPixels;
            if (numBlockRows == 0)
                numBlockRows = 1;
            unsigned int numBlockColumns =
                ((image.GetWidth() >> level) + blockDesc.numHorizontalPixels - 1) / blockDesc.numHorizontalPixels;
            if (numBlockColumns == 0)
                numBlockColumns = 1;
            unsigned int pitch = image.GetPitch(level);

            Image::Locked lock;
            image.Lock(Image::LOCK_WRITE, lock, level);

            // A volume level holds lock.volumeDepth slices, sliceOffset bytes apart.
            unsigned int numSlices = (image.GetType() == Image::VOLUME) ? lock.volumeDepth : 1;
            unsigned char *slice = static_cast<unsigned char *>(lock.pixels);
            for (unsigned int s = 0; s < numSlices; ++s)
            {
                unsigned char *row = slice;
                for (unsigned int y = 0; y < numBlockRows; ++y)
                {
                    file->Read(row, blockDesc.sizeInBytes * numBlockColumns);
                    row += pitch;
                }
                slice += lock.sliceOffset;
            }

            image.Unlock(lock);
        }
    }
    while ((image.GetType() == Image::CUBEMAP) && (header.dwCubemapFlags != 0));

    return 0;
}

/// \brief Opens the reader: a DDS file holds one frame (the stream is the handle's).
// 0x83453B20
template <>
int ReadOpen<3>(rw::core::filesys::IFileStream * /* file */, ReaderHandle *handle)


















{
    handle->SetModuleState(NULL);
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(1);
    return 0;
}

/// \brief Gets the number of frames: 1.
// 0x83453B40
template <>
int ReadFrameCount<3>(ReaderHandle & /* handle */, int *framecount)

{
    *framecount = 1;
    return 0;
}

/**
  \brief Reads the header and fills the image descriptor: type (cube map, volume), size, mipmap
         levels and the format of the pixel format block (P8 with a 256 entry A8R8G8B8 palette).
  \param handle           The reader's handle.
  \param framenum         The frame, 0.
  \param imageDescriptor  The descriptor to fill.
  \return                 0; -1000 for another frame, -1001 for a header without the required
                          fields, -1 for a pixel format the module does not support.
*/
// 0x83453B50
template <>
int ReadMeta<3>(ReaderHandle &handle, int framenum, Image::Descriptor *imageDescriptor, Meta * /* meta */)




{
    DDS_HEADER header;
    Image::Format imageFormat;

    if (framenum != 0)
        return -1000;

    rw::core::filesys::IFileStream *file = handle.GetStream();



    rwASSERTM(file != 0, ("DDS: File stream is null"));
    // The header follows the four byte signature.
    file->Seek(4, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    file->Read(&header, sizeof(header));
    SwapHeader(header);

    if ((header.dwHeaderFlags & (DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT)) == 0)
        return -1001;

    bool isCubemap = (header.dwSurfaceFlags & DDSCAPS_COMPLEX) && (header.dwCubemapFlags & DDS_CUBEMAP_ALLFACES);
    if (isCubemap)
        imageDescriptor->SetType(Image::CUBEMAP);
    bool isVolume = (header.dwHeaderFlags & DDSD_DEPTH) != 0;
    if (isVolume)
    {
        imageDescriptor->SetType(Image::VOLUME);
        imageDescriptor->SetNumVolumeSlices(header.dwDepth);
    }
    imageDescriptor->SetNumMipmapLevels((header.dwHeaderFlags & DDSD_MIPMAPCOUNT) ? header.dwMipMapCount : 1);
    imageDescriptor->SetWidth(header.dwWidth);
    imageDescriptor->SetHeight(header.dwHeight);

    imageFormat = Image::FORMAT_NA;
    ImageFormatFromDDSHeader(imageFormat, header.ddspf.dwFlags, header.ddspf.dwFourCC, header.ddspf.dwRGBBitCount,
                             header.ddspf.dwABitMask, header.ddspf.dwRBitMask, header.ddspf.dwGBitMask,
                             header.ddspf.dwBBitMask);
    if (imageFormat == Image::FORMAT_NA)
    {
























        rwMESSAGE(("This image format is not yet supported."));
        return -1;
    }

    imageDescriptor->SetFormat(imageFormat);
    if (imageFormat == Image::FORMAT_P8)
    {
        imageDescriptor->SetPaletteFormat(Image::FORMAT_A8R8G8B8);
        imageDescriptor->SetNumPaletteEntries(256);
    }
    return 0;
}

/// \brief Reads palette and pixels into image, swapped to host order: < 0 on a read error, else 1 if the swap succeeded.
// 0x8348A6A0
template <>
int Read<3>(ReaderHandle &handle, int /* framenum */, Image &image)
{
    DDS_HEADER header;

    rw::core::filesys::IFileStream *file = handle.GetStream();
    file->Seek(4, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    file->Read(&header, sizeof(header));
    SwapHeader(header);

    int result = DDSReadPalette(file, image);
    if (result >= 0)
    {
        result = DDSReadFrameBuffer(file, image, header);
        if (result >= 0)
        {
            // The file's pixels are little-endian.
            image.GetImageDescriptor().SetEndianness(Image::ENDIAN_LITTLE);
            result = Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_HOST) >= 0;
        }
    }
    return result;
}

/// \brief Closes the reader: nothing to free.
// 0x83453D60
template <>
int ReadClose<3>(ReaderHandle & /* handle */)








{
    return 0;
}

/// \brief Gets the About of the module.
// 0x83453D68
template <>
const IAbout *About<3>()
{
    return &ModuleDdsAboutObject;
}

/// \brief Match confidence: 100 for a signature and a header with <= 128 slices and <= 32 levels, 95 for the signature.
// 0x83453D78
template <>
int ReadMatch<3>(rw::core::filesys::IFileStream *file)
{
    unsigned int ddsbuf;
    DDS_HEADER header;
    int confidence = 0;

    file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    if ((file->Read(&ddsbuf, 4) != 0) && ((ddsbuf == DDS_MAGIC_ALT) || (ddsbuf == DDS_MAGIC)))
    {
        confidence = 95;
        if (file->Read(&header, sizeof(header)) != 0)
        {
            SwapHeader(header);
            if ((header.dwDepth <= 128) && (header.dwMipMapCount <= 32))
                confidence = 100;
        }
    }
    return confidence;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
