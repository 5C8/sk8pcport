// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The receffects render state handles (depth/stencil, blend, rasterizer, sampler): how each builds its
/// renderengine state from a state definition, and the StateFactory that creates, shares and registers them.

#include "receffects/stateman.h"

#include "assman/asset.h"
#include "attribsys/runtime/attribsys.h"
#include "receffectsuserinclude.h"     // RecEffectsUserInit (memory category, allocator)
#include "renderengine/stateparams.h"
#include "renderengine/states.h"
#include "renderengine/texture.h"
#include "rw/core/base/ostypes.h"
#include "rw/core/hash/hash.h"
#include "rw/core/resource/resourceallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "assman/assetregistry.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/fileloader.h"

#include <d3d9gpu.h>
#include <d3d9types.h>
#include <stdio.h>
#include <string.h>

namespace StateShadow {

renderengine::Texture *shadowMapTexture;
renderengine::VertexProgramState *lastVertexProgramState;

} // namespace StateShadow

// kStateHashSeed, the seed of the definition hashes (cStateHandle::mHash, and the "0x%x" names equal states
// are shared under), is in receffects/statedefinitions.h (statedefinitions.cpp hashes with it too).

static assman::cAssetType kAssetType_DepthStencilState("DepthStencilState");

/**
  \brief Builds the depth/stencil state from a definition: remembers the definition's hash, translates its
         settings to renderengine values and creates the state in memory from the receffects allocator.
  \param def        The definition.
  \param stateName  Name of the state (not used).
*/
// 0x8395BE98
template <>
void cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::SetupState(const cDepthStateDefinition *def, const char *stateName)
{
    // Indexed by State_StencilOp.
    static renderengine::DepthStencilState::StencilOperation stencilOpTranslation[] =
    {
        renderengine::DepthStencilState::STENCILOPERATION_KEEP,
        renderengine::DepthStencilState::STENCILOPERATION_ZERO,
        renderengine::DepthStencilState::STENCILOPERATION_REPLACE,
        renderengine::DepthStencilState::STENCILOPERATION_INCRSAT,
        renderengine::DepthStencilState::STENCILOPERATION_DECRSAT,
        renderengine::DepthStencilState::STENCILOPERATION_INVERT,
        renderengine::DepthStencilState::STENCILOPERATION_INCR,
        renderengine::DepthStencilState::STENCILOPERATION_DECR,
    };

    // Indexed by State_GPUFunc.
    static renderengine::DepthStencilState::Function functionTranslation[] =
    {
        renderengine::DepthStencilState::FUNCTION_NEVER,
        renderengine::DepthStencilState::FUNCTION_LESS,
        renderengine::DepthStencilState::FUNCTION_EQUAL,
        renderengine::DepthStencilState::FUNCTION_LESSEQUAL,
        renderengine::DepthStencilState::FUNCTION_GREATER,
        renderengine::DepthStencilState::FUNCTION_NOTEQUAL,
        renderengine::DepthStencilState::FUNCTION_GREATEREQUAL,
        renderengine::DepthStencilState::FUNCTION_ALWAYS,
    };

    mHash = rw::RwHash32Buffer(reinterpret_cast<const unsigned char *>(def), sizeof(cDepthStateDefinition), kStateHashSeed);

    renderengine::DepthStencilState::Parameters depthStencilStateParams;
    depthStencilStateParams.SetTwoSidedStencilEnable(def->mTwoSidedStencilMode);
    depthStencilStateParams.SetDepthEnable(def->mZEnable);
    depthStencilStateParams.SetDepthWriteEnable(def->mZWriteEnable);
    depthStencilStateParams.SetStencilEnable(def->mStencilEnable);
    depthStencilStateParams.SetDepthFunction(functionTranslation[def->mZFunc]);
    depthStencilStateParams.SetStencilFunction(functionTranslation[def->mStencilFunc]);
    depthStencilStateParams.SetBackFaceStencilFunction(functionTranslation[def->mStencilFuncCCW]);
    depthStencilStateParams.SetStencilReference(def->mStencilRef);
    depthStencilStateParams.SetBackFaceStencilReference(def->mStencilRefCCW);
    depthStencilStateParams.SetStencilMask(def->mStencilMask);
    depthStencilStateParams.SetBackFaceStencilMask(def->mStencilMaskCCW);
    depthStencilStateParams.SetStencilWriteMask(def->mStencilWriteMask);
    depthStencilStateParams.SetBackFaceStencilWriteMask(def->mStencilWriteMaskCCW);
    depthStencilStateParams.SetStencilFailOperation(stencilOpTranslation[def->mStencilFailOp]);
    depthStencilStateParams.SetBackFaceStencilFailOperation(stencilOpTranslation[def->mStencilFailOpCCW]);
    depthStencilStateParams.SetStencilZFailOperation(stencilOpTranslation[def->mStencilZFailOp]);
    depthStencilStateParams.SetBackFaceStencilZFailOperation(stencilOpTranslation[def->mStencilZFailOpCCW]);
    depthStencilStateParams.SetStencilPassOperation(stencilOpTranslation[def->mStencilPassOp]);
    depthStencilStateParams.SetBackFaceStencilPassOperation(stencilOpTranslation[def->mStencilPassOpCCW]);
    depthStencilStateParams.Xbox2SetHiStencilFunction(def->mHiStencilFunc != kHiCompare_Equal ? D3DHSCMP_NOTEQUAL : D3DHSCMP_EQUAL);
    depthStencilStateParams.Xbox2SetHiStencilReference(def->mHiStencilRef);
    depthStencilStateParams.Xbox2SetHiStencilEnable(def->mHiStencilEnable);
    // As shipped: hierarchical stencil writes follow mHiStencilEnable; mHiStencilWriteEnable is not read.
    depthStencilStateParams.Xbox2SetHiStencilWriteEnable(def->mHiStencilEnable);

    rw::ResourceDescriptor depthStencilStateResDesc = renderengine::DepthStencilState::GetResourceDescriptor(depthStencilStateParams);
    rw::Resource depthStencilStateResource = Sk8::Render::RecEffectsUserInit::GetAllocator().Allocate(depthStencilStateResDesc);
    mRecState = renderengine::DepthStencilState::Initialize(depthStencilStateResource, depthStencilStateParams);
}

