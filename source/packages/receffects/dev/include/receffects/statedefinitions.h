// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Definitions of the receffects render states (blend, depth/stencil, rasterizer, sampler): the settings an
/// effect file gives a state, from which the state factories create the renderengine state objects.

#ifndef RECEFFECTS_STATEDEFINITIONS_H
#define RECEFFECTS_STATEDEFINITIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/maths/matrix.h"
#include "renderengine/states.h"

#include <stdio.h>

/// game types.
enum State_BlendFunc
{
    kStateBlendFunc_Never = 0,
    kStateBlendFunc_Less = 1,
    kStateBlendFunc_Equal = 2,
    kStateBlendFunc_LessEqual = 3,
    kStateBlendFunc_Greater = 4,
    kStateBlendFunc_NotEqual = 5,
    kStateBlendFunc_GreaterEqual = 6,
    kStateBlendFunc_Always = 7,
};

enum State_BlendInput
{
    kStateBlendInput_Zero = 0,
    kStateBlendInput_One = 1,
    kStateBlendInput_SrcColour = 2,
    kStateBlendInput_InvSrcColour = 3,
    kStateBlendInput_SrcAlpha = 4,
    kStateBlendInput_InvSrcAlpha = 5,
    kStateBlendInput_DestColour = 6,
    kStateBlendInput_InvDestColour = 7,
    kStateBlendInput_DestAlpha = 8,
    kStateBlendInput_InvDestAlpha = 9,
    kStateBlendInput_ConstantAlpha = 10,
    kStateBlendInput_InvConstantAlpha = 11,
    kStateBlendInput_SrcAlphaSaturate_XENON = 12,
    kStateBlendInput_BlendFactor_XENON = 13,
    kStateBlendInput_InvBlendFactor_XENON = 14,
    kStateBlendInput_ConstantColour_PS3 = 15,
    kStateBlendInput_InvConstantColour_PS3 = 16,
};

enum State_BlendOp
{
    kStateBlendOp_Add = 0,
    kStateBlendOp_Subtract = 1,
    kStateBlendOp_Min = 2,
    kStateBlendOp_Max = 3,
    kStateBlendOp_RevSubtract = 4,
};

enum State_BlendRenderTargets
{
    kStateBlendRenderTarget_0 = 0,
    kStateBlendRenderTarget_1 = 1,
    kStateBlendRenderTarget_2 = 2,
    kStateBlendRenderTarget_3 = 3,
    kStateBlendRenderTarget_Count = 4,
};

enum State_GPUFunc
{
    kStateGPUFunc_Never = 0,
    kStateGPUFunc_Less = 1,
    kStateGPUFunc_Equal = 2,
    kStateGPUFunc_Less_Equal = 3,
    kStateGPUFunc_Greater = 4,
    kStateGPUFunc_Not_Equal = 5,
    kStateGPUFunc_Greater_Equal = 6,
    kStateGPUFunc_Always = 7,
};

enum State_RasterizerCullMode
{
    kStateRasterizerCullMode_None = 0,
    kStateRasterizerCullMode_Front = 1,
    kStateRasterizerCullMode_Back = 2,
    kStateRasterizerCullMode_FrontAndBack_PS3 = 3,
};

enum State_RasterizerFillMode
{
    kStateRasterizerFillMode_Point = 0,
    kStateRasterizerFillMode_Wireframe = 1,
    kStateRasterizerFillMode_Solid = 2,
};

enum State_RasterizerFrontFace
{
    kStateRasterizerFrontFace_CW_PS3 = 0,
    kStateRasterizerFrontFace_CCW_PS3 = 1,
};

enum State_RasterizerShadeMode
{
    kStateRasterizerShadeMode_Flat_PS3 = 0,
    kStateRasterizerShadeMode_Smooth_PS3 = 1,
};

