// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's material scopes: cEffectList (the effects a mesh renders with), GlobalScope (the root parameter
/// scope) and ScopeMan (the scope and material manager GraphicsMan derives from).

#ifndef RENDER_MATERIALS_SCOPEMAN_H
#define RENDER_MATERIALS_SCOPEMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/hash_map.h"
#include "materialman/attribmaterialresolver.h"
#include "materialman/materialman.h"
#include "receffectmaterialresolver/receffectresolver.h"
#include "scope/scope.h"
#include "scope/scopetemplates.h"
#include "xcore/impl/memory.h"

class cInstanceScope;

namespace pegasus {

struct tRMaterial;

} // namespace pegasus

namespace renderengine {

class VertexProgramState;

} // namespace renderengine

/// The effects of a mesh (one per effect name: the instance scope and vertex program state it renders with) and
/// the effect currently selected (SetCurrentEffect).
class cEffectList
{
public:
    /// An effect's instance scope and vertex program state.
    struct tEffectPair
    {
        cInstanceScope *scope;
        renderengine::VertexProgramState *vpstate;
    };

    typedef eastl::hash_map<Util::PooledString,cEffectList::tEffectPair,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,eastl::allocator,0> tEffectContainer;
    typedef eastl::hashtable_iterator<eastl::pair<Util::PooledString const ,cEffectList::tEffectPair>,0,0> tEffectIterator;
private:
    eastl::hash_map<Util::PooledString,cEffectList::tEffectPair,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,eastl::allocator,0> mEffects;
    cEffectList::tEffectPair mCurrentEffect;

public:
    /**
      \brief An empty effect list with no current effect.
    */
    // 0x82F42798
    cEffectList()
    {
        mCurrentEffect.scope = NULL;
        mCurrentEffect.vpstate = NULL;
    }

    /**
      \brief Frees the effect entries (the instance scopes are not released here).
    */
    // 0x82F42808
    ~cEffectList()
    {
        mEffects.clear();
    }

    void SetEffectPair(const char *name, cInstanceScope *scope);

    void SetCurrentEffect(const Util::PooledString &effect_hash);

    // 0x82EDE020
    const renderengine::VertexProgramState *GetCurrentVertexProgramState()
    {
        return mCurrentEffect.vpstate;
    }

    // 0x82E476F8
    cInstanceScope *GetCurrentInstanceScope() const
    {
        return mCurrentEffect.scope;
    }

    // 0x82E04900
    eastl::hashtable_iterator<eastl::pair<Util::PooledString const ,cEffectList::tEffectPair>,0,0> GetEffectsBegin()
    {
        return mEffects.begin();
    }

    // 0x82E04970
    eastl::hashtable_iterator<eastl::pair<Util::PooledString const ,cEffectList::tEffectPair>,0,0> GetEffectsEnd()
    {
        return mEffects.end();
    }

    unsigned char GetEffectCount() const;

    void AddPegasusMaterialToEffectList(pegasus::tRMaterial *mat);

private:
    void AddPegasusMaterialToScope(pegasus::tRMaterial *mat, cInstanceScope *scope);
};

/// The root of the game's scope tree (ScopeMan's "GlobalScope"): a scope whose parameters every effect sees.
class GlobalScope : public Scope::cScope
{
public:
    /**
      \brief A scope.
      \param ScopeName   Name of the scope.
      \param Parent      Parent scope (NULL for a root).
      \param scopeFlags  Scope flags.
    */
    // 0x82F14A20
    GlobalScope(const char *ScopeName, Scope::cScope *Parent, unsigned int scopeFlags)
    : Scope::cScope(ScopeName, Parent, scopeFlags)
    {
    }

    /**
      \brief Adds a parameter of type T to a parameter block of the scope.
      \param pBlockName  Name of the parameter block.
      \param pParmName   Name of the parameter.
      \param DataPtr     The parameter's data.
      \param uCount      Number of elements (also the number of shader constants the parameter takes).
      \param ParamFlags  Parameter flags.
      \return            The new parameter.
    */
    // 0x82C19538: AddParam<rw::math::vpu::Vector4>
    template <typename T>
    Scope::cParam *AddParam(const char *pBlockName, const char *pParmName, void *DataPtr, unsigned int uCount, unsigned int ParamFlags)
    {
        renderengine::ProgramVariableHandle progVarHandle;
        progVarHandle.SetNumConstants(uCount);
        return Scope::cScope::AddParam<T>(pBlockName, pParmName, DataPtr, progVarHandle, uCount, ParamFlags);
    }

    /**
      \brief Adds a parameter of type T to a parameter block of the scope (names already pooled).
      \param pBlockName  Name of the parameter block.
      \param pParmName   Name of the parameter.
      \param DataPtr     The parameter's data.
      \param uCount      Number of elements (also the number of shader constants the parameter takes).
      \param ParamFlags  Parameter flags.
      \return            The new parameter.
    */
    // 0x82E38970: AddParam<rw::math::vpu::Vector4>
    template <typename T>
    Scope::cParam *AddParam(Util::PooledString pBlockName, Util::PooledString pParmName, void *DataPtr, unsigned int uCount, unsigned int ParamFlags)
    {
        renderengine::ProgramVariableHandle progVarHandle;
        progVarHandle.SetNumConstants(uCount);
        return Scope::cScope::AddParam<T>(pBlockName, pParmName, DataPtr, progVarHandle, uCount, ParamFlags);
    }
};

/// The game's scope and material manager (GraphicsMan derives from it): the rec-effect factory, the global scope
/// and the material manager, and the effect lists and instance scopes it makes from pegasus materials, attribulator
/// material names and effect names.
class ScopeMan
{
    cRecEffectFactory mEffectFactory;
    GlobalScope mGlobalScope;
    cMaterialManager mMaterialManager;

public:
    /**
      \brief The global scope (a root scope named "GlobalScope") and an empty material manager.
    */
    // 0x82F14A88
    ScopeMan()
    : mGlobalScope("GlobalScope", NULL, 0)
    {
    }

    // 0x828BD670
    GlobalScope &GetGlobalScope()
    {
        return mGlobalScope;
    }

    /**
      \brief Connects the material system: the effect factory every material system scope creates effects with,
             and the material manager's class resolver (the attribulator's) and global scope.
    */
    // 0x82BE92E0
    void Init()
    {
        cMaterialSystemScope::SetEffectFactory(&mEffectFactory);
        mMaterialManager.SetMaterialClassResolver(&cAttribMaterialResolver::Get());
        mMaterialManager.SetGlobalScope(&mGlobalScope);
    }

    void CreateAllMaterialsFromAttribulator();

    // 0x828BD680
    cMaterialManager &GetMaterialMan()
    {
        return mMaterialManager;
    }

    void Purge();

    /**
      \brief Marks the materials dirty: the material manager starts a new pass (cMaterialManager::Begin).
    */
    // 0x828BD690
    void Dirty()
    {
        mMaterialManager.Begin();
    }

    cEffectList *CreateEffectListFromPegasusMaterial(pegasus::tRMaterial *mat);

    cEffectList *CreateEffectListFromMaterialName(const char *attrMaterialName);

    cEffectList *CreateEffectListFromEffectName(const char **effectName, int nCount);

    cInstanceScope *CreateScopeFromEffectName(const char *effectName);

    void GetAttribulatorKeyFromAttrMaterialName(const char *attrMaterialName, unsigned __int64 &classKey, unsigned __int64 &matKey);
};

#endif // RENDER_MATERIALS_SCOPEMAN_H
