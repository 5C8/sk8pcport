// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The render state creation parameters and their inline members (SamplerState, RenderTargetState,
/// BlendState, DepthStencilState, RasterizerState and VertexProgramState Parameters; states.h only
/// forward-declares them) on Xbox 360: the defaults and the setters that fill the D3D state fields.
///
/// The asserts carry the line numbers they had in the original header (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#ifndef RENDERENGINE_STATEPARAMS_H
#define RENDERENGINE_STATEPARAMS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/programbuffer.h"
#include "renderengine/states.h"
#include "renderengine/types.h"
#include "rw/core/debug/debug.h"

#include <d3d9gpu.h>
#include <d3d9types.h>

namespace renderengine {

class ProgramBuffer;
class VertexDescriptor;

/// Creation parameters of a SamplerState (filled by the constructor with the defaults).
struct SamplerState::Parameters
{
    friend class SamplerState;
protected:
    _D3DTEXTUREADDRESS addressU;
    _D3DTEXTUREADDRESS addressV;
    _D3DTEXTUREADDRESS addressW;
    _D3DTEXTUREFILTERTYPE magfilter;
    _D3DTEXTUREFILTERTYPE minfilter;
    _D3DTEXTUREFILTERTYPE mipfilter;
    _D3DTEXTUREFILTERTYPE magfilterz;
    _D3DTEXTUREFILTERTYPE minfilterz;
    unsigned int minmiplevel;
    unsigned int maxmiplevel;
    unsigned int maxanisotropy;
    float mipmaplodbias;
    float anisotropybias;
    int hgradientexpbias;
    int vgradientexpbias;
    _D3DTRILINEARTHRESHOLD trilinearthreshold;
    bool bordercolorWhite;
    bool separatezfilterenable;
    bool whitebordercolorw;
    bool pointborderenable;
    bool srgbtexture;

public:
    Parameters();

    void SetAddressU(SamplerState::AddressingMode addressMode);

    void SetAddressV(SamplerState::AddressingMode addressMode);

    void SetAddressW(SamplerState::AddressingMode addressMode);

    void SetMipMapLODBias(float bias);

    void SetMaxMipLevel(unsigned int maxLevel);

    void SetMinMipLevel(unsigned int minLevel);

    void SetMaxAnisotropy(unsigned int maxa);

    void SetSRGBTexture(bool);

    SamplerState::AddressingMode GetAddressU() const;

    SamplerState::AddressingMode GetAddressV() const;

    SamplerState::AddressingMode GetAddressW() const;

    float GetMipMapLODBias() const;

    unsigned int GetMaxMipLevel() const;

    unsigned int GetMinMipLevel() const;

    unsigned int GetMaxAnisotropy() const;

    bool GetSRGBTexture() const;

    void SetMagFilter(SamplerState::FilterMode filter);

    SamplerState::FilterMode GetMagFilter() const;

    void SetMinFilter(SamplerState::FilterMode filter);

    SamplerState::FilterMode GetMinFilter() const;

    void SetMipFilter(SamplerState::FilterMode filter);

    SamplerState::FilterMode GetMipFilter() const;

    void SetBorderColor(RGBA8 color);

    RGBA8 GetBorderColor() const;

    void Xbox2SetAnisotropyBias(float);

    void Xbox2SetHGradientExpBias(int);

    void Xbox2SetVGradientExpBias(int);

    void Xbox2SetWhiteBorderColorW(bool);

    void Xbox2SetPointBorderEnable(bool);

    void Xbox2SetSeparateZFilterEnable(bool);

    void Xbox2SetMagFilterZ(SamplerState::FilterMode);

    void Xbox2SetMinFilterZ(SamplerState::FilterMode);

    void Xbox2SetTriLinearThreshold(_D3DTRILINEARTHRESHOLD);

    float Xbox2GetAnisotropyBias() const;

    int Xbox2GetHGradientExpBias() const;

    int Xbox2GetVGradientExpBias() const;

    bool Xbox2GetWhiteBorderColorW() const;

    bool Xbox2GetPointBorderEnable() const;

    bool Xbox2GetSeparateZFilterEnable() const;

    SamplerState::FilterMode Xbox2GetMagFilterZ() const;

    SamplerState::FilterMode Xbox2GetMinFilterZ() const;

