// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cRECEffectResolver: adds the shader parameters of a receffects effect to a material system scope and
/// dispatches the effect's states and the scope's parameter values.

#include "receffectmaterialresolver/receffectresolver.h"
#include "receffects/effectman.h"
#include "receffects/stateshadow.h"
#include "renderengine/device.h"
#include "renderengine/programbuffer.h"
#include "renderengine/texture.h"
#include "scope/scope.h"
#include "scope/scopetemplates.h"

#include <stdio.h>
#include <string.h>
#if defined(SK8_PC)
#include <stdlib.h>
#include <xmmintrin.h>
#endif

EffectMan *cRECEffectResolver::mEffectMan;
int cRECEffectResolver::m_SortKey;
extern const Util::PooledString gVertexParam("VertexParam");
extern const Util::PooledString gPixelParam("PixelParam");
cStringTable<1024> cRECEffectResolver::mForceAllocateParamNames;

/**
  \brief Looks the effect up in the effect manager (which loads it on first use) and counts the
         resolver in the sort key.
  \param effectName  Name of the effect (shorter than kMaxEffectNameLength).
*/
// 0x8395F670
cRECEffectResolver::cRECEffectResolver(const char *effectName)
{
#line 32
    XCORE_ASSERT(strlen(effectName) < kMaxEffectNameLength);
    strcpy(mEffectName, effectName);
    XCORE_ASSERT(mEffectMan);
    mEffectHandle = mEffectMan->UseEffect(mEffectName);
    ++m_SortKey;
}

/**
  \brief Releases the resolver's use of the effect.
*/
// 0x8395F770
cRECEffectResolver::~cRECEffectResolver()
{
#line 42
    XCORE_ASSERT(mEffectMan);
    mEffectMan->StopUsingEffect(mEffectName);
}

/**
  \brief Adds the vertex and pixel shader parameters of every pass of every technique of the effect
         to the scope, in the gVertexParam and gPixelParam blocks.
  \param scope  The scope.
*/
// 0x83960E30
void cRECEffectResolver::AddEffectParamsToScope(Scope::cScope *scope)
{
    unsigned int techniqueCount = mEffectHandle->GetTechniqueCount();
    for (unsigned int techniqueIndex = 0; techniqueIndex < techniqueCount; ++techniqueIndex)
    {
        cEffectHandle::Technique *technique = mEffectHandle->GetTechniqueByIndex(techniqueIndex);
        for (int passIndex = 0; passIndex < technique->GetPassCount(); ++passIndex)
        {
            AddShaderParamsToScope(scope, technique->GetPass(passIndex)->mVertexShaderHandle->GetProgramBuffer(), gVertexParam);
            AddShaderParamsToScope(scope, technique->GetPass(passIndex)->mPixelShaderHandle->GetProgramBuffer(), gPixelParam);
        }
    }
}

/**
  \brief Adds a parameter to a block of the scope for each state (shader constant) of a program: bool,
         int, float4 vector or texture, by the state's data type, bound to the state's handle. States
         named by ForceParamToBeAllocated get data allocated by the scope.
  \param scope      The scope.
  \param pb         The program.
  \param blockName  Name of the block (gVertexParam or gPixelParam).
*/
// 0x83960C30
void cRECEffectResolver::AddShaderParamsToScope(Scope::cScope *scope, renderengine::ProgramBuffer *pb, const Util::PooledString &blockName)
{
    unsigned int stateCount = pb->GetNumStates();
    for (unsigned int stateIndex = 0; stateIndex < stateCount; ++stateIndex)
    {
        Scope::cParam *param = NULL;
        const char *stateName = pb->GetStateNameByIndex(stateIndex);
        renderengine::ProgramVariableHandle psh;
        pb->GetVariableHandleByName(stateName, psh);
        if (psh.GetNumConstants() == 0 && psh.GetDataType() != renderengine::ProgramVariableHandle::DATATYPE_SAMPLER)
            printf("WARNING ----- No constant %s\n", stateName);

        unsigned int numConstants = psh.GetNumConstants();
        unsigned int paramFlags = 0;
        if (mForceAllocateParamNames.FindString(stateName) != NULL)
            paramFlags = Scope::eParamAlloc;
        switch (psh.GetDataType())
        {
        case renderengine::ProgramVariableHandle::DATATYPE_FLOAT:
        {
            Util::PooledString paramName(stateName);
            param = scope->AddParam<rw::math::vpu::Vector4>(blockName, paramName, NULL, psh, numConstants, paramFlags);
            break;
        }

        case renderengine::ProgramVariableHandle::DATATYPE_SAMPLER:
        {
            Util::PooledString paramName(stateName);
            param = scope->AddParam<renderengine::Texture *>(blockName, paramName, NULL, psh, numConstants, paramFlags);
            break;
        }

        case renderengine::ProgramVariableHandle::DATATYPE_NA:
#line 101
            XCORE_ASSERT(0);
            break;

        case renderengine::ProgramVariableHandle::DATATYPE_INT:
        {
            Util::PooledString paramName(stateName);
            param = scope->AddParam<int>(blockName, paramName, NULL, psh, numConstants, paramFlags);
            break;
        }

        case renderengine::ProgramVariableHandle::DATATYPE_BOOL:
        {
            Util::PooledString paramName(stateName);
            param = scope->AddParam<bool>(blockName, paramName, NULL, psh, numConstants, paramFlags);
            break;
        }

        default:
            break;
        }

        // DATATYPE_NA and unknown types add no parameter, yet param (NULL) is written to all the same.
        param->SetVariableHandle(psh);
        param->SetHandle(psh.GetConstantIndex());
    }
}

