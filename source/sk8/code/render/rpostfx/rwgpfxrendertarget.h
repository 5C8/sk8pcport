// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Post-effect render targets: colour and depth/stencil targets with their 1x/2x/4x MSAA buffers.

#ifndef RENDER_RPOSTFX_RWGPFXRENDERTARGET_H
#define RENDER_RPOSTFX_RWGPFXRENDERTARGET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/pixelformat.h"
#include "renderengine/states.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/vector4.h"

#include <d3d9types.h>

namespace rw {

class IResourceAllocator;

} // namespace rw

namespace renderengine {

class PixelBuffer;
class Texture;

namespace postfx {

class RenderTargetDebugger;
struct resolve_RECT;

/// The viewport size, sample count and tiling rectangles of a render target in one multisample
/// mode (a target too big for EDRAM is rendered in several tiles).
struct RenderTargetRects
{
    int mViewport_Width;
    int mViewport_Height;
    int mNumSamples;
    int mNumRects;
    _D3DRECT mRects[8];
};

/// One colour or depth/stencil target of a RenderTarget: a pixel buffer per multisample mode (the
/// current one is rendered to), the texture it resolves to, its sampler states and an optional
/// stencil texture.
class Target
{
public:
    /// How a Target is created: render target and texture sizes and formats, multisampling, EDRAM
    /// placement, an optional system memory buffer, tiling/Z-cull settings and the texture filter.
    class Parameters
    {
        rw::IResourceAllocator *m_pAllocator;
        unsigned int m_u32RTWidth;
        unsigned int m_u32RTHeight;
        unsigned int m_u32RTPitch;
        unsigned int m_u32TextureWidth;
        unsigned int m_u32TextureHeight;
        renderengine::PixelFormat m_BufferFormat;
        renderengine::PixelFormat m_TextureFormat;
        unsigned int m_u32MultiSampleFormat;
        renderengine::SamplerState::FilterMode m_FilterMode;
        bool m_bUseStencil;
        int m_n32BaseEDRAM;
        int m_n32HierarchicalZAddress;
        bool m_bSystemMemory;
        void *m_pBufferAddress;
        signed char m_tileIndex;
        signed char m_zCullIndex;
        int m_zCullAddress;
    public:
        RenderTargetRects *mp_Rect1XMSAA;
        RenderTargetRects *mp_Rect2XMSAA;
        RenderTargetRects *mp_Rect4XMSAA;

        /// Empty parameters: no sizes or formats, linear filtering, no tile or Z-cull slot (the
        /// rectangle pointers are left unset).
        // 0x82EDF008
        Parameters()
        : m_pAllocator(NULL),
              m_u32RTWidth(0),
              m_u32RTHeight(0),
              m_u32RTPitch(0),
              m_u32TextureWidth(0),
              m_u32TextureHeight(0),
              m_BufferFormat(PIXELFORMAT_NA),
              m_TextureFormat(PIXELFORMAT_NA),
              m_u32MultiSampleFormat(0),
              m_FilterMode(renderengine::SamplerState::FILTERMODE_LINEAR),
              m_bUseStencil(false),
              m_n32BaseEDRAM(0),
              m_n32HierarchicalZAddress(0),
              m_bSystemMemory(false),
              m_pBufferAddress(NULL),
              m_tileIndex(-1),
              m_zCullIndex(-1),
              m_zCullAddress(-1)
        {
        }

        void ShareMemoryWithTarget(const Target *, void *);

        // 0x82EDF078
        void SetAllocator(rw::IResourceAllocator *lpAllocator)
        {
            m_pAllocator = lpAllocator;
        }

        // 0x82EDF088
        void SetTextureWidth(unsigned int lu32Width)
        {
            m_u32TextureWidth = lu32Width;
        }

        // 0x82EDF098
        void SetTextureHeight(unsigned int lu32Height)
        {
            m_u32TextureHeight = lu32Height;
        }

        void SetRTWidth(unsigned int);

        void SetRTHeight(unsigned int);

        void SetRTPitch(unsigned int);

        // 0x82EDF0A8
        void SetBufferFormat(renderengine::PixelFormat lBufferFormat)
        {
            m_BufferFormat = lBufferFormat;
        }

