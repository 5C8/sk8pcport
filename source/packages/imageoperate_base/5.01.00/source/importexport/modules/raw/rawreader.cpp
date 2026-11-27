// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The RAW image reader module (module ID 2): reads raw pixel files, a 4 byte header (width and height,
/// 16 bit little-endian) then the pixels: 24 bit BGR, 32 bit BGRA, or 32 bit float RGB or RGBA, told
/// apart by the file size. And its About (RawAbout).
///
/// The asserts pass __LINE__: the functions that have them sit on their lines of the original source
/// (the PDB's), so the line numbers are the ones the game passes.

#include "rw/graphics/imageoperate/iabout.h"

#include "rw/core/base/endianswap.h"
#include "rw/core/debug/debug.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/imagereaderinternals.h"
#include "rw/graphics/imageoperate/imagereader.h"

namespace rw {
namespace graphics {
namespace imageoperate {

namespace {

/// The size of the file header: width and height, 16 bits each. 64 bits wide: the file size comparisons in
/// ReadMatch are 64 bit signed ones.
const __int64 HeaderSize = 4;

/// A 16 bit little-endian value of the header.
#define RAW_FIELD16(p) ((unsigned short)((p)[1] << 8) | (unsigned short)(p)[0])

} // namespace


































/// The About of the RAW image module (raw pixel data): module ID 2, a streaming format; imports and exports single
/// images of the 3 formats in sSupportedFormats, up to 65535 x 65535, no mipmaps; extension "raw".
class RawAbout : public IAbout
{
    static const int NumRawFormats = 3; // 0x823688BC (a COMDAT, like the other in-class constants)
    static const Image::Format sSupportedFormats[3];

    virtual unsigned int GetModuleID() const { return 2; }                             // 0x834673F8
    virtual int GetVersion() const { return 10000; }                                   // 0x83467400
    virtual IAbout::ModuleType GetModuleType() const { return TEXTURE; }               // 0x83467408
    virtual bool CanImport() const { return true; }                                    // 0x83467410
    virtual bool CanExport() const { return true; }                                    // 0x83467418
    virtual bool IsMultifile() const { return false; }                                 // 0x83467420
    virtual bool SupportsMultiframe() const { return false; }                          // 0x83467428
    virtual bool SupportsMultiSize() const { return true; }                            // 0x83467430
    virtual bool IsStreamingFormat() const { return true; }                            // 0x83467438
    virtual bool SupportsMipmaps() const { return false; }                             // 0x83467440
    virtual int MaxColours() const { return 0; }                                       // 0x83467448
    virtual int MaxNameLength() const { return 0; }                                    // 0x83467450
    virtual int DefaultQuality() const { return 100; }                                 // 0x83467458
    virtual int MaxAlphaBits() const { return 8; }                                     // 0x83467460
    virtual int MaxRedBits() const { return 8; }                                       // 0x83467468
    virtual int MaxGreenBits() const { return 8; }                                     // 0x83467470
    virtual int MaxBlueBits() const { return 8; }                                      // 0x83467478
    virtual int MaxWidth() const { return 0xFFFF; }                                    // 0x83467480
    virtual int MaxHeight() const { return 0xFFFF; }                                   // 0x83467490
    virtual int GetExtensionCount() const { return 1; }                                // 0x834674A0
    virtual const char *GetAuthor() const { return "Erik Kiss"; }                      // 0x834674A8
    virtual const char *GetAcronym() const { return "RAW"; }                           // 0x834674B8
    virtual const char *GetName() const { return "Raw"; }                              // 0x834674C8
    virtual const char *GetLongName() const { return "Raw pixel data"; }               // 0x834674D8
    // 0x834674E8
    virtual const char *GetExtension(int /* index */) const { return "raw"; }

    virtual bool IsSupported(const Image::Format &type) const;

    virtual int GetNumImageTypes() const;

