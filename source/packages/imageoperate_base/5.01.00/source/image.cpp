// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::Image: creating, cloning and destroying images and their buffers,
/// buffer sizes and resource descriptors, format queries, locking a mipmap level, sub-rectangles,
/// the arena callbacks, and the deprecated size and alignment queries.
///
/// The asserts and rwDEPRECATED pass __LINE__: the functions that have them sit on their lines of
/// the original source (the PDB's), so the line numbers are the ones the game passes.

#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/base/endianswap.h"
#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/texelblock_inl.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/manager.h"

#include <string.h>








namespace rw {








/**
  \brief Converts an image format to the byte order of the target, as an unsigned int. Host and
         target have the same byte order here (RWENDIANSWAP32 does nothing), and nothing in this
         file calls it.
  \param format  The format to convert in place.
*/
// 0x83447698
static void EndianSwap(graphics::imageoperate::Image::Format &format)
{
    RWENDIANSWAP32(format);
}

namespace graphics {
namespace imageoperate {













/**
  \brief The size of the single allocation that holds an image: the pixel buffer, the palette at
         the next surface alignment boundary, and the Image object itself at the next 4-byte
         boundary (the layout Image::Initialize builds).
  \param imageDescriptor  The image's descriptor.
  \return                 The size in bytes.
*/
// 0x834873C8
static unsigned int CalculateEntireImageSize(const Image::Descriptor &imageDescriptor)
{
    const unsigned int alignment = imageDescriptor.GetAlignment();
    unsigned int size = Image::GetPixelBufferSize(imageDescriptor);

    const Image::Format paletteFormat = imageDescriptor.GetPaletteFormat();
    if (paletteFormat != Image::FORMAT_NA)
    {
        size = rw::SizeAlign(size, alignment);
        size += ImageFormatInfo::GetPixelBufferSize(paletteFormat, imageDescriptor.GetNumPaletteEntries(), imageDescriptor.GetNumPalettes(), 0);
    }

    return rw::SizeAlign(size, 4) + sizeof(Image);
}










/**
  \brief The size of one mipmap level of an image: pitch times rows of blocks (pixel rows for a
         format that is not block compressed), times six for a cube map, times the level's slices
         for a volume or the slices for an array.
  \param imageDescriptor  The image's descriptor.
  \param mipmapLevel      The mipmap level.
  \return                 The size in bytes.
*/
// 0x8346EFF8
unsigned int CalculateMipmapLevelSize(const Image::Descriptor &imageDescriptor, unsigned int mipmapLevel)
{
    ImageFormatInfo::BlockDesc block;
    ImageFormatInfo::GetBlockDescription(&block, imageDescriptor.GetFormat());

    unsigned int numBlockRows = ((imageDescriptor.GetHeight() >> mipmapLevel) + block.numVerticalPixels - 1) /
                                block.numVerticalPixels;
    if (numBlockRows == 0)
    {
        numBlockRows = 1;
    }

    unsigned int size = imageDescriptor.GetPitch(mipmapLevel) * numBlockRows;
    const Image::Type type = imageDescriptor.GetType();

    if (type == Image::CUBEMAP)
    {
        return size * Image::CUBEFACES_MAX;
    }

    if ((type == Image::VOLUME) || (type == Image::ARRAY))
    {
        // A volume halves its slices with each level, an array keeps them.
        unsigned int depth = (type == Image::VOLUME) ? (imageDescriptor.GetNumVolumeSlices() >> mipmapLevel)
                                                     : imageDescriptor.GetNumVolumeSlices();
        if (depth == 0)
        {
            depth = 1;
        }
        size *= depth;
    }

    return size;
}

























/**
  \brief Constructs an empty image: the default descriptor (no format, 0 x 0 pixels), no buffers,
         no flags, the first cube face active.
*/
// 0x8346F0D0
Image::Image()
{
    mData.mFlags = 0;
    mData.mPixelBuffer = NULL;
    mData.mPalette = NULL;
    mData.mActiveFace = CUBEFACES_FIRST;
    // (The descriptor's constructor has already set the host's byte order.)
    mData.mDescriptor.SetEndianness(ENDIAN_HOST);
}







/**
  \brief Constructs an image that shares another image's buffers: it neither owns them nor holds
         the other image's write lock.
  \param other  The image to copy.
*/
// 0x8345CAA8
Image::Image(const Image &other)
: mData(other.mData)
{
    mData.mFlags &= ~(ISWRITELOCKED | ISPALETTEOWNED | ISPIXELBUFOWNED);
}










/**
  \brief Destroys the image object. The buffers stay: DestroyBuffers frees the ones the image
         owns, Destroy the single allocation of CreateImage or Clone.
*/
// 0x83447740
Image::~Image()
{
}









/**
  \brief Makes this image share another image's buffers, as the copy constructor.
  \param other  The image to copy.
  \return       This image.
*/
// 0x8345CB48
Image &Image::operator=(const Image &other)
{
    if (this != &other)
    {
        mData = other.mData;
        mData.mFlags &= ~(ISWRITELOCKED | ISPALETTEOWNED | ISPIXELBUFOWNED);
    }

    return *this;
}












/**
  \brief Tells whether two images are the same image: they share their pixel buffer.
  \param other  The image to compare with.
  \return       True when the pixel buffers are the same.
*/
// 0x834477D8
bool Image::operator==(const Image &other) const
{
    return mData.mPixelBuffer == other.mData.mPixelBuffer;
}



/**
  \brief Tells whether two images are different images (different pixel buffers).
  \param other  The image to compare with.
  \return       True when the pixel buffers differ.
*/
// 0x834477F0
bool Image::operator!=(const Image &other) const
{
    return mData.mPixelBuffer != other.mData.mPixelBuffer;
}










/**
  \brief Creates a copy of the image in a single new allocation (as CreateImage) and copies the
         pixels and, for an indexed image, the palette.
  \param allocator  The allocator, or NULL for the manager's.
  \return           The copy (free it with Destroy).
*/
// 0x8349D288
Image *Image::Clone(rw::IResourceAllocator *allocator) const
{
    rw::ResourceDescriptor resourceDesc;
    rw::Resource resource;

    // Made as CreateImage makes an image: one block for the pixels, the palette and the Image.
    // (The message's "clone and invalid image" is the binary's.)
    rwASSERTM(IsValid(),
              ("Attempt to clone and invalid image"));

    if (allocator == NULL)
    {
        allocator = Manager::GetAllocator();
        rwASSERTM(allocator != 0,
                  ("Image operate manager instance does not exist, call Manager::Initialize"));
    }

    resourceDesc = GetResourceDescriptor(mData.mDescriptor);
    resource = allocator->Allocate(resourceDesc, "imageoperate");
    Image *clone = Initialize(resource, mData.mDescriptor);

    // The copy takes the flags as they are, the ownership flags included, although its buffers
    // are part of its own allocation.
    clone->mData.mFlags = mData.mFlags;
    clone->mData.mActiveFace = mData.mActiveFace;

    // Copy the pixels, and the palette of an indexed image.
    unsigned int size = GetPixelBufferSize();
    RwMemcpy(clone->mData.mPixelBuffer, mData.mPixelBuffer, size);

    // (Only an indexed image's palette is copied, although any image may have one.)
    if (IsIndexed())
    {
        size = GetPaletteSize();
        RwMemcpy(clone->mData.mPalette, mData.mPalette, size);
    }

    return clone;
}










/**
  \brief Builds an image in a resource allocated for GetResourceDescriptor: the pixel buffer at
         the start, then the palette at the next surface alignment boundary, then the Image
         object at the next 4-byte boundary (not constructed: the descriptor is set and the
         other members are written).
  \param resource         The resource; its main memory holds the image.
  \param imageDescriptor  The image's descriptor.
  \return                 The image, or NULL when the resource has no main memory.
*/
// 0x83487430
Image *Image::Initialize(const rw::Resource &resource, const Image::Descriptor &imageDescriptor)
{
    unsigned char *memory = static_cast<unsigned char *>(resource.GetMemoryResource());
    if (memory == NULL)
    {
        return NULL;
    }

    const unsigned int pixelBufferSize = GetPixelBufferSize(imageDescriptor);
    const unsigned int paletteSize = GetPaletteSize(imageDescriptor);
    const unsigned int alignment = imageDescriptor.GetAlignment();

    void *pixelBuffer = memory;
    unsigned char *end = memory + pixelBufferSize;
    unsigned char *palette = NULL;
    if (imageDescriptor.GetPaletteFormat() != FORMAT_NA)
    {
        // The palette starts at the next surface alignment boundary (a power of two) after the
        // pixels.
        palette =reinterpret_cast<unsigned char *>((reinterpret_cast<unsigned int>(end) + alignment - 1) & ~(alignment - 1));
        end = palette + paletteSize;
    }

    Image *image = reinterpret_cast<Image *>((reinterpret_cast<unsigned int>(end) + 3) & ~3);
    image->SetImageDescriptor(imageDescriptor);
    image->mData.mPixelBuffer = pixelBuffer;
    image->mData.mPalette = palette;
    image->mData.mFlags = 0;
    image->mData.mActiveFace = CUBEFACES_FIRST;
    return image;
}





























/**
  \brief Frees an image made by CreateImage or Clone: the block that holds the pixel buffer, the
         palette and the image (freed at the lowest of their addresses).
  \param image      The image.
  \param allocator  The allocator it came from, or NULL for the manager's.
*/
// 0x8346F128
void Image::Destroy(Image *image, rw::IResourceAllocator *allocator)
{
    if (allocator == NULL)
    {
        allocator = Manager::GetAllocator();
    }

    void *block = image;
    if ((image->mData.mPixelBuffer != NULL) && (image->mData.mPixelBuffer < block))
    {
        block = image->mData.mPixelBuffer;
    }
    if ((image->mData.mPalette != NULL) && (image->mData.mPalette < block))
    {
        block = image->mData.mPalette;
    }

    allocator->Free(rw::Resource(block));
}






























/**
  \brief Creates an image, its pixel buffer and its palette in a single allocation.
  \param imageDescriptor  The image's descriptor.
  \param allocator        The allocator, or NULL for the manager's.
  \return                 The image (free it with Destroy), or NULL when the allocation failed.
*/
// 0x8349D528
Image *Image::CreateImage(const Image::Descriptor &imageDescriptor, rw::IResourceAllocator *allocator)
{
    rw::ResourceDescriptor desc;
    rw::Resource res;

    // One block holds the pixel buffer, the palette and the Image object (see Initialize), so
    // Destroy frees the image with one call.

    if (allocator == NULL)
    {
        allocator = Manager::GetAllocator();
        rwASSERTM(allocator != 0, ("ImageOperate manager instance does not exist, call Manager::Initialize"));
    }

    desc = GetResourceDescriptor(imageDescriptor);
    res = allocator->Allocate(desc, "imageoperate");
    return Initialize(res, imageDescriptor);
}















/**
  \brief Allocates a pixel buffer and, for an image with a palette format, a palette for an image
         that has neither, as two allocations the image owns (DestroyBuffers frees them).
  \param image      The image.
  \param allocator  The allocator, or NULL for the manager's.
  \return           0, or -1 when the image already has a pixel buffer or a palette.
*/
// 0x834874F0
int Image::CreateBuffers(Image &image, rw::IResourceAllocator *allocator)
{
    rw::ResourceDescriptor desc;
    rw::Resource res;

    if ((image.mData.mPixelBuffer != 0) || (image.mData.mPalette != 0))
    {
        // The assert repeats the test of the if, so it never fires (as in the binary).
        rwASSERTM((image.mData.mPixelBuffer != 0) || (image.mData.mPalette != 0),
                  ("Cannot create buffers when pixel buffer or palette is non-NULL."));
        return -1;
    }

    if (allocator == NULL)
    {
        allocator = Manager::GetAllocator();
        rwASSERTM(allocator != 0,
                  ("ImageOperate manager instance does not exist, call Manager::Initialize."));
    }

    if (ImageFormatInfo::IsIndexed(image.GetFormat()))
    {
        // The palette holds the colors of an indexed image: it needs a format, and not an indexed
        // one.

        rwASSERTM((image.GetPaletteFormat() != Image::FORMAT_NA) && (!ImageFormatInfo::IsIndexed(image.GetPaletteFormat())),
                  ("Images with an indexed image format must have a valid, non-indexed palette format."));
    }

    desc = GetPixelBufferDescriptor(image.mData.mDescriptor);
    if (desc.GetMemoryResourceDescriptor().GetSize() != 0)
    {
        res = allocator->Allocate(desc, "imageoperate");
        image.mData.mPixelBuffer = res.GetMemoryResource();
        image.SetFlag(ISPIXELBUFOWNED, true);
    }

    desc = GetPaletteDescriptor(image.mData.mDescriptor);
    if (desc.GetMemoryResourceDescriptor().GetSize() != 0)
    {
        res = allocator->Allocate(desc, "imageoperate");
        image.mData.mPalette = res.GetMemoryResource();
        image.SetFlag(ISPALETTEOWNED, true);
    }

    return 0;
}






/**
  \brief Frees the pixel buffer and the palette an image owns (made by CreateBuffers) and clears
         them; buffers the image does not own stay as they are.
  \param image      The image.
  \param allocator  The allocator the buffers came from, or NULL for the manager's.
  \return           0.
*/
// 0x8346F1C8
int Image::DestroyBuffers(Image &image, rw::IResourceAllocator *allocator)
{
    // Only owned buffers are freed: a buffer set with SetPixelBuffer or SetPalette belongs to
    // the caller.

    if (allocator == NULL)
    {
        allocator = Manager::GetAllocator();
        rwASSERTM(allocator != 0, ("ImageOperate manager instance does not exist, call Manager::Initialize."));
    }

    if (image.IsPixelBufferOwned() && (image.mData.mPixelBuffer != NULL))
    {
        allocator->Free(rw::Resource(image.mData.mPixelBuffer));
        image.mData.mPixelBuffer = NULL;
        image.SetFlag(ISPIXELBUFOWNED, false);
    }

    if (image.IsPaletteOwned() && (image.mData.mPalette != NULL))
    {
        allocator->Free(rw::Resource(image.mData.mPalette));
        image.mData.mPalette = NULL;
        image.SetFlag(ISPALETTEOWNED, false);
    }

    return 0;
}




/**
  \brief Does nothing: an image holds no reference to release (Destroy and DestroyBuffers free
         images and buffers).
*/
// 0x83447810
void Image::Release()
{
}















/**
  \brief The size of the pixel buffer of an image: the sizes of all its mipmap levels, each level
         starting on a surface alignment boundary.
  \param imageDescriptor  The image's descriptor.
  \return                 The size in bytes.
*/
// 0x8346F318
unsigned int Image::GetPixelBufferSize(const Image::Descriptor &imageDescriptor)
{
    unsigned int size = 0;
    const unsigned int numMipmapLevels = imageDescriptor.GetNumMipmapLevels();
    const unsigned int alignment = imageDescriptor.GetAlignment();

    // The levels follow one another, the largest first; Lock steps over the levels before the
    // one it locks in the same way.




    rwASSERT(numMipmapLevels != 0);

    for (unsigned int mipmapLevel = 0; mipmapLevel < numMipmapLevels; ++mipmapLevel)
    {
        size += rw::SizeAlign(CalculateMipmapLevelSize(imageDescriptor, mipmapLevel), alignment);
    }

    return size;
}













/**
  \brief The size of one mipmap level of an image.
  \param imageDescriptor  The image's descriptor.
  \param mipmapLevel      The mipmap level.
  \return                 The size in bytes.
*/
// 0x8346F3C8
unsigned int Image::GetMipmapLevelSize(const Image::Descriptor &imageDescriptor, unsigned int mipmapLevel)
{
    return CalculateMipmapLevelSize(imageDescriptor, mipmapLevel);
}



/**
  \brief The size of the palette of an image (all its palettes).
  \param imageDescriptor  The image's descriptor.
  \return                 The size in bytes, 0 for an image without a palette format.
*/
// 0x8345CB90
unsigned int Image::GetPaletteSize(const Image::Descriptor &imageDescriptor)
{
    if (imageDescriptor.GetPaletteFormat() == FORMAT_NA)
    {
        return 0;
    }

    return ImageFormatInfo::GetPixelBufferSize(imageDescriptor.GetPaletteFormat(), imageDescriptor.GetNumPaletteEntries(),
                                               imageDescriptor.GetNumPalettes(), 0);
}









/// The size of the image's pixel buffer (GetPixelBufferSize of its descriptor).
// 0x8346F3D0
unsigned int Image::GetPixelBufferSize() const
{
    rwASSERTM(IsDescriptorValid(),
              ("Image::GetPixelBufferSize contained image descriptor is not valid"));
    return GetPixelBufferSize(mData.mDescriptor);
}
/// The size of one mipmap level of the image.
// 0x8346F488
unsigned int Image::GetMipmapLevelSize(unsigned int mipmapLevel) const
{
    rwASSERTM(IsDescriptorValid(),
              ("Image::GetMipmapLevelSize contained image descriptor is not valid"));
    return GetMipmapLevelSize(mData.mDescriptor, mipmapLevel);
}
/// The size of the image's palette.
// 0x8345CBB8
unsigned int Image::GetPaletteSize() const
{
    rwASSERTM(IsDescriptorValid(),
              ("Image::GetPaletteSize contained image descriptor is not valid"));
    return GetPaletteSize(mData.mDescriptor);
}


















/**
  \brief The resource descriptor of a pixel buffer: its size, with the surface alignment.
  \param imageDescriptor  The image's descriptor.
  \return                 The resource descriptor.
*/
// 0x8346F550
rw::ResourceDescriptor Image::GetPixelBufferDescriptor(const Image::Descriptor &imageDescriptor)
{
    const unsigned int size = GetPixelBufferSize(imageDescriptor);
    return rw::ResourceDescriptor(size, imageDescriptor.GetAlignment());
}





/**
  \brief The resource descriptor of a palette: its size, with the surface alignment.
  \param imageDescriptor  The image's descriptor.
  \return                 The resource descriptor (size 0 for an image without a palette format).
*/
// 0x8346F5A0
rw::ResourceDescriptor Image::GetPaletteDescriptor(const Image::Descriptor &imageDescriptor)
{
    const unsigned int size = GetPaletteSize(imageDescriptor);
    return rw::ResourceDescriptor(size, imageDescriptor.GetAlignment());
}










/**
  \brief The resource descriptor of the single allocation that CreateImage and Clone make: pixel
         buffer, palette and Image object, with the surface alignment.
  \param imageDescriptor  The image's descriptor.
  \return                 The resource descriptor.
*/
// 0x834877C8
rw::ResourceDescriptor Image::GetResourceDescriptor(const Image::Descriptor &imageDescriptor)
{
    const unsigned int size = CalculateEntireImageSize(imageDescriptor);
    return rw::ResourceDescriptor(size, imageDescriptor.GetAlignment());
}





















/**
  \brief Sets a pixel buffer the caller owns (the image does not free it).
  \param pixelBuffer  The pixel buffer.
*/
// 0x83447818
void Image::SetPixelBuffer(void *pixelBuffer)
{
    // (The message's "as once" is the binary's.)
    rwASSERTM(!IsPixelBufferOwned(),
              ("Image::SetPixelBuffer image owns pixel buffer, two usage styles cannot be used as once (memory leak imminent)."));
    mData.mPixelBuffer = pixelBuffer;
    SetFlag(ISPIXELBUFOWNED, false);
}






















/**
  \brief Sets a palette the caller owns (the image does not free it).
  \param paletteBuffer  The palette.
*/
// 0x834478C0
void Image::SetPalette(void *paletteBuffer)
{
    // (The message's "as once" is the binary's.)
    rwASSERTM(!IsPaletteOwned(),
              ("Image::SetPalette image owns palette, two usage styles cannot be used as once (memory leak imminent)."));
    mData.mPalette = paletteBuffer;
    SetFlag(ISPALETTEOWNED, false);
}






/**
  \brief The bits per pixel of the image's format.
  \return  The depth in bits.
*/
// 0x8345CC98
unsigned int Image::GetDepth() const
{
    rwASSERTM(IsDescriptorValid(),
              ("Image::GetDepth contained image descriptor is not valid"));
    return ImageFormatInfo::GetDepth(GetFormat());
}



/**
  \brief The bits per palette entry of the image's palette format.
  \return  The depth in bits.
*/
// 0x8345CD50
unsigned int Image::GetPaletteEntryDepth() const
{
    rwASSERTM(IsDescriptorValid(),
              ("Image::GetPaletteDepth contained image descriptor is not valid"));
    return ImageFormatInfo::GetDepth(GetPaletteFormat());
}








/**
  \brief Tells whether the pixel data is big-endian.
  \return  True for big-endian pixel data.
*/
// 0x83447968
bool Image::IsBigEndian() const
{
    return GetEndianness() == ENDIAN_BIG;
}




/**
  \brief Tells whether the image's format is block compressed.
  \return  True for a compressed format.
*/
// 0x8345CE08
bool Image::IsCompressed() const
{
    rwASSERTM(IsDescriptorValid(),
              ("Image::IsCompressed contained image descriptor is not valid"));
    return ImageFormatInfo::IsCompressed(GetFormat());
}



/**
  \brief Tells whether the image's format is indexed (it needs a palette).
  \return  True for an indexed format.
*/
// 0x8345CED0
bool Image::IsIndexed() const
{
    rwASSERTM(IsDescriptorValid(),
              ("Image::IsIndexed contained image descriptor is not valid"));
    return ImageFormatInfo::IsIndexed(GetFormat());
}



/**
  \brief Tells whether the image's format has an alpha channel.
  \return  True when the format has alpha.
*/
// 0x8345CF98
bool Image::SupportsAlpha() const
{
    rwASSERTM(IsDescriptorValid(),
              ("Image::SupportsAlpha contained image descriptor is not valid"));
    return ImageFormatInfo::SupportsAlpha(GetFormat());
}










/**
  \brief Tells whether the image can be used: a valid descriptor, a pixel buffer, and for an
         indexed format a palette.
  \return  True for a usable image.
*/
// 0x8345D050
bool Image::IsValid() const
{
    return IsDescriptorValid() && (mData.mPixelBuffer != NULL) &&
           (!ImageFormatInfo::IsIndexed(GetFormat()) || (mData.mPalette != NULL));
}










/**
  \brief Sets the cube face that the three-parameter Lock locks.
  \param face  The cube face.
*/
// 0x83447988
void Image::SetActiveFace(Image::CubeFaces face)
{
    mData.mActiveFace = face;
}




/**
  \brief Gets the cube face that the three-parameter Lock locks.
  \return  The cube face.
*/
// 0x83447990
Image::CubeFaces Image::GetActiveFace() const
{
    return static_cast<Image::CubeFaces>(mData.mActiveFace);
}







/**
  \brief Sets the image's descriptor (the buffers are left as they are).
  \param desc  The descriptor.
  \return      0.
*/
// 0x83447998
int Image::SetImageDescriptor(const Image::Descriptor &desc)
{
    mData.mDescriptor = desc;
    return 0;
}













/**
  \brief Locks a mipmap level of the image: steps over the levels before it in the pixel buffer
         and describes the level's pixels, pitch and slices. A write lock fails while another one
         is held.
  \param lockFlags    LOCK_READ, LOCK_WRITE or LOCK_READWRITE, optionally with LOCK_NONCOHERENT.
  \param lockedImage  Receives the locked pixels and palette.
  \param mipmapLevel  The mipmap level.
  \param face         The cube face, for a cube map.
  \return             0, or -1 when the image has no pixel buffer or is already locked for writing.
*/
// 0x8346F610
int Image::Lock(unsigned int lockFlags, Image::Locked &lockedImage, unsigned int mipmapLevel, Image::CubeFaces face)
{
    // The pixel buffer holds the mipmap levels one after the other, each on a surface alignment
    // boundary; a level holds the six faces of a cube map one after the other, or the slices of
    // a volume or an array.
    rwASSERTM(mipmapLevel < GetImageDescriptor().GetNumMipmapLevels(),
              ("Image::Lock mipmap level out of range"));

    if (mData.mPixelBuffer == NULL)
    {
        return -1;
    }
    if ((lockFlags & LOCK_WRITE) && IsLockedForWrite())
    {
        return -1;
    }

    ImageFormatInfo::BlockDesc block;
    ImageFormatInfo::GetBlockDescription(&block, mData.mDescriptor.GetFormat());

    unsigned char *pixels = static_cast<unsigned char *>(mData.mPixelBuffer);

    // Rows of blocks (pixel rows for a format that is not block compressed) in the top level.
    unsigned int numBlockRows = (GetHeight() + block.numVerticalPixels - 1) / block.numVerticalPixels;
    if (numBlockRows == 0)
    {
        numBlockRows = 1;
    }

    const Image::Type type = GetType();
    unsigned int depth = 1;
    if (type == CUBEMAP)
    {
        depth = CUBEFACES_MAX;
    }
    unsigned int pitch = mData.mDescriptor.GetPitch(0);

    for (unsigned int level = 0; level < mipmapLevel; ++level)
    {
        if ((type == VOLUME) || (type == ARRAY))
        {
            depth = GetNumVolumeSlices(level);
            if (depth == 0)
            {
                depth = 1;
            }
        }

        pixels += rw::SizeAlign(pitch * depth * numBlockRows, mData.mDescriptor.GetAlignment());

        // The rows halve with each level (they are not recomputed from the level's height).
        numBlockRows >>= 1;
        if (numBlockRows == 0)
        {
            numBlockRows = 1;
        }
        pitch = mData.mDescriptor.GetPitch(level + 1);
    }

    lockedImage.pixels = pixels;
    lockedImage.palette = mData.mPalette;
    lockedImage.image = this;
    lockedImage.pitch = pitch;
    lockedImage.sliceOffset = 0;
    lockedImage.lockFlags = lockFlags;
    lockedImage.volumeDepth = 1;

    if ((type == VOLUME) || (type == ARRAY))
    {
        lockedImage.sliceOffset = pitch * numBlockRows;
        lockedImage.volumeDepth = GetNumVolumeSlices(mipmapLevel);
        if (lockedImage.volumeDepth == 0)
        {
            lockedImage.volumeDepth = 1;
        }
    }
    else if (type == CUBEMAP)
    {
        // Only the requested face is locked.
        lockedImage.volumeDepth = CUBEFACES_MAX;
        lockedImage.sliceOffset = pitch * numBlockRows;
        lockedImage.pixels = pixels + lockedImage.sliceOffset * face;
    }

    if (lockFlags & LOCK_WRITE)
    {
        SetFlag(ISWRITELOCKED, true);
    }

    return 0;
}































/**
  \brief Locks a mipmap level of a const image, for reading only.
  \param lockFlags    LOCK_READ, optionally with LOCK_NONCOHERENT.
  \param lockedImage  Receives the locked pixels and palette.
  \param mipmapLevel  The mipmap level.
  \param face         The cube face, for a cube map.
  \return             The result of the non-const Lock, or -1 for a write lock.
*/
// 0x8346F8A8
int Image::Lock(unsigned int lockFlags, Image::Locked &lockedImage, unsigned int mipmapLevel, Image::CubeFaces face) const
{
    if (lockFlags & LOCK_WRITE)
    {
        // A const image cannot be written: a write lock fails here, before the non-const Lock
        // would set the image's write-lock flag.
        //
        // (A read lock of a const image goes through the non-const Lock below, which writes
        // nothing to the image without LOCK_WRITE.)
        //
        rwASSERTM(0, ("Cannot lock a constant image for write"));
        return -1;
    }

    return const_cast<Image *>(this)->Lock(lockFlags, lockedImage, mipmapLevel, face);
}










/**
  \brief Unlocks a lock made by Lock: clears the write-lock flag of a write lock.
  \param lockedImage  The lock.
  \return             0.
*/
// 0x83447A10
int Image::Unlock(Image::Locked &lockedImage) const
{
    if (lockedImage.lockFlags & LOCK_WRITE)
    {
        const_cast<Image *>(this)->SetFlag(ISWRITELOCKED, false);
    }

    return 0;
}















/**
  \brief Makes an image that shows a rectangle of one mipmap level, volume slice and cube face of
         this image: a plain single-level image whose pixel buffer points into this image's
         pixels, with this image's pitch, format and palette. The rectangle must cover whole
         blocks of a block-compressed format.
  \param outImage     Receives the sub-image (it does not own its buffers).
  \param left         Left edge in pixels.
  \param top          Top edge in pixels.
  \param width        Width in pixels.
  \param height       Height in pixels.
  \param mipmapLevel  The mipmap level.
  \param volumeSlice  The volume (or array) slice.
  \param cubeFace     The cube face.
*/
// 0x8349D658
void Image::GetSubrectangle(Image *outImage, unsigned int left, unsigned int top, unsigned int width,
                            unsigned int height, unsigned int mipmapLevel, unsigned int volumeSlice, unsigned int cubeFace)
{
    // Nothing is copied: outImage becomes a view of this image's pixels.
    rwASSERT(outImage != NULL);

    // GetWidth() and GetHeight() are the top level's (at least 1); the level's size is that
    // shifted by the level, at least 1.
    rwASSERTM(mipmapLevel < GetNumMipmapLevels(),
              ("Mipmap level %u is out of range. This image has %u mipmap levels.", mipmapLevel, GetNumMipmapLevels()));

    unsigned int mipWidth = GetWidth() >> mipmapLevel;
    mipWidth = (mipWidth > 1) ? mipWidth : 1;
    unsigned int mipHeight = GetHeight() >> mipmapLevel;
    mipHeight = (mipHeight > 1) ? mipHeight : 1;

    rwASSERTM((left < mipWidth) && ((left + width) <= mipWidth) && (top < mipHeight) && ((top + height) <= mipHeight),
              ("Rectangle bounds outside of the image bounds"));

    // (The first message's "% u" has no argument in the binary.)
    ImageFormatInfo::BlockDesc blockDesc;
    ImageFormatInfo::GetBlockDescription(&blockDesc, GetFormat());
    rwASSERTM(left % blockDesc.numHorizontalPixels == 0, ("Left x coordinate % u is not a multiple of the block width"));
    rwASSERTM(width % blockDesc.numHorizontalPixels == 0, ("width is not a multiple of the block width"));
    rwASSERTM(top % blockDesc.numVerticalPixels == 0, ("Top y coordinate is not a multiple of the block height"));
    rwASSERTM(height % blockDesc.numVerticalPixels == 0, ("height is not a multiple of the block height"));

    // The block of the rectangle's top left corner.
    const unsigned int blockX = left / blockDesc.numHorizontalPixels;
    const unsigned int blockY = top / blockDesc.numVerticalPixels;

    Image::Descriptor &outDescriptor = outImage->GetImageDescriptor();
    outDescriptor.SetType(NORMAL);
    outDescriptor.SetEndianness(GetEndianness());
    outDescriptor.SetAlignment(GetAlignment());
    outDescriptor.SetPitch(GetPitch(0));
    outDescriptor.SetWidth(width);
    outDescriptor.SetHeight(height);
    outDescriptor.SetNumVolumeSlices(1);
    outDescriptor.SetNumCubeFaces(1);
    outDescriptor.SetNumMipmapLevels(1);
    outDescriptor.SetFormat(GetFormat());
    outDescriptor.SetNumPaletteEntries(GetNumPaletteEntries());
    outDescriptor.SetPaletteFormat(GetPaletteFormat());
    outDescriptor.SetNumPalettes(GetNumPalettes());

    // The iterator locks this image (read/write) for the level's pitch and the rectangle's first
    // pixel; the lock ends with the iterator.
    TexelBlock::RandomIterator randomIt(this, LOCK_READWRITE);
    randomIt.SetMipmapLevel(mipmapLevel);
    outDescriptor.SetPitch(randomIt.GetIteratorData().rowPitch);
    outImage->SetPixelBuffer(randomIt.GetPixel(blockX, blockY, volumeSlice, cubeFace));
    outImage->SetPalette(mData.mPalette);
}











/**
  \brief Makes an image that shows one slice of a mipmap level of an array image (the whole level
         of that slice, see GetSubrectangle).
  \param outImage     Receives the slice.
  \param mipmapLevel  The mipmap level.
  \param index        The array slice.
*/
// 0x8349DB08
void Image::GetImageAtIndex(Image *outImage, unsigned int mipmapLevel, unsigned int index)
{
    // An array keeps its slice count at every level.
    rwASSERTM(GetImageDescriptor().GetType() == Image::ARRAY,
              ("Image must be of type ARRAY"));

    unsigned int mipWidth = GetWidth() >> mipmapLevel;
    mipWidth = (mipWidth > 1) ? mipWidth : 1;
    unsigned int mipHeight = GetHeight() >> mipmapLevel;
    mipHeight = (mipHeight > 1) ? mipHeight : 1;

    GetSubrectangle(outImage, 0, 0, mipWidth, mipHeight, mipmapLevel, index, 0);
}



/**
  \brief Arena unfix callback of an Image: replaces the pixel buffer and palette pointers with
         arena ids. A buffer that is already an object of the arena gets its id; one that is not
         is added to the arena as an object of its own first.
  \param ptr               The image.
  \param sizeAndAlignment  The unfix context (its iterator gives the arena).
  \return                  sizeAndAlignment.
*/
// 0x8346F930
rw::core::arena::SizeAndAlignment *Image::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    Image *image = static_cast<Image *>(ptr);