        // 0x82EDF0B8
        void SetTextureFormat(renderengine::PixelFormat lTextureFormat)
        {
            m_TextureFormat = lTextureFormat;
        }

        // 0x82EDF0C8
        void SetMultisampleFormat(unsigned int lu32MultiSampleFormat)
        {
            m_u32MultiSampleFormat = lu32MultiSampleFormat;
        }

        // 0x82EDF0D8
        void SetBaseEDRAM(int ln32BaseEDRAM)
        {
            m_n32BaseEDRAM = ln32BaseEDRAM;
        }

        void SetHierarchicalZAddress(int);

        // 0x82EDF0E8
        void SetUseSystemMemory(bool lbUseSystemMemory)
        {
            m_bSystemMemory = lbUseSystemMemory;
        }

        // 0x82EDF0F8
        void SetBufferAddress(void *lpBufferAddress)
        {
            m_pBufferAddress = lpBufferAddress;
        }

        void SetTileIndex(signed char);

        void SetZCullIndex(signed char);

        void SetZCullAddress(int);

        // 0x82EDF108
        void SetUseStencil(bool lbUseStencil)
        {
            m_bUseStencil = lbUseStencil;
        }

        // 0x82EDF118
        void SetFilterMode(renderengine::SamplerState::FilterMode lFilterMode)
        {
            m_FilterMode = lFilterMode;
        }

        // 0x82EDF128
        rw::IResourceAllocator *GetAllocator() const
        {
            return m_pAllocator;
        }

        unsigned int GetRTWidth() const;

        unsigned int GetRTHeight() const;

        unsigned int GetRTPitch() const;

        // 0x82EDF138
        unsigned int GetTextureWidth() const
        {
            return m_u32TextureWidth;
        }

        // 0x82EDF148
        unsigned int GetTextureHeight() const
        {
            return m_u32TextureHeight;
        }

        // 0x82EDF158
        renderengine::PixelFormat GetBufferFormat() const
        {
            return m_BufferFormat;
        }

        // 0x82EDF168
        renderengine::PixelFormat GetTextureFormat() const
        {
            return m_TextureFormat;
        }

        unsigned int GetMultisampleFormat() const;

        // 0x82EDF178
        bool GetUseStencil() const
        {
            return m_bUseStencil;
        }

        // 0x82EDF188
        int GetBaseEDRAM() const
        {
            return m_n32BaseEDRAM;
        }

        // 0x82EDF198
        int GetHierarchicalZAddress() const
        {
            return m_n32HierarchicalZAddress;
        }

        bool GetUseSystemMemory() const;

        void *GetBufferAddress() const;

        signed char GetTileIndex() const;

        signed char GetZCullIndex() const;

        int GetZCullAddress() const;

        // 0x82EDF1A8
        renderengine::SamplerState::FilterMode GetFilterMode() const
        {
            return m_FilterMode;
        }
    };

    // RenderTarget constructs its targets (the constructor is protected) and reads their members.
    friend class RenderTarget;

protected:
    rw::IResourceAllocator *m_pAllocator;
    renderengine::PixelBuffer *m_pCurrentPixelBuffer;
    renderengine::PixelBuffer *m_pPixelBuffer1XMSAA;
    renderengine::PixelBuffer *m_pPixelBuffer2XMSAA;
    renderengine::PixelBuffer *m_pPixelBuffer4XMSAA;
    renderengine::Texture *m_pTexture;
    renderengine::SamplerState *m_pSamplerState;
    renderengine::SamplerState *m_pSamplerState_Extra;
    renderengine::Texture *m_pStencilTexture;
    bool m_bIsShared;

public:
    void Release();

#if !defined(EA_PLATFORM_XENON)
    /// PC: the target's textures and pixel buffers take a new size in place (the objects stay, their GPU
    /// resources are made again on next use; pc_resize.cpp). Nothing for a shared target. has2x / has4x: the
    /// render target has those MSAA modes (their pixel buffers exist).
    void ResizePC(unsigned int width, unsigned int height, bool has2x, bool has4x);
#endif

    void Resolve();

