// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cEffectHandle (an effect's techniques and passes, and how a pass is dispatched through the state shadow) and
/// EffectMan (finds, builds, registers, reloads and releases the effects).

#include "assman/asset.h"
#include "attribsys/runtime/attribsys.h"
#include "eathread/eathread.h"
#include "receffects/effectman.h"
#include "receffects/statedefinitions.h"
#include "receffects/stateman.h"
#include "receffects/stateshadow.h"
#include "receffectsuserinclude.h"     // RecEffectsUserInit (memory category, allocator)
#include "scaffold/core/memory/memcategories.h"
#include "assman/assetregistry.h"
#include "xcore/impl/assert.h"

#include <d3d9.h>
#include <stdio.h>
#include <string.h>
#include <xtl.h>

// The asserts on the shader types name renderengine's program buffer the way the receffects source did
// (the binary's assert strings); the alias keeps that spelling.
namespace rw {
namespace graphics {
namespace core = ::renderengine;
} // namespace graphics
} // namespace rw

namespace StateShadow {

renderengine::SamplerState *shadowSamplerState;

} // namespace StateShadow

cEffectHandle *cEffectHandle::mCurrent;
static assman::cAssetType kAssetType_Effect("effect");

/// Makes an effect without techniques and no references.
// 0x8395E760
cEffectHandle::cEffectHandle()
    : mRefCount(0),
      mTechniques(),
      mCurrentTechnique(NULL),
      mCurrentPass(NULL)
{
}

/// Frees the technique map (not the techniques: Unload deletes those).
// 0x8395E1D0
cEffectHandle::~cEffectHandle()
{
}

/**
  \brief Adds an empty technique; the first one added becomes the current technique.
  \param technique_name  Name of the technique.
*/
// 0x8395E8B0
void cEffectHandle::AddTechnique(const char *technique_name)
{
    Technique *technique = new (Sk8::Render::RecEffectsUserInit::mMemCategory, "Technique", EA::Allocator::MEM_PERM) Technique;
    mTechniques.insert(eastl::make_pair(GetTechniqueHash(technique_name), technique));
    if (mCurrentTechnique == NULL)
        mCurrentTechnique = technique;
}

/**
  \brief Selects a technique (the "default" technique when there is none of that name) and its first pass.
  \param technique_name  Name of the technique.
*/
// 0x8395E1E0
void cEffectHandle::SetTechnique(const char *technique_name)
{
    Technique *technique = GetTechnique(technique_name);
    if (technique != NULL)
    {
        mCurrentTechnique = technique;
        SetPass(0);
    }
    else
    {
        technique = GetTechnique("default");
#line 64
        XCORE_ASSERT(technique);
        mCurrentTechnique = technique;
        SetPass(0);
    }
}

/**
  \brief Adds a pass to a technique; the first pass added to the effect becomes the current pass.
  \param technique_name  Name of the technique.
  \param vShaderHandle   Vertex shader of the pass.
  \param pShaderHandle   Pixel shader of the pass.
  \param dsStateHandle   Depth/stencil state of the pass, or NULL.
  \param bStateHandle    Blend state of the pass, or NULL.
  \param rStateHandle    Rasterizer state of the pass, or NULL.
  \param samplerHandles  Sampler states of the MaxSamplerSlots sampler slots (NULL for none).
  \return                Index of the pass in the technique.
*/
// 0x8395F090
int cEffectHandle::AddPass(const char *technique_name, cRecShaderHandle *vShaderHandle, cRecShaderHandle *pShaderHandle, cDepthStencilStateHandle *dsStateHandle, cBlendStateHandle *bStateHandle, cRasterizerStateHandle *rStateHandle, cSamplerStateHandle *samplerHandles[MaxSamplerSlots])
{
    Technique *technique = GetTechnique(technique_name);
#line 75
    XCORE_ASSERT(technique != NULL);

    const int passIndex = technique->AddPass(vShaderHandle, pShaderHandle, dsStateHandle, bStateHandle, rStateHandle, samplerHandles);
    if (mCurrentPass == NULL)
        mCurrentPass = technique->GetPass(passIndex);
    return passIndex;
}

