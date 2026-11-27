// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::Texture and its typed forms (Texture1D, Texture2D, Texture3D, TextureCube,
/// Texture2DArray) on Xbox 360: setting up the D3D texture header with the XG library over the pixel
/// data in physical memory, reading the parameters back from the texture fetch constant, locking mip
/// levels, releasing, and the arena callbacks (while unfixed, the fetch constant's base address holds
/// the arena object id of the pixel data and its mip address the offset of the mip levels from it).
///
/// The asserts and messages carry the line numbers they had in the original source (the binary's
/// __LINE__ values); a #line directive in front of each one sets them.

#include "renderengine/device.h"
#include "renderengine/texture1d.h"
#include "renderengine/texture2d.h"
#include "renderengine/texture2darray.h"
#include "renderengine/texture3d.h"
#include "renderengine/texturecube.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"

#include <d3d9.h>
#include <d3d9gpu.h>
#include <d3d9types.h>
#include <string.h>
#include <xgraphics.h>
#include <xtl.h>

namespace {

/**
  \brief The base-2 logarithm of a number, rounded down.
  \param num  The number.
  \return     The position of its highest set bit (0 for 0 and 1).
*/
// 0x833FBB88
unsigned int Xbox2FindLog2(unsigned int num)
{
    unsigned int log2 = 0;

    while ((num >>= 1) != 0)
    {
        ++log2;
    }

    return log2;
}

/**
  \brief Set up the D3D header of a texture of any type with the XG library, or only measure its
  pixel data. Render targets and single-level textures get non-packed mip levels; the mip levels
  follow the base level contiguously.
  \param texture                   The texture header to set up, or NULL to only measure.
  \param width                     The width in texels (the edge length of a cube texture).
  \param height                    The height in texels.
  \param depth                     The depth of a volume texture or the size of a texture array.
  \param miplevels                 The number of mip levels.
  \param rasFormat                 The pixel format.
  \param type                      The texture type.
  \param renderengineTextureFlags  The Texture flags (FLAG_RENDERABLE).
  \param sizePtr                   Receives the size of the pixel data (all levels), or NULL.
  \param mipOffsetPtr              Receives the offset of the mip levels from the base level (0 when
                                   there are none), or NULL.
*/
// 0x833FBBB0
void Xbox2SetTextureHeader(D3DBaseTexture *__restrict texture, unsigned int width, unsigned int height, unsigned int depth, unsigned int miplevels, renderengine::PixelFormat rasFormat, renderengine::Texture::Type type, unsigned int renderengineTextureFlags, unsigned int *__restrict sizePtr, unsigned int *__restrict mipOffsetPtr)
{
    DWORD xgFlags = 0;

    if ((renderengineTextureFlags & renderengine::Texture::FLAG_RENDERABLE) != 0 || miplevels == 1)
    {
        xgFlags = XGHEADEREX_NONPACKED;
    }

    const D3DFORMAT format = static_cast<D3DFORMAT>(rasFormat);
    UINT size;
    UINT baseSize;

    if (type == renderengine::Texture::TYPE_CUBE)
    {
        size = XGSetCubeTextureHeaderEx(width, miplevels, 0, format, 0, xgFlags, 0, XGHEADER_CONTIGUOUS_MIP_OFFSET,
                                        reinterpret_cast<D3DCubeTexture *>(texture), &baseSize, NULL);
    }
    else if (type == renderengine::Texture::TYPE_3D)
    {
        size = XGSetVolumeTextureHeaderEx(width, height, depth, miplevels, 0, format, 0, xgFlags, 0,
                                          XGHEADER_CONTIGUOUS_MIP_OFFSET, reinterpret_cast<D3DVolumeTexture *>(texture),
                                          &baseSize, NULL);
    }
    else if (type == renderengine::Texture::TYPE_2D_ARRAY)
    {
        size = XGSetArrayTextureHeaderEx(width, height, depth, miplevels, 0, format, 0, xgFlags, 0,
                                         XGHEADER_CONTIGUOUS_MIP_OFFSET, 0, reinterpret_cast<D3DArrayTexture *>(texture),
                                         &baseSize, NULL);
    }
    else if (type == renderengine::Texture::TYPE_1D)
    {
        size = XGSetLineTextureHeader(width, miplevels, 0, format, 0, 0, XGHEADER_CONTIGUOUS_MIP_OFFSET,
                                      reinterpret_cast<D3DLineTexture *>(texture), &baseSize, NULL);
    }
    else
    {
        size = XGSetTextureHeaderEx(width, height, miplevels, 0, format, 0, xgFlags, 0, XGHEADER_CONTIGUOUS_MIP_OFFSET, 0,
                                    reinterpret_cast<D3DTexture *>(texture), &baseSize, NULL);
    }

    if (texture != NULL)
    {
        texture->Fence = 0;
        texture->BaseFlush = D3DFLUSH_INITIAL_VALUE;
        texture->MipFlush = D3DFLUSH_INITIAL_VALUE;
        texture->Format.MipAddress = 0;
    }

    if (sizePtr != NULL)
    {
        *sizePtr = size;
    }

    if (mipOffsetPtr != NULL)
    {
        if (size != baseSize)
        {
            *mipOffsetPtr = baseSize;
        }
        else
        {
            *mipOffsetPtr = 0;
        }
    }
}

} // namespace