    void SetAllocator(rw::IResourceAllocator *);

    // 0x82EDF1B8
    void SetPixelBuffer(renderengine::PixelBuffer *lpPixelBuffer)
    {
        m_pCurrentPixelBuffer = lpPixelBuffer;
    }

    // 0x82EDF1C8
    void SetTexture(renderengine::Texture *lpTexture)
    {
        m_pTexture = lpTexture;
    }

    // 0x82EDF1D8
    void SetSamplerState(renderengine::SamplerState *lpSamplerState)
    {
        m_pSamplerState = lpSamplerState;
    }

    // 0x82EDF1E8
    void SetIsShared(bool lbIsShared)
    {
        m_bIsShared = lbIsShared;
    }

    renderengine::PixelBuffer *GetPixelBuffer() const;

    // 0x82EDF1F8
    renderengine::PixelBuffer *GetPixelBuffer1XMSAA() const
    {
        return m_pPixelBuffer1XMSAA;
    }

    // 0x82EDF208
    renderengine::PixelBuffer *GetPixelBuffer2XMSAA() const
    {
        return m_pPixelBuffer2XMSAA;
    }

    // 0x82EDF218
    renderengine::PixelBuffer *GetPixelBuffer4XMSAA() const
    {
        return m_pPixelBuffer4XMSAA;
    }

    // 0x82E47C00
    renderengine::Texture *GetTexture() const
    {
        return m_pTexture;
    }

    // 0x82EDF228
    renderengine::SamplerState *GetSamplerState() const
    {
        return m_pSamplerState;
    }

    bool GetIsShared() const;

protected:
    Target();

    void CreateColor(const Target::Parameters &params);

    void CreateDepth(const Target::Parameters &params);

    void CreateColorTexture(const Target::Parameters &params);
};

/// A post-effect render target: up to four colour targets and a depth/stencil target (created,
/// taken from the device or provided), with a render target state and tiling rectangles for each
/// multisample mode (SetMSAAMode picks the current one); Begin/End render to it and resolve.
class RenderTarget
{
public:
    /// Where a RenderTarget's colour or depth/stencil buffers come from.
    enum RenderTargetMode
    {
        eRenderTarget_NONE = 0,
        eRenderTarget_CREATE = 1,
        eRenderTarget_USE_DEVICE = 2,
        eRenderTarget_USE_PROVIDED = 3,
    };

    /// How a RenderTarget is created: size, mip count, the colour and depth/stencil modes, the
    /// parameters of each target (or the provided targets) and the tiling rectangles.
    class Parameters
    {
        rw::IResourceAllocator *m_pAllocator;
        unsigned int m_u32Width;
        unsigned int m_u32Height;
        unsigned int m_u32Pitch;
        unsigned int m_u32NumMipMaps;
        RenderTarget::RenderTargetMode m_ColorMode;
        RenderTarget::RenderTargetMode m_DepthStencilMode;
        bool m_bUseDepthStencilAsTexture;
        Target::Parameters m_aColorTargetParams[4];
        Target::Parameters m_DepthStencilParams;
        Target *m_apProvidedColorTarget[4];
        Target *m_pProvidedDepthStencilTarget;
    public:
        RenderTargetRects m_Rect1XMSAA;
        RenderTargetRects m_Rect2XMSAA;
        RenderTargetRects m_Rect4XMSAA;

        /// Default parameters: one mip level, colour created, no depth/stencil, nothing provided,
        /// no tiling rectangles.
        // 0x82EF2C90
        Parameters()
        : m_pAllocator(NULL),
              m_u32Width(0),
              m_u32Height(0),
              m_u32Pitch(0),
              m_u32NumMipMaps(1),
              m_ColorMode(eRenderTarget_CREATE),
              m_DepthStencilMode(eRenderTarget_NONE),
              m_bUseDepthStencilAsTexture(false)
        {
            for (unsigned int i = 0; i < renderengine::RenderTargetState::TARGETID_COLOR_ALL; ++i)
            {
                m_apProvidedColorTarget[i] = NULL;
            }
            m_pProvidedDepthStencilTarget = NULL;
            m_Rect1XMSAA.mNumRects = 0;
            m_Rect2XMSAA.mNumRects = 0;
            m_Rect4XMSAA.mNumRects = 0;
        }