/**
  \brief Makes the handle of a depth/stencil state and builds the state.
  \param def        The definition (copied).
  \param stateName  Name of the state.
*/
// 0x8395C020
cDepthStencilStateHandle::cDepthStencilStateHandle(const cDepthStateDefinition *def, const char *stateName)
    : cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>(def, stateName)
{
    SetupState(def, stateName);
}

/// The key of the attribute class depth/stencil states are kept in ("state_depthstencil").
// 0x83958B48
unsigned __int64 cDepthStencilStateHandle::GetAttribulatorBaseKey()
{
    static unsigned __int64 classKey = Attrib::StringToKey("state_depthstencil");
    return classKey;
}

/// The assman path of the depth/stencil state assets.
// 0x83958BB0
const char *cDepthStencilStateHandle::GetAssmanPath()
{
    static char assmanPath[] = "States/DepthStencil/";
    return assmanPath;
}

static assman::cAssetType kAssetType_BlendState("BlendState");

/**
  \brief Builds the blend state from a definition: remembers the definition's hash, translates the blending
         of the four render targets, the alpha test, alpha to mask and the blend factor, and creates the state
         in memory from the receffects allocator.
  \param def        The definition.
  \param stateName  Name of the state (not used).
*/
// 0x8395C058
template <>
void cStateHandle<cBlendStateDefinition, renderengine::BlendState>::SetupState(const cBlendStateDefinition *def, const char *stateName)
{
    // Indexed by State_BlendFunc.
    static renderengine::BlendState::Function functionTranslation[] =
    {
        renderengine::BlendState::FUNCTION_NEVER,
        renderengine::BlendState::FUNCTION_LESS,
        renderengine::BlendState::FUNCTION_EQUAL,
        renderengine::BlendState::FUNCTION_LESSEQUAL,
        renderengine::BlendState::FUNCTION_GREATER,
        renderengine::BlendState::FUNCTION_NOTEQUAL,
        renderengine::BlendState::FUNCTION_GREATEREQUAL,
        renderengine::BlendState::FUNCTION_ALWAYS,
    };

    // Indexed by State_BlendInput; the PS3 constant colour inputs have no Xenon equivalent.
    static renderengine::BlendState::Input inputTranslation[] =
    {
        renderengine::BlendState::INPUT_ZERO,
        renderengine::BlendState::INPUT_ONE,
        renderengine::BlendState::INPUT_SRCCOLOR,
        renderengine::BlendState::INPUT_INVSRCCOLOR,
        renderengine::BlendState::INPUT_SRCALPHA,
        renderengine::BlendState::INPUT_INVSRCALPHA,
        renderengine::BlendState::INPUT_DESTCOLOR,
        renderengine::BlendState::INPUT_INVDESTCOLOR,
        renderengine::BlendState::INPUT_DESTALPHA,
        renderengine::BlendState::INPUT_INVDESTALPHA,
        renderengine::BlendState::INPUT_CONSTANTALPHA,
        renderengine::BlendState::INPUT_INVCONSTANTALPHA,
        renderengine::BlendState::INPUT_SRCALPHASAT,
        renderengine::BlendState::INPUT_BLENDFACTOR,
        renderengine::BlendState::INPUT_INVBLENDFACTOR,
        renderengine::BlendState::INPUT_ZERO,
        renderengine::BlendState::INPUT_ZERO,
    };

    // Indexed by State_BlendOp.
    static renderengine::BlendState::Operation operationTranslation[] =
    {
        renderengine::BlendState::OPERATION_ADD,
        renderengine::BlendState::OPERATION_SUBTRACT,
        renderengine::BlendState::OPERATION_MIN,
        renderengine::BlendState::OPERATION_MAX,
        renderengine::BlendState::OPERATION_REVSUBTRACT,
    };

    mHash = rw::RwHash32Buffer(reinterpret_cast<const unsigned char *>(def), sizeof(cBlendStateDefinition), kStateHashSeed);

    renderengine::BlendState::Parameters blendStateParams;
    blendStateParams.SetBlendEnable(def->mBlendEnable);

    for (int i = kStateBlendRenderTarget_0; i < kStateBlendRenderTarget_Count; ++i)
    {
        const State_BlendRenderTargets rt = static_cast<State_BlendRenderTargets>(i);
        const renderengine::RenderTargetState::TargetID target = static_cast<renderengine::RenderTargetState::TargetID>(i);

        blendStateParams.SetSource(target, inputTranslation[def->GetSourceColour(rt)]);
        blendStateParams.SetDestination(target, inputTranslation[def->GetDestColour(rt)]);
        blendStateParams.SetOperation(target, operationTranslation[def->GetOperationColour(rt)]);
        blendStateParams.SetSourceAlpha(target, inputTranslation[def->GetSourceAlpha(rt)]);
        blendStateParams.SetDestinationAlpha(target, inputTranslation[def->GetDestAlpha(rt)]);
        blendStateParams.SetOperationAlpha(target, operationTranslation[def->GetOperationAlpha(rt)]);

        const bool *rgbaEnable = def->GetRGBAEnable(rt);
        blendStateParams.SetColorWriteEnable(target, rgbaEnable[0], rgbaEnable[1], rgbaEnable[2], rgbaEnable[3]);
        blendStateParams.Xbox2SetHighPrecisionBlendEnable(target, def->GetHiPrecisionBlendEnable_Xenon());
    }

    blendStateParams.SetAlphaTestEnable(def->GetAlphaTestEnable());
    blendStateParams.SetAlphaTestReference(def->GetAlphaTestRef());
    blendStateParams.SetAlphaTestFunction(functionTranslation[def->GetAlphaTestFunc()]);
    blendStateParams.SetAlphaToMaskEnable(def->GetAlphaToMaskEnable_Xenon());

    // The definition keeps the blend factor as floats in [0, 1].
    Attrib::Types::Vector4 c = def->GetBlendFactor();
    blendStateParams.SetBlendFactor(rw::RGBA(static_cast<unsigned char>(c.x * 255.0f), static_cast<unsigned char>(c.y * 255.0f),
                                             static_cast<unsigned char>(c.z * 255.0f), static_cast<unsigned char>(c.w * 255.0f)));

    rw::ResourceDescriptor blendStateResDesc = renderengine::BlendState::GetResourceDescriptor(blendStateParams);
    rw::Resource blendStateResource = Sk8::Render::RecEffectsUserInit::GetAllocator().Allocate(blendStateResDesc);
    mRecState = renderengine::BlendState::Initialize(blendStateResource, blendStateParams);
}