/**
  \brief Reloads the effect.
  \param scope  Not used.
*/
// 0x8395F7E0
void cRECEffectResolver::ReloadEffect(Scope::cScope *scope)
{
#line 124
    XCORE_ASSERT(mEffectHandle);
    mEffectMan->ReloadEffect(mEffectName);
}

/**
  \brief Rebinds the scope's shader parameters to the constants of the current pass's vertex and pixel
         programs (after the effect was reloaded or the pass changed).
  \param scope  The scope.
*/
// 0x8395FDC0
void cRECEffectResolver::RefixEffectParamHandlesToScope(Scope::cScope *scope)
{
    RefixShaderParamHandlesToScope(scope, mEffectHandle->GetVertexShaderHandle().GetProgramBuffer(), gVertexParam);
    RefixShaderParamHandlesToScope(scope, mEffectHandle->GetPixelShaderHandle().GetProgramBuffer(), gPixelParam);
}

/**
  \brief Rebinds the non-virtual parameters of a block of the scope to the program's constants of the
         same names; a parameter the program has no constant for gets the handle -1.
  \param scope      The scope.
  \param pb         The program.
  \param blockName  Name of the block (gVertexParam or gPixelParam).
*/
// 0x8395FBB0
void cRECEffectResolver::RefixShaderParamHandlesToScope(Scope::cScope *scope, renderengine::ProgramBuffer *pb, const Util::PooledString &blockName)
{
    Scope::cParamBlock *block = scope->FindBlockByName(blockName);
    if (block == NULL)
        return;

    for (int paramIndex = 0; paramIndex < block->GetNumParams(); ++paramIndex)
    {
        Scope::cParam *param = block->GetParamByIndex(paramIndex);
        if (param->IsVirtual())
            continue;

        renderengine::ProgramVariableHandle pvh;
        pb->GetVariableHandleByName(param->GetName().c_str(), pvh);
        if (pvh.GetNumConstants() == 0)
        {
            param->SetHandle(-1);
        }
        else
        {
            param->SetHandle(pvh.GetConstantIndex());
            param->SetVariableHandle(pvh);
            block->SetVariableHandle(paramIndex, pvh);
        }
    }
}

/**
  \brief Dispatches the effect: its states (when asked), then the scope's vertex and pixel shader
         parameters for the current pass.
  \param scope               The scope.
  \param globalScope         Not used.
  \param optimizationBuffer  Not used.
  \param dispatchStates      Whether to dispatch the effect's states.
*/
// 0x83960068
void cRECEffectResolver::DispatchEffect(Scope::cScope *scope, Scope::cScope *globalScope, char *optimizationBuffer, bool dispatchStates)
{
    static Util::PooledString scopeVertexParamID = gVertexParam;
    static Util::PooledString scopePixelParamID = gPixelParam;

    if (dispatchStates)
        mEffectHandle->Dispatch();

    DispatchShaderParams(scope, globalScope, mEffectHandle->GetVertexShaderHandle().GetProgramBuffer(), scopeVertexParamID);
    DispatchShaderParams(scope, globalScope, mEffectHandle->GetPixelShaderHandle().GetProgramBuffer(), scopePixelParamID);
}