/**
  \brief Selects a pass of the current technique.
  \param passId  Index of the pass.
*/
// 0x8395A710
void cEffectHandle::SetPass(unsigned int passId)
{
#line 90
    XCORE_ASSERT(passId < (unsigned int)mCurrentTechnique->GetPassCount());
    mCurrentPass = mCurrentTechnique->GetPass(passId);
}

/**
  \brief Adds a pass of shaders and states to the technique.
  \param vShaderHandle   Vertex shader of the pass.
  \param pShaderHandle   Pixel shader of the pass.
  \param dsStateHandle   Depth/stencil state of the pass, or NULL.
  \param bStateHandle    Blend state of the pass, or NULL.
  \param rStateHandle    Rasterizer state of the pass, or NULL.
  \param samplerHandles  Sampler states of the MaxSamplerSlots sampler slots (NULL for none).
  \return                Index of the new pass.
*/
// 0x8395EFC0
int cEffectHandle::Technique::AddPass(cRecShaderHandle *vShaderHandle, cRecShaderHandle *pShaderHandle, cDepthStencilStateHandle *dsStateHandle, cBlendStateHandle *bStateHandle, cRasterizerStateHandle *rStateHandle, cSamplerStateHandle *samplerHandles[MaxSamplerSlots])
{
    const int passIndex = GetPassCount();
    mPasses.push_back(new (Sk8::Render::RecEffectsUserInit::mMemCategory, "Pass", EA::Allocator::MEM_PERM)
                      Pass(vShaderHandle, pShaderHandle, dsStateHandle, bStateHandle, rStateHandle, samplerHandles));
    return passIndex;
}

/**
  \brief Makes a pass of shaders and states.
  \param vShaderHandle   Vertex shader (must be a vertex program).
  \param pShaderHandle   Pixel shader (must be a pixel program).
  \param dsStateHandle   Depth/stencil state, or NULL.
  \param bStateHandle    Blend state, or NULL.
  \param rStateHandle    Rasterizer state, or NULL.
  \param samplerHandles  Sampler states of the MaxSamplerSlots sampler slots (copied; NULL for none).
*/
// 0x83958E18
cEffectHandle::Pass::Pass(cRecShaderHandle *vShaderHandle, cRecShaderHandle *pShaderHandle, cDepthStencilStateHandle *dsStateHandle, cBlendStateHandle *bStateHandle, cRasterizerStateHandle *rStateHandle, cSamplerStateHandle *samplerHandles[MaxSamplerSlots])
    : mVertexShaderHandle(vShaderHandle),
      mPixelShaderHandle(pShaderHandle),
      mDepthStencilStateHandle(dsStateHandle),
      mBlendStateHandle(bStateHandle),
      mRasterizerStateHandle(rStateHandle)
{
    for (int slot = 0; slot < MaxSamplerSlots; ++slot)
        mSamplerStateHandle[slot] = samplerHandles[slot];

#line 116
    XCORE_ASSERT(mVertexShaderHandle->GetType() == rw::graphics::core::ProgramBuffer::TYPE_VERTEX);
    XCORE_ASSERT(mPixelShaderHandle->GetType() == rw::graphics::core::ProgramBuffer::TYPE_PIXEL);
}

/// Sets the current pass's shaders and states (through the state shadow) and makes this the current effect.
// 0x8395C918
void cEffectHandle::Dispatch()
{
    StateShadow::SetVertexProgram(GetVertexShaderHandle().GetProgramBuffer());
    StateShadow::SetPixelProgram(GetPixelShaderHandle().GetProgramBuffer());

    if (GetDepthStencilStateHandle() != NULL)
        GetDepthStencilStateHandle()->Dispatch();
    if (GetBlendStateHandle() != NULL)
        GetBlendStateHandle()->Dispatch();
    if (GetRasterizerStateHandle() != NULL)
        GetRasterizerStateHandle()->Dispatch();

    for (int slot = 0; slot < MaxSamplerSlots; ++slot)
    {
        if (GetSamplerStateHandle(slot) != NULL)
            GetSamplerStateHandle(slot)->Dispatch(slot);
    }

    mCurrent = this;
}