    _D3DTRILINEARTHRESHOLD Xbox2GetTriLinearThreshold() const;
};

/**
  \brief The default sampler state: wrap addressing, point filtering without mipmaps, all mip levels,
         no LOD bias, no anisotropy, black border, sRGB reads.
*/
// 0x82EE50F8
inline SamplerState::Parameters::Parameters()
: addressU(D3DTADDRESS_WRAP),
  addressV(D3DTADDRESS_WRAP),
  addressW(D3DTADDRESS_WRAP),
  magfilter(D3DTEXF_POINT),
  minfilter(D3DTEXF_POINT),
  mipfilter(D3DTEXF_NONE),
  magfilterz(D3DTEXF_POINT),
  minfilterz(D3DTEXF_POINT),
  minmiplevel(13),
  maxmiplevel(0),
  maxanisotropy(1),
  mipmaplodbias(0.0f),
  anisotropybias(0.0f),
  hgradientexpbias(0),
  vgradientexpbias(0),
  trilinearthreshold(D3DTRILINEAR_IMMEDIATE),
  bordercolorWhite(false),
  separatezfilterenable(false),
  whitebordercolorw(false),
  pointborderenable(true),
  srgbtexture(true)
{
}

// 0x82EE5188
inline void SamplerState::Parameters::SetAddressU(SamplerState::AddressingMode addressMode)
{
    addressU = static_cast<_D3DTEXTUREADDRESS>(addressMode);
}

// 0x82EE5198
inline void SamplerState::Parameters::SetAddressV(SamplerState::AddressingMode addressMode)
{
    addressV = static_cast<_D3DTEXTUREADDRESS>(addressMode);
}

// 0x82EE51A8
inline void SamplerState::Parameters::SetAddressW(SamplerState::AddressingMode addressMode)
{
    addressW = static_cast<_D3DTEXTUREADDRESS>(addressMode);
}

/**
  \brief Sets the mipmap LOD bias.
  \param bias  The bias, in [-16, 16).
*/
// 0x83957F70
inline void SamplerState::Parameters::SetMipMapLODBias(float bias)
{
#line 102
    rwASSERT(bias >= -16.0f && bias < 16.0f);
    mipmaplodbias = bias;
}

// 0x83958010
inline void SamplerState::Parameters::SetMaxMipLevel(unsigned int maxLevel)
{
    maxmiplevel = maxLevel;
}

// 0x83958018
inline void SamplerState::Parameters::SetMinMipLevel(unsigned int minLevel)
{
    minmiplevel = minLevel;
}

// 0x83958020
inline void SamplerState::Parameters::SetMaxAnisotropy(unsigned int maxa)
{
    maxanisotropy = maxa;
}

// 0x82EE51B8
inline void SamplerState::Parameters::SetMagFilter(SamplerState::FilterMode filter)
{
    magfilter = static_cast<_D3DTEXTUREFILTERTYPE>(filter);
}

// 0x82EE51C8
inline void SamplerState::Parameters::SetMinFilter(SamplerState::FilterMode filter)
{
    minfilter = static_cast<_D3DTEXTUREFILTERTYPE>(filter);
}

// 0x82EE51D8
inline void SamplerState::Parameters::SetMipFilter(SamplerState::FilterMode filter)
{
    mipfilter = static_cast<_D3DTEXTUREFILTERTYPE>(filter);
}

/**
  \brief Sets the border colour: the hardware only has opaque white and transparent black.
  \param color  RGBA8(0xff, 0xff, 0xff, 0xff) or RGBA8(0, 0, 0, 0).
*/
// 0x83958028
inline void SamplerState::Parameters::SetBorderColor(RGBA8 color)
{
#line 227
    rwASSERT(RGBA8(0xff, 0xff, 0xff, 0xff) == color || RGBA8(0, 0, 0, 0) == color);
    bordercolorWhite = (RGBA8(0xff, 0xff, 0xff, 0xff) == color);
}

/// Creation parameters of a RenderTargetState (filled by the constructor with the defaults).
struct RenderTargetState::Parameters
{
    friend class RenderTargetState;
protected:
    PixelBuffer *renderTargets[4];
    PixelBuffer *depthStencil;

public:
    Parameters();

    void SetTarget(RenderTargetState::TargetID id, PixelBuffer *pixelBuffer);

