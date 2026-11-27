// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Effects of receffects: cEffectHandle (an effect's techniques, each a list of passes of shaders and render
/// states) and EffectMan (loads the effects as assman assets and shares their handles).

#ifndef RECEFFECTS_EFFECTMAN_H
#define RECEFFECTS_EFFECTMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "shaderman.h"
#include "statedefinitions.h"
#include "stateman.h"
#include "EASTL/fixed_vector.h"
#include "EASTL/functional.h"
#include "EASTL/internal/red_black_tree.h"
#include "EASTL/map.h"
#include "EASTL/string.h"
#include "EASTL/vector.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"

/// A loaded effect: its techniques by name hash, each a list of passes (vertex and pixel shader, depth/stencil,
/// blend and rasterizer state, sampler states), the technique and pass selected for dispatch and a reference
/// count. mCurrent is the effect dispatched last.
class cEffectHandle
{
public:
    enum
    {
        MaxSamplerSlots = 16,
    };

    /// One pass of a technique: its shaders and render states.
    struct Pass
    {
        cRecShaderHandle *mVertexShaderHandle;
        cRecShaderHandle *mPixelShaderHandle;
        cDepthStencilStateHandle *mDepthStencilStateHandle;
        cBlendStateHandle *mBlendStateHandle;
        cRasterizerStateHandle *mRasterizerStateHandle;
        cSamplerStateHandle *mSamplerStateHandle[16];

        Pass(cRecShaderHandle *vShaderHandle, cRecShaderHandle *pShaderHandle, cDepthStencilStateHandle *dsStateHandle, cBlendStateHandle *bStateHandle, cRasterizerStateHandle *rStateHandle, cSamplerStateHandle *samplerHandles[MaxSamplerSlots]);
    };

    /// A technique of the effect: its passes (room for 4 without allocating).
    struct Technique
    {
        typedef eastl::fixed_vector<cEffectHandle::Pass *,4,1,eastl::allocator> PassContainer;
    private:
        eastl::fixed_vector<cEffectHandle::Pass *,4,1,eastl::allocator> mPasses;

    public:
        // 0x8395E738
        Technique()
        {
        }

        int AddPass(cRecShaderHandle *vShaderHandle, cRecShaderHandle *pShaderHandle, cDepthStencilStateHandle *dsStateHandle, cBlendStateHandle *bStateHandle, cRasterizerStateHandle *rStateHandle, cSamplerStateHandle *samplerHandles[MaxSamplerSlots]);

        // 0x82EF27B0
        int GetPassCount() { return (int)mPasses.size(); }

        const cEffectHandle::Pass *GetPass(int) const;

        // 0x8395A6A8
        cEffectHandle::Pass *GetPass(int idx) { return mPasses[idx]; }
    };

    /// Dispatches an effect for the lifetime of the object, then restores the current one.
    class AutoSetAndRestore
    {
    public:
        AutoSetAndRestore(cEffectHandle *);

        ~AutoSetAndRestore();
    };

    typedef eastl::map<unsigned int,cEffectHandle::Technique *,eastl::less<unsigned int>,eastl::allocator> TechniqueMap;
private:
    int mRefCount;
    eastl::map<unsigned int,cEffectHandle::Technique *,eastl::less<unsigned int>,eastl::allocator> mTechniques;
    cEffectHandle::Technique *mCurrentTechnique;
    cEffectHandle::Pass *mCurrentPass;
    static cEffectHandle *mCurrent;

public:
    cEffectHandle();

    ~cEffectHandle();

    // 0x82BE9268
    static void Init()
    {
        mCurrent = NULL;
    }

    static void Purge();

    void AddTechnique(const char *technique_name);

    void SetTechnique(const char *technique_name);

    int AddPass(const char *technique_name, cRecShaderHandle *vShaderHandle, cRecShaderHandle *pShaderHandle, cDepthStencilStateHandle *dsStateHandle, cBlendStateHandle *bStateHandle, cRasterizerStateHandle *rStateHandle, cSamplerStateHandle *samplerHandles[MaxSamplerSlots]);

    void SetPass(unsigned int passId);

    // 0x8392DC58
    cEffectHandle::Technique *GetCurrentTechnique() { return mCurrentTechnique; }

    cEffectHandle::Technique *GetTechniqueByIndex(unsigned int idx);

    cEffectHandle::Technique *GetTechniqueByHash(unsigned int hashValue);

    // 0x8395E100
    cEffectHandle::Technique *GetTechnique(const char *name) { return GetTechniqueByHash(GetTechniqueHash(name)); }

    /// Techniques are keyed by the FNV-1 hash of their name.
    // 0x83958D28
    unsigned int GetTechniqueHash(const char *name) { return eastl::hash<const char *>()(name); }

    // 0x8395FA58
    unsigned int GetTechniqueCount() { return mTechniques.size(); }

    // 0x83958D68
    cEffectHandle::Pass *GetCurrentPass() { return mCurrentPass; }

    // 0x82EDDD30
    cRecShaderHandle &GetVertexShaderHandle() { return *mCurrentPass->mVertexShaderHandle; }