        // 0x82EDF238
        void SetAllocator(rw::IResourceAllocator *lpAllocator)
        {
            m_pAllocator = lpAllocator;
        }

        // 0x82EDF248
        void SetWidth(unsigned int lu32Width)
        {
            m_u32Width = lu32Width;
        }

        // 0x82EDF258
        void SetHeight(unsigned int lu32Height)
        {
            m_u32Height = lu32Height;
        }

        void SetPitch(unsigned int);

        void SetNumMipMaps(unsigned int);

        // 0x82EDF268
        void SetColorMode(RenderTarget::RenderTargetMode lColorMode)
        {
            m_ColorMode = lColorMode;
        }

        // 0x82EDF278
        void SetDepthStencilMode(RenderTarget::RenderTargetMode lDepthStencilMode)
        {
            m_DepthStencilMode = lDepthStencilMode;
        }

        // 0x82EDF288
        void SetUseDepthStencilAsTexture(bool lbUseDepthStencilAsTexture)
        {
            m_bUseDepthStencilAsTexture = lbUseDepthStencilAsTexture;
        }

        void SetColorTargetParameters(unsigned int, Target::Parameters &);

        void SetDepthStencilTargetParams(Target::Parameters &);

        void SetProvidedColorTargetParams(unsigned int, Target *);

        void SetProvidedDepthStencilTarget(Target *);

        // 0x82EDF298
        rw::IResourceAllocator *GetAllocator() const
        {
            return m_pAllocator;
        }

        // 0x82EDF2A8
        unsigned int GetWidth() const
        {
            return m_u32Width;
        }

        // 0x82EDF2B8
        unsigned int GetHeight() const
        {
            return m_u32Height;
        }

        unsigned int GetPitch() const;

        unsigned int GetNumMipMaps() const;

        // 0x82EDF2C8
        RenderTarget::RenderTargetMode GetColorMode() const
        {
            return m_ColorMode;
        }

        // 0x82EDF2D8
        RenderTarget::RenderTargetMode GetDepthStencilMode() const
        {
            return m_DepthStencilMode;
        }

        // 0x82EDF2E8
        bool GetUseDepthStencilAsTexture() const
        {
            return m_bUseDepthStencilAsTexture;
        }

        // The asserts pass __LINE__: the bodies sit on the binary's lines (const overloads first,
        // as in the original source).
        // 0x82EDF2F8
        const Target::Parameters &GetColorTargetParameters(unsigned int lu32ColorTargetId) const
#line 359
        {
            rwASSERT(lu32ColorTargetId < renderengine::RenderTargetState::TARGETID_COLOR_ALL);
            return m_aColorTargetParams[lu32ColorTargetId];
        }

        // 0x82EDF3B8
        const Target::Parameters &GetDepthStencilParameters() const
        {
            return m_DepthStencilParams;
        }

        // 0x82EDF3C8
        Target::Parameters &GetColorTargetParameters(unsigned int lu32ColorTargetId)
#line 365
        {
            rwASSERT(lu32ColorTargetId < renderengine::RenderTargetState::TARGETID_COLOR_ALL);
            return m_aColorTargetParams[lu32ColorTargetId];
        }

        // 0x82EDF488
        Target::Parameters &GetDepthStencilParameters()
        {
            return m_DepthStencilParams;
        }

        const Target *GetProvidedColorTargetParams(unsigned int) const;

        // 0x82EDF498
        const Target *GetProvidedDepthStencilTarget() const
        {
            return m_pProvidedDepthStencilTarget;
        }
    };

private:
    rw::IResourceAllocator *m_allocator;
    unsigned int m_width;
    unsigned int m_height;
    renderengine::PixelFormat m_format;
    RenderTarget::RenderTargetMode m_colorMode;
    RenderTarget::RenderTargetMode m_depthStencilMode;
    bool m_bUseDepthStencilAsTexture;
    int m_MSAAMode;
    RenderTargetRects *mp_CurrRect;
    RenderTargetRects m_Rect1XMSAA;
    RenderTargetRects m_Rect2XMSAA;
    RenderTargetRects m_Rect4XMSAA;
    renderengine::RenderTargetState *m_CurrRTState;
    renderengine::RenderTargetState *m_rtState1XMSAA;
    renderengine::RenderTargetState *m_rtState2XMSAA;
    renderengine::RenderTargetState *m_rtState4XMSAA;
    Target m_colorTargets[4];
    Target m_depthStencilTarget;
    static RenderTargetDebugger *m_debugger;

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const RenderTarget::Parameters &params);