enum State_SamplerMaxAnisotropy
{
    kStateSamplerMaxAnisotropy_1 = 0,
    kStateSamplerMaxAnisotropy_2 = 1,
    kStateSamplerMaxAnisotropy_4 = 2,
    kStateSamplerMaxAnisotropy_6 = 3,
    kStateSamplerMaxAnisotropy_8 = 4,
    kStateSamplerMaxAnisotropy_10 = 5,
    kStateSamplerMaxAnisotropy_12 = 6,
    kStateSamplerMaxAnisotropy_16 = 7,
};

enum State_StencilOp
{
    kStencilOp_Keep = 0,
    kStencilOp_Zero = 1,
    kStencilOp_Replace = 2,
    kStencilOp_IncrSat = 3,
    kStencilOp_DecrSat = 4,
    kStencilOp_Invert = 5,
    kStencilOp_Incr = 6,
    kStencilOp_Decr = 7,
};

enum State_XBOX2HiCompare
{
    kHiCompare_Equal = 0,
    kHiCompare_NotEqual = 1,
};

/// Blend state settings: blending per render target (source, destination, operation for colour and alpha),
/// alpha test, blend factor and colour write enables (Xenon and PS3 extras).
class cBlendStateDefinition
{
public:
    bool mBlendEnable;
    bool mAlphaTestEnable;
    unsigned int mAlphaTestRef;
    State_BlendFunc mAlphaTestFunc;
    State_BlendInput mSourceColour[4];
    State_BlendInput mDestColour[4];
    State_BlendOp mOperationColour[4];
    State_BlendInput mSourceAlpha[4];
    State_BlendInput mDestAlpha[4];
    State_BlendOp mOperationAlpha[4];
    Attrib::Types::Vector4 mBlendFactor;
    bool mRGBAEnableRT0[4];
    bool mRGBAEnableRT1[4];
    bool mRGBAEnableRT2[4];
    bool mRGBAEnableRT3[4];
    bool mAlphaToMaskEnable_XENON;
    bool mHiPrecisionBlendEnable_XENON;
    bool mBlendEnable_PS3[4];
    bool mBlendFactorF16_PS3;

    // 0x82EF21B0
    cBlendStateDefinition()
    : mBlendEnable(false),
          mAlphaTestEnable(false),
          mAlphaTestRef(0),
          mAlphaTestFunc(kStateBlendFunc_Always),
          mAlphaToMaskEnable_XENON(false),
          mHiPrecisionBlendEnable_XENON(false),
          mBlendFactorF16_PS3(false)
    {
        mSourceColour[0] = kStateBlendInput_One;
        mDestColour[0] = kStateBlendInput_Zero;
        mOperationColour[0] = kStateBlendOp_Add;
        mSourceAlpha[0] = kStateBlendInput_One;
        mDestAlpha[0] = kStateBlendInput_Zero;
        mOperationAlpha[0] = kStateBlendOp_Add;
        mSourceColour[1] = kStateBlendInput_One;
        mDestColour[1] = kStateBlendInput_Zero;
        mOperationColour[1] = kStateBlendOp_Add;
        mSourceAlpha[1] = kStateBlendInput_One;
        mDestAlpha[1] = kStateBlendInput_Zero;
        mOperationAlpha[1] = kStateBlendOp_Add;
        mSourceColour[2] = kStateBlendInput_One;
        mDestColour[2] = kStateBlendInput_Zero;
        mOperationColour[2] = kStateBlendOp_Add;
        mSourceAlpha[2] = kStateBlendInput_One;
        mDestAlpha[2] = kStateBlendInput_Zero;
        mOperationAlpha[2] = kStateBlendOp_Add;
        mSourceColour[3] = kStateBlendInput_One;
        mDestColour[3] = kStateBlendInput_Zero;
        mOperationColour[3] = kStateBlendOp_Add;
        mSourceAlpha[3] = kStateBlendInput_One;
        mDestAlpha[3] = kStateBlendInput_Zero;
        mOperationAlpha[3] = kStateBlendOp_Add;
        mRGBAEnableRT0[0] = false;
        mRGBAEnableRT0[1] = false;
        mRGBAEnableRT0[2] = false;
        mRGBAEnableRT0[3] = false;
        mRGBAEnableRT1[0] = false;
        mRGBAEnableRT1[1] = false;
        mRGBAEnableRT1[2] = false;
        mRGBAEnableRT1[3] = false;
        mRGBAEnableRT2[0] = false;
        mRGBAEnableRT2[1] = false;
        mRGBAEnableRT2[2] = false;
        mRGBAEnableRT2[3] = false;
        mRGBAEnableRT3[0] = false;
        mRGBAEnableRT3[1] = false;
        mRGBAEnableRT3[2] = false;
        mRGBAEnableRT3[3] = false;
    }