namespace renderengine {

/**
  \brief Set the CPU cached flag of the header to match the memory the pixel data is in:
  write-combined or uncached memory is not CPU cached.
*/
// 0x833FBD80
void Texture::Xbox2CheckPhysicalMemoryFlags()
{
    void *address = reinterpret_cast<void *>(Xbox2GetAddress());

    if (address != NULL)
    {
        if ((XQueryMemoryProtect(address) & (PAGE_WRITECOMBINE | PAGE_NOCACHE)) != 0)
        {
            Common &= ~D3DCOMMON_CPU_CACHED_MEMORY;
        }
        else
        {
            Common |= D3DCOMMON_CPU_CACHED_MEMORY;
        }
    }
}

/**
  \brief Set up a texture in its resource: the D3D header in main memory and, unless
  FLAG_DONTALLOCATE is set, the fetch constant's addresses of the pixel data in physical memory. A
  texture with mip levels gets power-of-two dimensions (rounded down).
  \param resource  The memory of the texture (see GetResourceDescriptor).
  \param params    The creation parameters (mipLevels ALL_MIP_LEVELS for the full chain).
  \return          The texture (in the resource's main memory).
*/
// 0x834029D0
Texture *Texture::Initialize(const rw::Resource &resource, const Texture::Parameters &params)
{
#line 291
    rwASSERT(resource.GetMemoryResource() != NULL);
#line 293
    rwASSERT(resource.Xbox2GetPhysicalResource() != NULL || (params.flags & FLAG_DONTALLOCATE) != 0);
    rwASSERT(XGBitsPerPixelFromFormat(static_cast<D3DFORMAT>(params.format)) > 0);
    rwASSERT(params.width < MaxSize);
    rwASSERT(params.height < MaxSize);

    Texture *texture = static_cast<Texture *>(resource.GetMemoryResource());
    memset(texture, 0, sizeof(Texture));

    unsigned int width = params.width;
    unsigned int height = params.height;
    unsigned int mipLevels = params.mipLevels;

    if (params.mipLevels == ALL_MIP_LEVELS)
    {
        mipLevels = GetDefaultNumMipLevels(width, height);
    }

    if (mipLevels > 1)
    {
        width = 1 << Xbox2FindLog2(width);
        height = 1 << Xbox2FindLog2(height);
    }

    unsigned int size;
    unsigned int mipOffset;
    Xbox2SetTextureHeader(texture, width, height, params.depth, mipLevels, params.format, params.type, params.flags,
                          &size, &mipOffset);

    if ((params.flags & FLAG_DONTALLOCATE) == 0)
    {
        const unsigned int address = reinterpret_cast<unsigned int>(resource.Xbox2GetPhysicalResource());

        texture->Format.BaseAddress = address >> GPU_TEXTURE_ADDRESS_SHIFT;
        if (mipLevels > 1)
        {
            texture->Format.MipAddress = (address + mipOffset) >> GPU_TEXTURE_ADDRESS_SHIFT;
        }
        else
        {
            texture->Format.MipAddress = 0;
        }

        texture->Xbox2CheckPhysicalMemoryFlags();
    }

    return texture;
}

/**
  \brief Lock a mip level of the texture for the CPU (after unbinding it from the device).
  \param lockFlags  LOCK_READ, LOCK_WRITE or LOCK_READWRITE; a lock without LOCK_WRITE is read-only
                    where the pixel data lies in 4 KB pages.
  \param mipLevel   The mip level.
  \param index      The array index of a texture array or the face of a cube texture.
  \param locked     Receives the pixel data address, its strides and the level's dimensions.
  \return           true.
*/
// 0x83402CE8
bool Texture::Lock(unsigned int lockFlags, unsigned int mipLevel, unsigned int index, Texture::Locked &locked)
{
    DWORD d3dLockFlags = 0;
    D3DLOCKED_RECT lockedRect;
    D3DLOCKED_BOX lockedBox;

    Device::UnSetResource(this);

    if ((lockFlags & LOCK_WRITE) == 0 && XMemGetPageSize(reinterpret_cast<const void *>(Xbox2GetAddress())) <= 4096)
    {
        d3dLockFlags = D3DLOCK_READONLY;
    }

    switch (GetType())
    {
    case TYPE_1D:
    {
        reinterpret_cast<D3DLineTexture *>(this)->LockRect(mipLevel, &lockedRect, NULL, d3dLockFlags);
        locked.sliceStride = 0;
        locked.pixelData = lockedRect.pBits;
        locked.stride = lockedRect.Pitch;
        break;
    }

    case TYPE_2D:
    {
        reinterpret_cast<D3DTexture *>(this)->LockRect(mipLevel, &lockedRect, NULL, d3dLockFlags);
        locked.sliceStride = 0;
        locked.pixelData = lockedRect.pBits;
        locked.stride = lockedRect.Pitch;
        break;
    }

    case TYPE_2D_ARRAY:
    {
        reinterpret_cast<D3DArrayTexture *>(this)->LockRect(index, mipLevel, &lockedRect, NULL, d3dLockFlags);
        locked.sliceStride = 0;
        locked.pixelData = lockedRect.pBits;
        locked.stride = lockedRect.Pitch;
        break;
    }

    case TYPE_CUBE:
    {
#line 435
        rwASSERT(index < 6);

        reinterpret_cast<D3DCubeTexture *>(this)->LockRect(static_cast<D3DCUBEMAP_FACES>(index), mipLevel, &lockedRect,
                                                            NULL, d3dLockFlags);
        locked.sliceStride = 0;
        locked.pixelData = lockedRect.pBits;
        locked.stride = lockedRect.Pitch;
        break;
    }

    case TYPE_3D:
    {
        reinterpret_cast<D3DVolumeTexture *>(this)->LockBox(mipLevel, &lockedBox, NULL, d3dLockFlags);
        locked.pixelData = lockedBox.pBits;
        locked.stride = lockedBox.RowPitch;
        locked.sliceStride = lockedBox.SlicePitch;
        break;
    }

    default:
#line 465
        rwMESSAGE(("Invalid texture type."));
        break;
    }

    locked.texture = this;
    locked.lockFlags = lockFlags;
    locked.mipLevel = static_cast<unsigned char>(mipLevel);
    locked.index = static_cast<unsigned char>(index);

    // The dimensions of the level, at least 1.
    locked.width = static_cast<unsigned short>(GetWidth() >> mipLevel);
    if (locked.width == 0)
    {
        locked.width = 1;
    }

    locked.height = static_cast<unsigned short>(GetHeight() >> mipLevel);
    if (locked.height == 0)
    {
        locked.height = 1;
    }

    locked.volumeDepth = static_cast<unsigned short>(GetDepth() >> mipLevel);
    if (locked.volumeDepth == 0)
    {
        locked.volumeDepth = 1;
    }

    return true;
}

/**
  \brief Unlock the mip level locked by Lock.
  \param locked  The lock (the texture, mip level and index).
*/
// 0x83402FA0
void Texture::Unlock(const Texture::Locked &locked)
{
#line 526
    rwASSERT(locked.texture == this);

    switch (GetType())
    {
    case TYPE_1D:
        reinterpret_cast<D3DLineTexture *>(this)->UnlockRect(locked.mipLevel);
        break;

    case TYPE_2D:
        reinterpret_cast<D3DTexture *>(this)->UnlockRect(locked.mipLevel);
        break;

    case TYPE_2D_ARRAY:
        reinterpret_cast<D3DArrayTexture *>(this)->UnlockRect(locked.index, locked.mipLevel);
        break;

    case TYPE_CUBE:
        reinterpret_cast<D3DCubeTexture *>(this)->UnlockRect(static_cast<D3DCUBEMAP_FACES>(locked.index), locked.mipLevel);
        break;

    case TYPE_3D:
        reinterpret_cast<D3DVolumeTexture *>(this)->UnlockBox(locked.mipLevel);
        break;

    default:
#line 559
        rwMESSAGE(("Invalid texture type."));
        break;
    }
}

/**
  \brief Arena destruct callback, also used by Release: unbinds the texture from the device and,
  unless it is still set, waits until the GPU is done with it and invalidates the GPU cache over the
  pixel data.
  \param texture  The texture.
*/
// 0x83403118
void Texture::Destruct(Texture *texture)
{
    D3DDevice *device = Device::GetD3DDevice();

    Device::UnSetResource(texture);

    if (!texture->IsSet(device))
    {
        if (texture->Fence != 0)
        {
            texture->BlockUntilNotBusy();
            texture->Fence = 0;
        }

        Texture::Parameters params;
        texture->GetParameters(params);
        device->InvalidateGpuCache(reinterpret_cast<void *>(texture->Xbox2GetAddress()),
                                   GetPixelDataSize(params.type, params.width, params.height, params.depth, params.format,
                                                    params.mipLevels, params.flags),
                                   0);
    }
}

/**
  \brief Release the texture: unbind it, release the D3D resource when D3D created it, and clear the
  header and the address of the pixel data.
*/
// 0x834031E8
void Texture::Release()
{
    if (Common != 0)
    {
        Destruct(this);

        if ((Common & D3DCOMMON_D3DCREATED) != 0)
        {
            D3DBaseTexture::Release();
        }

        Common = 0;
        Format.BaseAddress = 0;
    }
}

/**
  \brief The creation parameters of the texture, read from its header (XGGetTextureDesc): type,
  FLAG_RENDERABLE for non-packed mip levels, dimensions, mip levels and format.
  \param params  Receives the parameters.
*/
// 0x833FBDE0
void Texture::GetParameters(Texture::Parameters &params) const
{
    XGTEXTURE_DESC desc;
    XGGetTextureDesc(const_cast<Texture *>(this), 0, &desc);

    switch (desc.ResourceType)
    {
    case D3DRTYPE_TEXTURE:
        params.type = TYPE_2D;
        params.depth = 1;
        break;

    case D3DRTYPE_VOLUMETEXTURE:
        params.type = TYPE_3D;
        params.depth = desc.Depth;
        break;

    case D3DRTYPE_CUBETEXTURE:
        params.type = TYPE_CUBE;
        params.depth = 1;
        break;

    case D3DRTYPE_ARRAYTEXTURE:
        params.type = TYPE_2D_ARRAY;
        params.depth = desc.Depth;
        break;

    case D3DRTYPE_LINETEXTURE:
        params.type = TYPE_1D;
        params.depth = 1;
        break;

    default:
#line 665
        rwMESSAGE(("Invalid Texture type."));
        params.type = TYPE_NA;
        break;
    }

    params.flags = 0;
    if (!Format.PackedMips)
    {
        params.flags = FLAG_RENDERABLE;
    }

    params.width = desc.Width;
    params.height = desc.Height;
    params.mipLevels = GetNumMipLevels();
    params.format = static_cast<PixelFormat>(desc.Format);
}

/**
  \brief The type of the texture, from the dimension of its fetch constant (a stacked 2D texture is
  a texture array).
  \return  The type, or TYPE_NA.
*/
// 0x833FBF40
Texture::Type Texture::GetType() const
{
    Texture::Type type = TYPE_NA;
    const unsigned int dimension = Format.Dimension;

    if (dimension == GPUDIMENSION_1D)
    {
        type = TYPE_1D;
    }
    else if (dimension == GPUDIMENSION_2D)
    {
        if (Format.Stacked)
        {
            type = TYPE_2D_ARRAY;
        }
        else
        {
            type = TYPE_2D;
        }
    }
    else if (dimension == GPUDIMENSION_CUBEMAP)
    {
        type = TYPE_CUBE;
    }
    else if (dimension == GPUDIMENSION_3D)
    {
        type = TYPE_3D;
    }

    return type;
}

/**
  \brief The width of the base level.
  \return  The width in texels (the edge length of a cube texture), or 0 for an invalid type.
*/
// 0x833FBFA8
unsigned int Texture::GetWidth() const
{
    unsigned int width = 0;

    switch (GetType())
    {
    case TYPE_1D:
        width = Format.Size.OneD.Width + 1;
        break;

    case TYPE_2D:
    case TYPE_2D_ARRAY:
    case TYPE_CUBE:
        width = Format.Size.TwoD.Width + 1;
        break;

    case TYPE_3D:
        width = Format.Size.ThreeD.Width + 1;
        break;

    default:
#line 746
        rwMESSAGE(("Invalid texture type."));
        break;
    }

    return width;
}

/**
  \brief The height of the base level.
  \return  The height in texels (1 for a 1D texture), or 0 for an invalid type.
*/
// 0x833FC0E0
unsigned int Texture::GetHeight() const
{
    unsigned int height = 0;

    switch (GetType())
    {
    case TYPE_1D:
        height = 1;
        break;

    case TYPE_2D:
    case TYPE_2D_ARRAY:
    case TYPE_CUBE:
        height = Format.Size.TwoD.Height + 1;
        break;

    case TYPE_3D:
        height = Format.Size.ThreeD.Height + 1;
        break;

    default:
#line 783
        rwMESSAGE(("Invalid texture type."));
        break;
    }

    return height;
}

/**
  \brief The depth of the base level of a volume texture.
  \return  The depth in texels (1 for the other types), or 0 for an invalid type.
*/
// 0x833FC210
unsigned int Texture::GetDepth() const
{
    unsigned int depth = 0;

    switch (GetType())
    {
    case TYPE_1D:
        depth = 1;
        break;

    case TYPE_2D:
    case TYPE_2D_ARRAY:
    case TYPE_CUBE:
        depth = 1;
        break;

    case TYPE_3D:
        depth = Format.Size.ThreeD.Depth + 1;
        break;

    default:
#line 817
        rwMESSAGE(("Invalid texture type."));
        break;
    }

    return depth;
}

/**
  \brief The number of images of the texture: the array size of a texture array, 6 faces for a cube
  texture.
  \return  The number of images (1 for the other types), or 0 for an invalid type.
*/
// 0x833FC320
unsigned int Texture::GetArraySize() const
{
    unsigned int arraySize = 0;

    switch (GetType())
    {
    case TYPE_1D:
    case TYPE_2D:
    case TYPE_3D:
        arraySize = 1;
        break;

    case TYPE_2D_ARRAY:
        arraySize = Format.Size.Stack.Depth + 1;
        break;

    case TYPE_CUBE:
        arraySize = 6;
        break;

    default:
#line 851
        rwMESSAGE(("Invalid texture type."));
        break;
    }

    return arraySize;
}

/**
  \brief The pixel format of the texture: the D3DFORMAT made of the fetch constant's format fields.
  \return  The pixel format.
*/
// 0x833FC448
PixelFormat Texture::GetFormat() const
{
    // The fields from the highest D3DFORMAT field (SwizzleW) down to the lowest (the texture format).
    DWORD format = Format.SwizzleW;
    format = (format << (D3DFORMAT_SWIZZLEW_SHIFT - D3DFORMAT_SWIZZLEZ_SHIFT)) | Format.SwizzleZ;
    format = (format << (D3DFORMAT_SWIZZLEZ_SHIFT - D3DFORMAT_SWIZZLEY_SHIFT)) | Format.SwizzleY;
    format = (format << (D3DFORMAT_SWIZZLEY_SHIFT - D3DFORMAT_SWIZZLEX_SHIFT)) | Format.SwizzleX;
    format = (format << (D3DFORMAT_SWIZZLEX_SHIFT - D3DFORMAT_NUMFORMAT_SHIFT)) | Format.NumFormat;
    format = (format << (D3DFORMAT_NUMFORMAT_SHIFT - D3DFORMAT_SIGNW_SHIFT)) | Format.SignW;
    format = (format << (D3DFORMAT_SIGNW_SHIFT - D3DFORMAT_SIGNZ_SHIFT)) | Format.SignZ;
    format = (format << (D3DFORMAT_SIGNZ_SHIFT - D3DFORMAT_SIGNY_SHIFT)) | Format.SignY;
    format = (format << (D3DFORMAT_SIGNY_SHIFT - D3DFORMAT_SIGNX_SHIFT)) | Format.SignX;
    format = (format << (D3DFORMAT_SIGNX_SHIFT - D3DFORMAT_TILED_SHIFT)) | Format.Tiled;
    format = (format << (D3DFORMAT_TILED_SHIFT - D3DFORMAT_ENDIAN_SHIFT)) | Format.Endian;
    format = (format << (D3DFORMAT_ENDIAN_SHIFT - D3DFORMAT_TEXTUREFORMAT_SHIFT)) | Format.DataFormat;
    return static_cast<PixelFormat>(format);
}

/**
  \brief The size of the pixel data of a texture (all mip levels).
  \param type          The texture type.
  \param width         The width in texels.
  \param height        The height in texels.
  \param depth         The depth of a volume texture or the size of a texture array.
  \param format        The pixel format.
  \param numMipLevels  The number of mip levels.
  \param flags         The Texture flags.
  \return              The size in bytes.
*/
// 0x833FC4D0
unsigned int Texture::GetPixelDataSize(Texture::Type type, unsigned int width, unsigned int height, unsigned int depth, PixelFormat format, unsigned int numMipLevels, unsigned int flags)
{
    unsigned int size = 0;

    Xbox2SetTextureHeader(NULL, width, height, depth, numMipLevels, format, type, flags, &size, NULL);
    return size;
}

/**
  \brief The number of mip levels of a full mip chain.
  \param width   The width of the base level.
  \param height  The height of the base level.
  \return        The number of levels down to 1x1.
*/
// 0x833FC530
unsigned int Texture::GetDefaultNumMipLevels(unsigned int width, unsigned int height)
{
    unsigned int numMipLevels = 1;

    while (width > 1 || height > 1)
    {
        if (width >= 2)
        {
            width >>= 1;
        }

        if (height >= 2)
        {
            height >>= 1;
        }

        ++numMipLevels;
    }

    return numMipLevels;
}

/**
  \brief Arena unfix callback: makes the mip address an offset from the base address, replaces the
  base address with the arena object id of the pixel data and clears the GPU state of the header.
  \param ptr     The texture.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x83406390
rw::core::arena::SizeAndAlignment *Texture::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 955
    rwASSERT(ptr);

    Texture *texture = static_cast<Texture *>(ptr);

    // The mip levels' address is kept relative to the base address (both in 4 KB pages).
    if (texture->Format.MipAddress != 0)
    {
        texture->Format.MipAddress -= texture->Format.BaseAddress;
    }

    const unsigned int id = offset->iterator->GetArena()->ObjectToId(reinterpret_cast<void *>(texture->Xbox2GetAddress()));

#line 972
    rwASSERT(id < (1<<20));

    texture->Fence = 0;
    texture->ReadFence = 0;
    texture->Format.BaseAddress = id;
    texture->BaseFlush = D3DFLUSH_INITIAL_VALUE;
    texture->MipFlush = D3DFLUSH_INITIAL_VALUE;
    return offset;
}

/**
  \brief Arena refix callback: puts the address of the pixel data back in place of its arena object id
  and the mip address back in place of its offset.
  \param ptr       The texture.
  \param formal    Unused.
  \param iterator  The arena iterator.
*/
// 0x83403250
void Texture::Refix(void *ptr, void * /*formal*/, rw::core::arena::ArenaIterator *iterator)
{
#line 990
    rwASSERT(ptr);

    Texture *texture = static_cast<Texture *>(ptr);

    texture->Format.BaseAddress =
        reinterpret_cast<unsigned int>(iterator->GetArena()->IdToObject(texture->Format.BaseAddress)) >>
        GPU_TEXTURE_ADDRESS_SHIFT;

    if (texture->Format.MipAddress != 0)
    {
        texture->Format.MipAddress += texture->Format.BaseAddress;
    }
    else
    {
        texture->Format.MipAddress = 0;
    }
}

/**
  \brief Arena fixup callback: puts the address of the pixel data in place of its arena object id and
  the mip address in place of its offset, and sets the CPU cached flag for the memory the pixel data
  was loaded to.
  \param ptr       The texture.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x83403310
unsigned int Texture::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 1023
    rwASSERT(ptr);

    Texture *texture = static_cast<Texture *>(ptr);

    texture->Format.BaseAddress =
        reinterpret_cast<unsigned int>(iterator->GetArena()->IdToObject(texture->Format.BaseAddress)) >>
        GPU_TEXTURE_ADDRESS_SHIFT;

    if (texture->Format.MipAddress != 0)
    {
        texture->Format.MipAddress += texture->Format.BaseAddress;
    }
    else
    {
        texture->Format.MipAddress = 0;
    }

    texture->Xbox2CheckPhysicalMemoryFlags();
    return 1;
}

/**
  \brief Endian-swaps the texture before it is written out; nothing to do on Xbox 360.
*/
// 0x833FC570
void Texture::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the texture after it is read in; nothing to do on Xbox 360.
*/
// 0x833FC578
void Texture::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callbacks used when reading textures: fixup and destruct.
*/
// 0x83403410
void Texture::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_TEXTURE);

    typeReg->fixupCB = &Texture::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&Texture::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing textures: unfix and refix.
