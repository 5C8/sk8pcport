// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::Texture and its typed forms (Texture1D, Texture2D, Texture3D, TextureCube, Texture2DArray),
/// PC target (twin of target/xbox2/rwgtexture.cpp).
///
/// A texture is the 28-byte PC renderengine::Texture object of rw4w32_abi.h (EA's own PC layout, as in
/// Burnout Paradise PC): data pointer, PC D3DFORMAT, size, depth, mips, dimension. Its pixels are a data
/// object in the GPU-data base resource: the raw untiled little-endian mip chain in D3D9 managed order (per
/// face all mips), tightly packed, no header. The run-time use of the remaining fields is in
/// re_pc_texture.h (RHI texture / view, the Xbox PixelFormat Texture::GetFormat() returns, run-time flags).
/// Lock returns the CPU copy (data + level offset, tight row pitch); Unlock queues the re-upload.
/// Renderable textures (resolve destinations) get their GPU contents from resolves; a read lock on them
/// reads the GPU copy back first. The RHI objects are created by the device on the render thread, at
/// FrameBegin or when the texture is first bound.

#include "renderengine/device.h"
#include "renderengine/texture1d.h"
#include "renderengine/texture2d.h"
#include "renderengine/texture2darray.h"
#include "renderengine/texture3d.h"
#include "renderengine/texturecube.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"

#include "re_pc_texture.h"
#include "rwgpcinternal.h"

#include <mutex>
#include <set>
#include <string.h>
#include <xtl.h>

namespace {

/**
  \brief The base-2 logarithm of a number, rounded down.
  \param num  The number.
  \return     The position of its highest set bit (0 for 0 and 1).
*/
unsigned int PCFindLog2(unsigned int num)
{
    unsigned int log2 = 0;
    while ((num >>= 1) != 0)
    {
        ++log2;
    }
    return log2;
}

/// The stored dimension of an API texture type (the PC object has 2D, cube and volume only).
uint8_t StoredType(renderengine::Texture::Type type)
{
    switch (type)
    {
    case renderengine::Texture::TYPE_CUBE:
        return RW4_TEXTYPE_CUBE;
    case renderengine::Texture::TYPE_3D:
        return RW4_TEXTYPE_VOLUME;
    default:
        return RW4_TEXTYPE_2D;  // 1D (height 1) and 2D; arrays are not supported by the PC layout
    }
}

uint32_t FacesOf(renderengine::Texture::Type type)
{
    return type == renderengine::Texture::TYPE_CUBE ? 6u : 1u;
}

uint32_t DepthOf(renderengine::Texture::Type type, unsigned int depth)
{
    return type == renderengine::Texture::TYPE_3D && depth > 1 ? depth : 1u;
}

/// Textures made by Initialize: Xbox2SetAddress recognises one of them as an alias owner.
std::mutex g_textureLock;
std::set<const renderengine::Texture *> g_textures;

/// Atomic update of the flag byte (Unlock and fixup run on any thread).
void OrFlags(Rw4Texture *t, uint8_t bits)
{
    _InterlockedOr8(reinterpret_cast<volatile char *>(&t->flags), static_cast<char>(bits));
}

void AndFlags(Rw4Texture *t, uint8_t bits)
{
    _InterlockedAnd8(reinterpret_cast<volatile char *>(&t->flags), static_cast<char>(bits));
}

} // namespace

namespace renderengine {

/**
  \brief Nothing to check on PC (the CPU copy is ordinary cached memory).
*/
void Texture::Xbox2CheckPhysicalMemoryFlags()
{
}

/**
  \brief Set up a texture in its resource: the object in main memory and, unless FLAG_DONTALLOCATE is set,
  its data object (the raw mip chain) in the GPU-data resource. A texture with mip levels gets power-of-two
  dimensions (rounded down), as on Xbox.
  \param resource  The memory of the texture (see GetResourceDescriptor).
  \param params    The creation parameters (mipLevels ALL_MIP_LEVELS for the full chain).
  \return          The texture (in the resource's main memory).
*/
Texture *Texture::Initialize(const rw::Resource &resource, const Texture::Parameters &params)
{
#line 291
    rwASSERT(resource.GetMemoryResource() != NULL);
#line 293
    rwASSERT(resource.Xbox2GetPhysicalResource() != NULL || (params.flags & FLAG_DONTALLOCATE) != 0);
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
        width = 1 << PCFindLog2(width);
        height = 1 << PCFindLog2(height);
    }

