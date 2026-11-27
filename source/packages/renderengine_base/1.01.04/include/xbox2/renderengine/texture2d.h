// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::Texture2D: a 2D texture, with its creation parameters.

#ifndef RENDERENGINE_TEXTURE2D_H
#define RENDERENGINE_TEXTURE2D_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pixelformat.h"
#include "texture.h"

namespace renderengine {

/// A 2D Xbox 360 texture (a Texture of type TYPE_2D); its pixel data is a separate physical memory
/// resource (see GetResourceDescriptor).
class Texture2D : public Texture
{
public:
    /// Creation parameters of a 2D texture: Texture::FLAG_* flags, size, number of mip levels and pixel
    /// format.
    struct Parameters
    {
        unsigned int flags;
        unsigned int width;
        unsigned int height;
        unsigned int mipLevels;
        PixelFormat format;

        // 0x82EE3958
        Parameters()
          : flags(0),
            width(0),
            height(0),
            mipLevels(0),
            format(static_cast<PixelFormat>(0))     // no PixelFormat enumerator is 0
        {
        }

        // 0x8383B218
        void SetFlags(unsigned int f)
        {
            flags = f;
        }

        // 0x82EE3980
        void SetWidth(unsigned int w)
        {
            width = w;
        }

        // 0x82EE3990
        void SetHeight(unsigned int h)
        {
            height = h;
        }

        // 0x82EE39A0
        void SetMipLevels(unsigned int ml)
        {
            mipLevels = ml;
        }

        // 0x82EE39B0
        void SetFormat(PixelFormat fmt)
        {
            format = fmt;
        }

        // 0x833F9C40
        unsigned int GetFlags() const
        {
            return flags;
        }

        // 0x833F9C48
        unsigned int GetWidth() const
        {
            return width;
        }

        // 0x833F9C50
        unsigned int GetHeight() const
        {
            return height;
        }

        // 0x833F9C58
        unsigned int GetMipLevels() const
        {
            return mipLevels;
        }

        // 0x833F9C60
        PixelFormat GetFormat() const
        {
            return format;
        }
    };

    /**
    \brief Describe the memory a 2D texture needs: the Texture2D object in main memory and, unless
    FLAG_DONTALLOCATE is set, its pixel data (all mip levels) in physical memory.
    \param params  The creation parameters of the texture.
    \return        The resource descriptor to allocate the texture's resource with.
    */
    // 0x82F08828
    static rw::ResourceDescriptor GetResourceDescriptor(const Texture2D::Parameters &params)
    {
        rw::ResourceDescriptor resourceDescriptor(sizeof(Texture2D), 4);

        if ((params.flags & FLAG_DONTALLOCATE) == 0)
        {
            // The GPU reads the pixel data, so it goes in physical memory, aligned for texture fetches.
            resourceDescriptor.Xbox2GetPhysicalResourceDescriptor() =
                rw::Xbox2PhysicalResourceDescriptor(Xbox2GetPhysicalMemorySize(params), GPU_TEXTURE_ALIGNMENT);
        }

        return resourceDescriptor;
    }

    static Texture2D *Initialize(const rw::Resource &resource, const Texture2D::Parameters &params);

    static void Destruct(Texture2D *);

    void GetParameters(Texture2D::Parameters &params) const;

    /**
      \brief Locks one mip level of the texture's pixel data for CPU access (a 2D texture has one face).
      \param lockFlags  Texture lock flags.
      \param mipLevel   Mip level to lock.
      \param locked     Receives the locked pixel data.
      \return           Whether the lock succeeded.
    */
    // 0x831C9850 (copy in tga.obj)
    bool Lock(unsigned int lockFlags, unsigned int mipLevel, Texture::Locked &locked)
    {
        return Texture::Lock(lockFlags, mipLevel, 0, locked);
    }

    static unsigned int Xbox2GetPhysicalMemorySize(const Texture2D::Parameters &params);

protected:
    Texture2D(const Texture2D &);

    Texture2D();

    ~Texture2D();
};

} // namespace renderengine

#endif // RENDERENGINE_TEXTURE2D_H