    static RenderTarget *Initialize(const RenderTarget::Parameters &params);

    static RenderTarget *Initialize(const rw::Resource &resource, const RenderTarget::Parameters &params);

    void Release();

#if !defined(EA_PLATFORM_XENON)
    /// PC: a new size in place: the size, the (single, PC) tile rectangles and the created targets follow
    /// (pc_resize.cpp).
    void ResizePC(unsigned int width, unsigned int height);
#endif

    void SetMSAAMode(int MSAAMode);

    void Begin();

    void End(bool bResolve, bool bResolveDepth, resolve_RECT *rect);

    void Resolve(bool bResolveDepth, resolve_RECT *inRect);

    // 0x82EDF4A8
    unsigned int GetWidth()
    {
        return m_width;
    }

    // 0x82EDF4B8
    unsigned int GetHeight()
    {
        return m_height;
    }

    renderengine::PixelFormat GetFormat();

    RenderTarget::RenderTargetMode GetColorMode();

    RenderTarget::RenderTargetMode GetDepSthStencilMode();

    renderengine::RenderTargetState *GetRenderTargetState();

    // 0x82EDF4C8
    Target *GetColorTarget(unsigned int idx)
    {
        return &m_colorTargets[idx];
    }

    Target *GetDepthStencilTarget();

    // 0x82EDF4E8
    renderengine::SamplerState *GetSamplerState(unsigned int idx)
    {
        return m_colorTargets[idx].m_pSamplerState;
    }

    // 0x82E47C10
    renderengine::Texture *GetTexture(unsigned int idx)
    {
        return m_colorTargets[idx].m_pTexture;
    }

    // 0x82EDF508
    renderengine::SamplerState *GetDepthStencilSamplerState()
    {
        return m_depthStencilTarget.m_pSamplerState;
    }

    renderengine::Texture *GetDepthStencilTextureReal();

    // 0x82EDF518
    renderengine::Texture *GetDepthStencilTextureA8R8G8B8()
    {
        return m_depthStencilTarget.m_pStencilTexture;
    }

    rw::math::vpu::Vector4 GetInvSize() const;

    rw::math::vpu::Vector4 GetHalfPixelOffset() const;

    // 0x82EDF528
    static RenderTargetDebugger *GetDebugger()
    {
        return m_debugger;
    }

    static void SetDebugger(RenderTargetDebugger *debugger);

    void RenderDebug(unsigned int idx);

protected:
    RenderTarget(const RenderTarget::Parameters &params);

    void CreateStates(const RenderTarget::Parameters &params, renderengine::RenderTargetState **rtState, renderengine::PixelBuffer *colorBuffer, renderengine::PixelBuffer *depthBuffer);

    void DestroyStates();

    /**
      \brief Frees an object allocated from this render target's allocator and clears the pointer.
      \param ptr  The object pointer; nothing happens when it is NULL.
    */
    // 0x82F00DC8: SafeRelease<RenderTargetDebugger>
    // 0x82F00E60: SafeRelease<renderengine::RenderTargetState>
    template <class T>
    void SafeRelease(T *&ptr)
    {
        if (ptr != NULL)
        {
            m_allocator->Free(ptr);
            ptr = NULL;
        }
    }

private:
    void SetRects(bool, int);
};

/// The region a resolve copies: source rectangle edges and destination position.
struct resolve_RECT
{
    int src_x1;
    int src_x2;
    int src_y1;
    int src_y2;
    int dst_x;
    int dst_y;
};

} // namespace postfx
} // namespace renderengine

#endif // RENDER_RPOSTFX_RWGPFXRENDERTARGET_H