    uint32_t dxgi = 0;
    texture->format = RePcD3dFromXbox(static_cast<uint32_t>(params.format), &dxgi);
    if (texture->format == 0)
    {
        SK8_STUB_MSG("Texture::Initialize: pixel format without a PC format (texture left empty)");
    }
    if (params.type == TYPE_2D_ARRAY && params.depth > 1)
    {
        SK8_STUB_MSG("Texture::Initialize: texture arrays have no PC layout (first slice only)");
    }

    RePcTextureSetXboxFormat(texture, static_cast<uint32_t>(params.format));
    texture->width = static_cast<uint16_t>(width);
    texture->height = static_cast<uint16_t>(params.type == TYPE_1D ? 1 : height);
    texture->depth = static_cast<uint8_t>(DepthOf(params.type, params.depth));
    texture->mipLevels = static_cast<uint8_t>(mipLevels);
    texture->type = StoredType(params.type);
    texture->flags = RE_PC_TEXFLAG_PENDING;
    if ((params.flags & FLAG_RENDERABLE) != 0)
    {
        texture->flags |= RW4_TEXFLAG_RENDERTARGET;
    }

    if ((params.flags & FLAG_DONTALLOCATE) == 0 && resource.Xbox2GetPhysicalResource() != NULL)
    {
        texture->data.Set(static_cast<uint8_t *>(resource.Xbox2GetPhysicalResource()));
    }

    std::lock_guard<std::mutex> lock(g_textureLock);
    g_textures.insert(texture);
    return texture;
}

/**
  \brief Lock a mip level of the texture for the CPU: the level's pixels in the data object.
  \param lockFlags  LOCK_READ, LOCK_WRITE or LOCK_READWRITE.
  \param mipLevel   The mip level.
  \param index      The face of a cube texture.
  \param locked     Receives the pixel data address, its strides and the level's dimensions.
  \return           true; false when the texture has no CPU copy.
*/
bool Texture::Lock(unsigned int lockFlags, unsigned int mipLevel, unsigned int index, Texture::Locked &locked)
{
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

    if (data.raw == 0)
    {
        locked.pixelData = NULL;
        locked.stride = 0;
        locked.sliceStride = 0;
#line 465
        rwMESSAGE(("Texture::Lock: texture has no CPU copy."));
        return false;
    }

    if (GetType() == TYPE_CUBE)
    {
#line 435
        rwASSERT(index < 6);
    }

    const uint32_t dxgi = RePcTextureDxgi(this);
    const uint32_t face = type == RW4_TEXTYPE_CUBE ? index : 0;
    uint32_t rowPitch = 0;
    uint32_t slicePitch = 0;
    RePcTextureLevelSize(dxgi, width, height, RePcTextureDepth(this), mipLevel, &rowPitch, &slicePitch);
    uint8_t *pixels = data.Get() + RePcTextureOffset(dxgi, RePcTextureFaces(this), width, height, RePcTextureDepth(this),
                                                     mipLevels, face, mipLevel);

    // A renderable texture's contents are on the GPU (resolves): read them back for a read lock.
    if ((lockFlags & LOCK_READ) != 0 && (flags & RW4_TEXFLAG_RENDERTARGET) != 0 && texture.raw != 0)
    {
        re_pc::TextureReadBack(this, mipLevel, face, pixels, rowPitch);
    }

    locked.pixelData = pixels;
    locked.stride = rowPitch;
    locked.sliceStride = GetType() == TYPE_3D ? slicePitch : 0;
    return true;
}

/**
  \brief Unlock the mip level locked by Lock: after a write lock the device uploads the CPU copy again.
  \param locked  The lock (the texture, mip level and index).
*/
void Texture::Unlock(const Texture::Locked &locked)
{
#line 526
    rwASSERT(locked.texture == this);

    if ((locked.lockFlags & LOCK_WRITE) != 0 && data.raw != 0)
    {
        OrFlags(this, RE_PC_TEXFLAG_DIRTY);
        re_pc::TextureDirty(this);
    }
}