/**
  \brief Makes the handle of a blend state and builds the state.
  \param def        The definition (copied).
  \param stateName  Name of the state.
*/
// 0x8395C5B8
cBlendStateHandle::cBlendStateHandle(const cBlendStateDefinition *def, const char *stateName)
    : cStateHandle<cBlendStateDefinition, renderengine::BlendState>(def, stateName)
{
    SetupState(def, stateName);
}

/// The key of the attribute class blend states are kept in ("state_blend").
// 0x83958BC0
unsigned __int64 cBlendStateHandle::GetAttribulatorBaseKey()
{
    static unsigned __int64 classKey = Attrib::StringToKey("state_blend");
    return classKey;
}

/// The assman path of the blend state assets.
// 0x83958C28
const char *cBlendStateHandle::GetAssmanPath()
{
    static char assmanPath[] = "States/Blend/";
    return assmanPath;
}

static assman::cAssetType kAssetType_RasterizerState("RasterizerState");

/**
  \brief Builds the rasterizer state from a definition: remembers the definition's hash, translates the fill
         and cull modes and creates the state in memory from the receffects allocator. Scissor testing is
         always on and primitive reset always off; the definition's other settings are not used.
  \param def        The definition.
  \param stateName  Name of the state (not used).
*/
// 0x8395C5F0
template <>
void cStateHandle<cRasterizerStateDefinition, renderengine::RasterizerState>::SetupState(const cRasterizerStateDefinition *def, const char *stateName)
{
    // Indexed by State_RasterizerFillMode.
    static renderengine::RasterizerState::FillMode fillModeTranslation[] =
    {
        renderengine::RasterizerState::FILLMODE_POINT,
        renderengine::RasterizerState::FILLMODE_WIREFRAME,
        renderengine::RasterizerState::FILLMODE_SOLID,
    };

    // Indexed by State_RasterizerCullMode (front and back swapped, as shipped; the PS3 front-and-back mode has
    // no entry).
    static renderengine::RasterizerState::CullMode cullModeTranslation[] =
    {
        renderengine::RasterizerState::CULLMODE_NONE,
        renderengine::RasterizerState::CULLMODE_BACK,
        renderengine::RasterizerState::CULLMODE_FRONT,
    };

    mHash = rw::RwHash32Buffer(reinterpret_cast<const unsigned char *>(def), sizeof(cRasterizerStateDefinition), kStateHashSeed);

    renderengine::RasterizerState::Parameters params;
    params.SetCullMode(cullModeTranslation[def->GetCullMode()]);
    params.SetFillMode(fillModeTranslation[def->GetFillMode()]);
    params.SetScissorTestEnable(true);
    params.SetPrimitiveResetEnable(false);

    rw::ResourceDescriptor resourceDescriptor = renderengine::RasterizerState::GetResourceDescriptor(params);
    rw::Resource resource = Sk8::Render::RecEffectsUserInit::GetAllocator().Allocate(resourceDescriptor);
    mRecState = renderengine::RasterizerState::Initialize(resource, params);
}

