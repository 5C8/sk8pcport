// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The PSD image reader module (module ID 9): reads Adobe Photoshop files (bitmap, greyscale,
/// indexed, RGB, CMYK, multichannel, duotone and Lab modes; 8 or 16 bit channels, raw or PackBits
/// compressed). Frame 0 is the composite image, frames 1 to the layer count the layers, each with
/// its offset, name, blend mode, opacity and flags as meta data. And its About (PsdAbout).
///
/// The asserts pass __LINE__: the functions that have them sit on their lines of the original source
/// (the PDB's), so the line numbers are the ones the game passes.

#include "rw/graphics/imageoperate/iabout.h"
#include "private_psdcommon.h"

#include "rw/core/debug/debug.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/imagereaderinternals.h"
#include "rw/graphics/imageoperate/detail/metabuilder.h"
#include "rw/graphics/imageoperate/detail/metaelements_inl.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/psdreader.h"
#include "rw/graphics/imageoperate/imagereader.h"

#include <math.h>
#include <string.h>

/// Number of formats in PsdAbout::mSupportedFormats (named so in the binary's assert text).
#define PSD_FORMATS 2

/// A colour channel computed as an int, clamped to 0..255.
#define PSD_CLAMPCHANNEL(value) \
    static_cast<unsigned char>(((value) < 0) ? 0 : (((value) > 255) ? 255 : (value)))

namespace rw {
namespace graphics {
namespace imageoperate {































/// The About of the PSD image module (Adobe Photoshop Data): module ID 9, a streaming format; imports (no export) single
/// images of the 2 formats in mSupportedFormats, up to 32767 x 32767, no mipmaps; extension "psd".
class PsdAbout : public IAbout
{
public:
    static const Image::Format mSupportedFormats[2];
    virtual unsigned int GetModuleID() const { return 9; }                             // 0x83466B00
    virtual int GetVersion() const { return 10000; }                                   // 0x83466B08
    virtual IAbout::ModuleType GetModuleType() const { return TEXTURE; }               // 0x83466B10
    virtual bool CanImport() const { return true; }                                    // 0x83466B18
    virtual bool CanExport() const { return false; }                                   // 0x83466B20
    virtual bool IsMultifile() const { return false; }                                 // 0x83466B28
    virtual bool SupportsMultiframe() const { return false; }                          // 0x83466B30
    virtual bool SupportsMultiSize() const { return true; }                            // 0x83466B38
    virtual bool IsStreamingFormat() const { return true; }                            // 0x83466B40
    virtual bool SupportsMipmaps() const { return false; }                             // 0x83466B48
    virtual int MaxColours() const { return 0; }                                       // 0x83466B50
    virtual int MaxNameLength() const { return 0; }                                    // 0x83466B58
    virtual int DefaultQuality() const { return 100; }                                 // 0x83466B60
    virtual int MaxAlphaBits() const { return 8; }                                     // 0x83466B68
    virtual int MaxRedBits() const { return 8; }                                       // 0x83466B70
    virtual int MaxGreenBits() const { return 8; }                                     // 0x83466B78
    virtual int MaxBlueBits() const { return 8; }                                      // 0x83466B80
    virtual int MaxWidth() const { return 0x7FFF; }                                    // 0x83466B88
    virtual int MaxHeight() const { return 0x7FFF; }                                   // 0x83466B90
    virtual int GetExtensionCount() const { return 1; }                                // 0x83466B98
    virtual const char *GetAuthor() const { return "Adobe"; }                          // 0x83466BA0
    virtual const char *GetAcronym() const { return "PSD"; }                           // 0x83466BB0
    virtual const char *GetName() const { return "Psd"; }                              // 0x83466BC0
    virtual const char *GetLongName() const { return "Adobe Photoshop Data"; }         // 0x83466BD0
    // 0x83466BE0
    virtual const char *GetExtension(int /* index */) const { return "psd"; }

    virtual bool IsSupported(const Image::Format &type) const;

    virtual int GetNumImageTypes() const;