    PixelBuffer *GetTarget(RenderTargetState::TargetID) const;
};

/**
  \brief No colour targets and no depth/stencil target.
*/
// 0x82EE51E8
inline RenderTargetState::Parameters::Parameters()
{
    renderTargets[0] = NULL;
    renderTargets[1] = NULL;
    renderTargets[2] = NULL;
    renderTargets[3] = NULL;
    depthStencil = NULL;
}

/**
  \brief Sets one of the render targets.
  \param id           TARGETID_DEPTHSTENCIL or one of TARGETID_COLOR0..TARGETID_COLOR3.
  \param pixelBuffer  The surface.
*/
// 0x82EE5210
inline void RenderTargetState::Parameters::SetTarget(RenderTargetState::TargetID id, PixelBuffer *pixelBuffer)
{
    if (id == TARGETID_DEPTHSTENCIL)
    {
        depthStencil = pixelBuffer;
    }
    else
    {
#line 419
        rwASSERT(id >= TARGETID_COLOR0 && id <= TARGETID_COLOR3);
        renderTargets[id] = pixelBuffer;
    }
}

/// Creation parameters of a BlendState (filled by the constructor with the defaults).
struct BlendState::Parameters
{
    friend class BlendState;
protected:
    _D3DBLENDSTATE blend[4];
    _D3DCMPFUNC alphafunc;
    unsigned int colorWriteEnable;
    unsigned int colorWriteEnable1;
    unsigned int colorWriteEnable2;
    unsigned int colorWriteEnable3;
    unsigned int alphaToMaskOffsets;
    unsigned int alpharef;
    unsigned long blendFactor;
    bool alphaBlendEnable;
    bool alphaToMaskEnable;
    bool highPrecisionBlendEnable;
    bool highPrecisionBlendEnable1;
    bool highPrecisionBlendEnable2;
    bool highPrecisionBlendEnable3;
    bool alphatestenable;

public:
    Parameters();

    void SetBlendEnable(bool enable);

    void SetSource(RenderTargetState::TargetID id, BlendState::Input src);

    void SetDestination(RenderTargetState::TargetID id, BlendState::Input dest);

    void SetOperation(RenderTargetState::TargetID id, BlendState::Operation op);

    void SetSourceAlpha(RenderTargetState::TargetID id, BlendState::Input src);

    void SetDestinationAlpha(RenderTargetState::TargetID id, BlendState::Input dest);

    void SetOperationAlpha(RenderTargetState::TargetID id, BlendState::Operation op);

    void SetBlendFactor(RGBA8 color);

    void SetColorWriteEnable(RenderTargetState::TargetID id, bool red, bool green, bool blue, bool alpha);

    void SetColorWriteEnable(bool, bool, bool, bool);

    bool GetBlendEnable() const;

    BlendState::Input GetSource(RenderTargetState::TargetID) const;

    BlendState::Input GetDestination(RenderTargetState::TargetID) const;

    BlendState::Operation GetOperation(RenderTargetState::TargetID) const;

    RGBA8 GetBlendFactor() const;

    BlendState::Input GetSourceAlpha(RenderTargetState::TargetID) const;

    BlendState::Input GetDestinationAlpha(RenderTargetState::TargetID) const;

    BlendState::Operation GetOperationAlpha(RenderTargetState::TargetID) const;

    void GetColorWriteEnable(RenderTargetState::TargetID, bool &, bool &, bool &, bool &);

    void GetColorWriteEnable(bool &, bool &, bool &, bool &);

    void SetAlphaTestEnable(bool enable);

    void SetAlphaTestReference(unsigned int reference);

    void SetAlphaTestFunction(BlendState::Function function);

    bool GetAlphaTestEnable() const;

    unsigned int GetAlphaTestReference() const;

    BlendState::Function GetAlphaTestFunction() const;

    void SetAlphaToMaskEnable(bool enable);

    bool GetAlphaToMaskEnable() const;

    void Xbox2SetHighPrecisionBlendEnable(RenderTargetState::TargetID id, bool enable);

