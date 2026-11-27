// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::PixelBuffer, PC target: a render target or depth/stencil surface (rw4w32_abi.h
/// Rw4PixelBuffer, the Xbox D3DSurface object's 52 bytes) and its creation parameters. The RHI render
/// target texture is created on first use (docs/design_render_pc.md 4.1).

#ifndef RENDERENGINE_PIXELBUFFER_H
#define RENDERENGINE_PIXELBUFFER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pixelformat.h"
#include "rw/core/resource/resourcetarget.h"

#include "rw4w32_abi.h"

#include <d3d9types.h>

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace renderengine {

class RGBA32;
class Texture;

/// A render target or depth/stencil surface: the Rw4PixelBuffer header. The EDRAM base is kept only as an
/// alias key (two pixel buffers with the same base and description share one RHI texture); Xbox2ResolveTo
/// copies or resolves the surface into a texture.
class PixelBuffer : public Rw4PixelBuffer
{
public:
    /// What the surface is used for.
    enum Type
    {
        TYPE_NA = -1,
        TYPE_RENDERTARGET = 0,
        TYPE_DEPTHSTENCIL = 1,
        TYPE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Creation parameters of a pixel buffer.
    struct Parameters
    {
        PixelBuffer::Type type;
        unsigned int flags;
        unsigned int width;
        unsigned int height;
        PixelFormat format;
        _D3DMULTISAMPLE_TYPE multiSampleType;
        int colorExpBias;

        // 0x82EE31C0
        Parameters()
        : type(TYPE_NA),
          flags(0),
          width(0),
          height(0),
          format((PixelFormat)0),
          multiSampleType(D3DMULTISAMPLE_NONE),
          colorExpBias(0)
        {
        }

        // 0x82EE31F8
        void SetType(PixelBuffer::Type surfaceType)
        {
            type = surfaceType;
        }

        // 0x82EE3208
        void SetFlags(unsigned int newFlags)
        {
            flags = newFlags;
        }

        // 0x82EE3218
        void SetWidth(unsigned int newWidth)
        {
            width = newWidth;
        }

        // 0x82EE3228
        void SetHeight(unsigned int newHeight)
        {
            height = newHeight;
        }

        // 0x82EE3238
        void SetFormat(PixelFormat fmt)
        {
            format = fmt;
        }

        // 0x82EE3248
        void SetMultiSampleType(unsigned int mst)
        {
            multiSampleType = (_D3DMULTISAMPLE_TYPE)mst;
        }

        PixelBuffer::Type GetType() const;

        unsigned int GetFlags() const;

        // 0x82EE3258
        unsigned int GetWidth() const
        {
            return width;
        }

        // 0x82EE3268
        unsigned int GetHeight() const
        {
            return height;
        }

        // 0x82EE3278
        PixelFormat GetFormat() const
        {
            return format;
        }

        unsigned int GetMultiSampleType() const;

        // 0x833F99C8
        void SetColorExpBias(unsigned int ceb)
        {
            colorExpBias = ceb;
        }

        unsigned int GetColorExpBias() const;
    };

    static const unsigned int FLAG_DONTALLOCATE = 1;

public:
    /**
    \brief Describe the memory a pixel buffer needs: only the PixelBuffer object in main memory (the
    surface itself lives in EDRAM).
    \param params  The creation parameters (unused).
    \return        The resource descriptor to allocate the pixel buffer's resource with.
    */
    // 0x82F08738
    static rw::ResourceDescriptor GetResourceDescriptor(const PixelBuffer::Parameters & /*params*/)
    {
        return rw::ResourceDescriptor(sizeof(PixelBuffer), 4);
    }

    static PixelBuffer *Initialize(const rw::Resource &resource, const PixelBuffer::Parameters &params);

    static void Destruct(PixelBuffer *pixelBuffer);

    void Release();

    void GetParameters(PixelBuffer::Parameters &params) const;

    // 0x833F99D0
    PixelBuffer::Type GetType() const
    {
        return static_cast<PixelBuffer::Type>(type);
    }

    // 0x833F99D8
    unsigned int GetWidth() const
    {
        return width;
    }

    // 0x833F99E8
    unsigned int GetHeight() const
    {
        return height;
    }

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void EndianSwapUnfix();

    void EndianSwapFixup();

    int AddRef();

    int RemoveRef();

    void Xbox2SetBaseEDRAM(unsigned int base);

    unsigned int Xbox2GetBaseEDRAM() const;

    void Xbox2SetBaseHierarchicalZ(unsigned int hierarchicalZBase);

    unsigned int Xbox2GetBaseHierarchicalZ() const;

    bool Xbox2ResolveTo(Texture *destTexture, unsigned int flags, unsigned int srcX, unsigned int srcY, unsigned int destLevel,
                        unsigned int destSliceOrFace, const RGBA32 *clearColor, float clearZ, unsigned int clearStencil);

protected:
    PixelBuffer();

    ~PixelBuffer();
};

} // namespace renderengine

#endif // RENDERENGINE_PIXELBUFFER_H
