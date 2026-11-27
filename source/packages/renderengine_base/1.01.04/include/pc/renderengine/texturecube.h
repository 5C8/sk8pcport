// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::TextureCube: a cube map texture, with its creation parameters.

#ifndef RENDERENGINE_TEXTURECUBE_H
#define RENDERENGINE_TEXTURECUBE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pixelformat.h"
#include "texture.h"

namespace renderengine {

/// An Xbox 360 cube map texture (six square faces); its pixel data is a separate physical memory
/// resource (see GetResourceDescriptor).
class TextureCube : public Texture
{
public:
    /// Creation parameters of a cube map: Texture::FLAG_* flags, face edge length, number of mip levels
    /// and pixel format.
    struct Parameters
    {
        unsigned int flags;
        unsigned int edgeLength;
        unsigned int mipLevels;
        PixelFormat format;

        Parameters();

        void SetFlags(unsigned int);

        void SetEdgeLength(unsigned int);

        void SetMipLevels(unsigned int);

        void SetFormat(PixelFormat);

        // 0x833F9C98
        unsigned int GetFlags() const
        {
            return flags;
        }

        // 0x833F9CA0
        unsigned int GetEdgeLength() const
        {
            return edgeLength;
        }

        // 0x833F9CA8
        unsigned int GetMipLevels() const
        {
            return mipLevels;
        }

        // 0x833F9CB0
        PixelFormat GetFormat() const
        {
            return format;
        }
    };

    static rw::ResourceDescriptor GetResourceDescriptor(const TextureCube::Parameters &params);

    static TextureCube *Initialize(const rw::Resource &resource, const TextureCube::Parameters &params);

    static void Destruct(TextureCube *);

    void GetParameters(TextureCube::Parameters &params) const;

    bool Lock(unsigned int lockFlags, unsigned int mipLevel, unsigned int index, Texture::Locked &locked);

    static unsigned int Xbox2GetPhysicalMemorySize(const TextureCube::Parameters &params);

protected:
    TextureCube(const TextureCube &);

    TextureCube();

    ~TextureCube();
};

} // namespace renderengine

#endif // RENDERENGINE_TEXTURECUBE_H