/// Sets the current pass's shaders and states without making this the current effect.
// 0x8395CAC8
void cEffectHandle::DispatchNoSave()
{
    StateShadow::SetVertexProgram(GetVertexShaderHandle().GetProgramBuffer());
    StateShadow::SetPixelProgram(GetPixelShaderHandle().GetProgramBuffer());

    if (GetDepthStencilStateHandle() != NULL)
        GetDepthStencilStateHandle()->Dispatch();
    if (GetBlendStateHandle() != NULL)
        GetBlendStateHandle()->Dispatch();
    if (GetRasterizerStateHandle() != NULL)
        GetRasterizerStateHandle()->Dispatch();

    for (int slot = 0; slot < MaxSamplerSlots; ++slot)
    {
        if (GetSamplerStateHandle(slot) != NULL)
            GetSamplerStateHandle(slot)->Dispatch(slot);
    }
}

/// Dispatches the current effect again, if there is one.
// 0x8395CC70
void cEffectHandle::Restore()
{
    if (mCurrent != NULL)
        mCurrent->Dispatch();
}

/**
  \brief Frees the techniques and their passes and releases the passes' shaders (the states stay in use),
         leaving an effect without techniques.
  \param shaderman  The shader manager the shaders come from.
*/
// 0x8395E990
void cEffectHandle::Unload(ShaderMan *shaderman)
{
    for (TechniqueMap::iterator it = mTechniques.begin(); it != mTechniques.end(); ++it)
    {
        Technique *technique = it->second;
#line 194
        XCORE_ASSERT(technique);

        for (int passIndex = 0; passIndex < technique->GetPassCount(); ++passIndex)
        {
            Pass *pass = technique->GetPass(passIndex);
            shaderman->DestroyRecShaderHandle(pass->mVertexShaderHandle);
            shaderman->DestroyRecShaderHandle(pass->mPixelShaderHandle);
            delete pass;
        }

        delete technique;
    }

    mTechniques.clear();
    mCurrentPass = NULL;
    mCurrentTechnique = NULL;
}

/// Does nothing.
// 0x83958ED8
void cEffectHandle::Reload()
{
}

/**
  \brief Finds a registered effect.
  \param effectName  Name of the effect (its assman asset name).
  \return            The effect, or NULL.
*/
// 0x8395A798
cEffectHandle *EffectMan::GetEffectHandleFromAssman(const char *effectName)
{
    assman::cAsset *asset = mAssetRegistry->GetAsset(assman::cAssetID(effectName));
    if (asset == NULL)
        return NULL;
    return asset->AssetObject<cEffectHandle>();
}

/**
  \brief Registers an effect under a name (an assman asset of type "effect").
  \param handle  The effect.
  \param name    The name.
*/
// 0x83958EE0
void EffectMan::AddEffectHandleToAssman(cEffectHandle *handle, const char *name)
{
    assman::cAssetID assetID(name);
    mAssetRegistry->AddAsset(new (Sk8::Render::RecEffectsUserInit::mMemCategory, "assman::cAsset", EA::Allocator::MEM_PERM)
                             assman::cAsset(assetID, kAssetType_Effect, handle));
}

/**
  \brief Unloads the effect registered under a name. As shipped it stays registered: the asset is not removed.
  \param name  The name.
*/
// 0x8395EB18
void EffectMan::RemoveEffectHandleFromAssman(const char *name)
{
    assman::cAsset *asset = mAssetRegistry->GetAsset(assman::cAssetID(name));
    if (asset != NULL)
        asset->AssetObject<cEffectHandle>()->Unload(mShaderMan);
}