    if (image->mData.mPixelBuffer != NULL)
    {
        void *object = image->mData.mPixelBuffer;
        if (offset->iterator->GetArena()->ConvertExistingObjectToId(&object))
        {
            image->mData.mPixelBuffer = object;
        }
        else
        {
            rw::Resource pixelBuffer(image->mData.mPixelBuffer);
            offset->iterator->GetArena()->AddObject(pixelBuffer, 0, GetPixelBufferDescriptor(image->mData.mDescriptor));
            image->mData.mPixelBuffer = reinterpret_cast<void *>(offset->iterator->GetArena()->ObjectToId(image->mData.mPixelBuffer));
        }
    }

    if (image->mData.mPalette != NULL)
    {
        void *object = image->mData.mPalette;
        if (offset->iterator->GetArena()->ConvertExistingObjectToId(&object))
        {
            image->mData.mPalette = object;
            return offset;
        }

        rw::Resource palette(image->mData.mPalette);
        offset->iterator->GetArena()->AddObject(palette, 0, GetPaletteDescriptor(image->mData.mDescriptor));
        image->mData.mPalette = reinterpret_cast<void *>(offset->iterator->GetArena()->ObjectToId(image->mData.mPalette));
    }

    return offset;
}

































/**
  \brief Arena fixup callback of an Image: replaces the pixel buffer and palette ids with the
         objects' addresses (the pixel buffer always, the palette when the image has one).
  \param ptr       The image.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x8345D0D0
unsigned int Image::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    Image *image = static_cast<Image *>(ptr);

    iterator->GetArena()->ReplaceIdWithObject(image->mData.mPixelBuffer);
    if (image->mData.mPalette != NULL)
    {
        iterator->GetArena()->ReplaceIdWithObject(image->mData.mPalette);
    }

    return 1;
}

































/// Arena refix callback of an Image: the same as Fixup.
// 0x8345D138
void Image::Refix(void *ptr, void * /* base */, rw::core::arena::ArenaIterator *iterator)
{
    Image *image = static_cast<Image *>(ptr);

    iterator->GetArena()->ReplaceIdWithObject(image->mData.mPixelBuffer);
    if (image->mData.mPalette != NULL)
    {
        iterator->GetArena()->ReplaceIdWithObject(image->mData.mPalette);
    }
}
/// Registers Fixup as the arena fixup callback of the Image type.
// 0x8345D198
void Image::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_IMAGE)->fixupCB = Fixup;
}







