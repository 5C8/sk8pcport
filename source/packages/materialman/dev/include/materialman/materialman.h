// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The material system: effect, material and instance scopes (parameter scopes that dispatch an effect
/// through its effect resolver) and cMaterialManager, which creates, finds and dispatches them.

#ifndef MATERIALMAN_MATERIALMAN_H
#define MATERIALMAN_MATERIALMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "materialkey.h"
#include "xcore/containers/xfixed_hash_map.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "receffectmaterialresolver/receffectresolver.h"
#include "receffects/effectman.h"
#include "scope/scope.h"
#include "scopeuserinclude.h"
#include "EASTL/vector.h"
#include "xcore/impl/assert.h"

#include <string.h>

class cEffectScope;
class cMaterialScope;
class cInstanceScope;
class cMaterialManager;

/// Key of cMaterialManager's material scope map: the material key with the hash of the effect's name.
class cMaterialScopeHash
{
    cMaterialKey materialKey;
    unsigned int mEffectHash;

public:
    // 0x8392EB78
    cMaterialScopeHash(unsigned int nh, cMaterialKey key)
    {
        mEffectHash = nh;
        materialKey = key;
    }

    cMaterialScopeHash();

    // 0x8392DC60
    ~cMaterialScopeHash()
    {
    }

    /**
      \brief Equality for the material scope map: same key words and same effect.
      \param rhs  The other hash key.
      \return     True when both match.
    */
    // 0x8392DC88
    bool operator==(const cMaterialScopeHash &rhs) const
    {
        return materialKey == rhs.materialKey && mEffectHash == rhs.mEffectHash;
    }

    /**
      \brief Hash value for the material scope map.
      \return  The second key word shifted up 32 bits, plus the effect hash.
    */
    // 0x8392DC70
    unsigned __int64 hash_value()
    {
        return (materialKey[1] << 32) + mEffectHash;
    }
};

/// Hash function of cMaterialManager's material scope map (cMaterialScopeHash::hash_value).
struct tMaterialScopeHash_hash
{
    // 0x8392DCF0
    unsigned __int64 operator()(cMaterialScopeHash val) const
    {
        return val.hash_value();
    }
};

/// Base of the material system's scopes: a parameter scope bound to the effect resolver that adds,
/// rebinds and dispatches the parameters of its effect. Every live one is listed in sScopes.
class cMaterialSystemScope : public Scope::cScope
{
protected:
    unsigned int mChangeID;
    cRECEffectResolver *mEffectResolver;
    char *mOptimizationBuffer;
    bool mEffectResolverOwner;
    unsigned int m_LocalSortKey;
    static cRecEffectFactory *mEffectFactory;
    static eastl::vector<cMaterialSystemScope *,eastl::allocator> sScopes;

public:
    /**
      \brief Creates the scope of an effect, with its own effect resolver (from mEffectFactory).
      \param effectName  Name of the effect, also the scope's name.
      \param parent      The parent scope.
      \param scopeFlags  Scope::ScopeFlags.
    */
    // 0x83930F18
    cMaterialSystemScope(const char *effectName, Scope::cScope *parent, unsigned int scopeFlags)
    : Scope::cScope(effectName, parent, scopeFlags),
      mChangeID(0),
      mOptimizationBuffer(NULL)
#line 57
    {
        XCORE_ASSERT(mEffectFactory);
        mEffectResolver = mEffectFactory->CreateEffectHandle(effectName);
        mEffectResolverOwner = true;
        sScopes.push_back(this);
    }

    /**
      \brief Creates an unnamed child scope that uses its parent's effect resolver.
      \param parent      The parent scope.
      \param scopeFlags  Scope::ScopeFlags.
    */
    // 0x83931030
    cMaterialSystemScope(cMaterialSystemScope *parent, unsigned int scopeFlags)
    : Scope::cScope(Util::PooledString(NULL, 0), parent, scopeFlags),
      mChangeID(0),
      mOptimizationBuffer(NULL)
    {
        mEffectResolver = parent->mEffectResolver;
        mEffectResolverOwner = false;
        sScopes.push_back(this);
    }

    /// Frees the optimization buffer and an owned effect resolver, and leaves sScopes.
    // 0x839303A0
    ~cMaterialSystemScope()
    {
        if (mOptimizationBuffer != NULL)
            mEffectResolver->FreeOptimizationBuffer(this, mOptimizationBuffer);
        if (mEffectResolverOwner)
            mEffectFactory->DestroyEffectHandle(mEffectResolver);

        for (eastl::vector<cMaterialSystemScope *,eastl::allocator>::iterator it = sScopes.begin(); it != sScopes.end(); ++it)
        {
            if (*it == this)
            {
                sScopes.erase(it);
                break;
            }
        }
    }

    // 0x8392DD10
    void ReloadEffect()
    {
        mEffectResolver->ReloadEffect(this);
    }

    long GetSortKey();

    int SyncChangeID(unsigned int &ChangeID);

    // 0x82BE92A0
    static void SetEffectFactory(cRecEffectFactory *factory)
    {
        mEffectFactory = factory;
    }

