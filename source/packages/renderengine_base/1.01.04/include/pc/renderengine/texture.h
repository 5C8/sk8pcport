// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::Texture, PC target: the RW4w32 texture header (rw4w32_abi.h Rw4Texture: the Xbox object's
/// 52 bytes, the data pointer where the Xbox fetch constant held the pixel data id) whose pixels are the raw
/// untiled mip chain in the GPU-data base resource (rw4w32_abi.h; as EA's PC RW4), with its creation
/// parameters and lock description.

#ifndef RENDERENGINE_TEXTURE_H
#define RENDERENGINE_TEXTURE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pixelformat.h"
#include "rw/core/resource/resourcetarget.h"

#include "rw4w32_abi.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace renderengine {

/// A texture (1D, 2D, 2D array, cube or volume): the Rw4Texture header; the pixel data (raw mip chain) is a
/// separate GPU-data resource (see GetResourceDescriptor). The RHI texture and view are created by the PC
/// device on the render thread (gpuTexture / gpuView).
class Texture : public Rw4Texture
{
public:
    /// Texture dimensionality.
    enum Type
    {
        TYPE_NA = -1,
        TYPE_1D = 0,
        TYPE_2D = 1,
        TYPE_2D_ARRAY = 2,
        TYPE_CUBE = 3,
        TYPE_3D = 4,
        TYPE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Creation parameters of a texture: type, FLAG_* flags, size, number of mip levels and pixel format.
    struct Parameters
    {
        Texture::Type type;
        unsigned int flags;
        unsigned int width;
        unsigned int height;
        unsigned int depth;
        unsigned int mipLevels;
        PixelFormat format;

        Parameters()
          : type(TYPE_NA),
            flags(0),
            width(0),
            height(0),
            depth(0),
            mipLevels(0),
            format(static_cast<PixelFormat>(0))     // no PixelFormat enumerator is 0
        {
        }

        void SetType(Texture::Type t)
        {
            type = t;
        }

        void SetFlags(unsigned int f)
        {
            flags = f;
        }

        void SetWidth(unsigned int w)
        {
            width = w;
        }

        void SetHeight(unsigned int h)
        {
            height = h;
        }

        void SetDepth(unsigned int d)
        {
            depth = d;
        }

        void SetMipLevels(unsigned int ml)
        {
            mipLevels = ml;
        }

        void SetFormat(PixelFormat fmt)
        {
            format = fmt;
        }

        Texture::Type GetType() const;

        unsigned int GetFlags() const;

        unsigned int GetWidth() const
        {
            return width;
        }

        unsigned int GetHeight() const
        {
            return height;
        }

        unsigned int GetDepth() const
        {
            return depth;
        }

        unsigned int GetMipLevels() const
        {
            return mipLevels;
        }

        PixelFormat GetFormat() const
        {
            return format;
        }
    };

    /// A locked mip level (or array slice / cube face) of a texture: where its pixels are, their pitch
    /// and size, and the LOCK_* flags it was locked with.
    struct Locked
    {
        Texture *texture;
        void *pixelData;
        unsigned int stride;
        unsigned short width;
        unsigned short height;
        unsigned short volumeDepth;
        unsigned char mipLevel;
        unsigned char index;
        unsigned int sliceStride;
        unsigned int lockFlags;
    };

    // Initialized here (the inline functions use the values as immediates); the binary also has their
    // out-of-line copies at 0x8201AE1C..0x8201AE34.
    static const unsigned int MaxSize = 8192;
    static const unsigned int FLAG_DONTALLOCATE = 1;
    static const unsigned int FLAG_RENDERABLE = 2;
    static const unsigned int ALL_MIP_LEVELS = 0;
    static const unsigned int LOCK_READ = 1;
    static const unsigned int LOCK_WRITE = 2;
    static const unsigned int LOCK_READWRITE = 3;

    /**
    \brief Describe the memory a texture needs: the Texture object in main memory and, unless
    FLAG_DONTALLOCATE is set, its pixel data (all mip levels) in physical memory.
    \param params  The creation parameters of the texture.
    \return        The resource descriptor to allocate the texture's resource with.
    */
    // 0x82F08780
    static rw::ResourceDescriptor GetResourceDescriptor(const Texture::Parameters &params)
    {
        rw::ResourceDescriptor resourceDescriptor(sizeof(Texture), 4);

        if ((params.flags & FLAG_DONTALLOCATE) == 0)
        {
            // PC: the raw mip chain (rw4w32_abi.h texture data object) goes in the GPU-data resource.
            resourceDescriptor.Xbox2GetPhysicalResourceDescriptor() = rw::Xbox2PhysicalResourceDescriptor(
                GetPixelDataSize(params.type, params.width, params.height, params.depth, params.format,
                                 params.mipLevels, params.flags),
                RW4_TEXTURE_DATA_ALIGNMENT);
        }

        return resourceDescriptor;
    }

    static Texture *Initialize(const rw::Resource &resource, const Texture::Parameters &params);

    static void Destruct(Texture *texture);

    void Release();

    static unsigned int GetDefaultNumMipLevels(unsigned int width, unsigned int height);

    static unsigned int GetPixelDataSize(Texture::Type type, unsigned int width, unsigned int height, unsigned int depth, PixelFormat format, unsigned int numMipLevels, unsigned int flags);

    void GetParameters(Texture::Parameters &params) const;

    Texture::Type GetType() const;

    unsigned int GetWidth() const;

    unsigned int GetHeight() const;

    unsigned int GetDepth() const;

    /**
    \brief Number of mip levels of the texture.
    \return The header's mip level count.
    */
    unsigned int GetNumMipLevels() const
    {
        return mipLevels;
    }

    unsigned int GetArraySize() const;

    PixelFormat GetFormat() const;

    bool Lock(unsigned int lockFlags, unsigned int mipLevel, unsigned int index, Texture::Locked &locked);

    void Unlock(const Texture::Locked &locked);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

    /**
    \brief PC: an identity of the texture's pixel data: the address of its data object, or of the texture
    itself when it has none (renderable textures). Only meaningful as an argument of Xbox2SetAddress.
    */
    unsigned int Xbox2GetAddress() const;

    /**
    \brief PC: Xbox2SetAddress(other->Xbox2GetAddress()) makes this texture an alias of other's GPU
    resource (RW4_RES_ALIAS: the stencil-as-colour idiom of docs/design_render_pc.md 4.4). Any other
    address is taken as a texture data pointer.
    */
    void Xbox2SetAddress(unsigned int address);

protected:
    void Xbox2CheckPhysicalMemoryFlags();

    Texture(const Texture &);

    Texture();

    ~Texture();
};

} // namespace renderengine

#endif // RENDERENGINE_TEXTURE_H