/**
  \brief Arena destruct callback, also used by Release: unbinds the texture from the device and retires its
  RHI objects (deferred until the GPU is done with them).
  \param texture  The texture.
*/
void Texture::Destruct(Texture *texture)
{
    Device::UnSetResource(texture);
    re_pc::TextureDestroyed(texture);
    std::lock_guard<std::mutex> lock(g_textureLock);
    g_textures.erase(texture);
}

/**
  \brief Release the texture: unbind it, retire its RHI objects, and clear the object and the address of
  the pixel data.
*/
void Texture::Release()
{
    if (data.raw != 0 || texture.raw != 0 || format != 0)
    {
        Destruct(this);
        data.raw = 0;
        texture.raw = 0;
        reserved = 0;
        format = 0;
    }
}

/**
  \brief The creation parameters of the texture, from its object.
  \param params  Receives the parameters.
*/
void Texture::GetParameters(Texture::Parameters &params) const
{
    params.type = GetType();
    params.flags = (flags & RW4_TEXFLAG_RENDERTARGET) != 0 ? FLAG_RENDERABLE : 0;
    params.width = width;
    params.height = height;
    params.depth = GetDepth();
    params.mipLevels = GetNumMipLevels();
    params.format = GetFormat();
}

/**
  \brief The type of the texture (the API value of the stored dimension).
  \return  TYPE_2D, TYPE_CUBE or TYPE_3D; TYPE_NA for a released texture.
*/
Texture::Type Texture::GetType() const
{
    if (format == 0 && data.raw == 0 && texture.raw == 0)
    {
        return TYPE_NA;
    }
    switch (type)
    {
    case RW4_TEXTYPE_CUBE:
        return TYPE_CUBE;
    case RW4_TEXTYPE_VOLUME:
        return TYPE_3D;
    default:
        return TYPE_2D;
    }
}

/**
  \brief The width of the base level.
*/
unsigned int Texture::GetWidth() const
{
    return width;
}

/**
  \brief The height of the base level.
*/
unsigned int Texture::GetHeight() const
{
    return height;
}

/**
  \brief The depth of a volume texture, else 1.
*/
unsigned int Texture::GetDepth() const
{
    return RePcTextureDepth(this);
}

/**
  \brief Texture arrays have no PC layout: always 1.
*/
unsigned int Texture::GetArraySize() const
{
    return 1;
}

/**
  \brief The pixel format of the texture as the game knows it (the Xbox renderengine::PixelFormat: the value
  the texture was made with, or the table row of its stored D3DFORMAT for an arena texture).
*/
PixelFormat Texture::GetFormat() const
{
    return static_cast<PixelFormat>(RePcTextureXboxFormat(this));
}

/**
  \brief The size of the pixel data of a texture on PC: the raw mip chain (all faces and levels).
  \param type          The texture type.
  \param width         The width of the base level.
  \param height        The height of the base level.
  \param depth         The depth of a volume texture.
  \param format        The pixel format.
  \param numMipLevels  The number of mip levels (ALL_MIP_LEVELS: the full chain).
  \param flags         The Texture flags.
  \return              The size in bytes.
*/
unsigned int Texture::GetPixelDataSize(Texture::Type type, unsigned int width, unsigned int height, unsigned int depth,
                                       PixelFormat format, unsigned int numMipLevels, unsigned int /*flags*/)
{
    if (numMipLevels == ALL_MIP_LEVELS)
    {
        numMipLevels = GetDefaultNumMipLevels(width, height);
    }
    uint32_t dxgi = 0;
    RePcD3dFromXbox(static_cast<uint32_t>(format), &dxgi);
    if (dxgi == 0)
    {
        return 16;
    }
    return RePcTextureSize(dxgi, FacesOf(type), width, type == TYPE_1D ? 1 : height, DepthOf(type, depth), numMipLevels);
}

/**
  \brief The number of mip levels of a full mip chain.
  \param width   The width of the base level.
  \param height  The height of the base level.
  \return        The number of levels down to 1x1.
*/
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
  \brief PC: the identity of the texture for Xbox2SetAddress: the address of the texture object.
*/
unsigned int Texture::Xbox2GetAddress() const
{
    return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(this));
}