    // 0x82EDDF30
    void RefixEffectParamHandlesToScope()
    {
        mEffectResolver->RefixEffectParamHandlesToScope(this);
    }

    // 0x82EDDF50
    cRECEffectResolver *GetEffectResolver()
    {
        return mEffectResolver;
    }

    /// Rebinds the effect parameter handles of every live material system scope.
    // 0x82EF28D8
    static void RebindAllScopes()
    {
        for (eastl::vector<cMaterialSystemScope *,eastl::allocator>::iterator it = sScopes.begin(); it != sScopes.end(); ++it)
            (*it)->RefixEffectParamHandlesToScope();
    }

protected:
    // 0x8392DD28
    void AddEffectParamsToScope()
#line 112
    {
        XCORE_ASSERT(mEffectResolver);
        mEffectResolver->AddEffectParamsToScope(this);
    }

public:
    /**
      \brief Dispatches the effect's parameters (and render states) from this scope.
      \param globalScope     The global parameter scope.
      \param dispatchStates  Whether to dispatch the render states too.
    */
    // 0x82EDDF60
    void DispatchEffect(Scope::cScope *globalScope, bool dispatchStates)
    {
        mEffectResolver->DispatchEffect(this, globalScope, mOptimizationBuffer, dispatchStates);
    }

protected:
    // 0x8392DD90
    void GetOptimizationBuffer()
    {
        mOptimizationBuffer = mEffectResolver->GetOptimizationBuffer(this);
    }
};

/// Scope of one effect, the root of its material and instance scopes (cMaterialManager keeps one per
/// effect name).
class cEffectScope : public cMaterialSystemScope
{
    friend class cMaterialManager; // releases its instances (cScope::ReleaseInstance is protected)

    long mDrawOrderGUID;
    static unsigned int m_EffectSortKey;

public:
    cEffectScope(const char *effectName, Scope::cScope *ParentScope);

    ~cEffectScope();

    void Sync();

    void SetTechnique(const char *tech_name);

    void SetPass(int passId);

    cEffectHandle::Technique &GetCurrentTechnique();

    // 0x82EDDF98
    void SetDrawOrderGUID(int drawOrderGUID)
    {
        mDrawOrderGUID = drawOrderGUID;
    }

    // 0x82EDDFA8
    int GetDrawOrderGUID()
    {
        return mDrawOrderGUID;
    }

    // 0x82EDDFB8
    unsigned int GetEffectSortKey()
    {
        return m_LocalSortKey;
    }
};

/// Scope of one material class of an effect, a virtual child of the effect scope (cMaterialManager
/// keeps one per effect and material key).
class cMaterialScope : public cMaterialSystemScope
{
    friend class cMaterialManager; // creates them (the constructor and destructor are private)

    cMaterialKey mMaterialKey;
    static unsigned int m_MaterialSortKey;

public:
    // 0x82DEFA90
    cEffectScope *GetEffectScope()
    {
        return static_cast<cEffectScope *>(mParent);
    }

    cMaterialKey &GetKey();

private:
    /**
      \brief Creates the material scope of a key under an effect scope; each one gets the next
             material sort key.
      \param effectScope  The effect's scope.
      \param MaterialKey  The material key.
    */
    // 0x83931110
    cMaterialScope(cEffectScope *effectScope, cMaterialKey &MaterialKey)
    : cMaterialSystemScope(effectScope, Scope::eScopeVirtual),
      mMaterialKey(MaterialKey)
    {
        m_LocalSortKey = ++m_MaterialSortKey;
    }

    // 0x83930498
    ~cMaterialScope()
    {
    }

public:
    void Sync();

    // 0x82EDDFC8
    unsigned int GetMaterialSortKey()
    {
        return m_LocalSortKey;
    }
};

/// Scope of one drawn instance of a material: the leaf under its material scope, with the sort key
/// that orders the draws (sort order, effect, pass count and material, one byte each).
class cInstanceScope : public cMaterialSystemScope
{
    friend class cMaterialManager; // creates and destroys them (the constructors and destructor are private)

    int m_InstanceSortKey;

public:
    // 0x82DEFAA0
    cMaterialScope *GetMaterialScope()
    {
        return static_cast<cMaterialScope *>(mParent);
    }

    // 0x82DEFAB0
    cEffectScope *GetEffectScope()
    {
        return GetMaterialScope()->GetEffectScope();
    }

    // 0x82E476E8
    int GetInstanceSortKey()
    {
        return m_InstanceSortKey;
    }

    void PackInstanceSortKey(int iSortOrder, int iEffectSortKey, int iEffectPassCount, int iMaterialSortKey);