/**
  \brief Makes the handle of a rasterizer state and builds the state.
  \param def        The definition (copied).
  \param stateName  Name of the state.
*/
// 0x8395C6E8
cRasterizerStateHandle::cRasterizerStateHandle(const cRasterizerStateDefinition *def, const char *stateName)
    : cStateHandle<cRasterizerStateDefinition, renderengine::RasterizerState>(def, stateName)
{
    SetupState(def, stateName);
}

/// The key of the attribute class rasterizer states are kept in ("state_rasterizer").
// 0x83958C38
unsigned __int64 cRasterizerStateHandle::GetAttribulatorBaseKey()
{
    static unsigned __int64 classKey = Attrib::StringToKey("state_rasterizer");
    return classKey;
}

/// The assman path of the rasterizer state assets.
// 0x83958CA0
const char *cRasterizerStateHandle::GetAssmanPath()
{
    static char assmanPath[] = "States/Rasterizer/";
    return assmanPath;
}

static assman::cAssetType kAssetType_SamplerState("SamplerState");

/**
  \brief Builds the sampler state from a definition: remembers the definition's hash, copies the addressing,
         LOD and filter settings, translates the maximum anisotropy and creates the state in memory from the
         receffects allocator.
  \param def        The definition.
  \param stateName  Name of the state (not used).
*/
// 0x8395C720
template <>
void cStateHandle<cSamplerStateDefinition, renderengine::SamplerState>::SetupState(const cSamplerStateDefinition *def, const char *stateName)
{
    // Indexed by State_SamplerMaxAnisotropy.
    static unsigned int maxAnisotropyTranslation[] = { 1, 2, 4, 6, 8, 10, 12, 16 };

    mHash = rw::RwHash32Buffer(reinterpret_cast<const unsigned char *>(def), sizeof(cSamplerStateDefinition), kStateHashSeed);

    renderengine::SamplerState::Parameters params;
    params.SetAddressU(def->GetAddressU());
    params.SetAddressV(def->GetAddressV());
    params.SetAddressW(def->GetAddressW());
    params.SetMipMapLODBias(def->GetBias());
    params.SetMaxMipLevel(def->GetMaxLevel());
    params.SetMinMipLevel(def->GetMinLevel());
    params.SetMaxAnisotropy(maxAnisotropyTranslation[def->GetMaxAnisotropy()]);
    params.SetBorderColor(def->GetBorderColor());
    params.SetMagFilter(def->GetMagFilter());
    params.SetMinFilter(def->GetMinFilter());
    params.SetMipFilter(def->GetMipFilter());

    rw::ResourceDescriptor resourceDescriptor = renderengine::SamplerState::GetResourceDescriptor(params);
    rw::Resource resource = Sk8::Render::RecEffectsUserInit::GetAllocator().Allocate(resourceDescriptor);
    mRecState = renderengine::SamplerState::Initialize(resource, params);
}