    unsigned int CreateHash() const;

    // 0x82EDD8A8
    void SetBlendEnable(bool blendEnable)
    {
        mBlendEnable = blendEnable;
    }

    // 0x82EDD8B8
    void SetAlphaTestEnable(bool alphaTestEnable)
    {
        mAlphaTestEnable = alphaTestEnable;
    }

    // 0x82EDD8C8
    void SetAlphaTestRef(unsigned int alphaTestRef)
    {
        mAlphaTestRef = alphaTestRef;
    }

    // 0x82EDD8D8
    void SetAlphaTestFunc(State_BlendFunc alphaBlendFunc)
    {
        mAlphaTestFunc = alphaBlendFunc;
    }

    // 0x82EDD8E8
    void SetSourceColour(State_BlendRenderTargets rt, State_BlendInput bi)
    {
        mSourceColour[rt] = bi;
    }

    // 0x82EDD900
    void SetDestColour(State_BlendRenderTargets rt, State_BlendInput bi)
    {
        mDestColour[rt] = bi;
    }

    // 0x82EDD918
    void SetOperationColour(State_BlendRenderTargets rt, State_BlendOp bf)
    {
        mOperationColour[rt] = bf;
    }

    // 0x82EDD930
    void SetSourceAlpha(State_BlendRenderTargets rt, State_BlendInput bi)
    {
        mSourceAlpha[rt] = bi;
    }

    // 0x82EDD948
    void SetDestAlpha(State_BlendRenderTargets rt, State_BlendInput bi)
    {
        mDestAlpha[rt] = bi;
    }

    // 0x82EDD960
    void SetOperationAlpha(State_BlendRenderTargets rt, State_BlendOp bf)
    {
        mOperationAlpha[rt] = bf;
    }

    void SetBlendFactor(Attrib::Types::Vector4);

    // 0x82EDD978
    void SetRGBAEnable(State_BlendRenderTargets rt, bool red, bool green, bool blue, bool alpha)
    {
        switch (rt)
        {
            case kStateBlendRenderTarget_0:
                mRGBAEnableRT0[0] = red;
                mRGBAEnableRT0[1] = green;
                mRGBAEnableRT0[2] = blue;
                mRGBAEnableRT0[3] = alpha;
                break;
            case kStateBlendRenderTarget_1:
                mRGBAEnableRT1[0] = red;
                mRGBAEnableRT1[1] = green;
                mRGBAEnableRT1[2] = blue;
                mRGBAEnableRT1[3] = alpha;
                break;
            case kStateBlendRenderTarget_2:
                mRGBAEnableRT2[0] = red;
                mRGBAEnableRT2[1] = green;
                mRGBAEnableRT2[2] = blue;
                mRGBAEnableRT2[3] = alpha;
                break;
            case kStateBlendRenderTarget_3:
                mRGBAEnableRT3[0] = red;
                mRGBAEnableRT3[1] = green;
                mRGBAEnableRT3[2] = blue;
                mRGBAEnableRT3[3] = alpha;
                break;
            default:
                printf("Warning trying to SetRGBAEnable on a non supported render target index");
                break;
        }
    }

    void SetAlphaToMaskEnable_Xenon(bool);

    void SetHiPrecisionBlendEnable_Xenon(bool);

    bool GetBlendEnable() const;

    // 0x83958938
    bool GetAlphaTestEnable() const
    {
        return mAlphaTestEnable;
    }

    // 0x83958940
    unsigned int GetAlphaTestRef() const
    {
        return mAlphaTestRef;
    }