    /**
      \brief Splits the sort key into its four bytes, the highest first.
      \param iSortOrder        Receives bits 24-31.
      \param iEffectSortKey    Receives bits 16-23.
      \param iEffectPassCount  Receives bits 8-15.
      \param iMaterialSortKey  Receives bits 0-7.
    */
    // 0x82EDDFD8
    void UnpackInstanceSortKey(int &iSortOrder, int &iEffectSortKey, int &iEffectPassCount, int &iMaterialSortKey)
    {
        int sortKey = m_InstanceSortKey;

        iMaterialSortKey = sortKey & 0xFF;
        sortKey >>= 8;
        iEffectPassCount = sortKey & 0xFF;
        sortKey >>= 8;
        iEffectSortKey = sortKey & 0xFF;
        sortKey >>= 8;
        iSortOrder = sortKey & 0xFF;
    }

private:
    cInstanceScope(cInstanceScope *);

    /**
      \brief Creates an instance scope under a material scope and registers it as an instance of it.
      \param materialScope  The material's scope.
    */
    // 0x83931190
    cInstanceScope(cMaterialScope *materialScope)
    : cMaterialSystemScope(materialScope, 0)
    {
        materialScope->CreateInstance(this);
        m_InstanceSortKey = 0;
    }

    // 0x839304A8
    ~cInstanceScope()
    {
    }

    void Sync();
};

/// Creates the effect, material and instance scopes (hashed by effect name and by effect and material
/// key, at most kMaxEffectScopes and kMaxMaterialScopes) and dispatches them.
class cMaterialManager
{
public:
    enum eDISPATCHFLAG
    {
        DISPATCHFLAG_NOFORCE = 0,
        DISPATCHFLAG_FORCEINSTANCE = 1,
        DISPATCHFLAG_FORCE_MATERIAL_AND_INSTANCE = 2,
        DISPATCHFLAG_FORCE_EFFECT_MATERIAL_AND_INSTANCE = 3,
    };

    enum
    {
        kMaxEffectScopes = 156,
        kMaxMaterialScopes = 512,
    };

    typedef xcore::xfixed_hash_map<Util::PooledString,cEffectScope *,40,0,156,157,0,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0> tEffectScopeHash;
    typedef xcore::xfixed_hash_map<cMaterialScopeHash,cMaterialScope *,40,0,512,513,0,tMaterialScopeHash_hash,eastl::equal_to<cMaterialScopeHash>,0> tMaterialScopeHash;
private:
    xcore::xfixed_hash_map<Util::PooledString,cEffectScope *,40,0,156,157,0,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0> mEffectScopeHash;
    xcore::xfixed_hash_map<cMaterialScopeHash,cMaterialScope *,40,0,512,513,0,tMaterialScopeHash_hash,eastl::equal_to<cMaterialScopeHash>,0> mMaterialScopeHash;
    int mNumEffectScopes;
    int mNumMaterialScopes;
public:
    Scope::cScope *mGlobalScope;
private:
    cEffectScope *mLastEffectScope;
    cMaterialScope *mLastMaterialScope;
    cInstanceScope *mLastInstanceScope;
    int mLastTechniqueID;
    IMaterialResolver *mMaterialClassResolver;
    static cMaterialManager *MaterialManagerSingleton;

public:
    cMaterialManager();

    ~cMaterialManager();

    cMaterialScope *CreateMaterialScope(const char *effectName, cMaterialKey &MaterialClassKey);

    cEffectScope *CreateEffect(const char *effectName);

    cInstanceScope *Create(const char *effectName);

    cInstanceScope *Create(const char *effectName, cMaterialKey &MaterialClassKey);

    static void PrintMaterialManagerMetrics();

    void Dispatch(cInstanceScope *instanceScope, cMaterialManager::eDISPATCHFLAG force);

    void Begin();

    void End();

    void Sync(const char *effectName);

    void Destroy(cInstanceScope *instanceScope);

    void DestroyScopeFromEffectName(const char *effectName, cInstanceScope *instanceScope);

    // 0x82BE92B0
    void SetGlobalScope(Scope::cScope *GlobalScope)
    {
        mGlobalScope = GlobalScope;
    }

    // 0x82BE92C0
    void SetMaterialClassResolver(IMaterialResolver *MaterialResolver)
    {
        mMaterialClassResolver = MaterialResolver;
    }

    // 0x82BE92D0
    void SetEffectFactory(cRecEffectFactory *factory)
    {
        cMaterialSystemScope::SetEffectFactory(factory);
    }

    static void Init();

    static void Deinit();

    static cMaterialManager &Get();

    void PurgeEffectScopes();

    void PurgeMaterialScopes();

private:
    /// Forgets the last dispatched scopes and technique, so that the next dispatch sends everything.
    // 0x8392DE00
    void Reset()
    {
        mLastMaterialScope = NULL;
        mLastEffectScope = NULL;
        mLastInstanceScope = NULL;
        mLastTechniqueID = -1;
    }

    cEffectScope *FindEffectScope(Util::PooledString effectName);

    cEffectScope *GetEffectScope(const char *effectName);

    cMaterialScope *FindMaterialScope(cEffectScope *effectScope, cMaterialKey &MaterialClassKey);

    cMaterialScope *GetMaterialScope(cEffectScope *effectScope, cMaterialKey &MaterialClassKey);
};

#include "materialman.inl" // every module that includes this header has the .inl too (PDB)

#endif // MATERIALMAN_MATERIALMAN_H
