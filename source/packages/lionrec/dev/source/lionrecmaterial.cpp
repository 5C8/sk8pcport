// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECMaterial: the renderengine states of a Lion particle material and their dispatch.

#include "lionrec/lionrecmaterial.h"
#include "particlematerial.h"           // cParticleMaterial
#include "materialman/materialman.h"    // cMaterialScope
#include "renderengine/device.h"
#include "renderengine/states.h"
#include "renderengine/texture.h"
#include "renderengine/texture2d.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "scope/scope.h"
#include "scope/scopetemplates.h"
#include "xcore/impl/xallocator.h"

#include <d3d9.h>
#include <d3d9gpu.h>
#include <d3d9types.h>
#include <xtl.h>

/// Name of the pixel shader parameter block (defined in receffectmaterialresolver).
extern const Util::PooledString gPixelParam;

/// The XAllocator singleton; its particles category resource allocator holds the state objects.
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorHolder;

/// cParticleMaterial::mBlendMode values used here, in the order of the Lion particle parser's names.
enum
{
    kBlendCopyRGB = 0,
    kBlendSrcAlpha = 1,
    kBlendSrcAlphaKeep = 2,
    kBlendSrcAlphaAdd = 6
};

/// cParticleMaterial::mAlphaTestMode values, by the compare function they select.
enum
{
    kAlphaTestNever = 0,
    kAlphaTestAlways = 1,
    kAlphaTestLess = 2,
    kAlphaTestLessEqual = 3,
    kAlphaTestEqual = 4,
    kAlphaTestGreaterEqual = 5,
    kAlphaTestGreater = 6,
    kAlphaTestNotEqual = 7
};

/// cParticleMaterial::mZTestMode values, by the compare function they select (others: less).
enum
{
    kZTestNever = 0,
    kZTestAlways = 1,
    kZTestLessEqual = 2,
    kZTestGreaterEqual = 4,
    kZTestGreater = 5
};

// 0x837AED30
LionRECMaterial::LionRECMaterial()
{
}

// 0x837AD440
LionRECMaterial::~LionRECMaterial()
{
}