/// Registers Unfix and Refix as the arena unfix and refix callbacks of the Image type.
// 0x8346FA88
void Image::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_IMAGE);
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}













/**
  \brief Deprecated: the number of mipmap levels.
  \return  GetNumMipmapLevels().
*/
// 0x83447A38
unsigned int Image::GetNumMipmaps() const
{
    // Replaced by GetNumMipmapLevels.
    rwDEPRECATED();
    return GetNumMipmapLevels();
}



/**
  \brief Deprecated: the depth of a volume.
  \return  GetNumVolumeSlices() of the top level.
*/
// 0x8345D1D0
unsigned int Image::GetZDepth() const
{
    // Replaced by GetNumVolumeSlices.
    rwDEPRECATED();
    return GetNumVolumeSlices();
}



/**
  \brief Deprecated: the alignment of the pixel buffer.
  \return  The surface alignment.
*/
// 0x83447A80
unsigned int Image::GetPixelBufferAlignment(const Image::Descriptor &imageDescriptor)
{
    // Replaced by Image::Descriptor::GetAlignment.
    rwDEPRECATED();
    return imageDescriptor.GetAlignment();
}



/**
  \brief Deprecated: the alignment of the palette.
  \return  The surface alignment.
*/
// 0x83447AC8
unsigned int Image::GetPaletteAlignment(const Image::Descriptor &imageDescriptor)
{
    // Replaced by Image::Descriptor::GetAlignment.
    rwDEPRECATED();
    return imageDescriptor.GetAlignment();
}