*/
// 0x834064A0
void Texture::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_TEXTURE);

    typeReg->unfixCB = &Texture::Unfix;
    typeReg->refixCB = &Texture::Refix;
}

/**
  \brief Set up a 1D texture (a line texture) in its resource.
  \param resource  The memory of the texture (see GetResourceDescriptor).
  \param params    The creation parameters.
  \return          The texture.
*/
// 0x83403450
Texture1D *Texture1D::Initialize(const rw::Resource &resource, const Texture1D::Parameters &params)
{
    Texture::Parameters baseParams;

    baseParams.type = TYPE_1D;
    baseParams.flags = params.flags;
    baseParams.width = params.width;
    baseParams.height = 1;
    baseParams.depth = 1;
    baseParams.mipLevels = params.mipLevels;
    baseParams.format = params.format;
    return static_cast<Texture1D *>(Texture::Initialize(resource, baseParams));
}

/**
  \brief The creation parameters of the 1D texture, read from its header.
  \param params  Receives the parameters.
*/
// 0x833FC580
void Texture1D::GetParameters(Texture1D::Parameters &params) const
{
    XGTEXTURE_DESC desc;
    XGGetTextureDesc(const_cast<Texture1D *>(this), 0, &desc);

#line 1149
    rwASSERT(desc.ResourceType == D3DRTYPE_LINETEXTURE);
    rwASSERT(desc.Height == 1);
    rwASSERT(desc.Depth == 1);

    params.flags = 0;
    if (!Format.PackedMips)
    {
        params.flags = FLAG_RENDERABLE;
    }

    params.width = desc.Width;
    params.mipLevels = GetNumMipLevels();
    params.format = static_cast<PixelFormat>(desc.Format);
}