/**
  \brief Creates the material's blend, depth-stencil, rasterizer and sampler states in the
         particles memory category: blending by the blend mode, the alpha test and z test from
         the material's flags, no culling, linear filtering with clamped U and V.
  \param apMaterial  The Lion material.
*/
// 0x837B0CD0
void LionRECMaterial::Init(cParticleMaterial *apMaterial)
{
    // These members were once pointers: each gets a heap rw::Resource as its main memory, which the
    // allocations below overwrite (the heap objects are never freed).
    mpBlendRes = new rw::Resource;
    mpDepthStencilRes = new rw::Resource;
    mpRasterizerRes = new rw::Resource;
    mpSamplerRes = new rw::Resource;

    rw::IResourceAllocator &resourceAllocator = XAllocatorHolder::Get().GetResourceAllocator(kMemCategory_Particles);

    renderengine::BlendState::Parameters blendParams;
    mpBlendRes = resourceAllocator.Allocate(renderengine::BlendState::GetResourceDescriptor(blendParams));
    blendParams.SetSource(renderengine::RenderTargetState::TARGETID_COLOR0, renderengine::BlendState::INPUT_SRCALPHA);
    blendParams.SetDestination(renderengine::RenderTargetState::TARGETID_COLOR0, renderengine::BlendState::INPUT_INVSRCALPHA);
    blendParams.SetBlendEnable(true);
    switch (apMaterial->mBlendMode)
    {
        case kBlendCopyRGB:
            blendParams.SetBlendEnable(false);
            blendParams.SetSource(renderengine::RenderTargetState::TARGETID_COLOR0, renderengine::BlendState::INPUT_ONE);
            blendParams.SetDestination(renderengine::RenderTargetState::TARGETID_COLOR0, renderengine::BlendState::INPUT_ZERO);
            break;

        case kBlendSrcAlpha:
        case kBlendSrcAlphaKeep:
            blendParams.SetBlendEnable(true);
            blendParams.SetSource(renderengine::RenderTargetState::TARGETID_COLOR0, renderengine::BlendState::INPUT_SRCALPHA);
            blendParams.SetDestination(renderengine::RenderTargetState::TARGETID_COLOR0, renderengine::BlendState::INPUT_INVSRCALPHA);
            break;

        case kBlendSrcAlphaAdd:
            blendParams.SetBlendEnable(true);
            blendParams.SetSource(renderengine::RenderTargetState::TARGETID_COLOR0, renderengine::BlendState::INPUT_SRCALPHA);
            blendParams.SetDestination(renderengine::RenderTargetState::TARGETID_COLOR0, renderengine::BlendState::INPUT_ONE);
            break;

        default:
            break;
    }

    if ((apMaterial->mFlags & cParticleMaterial::eFLAG_ALPHATESTENABLE) != 0)
    {
        blendParams.SetAlphaTestReference(apMaterial->mAlphaTestValue);
        blendParams.SetAlphaTestEnable(true);
        switch (apMaterial->mAlphaTestMode)
        {
            case kAlphaTestAlways:
                blendParams.SetAlphaTestFunction(renderengine::BlendState::FUNCTION_ALWAYS);
                break;

            case kAlphaTestLess:
                blendParams.SetAlphaTestFunction(renderengine::BlendState::FUNCTION_LESS);
                break;

            case kAlphaTestLessEqual:
                blendParams.SetAlphaTestFunction(renderengine::BlendState::FUNCTION_LESSEQUAL);
                break;

            case kAlphaTestEqual:
                blendParams.SetAlphaTestFunction(renderengine::BlendState::FUNCTION_EQUAL);
                break;

            case kAlphaTestGreaterEqual:
                blendParams.SetAlphaTestFunction(renderengine::BlendState::FUNCTION_GREATEREQUAL);
                break;

            case kAlphaTestGreater:
                blendParams.SetAlphaTestFunction(renderengine::BlendState::FUNCTION_GREATER);
                break;

            case kAlphaTestNotEqual:
                blendParams.SetAlphaTestFunction(renderengine::BlendState::FUNCTION_NOTEQUAL);
                break;

            default:
                blendParams.SetAlphaTestFunction(renderengine::BlendState::FUNCTION_NEVER);
                break;
        }
    }
    else
    {
        blendParams.SetAlphaTestEnable(false);
    }

    renderengine::DepthStencilState::Parameters depthStencilParams;
    mpDepthStencilRes = resourceAllocator.Allocate(renderengine::DepthStencilState::GetResourceDescriptor(depthStencilParams));
    const unsigned int materialFlags = apMaterial->mFlags;
    if ((materialFlags & cParticleMaterial::eFLAG_ZTESTENABLE) != 0)
    {
        depthStencilParams.SetDepthEnable(true);
        switch (apMaterial->mZTestMode)
        {
            case kZTestNever:
                depthStencilParams.SetDepthFunction(renderengine::DepthStencilState::FUNCTION_NEVER);
                break;

            case kZTestAlways:
                depthStencilParams.SetDepthFunction(renderengine::DepthStencilState::FUNCTION_ALWAYS);
                break;

            case kZTestLessEqual:
                depthStencilParams.SetDepthFunction(renderengine::DepthStencilState::FUNCTION_LESSEQUAL);
                break;

            case kZTestGreaterEqual:
                depthStencilParams.SetDepthFunction(renderengine::DepthStencilState::FUNCTION_GREATEREQUAL);
                break;

            case kZTestGreater:
                depthStencilParams.SetDepthFunction(renderengine::DepthStencilState::FUNCTION_GREATER);
                break;

            default:
                depthStencilParams.SetDepthFunction(renderengine::DepthStencilState::FUNCTION_LESS);
                break;
        }
    }
    else
    {
        depthStencilParams.SetDepthEnable(false);
    }
    depthStencilParams.SetDepthWriteEnable((materialFlags & cParticleMaterial::eFLAG_ZWRITEENABLE) != 0);

    renderengine::RasterizerState::Parameters rasterizerParams;
    mpRasterizerRes = resourceAllocator.Allocate(renderengine::RasterizerState::GetResourceDescriptor(rasterizerParams));
    rasterizerParams.Xbox2SetViewportEnable(true);
    rasterizerParams.SetCullMode(renderengine::RasterizerState::CULLMODE_NONE);

    renderengine::SamplerState::Parameters samplerParams;
    samplerParams.SetMagFilter(renderengine::SamplerState::FILTERMODE_LINEAR);
    samplerParams.SetMinFilter(renderengine::SamplerState::FILTERMODE_LINEAR);
    samplerParams.SetMipFilter(renderengine::SamplerState::FILTERMODE_LINEAR);
    samplerParams.SetAddressU(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
    samplerParams.SetAddressV(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
    mpSamplerRes = resourceAllocator.Allocate(renderengine::SamplerState::GetResourceDescriptor(samplerParams));

    mpBlendState = renderengine::BlendState::Initialize(mpBlendRes, blendParams);
    mpDepthStencilState = renderengine::DepthStencilState::Initialize(mpDepthStencilRes, depthStencilParams);
    mpRasterizerState = renderengine::RasterizerState::Initialize(mpRasterizerRes, rasterizerParams);
    mpSamplerState = renderengine::SamplerState::Initialize(mpSamplerRes, samplerParams);
}

/**
  \brief Forgets the state objects and frees their resources.
*/
// 0x837B13D8
void LionRECMaterial::Deinit()
{
    // The states live in the resources freed below.
    if (mpBlendState != NULL)
    {
        mpBlendState = NULL;
    }
    if (mpDepthStencilState != NULL)
    {
        mpDepthStencilState = NULL;
    }
    if (mpRasterizerState != NULL)
    {
        mpRasterizerState = NULL;
    }
    if (mpSamplerState != NULL)
    {
        mpSamplerState = NULL;
    }

    rw::IResourceAllocator &resourceAllocator = XAllocatorHolder::Get().GetResourceAllocator(kMemCategory_Particles);
    resourceAllocator.Free(mpBlendRes);
    resourceAllocator.Free(mpDepthStencilRes);
    resourceAllocator.Free(mpRasterizerRes);
    resourceAllocator.Free(mpSamplerRes);
}

/**
  \brief Sets the material on the device: texture and sampler state in sampler 0, blend,
         depth-stencil and rasterizer states, vertex program state and pixel program, and binds the
         texture to the scope's "textureSampler" pixel parameter.
*/
// 0x837B14E8
void LionRECMaterial::Dispatch()
{
    renderengine::Device::SetResource(mpTexture2D, 0);
    renderengine::Device::SetState(mpSamplerState, 0);
    renderengine::Device::SetState(mpBlendState);
    renderengine::Device::SetState(mpDepthStencilState);
    renderengine::Device::SetState(mpRasterizerState);
    renderengine::Device::SetState(mpVertexProgramState);
    renderengine::Device::SetPixelProgram(mpPixelProgram);

    if (mpTexture2D != NULL)
    {
        // The parameter is given the texture pointer itself as its reference.
        mpScope->SetParamPointer<renderengine::Texture *>(gPixelParam, Util::PooledString("textureSampler"), reinterpret_cast<renderengine::Texture *const *>(mpTexture2D), 1);
    }
}
