// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMaterialManager: creates, finds, dispatches and destroys the effect, material and instance scopes;
/// the out-of-line members of cEffectScope and cInstanceScope.

#include "materialman/materialkey.h"
#include "materialman/materialman.h"
#include "receffects/effectman.h"
#include "scope/scope.h"

// Defined in this order: the binary's .bss holds them so (0x84605FC8 to 0x84605FD4).
cRecEffectFactory *cMaterialSystemScope::mEffectFactory;
cMaterialManager *cMaterialManager::MaterialManagerSingleton;
unsigned int cMaterialScope::m_MaterialSortKey;
unsigned int cEffectScope::m_EffectSortKey;
eastl::vector<cMaterialSystemScope *,eastl::allocator> cMaterialSystemScope::sScopes;

/// Creates the material manager singleton.
// 0x83931C70
void cMaterialManager::Init()
{
#line 23
    XCORE_ASSERT(MaterialManagerSingleton == 0);
    MaterialManagerSingleton = new (Sk8::Render::ScopeUserInit::mMemCategory, "cMaterialManager", EA::Allocator::MEM_PERM) cMaterialManager();
}

/// Deletes the material manager singleton.
// 0x83931D00
void cMaterialManager::Deinit()
{
    delete MaterialManagerSingleton;
}

/// Creates an empty manager: no scopes, no global scope, no material class resolver.
// 0x83931C08
cMaterialManager::cMaterialManager()
: mNumEffectScopes(0),
  mNumMaterialScopes(0),
  mGlobalScope(NULL),
  mLastEffectScope(NULL),
  mLastMaterialScope(NULL),
  mLastInstanceScope(NULL),
  mMaterialClassResolver(NULL)
{
}

/// Destroys the manager; every scope must have been purged before.
// 0x83931B30
cMaterialManager::~cMaterialManager()
{
#line 52
    XCORE_ASSERT(mNumEffectScopes == 0);
    XCORE_ASSERT(mNumMaterialScopes == 0);
}

/// Deletes every effect scope and empties the effect scope map.
// 0x839311F0
void cMaterialManager::PurgeEffectScopes()
{
    for (tEffectScopeHash::iterator it = mEffectScopeHash.begin(), itEnd = mEffectScopeHash.end(); it != itEnd; ++it)
        delete it->second;

    mEffectScopeHash.clear();
    mNumEffectScopes = 0;
}

/// Deletes every material scope and empties the material scope map.
// 0x83930B50
void cMaterialManager::PurgeMaterialScopes()
{
    for (tMaterialScopeHash::iterator it = mMaterialScopeHash.begin(), itEnd = mMaterialScopeHash.end(); it != itEnd; ++it)
        delete it->second;

    mMaterialScopeHash.clear();
    mNumMaterialScopes = 0;
}

/**
  \brief The scope of an effect, created (under the global scope) and mapped by name on first use.
  \param effectName  Name of the effect.
  \return            The effect's scope.
*/
// 0x839317C8
cEffectScope *cMaterialManager::GetEffectScope(const char *effectName)
{
    cEffectScope *effectScope = FindEffectScope(effectName);
    if (effectScope == NULL)
    {
        effectScope = new (Sk8::Render::ScopeUserInit::mMemCategory, "cEffectScope", EA::Allocator::MEM_PERM) cEffectScope(effectName, mGlobalScope);
#line 104
        XCORE_ASSERT(mNumEffectScopes < kMaxEffectScopes);
        mEffectScopeHash[effectScope->GetName()] = effectScope;
        ++mNumEffectScopes;
    }

    return effectScope;
}

/**
  \brief The scope of a material class of an effect, created and mapped on first use.
  \param effectScope       The effect's scope.
  \param MaterialClassKey  The material key; a non-null key is resolved by the material class
                           resolver when the scope is created.
  \return                  The material's scope.
*/
// 0x839312B0
cMaterialScope *cMaterialManager::GetMaterialScope(cEffectScope *effectScope, cMaterialKey &MaterialClassKey)
{
    cMaterialScope *materialScope = FindMaterialScope(effectScope, MaterialClassKey);
    if (materialScope == NULL)
    {
        materialScope = new (Sk8::Render::ScopeUserInit::mMemCategory, "cMaterialScope", EA::Allocator::MEM_PERM) cMaterialScope(effectScope, MaterialClassKey);
        effectScope->CreateInstance(materialScope);

        if (!MaterialClassKey.IsNULL() && mMaterialClassResolver != NULL)
            mMaterialClassResolver->Resolve(materialScope, MaterialClassKey);

        materialScope->GetOptimizationBuffer();
#line 134
        XCORE_ASSERT(mNumMaterialScopes < kMaxMaterialScopes);
        cMaterialScopeHash hashValue(effectScope->GetName().hash_value(), MaterialClassKey);
        mMaterialScopeHash[hashValue] = materialScope;
        ++mNumMaterialScopes;
    }

    return materialScope;
}