    // 0x83958948
    State_BlendFunc GetAlphaTestFunc() const
    {
        return mAlphaTestFunc;
    }

    // 0x83958950
    State_BlendInput GetSourceColour(State_BlendRenderTargets rt) const
    {
        return mSourceColour[rt];
    }

    // 0x83958960
    State_BlendInput GetDestColour(State_BlendRenderTargets rt) const
    {
        return mDestColour[rt];
    }

    // 0x83958970
    State_BlendOp GetOperationColour(State_BlendRenderTargets rt) const
    {
        return mOperationColour[rt];
    }

    // 0x83958980
    State_BlendInput GetSourceAlpha(State_BlendRenderTargets rt) const
    {
        return mSourceAlpha[rt];
    }

    // 0x83958990
    State_BlendInput GetDestAlpha(State_BlendRenderTargets rt) const
    {
        return mDestAlpha[rt];
    }

    // 0x839589A0
    State_BlendOp GetOperationAlpha(State_BlendRenderTargets rt) const
    {
        return mOperationAlpha[rt];
    }

    // 0x839589B0
    Attrib::Types::Vector4 GetBlendFactor() const
    {
        return mBlendFactor;
    }

    // 0x839589D8
    const bool *GetRGBAEnable(State_BlendRenderTargets rt) const
    {
        switch (rt)
        {
            case kStateBlendRenderTarget_0:
                return mRGBAEnableRT0;
            case kStateBlendRenderTarget_1:
                return mRGBAEnableRT1;
            case kStateBlendRenderTarget_2:
                return mRGBAEnableRT2;
            case kStateBlendRenderTarget_3:
                return mRGBAEnableRT3;
            default:
                printf("Warning trying to GetRGBAEnable on a non supported render target index");
                return NULL;
        }
    }

    // 0x83958A88
    bool GetAlphaToMaskEnable_Xenon() const
    {
        return mAlphaToMaskEnable_XENON;
    }

    // 0x83958A90
    bool GetHiPrecisionBlendEnable_Xenon() const
    {
        return mHiPrecisionBlendEnable_XENON;
    }
};

/// Depth/stencil state settings: z test and write, stencil (two-sided) functions, masks and operations, and the
/// Xenon hierarchical stencil.
class cDepthStateDefinition
{
public:
    bool mTwoSidedStencilMode;
    bool mZEnable;
    bool mZWriteEnable;
    bool mStencilEnable;
    State_GPUFunc mZFunc;
    State_GPUFunc mStencilFunc;
    State_GPUFunc mStencilFuncCCW;
    unsigned int mStencilRef;
    unsigned int mStencilRefCCW;
    unsigned int mStencilMask;
    unsigned int mStencilMaskCCW;
    unsigned int mStencilWriteMask;
    unsigned int mStencilWriteMaskCCW;
    State_StencilOp mStencilFailOp;
    State_StencilOp mStencilFailOpCCW;
    State_StencilOp mStencilZFailOp;
    State_StencilOp mStencilZFailOpCCW;
    State_StencilOp mStencilPassOp;
    State_StencilOp mStencilPassOpCCW;
    State_XBOX2HiCompare mHiStencilFunc;
    unsigned int mHiStencilRef;
    bool mHiStencilEnable;
    bool mHiStencilWriteEnable;

    // 0x82EDD720
    cDepthStateDefinition()
    : mZEnable(true),
          mZWriteEnable(true),
          mStencilEnable(true),
          mStencilFunc(kStateGPUFunc_Always),
          mStencilFuncCCW(kStateGPUFunc_Always),
          mTwoSidedStencilMode(false),
          mZFunc(kStateGPUFunc_Less_Equal),
          mStencilRef(0),
          mStencilRefCCW(0),
          mStencilMask(255),
          mStencilMaskCCW(255),
          mStencilWriteMask(255),
          mStencilWriteMaskCCW(255),
          mStencilFailOp(kStencilOp_Keep),
          mStencilFailOpCCW(kStencilOp_Keep),
          mStencilZFailOp(kStencilOp_Keep),
          mStencilZFailOpCCW(kStencilOp_Keep),
          mStencilPassOp(kStencilOp_Replace),
          mStencilPassOpCCW(kStencilOp_Replace),
          mHiStencilFunc(kHiCompare_Equal),
          mHiStencilRef(0),
          mHiStencilEnable(false),
          mHiStencilWriteEnable(false)
    {
    }