/**
  \brief Makes the handle of a sampler state and builds the state.
  \param def        The definition (copied).
  \param stateName  Name of the state.
*/
// 0x8395C878
cSamplerStateHandle::cSamplerStateHandle(const cSamplerStateDefinition *def, const char *stateName)
    : cStateHandle<cSamplerStateDefinition, renderengine::SamplerState>(def, stateName)
{
    SetupState(def, stateName);
}

/// The key of the attribute class sampler states are looked up in.
// 0x83958CB0
unsigned __int64 cSamplerStateHandle::GetAttribulatorBaseKey()
{
    // As shipped: the rasterizer class name, not a sampler one.
    static unsigned __int64 classKey = Attrib::StringToKey("state_rasterizer");
    return classKey;
}

/// The assman path of the sampler state assets.
// 0x83958D18
const char *cSamplerStateHandle::GetAssmanPath()
{
    static char assmanPath[] = "States/SamplerState/";
    return assmanPath;
}

/**
  \brief Gives the handle of a named state: the registered one, or a new one made from the state's
         collection in the attribute database.
  \param stateName  Name of the state.
  \return           The handle, with one more reference.
*/
// 0x8395CE78: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
// 0x8395D240: StateFactory<cBlendStateDefinition,cBlendStateHandle>
// 0x8395D608: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
// 0x8395D9D0: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
template <typename DefinitionType, typename HandleType>
HandleType *StateFactory<DefinitionType, HandleType>::UseState(const char *stateName)
{
    HandleType *handle = GetStateFromAssman(stateName);
    if (handle == NULL)
    {
        DefinitionType *def = FindStateInAttribulator(stateName);
#line 509
        XCORE_ASSERT(def);
        return UseState(def, stateName);
    }

    handle->IncRef();
    return handle;
}

/**
  \brief Gives the handle of a named state, making it from a definition when the name is not registered yet.
         A new handle is registered under its name and under its definition's hash; a different state with
         an equal definition is reported (and asserted).
  \param def        The definition of the state.
  \param stateName  Name of the state.
  \return           The handle, with one more reference.
*/
// 0x8395CD50: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
// 0x8395D118: StateFactory<cBlendStateDefinition,cBlendStateHandle>
// 0x8395D4E0: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
// 0x8395D8A8: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
template <typename DefinitionType, typename HandleType>
HandleType *StateFactory<DefinitionType, HandleType>::UseState(const DefinitionType *def, const char *stateName)
{
    HandleType *handle = GetStateFromAssman(stateName);
    if (handle == NULL)
    {
        handle = new (Sk8::Render::RecEffectsUserInit::mMemCategory, "StateHandle", EA::Allocator::MEM_PERM) HandleType(def, stateName);
#line 537
        XCORE_ASSERT(handle);

        char hashName[32];
        sprintf(hashName, "0x%x", rw::RwHash32Buffer(reinterpret_cast<const unsigned char *>(def), sizeof(DefinitionType), kStateHashSeed));
        HandleType *equivalentHandle = GetStateFromAssman(hashName);
        if (equivalentHandle != NULL)
        {
            printf("WARNING --------- trying to add %s, an equivalent state (%s) has already been defined !\n", stateName, equivalentHandle->GetStateName());
#line 545
            XCORE_ASSERT(false);
        }

        AddStateToAssman(handle, hashName);
        AddStateToAssman(handle, stateName);
    }

    handle->IncRef();
    return handle;
}