    virtual Image::Format GetImageType(int index) const;
};

/// The formats the module reads and writes.
const Image::Format RawAbout::sSupportedFormats[3] = { Image::FORMAT_R8G8B8, Image::FORMAT_A32B32G32R32F, Image::FORMAT_A8R8G8B8 };






/// \brief Tells whether the module reads and writes a format (one of sSupportedFormats).
// 0x83455968
bool RawAbout::IsSupported(const Image::Format &type) const
{
    for (int i = 0; i < NumRawFormats; ++i)
    {
        if (type == sSupportedFormats[i])
        {
            return true;
        }
    }

    return false;
}

// 0x834559A8: gets the number of formats the module reads and writes.
int RawAbout::GetNumImageTypes() const



{
    return NumRawFormats;
}

/// \brief Gets a format the module reads and writes (index 0 to NumRawFormats - 1).
// 0x834559B0
Image::Format RawAbout::GetImageType(int index) const

{
    // index counts from 0 to GetNumImageTypes() - 1.
    rwASSERT(index >= 0 && index < RawAbout::NumRawFormats);
    return sSupportedFormats[index];
}

static RawAbout ModuleRawAboutObject;  // 0x841FBF08: dynamic initializer. The About of the module (About<2>).




/// \brief Opens a RAW file: no module state; the stream is read in ReadMeta and Read.
// 0x83455A30
template <>
int ReadOpen<2>(rw::core::filesys::IFileStream * /* file */, ReaderHandle *handle)
{
    handle->SetModuleState(NULL);
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(0);
    return 0;
}

/// \brief Gets the number of frames: a RAW file has one.
// 0x83455A48
template <>
int ReadFrameCount<2>(ReaderHandle & /* handle */, int *framecount)
{
    *framecount = 1;
    return 0;
}













/// \brief Reads the header and describes the image: its size, and the format the data size gives (3 or 4 bytes per
///        pixel: R8G8B8, A8R8G8B8; 12 or 16: A32B32G32R32F). Returns 0 (also when the header cannot be read); -1
///        (format FORMAT_NA) for an unknown data size, -1000 for a frame other than 0.
// 0x83455A58
template <>
int ReadMeta<2>(ReaderHandle &handle, int framenum, Image::Descriptor *imageDescriptor, Meta * /* meta */)
{
    unsigned char rawheader[4];

    if (framenum != 0)
    {
        return -1000;
    }

    rw::core::filesys::IFileStream *file = handle.GetStream();
    // The header is read from the start.


    rwASSERTM(file != 0, ("RAW: File stream is null"));
    file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    if (file->Read(rawheader, 4) != 4)
    {
        return 0;
    }

    imageDescriptor->SetWidth(RAW_FIELD16(rawheader));
    imageDescriptor->SetHeight(RAW_FIELD16(rawheader + 2));

    const unsigned int dataSize = static_cast<unsigned int>(file->Size() - HeaderSize);
    const unsigned int pixelCount = imageDescriptor->GetHeight() * imageDescriptor->GetWidth();
    Image::Format format;
    if (dataSize == pixelCount * 3)
    {
        format = Image::FORMAT_R8G8B8;
    }
    else if (dataSize == pixelCount * 4)
    {
        format = Image::FORMAT_A8R8G8B8;
    }
    else if ((dataSize == pixelCount * 12) || (dataSize == pixelCount * 16))
    {
        format = Image::FORMAT_A32B32G32R32F;
    }
    else
    {
        imageDescriptor->SetFormat(Image::FORMAT_NA);
        return -1;
    }

    imageDescriptor->SetFormat(format);
    return 0;
}



/// \brief Reads the pixels (the format ReadMeta gave) and converts them in place: BGR(A) bytes to R8G8B8 or A8R8G8B8,
///        float RGB gets an opaque alpha; float data of a big-endian image is byte-swapped. Returns 0.
// 0x8347C3C8
template <>
int Read<2>(ReaderHandle &handle, int /* framenum */, Image &image)
{
    rw::core::filesys::IFileStream *file = handle.GetStream();
    const Image::Format format = image.GetFormat();
    const int width = image.GetImageDescriptor().GetWidth();
    const int height = image.GetImageDescriptor().GetHeight();

    // Bytes per pixel in the file.
    int bypp;
    if (format == Image::FORMAT_R8G8B8)
    {
        bypp = 3;
    }
    else if (format == Image::FORMAT_A8R8G8B8)
    {
        bypp = 4;
    }
    else
    {
        // 12 or 16, from the size of the data.








        rwASSERT(format == Image::FORMAT_A32B32G32R32F);
        rwASSERT(static_cast<int>(file->Size() - HeaderSize) % (width * height) == 0);
        bypp = static_cast<int>(file->Size() - HeaderSize) / width / height;
    }

    file->Seek(HeaderSize, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    unsigned char *data = static_cast<unsigned char *>(image.GetPixelBuffer());
    const int dataSize = bypp * height * width;
    file->Read(data, dataSize);

    switch (bypp)
    {
    case 3:
    {
        // BGR to RGB.
        unsigned char *pixel = data;
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                const unsigned char blue = pixel[2];
                pixel[2] = pixel[0];
                pixel[0] = blue;
                pixel += bypp;
            }
        }
        break;
    }

    case 4:
    {
        // BGRA bytes to ARGB.
        unsigned char *pixel = data;
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                ArgbTemplate<unsigned char, unsigned int, 255> temp;
                temp.Set(pixel[3], pixel[0], pixel[1], pixel[2]);
                *reinterpret_cast<ArgbTemplate<unsigned char, unsigned int, 255> *>(pixel) = temp;
                pixel += bypp;
            }
        }
        break;
    }