/**
  \brief The size of the pixel data of a 1D texture (all mip levels).
  \param params  The creation parameters.
  \return        The size in bytes.
*/
// 0x833FC6C0
unsigned int Texture1D::Xbox2GetPhysicalMemorySize(const Texture1D::Parameters &params)
{
    UINT baseSize;

    return XGSetLineTextureHeader(params.width, params.mipLevels, 0, static_cast<D3DFORMAT>(params.format), 0, 0,
                                  XGHEADER_CONTIGUOUS_MIP_OFFSET, NULL, &baseSize, NULL);
}

/**
  \brief Set up a 2D texture in its resource.
  \param resource  The memory of the texture (see GetResourceDescriptor).
  \param params    The creation parameters.
  \return          The texture.
*/
// 0x834034B0
Texture2D *Texture2D::Initialize(const rw::Resource &resource, const Texture2D::Parameters &params)
{
    Texture::Parameters baseParams;

    baseParams.type = TYPE_2D;
    baseParams.flags = params.flags;
    baseParams.width = params.width;
    baseParams.height = params.height;
    baseParams.depth = 1;
    baseParams.mipLevels = params.mipLevels;
    baseParams.format = params.format;
    return static_cast<Texture2D *>(Texture::Initialize(resource, baseParams));
}

/**
  \brief The creation parameters of the 2D texture, read from its header.
  \param params  Receives the parameters.
*/
// 0x833FC718
void Texture2D::GetParameters(Texture2D::Parameters &params) const
{
    XGTEXTURE_DESC desc;
    XGGetTextureDesc(const_cast<Texture2D *>(this), 0, &desc);

#line 1218
    rwASSERT(desc.ResourceType == D3DRTYPE_TEXTURE);
    rwASSERT(desc.Depth == 1);

    params.flags = 0;
    if (!Format.PackedMips)
    {
        params.flags = FLAG_RENDERABLE;
    }

    params.width = desc.Width;
    params.height = desc.Height;
    params.mipLevels = GetNumMipLevels();
    params.format = static_cast<PixelFormat>(desc.Format);
}