/**
  \brief Deprecated: the size of the single allocation of an image.
  \return  The size in bytes (as GetResourceDescriptor).
*/
// 0x83487848
unsigned int Image::GetEntireImageSize(const Image::Descriptor &imageDescriptor)
{
    // Replaced by GetResourceDescriptor.
    rwDEPRECATED();
    return CalculateEntireImageSize(imageDescriptor);
}



/**
  \brief Deprecated: the alignment of the single allocation of an image.
  \return  The surface alignment.
*/
// 0x83447B10
unsigned int Image::GetEntireImageAlignment(const Image::Descriptor &imageDescriptor)
{
    // Replaced by GetResourceDescriptor.
    rwDEPRECATED();
    return imageDescriptor.GetAlignment();
}



/**
  \brief Deprecated: the alignment of the image's pixel buffer.
  \return  The surface alignment.
*/
// 0x83447B58
unsigned int Image::GetPixelBufferAlignment() const
{
    // Replaced by GetAlignment.
    rwDEPRECATED();
    rwASSERTM(IsDescriptorValid(), ("Image::GetPixelBufferAlignment contained image descriptor is not valid"));
    return GetPixelBufferAlignment(mData.mDescriptor);
}



/**
  \brief Deprecated: the alignment of the image's palette.
  \return  The surface alignment.
*/
// 0x83447C40
unsigned int Image::GetPaletteAlignment() const
{
    // Replaced by GetAlignment.
    rwDEPRECATED();
    rwASSERTM(IsDescriptorValid(), ("Image::GetPaletteAlignment contained image descriptor is not valid"));
    return GetPaletteAlignment(mData.mDescriptor);
}