/**
  \brief PC: Xbox2SetAddress(other->Xbox2GetAddress()) makes this texture share other's GPU resource; the
  only game use is the stencil texture aliased onto a depth texture (rwgpfxrendertarget.cpp, design 4.4).
  \param address  An Xbox2GetAddress value of another texture, or the address of pixel data.
*/
void Texture::Xbox2SetAddress(unsigned int address)
{
    const Texture *owner = reinterpret_cast<const Texture *>(static_cast<uintptr_t>(address));
    bool isTexture;
    {
        std::lock_guard<std::mutex> lock(g_textureLock);
        isTexture = owner != this && g_textures.count(owner) != 0;
    }

    if (isTexture)
    {
        // A colour view of a depth texture reads the stencil plane (the Xbox read the 24:8 word as colour).
        uint32_t ownerDxgi = RePcTextureDxgi(owner);
        const bool ownerDepth = ownerDxgi == 45 || ownerDxgi == 20 || ownerDxgi == 40 || ownerDxgi == 55;
        uint32_t myDxgi = RePcTextureDxgi(this);
        const bool myDepth = myDxgi == 45 || myDxgi == 20 || myDxgi == 40 || myDxgi == 55;
        OrFlags(this, RE_PC_TEXFLAG_ALIAS);
        re_pc::TextureAlias(this, const_cast<Texture *>(owner), ownerDepth && !myDepth);
        return;
    }

    data.raw = address;
    OrFlags(this, RE_PC_TEXFLAG_DIRTY);
    re_pc::TextureDirty(this);
}

/**
  \brief Arena unfix callback: replaces the address of the data object with its arena object id and clears
  the run-time fields.
  \param ptr     The texture.
  \param offset  The arena unfix context.
  \return        offset.
*/
rw::core::arena::SizeAndAlignment *Texture::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 955
    rwASSERT(ptr);

    Texture *texture = static_cast<Texture *>(ptr);
    const unsigned int id = offset->iterator->GetArena()->ObjectToId(static_cast<void *>(texture->data.Get()));

    texture->texture.raw = 0;
    texture->reserved = 0;
    texture->data.raw = id;
    texture->pool = RW4_D3DPOOL_MANAGED;
    texture->usage0 = 0;
    texture->usage1 = 0;
    texture->flags = 0;
    return offset;
}

/**
  \brief Arena refix callback: puts the address of the data object back in place of its arena object id.
  \param ptr       The texture.
  \param formal    Unused.
  \param iterator  The arena iterator.
*/
void Texture::Refix(void *ptr, void * /*formal*/, rw::core::arena::ArenaIterator *iterator)
{
#line 990
    rwASSERT(ptr);

    Texture *texture = static_cast<Texture *>(ptr);
    texture->data.Set(static_cast<uint8_t *>(iterator->GetArena()->IdToObject(texture->data.raw)));
}

/**
  \brief Arena fixup callback: puts the address of the data object in place of its arena object id, sets the
  run-time fields (the Xbox format from the D3DFORMAT table) and queues the upload (design 3.3; the render
  thread creates the RHI texture).
  \param ptr       The texture.
  \param iterator  The arena iterator.
  \return          1.
*/
unsigned int Texture::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 1023
    rwASSERT(ptr);

    Texture *texture = static_cast<Texture *>(ptr);
    texture->data.Set(static_cast<uint8_t *>(iterator->GetArena()->IdToObject(texture->data.raw)));
    texture->texture.raw = 0;
    texture->reserved = 0;

    const Rw4TextureFormatMap *map = Rw4FindTextureFormatByD3d(texture->format);
    RePcTextureSetXboxFormat(texture, map != NULL ? map->xbox : 0);
    if (map == NULL || texture->data.raw == 0)
    {
#line 1040
        rwMESSAGE(("Texture::Fixup: unknown D3DFORMAT or no data object (not an RW4w32 arena?)."));
        return 1;
    }

    texture->flags = static_cast<uint8_t>((texture->flags & RW4_TEXFLAG_RENDERTARGET) | RE_PC_TEXFLAG_PENDING);
    {
        std::lock_guard<std::mutex> lock(g_textureLock);
        g_textures.insert(texture);
    }
    re_pc::TextureDirty(texture);
    return 1;
}

/**
  \brief Endian-swaps the texture before it is written out; nothing to do (RW4w32 is little-endian).
*/
void Texture::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the texture after it is read in; nothing to do (RW4w32 is little-endian).
*/
void Texture::EndianSwapFixup()
{
}

/**
  \brief Registers the arena callbacks used when reading textures: fixup and destruct.
*/
void Texture::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_TEXTURE);

    typeReg->fixupCB = &Texture::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&Texture::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing textures: unfix and refix.