/**
  \brief The size of the pixel data of a 2D texture (all mip levels).
  \param params  The creation parameters.
  \return        The size in bytes.
*/
// 0x833FC818
unsigned int Texture2D::Xbox2GetPhysicalMemorySize(const Texture2D::Parameters &params)
{
    unsigned int size = 0;

    Xbox2SetTextureHeader(NULL, params.width, params.height, 1, params.mipLevels, params.format, TYPE_2D, params.flags,
                          &size, NULL);
    return size;
}

/**
  \brief Set up a 3D texture (a volume texture) in its resource.
  \param resource  The memory of the texture (see GetResourceDescriptor).
  \param params    The creation parameters.
  \return          The texture.
*/
// 0x83403510
Texture3D *Texture3D::Initialize(const rw::Resource &resource, const Texture3D::Parameters &params)
{
    Texture::Parameters baseParams;

    baseParams.type = TYPE_3D;
    baseParams.flags = params.flags;
    baseParams.width = params.width;
    baseParams.height = params.height;
    baseParams.depth = params.depth;
    baseParams.mipLevels = params.mipLevels;
    baseParams.format = params.format;
    return static_cast<Texture3D *>(Texture::Initialize(resource, baseParams));
}

/**
  \brief The creation parameters of the 3D texture, read from its header.
  \param params  Receives the parameters.
*/
// 0x833FC8A0
void Texture3D::GetParameters(Texture3D::Parameters &params) const
{
    XGTEXTURE_DESC desc;
    XGGetTextureDesc(const_cast<Texture3D *>(this), 0, &desc);

#line 1287
    rwASSERT(desc.ResourceType == D3DRTYPE_VOLUMETEXTURE);

    params.flags = 0;
    if (!Format.PackedMips)
    {
        params.flags = FLAG_RENDERABLE;
    }

    params.width = desc.Width;
    params.height = desc.Height;
    params.depth = desc.Depth;
    params.mipLevels = GetNumMipLevels();
    params.format = static_cast<PixelFormat>(desc.Format);
}

