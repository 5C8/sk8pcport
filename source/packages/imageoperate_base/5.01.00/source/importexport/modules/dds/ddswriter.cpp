// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The DDS image writer module (module ID 3): writes images of the formats of ddscommon.cpp's table as
/// DirectDraw Surface files (signature, header, the palette of an indexed image, then every mipmap
/// level, slice and cube face). The functions sit on their PDB lines (WriteOpen's assert passes __LINE__).

#include "rw/graphics/imageoperate/image.h"
#include "private_ddscommon.h"
#include "rw/core/debug/debug.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/ddswriter.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/imagewriterinternals.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/imagewriter.h"

#include <string.h>

/// Stores a 32 bit value into a field of a DDS_HEADER as little-endian bytes.
#define DDS_SETFIELD32(field, value) \
    (((unsigned char *)&(field))[0] = (unsigned char)(value), ((unsigned char *)&(field))[1] = (unsigned char)((unsigned int)(value) >> 8), \
     ((unsigned char *)&(field))[2] = (unsigned char)((unsigned int)(value) >> 16), ((unsigned char *)&(field))[3] = (unsigned char)((unsigned int)(value) >> 24))

namespace rw {
namespace graphics {
namespace imageoperate {
namespace {

/// \brief Writes every mipmap level (every slice of a volume) of the image's active face to file, a row of blocks at a time.
// 0x8348A768
void WriteDDSFrameBuffer(Image &image, rw::core::filesys::IFileStream *file)
{
    unsigned int blockHeight;
    {
        ImageFormatInfo::BlockDesc blockDesc;
        ImageFormatInfo::GetBlockDescription(&blockDesc, image.GetFormat());
        blockHeight = blockDesc.numVerticalPixels;
    }

    int numLevels = image.GetNumMipmapLevels();
    for (int level = 0; level < numLevels; ++level)
    {
        Image::Locked lock;
        image.Lock(Image::LOCK_READ, lock, level);
        if (image.GetType() != Image::VOLUME)
            lock.volumeDepth = 1;

        unsigned char *slice = static_cast<unsigned char *>(lock.pixels);
        int numBlockRows = ((image.GetHeight() >> level) + blockHeight - 1) / blockHeight;
        if (numBlockRows == 0)
            numBlockRows = 1;

        for (unsigned int s = 0; s < lock.volumeDepth; ++s)
        {
            unsigned char *row = slice;
            for (int y = 0; y < numBlockRows; ++y)
            {
                file->Write(row, lock.pitch);
                row += lock.pitch;
            }
            slice += lock.sliceOffset;
        }

        image.Unlock(lock);
    }
}

/**
  \brief Fills a DDS header for an image descriptor, every field stored little-endian: flags, size,
         pitch, depth, mipmap count, surface and cube map caps, and the pixel format block of the
         descriptor's format (all zero for a format not in gImageFormatDDSData).
  \param header  The header.
  \param desc    The image descriptor.
*/
// 0x83466650
void SwapHeader(DDS_HEADER &header, const Image::Descriptor &desc)
{
    unsigned int surFlags = 0;
    unsigned int fourCC = 0;
    unsigned int bitCount = 0;
    unsigned int r = 0;
    unsigned int g = 0;
    unsigned int b = 0;
    unsigned int a = 0;
    unsigned int caps = 0;
    unsigned int caps2 = 0;
    unsigned int depth = 0;

    memset(&header, 0, sizeof(header));

    unsigned int headerFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    if (ImageFormatInfo::SupportsAlpha(desc.GetFormat()))
        caps = DDSCAPS_ALPHA;
    if (desc.GetNumMipmapLevels() > 1)
    {
        headerFlags |= DDSD_MIPMAPCOUNT;
        caps |= DDSCAPS_COMPLEX | DDSCAPS_TEXTURE | DDSCAPS_MIPMAP;
    }
    if (desc.GetType() == Image::CUBEMAP)
    {
        caps |= DDSCAPS_COMPLEX;
        caps2 = DDS_CUBEMAP_ALLFACES;
    }
    if (desc.GetType() == Image::VOLUME)
    {
        depth = desc.GetNumVolumeSlices();
        headerFlags |= DDSD_DEPTH;
        caps2 |= DDSCAPS2_VOLUME;
    }

    DDSHeaderFromImageFormat(surFlags, fourCC, bitCount, a, r, g, b, desc.GetFormat());

    DDS_SETFIELD32(header.dwSize, sizeof(DDS_HEADER));
    DDS_SETFIELD32(header.dwHeaderFlags, headerFlags);
    DDS_SETFIELD32(header.dwHeight, desc.GetHeight());
    DDS_SETFIELD32(header.dwWidth, desc.GetWidth());
    DDS_SETFIELD32(header.dwPitchOrLinearSize, desc.GetPitch(0));
    DDS_SETFIELD32(header.dwDepth, depth);
    DDS_SETFIELD32(header.dwMipMapCount, desc.GetNumMipmapLevels());
    DDS_SETFIELD32(header.dwSurfaceFlags, caps);
    DDS_SETFIELD32(header.dwCubemapFlags, caps2);
    DDS_SETFIELD32(header.ddspf.dwSize, sizeof(DDS_PIXELFORMAT));
    DDS_SETFIELD32(header.ddspf.dwFlags, surFlags);
    DDS_SETFIELD32(header.ddspf.dwFourCC, fourCC);
    DDS_SETFIELD32(header.ddspf.dwRGBBitCount, bitCount);
    DDS_SETFIELD32(header.ddspf.dwRBitMask, r);
    DDS_SETFIELD32(header.ddspf.dwGBitMask, g);
    DDS_SETFIELD32(header.ddspf.dwBBitMask, b);
    DDS_SETFIELD32(header.ddspf.dwABitMask, a);
}

} // namespace

/// \brief Opens the writer on file: a DDS file holds a single frame (framecount 1, or -1 for unknown).
// 0x83453E58
template <>
int WriteOpen<3>(rw::core::filesys::IFileStream *file, int framecount, WriterHandle *handle)



















{

    rwASSERTM(framecount==1||framecount==-1, ("DDS: Framecount out of range"));
    handle->SetStream(file);
    handle->SetModuleState(NULL);
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(1);
    return 0;
}

/// \brief Writes image as a DDS file (signature, header, palette, pixels): 0, -1500 bad format, -1501 2nd frame, -1 failed.
// 0x8348A890
template <>
int Write<3>(WriterHandle &handle, Image &image, Meta * /* meta */)
{
    if (!DDS_IsSupported(image.GetFormat()))
        return -1500;

    // The frame count (1 after WriteOpen) counts the frames written, so a second Write fails.
    if (handle.GetFrameCount() > 1)
        return -1501;
    rw::core::filesys::IFileStream *file = handle.GetStream();
    handle.SetFrameCount(handle.GetFrameCount() + 1);

    DDS_HEADER header;
    SwapHeader(header, image.GetImageDescriptor());

    unsigned char magicNumber[4] = { 'D', 'D', 'S', ' ' };
    int ok = static_cast<int>(file->Write(magicNumber, 4));
    if (ok)
    {
        ok = static_cast<int>(file->Write(&header, sizeof(header)));
        if (ok)
        {
            ok = Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_LITTLE) >= 0;
            if (ok)
            {
                unsigned int paletteSize = (image.GetPaletteEntryDepth() * image.GetNumPaletteEntries()) >> 3;
                if (paletteSize != 0)
                {
                    unsigned char *palette = static_cast<unsigned char *>(image.GetPalette());
                    unsigned char rgba[4];
                    for (unsigned int i = 3; ok && (i < paletteSize); i += 4)
                    {
                        rgba[2] = *palette++;
                        rgba[1] = *palette++;
                        rgba[0] = *palette++;
                        rgba[3] = *palette++;
                        ok = file->Write(rgba, 4) != 0;
                    }
                }

                if (ok)
                {
                    if (image.GetType() == Image::CUBEMAP)
                    {
                        image.SetActiveFace(Image::POSITIVE_X);
                        WriteDDSFrameBuffer(image, file);
                        image.SetActiveFace(Image::NEGATIVE_X);
                        WriteDDSFrameBuffer(image, file);
                        image.SetActiveFace(Image::POSITIVE_Y);
                        WriteDDSFrameBuffer(image, file);
                        image.SetActiveFace(Image::NEGATIVE_Y);
                        WriteDDSFrameBuffer(image, file);
                        image.SetActiveFace(Image::POSITIVE_Z);
                        WriteDDSFrameBuffer(image, file);
                        image.SetActiveFace(Image::NEGATIVE_Z);
                        WriteDDSFrameBuffer(image, file);
                    }
                    else
                    {
                        WriteDDSFrameBuffer(image, file);
                    }
                }
            }
        }
    }

    Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_HOST);
    return ok ? 0 : -1;
}

/// \brief Closes the writer: nothing to do.
// 0x83453EF0
template <>
int WriteClose<3>(WriterHandle & /* handle */)

















{
    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