/**
  \brief Looks up the names of an effect's shaders and states: in the attribute database (class "effects"), else
         in the predefined effects. Names not found stay "basic" (shaders) and "" (states).
  \param effectName           Name of the effect.
  \param vertexShaderName     Gets the vertex shader's base name.
  \param pixelShaderName      Gets the pixel shader's base name.
  \param depthStateName       Gets the depth/stencil state's name.
  \param blendStateName       Gets the blend state's name.
  \param rasterizerStateName  Gets the rasterizer state's name.
*/
// 0x8395A800
void EffectMan::GetNamesOfEffectComponents(const char *effectName, char **vertexShaderName, char **pixelShaderName, char **depthStateName, char **blendStateName, char **rasterizerStateName)
{
    *vertexShaderName = "basic";
    *pixelShaderName = "basic";
    *depthStateName = "";
    *blendStateName = "";
    *rasterizerStateName = "";

    const unsigned __int64 classKey = Attrib::StringToKey("effects");
    Attrib::RefSpec refSpec(classKey, Attrib::StringToKey(effectName));
    Attrib::Instance effectInstance(refSpec, 0);
    if (effectInstance.IsValid())
    {
        Attrib::Attribute a = effectInstance.Get(Attrib::StringToKey("VertexShaderName"));
#line 288
        XCORE_ASSERT(a.IsValid());
        *vertexShaderName = a.Get<char *>(0);

        a = effectInstance.Get(Attrib::StringToKey("PixelShaderName"));
#line 292
        XCORE_ASSERT(a.IsValid());
        *pixelShaderName = a.Get<char *>(0);

        a = effectInstance.Get(Attrib::StringToKey("DepthStencilStateName"));
#line 296
        XCORE_ASSERT(a.IsValid());
        *depthStateName = a.Get<char *>(0);

        a = effectInstance.Get(Attrib::StringToKey("BlendStateName"));
#line 300
        XCORE_ASSERT(a.IsValid());
        *blendStateName = a.Get<char *>(0);

        a = effectInstance.Get(Attrib::StringToKey("RasterizerStateName"));
#line 304
        XCORE_ASSERT(a.IsValid());
        *rasterizerStateName = a.Get<char *>(0);
    }
    else
    {
        for (unsigned int i = 0; i < mNumPreDefinedEffectDefinitions; ++i)
        {
            if (strcmp(effectName, mPreDefinedEffectDefinitions[i].mEffectName) == 0)
            {
                *vertexShaderName = mPreDefinedEffectDefinitions[i].mVertexShaderName;
                *pixelShaderName = mPreDefinedEffectDefinitions[i].mPixelShaderName;
                *depthStateName = mPreDefinedEffectDefinitions[i].mDepthStencilName;
                *blendStateName = mPreDefinedEffectDefinitions[i].mBlendName;
                *rasterizerStateName = mPreDefinedEffectDefinitions[i].mRasterizerName;
                break;
            }
        }
    }
}

/**
  \brief Gives an effect, loading it when it is not registered yet: through the effect loading callback when
         one is set (an empty "Bad_Effect" when the callback has none), else built from the names
         GetNamesOfEffectComponents finds (one "default" technique with one pass of the shaders
         shaders/<name>.vsh.o and shaders/<name>.psh.o and the named states). A loaded effect is registered
         under its name and remembered for ReloadAllEffects.
  \param effectName  Name of the effect.
  \return            The effect, with one more reference.
*/
// 0x8395F130
cEffectHandle *EffectMan::UseEffect(const char *effectName)
{
    cEffectHandle *handle = GetEffectHandleFromAssman(effectName);
    if (handle == NULL)
    {
        if (mpEffectLoadingCallback != NULL)
        {
            handle = mpEffectLoadingCallback(effectName, NULL, mpEffectLoadingContext);
            if (handle == NULL)
                handle = new (Sk8::Render::RecEffectsUserInit::mMemCategory, "Bad_Effect", EA::Allocator::MEM_PERM) cEffectHandle;
        }
        else
        {
            char *baseVertexShaderName;
            char *basePixelShaderName;
            char *depthStencilName;
            char *blendName;
            char *rasterizerName;
            GetNamesOfEffectComponents(effectName, &baseVertexShaderName, &basePixelShaderName, &depthStencilName, &blendName, &rasterizerName);

            // As shipped: the asserts measure the file name buffers, which are not written yet, instead of the
            // base names.
            char vertexShaderName[128];
            char pixelShaderName[128];
#line 362
            XCORE_ASSERT(strlen(vertexShaderName) < 127 - strlen("shaders/.vsh.o"));
            XCORE_ASSERT(strlen(pixelShaderName) < 127 - strlen("shaders/.psh.o"));
            sprintf(vertexShaderName, "shaders/%s.vsh.o", baseVertexShaderName);
            sprintf(pixelShaderName, "shaders/%s.psh.o", basePixelShaderName);

            cRecShaderHandle *vertexShaderHandle = mShaderMan->UseRecShaderHandle(vertexShaderName);
            cRecShaderHandle *pixelShaderHandle = mShaderMan->UseRecShaderHandle(pixelShaderName);

            cDepthStencilStateHandle *depthStencilState = NULL;
            if (depthStencilName != NULL && depthStencilName[0] != '\0')
                depthStencilState = mDepthStencilFactory.UseState(depthStencilName);

            cBlendStateHandle *blendState = NULL;
            if (blendName != NULL && blendName[0] != '\0')
                blendState = mBlendFactory.UseState(blendName);

            cRasterizerStateHandle *rasterizerState = NULL;
            if (rasterizerName != NULL && rasterizerName[0] != '\0')
                rasterizerState = mRasterizerFactory.UseState(rasterizerName);

            // As shipped: the pass copies cEffectHandle::MaxSamplerSlots (16) handles from this array of 8.
            cSamplerStateHandle *samplerStates[8] = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
            handle = new (Sk8::Render::RecEffectsUserInit::mMemCategory, "cEffectHandle", EA::Allocator::MEM_PERM) cEffectHandle;
            handle->AddTechnique("default");
            handle->AddPass("default", vertexShaderHandle, pixelShaderHandle, depthStencilState, blendState, rasterizerState, samplerStates);
        }

#line 389
        XCORE_ASSERT(handle);
        AddEffectHandleToAssman(handle, effectName);
        mAllRegisteredEffects.push_back(eastl::string(effectName));
    }

    handle->IncRef();
    return handle;
}