/**
  \brief The size of the pixel data of a 3D texture (all mip levels).
  \param params  The creation parameters.
  \return        The size in bytes.
*/
// 0x833FC978
unsigned int Texture3D::Xbox2GetPhysicalMemorySize(const Texture3D::Parameters &params)
{
    unsigned int size = 0;

    Xbox2SetTextureHeader(NULL, params.width, params.height, params.depth, params.mipLevels, params.format, TYPE_3D, params.flags,
                          &size, NULL);
    return size;
}

/**
  \brief Set up a cube texture in its resource.
  \param resource  The memory of the texture (see GetResourceDescriptor).
  \param params    The creation parameters.
  \return          The texture.
*/
// 0x83403570
TextureCube *TextureCube::Initialize(const rw::Resource &resource, const TextureCube::Parameters &params)
{
    Texture::Parameters baseParams;

    baseParams.type = TYPE_CUBE;
    baseParams.flags = params.flags;
    baseParams.width = params.edgeLength;
    baseParams.height = params.edgeLength;
    baseParams.depth = 1;
    baseParams.mipLevels = params.mipLevels;
    baseParams.format = params.format;
    return static_cast<TextureCube *>(Texture::Initialize(resource, baseParams));
}

/**
  \brief The creation parameters of the cube texture, read from its header.
  \param params  Receives the parameters.
*/
// 0x833FCA00
void TextureCube::GetParameters(TextureCube::Parameters &params) const
{
    XGTEXTURE_DESC desc;
    XGGetTextureDesc(const_cast<TextureCube *>(this), 0, &desc);

#line 1356
    rwASSERT(desc.ResourceType == D3DRTYPE_CUBETEXTURE);
    rwASSERT(desc.Width == desc.Height);
    rwASSERT(desc.Depth == 1);

    params.flags = 0;
    if (!Format.PackedMips)
    {
        params.flags = FLAG_RENDERABLE;
    }

    params.edgeLength = desc.Width;
    params.mipLevels = GetNumMipLevels();
    params.format = static_cast<PixelFormat>(desc.Format);
}

