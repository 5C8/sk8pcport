// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::Texture1D: a line texture (D3DRTYPE_LINETEXTURE, height and depth 1), with its
/// creation parameters.

#ifndef RENDERENGINE_TEXTURE1D_H
#define RENDERENGINE_TEXTURE1D_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pixelformat.h"
#include "texture.h"

namespace renderengine {

/// A one-dimensional Xbox 360 texture (a line texture); its pixel data is a separate physical memory
/// resource (see GetResourceDescriptor).
class Texture1D : public Texture
{
public:
    /// Creation parameters of a line texture: Texture::FLAG_* flags, width, number of mip levels and
    /// pixel format.
    struct Parameters
    {
        unsigned int flags;
        unsigned int width;
        unsigned int mipLevels;
        PixelFormat format;

        Parameters();

        void SetFlags(unsigned int);

        void SetWidth(unsigned int);

        void SetMipLevels(unsigned int);

        void SetFormat(PixelFormat);

        // 0x833F9C20
        unsigned int GetFlags() const
        {
            return flags;
        }

        // 0x833F9C28
        unsigned int GetWidth() const
        {
            return width;
        }

        // 0x833F9C30
        unsigned int GetMipLevels() const
        {
            return mipLevels;
        }

        // 0x833F9C38
        PixelFormat GetFormat() const
        {
            return format;
        }
    };

    static rw::ResourceDescriptor GetResourceDescriptor(const Texture1D::Parameters &params);

    static Texture1D *Initialize(const rw::Resource &resource, const Texture1D::Parameters &params);

    static void Destruct(Texture1D *);

    void GetParameters(Texture1D::Parameters &params) const;

    bool Lock(unsigned int lockFlags, unsigned int mipLevel, Texture::Locked &locked);

    static unsigned int Xbox2GetPhysicalMemorySize(const Texture1D::Parameters &params);

protected:
    Texture1D(const Texture1D &);

    Texture1D();

    ~Texture1D();
};

} // namespace renderengine

#endif // RENDERENGINE_TEXTURE1D_H