*/
void Texture::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_TEXTURE);

    typeReg->unfixCB = &Texture::Unfix;
    typeReg->refixCB = &Texture::Refix;
}

// ---- typed forms -------------------------------------------------------------------------------------

/**
  \brief Set up a 1D texture in its resource.
*/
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
  \brief The creation parameters of the 1D texture.
*/
void Texture1D::GetParameters(Texture1D::Parameters &params) const
{
    params.flags = (flags & RW4_TEXFLAG_RENDERTARGET) != 0 ? FLAG_RENDERABLE : 0;
    params.width = width;
    params.mipLevels = GetNumMipLevels();
    params.format = GetFormat();
}

/**
  \brief The size of the pixel data of a 1D texture (raw mip chain).
*/
unsigned int Texture1D::Xbox2GetPhysicalMemorySize(const Texture1D::Parameters &params)
{
    return GetPixelDataSize(TYPE_1D, params.width, 1, 1, params.format, params.mipLevels, params.flags);
}

/**
  \brief Set up a 2D texture in its resource.
*/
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
  \brief The creation parameters of the 2D texture.
*/
void Texture2D::GetParameters(Texture2D::Parameters &params) const
{
    params.flags = (flags & RW4_TEXFLAG_RENDERTARGET) != 0 ? FLAG_RENDERABLE : 0;
    params.width = width;
    params.height = height;
    params.mipLevels = GetNumMipLevels();
    params.format = GetFormat();
}

/**
  \brief The size of the pixel data of a 2D texture (raw mip chain).
*/
unsigned int Texture2D::Xbox2GetPhysicalMemorySize(const Texture2D::Parameters &params)
{
    return GetPixelDataSize(TYPE_2D, params.width, params.height, 1, params.format, params.mipLevels, params.flags);
}

/**
  \brief Set up a 3D texture (a volume texture) in its resource.
*/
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
  \brief The creation parameters of the 3D texture.
*/
void Texture3D::GetParameters(Texture3D::Parameters &params) const
{
    params.flags = (flags & RW4_TEXFLAG_RENDERTARGET) != 0 ? FLAG_RENDERABLE : 0;
    params.width = width;
    params.height = height;
    params.depth = depth;
    params.mipLevels = GetNumMipLevels();
    params.format = GetFormat();
}

/**
  \brief The size of the pixel data of a 3D texture (raw mip chain).
*/
unsigned int Texture3D::Xbox2GetPhysicalMemorySize(const Texture3D::Parameters &params)
{
    return GetPixelDataSize(TYPE_3D, params.width, params.height, params.depth, params.format, params.mipLevels,
                            params.flags);
}

/**
  \brief Set up a cube texture in its resource.
*/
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
  \brief The creation parameters of the cube texture.
*/
void TextureCube::GetParameters(TextureCube::Parameters &params) const
{
    params.flags = (flags & RW4_TEXFLAG_RENDERTARGET) != 0 ? FLAG_RENDERABLE : 0;
    params.edgeLength = width;
    params.mipLevels = GetNumMipLevels();
    params.format = GetFormat();
}

/**
  \brief The size of the pixel data of a cube texture (raw mip chain).
*/
unsigned int TextureCube::Xbox2GetPhysicalMemorySize(const TextureCube::Parameters &params)
{
    return GetPixelDataSize(TYPE_CUBE, params.edgeLength, params.edgeLength, 1, params.format, params.mipLevels, params.flags);
}

/**
  \brief Set up a texture array in its resource.
*/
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
  \brief The creation parameters of the texture array.
*/
void Texture2DArray::GetParameters(Texture2DArray::Parameters &params) const
{
    params.flags = (flags & RW4_TEXFLAG_RENDERTARGET) != 0 ? FLAG_RENDERABLE : 0;
    params.width = width;
    params.height = height;
    params.arraySize = 1;
    params.mipLevels = GetNumMipLevels();
    params.format = GetFormat();
}

/**
  \brief The size of the pixel data of a texture array (raw mip chain).
*/
unsigned int Texture2DArray::Xbox2GetPhysicalMemorySize(const Texture2DArray::Parameters &params)
{
    return GetPixelDataSize(TYPE_2D_ARRAY, params.width, params.height, params.arraySize, params.format, params.mipLevels,
                            params.flags);
}

} // namespace renderengine