/**
  \brief Deprecated: the size of the image's single allocation.
  \return  The size in bytes.
*/
// 0x834878D0
unsigned int Image::GetEntireImageSize() const
{
    // Replaced by GetResourceDescriptor.
    rwDEPRECATED();
    rwASSERTM(IsDescriptorValid(), ("Image::GetEntireImageSize contained image descriptor is not valid"));
    return GetEntireImageSize(mData.mDescriptor);
}


/**
  \brief Deprecated: the alignment of the image's single allocation.
  \return  The surface alignment.
*/
// 0x83447D28
unsigned int Image::GetEntireImageAlignment() const
{
    // Replaced by GetResourceDescriptor.
    rwDEPRECATED();
    rwASSERTM(IsDescriptorValid(), ("Image::GetEntireImageAlignment contained image descriptor is not valid"));
    return GetEntireImageAlignment(mData.mDescriptor);
}







/**
  \brief Deprecated: GetSubrectangle with a reference and the first cube face.
*/
// 0x8349DBF0
void Image::GetSubrectangle(Image &outImage, unsigned int left, unsigned int top, unsigned int width, unsigned int height, unsigned int mipmapLevel, unsigned int volumeSlice)
{
    // Replaced by the pointer form, which also takes the cube face.
    rwDEPRECATED();
    GetSubrectangle(&outImage, left, top, width, height, mipmapLevel, volumeSlice, 0);
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
