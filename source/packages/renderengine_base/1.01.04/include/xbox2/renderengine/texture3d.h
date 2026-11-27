// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::Texture3D: a volume texture, with its creation parameters.

#ifndef RENDERENGINE_TEXTURE3D_H
#define RENDERENGINE_TEXTURE3D_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pixelformat.h"
#include "texture.h"

namespace renderengine {

/// A volume (3D) Xbox 360 texture; its pixel data is a separate physical memory resource (see
/// GetResourceDescriptor).
class Texture3D : public Texture
{
public:
    /// Creation parameters of a volume texture: Texture::FLAG_* flags, size, number of mip levels and
    /// pixel format.
    struct Parameters
    {
        unsigned int flags;
        unsigned int width;
        unsigned int height;
        unsigned int depth;
        unsigned int mipLevels;
        PixelFormat format;

        // 0x82EE39C0
        Parameters()
          : flags(0),
            width(0),
            height(0),
            depth(0),
            mipLevels(0),
            format(static_cast<PixelFormat>(0))     // no PixelFormat enumerator is 0
        {
        }

        void SetFlags(unsigned int);

        // 0x82EE39E8
        void SetWidth(unsigned int w)
        {
            width = w;
        }

        // 0x82EE39F8
        void SetHeight(unsigned int h)
        {
            height = h;
        }

        // 0x82EE3A08
        void SetDepth(unsigned int d)
        {
            depth = d;
        }

        // 0x82EE3A18
        void SetMipLevels(unsigned int ml)
        {
            mipLevels = ml;
        }

        // 0x82EE3A28
        void SetFormat(PixelFormat fmt)
        {
            format = fmt;
        }

        // 0x833F9C68
        unsigned int GetFlags() const
        {
            return flags;
        }

        // 0x833F9C70
        unsigned int GetWidth() const
        {
            return width;
        }

        // 0x833F9C78
        unsigned int GetHeight() const
        {
            return height;
        }

        // 0x833F9C80
        unsigned int GetDepth() const
        {
            return depth;
        }

        // 0x833F9C88
        unsigned int GetMipLevels() const
        {
            return mipLevels;
        }

        // 0x833F9C90
        PixelFormat GetFormat() const
        {
            return format;
        }
    };

    /**
    \brief Describe the memory a volume texture needs: the Texture3D object in main memory and, unless
    FLAG_DONTALLOCATE is set, its pixel data (all mip levels) in physical memory.
    \param params  The creation parameters of the texture.
    \return        The resource descriptor to allocate the texture's resource with.
    */
    // 0x82F088B8
    static rw::ResourceDescriptor GetResourceDescriptor(const Texture3D::Parameters &params)
    {
        rw::ResourceDescriptor resourceDescriptor(sizeof(Texture3D), 4);

        if ((params.flags & FLAG_DONTALLOCATE) == 0)
        {
            // The GPU reads the pixel data, so it goes in physical memory, aligned for texture fetches.
            resourceDescriptor.Xbox2GetPhysicalResourceDescriptor() =
                rw::Xbox2PhysicalResourceDescriptor(Xbox2GetPhysicalMemorySize(params), GPU_TEXTURE_ALIGNMENT);
        }

        return resourceDescriptor;
    }

    static Texture3D *Initialize(const rw::Resource &resource, const Texture3D::Parameters &params);

    static void Destruct(Texture3D *);

    void GetParameters(Texture3D::Parameters &params) const;

    /**
    \brief Lock a mip level of the texture (a volume texture has one face, index 0).
    \param lockFlags  The lock flags, as for Texture::Lock.
    \param mipLevel   The mip level to lock.
    \param locked     Receives the locked memory.
    \return          What Texture::Lock returns.
    */
    // 0x82EE3A38
    bool Lock(unsigned int lockFlags, unsigned int mipLevel, Texture::Locked &locked)
    {
        return Texture::Lock(lockFlags, mipLevel, 0, locked);
    }

    static unsigned int Xbox2GetPhysicalMemorySize(const Texture3D::Parameters &params);

protected:
    Texture3D(const Texture3D &);

    Texture3D();

    ~Texture3D();
};

} // namespace renderengine

#endif // RENDERENGINE_TEXTURE3D_H