/**
  \brief The scope of an effect (GetEffectScope).
  \param effectName  Name of the effect.
  \return            The effect's scope.
*/
// 0x83931888
cEffectScope *cMaterialManager::CreateEffect(const char *effectName)
{
    return GetEffectScope(effectName);
}

/**
  \brief The scope of a material class of an effect, both created on first use.
  \param effectName        Name of the effect.
  \param MaterialClassKey  The material key.
  \return                  The material's scope.
*/
// 0x83931890
cMaterialScope *cMaterialManager::CreateMaterialScope(const char *effectName, cMaterialKey &MaterialClassKey)
{
    cEffectScope *effectScope = GetEffectScope(effectName);
    return GetMaterialScope(effectScope, MaterialClassKey);
}

/**
  \brief Creates an instance scope of a material of an effect (the effect and material scopes are
         created on first use).
  \param effectName        Name of the effect.
  \param MaterialClassKey  The material key.
  \return                  The new instance scope.
*/
// 0x839318D8
cInstanceScope *cMaterialManager::Create(const char *effectName, cMaterialKey &MaterialClassKey)
{
    cEffectScope *effectScope = GetEffectScope(effectName);
    cMaterialScope *materialScope = GetMaterialScope(effectScope, MaterialClassKey);
    cInstanceScope *instanceScope = new (Sk8::Render::ScopeUserInit::mMemCategory, "cInstanceScope", EA::Allocator::MEM_PERM) cInstanceScope(materialScope);
    instanceScope->GetOptimizationBuffer();
    return instanceScope;
}

/**
  \brief Creates an instance scope of an effect with the null material key.
  \param effectName  Name of the effect.
  \return            The new instance scope.
*/
// 0x83931998
cInstanceScope *cMaterialManager::Create(const char *effectName)
{
#line 179
    cMaterialKey nullMaterialClassKey;
    XCORE_ASSERT(nullMaterialClassKey.IsNULL());
    return Create(effectName, nullMaterialClassKey);
}

/**
  \brief Deletes an instance scope.
  \param instanceScope  The instance scope (may be NULL).
*/
// 0x83930C20
void cMaterialManager::Destroy(cInstanceScope *instanceScope)
{
    delete instanceScope;
}

/**
  \brief Deletes an instance scope and drops a reference of the named effect scope.
  \param effectName     Name of the effect.
  \param instanceScope  The instance scope (may be NULL).
*/
// 0x83930C60
void cMaterialManager::DestroyScopeFromEffectName(const char *effectName, cInstanceScope *instanceScope)
{
    cEffectScope *effectScope = FindEffectScope(effectName);
    if (effectScope != NULL)
        effectScope->ReleaseInstance(instanceScope);

    delete instanceScope;
}

/**
  \brief Looks up an effect scope by name.
  \param effectName  Name of the effect.
  \return            The effect's scope, or NULL when there is none.
*/
// 0x83930560
cEffectScope *cMaterialManager::FindEffectScope(Util::PooledString effectName)
{
    tEffectScopeHash::iterator it = mEffectScopeHash.find(effectName);
    if (it != mEffectScopeHash.end())
        return it->second;

    return NULL;
}

/**
  \brief Looks up the scope of a material class of an effect.
  \param effectScope       The effect's scope.
  \param MaterialClassKey  The material key.
  \return                  The material's scope, or NULL when there is none.
*/
// 0x8392FF00
cMaterialScope *cMaterialManager::FindMaterialScope(cEffectScope *effectScope, cMaterialKey &MaterialClassKey)
{
    cMaterialScopeHash hashValue(effectScope->GetName().hash_value(), MaterialClassKey);
    tMaterialScopeHash::iterator it = mMaterialScopeHash.find(hashValue);
    if (it != mMaterialScopeHash.end())
        return it->second;

    return NULL;
}