    case 12:
    {
        // Float RGB to RGBA, from the last pixel back (the data grows in place), with an opaque alpha
        // in the file's byte order.
        const int pixelCount = height * width;
        float OpaqueAlpha = 1.0f;
        rw::ForcedEndianSwap32(OpaqueAlpha);

        const float *src = reinterpret_cast<float *>(data + pixelCount * 12);
        float *dst = reinterpret_cast<float *>(data + pixelCount * 16);
        for (int i = pixelCount; i > 0; --i)
        {
            *--dst = OpaqueAlpha;
            *--dst = *--src;
            *--dst = *--src;
            *--dst = *--src;
        }

        if (image.GetEndianness() != Image::ENDIAN_LITTLE)
        {
            unsigned int *values = reinterpret_cast<unsigned int *>(data);
            for (unsigned int i = 0; i < static_cast<unsigned int>(pixelCount * 4); ++i)
            {
                rw::ForcedEndianSwap32(values[i]);
            }
        }
        break;
    }

    case 16:
        if (image.GetEndianness() != Image::ENDIAN_LITTLE)
        {
            unsigned int *values = reinterpret_cast<unsigned int *>(data);
            for (unsigned int i = 0; i < static_cast<unsigned int>(dataSize / 4); ++i)
            {
                rw::ForcedEndianSwap32(values[i]);
            }
        }
        break;

    default:
        break;
    }

    return 0;
}




















/// \brief Closes the reader (nothing to free).
// 0x83455C00
template <>
int ReadClose<2>(ReaderHandle & /* handle */)
{
    return 0;
}

/// \brief Gets the About of the module (ModuleRawAboutObject).
// 0x83455C08
template <>
const IAbout *About<2>()
{
    return &ModuleRawAboutObject;
}

/// \brief Confidence that a stream is a RAW file: 95 when its size fits the header's (to 2048 x 2048), 50 if larger.
// 0x83455C18
template <>
int ReadMatch<2>(rw::core::filesys::IFileStream *file)
{
    unsigned char rawheader[4];
    int confidence = 0;

    file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    if (file->Read(rawheader, 4) != 0)
    {
        const int width = RAW_FIELD16(rawheader);
        const int height = RAW_FIELD16(rawheader + 2);
        const int fileSize = static_cast<int>(file->Size());
        if (((fileSize == width * height * 3 + HeaderSize) || (fileSize == width * height * 4 + HeaderSize) ||
             (fileSize == width * height * 12 + HeaderSize) || (fileSize == width * height * 16 + HeaderSize)) &&
            (width >= 1) && (height >= 1) && (width <= 0xFFFF) && (height <= 0xFFFF))
        {
            confidence = 50;
            if ((width <= 2048) && (height <= 2048))
            {
                confidence = 95;
            }
        }
    }

    return confidence;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