/**
  \brief The size of the pixel data of a cube texture (all faces and mip levels).
  \param params  The creation parameters.
  \return        The size in bytes.
*/
// 0x833FCB40
unsigned int TextureCube::Xbox2GetPhysicalMemorySize(const TextureCube::Parameters &params)
{
    unsigned int size = 0;

    Xbox2SetTextureHeader(NULL, params.edgeLength, params.edgeLength, 1, params.mipLevels, params.format, TYPE_CUBE, params.flags,
                          &size, NULL);
    return size;
}

/**
  \brief Set up a 2D texture array in its resource.
  \param resource  The memory of the texture (see GetResourceDescriptor).
  \param params    The creation parameters.
  \return          The texture.
*/
// 0x834035D0
Texture2DArray *Texture2DArray::Initialize(const rw::Resource &resource, const Texture2DArray::Parameters &params)
{
    Texture::Parameters baseParams;

    baseParams.type = TYPE_2D_ARRAY;
    baseParams.flags = params.flags;
    baseParams.width = params.width;
    baseParams.height = params.height;
    baseParams.depth = params.arraySize;
    baseParams.mipLevels = params.mipLevels;
    baseParams.format = params.format;
    return static_cast<Texture2DArray *>(Texture::Initialize(resource, baseParams));
}