/**
  \brief Dispatches an instance scope's parameters, with those of its material and effect scopes when
         they differ from the last dispatched ones (or when forced).
  \param instanceScope  The instance scope to draw with.
  \param force          Which levels to dispatch even when unchanged.
*/
// 0x8392DE80
void cMaterialManager::Dispatch(cInstanceScope *instanceScope, cMaterialManager::eDISPATCHFLAG force)
{
    if (instanceScope == mLastInstanceScope && force == DISPATCHFLAG_NOFORCE)
        return;

    cEffectScope *effectScope = instanceScope->GetEffectScope();
    if (effectScope != mLastEffectScope || force == DISPATCHFLAG_FORCE_EFFECT_MATERIAL_AND_INSTANCE)
    {
        // The effect scope also dispatches the render states.
        effectScope->DispatchEffect(mGlobalScope, true);
        mLastEffectScope = effectScope;
    }

    cMaterialScope *materialScope = instanceScope->GetMaterialScope();
    if (materialScope != mLastMaterialScope || force >= DISPATCHFLAG_FORCE_MATERIAL_AND_INSTANCE)
    {
        materialScope->Sync();
        materialScope->DispatchEffect(mGlobalScope, false);
        mLastMaterialScope = materialScope;
    }

    instanceScope->DispatchEffect(mGlobalScope, false);
    mLastInstanceScope = instanceScope;
}

/// Prints the manager's metrics: nothing in this build.
// 0x8392DF90
void cMaterialManager::PrintMaterialManagerMetrics()
{
}

/// Starts a frame: the next dispatch sends every level.
// 0x8392DF98
void cMaterialManager::Begin()
{
    Reset();
}

/// Ends a frame: nothing to do.
// 0x8392DFB8
void cMaterialManager::End()
{
}

/**
  \brief Reloads an effect and rebinds its scope's parameters.
  \param effectName  Name of the effect; nothing happens when it has no scope.
*/
// 0x839305F0
void cMaterialManager::Sync(const char *effectName)
{
    cEffectScope *effectScope = FindEffectScope(effectName);
    if (effectScope != NULL)
        effectScope->Sync();
}

/**
  \brief Creates the scope of an effect: adds the effect's parameters and takes the next effect sort
         key.
  \param effectName   Name of the effect.
  \param ParentScope  The parent scope (the manager's global scope).
*/
// 0x83931458
cEffectScope::cEffectScope(const char *effectName, Scope::cScope *ParentScope)
: cMaterialSystemScope(effectName, ParentScope, Scope::eScopeVirtual)
{
    AddEffectParamsToScope();
    GetOptimizationBuffer();
    mDrawOrderGUID = -1;
    m_LocalSortKey = ++m_EffectSortKey;
}

/// Reloads the effect, rebinds the parameters and bumps the change count (material scopes resync).
// 0x8392DFC0
void cEffectScope::Sync()
{
    ReloadEffect();
    RefixEffectParamHandlesToScope();
    ++mChangeID;
}

// 0x83930638
cEffectScope::~cEffectScope()
{
}

/**
  \brief Selects a technique of the effect and rebinds the parameters.
  \param tech_name  Name of the technique.
*/
// 0x8392E028
void cEffectScope::SetTechnique(const char *tech_name)
{
    mEffectResolver->SetTechnique(tech_name);
    RefixEffectParamHandlesToScope();
}

/**
  \brief The effect's current technique.
  \return The technique.
*/
// 0x8392E070
cEffectHandle::Technique &cEffectScope::GetCurrentTechnique()
{
    return *mEffectResolver->GetEffectHandle()->GetCurrentTechnique();
}

/**
  \brief Selects a pass of the current technique.
  \param passId  Index of the pass.
*/
// 0x8392E080
void cEffectScope::SetPass(int passId)
{
    mEffectResolver->GetEffectHandle()->SetPass(passId);
}

/**
  \brief Builds the sort key from four bytes, the highest first (UnpackInstanceSortKey splits it).
  \param iSortOrder        Bits 24-31.
  \param iEffectSortKey    Bits 16-23.
  \param iEffectPassCount  Bits 8-15.
  \param iMaterialSortKey  Bits 0-7.
*/
// 0x8392E090
void cInstanceScope::PackInstanceSortKey(int iSortOrder, int iEffectSortKey, int iEffectPassCount, int iMaterialSortKey)
{
    m_InstanceSortKey = (((((iSortOrder << 8) | (iEffectSortKey & 0xFF)) << 8) | (iEffectPassCount & 0xFF)) << 8) | (iMaterialSortKey & 0xFF);
}