/**
  \brief Gives the handle of an unnamed state: the one registered under the definition's hash, or a new one
         named and registered by that hash.
  \param def  The definition of the state.
  \return     The handle, with one more reference.
*/
// 0x8395CC88: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
// 0x8395D050: StateFactory<cBlendStateDefinition,cBlendStateHandle>
// 0x8395D418: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
// 0x8395D7E0: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
template <typename DefinitionType, typename HandleType>
HandleType *StateFactory<DefinitionType, HandleType>::UseState(const DefinitionType *def)
{
    char hashName[32];
    sprintf(hashName, "0x%x", rw::RwHash32Buffer(reinterpret_cast<const unsigned char *>(def), sizeof(DefinitionType), kStateHashSeed));

    HandleType *handle = GetStateFromAssman(hashName);
    if (handle == NULL)
    {
        handle = new (Sk8::Render::RecEffectsUserInit::mMemCategory, "StateHandle", EA::Allocator::MEM_PERM) HandleType(def, hashName);
        AddStateToAssman(handle, hashName);
    }

    handle->IncRef();
    return handle;
}

/**
  \brief Releases a reference to a handle; the last one unregisters the handle (its hash name and its name)
         and deletes it.
  \param handle  The handle.
  \return        The references left.
*/
// 0x8395CEF8: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
// 0x8395D2C0: StateFactory<cBlendStateDefinition,cBlendStateHandle>
// 0x8395D688: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
// 0x8395DA50: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
template <typename DefinitionType, typename HandleType>
unsigned int StateFactory<DefinitionType, HandleType>::StopUsingState(HandleType *handle)
{
#line 590
    XCORE_ASSERT(handle);

    const unsigned int refCount = handle->DecRef();
    if (refCount == 0)
    {
        char hashName[32];
        sprintf(hashName, "0x%x", rw::RwHash32Buffer(reinterpret_cast<const unsigned char *>(handle->GetStateDefinition()), sizeof(DefinitionType), kStateHashSeed));
        RemoveStateFromAssman(hashName);
        RemoveStateFromAssman(handle->GetStateName());
        delete handle;
    }

    return refCount;
}

/**
  \brief Releases a reference to a named state's handle.
  \param stateName  Name of the state.
  \return           The references left.
*/
// 0x8395E2B0: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
// 0x8395E348: StateFactory<cBlendStateDefinition,cBlendStateHandle>
// 0x8395E3E0: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
// 0x8395E478: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
template <typename DefinitionType, typename HandleType>
unsigned int StateFactory<DefinitionType, HandleType>::StopUsingState(const char *stateName)
{
    return StopUsingState(GetStateFromAssman(stateName));
}

/**
  \brief Sets a handle's state up again from the attribute database when the state's definition changed.
  \param handle     The handle.
  \param stateName  Name of the state.
*/
// 0x8395E2E8: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
// 0x8395E380: StateFactory<cBlendStateDefinition,cBlendStateHandle>
// 0x8395E418: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
// 0x8395E4B0: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
template <typename DefinitionType, typename HandleType>
void StateFactory<DefinitionType, HandleType>::Reload(HandleType *handle, char *stateName)
{
    DefinitionType *def = FindStateInAttribulator(stateName);
    if (def != NULL && handle->GetHash() != rw::RwHash32Buffer(reinterpret_cast<const unsigned char *>(def), sizeof(DefinitionType), kStateHashSeed))
        handle->Reload(def, stateName);
}

/// Releases the predefined states, last first.
// 0x8395CFE8: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
// 0x8395D3B0: StateFactory<cBlendStateDefinition,cBlendStateHandle>
// 0x8395D778: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
// 0x8395DB40: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
template <typename DefinitionType, typename HandleType>
void StateFactory<DefinitionType, HandleType>::RemovePreCompiledStates()
{
    while (mPreDefinedStateCount != 0)
    {
        StopUsingState(mPreDefinedStates[mPreDefinedStateCount - 1]);
        --mPreDefinedStateCount;
    }
}