    unsigned int CreateHash() const;

    void SetTwoSidedStencilMode(bool);

    // 0x82EDD7B8
    void SetZTestEnable(bool zEnable)
    {
        mZEnable = zEnable;
    }

    // 0x82EDD7C8
    void SetZWriteEnable(bool zWriteEnable)
    {
        mZWriteEnable = zWriteEnable;
    }

    // 0x82EDD7D8
    void SetStencilEnable(bool stencilEnable)
    {
        mStencilEnable = stencilEnable;
    }

    // 0x82EDD7E8
    void SetZFunction(State_GPUFunc zFunc)
    {
        mZFunc = zFunc;
    }

    // 0x82EDD7F8
    void SetStencilFunction(State_GPUFunc stencilFunc)
    {
        mStencilFunc = stencilFunc;
    }

    // 0x82EDD808
    void SetStencilFunctionCCW(State_GPUFunc stencilFunc)
    {
        mStencilFuncCCW = stencilFunc;
    }

    // 0x82EDD818
    void SetStencilRef(unsigned int stencilRef)
    {
        mStencilRef = stencilRef;
    }

    void SetStencilRefCCW(unsigned int);

    // 0x82EDD828
    void SetStencilMask(unsigned int stencilMask)
    {
        mStencilMask = stencilMask;
    }

    // 0x82EDD838
    void SetStencilMaskCCW(unsigned int stencilMask)
    {
        mStencilMaskCCW = stencilMask;
    }

    // 0x82EDD848
    void SetStencilWriteMask(unsigned int writeMask)
    {
        mStencilWriteMask = writeMask;
    }

    // 0x82EDD858
    void SetStencilWriteMaskCCW(unsigned int writeMask)
    {
        mStencilWriteMaskCCW = writeMask;
    }

    // 0x82EDD868
    void SetStencilFailOp(State_StencilOp stencilOp)
    {
        mStencilFailOp = stencilOp;
    }

    // 0x82EDD878
    void SetStencilFailOpCCW(State_StencilOp stencilOp)
    {
        mStencilFailOpCCW = stencilOp;
    }

    void SetStencilZFailOp(State_StencilOp);

    void SetStencilZFailOpCCW(State_StencilOp);

    // 0x82EDD888
    void SetStencilPassOp(State_StencilOp stencilOp)
    {
        mStencilPassOp = stencilOp;
    }

    // 0x82EDD898
    void SetStencilPassOpCCW(State_StencilOp stencilOp)
    {
        mStencilPassOpCCW = stencilOp;
    }

    void SetXBOX2HiStencilCompare(State_XBOX2HiCompare);

    void SetXBOX2HiStencilRef(unsigned int);

    void SetXBOX2HiStencilEnable(bool);

    void SetXBOX2HiStencilWriteEnable(bool);

    bool GetTwoSidedStencilMode() const;

    bool GetZEnable() const;

    bool GetZWriteEnable() const;

    bool GetStencilEnable() const;

    State_GPUFunc GetZFunction() const;

    State_GPUFunc GetStencilFunction() const;

    State_GPUFunc GetStencilFunctionCCW() const;

    unsigned int GetStencilReference() const;

    unsigned int GetStencilReferenceCCW() const;

    unsigned int GetStencilMask() const;

    unsigned int GetStencilMaskCCW() const;

    unsigned int GetStencilWriteMask() const;

    unsigned int GetStencilWriteMaskCCW() const;

    State_StencilOp GetStencilFailOp() const;

    State_StencilOp GetStencilFailOpCCW() const;

    State_StencilOp GetStencilZFailOp() const;

    State_StencilOp GetStencilZFailOpCCW() const;