    bool Xbox2GetHighPrecisionBlendEnable(RenderTargetState::TargetID) const;
};

/**
  \brief The default blend state: blending off; when on, source alpha over inverse source alpha (for
         colour and alpha) on every target; all channels written; alpha test off (ALWAYS, reference 0);
         dithered alpha to mask offsets; white blend factor.
*/
// 0x82EE52C0
inline BlendState::Parameters::Parameters()
{
    const D3DBLENDSTATE alphaBlend = { D3DBLEND_SRCALPHA, D3DBLENDOP_ADD, D3DBLEND_INVSRCALPHA,
                                       D3DBLEND_SRCALPHA, D3DBLENDOP_ADD, D3DBLEND_INVSRCALPHA };

    for (unsigned int target = 0; target < RenderTargetState::MaxNumColorTargets; ++target)
    {
        blend[target] = alphaBlend;
    }
    colorWriteEnable = D3DCOLORWRITEENABLE_ALL;
    colorWriteEnable1 = D3DCOLORWRITEENABLE_ALL;
    colorWriteEnable2 = D3DCOLORWRITEENABLE_ALL;
    colorWriteEnable3 = D3DCOLORWRITEENABLE_ALL;
    alphaToMaskOffsets = D3DALPHATOMASK_DITHERED;
    blendFactor = 0xFFFFFFFF;
    alphaBlendEnable = false;
    alphaToMaskEnable = false;
    highPrecisionBlendEnable = false;
    highPrecisionBlendEnable1 = false;
    highPrecisionBlendEnable2 = false;
    highPrecisionBlendEnable3 = false;
    alphafunc = D3DCMP_ALWAYS;
    alpharef = 0;
    alphatestenable = false;
}

// 0x82EE5348
inline void BlendState::Parameters::SetBlendEnable(bool enable)
{
    alphaBlendEnable = enable;
}

/**
  \brief Sets the colour source blend factor of one colour target.
  \param id   The colour target (below RenderTargetState::MaxNumColorTargets).
  \param src  The factor.
*/
// 0x83409368
inline void BlendState::Parameters::SetSource(RenderTargetState::TargetID id, BlendState::Input src)
{
#line 500
    rwASSERT(id < RenderTargetState::MaxNumColorTargets);
    blend[id].SrcBlend = src;
}

/**
  \brief Sets the colour destination blend factor of one colour target.
  \param id    The colour target (below RenderTargetState::MaxNumColorTargets).
  \param dest  The factor.
*/
// 0x834093E8
inline void BlendState::Parameters::SetDestination(RenderTargetState::TargetID id, BlendState::Input dest)
{
#line 508
    rwASSERT(id < RenderTargetState::MaxNumColorTargets);
    blend[id].DestBlend = dest;
}

/**
  \brief Sets the colour blend operation of one colour target.
  \param id  The colour target (below RenderTargetState::MaxNumColorTargets).
  \param op  The operation.
*/
// 0x83409460
inline void BlendState::Parameters::SetOperation(RenderTargetState::TargetID id, BlendState::Operation op)
{
#line 516
    rwASSERT(id < RenderTargetState::MaxNumColorTargets);
    blend[id].BlendOp = op;
}

/**
  \brief Sets the alpha source blend factor of one colour target.
  \param id   The colour target (below RenderTargetState::MaxNumColorTargets).
  \param src  The factor.
*/
// 0x839580C8
inline void BlendState::Parameters::SetSourceAlpha(RenderTargetState::TargetID id, BlendState::Input src)
{
#line 524
    rwASSERT(id < RenderTargetState::MaxNumColorTargets);
    blend[id].SrcBlendAlpha = src;
}

/**
  \brief Sets the alpha destination blend factor of one colour target.
  \param id    The colour target (below RenderTargetState::MaxNumColorTargets).
  \param dest  The factor.
*/
// 0x83958148
inline void BlendState::Parameters::SetDestinationAlpha(RenderTargetState::TargetID id, BlendState::Input dest)
{
#line 532
    rwASSERT(id < RenderTargetState::MaxNumColorTargets);
    blend[id].DestBlendAlpha = dest;
}

/**
  \brief Sets the alpha blend operation of one colour target.
  \param id  The colour target (below RenderTargetState::MaxNumColorTargets).
  \param op  The operation.
*/
// 0x839581C0
inline void BlendState::Parameters::SetOperationAlpha(RenderTargetState::TargetID id, BlendState::Operation op)
{
#line 540
    rwASSERT(id < RenderTargetState::MaxNumColorTargets);
    blend[id].BlendOpAlpha = op;
}

/**
  \brief Sets the blend factor colour (D3D wants it as an ARGB D3DCOLOR).
  \param color  The colour.
*/
// 0x83958240
inline void BlendState::Parameters::SetBlendFactor(RGBA8 color)
{
    blendFactor = D3DCOLOR_ARGB(color.GetAlpha(), color.GetRed(), color.GetGreen(), color.GetBlue());
}

/**
  \brief Sets which channels of one colour target are written.
  \param id     The colour target (TARGETID_COLOR0..TARGETID_COLOR3; any other is ignored).
  \param red    Write red.
  \param green  Write green.
  \param blue   Write blue.
  \param alpha  Write alpha.
*/
// 0x83958270
inline void BlendState::Parameters::SetColorWriteEnable(RenderTargetState::TargetID id, bool red, bool green, bool blue, bool alpha)
{
    const unsigned int writeMask = (red ? D3DCOLORWRITEENABLE_RED : 0) | (green ? D3DCOLORWRITEENABLE_GREEN : 0) |
                                   (blue ? D3DCOLORWRITEENABLE_BLUE : 0) | (alpha ? D3DCOLORWRITEENABLE_ALPHA : 0);

    if (id == RenderTargetState::TARGETID_COLOR0)
    {
        colorWriteEnable = writeMask;
    }
    else if (id == RenderTargetState::TARGETID_COLOR1)
    {
        colorWriteEnable1 = writeMask;
    }
    else if (id == RenderTargetState::TARGETID_COLOR2)
    {
        colorWriteEnable2 = writeMask;
    }
    else if (id == RenderTargetState::TARGETID_COLOR3)
    {
        colorWriteEnable3 = writeMask;
    }
}

// 0x837AC510
inline void BlendState::Parameters::SetAlphaTestEnable(bool enable)
{
    alphatestenable = enable;
}

// 0x837AC518
inline void BlendState::Parameters::SetAlphaTestReference(unsigned int reference)
{
    alpharef = reference;
}

// 0x837AC520
inline void BlendState::Parameters::SetAlphaTestFunction(BlendState::Function function)
{
    alphafunc = static_cast<_D3DCMPFUNC>(function);
}

// 0x83958300
inline void BlendState::Parameters::SetAlphaToMaskEnable(bool enable)
{
    alphaToMaskEnable = enable;
}

/**
  \brief Enables the high precision (7e3) blending of one colour target.
  \param id      The colour target (TARGETID_COLOR0..TARGETID_COLOR3; any other is ignored).
  \param enable  Whether to enable it.
*/
// 0x83958308
inline void BlendState::Parameters::Xbox2SetHighPrecisionBlendEnable(RenderTargetState::TargetID id, bool enable)
{
    if (id == RenderTargetState::TARGETID_COLOR0)
    {
        highPrecisionBlendEnable = enable;
    }
    else if (id == RenderTargetState::TARGETID_COLOR1)
    {
        highPrecisionBlendEnable1 = enable;
    }
    else if (id == RenderTargetState::TARGETID_COLOR2)
    {
        highPrecisionBlendEnable2 = enable;
    }
    else if (id == RenderTargetState::TARGETID_COLOR3)
    {
        highPrecisionBlendEnable3 = enable;
    }
}

/// Creation parameters of a DepthStencilState (filled by the constructor with the defaults).
struct DepthStencilState::Parameters
{
    friend class DepthStencilState;
protected:
    _D3DCMPFUNC zfunc;
    _D3DSTENCILOP stencilfail;
    _D3DSTENCILOP stencilzfail;
    _D3DSTENCILOP stencilpass;
    _D3DCMPFUNC stencilfunc;
    _D3DSTENCILOP ccw_stencilfail;
    _D3DSTENCILOP ccw_stencilzfail;
    _D3DSTENCILOP ccw_stencilpass;
    _D3DCMPFUNC ccw_stencilfunc;
    _D3DHISTENCILCMPFUNC histencilfunc;
    unsigned int stencilref;
    unsigned int stencilmask;
    unsigned int stencilwritemask;
    unsigned int ccw_stencilref;
    unsigned int ccw_stencilmask;
    unsigned int ccw_stencilwritemask;
    unsigned int histencilref;
    bool zenable;
    bool zwriteenable;
    bool stencilenable;
    bool twosidedstencilmode;
    bool histencilenable;
    bool histencilwriteenable;

public:
    Parameters();