/**
  \brief Writes the values of a block of the scope to the device: float4 vectors as shader constants,
         textures and sampler states through the state shadow. Virtual parameters and parameters
         without a constant are skipped; a parameter without data ends the dispatch of the block.
  \param scope        The scope.
  \param globalScope  Not used.
  \param pb           Not used (the block's handles were taken from it).
  \param blockID      Name of the block.
*/
// 0x8395FE98
void cRECEffectResolver::DispatchShaderParams(Scope::cScope *scope, Scope::cScope *globalScope, renderengine::ProgramBuffer *pb, const Util::PooledString blockID)
{
    Scope::cParamBlock *block = scope->FindBlock(blockID);
    if (block == NULL)
        return;

    unsigned int paramCount = block->GetNumParams();
#if defined(SK8_PC)
    // PC only, nothing dispatched changes: the parameters and their data are scattered over the heap and
    // the loop below waited on each in turn; touching them all first lets the misses overlap.
    // SK8_PARAM_PREFETCH=0: off (A/B).
    static const bool prefetch = getenv("SK8_PARAM_PREFETCH") == NULL || atoi(getenv("SK8_PARAM_PREFETCH")) != 0;
    if (prefetch)
    {
        for (unsigned int paramIndex = 0; paramIndex < paramCount; ++paramIndex)
            _mm_prefetch(reinterpret_cast<const char *>(block->GetParamByIndex(paramIndex)), _MM_HINT_T0);
        for (unsigned int paramIndex = 0; paramIndex < paramCount; ++paramIndex)
            _mm_prefetch(reinterpret_cast<const char *>(block->GetParamByIndex(paramIndex)->GetDataPointer()), _MM_HINT_T0);
    }
#endif
    for (unsigned int paramIndex = 0; paramIndex < paramCount; ++paramIndex)
    {
        Scope::cParam *param = block->GetParamByIndex(paramIndex);
        if (param->IsVirtual())
            continue;

        int handle = param->GetHandle();
        if (handle == -1)
            continue;

        if (param->GetDataPointer() == NULL)
            return;

        switch (param->GetType())
        {
        case Scope::eVECTOR4:
        {
            renderengine::FloatShaderStateIterator shaderStateIterator;
            renderengine::Device::BeginShaderStates(block->GetVariableHandle(paramIndex), shaderStateIterator);
            shaderStateIterator.Write((const rw::math::vpu::Vector4 *)param->GetDataPointer(), param->GetNumElement());
            renderengine::Device::EndShaderStates(shaderStateIterator);
            break;
        }

        case Scope::eTEXTURE:
            StateShadow::SetState((renderengine::Texture *)param->GetDataPointer(), handle);
            break;

        case Scope::eSAMPLER:
            StateShadow::SetState((renderengine::SamplerState *)param->GetDataPointer(), handle);
            break;

        default:
#line 249
            XCORE_ASSERT_MSG(false, "Unsupported Scope Type");
            break;
        }
    }
}

/**
  \brief Selects a technique of the effect.
  \param tech_name  Name of the technique.
*/
// 0x8395F840
void cRECEffectResolver::SetTechnique(const char *tech_name)
{
    mEffectHandle->SetTechnique(tech_name);
}

/**
  \brief Makes AddShaderParamsToScope allocate data for the parameters of this name from then on.
  \param paramName  Name of the parameter (NULL is ignored).
*/
// 0x8395FE38
void cRECEffectResolver::ForceParamToBeAllocated(const char *paramName)
{
    mForceAllocateParamNames.ResolveString(paramName);
}

/**
  \brief Prints the dispatch metrics (compiled out: does nothing).
*/
// 0x8395F848
void cRECEffectResolver::PrintDispatchMetrics()
{
}

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The module compiled one source, packages\receffectmaterialresolver\dev\source\receffectresolver.cpp,
// and the PDB attributes no named function to this file, only compiler output of that source: the
// vector deleting destructor of cRECEffectResolver (0x8395FA60) and the atexit destructors of
// cRECEffectResolver::mForceAllocateParamNames, gVertexParam, gPixelParam and the static
// scopePixelParam and scopeVertexParam of cRECEffectResolver::DispatchEffect (0x843350D0-0x84335120).