    State_StencilOp GetStencilPassOp() const;

    State_StencilOp GetStencilPassOpCCW() const;

    State_XBOX2HiCompare GetXBOX2HiStencilFunc() const;

    unsigned int GetXBOX2HiStencilRef() const;

    bool GetXBOX2HiStencilEnable() const;

    bool GetXBOX2HiStencilWriteEnable() const;
};

/// Rasterizer state settings: cull and fill mode, depth bias, scissor, primitive reset, multisampling and the
/// Xenon viewport and half-pixel offset switches.
class cRasterizerStateDefinition
{
public:
    State_RasterizerCullMode mCullMode;
    float mDepthBias;
    float mScaleDepthBias;
    bool mScissorTestEnable;
    bool mPrimitiveResetEnable;
    unsigned int mPrimitiveResetIndex;
    State_RasterizerFillMode mFillMode;
    bool mMultiSampleAntialiasEnable_XENON;
    unsigned int mMultiSampleMask_XENON;
    bool mViewPortEnable_XENON;
    bool mHalfPixelOffsetEnable_XENON;
    State_RasterizerShadeMode mShadeMode_PS3;
    State_RasterizerFrontFace mFrontFace_PS3;

    // 0x82EDDA28
    cRasterizerStateDefinition()
    : mDepthBias(0.0),
          mCullMode(kStateRasterizerCullMode_None),
          mScaleDepthBias(0.0),
          mScissorTestEnable(false),
          mPrimitiveResetEnable(false),
          mFillMode(kStateRasterizerFillMode_Solid),
          mPrimitiveResetIndex(0xFFFFFFFF),
          mMultiSampleAntialiasEnable_XENON(false),
          mMultiSampleMask_XENON(0),
          mViewPortEnable_XENON(false),
          mHalfPixelOffsetEnable_XENON(false),
          mShadeMode_PS3(kStateRasterizerShadeMode_Flat_PS3),
          mFrontFace_PS3(kStateRasterizerFrontFace_CW_PS3)
    {
    }

    unsigned int CreateHash() const;

    // 0x82EDDA88
    void SetCullMode(State_RasterizerCullMode cm)
    {
        mCullMode = cm;
    }

    void SetDepthBias(float);

    void SetSlopeScaleDepthBias(float);

    void SetScissorTestEnable(bool);

    void SetPrimitiveResetEnable(bool);

    void SetPrimitiveResetIndex(unsigned int);

    // 0x82EDDA98
    void SetFillMode(State_RasterizerFillMode fm)
    {
        mFillMode = fm;
    }

    void SetMultiSampleAntialiasEnable(bool);

    void SetMultiSampleMask(unsigned int);

    void SetViewportEnable(bool);

    void SetHalfPixelOffsetEnable(bool);

    // 0x83958A98
    State_RasterizerCullMode GetCullMode() const
    {
        return mCullMode;
    }

    float GetDepthBias() const;

    float GetSlopeScaleDepthBias() const;

    bool GetScissorTestEnable() const;

    bool GetPrimitiveResetEnable() const;

    unsigned int GetPrimitiveResetIndex() const;

    // 0x83958AA0
    State_RasterizerFillMode GetFillMode() const
    {
        return mFillMode;
    }

    bool GetMultiSampleAntialiasEnable() const;

    unsigned int GetMultiSampleMask() const;

    bool GetViewportEnable() const;

    bool GetHalfPixelOffsetEnable() const;
};