    void SetDepthEnable(bool enable);

    void SetDepthFunction(DepthStencilState::Function function);

    void SetDepthWriteEnable(bool enable);

    void SetStencilEnable(bool enable);

    void SetStencilFunction(DepthStencilState::Function function);

    void SetStencilReference(unsigned int reference);

    void SetStencilMask(unsigned int mask);

    void SetStencilWriteMask(unsigned int mask);

    void SetStencilFailOperation(DepthStencilState::StencilOperation operation);

    void SetStencilZFailOperation(DepthStencilState::StencilOperation operation);

    void SetStencilPassOperation(DepthStencilState::StencilOperation operation);

    void SetTwoSidedStencilEnable(bool enable);

    void SetBackFaceStencilFunction(DepthStencilState::Function function);

    void SetBackFaceStencilFailOperation(DepthStencilState::StencilOperation operation);

    void SetBackFaceStencilZFailOperation(DepthStencilState::StencilOperation operation);

    void SetBackFaceStencilPassOperation(DepthStencilState::StencilOperation operation);

    bool GetDepthEnable() const;

    DepthStencilState::Function GetDepthFunction() const;

    bool GetDepthWriteEnable() const;

    bool GetStencilEnable() const;

    DepthStencilState::Function GetStencilFunction() const;

    unsigned int GetStencilReference() const;