    // 0x837ACE90
    cRecShaderHandle &GetPixelShaderHandle() { return *mCurrentPass->mPixelShaderHandle; }

    // 0x83958D70
    cDepthStencilStateHandle *GetDepthStencilStateHandle() { return mCurrentPass->mDepthStencilStateHandle; }

    // 0x83958D80
    cBlendStateHandle *GetBlendStateHandle() { return mCurrentPass->mBlendStateHandle; }

    // 0x83958D90
    cRasterizerStateHandle *GetRasterizerStateHandle() { return mCurrentPass->mRasterizerStateHandle; }

    // 0x82EDDD40
    cSamplerStateHandle *GetSamplerStateHandle(int slot) { return mCurrentPass->mSamplerStateHandle[slot]; }

    // 0x82EDDD60
    void SetSamplerStateHandle(cSamplerStateHandle *state, int slot) { mCurrentPass->mSamplerStateHandle[slot] = state; }

    void Dispatch();

    void DispatchNoSave();

    static void Restore();

    // 0x83958DA0
    int IncRef() { return ++mRefCount; }

    // 0x83958DB8
#line 107
    int DecRef() { XCORE_ASSERT(mRefCount != 0); return --mRefCount; }

    void Reload();

    void Unload(ShaderMan *shaderman);
};

/**
  \brief Looks a technique up by the hash of its name.
  \param hashValue  Hash of the technique's name (GetTechniqueHash).
  \return           The technique, or NULL.
*/
// 0x8395C8B0
inline cEffectHandle::Technique *cEffectHandle::GetTechniqueByHash(unsigned int hashValue)
{
    TechniqueMap::iterator it;
    it = mTechniques.find(hashValue);
    if (it != mTechniques.end())
        return it->second;
    return NULL;
}

/**
  \brief Returns a technique by its position in the technique map (ordered by name hash).
  \param idx  Position of the technique.
  \return     The technique, or NULL when idx is past the end. idx == GetTechniqueCount() is not caught: it
              reads the map's end node.
*/
// 0x8395FD68
inline cEffectHandle::Technique *cEffectHandle::GetTechniqueByIndex(unsigned int idx)
{
    if (idx > mTechniques.size())
        return NULL;
    TechniqueMap::const_iterator it = mTechniques.begin();
    eastl::advance(it, idx);
    return it->second;
}

/// Effect manager: loads effects (assman "effect" assets) on first use, builds their passes from the shader
/// manager's shaders and the state factories' states, shares the handles by name and reloads them; a callback
/// can supply effects that are not found.
class EffectMan : public StateMan
{
    typedef cEffectHandle *(*EffectLoadingCallback)(const char *, cEffectHandle *, void *);
    unsigned int mNumPreDefinedEffectDefinitions;
    Materials::tEffectDefinition *mPreDefinedEffectDefinitions;
    assman::cAssetRegistry *mAssetRegistry;
    assman::cAssetLoader *mAssetLoader;
    assman::cAssetManager *mAssetManager;
    ShaderMan *mShaderMan;
    eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> mAllRegisteredEffects;
    cEffectHandle *(*mpEffectLoadingCallback)(const char *, cEffectHandle *, void *);
    void *mpEffectLoadingContext;

public:
    // 0x82F33E90
    EffectMan(ShaderMan *shaderMan, assman::cAssetRegistry *assetRegistry, assman::cAssetLoader *assetLoader, assman::cAssetManager *assetManager)
        : StateMan(assetRegistry),
          mNumPreDefinedEffectDefinitions(0),
          mPreDefinedEffectDefinitions(NULL),
          mAssetRegistry(assetRegistry),
          mAssetLoader(assetLoader),
          mAssetManager(assetManager),
          mShaderMan(shaderMan)
    {
    }

    // 0x82F33EF0
    ~EffectMan()
    {
    }

    /// Forgets the current effect, state handles and shader of every kind, and the predefined states.
    // 0x82BF83A8
    void Init()
    {
        cEffectHandle::Init();
        StateMan::Init();
        cRecShaderHandle::Init();
    }

    void Purge();

    void ReloadAllEffects();

    cEffectHandle *UseEffect(const char *effectName);

    void SetPreDefinedEffects(unsigned int, Materials::tEffectDefinition *);

    unsigned int StopUsingEffect(const char *effectName);

    void GetNamesOfEffectComponents(const char *effectName, char **vertexShaderName, char **pixelShaderName, char **depthStateName, char **blendStateName, char **rasterizerStateName);

    void ReloadEffect(const char *effectName);

    cEffectHandle *GetEffectHandleFromAssman(const char *effectName);

    void AddEffectHandleToAssman(cEffectHandle *handle, const char *name);

    void RemoveEffectHandleFromAssman(const char *name);

    // 0x82EDDD80
    void SetEffectLoadingCallback(cEffectHandle *(*pEffectLoadingCallback)(const char *, cEffectHandle *, void *), void *pEffectLoadingContext)
    {
        mpEffectLoadingCallback = pEffectLoadingCallback;
        mpEffectLoadingContext = pEffectLoadingContext;
    }
};

#endif // RECEFFECTS_EFFECTMAN_H
