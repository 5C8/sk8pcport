// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The RAW image writer module (module ID 2): writes a 4 byte header (width and height, 16 bit
/// little-endian) and the pixels: R8G8B8 as RGB bytes, A8R8G8B8 as RGBA bytes, A32B32G32R32F as they are.
///
/// The asserts pass __LINE__: the functions that have them sit on their lines of the original source
/// (the PDB's), so the line numbers are the ones the game passes.

#include "rw/core/debug/debug.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagewriterinternals.h"
#include "rw/graphics/imageoperate/detail/texelblock_inl.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/imagewriter.h"

namespace rw {
namespace graphics {
namespace imageoperate {


/// \brief Opens the writer: one frame (framecount 1, or -1 for "unknown"), no module state.
// 0x83455D48
template <>
int WriteOpen<2>(rw::core::filesys::IFileStream *filestream, int framecount, WriterHandle *handle)
{
    // The frame count is fixed to 1.

    rwASSERTM(framecount==1 || framecount==-1, ("RAW: Framecount out of range"));
    handle->SetStream(filestream);
    handle->SetModuleState(NULL);
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(1);
    return 0;
}

/// Writes the header and the pixels (2048 byte cache; one write for packed float rows). -1: unknown format.
// 0x834A0870
template <>
int Write<2>(WriterHandle &handle, Image &image, Meta * /* meta */)
{
    enum { kByteCacheSize = 2048 };
    unsigned char rawheader[4];
    unsigned char localByteCache[kByteCacheSize];

    rw::core::filesys::IFileStream *file = handle.GetStream();
    const unsigned int width = image.GetWidth(0);
    const unsigned int height = image.GetHeight(0);
    const Image::Format format = image.GetFormat();
    const unsigned int pitch = image.GetPitch(0);

    // Bytes per pixel.
    int bypp;
    if (format == Image::FORMAT_R8G8B8)
    {
        bypp = 3;
    }
    else if (format == Image::FORMAT_A8R8G8B8)
    {
        bypp = 4;
    }
    else if (format == Image::FORMAT_A32B32G32R32F)
    {
        bypp = 16;
    }
    else
    {
        return -1;
    }

    rawheader[0] = static_cast<unsigned char>(width);
    rawheader[1] = static_cast<unsigned char>(width >> 8);
    rawheader[2] = static_cast<unsigned char>(height);
    rawheader[3] = static_cast<unsigned char>(height >> 8);
    file->Write(rawheader, 4);

    if (format == Image::FORMAT_R8G8B8)
    {
        // As red, green, blue bytes.
        TexelBlock::Iterator<TexelBlock::R8G8B8, TexelBlock::IteratorBase> it(&image, Image::LOCK_READ,
                                                                             TexelBlock::TRAVERSE_TEXEL | TexelBlock::TRAVERSE_ROW);
        TexelBlock::Iterator<TexelBlock::R8G8B8, TexelBlock::IteratorBase> end;
        while (end != it)
        {
            int count = kByteCacheSize / bypp;
            unsigned char *cache = localByteCache;
            while (count > 0)
            {
                if (end == it)
                {
                    break;
                }

                --count;
                cache[0] = it->red;
                cache[1] = it->green;
                cache[2] = it->blue;
                cache += 3;
                ++it;
            }

            file->Write(localByteCache, kByteCacheSize - kByteCacheSize % bypp - count * bypp);
        }
    }
    else if (format == Image::FORMAT_A8R8G8B8)
    {
        // As red, green, blue, alpha bytes.
        TexelBlock::Iterator<TexelBlock::A8R8G8B8, TexelBlock::IteratorBase> it(&image, Image::LOCK_READ,
                                                                               TexelBlock::TRAVERSE_TEXEL | TexelBlock::TRAVERSE_ROW);
        TexelBlock::Iterator<TexelBlock::A8R8G8B8, TexelBlock::IteratorBase> end;
        while (end != it)
        {
            int count = kByteCacheSize / bypp;
            unsigned char *cache = localByteCache;
            while (count > 0)
            {
                if (end == it)
                {
                    break;
                }

                --count;
                cache[0] = it->red;
                cache[1] = it->green;
                cache[2] = it->blue;
                cache[3] = it->alpha;
                cache += 4;
                ++it;
            }

            file->Write(localByteCache, kByteCacheSize - count * bypp);
        }
    }
    else if (format == Image::FORMAT_A32B32G32R32F)
    {
        if (pitch == bypp * width)
        {
            // Packed rows: the whole buffer at once.
            file->Write(image.GetPixelBuffer(), pitch * height);
            return 0;
        }

        // Row by row. The iterator is never advanced, so this writes the first row forever (binary bug,
        // kept).
        TexelBlock::Iterator<TexelBlock::A32B32G32R32F, TexelBlock::IteratorBase> it(&image, Image::LOCK_READ,
                                                                                    TexelBlock::TRAVERSE_ROW);
        TexelBlock::Iterator<TexelBlock::A32B32G32R32F, TexelBlock::IteratorBase> end;
        while (end != it)
        {
            file->Write(&*it, pitch);
        }
    }
    else
    {












        rwASSERTM(0, ("Unknown image format specified: %d.", format));
    }

    return 0;
}

// 0x83455DE0: closes the writer (nothing to free).
template <>
int WriteClose<2>(WriterHandle & /* handle */)
{
    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