    unsigned int GetStencilMask() const;

    unsigned int GetStencilWriteMask() const;

    DepthStencilState::StencilOperation GetStencilFailOperation() const;

    DepthStencilState::StencilOperation GetStencilZFailOperation() const;

    DepthStencilState::StencilOperation GetStencilPassOperation() const;

    bool GetTwoSidedStencilEnable() const;

    DepthStencilState::Function GetBackFaceStencilFunction() const;

    DepthStencilState::StencilOperation GetBackFaceStencilFailOperation() const;

    DepthStencilState::StencilOperation GetBackFaceStencilZFailOperation() const;

    DepthStencilState::StencilOperation GetBackFaceStencilPassOperation() const;

    void SetBackFaceStencilReference(unsigned int reference);

    void SetBackFaceStencilMask(unsigned int mask);

    void SetBackFaceStencilWriteMask(unsigned int mask);

    unsigned int GetBackFaceStencilReference() const;

    unsigned int GetBackFaceStencilMask() const;

    unsigned int GetBackFaceStencilWriteMask() const;

    void Xbox2SetHiStencilEnable(bool enable);

    void Xbox2SetHiStencilWriteEnable(bool enable);

    void Xbox2SetHiStencilFunction(_D3DHISTENCILCMPFUNC function);

    void Xbox2SetHiStencilReference(unsigned int reference);

    bool Xbox2GetHiStencilEnable() const;

    bool Xbox2GetHiStencilWriteEnable() const;

    _D3DHISTENCILCMPFUNC Xbox2GetHiStencilFunction() const;