/**
  \brief The creation parameters of the 2D texture array, read from its header.
  \param params  Receives the parameters.
*/
// 0x833FCBB0
void Texture2DArray::GetParameters(Texture2DArray::Parameters &params) const
{
    XGTEXTURE_DESC desc;
    XGGetTextureDesc(const_cast<Texture2DArray *>(this), 0, &desc);

#line 1425
    rwASSERT(desc.ResourceType == D3DRTYPE_ARRAYTEXTURE);

    params.flags = 0;
    if (!Format.PackedMips)
    {
        params.flags = FLAG_RENDERABLE;
    }

    params.width = desc.Width;
    params.height = desc.Height;
    params.arraySize = desc.Depth;
    params.mipLevels = GetNumMipLevels();
    params.format = static_cast<PixelFormat>(desc.Format);
}

/**
  \brief The size of the pixel data of a 2D texture array (all images and mip levels).
  \param params  The creation parameters.
  \return        The size in bytes.
*/
// 0x833FCC88
unsigned int Texture2DArray::Xbox2GetPhysicalMemorySize(const Texture2DArray::Parameters &params)
{
    unsigned int size = 0;

    Xbox2SetTextureHeader(NULL, params.width, params.height, params.arraySize, params.mipLevels, params.format, TYPE_2D_ARRAY, params.flags,
                          &size, NULL);
    return size;
}

} // namespace renderengine