/// Sampler state settings: addressing, LOD bias and range, anisotropy, filters and border colour.
class cSamplerStateDefinition
{
protected:
    renderengine::SamplerState::AddressingMode mAddressU;
    renderengine::SamplerState::AddressingMode mAddressV;
    renderengine::SamplerState::AddressingMode mAddressW;
    float mBias;
    unsigned int mMaxLevel;
    unsigned int mMinLevel;
    State_SamplerMaxAnisotropy mMaxAnisotropy;
    renderengine::SamplerState::FilterMode mMagFilter;
    renderengine::SamplerState::FilterMode mMinFilter;
    renderengine::SamplerState::FilterMode mMipFilter;
    renderengine::RGBA8 mBorderColor;

public:
    // 0x82EF22B0
    cSamplerStateDefinition()
    : mBias(0.0),
          mAddressU(renderengine::SamplerState::ADDRESSINGMODE_WRAP),
          mAddressV(renderengine::SamplerState::ADDRESSINGMODE_WRAP),
          mAddressW(renderengine::SamplerState::ADDRESSINGMODE_WRAP),
          mMaxLevel(0),
          mMinLevel(13),
          mMaxAnisotropy(kStateSamplerMaxAnisotropy_1),
          mMagFilter(renderengine::SamplerState::FILTERMODE_LINEAR),
          mMinFilter(renderengine::SamplerState::FILTERMODE_LINEAR),
          mMipFilter(renderengine::SamplerState::FILTERMODE_NEAREST),
          mBorderColor(0, 0, 0, 0)
    {
    }

    unsigned int CreateHash() const;

    // 0x83958AA8
    renderengine::SamplerState::AddressingMode GetAddressU() const
    {
        return mAddressU;
    }

    // 0x83958AB0
    renderengine::SamplerState::AddressingMode GetAddressV() const
    {
        return mAddressV;
    }

    // 0x83958AB8
    renderengine::SamplerState::AddressingMode GetAddressW() const
    {
        return mAddressW;
    }

    // 0x83958AC0
    float GetBias() const
    {
        return mBias;
    }

    // 0x83958AC8
    unsigned int GetMaxLevel() const
    {
        return mMaxLevel;
    }

    // 0x83958AD0
    unsigned int GetMinLevel() const
    {
        return mMinLevel;
    }

    // 0x83958AD8
    State_SamplerMaxAnisotropy GetMaxAnisotropy() const
    {
        return mMaxAnisotropy;
    }

    // 0x83958AE0
    renderengine::SamplerState::FilterMode GetMagFilter() const
    {
        return mMagFilter;
    }

    // 0x83958AE8
    renderengine::SamplerState::FilterMode GetMinFilter() const
    {
        return mMinFilter;
    }

    // 0x83958AF0
    renderengine::SamplerState::FilterMode GetMipFilter() const
    {
        return mMipFilter;
    }

    // 0x83958AF8
    renderengine::RGBA8 GetBorderColor() const
    {
        return mBorderColor;
    }

    // 0x82EDDAA8
    void SetAddressU(renderengine::SamplerState::AddressingMode value)
    {
        mAddressU = value;
    }

    // 0x82EDDAB8
    void SetAddressV(renderengine::SamplerState::AddressingMode value)
    {
        mAddressV = value;
    }

    // 0x82EDDAC8
    void SetAddressW(renderengine::SamplerState::AddressingMode value)
    {
        mAddressW = value;
    }

    void SetBias(float);

    void SetMaxLevel(unsigned int);

    void SetMinLevel(unsigned int);

    // 0x82EDDAD8
    void SetMaxAnisotropy(State_SamplerMaxAnisotropy value)
    {
        mMaxAnisotropy = value;
    }

    // 0x82EDDAE8
    void SetMagFilter(renderengine::SamplerState::FilterMode value)
    {
        mMagFilter = value;
    }

    // 0x82EDDAF8
    void SetMinFilter(renderengine::SamplerState::FilterMode value)
    {
        mMinFilter = value;
    }

    // 0x82EDDB08
    void SetMipFilter(renderengine::SamplerState::FilterMode value)
    {
        mMipFilter = value;
    }

    // 0x82EDDB18
    void SetBorderColor(renderengine::RGBA8 value)
    {
        mBorderColor = value;
    }
};

/// Seed of the state definition hashes (the definitions' Hash, cStateHandle::mHash, and the "0x%x" names
/// equal states are shared under). Here because statedefinitions.cpp and stateman.cpp both hash with it and
/// receffects_lib.obj compiled them as one translation unit.
enum { kStateHashSeed = 0x1234567 };

#endif // RECEFFECTS_STATEDEFINITIONS_H