    virtual Image::Format GetImageType(int index) const;
};

/// The formats the module reads.
const Image::Format PsdAbout::mSupportedFormats[2] = { Image::FORMAT_R8G8B8, Image::FORMAT_A8R8G8B8 };

/// The names of the PSD layer meta elements (psdmeta.h).
const char *METANAME_PSDLAYERBLENDMETHOD = "psdlayerblendmethod";
const char *METANAME_PSDCOMPOSITEFLAG = "psdcomposite";
const char *METANAME_PSDLAYEROPACITY = "psdlayeropacity";
const char *METANAME_PSDTRANSPARENCYFLAG = "psdlayertransparencylock";
const char *METANAME_PSDVISIBLEFLAG = "psdlayervisibility";




/// \brief Tells whether the module reads a format (one of mSupportedFormats).
// 0x83454620
bool PsdAbout::IsSupported(const Image::Format &type) const
{
    for (int i = 0; i < PSD_FORMATS; ++i)
    {
        if (type == mSupportedFormats[i])
        {
            return true;
        }
    }

    return false;
}

// 0x83454660: gets the number of formats the module reads.
int PsdAbout::GetNumImageTypes() const
{
    return PSD_FORMATS;
}

/// \brief Gets a format the module reads (index 0 to PSD_FORMATS - 1).
// 0x83454668
Image::Format PsdAbout::GetImageType(int index) const
{
    // index counts from 0 to GetNumImageTypes() - 1.
    rwASSERT(index>=0&&index<PSD_FORMATS);
    return mSupportedFormats[index];
}

namespace {

PsdAbout ModulePsdAboutObject;  // 0x841FBEF8: dynamic initializer. The About of the module (About<9>).

/// The buffers that decode one channel, in one allocation (mRes): the packed size of each row, a packed
/// row and an unpacked row.
struct PSDDecodeBuffers
{
    unsigned char *mRowTbl;
    unsigned char *mPacklineBuf;
    unsigned char *mLineBuf;
    rw::Resource mRes;
};







/**
  \brief Converts CIE XYZ (D65, 0 to 100) to sRGB: the linear matrix, then the sRGB gamma curve.
  \param X, Y, Z  The colour.
  \param R, G, B  Receive the channels, scaled by 256 (not clamped).
*/
// 0x834546E8
void XYZToRGB(const float X, const float Y, const float Z, int &R, int &G, int &B)
{
    const float x = X * 0.01f;
    const float y = Y * 0.01f;
    const float z = Z * 0.01f;

    float r = x * 3.2406f + y * -1.5372f + z * -0.4986f;
    float g = x * -0.9689f + y * 1.8758f + z * 0.0415f;
    float b = x * 0.0557f + y * -0.2040f + z * 1.0570f;
    if (r > 0.0031308f)
        r = 1.055f * powf(r, 1.0f / 2.4f) - 0.055f;
    else
        r = 12.92f * r;

    if (g > 0.0031308f)
        g = 1.055f * powf(g, 1.0f / 2.4f) - 0.055f;
    else
        g = 12.92f * g;

    if (b > 0.0031308f)
        b = 1.055f * powf(b, 1.0f / 2.4f) - 0.055f;
    else
        b = 12.92f * b;

    R = static_cast<int>(r * 256.0f);
    G = static_cast<int>(g * 256.0f);
    B = static_cast<int>(b * 256.0f);
}

/// \brief Converts CIE L*a*b* to sRGB through XYZ (D65 white point; R, G, B as XYZToRGB gives them).
// 0x83466C48
void LabToRGB(const int L, const int a, const int b, int &R, int &G, int &B)
{
    float fy = (L + 16.0f) * (1.0f / 116.0f);
    float fx = a * (1.0f / 500.0f) + fy;
    float fz = fy - b * (1.0f / 200.0f);

    // The linear segments omit the - 16 / 116 of the CIE formula (as the binary does).
    if (pow(fy, 3) > 0.008856f)
        fy = pow(fy, 3);
    else
        fy = fy * (1.0f / 7.787f);

    if (pow(fx, 3) > 0.008856f)
        fx = pow(fx, 3);
    else
        fx = fx * (1.0f / 7.787f);

    if (pow(fz, 3) > 0.008856f)
        fz = pow(fz, 3);
    else
        fz = fz * (1.0f / 7.787f);

    XYZToRGB(fx * 95.047f, fy * 100.0f, fz * 108.883f, R, G, B);
}

/// \brief Converts CMYK (0 to 1) to RGB (R, G, B: 0 to 255, not clamped).
// 0x83454858
void CMYKToRGB(const float C, const float M, const float Y, const float K, int &R, int &G, int &B)









{
    R = static_cast<int>((1.0f - (C * (1.0f - K) + K)) * 255.0f);
    G = static_cast<int>((1.0f - (M * (1.0f - K) + K)) * 255.0f);
    B = static_cast<int>((1.0f - (Y * (1.0f - K) + K)) * 255.0f);
}

/// \brief Copies the size, channel count, depth and colour mode of the header to the state; true for a known mode.
// 0x834548B0
bool SwapHeaderAndValidate(PSDINFO *psd, PSDHeaderStruct &psdheader)


{
    psd->width = PSD_INT32(psdheader.columns);
    psd->height = PSD_INT32(psdheader.rows);
    psd->channels = PSD_INT16(psdheader.channels);
    psd->depth = PSD_INT16(psdheader.depth);
    psd->mode = PSD_INT16(psdheader.mode);

    return (psd->mode == PSD_MODE_BITMAP) || (psd->mode == PSD_MODE_GREYSCALE) || (psd->mode == PSD_MODE_INDEXED) ||
           (psd->mode == PSD_MODE_RGB) || (psd->mode == PSD_MODE_CMYK) || (psd->mode == PSD_MODE_DUOTONE) ||
           (psd->mode == PSD_MODE_LAB) || (psd->mode == PSD_MODE_MULTICHANNEL);
}

/// \brief Chooses the image format (FORMAT_NA for an unknown mode) and the palette format (indexed, duotone).
// 0x83454930
void IdentifyFormat(Image::Format &format, Image::Format &palformat, int channels, int depth, int mode)













{
    // The cases in the binary's code order.
    switch (mode)
    {
    case PSD_MODE_DUOTONE:
        format = Image::FORMAT_P4;
        palformat = Image::FORMAT_A8R8G8B8;
        break;

    case PSD_MODE_INDEXED:
        palformat = Image::FORMAT_A8R8G8B8;
        if (depth > 4)
            format = Image::FORMAT_P8;
        else
            format = Image::FORMAT_P4;
        break;

    case PSD_MODE_BITMAP:
    case PSD_MODE_GREYSCALE:
        if (depth > 4)
            format = Image::FORMAT_L8;
        else if (depth > 1)
            format = Image::FORMAT_L4;
        else
            format = Image::FORMAT_L1;
        break;

    case PSD_MODE_CMYK:
    case PSD_MODE_LAB:
        // Converted to RGB after reading (ConvertUnsupportedFormats).
        format = Image::FORMAT_A8R8G8B8;
        break;

    case PSD_MODE_RGB:
        if (channels >= 4)
        {
            // With an alpha channel.
            if (depth == 8)
                format = Image::FORMAT_A8R8G8B8;
            else if (depth == 16)
                format = Image::FORMAT_A16R16G16B16;
            else



                rwASSERTM(0, ("PSD reader only supports 8-bit or 16-bit channels"));
        }
        else
        {
            if (depth == 8)
            {
                format = Image::FORMAT_R8G8B8;
            }
            else if (depth == 16)
            {
                format = Image::FORMAT_A16R16G16B16;
            }
            else
            {

                rwASSERTM(0, ("PSD reader only supports 8-bit or 16-bit channels"));
            }
        }
        break;
    default: format = Image::FORMAT_NA; break;
    }
}

/// \brief Decodes occ bytes of PackBits (Apple run-length) data from source to dest; returns 1.
// 0x83454BB8
static int PackBitsDecode(unsigned char *dest, unsigned char *source, int occ)


{
    // As libtiff's PackBitsDecode.
    while (occ > 0)
    {
        int n = static_cast<signed char>(*source++);
        if (n < 0)
        {
            // The next byte, 1 - n times; -128 is a no-op.
            if (n == -128)
                continue;
            n = 1 - n;
            if (n > occ)
                n = occ;
            occ -= n;
            const int b = static_cast<signed char>(*source++);
            while (n-- > 0)
                *dest++ = static_cast<signed char>(b);
        }
        else
        {
            // n + 1 literal bytes.
            int count = n + 1;
            if (count > occ)
                count = occ;
            memcpy(dest, source, count);
            dest += count;
            occ -= count;
            source += count;
        }
    }

    return 1;
}

/// \brief Reads the image resources section (resourcesize bytes): the dpi (16.16 fixed point) and, from the paths,
///        up to 512 hot spots (each knot's anchor scaled to the image size). Stops at a block without 8BIM.
// 0x83454C88
static void PSDReadResources(rw::core::filesys::IFileStream *file, PSDINFO *psd, int resourcesize)


{
    char buf[8];
    PSDDpiResource dpiresource;
    char tempName[255];
    int done = 0;
    unsigned int end = static_cast<unsigned int>(file->Tell()) + resourcesize;

    while ((file->Tell() < end) && !done)
    {
        // The block signature and resource ID.
        file->Read(buf, 6);
        if (PSD_UINT32(buf) == PSD_SIGNATURE_8BIM)
        {
            unsigned short id = PSD_UINT16(buf + 4);
            if (((id >= PSD_RESOURCE_PATHFIRST) && (id < PSD_RESOURCE_PATHEND)) || (id == PSD_RESOURCE_WORKINGPATH))
            {
                // Skip the name (a Pascal string padded to an even size).
                file->Read(buf, 1);
                file->Seek((buf[0] & ~1) + 1, rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                file->Read(buf, 4);

                // The path: 26 byte records.
                unsigned int size = PSD_UINT32(buf);
                int count = size / 26;
                if ((size % 26) == 0)
                {
                    for (int i = 0; (i < count) && !done; ++i)
                    {
                        file->Read(buf, 2);
                        switch (PSD_UINT16(buf))
                        {
                        case 1:
                        case 2:
                        case 4:
                        case 5:
                            // A knot: the preceding control point, the anchor (vertical, horizontal; 8.24 fixed
                            // point fractions of the image size), the leaving control point.
                            file->Seek(8, rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                            file->Read(buf, 8);
                            file->Seek(8, rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                            psd->hotspottbl[psd->numhotspots][0] = static_cast<int>(
                                (PSD_INT32(buf + 4) << 3) * static_cast<float>(psd->width) * (1.0f / 134217728.0f));
                            psd->hotspottbl[psd->numhotspots][1] = static_cast<int>(
                                (PSD_INT32(buf) << 3) * static_cast<float>(psd->height) * (1.0f / 134217728.0f));
                            ++psd->numhotspots;
                            if (psd->numhotspots == 512)
                                done = 1;
                            break;

                        default:
                            file->Seek(24, rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                            break;
                        }
                    }
                }
                else
                {
                    done = 1;
                }
            }
            else if (id == PSD_RESOURCE_RESOLUTIONINFO)
            {
                // The name: its length, then the string (or the pad byte of an empty one).
                file->Read(buf, 1);
                if (buf[0] != 0)
                    file->Read(tempName, buf[0]);
                else
                    file->Read(buf, 1);

                file->Read(buf, 4);
                if (PSD_UINT32(buf) == sizeof(PSDDpiResource))
                {
                    file->Read(&dpiresource, sizeof(PSDDpiResource));
                    psd->dpi = PSD_INT32(dpiresource.xdpi);
                }
                else
                {
                    file->Seek((PSD_UINT32(buf) + 1) & ~1, rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                }
            }
            else
            {
                // Any other resource: skip the name and the data.
                file->Read(buf, 1);
                file->Seek((buf[0] & ~1) + 1, rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                file->Read(buf, 4);
                file->Seek((PSD_UINT32(buf) + 1) & ~1, rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
            }
        }
        else
        {
            done = 1;
        }
    }

    file->Seek(end, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
}



















/**
  \brief Allocates the decode buffers of a channel in one block: the row size table, a packed row
         (twice the row size plus slack) and an unpacked row.
  \return  True when the block was allocated.
*/
// 0x8347A160
bool AllocateBuffers(int width, int height, int depth, PSDDecodeBuffers &buf)
{
    const int rowTblSize = height * 2;
    const int packlineSize = (width * 2 * depth) / 8 + 100;
    const int lineSize = (width * depth) / 8;

    rw::ResourceDescriptor desc(lineSize + packlineSize + rowTblSize, 4);
    buf.mRes = Manager::GetAllocator()->Allocate(desc, "imageoperate");
    buf.mRowTbl = static_cast<unsigned char *>(buf.mRes.GetMemoryResource());
    buf.mPacklineBuf = buf.mRowTbl + rowTblSize;
    buf.mLineBuf = buf.mPacklineBuf + packlineSize;

    return buf.mRowTbl != NULL;
}

/// \brief Frees the decode buffers.
// 0x83466E60
void FreeBuffers(PSDDecodeBuffers &buf)







{
    Manager::GetAllocator()->Free(buf.mRes);
}

/**
  \brief Reads one packed row of a channel (its size from the row table) and unpacks it into the line
         buffer.
  \param row  The row.
*/
// 0x834550F8
void DecodePacked(PSDDecodeBuffers &buf, rw::core::filesys::IFileStream *file, int width, int row, PSDINFO *psd)


{
    file->Read(buf.mPacklineBuf, reinterpret_cast<unsigned short *>(buf.mRowTbl)[row]);
    PackBitsDecode(buf.mLineBuf, buf.mPacklineBuf, (psd->depth * width) / 8);
}

/**
  \brief Stores the line buffer (one row of one channel) in the locked image: as it is for the single
         channel modes, else each sample into its plane of the interleaved pixels (16 bit samples
         byte-swapped; a 16 bit alpha channel is set opaque when fillAlpha).
  \param channel  The channel (0 to 3).
  \param bypp     Bytes per pixel of the image.
*/
// 0x83455200
void ProcessLine(int channel, PSDDecodeBuffers &buf, int width, int row, int bypp, Image::Locked &lock, PSDINFO *psd, bool fillAlpha)





{
    unsigned char *line = static_cast<unsigned char *>(lock.pixels) + lock.pitch * row;
    switch (psd->mode)
    {
    case PSD_MODE_RGB:
    case PSD_MODE_CMYK:
    case PSD_MODE_MULTICHANNEL:
    case PSD_MODE_LAB:
    {
        unsigned char *src = buf.mLineBuf;
        unsigned char *dst = line + (gPlaneOffsets[channel] * psd->depth) / 8;

        for (int i = 0; i < width; ++i)
        {
            if (psd->depth == 8)
            {
                *dst = *src++;
                dst += bypp;
            }
            else if (psd->depth == 16)
            {
                if ((channel == 3) && fillAlpha)
                {
                    *dst++ = 0xFF;
                    *dst-- = 0xFF;
                    dst += bypp;
                }
                else
                {
                    *dst++ = *++src;
                    *dst-- = *--src;
                    src += 2;
                    dst += bypp;
                }
            }
            else
            {









                rwASSERTM(0, ("PSD data must have a depth of 8-bits or 16-bits"));
            }
        }
        break;
    }

    case PSD_MODE_BITMAP: case PSD_MODE_GREYSCALE:
    case PSD_MODE_INDEXED: case PSD_MODE_DUOTONE:
        // depth * width bytes: eight times the row of the file (binary bug, kept).
        memcpy(line, buf.mLineBuf, psd->depth * width);
        break;

    default: break;
    }
}

/// \brief Converts the Lab and CMYK (or multichannel) pixels, read as A8R8G8B8, to opaque RGB (width x height).
// 0x83466EA0
void ConvertUnsupportedFormats(int width, int height, Image::Locked &lock, PSDINFO *psd)
{
    typedef ArgbTemplate<unsigned char, unsigned int, 255> Colour;
    int red;
    int green;
    int blue;
    Colour temp;
    const float range = static_cast<float>(1 << psd->depth);

    temp.SetA(0xFF);

    // The pixel pointer never moves along a row: every pass converts the row's first pixel (binary bug, kept).
    if (psd->mode == PSD_MODE_LAB)
    {
        // The file's channel ranges: L* 0 to 100, a* and b* 0 to 256.
        const float abScale = range * (1.0f / 256.0f);
        const float lScale = range * 0.01f;

        for (int y = 0; y < height; ++y)
        {
            Colour *pixel = reinterpret_cast<Colour *>(static_cast<unsigned char *>(lock.pixels) + lock.pitch * y);
            for (int x = 0; x < width; ++x)
            {
                const unsigned char *texel = reinterpret_cast<const unsigned char *>(pixel);
                int b = static_cast<int>(texel[2] * (1.0f / abScale));
                int a = static_cast<int>(texel[1] * (1.0f / abScale));
                int L = static_cast<int>(texel[0] * (1.0f / lScale));

                LabToRGB(L, a, b, red, green, blue);
                temp.SetR(PSD_CLAMPCHANNEL(red));
                temp.SetG(PSD_CLAMPCHANNEL(green));
                temp.SetB(PSD_CLAMPCHANNEL(blue));
                *pixel = temp;
            }
        }
    }
    else if ((psd->mode == PSD_MODE_CMYK) || (psd->mode == PSD_MODE_MULTICHANNEL))
    {
        for (int y = 0; y < height; ++y)
        {
            Colour *pixel = reinterpret_cast<Colour *>(static_cast<unsigned char *>(lock.pixels) + lock.pitch * y);
            for (int x = 0; x < width; ++x)
            {
                const unsigned char *texel = reinterpret_cast<const unsigned char *>(pixel);
                float k = 0.0f;
                float c = 1.0f - texel[0] * (1.0f / range);
                float m = 1.0f - texel[1] * (1.0f / range);
                float yellow = 1.0f - texel[2] * (1.0f / range);
                if (psd->channels >= 4)
                    k = 1.0f - texel[3] * (1.0f / range);

                CMYKToRGB(c, m, yellow, k, red, green, blue);
                temp.SetR(PSD_CLAMPCHANNEL(red));
                temp.SetG(PSD_CLAMPCHANNEL(green));
                temp.SetB(PSD_CLAMPCHANNEL(blue));
                *pixel = temp;
            }
        }
    }
}



/// \brief Reads the rows of channel chan into the locked image (ProcessLine), unpacking packed rows (row table in buf).
// 0x834553B8
void ProcessChannel(int chan, bool packed, PSDDecodeBuffers &buf, rw::core::filesys::IFileStream *file, int width, int height, int bypp, Image::Locked &lock, PSDINFO *psd, bool fillAlpha)
{
    if (packed)
    {
        for (int row = 0; row < height; ++row)
        {
            DecodePacked(buf, file, width, row, psd);
            ProcessLine(chan, buf, width, row, bypp, lock, psd, false);
        }
    }
    else
    {
        for (int row = 0; row < height; ++row)
        {
            file->Read(buf.mLineBuf, (psd->depth * width) / 8);
            ProcessLine(chan, buf, width, row, bypp, lock, psd, fillAlpha);
        }
    }
}


/// \brief Reads the composite image: up to 4 channels (RGB read as A16R16G16B16 gets an opaque alpha). False for an
///        unknown compression or when the buffers cannot be allocated.
// 0x8347A220
bool ReadComposite(PSDINFO *psd, rw::core::filesys::IFileStream *file, Image::Locked &lock, Image &image)
{
    unsigned char buffer[4];
    bool fillAlpha = false;

    file->Seek(psd->imgoffset, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    file->Read(buffer, 2);
    const int compression = PSD_UINT16(buffer);
    const bool packed = (compression == PSD_COMPRESSION_RLE);
    if ((compression != PSD_COMPRESSION_RLE) && (compression != PSD_COMPRESSION_RAW))
    {
        return false;
    }

    const int width = image.GetWidth(0);
    const int height = image.GetHeight(0);

    // Opaque white where a channel is missing.
    memset(lock.pixels, 0xFF, image.GetPitch(0) * height);

    int channels = psd->channels;
    const int bypp = ImageFormatInfo::GetDepth(image.GetFormat()) >> 3;
    if (channels > 4)
    {
        channels = 4;
    }
    else if (channels < 1)
    {
        channels = 1;
    }
    else if ((channels == 3) && (image.GetFormat() == Image::FORMAT_A16R16G16B16))
    {
        channels = 4;
        fillAlpha = true;
        psd->channels = 4;
    }

    PSDDecodeBuffers buf;
    if (!AllocateBuffers(width, height, psd->depth, buf))
    {
        return false;
    }

    // Packed data starts with the row tables of all channels; each channel's rows follow the previous
    // channel's.
    int rowTblPos = static_cast<int>(file->Tell());
    int dataPos = rowTblPos + channels * height * 2;
    for (int chan = 0; chan < channels; ++chan)
    {
        if (packed)
        {
            file->Seek(rowTblPos, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
            file->Read(buf.mRowTbl, height * 2);
            rowTblPos = static_cast<int>(file->Tell());
            file->Seek(dataPos, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
        }

        ProcessChannel(chan, packed, buf, file, width, height, bypp, lock, psd, fillAlpha);
        dataPos = static_cast<int>(file->Tell());
    }

    ConvertUnsupportedFormats(width, height, lock, psd);
    FreeBuffers(buf);
    return true;
}











/**
  \brief Reads a layer: each of its 4 channels found in the file (offsets set by ReadOpen) has its own
         compression and row table. An empty layer gives a cleared (transparent black) image.
  \param layernum  The layer.
  \return          True when read; false for an unknown compression or when the buffers cannot be allocated.
*/
// 0x8347A4C0
bool ReadLayer(PSDINFO *psd, rw::core::filesys::IFileStream *file, Image::Locked &lock, Image &image, int layernum)
{
    char buffer[4];
    const PSDLAYERINFO &layer = psd->layerinfo[layernum];
    const int width = layer.right - layer.left;
    const int height = layer.bottom - layer.top;

    if ((width == 0) || (height == 0))
    {
        memset(lock.pixels, 0, image.GetPitch(0) * image.GetHeight(0));
        return true;
    }

    memset(lock.pixels, 0xFF, image.GetPitch(0) * image.GetHeight(0));
    const int bypp = ImageFormatInfo::GetDepth(image.GetFormat()) >> 3;

    PSDDecodeBuffers buf;
    if (!AllocateBuffers(width, height, psd->depth, buf))
    {
        return false;
    }

    for (int chan = 0; chan < 4; ++chan)
    {
        if (psd->layerinfo[layernum].offsets[chan] != -1)
        {
            file->Seek(psd->layerinfo[layernum].offsets[chan], rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
            file->Read(buffer, 2);
            const int compression = PSD_UINT16(buffer);
            const bool packed = (compression == PSD_COMPRESSION_RLE);
            if ((compression != PSD_COMPRESSION_RLE) && (compression != PSD_COMPRESSION_RAW))
            {
                // The buffers are not freed (binary bug, kept).
                return false;
            }

            if (packed)
            {
                file->Read(buf.mRowTbl, height * 2);
            }

            ProcessChannel(chan, packed, buf, file, width, height, bypp, lock, psd, false);
        }
    }

    ConvertUnsupportedFormats(width, height, lock, psd);
    FreeBuffers(buf);
    return true;
}























/**
  \brief Copies the palette of an indexed file (three planes of 256 entries) to the locked palette.
  \return  False when the image is indexed but has no palette.
*/
// 0x83467270
bool ReadPalette(Image &image, Image::Locked &lock, PSDINFO *psd)
{
    if (image.IsIndexed() && (lock.palette == NULL))
    {
        return false;
    }

    if (psd->mode == PSD_MODE_INDEXED)
    {
        unsigned char *pal = static_cast<unsigned char *>(lock.palette);
        const int count = 1 << psd->depth;
        for (int i = 0; i < count; ++i)
        {
            pal[0] = 0xFF;
            pal[1] = psd->pal[i];
            pal[2] = psd->pal[i + 256];
            pal[3] = psd->pal[i + 512];
            pal += 4;
        }
    }

    return true;
}

} // namespace




/// \brief Opens a PSD file: reads the header, the colour mode data (the palette), the image resources and the layer
///        records (bounds, channel offsets, blend mode, opacity, flags, name) into a new module state; the frame count
///        is the layers plus the composite image. Returns 0; -1007 when the header cannot be read, -1005 for an
///        unsupported colour mode.
// 0x8347A708
template <>
int ReadOpen<9>(rw::core::filesys::IFileStream *file, ReaderHandle *handle)
{
    unsigned char buf[4];
    PSDHeaderStruct psdheader;
    char namet[510];

    rw::ResourceDescriptor stateDesc(sizeof(PSDINFO), 4);
    rw::Resource stateResource = Manager::GetAllocator()->Allocate(stateDesc, "imageoperate");
    PSDINFO *psd = static_cast<PSDINFO *>(stateResource.GetMemoryResource());
    if (psd != NULL)
    {
        memset(psd, 0, sizeof(PSDINFO));

        file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
        if (file->Read(&psdheader, sizeof(PSDHeaderStruct)) != sizeof(PSDHeaderStruct))
        {
            return -1007;
        }

        if (!SwapHeaderAndValidate(psd, psdheader))
        {
            return -1005;
        }

        // The colour mode data: the palette of an indexed file.
        file->Read(buf, 4);
        if (PSD_INT32(buf) != 0)
        {
            file->Read(psd->pal, PSD_INT32(buf));
        }

        file->Read(buf, 4);
        PSDReadResources(file, psd, PSD_INT32(buf));

        // The layer and mask information; the composite image data follows it.
        file->Read(buf, 4);
        const int layerMaskSize = PSD_INT32(buf);
        if (layerMaskSize == 0)
        {
            psd->numlayers = 1;
            psd->layerinfo = NULL;
            psd->imgoffset = static_cast<int>(file->Tell());
        }
        else
        {
            psd->imgoffset = static_cast<int>(file->Tell()) + layerMaskSize;

            file->Read(buf, 4);
            if (PSD_INT32(buf) > 0)
            {
                file->Read(buf, 2);
                psd->numlayers = PSD_INT16(buf);
            }
            else
            {
                psd->numlayers = 0;
            }

            // A negative count means the first alpha channel holds the composite's transparency.
            if (psd->numlayers < 0)
            {
                psd->numlayers = -psd->numlayers;
            }

            if (psd->numlayers != 0)
            {
                rw::ResourceDescriptor desc(psd->numlayers * sizeof(PSDLAYERINFO), 4);
                rw::Resource res = Manager::GetAllocator()->Allocate(desc, "imageoperate");
                psd->layerinfo = static_cast<PSDLAYERINFO *>(res.GetMemoryResource());
            }
            else
            {
                psd->numlayers = 1;
                psd->layerinfo = NULL;
            }

            PSDLAYERINFO *layerinfo = psd->layerinfo;
            if (layerinfo != NULL)
            {
                memset(layerinfo, 0, psd->numlayers * sizeof(PSDLAYERINFO));

                // The offset of each channel's data from the start of the channel image data.
                int channelOffset = 0;
                for (int i = 0; i < psd->numlayers; ++i)
                {
                    PSDLAYERINFO &layer = layerinfo[i];

                    file->Read(buf, 4);
                    layer.top = PSD_INT32(buf);
                    file->Read(buf, 4);
                    layer.left = PSD_INT32(buf);
                    file->Read(buf, 4);
                    layer.bottom = PSD_INT32(buf);
                    file->Read(buf, 4);
                    layer.right = PSD_INT32(buf);
                    file->Read(buf, 2);
                    layer.channels = PSD_INT16(buf);

                    // Red, green, blue and the transparency mask (ID -1); others are skipped.
                    for (int c = 0; c < 4; ++c)
                    {
                        layer.offsets[c] = -1;
                    }

                    for (int c = 0; c < layer.channels; ++c)
                    {
                        file->Read(buf, 2);
                        const short channelId = PSD_INT16(buf);
                        file->Read(buf, 4);
                        const int length = PSD_INT32(buf);
                        if (channelId == -1)
                        {
                            layer.offsets[3] = channelOffset;
                        }
                        else if ((channelId >= 0) && (channelId < 3))
                        {
                            layer.offsets[channelId] = channelOffset;
                        }

                        channelOffset += length;
                    }

                    // The blend mode signature, the blend mode key, opacity, clipping, flags, filler.
                    file->Seek(4, rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                    file->Read(buf, 4);
                    layer.blendmethod = PSD_INT32(buf);
                    file->Read(buf, 1);
                    layer.opacity = buf[0];
                    file->Seek(1, rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                    file->Read(buf, 1);
                    layer.flags = buf[0];
                    file->Seek(1, rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);

                    // The extra data: mask data, blending ranges, the name, then tagged blocks.
                    file->Read(buf, 4);
                    const int extraSize = PSD_INT32(buf);
                    const int extraStart = static_cast<int>(file->Tell());
                    file->Read(buf, 4);
                    file->Seek(PSD_INT32(buf), rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                    file->Read(buf, 4);
                    file->Seek(PSD_INT32(buf), rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                    file->Read(buf, 1);
                    if (buf[0] != 0)
                    {
                        file->Read(layer.name, buf[0]);
                    }

                    // Look for the Unicode name among the tagged blocks.
                    file->Read(buf, 4);
                    int signature = PSD_INT32(buf);
                    file->Read(buf, 4);
                    while ((signature == PSD_SIGNATURE_8BIM) && (PSD_INT32(buf) != PSD_KEY_LUNI))
                    {
                        file->Read(buf, 4);
                        file->Seek(PSD_INT32(buf), rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                        file->Read(buf, 4);
                        signature = PSD_INT32(buf);
                        file->Read(buf, 4);
                    }

                    if (PSD_INT32(buf) == PSD_KEY_LUNI)
                    {
                        // The block size, the character count, the UTF-16 characters: the low byte of each
                        // becomes the name.
                        file->Seek(4, rw::core::filesys::IFileStream::SEEKORIGIN_CURRENT);
                        file->Read(buf, 4);
                        const int nameSize = PSD_INT32(buf) * 2;
                        file->Read(namet, nameSize);
                        for (int j = 0; j < nameSize / 2; ++j)
                        {
                            layer.name[j] = namet[j * 2 + 1];
                        }
                    }

                    file->Seek(extraStart + extraSize, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
                }

                // The channel image data follows the layer records: make the offsets absolute.
                const int dataStart = static_cast<int>(file->Tell());
                for (int i = 0; i < psd->numlayers; ++i)
                {
                    for (int c = 0; c < 4; ++c)
                    {
                        if (layerinfo[i].offsets[c] >= 0)
                        {
                            layerinfo[i].offsets[c] += dataStart;
                        }
                    }
                }
            }
        }
    }

    // A failed state allocation is not reported: the frame count is read through the null state
    // (binary bug, kept).
    handle->SetModuleState(psd);
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(psd->numlayers + ((psd->imgoffset > 0) ? 1 : 0));
    return 0;
}






















/**
  \brief Gets the number of frames: the layers plus the composite image.
  \param framecount  Receives the count.
  \return            0.
*/
// 0x834554C0
template <>
int ReadFrameCount<9>(ReaderHandle &handle, int *framecount)
{
    *framecount = handle.GetFrameCount();
    return 0;
}





/**
  \brief Describes a frame: the composite image (frame 0; meta: dpi, composite flag) or a layer (meta:
         offset, dpi, name, blend mode, opacity, visibility, transparency lock).
  \param framenum         The frame.
  \param imageDescriptor  Receives the size and formats (palette entries for an indexed palette format).
  \param meta             Receives the meta elements, or NULL.
  \return                 0, or -1000 for a frame past the last.
*/
// 0x8347AF48
template <>
int ReadMeta<9>(ReaderHandle &handle, int framenum, Image::Descriptor *imageDescriptor, Meta *meta)
{
    if (static_cast<unsigned int>(framenum) >= handle.GetFrameCount())
    {
        return -1000;
    }

    rw::core::filesys::IFileStream *file = handle.GetStream();
    PSDINFO *psd = static_cast<PSDINFO *>(handle.GetModuleState());

    // Frames 1 and up are the layers.
    const int layernum = framenum - 1;
    rwASSERTM(file != 0, ("PSD: File stream is null"));
    rwASSERTM(psd != 0, ("PSD: Module state is null"));

    Image::Format format = Image::FORMAT_NA;
    Image::Format palformat = Image::FORMAT_NA;

    if ((layernum >= 0) && (layernum < psd->numlayers) && (psd->layerinfo != NULL))
    {
        const PSDLAYERINFO &layer = psd->layerinfo[layernum];
        int width = layer.right - layer.left;
        int height = layer.bottom - layer.top;
        if (width <= 0)
        {
            width = 1;
        }

        if (height <= 0)
        {
            height = 1;
        }

        imageDescriptor->SetWidth(width);
        imageDescriptor->SetHeight(height);
        IdentifyFormat(format, palformat, layer.channels, psd->depth, psd->mode);

        if (meta != NULL)
        {
            // The name element is allocated with room for the string, rounded up to 4 bytes.
            const unsigned int nameSize = (sizeof(MetaElementName) + strlen(psd->layerinfo[layernum].name) + 1 + 3) & ~3;
            MetaBuilder builder(meta, sizeof(MetaElementImageOffset) + sizeof(MetaElementDpi) + nameSize +
                                      sizeof(MetaElementPsdLayerBlendMethod) + sizeof(MetaElementLayerOpacity) +
                                      sizeof(MetaElementPsdVisibleLayerFlag) +
                                      sizeof(MetaElementPsdTransparencyLockFlag), NULL);
            static_cast<MetaElementImageOffset *>(builder.GetNextElementHeader(sizeof(MetaElementImageOffset)))
                ->Initialize(psd->layerinfo[layernum].left, psd->layerinfo[layernum].top);
            static_cast<MetaElementDpi *>(builder.GetNextElementHeader(sizeof(MetaElementDpi)))
                ->Initialize(psd->dpi / 65536.0);
            static_cast<MetaElementName *>(builder.GetNextElementHeader(nameSize))
                ->Initialize(psd->layerinfo[layernum].name);
            static_cast<MetaElementPsdLayerBlendMethod *>(
                builder.GetNextElementHeader(sizeof(MetaElementPsdLayerBlendMethod)))
                ->Initialize(psd->layerinfo[layernum].blendmethod);
            static_cast<MetaElementLayerOpacity *>(builder.GetNextElementHeader(sizeof(MetaElementLayerOpacity)))
                ->Initialize(psd->layerinfo[layernum].opacity);
            // Layer flags: bit 0 transparency protected, bit 1 hidden.
            static_cast<MetaElementPsdVisibleLayerFlag *>(
                builder.GetNextElementHeader(sizeof(MetaElementPsdVisibleLayerFlag)))
                ->Initialize((psd->layerinfo[layernum].flags & 2) == 0);
            static_cast<MetaElementPsdTransparencyLockFlag *>(
                builder.GetNextElementHeader(sizeof(MetaElementPsdTransparencyLockFlag)))
                ->Initialize(psd->layerinfo[layernum].flags & 1);
            builder.Finish();
        }
    }
    else
    {
        imageDescriptor->SetWidth(psd->width);
        imageDescriptor->SetHeight(psd->height);
        IdentifyFormat(format, palformat, psd->channels, psd->depth, psd->mode);

        if (meta != NULL)
        {
            MetaBuilder builder(meta, sizeof(MetaElementDpi) + sizeof(MetaElementPsdCompositeFlag), NULL);
            static_cast<MetaElementDpi *>(builder.GetNextElementHeader(sizeof(MetaElementDpi)))
                ->Initialize(psd->dpi / 65536.0);
            static_cast<MetaElementPsdCompositeFlag *>(
                builder.GetNextElementHeader(sizeof(MetaElementPsdCompositeFlag)))
                ->Initialize(1);
            builder.Finish();
        }
    }

    // Tests the palette format, which is never indexed, so no palette size is set (binary bug, kept).
    if (ImageFormatInfo::GetDataType(palformat) == Image::DATATYPE_INDEXED)
    {
        imageDescriptor->SetNumPaletteEntries(1 << psd->depth);
    }

    imageDescriptor->SetPaletteFormat(palformat);
    imageDescriptor->SetFormat(format);
    return 0;
}

































/**
  \brief Reads a frame (ReadMeta described it): the palette, then the composite image or a layer.
  \param framenum  The frame.
  \param image     Receives the pixels (big-endian in the file, swapped to the host order).
  \return          0; -1000 for a frame past the last, -1004 when the image cannot be locked, -1002 when
                   the palette cannot be read, -1003 when the pixels cannot, -1 when the swap fails.
*/
// 0x8348B490
template <>
int Read<9>(ReaderHandle &handle, int framenum, Image &image)
{
    Image::Locked lock;
    rw::core::filesys::IFileStream *file = handle.GetStream();
    PSDINFO *psd = static_cast<PSDINFO *>(handle.GetModuleState());

    if (static_cast<unsigned int>(framenum) >= handle.GetFrameCount())
    {
        return -1000;
    }

    if (image.Lock(Image::LOCK_WRITE, lock, 0) < 0)
    {
        return -1004;
    }

    file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    bool ok = ReadPalette(image, lock, psd);
    if (!ok)
    {
        return -1002;
    }

    const int layernum = framenum - 1;
    if (layernum < 0)
    {
        ok = ReadComposite(psd, file, lock, image);
    }
    else if ((psd->layerinfo != NULL) && (psd->numlayers > 0) && (layernum < psd->numlayers))
    {
        ok = ReadLayer(psd, file, lock, image, layernum);
    }

    image.Unlock(lock);
    if (ok)
    {
        // ProcessLine stored the 16 bit samples swapped.
        image.GetImageDescriptor().SetEndianness(Image::ENDIAN_LITTLE);
        return (Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_HOST) < 0) ? -1 : 0;
    }

    return -1003;
}












/**
  \brief Closes the reader: frees the layer records and the module state.
  \return  0.
*/
// 0x83467330
template <>
int ReadClose<9>(ReaderHandle &handle)
{
    PSDINFO *psd = static_cast<PSDINFO *>(handle.GetModuleState());
    if (psd != NULL)
    {
        if (psd->layerinfo != NULL)
        {
            Manager::GetAllocator()->Free(rw::Resource(psd->layerinfo));
        }

        Manager::GetAllocator()->Free(rw::Resource(psd));
    }

    return 0;
}

/// \brief Gets the About of the module (ModulePsdAboutObject).
// 0x834554D0
template <>
const IAbout *About<9>()
{
    return &ModulePsdAboutObject;
}

/// \brief Tells how sure the module is that a stream is a PSD file: 100 for the 8BPS signature, else 0.
// 0x834554E0
template <>
int ReadMatch<9>(rw::core::filesys::IFileStream *file)
{
    unsigned char psdheader[4];
    int confidence = 0;

    if (file->Size() > sizeof(PSDHeaderStruct) - 1)
    {
        file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
        if ((file->Read(psdheader, 4) != 0) && (psdheader[0] == '8') && (psdheader[1] == 'B') &&
            (psdheader[2] == 'P') && (psdheader[3] == 'S'))
        {
            confidence = 100;
        }
    }

    return confidence;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