/**
  \brief Looks a state up in the attribute database: the "state" attribute of the collection named like the
         state in the handle's attribute class.
  \param stateName  Name of the state.
  \return           The definition, or NULL when there is no such collection.
*/
// 0x8395AC80: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
// 0x8395AEF0: StateFactory<cBlendStateDefinition,cBlendStateHandle>
// 0x8395B160: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
// 0x8395B3D0: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
template <typename DefinitionType, typename HandleType>
DefinitionType *StateFactory<DefinitionType, HandleType>::FindStateInAttribulator(const char *stateName)
{
    Attrib::RefSpec refSpec(HandleType::GetAttribulatorBaseKey(), Attrib::StringToKey(stateName));
    Attrib::Instance stateInstance(refSpec, 0);
    if (!stateInstance.IsValid())
        return NULL;

    Attrib::Attribute a = stateInstance.Get(Attrib::StringToKey("state"));
#line 675
    XCORE_ASSERT(a.IsValid());
    return const_cast<DefinitionType *>(&a.Get<DefinitionType>(0));
}

/**
  \brief Finds the handle registered under a name (assman asset <handle's assman path><name>).
  \param stateName  Name of the state.
  \return           The handle, or NULL.
*/
// 0x8395ADD0: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
// 0x8395B040: StateFactory<cBlendStateDefinition,cBlendStateHandle>
// 0x8395B2B0: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
// 0x8395B520: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
template <typename DefinitionType, typename HandleType>
HandleType *StateFactory<DefinitionType, HandleType>::GetStateFromAssman(const char *stateName)
{
    char fullStateName[xcore::kMaxFilenameSize];
    strcpy(fullStateName, HandleType::GetAssmanPath());
#line 693
    XCORE_ASSERT(strlen(stateName) + strlen(fullStateName) < (uint32_t)xcore::kMaxFilenameSize);
    strcat(fullStateName, stateName);

    assman::cAsset *asset = mAssetRegistry->GetAsset(assman::cAssetID(fullStateName));
    if (asset == NULL)
        return NULL;
    return asset->AssetObject<HandleType>();
}

/**
  \brief Registers a handle under a name (assman asset <handle's assman path><name>).
  \param handle  The handle.
  \param name    The name.
*/
// 0x839593B0: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
// 0x83959628: StateFactory<cBlendStateDefinition,cBlendStateHandle>
// 0x839598A0: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
// 0x83959B18: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
template <typename DefinitionType, typename HandleType>
void StateFactory<DefinitionType, HandleType>::AddStateToAssman(HandleType *handle, const char *name)
{
    char fullStateName[xcore::kMaxFilenameSize];
    strcpy(fullStateName, HandleType::GetAssmanPath());
#line 716
    XCORE_ASSERT(strlen(name) + strlen(fullStateName) < (uint32_t)xcore::kMaxFilenameSize);
    strcat(fullStateName, name);

    assman::cAssetID assetID(fullStateName);
    // As shipped: the assets of every state type get the depth/stencil asset type.
    mAssetRegistry->AddAsset(new (Sk8::Render::RecEffectsUserInit::mMemCategory, "assman::cAsset", EA::Allocator::MEM_PERM)
                             assman::cAsset(assetID, kAssetType_DepthStencilState, handle));
}

/**
  \brief Unregisters the handle registered under a name, if there is one.
  \param name  The name.
*/
// 0x83959500: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
// 0x83959778: StateFactory<cBlendStateDefinition,cBlendStateHandle>
// 0x839599F0: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
// 0x83959C68: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
template <typename DefinitionType, typename HandleType>
void StateFactory<DefinitionType, HandleType>::RemoveStateFromAssman(const char *name)
{
    char fullStateName[xcore::kMaxFilenameSize];
    strcpy(fullStateName, HandleType::GetAssmanPath());
#line 736
    XCORE_ASSERT(strlen(name) + strlen(fullStateName) < (uint32_t)xcore::kMaxFilenameSize);
    strcat(fullStateName, name);

    assman::cAsset *asset = mAssetRegistry->GetAsset(assman::cAssetID(fullStateName));
    if (asset != NULL)
        mAssetRegistry->RemoveAsset(asset);
}

// receffects was built as one unity file (receffects_lib), in which the callers instantiated the factory
// members above; compiled file by file, these explicit instantiations provide them to effectman.cpp.
template class StateFactory<cDepthStateDefinition, cDepthStencilStateHandle>;
template class StateFactory<cBlendStateDefinition, cBlendStateHandle>;
template class StateFactory<cRasterizerStateDefinition, cRasterizerStateHandle>;
template class StateFactory<cSamplerStateDefinition, cSamplerStateHandle>;