    unsigned int Xbox2GetHiStencilReference() const;
};

/**
  \brief The default depth/stencil state: depth test LESSEQUAL with writes, stencil off (ALWAYS,
         KEEP, full masks, reference 0, on both faces), hierarchical stencil off.
*/
// 0x82EE5358
inline DepthStencilState::Parameters::Parameters()
{
    zenable = true;
    zwriteenable = true;
    zfunc = D3DCMP_LESSEQUAL;
    stencilenable = false;
    stencilfunc = D3DCMP_ALWAYS;
    stencilmask = 0xFFFFFFFF;
    stencilwritemask = 0xFFFFFFFF;
    stencilfail = D3DSTENCILOP_KEEP;
    stencilzfail = D3DSTENCILOP_KEEP;
    stencilpass = D3DSTENCILOP_KEEP;
    stencilref = 0;
    twosidedstencilmode = false;
    ccw_stencilfunc = D3DCMP_ALWAYS;
    ccw_stencilfail = D3DSTENCILOP_KEEP;
    ccw_stencilzfail = D3DSTENCILOP_KEEP;
    ccw_stencilpass = D3DSTENCILOP_KEEP;
    ccw_stencilmask = 0xFFFFFFFF;
    ccw_stencilwritemask = 0xFFFFFFFF;
    ccw_stencilref = 0;
    histencilfunc = D3DHSCMP_EQUAL;
    histencilref = 0;
    histencilenable = false;
    histencilwriteenable = false;
}

// 0x82EE53F0
inline void DepthStencilState::Parameters::SetDepthEnable(bool enable)
{
    zenable = enable;
}

// 0x82EE5400
inline void DepthStencilState::Parameters::SetDepthFunction(DepthStencilState::Function function)
{
    zfunc = static_cast<_D3DCMPFUNC>(function);
}

// 0x82EE5410
inline void DepthStencilState::Parameters::SetDepthWriteEnable(bool enable)
{
    zwriteenable = enable;
}

// 0x83958348
inline void DepthStencilState::Parameters::SetStencilEnable(bool enable)
{
    stencilenable = enable;
}

// 0x83958350
inline void DepthStencilState::Parameters::SetStencilFunction(DepthStencilState::Function function)
{
    stencilfunc = static_cast<_D3DCMPFUNC>(function);
}

// 0x83958358
inline void DepthStencilState::Parameters::SetStencilReference(unsigned int reference)
{
    stencilref = reference;
}

// 0x83958360
inline void DepthStencilState::Parameters::SetStencilMask(unsigned int mask)
{
    stencilmask = mask;
}

// 0x83958368
inline void DepthStencilState::Parameters::SetStencilWriteMask(unsigned int mask)
{
    stencilwritemask = mask;
}

// 0x83958370
inline void DepthStencilState::Parameters::SetStencilFailOperation(DepthStencilState::StencilOperation operation)
{
    stencilfail = static_cast<_D3DSTENCILOP>(operation);
}

// 0x83958378
inline void DepthStencilState::Parameters::SetStencilZFailOperation(DepthStencilState::StencilOperation operation)
{
    stencilzfail = static_cast<_D3DSTENCILOP>(operation);
}

// 0x83958380
inline void DepthStencilState::Parameters::SetStencilPassOperation(DepthStencilState::StencilOperation operation)
{
    stencilpass = static_cast<_D3DSTENCILOP>(operation);
}

// 0x83958388
inline void DepthStencilState::Parameters::SetTwoSidedStencilEnable(bool enable)
{
    twosidedstencilmode = enable;
}

// 0x83958390
inline void DepthStencilState::Parameters::SetBackFaceStencilFunction(DepthStencilState::Function function)
{
    ccw_stencilfunc = static_cast<_D3DCMPFUNC>(function);
}

// 0x83958398
inline void DepthStencilState::Parameters::SetBackFaceStencilFailOperation(DepthStencilState::StencilOperation operation)
{
    ccw_stencilfail = static_cast<_D3DSTENCILOP>(operation);
}

// 0x839583A0
inline void DepthStencilState::Parameters::SetBackFaceStencilZFailOperation(DepthStencilState::StencilOperation operation)
{
    ccw_stencilzfail = static_cast<_D3DSTENCILOP>(operation);
}

// 0x839583A8
inline void DepthStencilState::Parameters::SetBackFaceStencilPassOperation(DepthStencilState::StencilOperation operation)
{
    ccw_stencilpass = static_cast<_D3DSTENCILOP>(operation);
}

// 0x839583B0
inline void DepthStencilState::Parameters::SetBackFaceStencilReference(unsigned int reference)
{
    ccw_stencilref = reference;
}

// 0x839583B8
inline void DepthStencilState::Parameters::SetBackFaceStencilMask(unsigned int mask)
{
    ccw_stencilmask = mask;
}

// 0x839583C0
inline void DepthStencilState::Parameters::SetBackFaceStencilWriteMask(unsigned int mask)
{
    ccw_stencilwritemask = mask;
}

// 0x839583C8
inline void DepthStencilState::Parameters::Xbox2SetHiStencilEnable(bool enable)
{
    histencilenable = enable;
}

// 0x839583D0
inline void DepthStencilState::Parameters::Xbox2SetHiStencilWriteEnable(bool enable)
{
    histencilwriteenable = enable;
}

// 0x839583D8
inline void DepthStencilState::Parameters::Xbox2SetHiStencilFunction(_D3DHISTENCILCMPFUNC function)
{
    histencilfunc = function;
}

// 0x839583E0
inline void DepthStencilState::Parameters::Xbox2SetHiStencilReference(unsigned int reference)
{
    histencilref = reference;
}

/// Creation parameters of a RasterizerState (filled by the constructor with the defaults).
struct RasterizerState::Parameters
{
    friend class RasterizerState;
protected:
    _D3DFILLMODE fillmode;
    GPUCULL cullmode;
    float depthbias;
    float slopescaledepthbias;
    unsigned int multisamplemask;
    unsigned int primitiveResetIndex;
    bool scissortestenable;
    bool multisampleantialias;
    bool viewportenable;
    bool halfpixeloffset;
    bool primitiveResetEnable;

public:
    Parameters();

    void SetFillMode(RasterizerState::FillMode fm);

    void SetCullMode(RasterizerState::CullMode cm);

    void SetFrontFace(RasterizerState::FrontFace);

    void SetDepthBias(float);

    void SetSlopeScaleDepthBias(float);

    void SetScissorTestEnable(bool enable);

    void SetMultiSampleAntialiasEnable(bool);

    RasterizerState::FillMode GetFillMode() const;