/// Unloads every effect loaded so far, waits two seconds, then has the effect loading callback load each again.
// 0x8395EB70
void EffectMan::ReloadAllEffects()
{
    for (eastl::vector<eastl::string>::iterator it = mAllRegisteredEffects.begin(); it != mAllRegisteredEffects.end(); ++it)
        RemoveEffectHandleFromAssman(it->c_str());

    EA::Thread::ThreadSleep(2000);

    for (eastl::vector<eastl::string>::iterator it = mAllRegisteredEffects.begin(); it != mAllRegisteredEffects.end(); ++it)
        ReloadEffect(it->c_str());
}

/**
  \brief Has the effect loading callback load an effect again into its registered handle (NULL when it is not
         registered).
  \param effectName  Name of the effect.
*/
// 0x8395AC08
void EffectMan::ReloadEffect(const char *effectName)
{
    mpEffectLoadingCallback(effectName, GetEffectHandleFromAssman(effectName), mpEffectLoadingContext);
}

/**
  \brief Releases a reference to an effect; the last one unloads it, releases the shaders and states of its
         current pass and deletes it. As shipped the effect stays registered with assman.
  \param effectName  Name of the effect.
  \return            The references left.
*/
// 0x8395EC48
unsigned int EffectMan::StopUsingEffect(const char *effectName)
{
    cEffectHandle *handle = GetEffectHandleFromAssman(effectName);
#line 432
    XCORE_ASSERT(handle);

    const unsigned int refCount = handle->DecRef();
    if (refCount == 0)
    {
        RemoveEffectHandleFromAssman(effectName);

        // RemoveEffectHandleFromAssman has unloaded the effect, which clears its current pass: as shipped this
        // block does not run for a registered effect.
        if (handle->GetCurrentPass() != NULL)
        {
            mShaderMan->StopUsingRecShaderHandle(handle->GetVertexShaderHandle().GetDefinition()->mShaderId);
            mShaderMan->StopUsingRecShaderHandle(handle->GetPixelShaderHandle().GetDefinition()->mShaderId);

            if (handle->GetDepthStencilStateHandle() != NULL)
                mDepthStencilFactory.StopUsingState(handle->GetDepthStencilStateHandle());
            if (handle->GetBlendStateHandle() != NULL)
                mBlendFactory.StopUsingState(handle->GetBlendStateHandle());
            if (handle->GetRasterizerStateHandle() != NULL)
                mRasterizerFactory.StopUsingState(handle->GetRasterizerStateHandle());

            for (int slot = 0; slot < cEffectHandle::MaxSamplerSlots; ++slot)
            {
                if (handle->GetSamplerStateHandle(slot) != NULL)
                    mSamplerFactory.StopUsingState(handle->GetSamplerStateHandle(slot));
            }
        }

        delete handle;
    }

    return refCount;
}
