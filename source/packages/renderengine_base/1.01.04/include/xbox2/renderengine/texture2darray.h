// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::Texture2DArray: an array of 2D textures (D3DRTYPE_ARRAYTEXTURE), with its creation
/// parameters.

#ifndef RENDERENGINE_TEXTURE2DARRAY_H
#define RENDERENGINE_TEXTURE2DARRAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pixelformat.h"
#include "texture.h"

namespace renderengine {

/// An Xbox 360 array texture: arraySize 2D slices of one size and format; its pixel data is a
/// separate physical memory resource (see GetResourceDescriptor).
class Texture2DArray : public Texture
{
public:
    /// Creation parameters of an array texture: Texture::FLAG_* flags, slice size, number of slices,
    /// number of mip levels and pixel format.
    struct Parameters
    {
        unsigned int flags;
        unsigned int width;
        unsigned int height;
        unsigned int arraySize;
        unsigned int mipLevels;
        PixelFormat format;

        Parameters();

        void SetFlags(unsigned int);

        void SetWidth(unsigned int);

        void SetHeight(unsigned int);

        void SetArraySize(unsigned int);

        void SetMipLevels(unsigned int);

        void SetFormat(PixelFormat);

        // 0x833F9CB8
        unsigned int GetFlags() const
        {
            return flags;
        }

        // 0x833F9CC0
        unsigned int GetWidth() const
        {
            return width;
        }

        // 0x833F9CC8
        unsigned int GetHeight() const
        {
            return height;
        }

        // 0x833F9CD0
        unsigned int GetArraySize() const
        {
            return arraySize;
        }

        // 0x833F9CD8
        unsigned int GetMipLevels() const
        {
            return mipLevels;
        }

        // 0x833F9CE0
        PixelFormat GetFormat() const
        {
            return format;
        }
    };

    static rw::ResourceDescriptor GetResourceDescriptor(const Texture2DArray::Parameters &params);

    static Texture2DArray *Initialize(const rw::Resource &resource, const Texture2DArray::Parameters &params);

    static void Destruct(Texture2DArray *);

    void GetParameters(Texture2DArray::Parameters &params) const;

    bool Lock(unsigned int lockFlags, unsigned int mipLevel, unsigned int index, Texture::Locked &locked);

    static unsigned int Xbox2GetPhysicalMemorySize(const Texture2DArray::Parameters &params);

protected:
    Texture2DArray(const Texture2DArray &);

    Texture2DArray();

    ~Texture2DArray();
};

} // namespace renderengine

#endif // RENDERENGINE_TEXTURE2DARRAY_H
