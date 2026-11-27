// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cRECEffectResolver: binds a material system scope to a receffects effect (its shader parameters,
/// technique and dispatch); cRecEffectFactory creates the resolvers.

#ifndef RECEFFECTMATERIALRESOLVER_RECEFFECTRESOLVER_H
#define RECEFFECTMATERIALRESOLVER_RECEFFECTRESOLVER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/StringPool.h"
#include "scope/stringtable.h"
#include "scopeuserinclude.h"   // Sk8::Render::ScopeUserInit: the game's scope memory category

class cEffectHandle;
class EffectMan;

namespace Scope {

class cScope;

} // namespace Scope

namespace renderengine {

class ProgramBuffer;

} // namespace renderengine

/// Names of the vertex and pixel shader parameter blocks of the scopes ("VertexParam", "PixelParam").
extern const Util::PooledString gVertexParam;
extern const Util::PooledString gPixelParam;

/// Effect resolver of a material system scope: looks its receffects effect up by name in the EffectMan,
/// adds the effect's vertex and pixel shader parameters to the scope, refixes their handles, sets the
/// technique and dispatches the effect's states and shader parameters.
class cRECEffectResolver
{
public:
    enum
    {
        kMaxEffectNameLength = 128,
    };

private:
    cEffectHandle *mEffectHandle;
    char mEffectName[128];
    static cStringTable<1024> mForceAllocateParamNames;
    static EffectMan *mEffectMan;
    static int m_SortKey;

public:
    cRECEffectResolver(const char *effectName);

    virtual ~cRECEffectResolver();

    // 0x82EDDDB8
    static void SetEffectMan(EffectMan *effectMan)
    {
        cRECEffectResolver::mEffectMan = effectMan;
    }

    // 0x8395F750
    virtual char *GetOptimizationBuffer(Scope::cScope *scope)
    {
        return NULL;
    }

    // 0x8395F758
    virtual void FreeOptimizationBuffer(Scope::cScope *scope, char *optimizationBuffer)
    {
    }

    // 0x8395F760
    virtual int GetSortKey()
    {
        return cRECEffectResolver::m_SortKey;
    }

    virtual void AddEffectParamsToScope(Scope::cScope *scope);

    void AddShaderParamsToScope(Scope::cScope *scope, renderengine::ProgramBuffer *pb, const Util::PooledString &blockName);

    virtual void RefixEffectParamHandlesToScope(Scope::cScope *scope);

    virtual void ReloadEffect(Scope::cScope *scope);

    void RefixShaderParamHandlesToScope(Scope::cScope *scope, renderengine::ProgramBuffer *pb, const Util::PooledString &blockName);

    void SetTechnique(const char *tech_name);

    const char *GetEffectName() const;

    virtual void DispatchEffect(Scope::cScope *scope, Scope::cScope *globalScope, char *optimizationBuffer, bool dispatchStates);

    void DispatchShaderParams(Scope::cScope *scope, Scope::cScope *globalScope, renderengine::ProgramBuffer *pb, const Util::PooledString blockID);

    static void PrintDispatchMetrics();

    // 0x82EDDDC8
    cEffectHandle *GetEffectHandle()
    {
        return mEffectHandle;
    }

    static void ForceParamToBeAllocated(const char *paramName);
};

/// Creates and destroys the effect resolvers of the material system scopes (in the "Scope" memory
/// category).
class cRecEffectFactory
{
public:
    cRECEffectResolver *CreateEffectHandle(const char *effectName);

    // 0x8392DC30
    void DestroyEffectHandle(cRECEffectResolver *resolver)
    {
        delete resolver;
    }
};

/**
  \brief Creates the effect resolver of an effect.
  \param effectName  Name of the effect.
  \return            The new resolver.
*/
// 0x8392DBC0
inline cRECEffectResolver *cRecEffectFactory::CreateEffectHandle(const char *effectName)
{
    return new (Sk8::Render::ScopeUserInit::mMemCategory, "cRecEffectResolver", EA::Allocator::MEM_PERM) cRECEffectResolver(effectName);
}

#endif // RECEFFECTMATERIALRESOLVER_RECEFFECTRESOLVER_H