    RasterizerState::CullMode GetCullMode() const;

    RasterizerState::FrontFace GetFrontFace() const;

    float GetDepthBias() const;

    float GetSlopeScaleDepthBias() const;

    bool GetScissorTestEnable() const;

    bool GetMultiSampleAntialiasEnable() const;

    void SetMultiSampleMask(unsigned int);

    unsigned int GetMultiSampleMask() const;

    void SetPrimitiveResetEnable(bool enable);

    void SetPrimitiveResetIndex(unsigned int);

    bool GetPrimitiveResetEnable() const;

    unsigned int GetPrimitiveResetIndex() const;

    void Xbox2SetViewportEnable(bool enable);

    bool Xbox2GetViewportEnable() const;

    void Xbox2SetHalfPixelOffsetEnable(bool);

    bool Xbox2GetHalfPixelOffsetEnable() const;
};

/**
  \brief The default rasterizer state: solid fill, back faces culled (counter-clockwise front faces),
         no depth bias, all samples, primitive reset index 0xFFFF on, multisample antialiasing and
         the viewport transform on, no scissor test, no half pixel offset.
*/
// 0x82EE5420
inline RasterizerState::Parameters::Parameters()
{
    depthbias = 0.0f;
    slopescaledepthbias = 0.0f;
    fillmode = D3DFILL_SOLID;
    cullmode = GPUCULL_BACK_FRONTFACE_CCW;
    multisamplemask = 0xFFFFFFFF;
    primitiveResetEnable = true;
    primitiveResetIndex = 0xFFFF;
    scissortestenable = false;
    multisampleantialias = true;
    viewportenable = true;
    halfpixeloffset = false;
}

// 0x839583E8
inline void RasterizerState::Parameters::SetFillMode(RasterizerState::FillMode fm)
{
    fillmode = static_cast<_D3DFILLMODE>(fm);
}

/**
  \brief Sets which faces are culled; the front face winding stays.
  \param cm  The faces to cull.
*/
// 0x82EE5488
inline void RasterizerState::Parameters::SetCullMode(RasterizerState::CullMode cm)
{
    // GPUCULL keeps the front face winding in bit 2 (the FRONTFACE_CW values) and the culled faces in
    // the low bits, as CullMode has them.
    cullmode = static_cast<GPUCULL>((cullmode & GPUCULL_NONE_FRONTFACE_CW) | cm);
}

// 0x839583F0
inline void RasterizerState::Parameters::SetScissorTestEnable(bool enable)
{
    scissortestenable = enable;
}

// 0x839583F8
inline void RasterizerState::Parameters::SetPrimitiveResetEnable(bool enable)
{
    primitiveResetEnable = enable;
}

// 0x837AC528
inline void RasterizerState::Parameters::Xbox2SetViewportEnable(bool enable)
{
    viewportenable = enable;
}

/// Creation parameters of a VertexProgramState: the program, the vertex descriptor and whether
/// either may be discarded after creation.
struct VertexProgramState::Parameters
{
    const ProgramBuffer *vertexProgram;
    const VertexDescriptor *vertexDescriptor;
    bool discardVertexProgram;
    bool discardVertexDescriptor;

    Parameters();

    void SetVertexProgram(const ProgramBuffer *program);

    void SetVertexDescriptor(const VertexDescriptor *vdesc);

    void SetDiscardVertexProgramEnable(bool enable);

    void SetDiscardVertexDescriptorEnable(bool enable);

    const ProgramBuffer *GetVertexProgram() const;

    const VertexDescriptor *GetVertexDescriptor() const;
};

// 0x82EE54A8
inline VertexProgramState::Parameters::Parameters()
: vertexProgram(NULL),
  vertexDescriptor(NULL)
{
}

/**
  \brief Sets the vertex program.
  \param program  A program buffer of type TYPE_VERTEX.
*/
// 0x82EE54C0
inline void VertexProgramState::Parameters::SetVertexProgram(const ProgramBuffer *program)
{
#line 1418
    rwASSERTM(program->GetType() == ProgramBuffer::TYPE_VERTEX, ("VertexProgramState may only be used with a ProgramBuffer of type TYPE_VERTEX"));
    vertexProgram = program;
}

// 0x82EE5588
inline void VertexProgramState::Parameters::SetVertexDescriptor(const VertexDescriptor *vdesc)
{
    vertexDescriptor = vdesc;
}

} // namespace renderengine

#endif // RENDERENGINE_STATEPARAMS_H
