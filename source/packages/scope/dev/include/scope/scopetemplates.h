// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Member templates of the scope classes: typed parameter access (cParam::Get/Set), adding typed
/// parameters to blocks and scopes and pointing a scope parameter at external data.

#ifndef SCOPE_SCOPETEMPLATES_H
#define SCOPE_SCOPETEMPLATES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scope.h"
#include "scopetypetraits.h"
#include "EASTL/algorithm.h"
#include "EASTL/hash_map.h"
#include "scopeuserinclude.h"   // Sk8::Render::ScopeUserInit
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"

// The asserts pass __LINE__: the #line directives put each one on its line in the shipped header.
// The parameters and their data are allocated in the game's scope memory category
// (Sk8::Render::ScopeUserInit::mMemCategory, "Scope").

namespace Scope {

/**
  \brief Returns one element of the parameter's data.
  \param index  Element index (below the element count).
  \return       The element; T must be the parameter's type.
*/
// 0x83775678: Get<float>
// 0x837756F0: Get<rw::math::vpu::Vector4>
// 0x83775768: Get<rw::math::vpu::Matrix44>
template <typename T>
inline const T &cParam::Get(int index) const
{
#line 19
    XCORE_ASSERT(index < (int)mNumElements);
    XCORE_ASSERT_MSG(mTypeID == cScopeTypeTraits<T>::mTypeID, "scope type differ from the given type");
    return static_cast<const T *>(mData)[index];
}

/**
  \brief Points the parameter at external data (the parameter must not own its data); it is no
         longer virtual.
  \param reference  The data; T must be the parameter's type.
*/
// 0x828CA070: Set<rw::math::vpu::Vector4>
// 0x82DF5B90: Set<renderengine::Texture *>
template <typename T>
inline void cParam::Set(const T *reference)
{
#line 62
    XCORE_ASSERT_MSG((mFlags & eParamAlloc) == 0, "the scope own this data !!, use set by value instead");
    XCORE_ASSERT_MSG(mTypeID == cScopeTypeTraits<T>::mTypeID, "scope type differ from the given type");
    mData = const_cast<T *>(reference);
    mFlags &= ~eParamVirtual;
}

/**
  \brief Adds a parameter of type T to a block of the scope (the block is added when missing). A
         parameter that the block already has is returned as it is; one that a block of the parent
         scope has with data is shared (the parent's handle takes the caller's constant count).
  \param pBlockName     Name of the block.
  \param pParmName      Name of the parameter.
  \param DataPtr        Data of the parameter, or NULL.
  \param progVarHandle  Shader constant handle of the parameter.
  \param uCount         Number of elements.
  \param ParamFlags     ParamFlags of the parameter.
  \return               The parameter.
*/
// 0x82C18EC0: AddParam<rw::math::vpu::Vector4>
// 0x83960738: AddParam<renderengine::Texture *>
// 0x839608E0: AddParam<int>
// 0x83960A88: AddParam<bool>
template <typename T>
inline cParam *cScope::AddParam(const Util::PooledString &pBlockName, const Util::PooledString &pParmName, void *DataPtr, renderengine::ProgramVariableHandle &progVarHandle, unsigned int uCount, unsigned int ParamFlags)
{
    cParamBlock *pParamBlock = FindBlockByName(pBlockName);
    if (pParamBlock == NULL)
    {
        pParamBlock = AddBlock(pBlockName, 0, 0);
#line 82
        XCORE_ASSERT(pParamBlock!=0);
    }

    cParam *pParam = pParamBlock->FindParm(pParmName);
    if (pParam != NULL)
        return pParam;

    if (mParent != NULL)
    {
        for (int blockIndex = 0; blockIndex < mParent->GetNumBlocks(); ++blockIndex)
        {
            cParamBlock *pParentBlock = mParent->GetBlockByIndex(blockIndex);
            cParam *pParentParam;
            renderengine::ProgramVariableHandle parentHandle;
            int paramIndex = pParentBlock->FindParmAndParmHandle(pParmName, &pParentParam, parentHandle);
            if (pParentParam != NULL && pParentParam->GetDataPointer() != NULL)
            {
                if (parentHandle.GetNumConstants() != progVarHandle.GetNumConstants())
                {
                    parentHandle.SetNumConstants(progVarHandle.GetNumConstants());
                    pParentBlock->SetVariableHandle(paramIndex, parentHandle);
                }

                pParamBlock->AddParm(pParentParam, progVarHandle);
                return pParentParam;
            }
        }
    }

    return pParamBlock->AddParam<T>(pParmName, DataPtr, progVarHandle, uCount, ParamFlags);
}

/**
  \brief Points a parameter of the scope at external data; does nothing when the scope has no such
         parameter.
  \param pBlockName   Name of the block.
  \param pParmName    Name of the parameter.
  \param Reference    The data (not NULL); T must be the parameter's type.
  \param numElements  Number of elements to use (at most the parameter's constant count), 0 to keep
                      the parameter's count.
*/
// 0x828D3CF0: SetParamPointer<rw::math::vpu::Vector4>
// 0x82DFC9A0: SetParamPointer<renderengine::Texture *>
template <typename T>
inline void cScope::SetParamPointer(const Util::PooledString &pBlockName, const Util::PooledString &pParmName, const T *Reference, unsigned int numElements)
{
#line 134
    XCORE_ASSERT_MSG(Reference != NULL, "SetParamPointer with a NULL ptr!");

    cParam *param = NULL;
    renderengine::ProgramVariableHandle progVarHandle;
    cParamBlock *pParamBlock = FindBlockByName(pBlockName);
    if (pParamBlock != NULL)
        pParamBlock->FindParmAndParmHandle(pParmName, &param, progVarHandle);

    if (param != NULL)
    {
        if (numElements != 0)
            param->SetNumElement(eastl::min_alt(numElements, progVarHandle.GetNumConstants()));
        param->Set(Reference);
    }
}

/**
  \brief Adds a new parameter of type T to the block (it must not exist yet). Parameters of a virtual
         block are virtual; an allocated, non-virtual parameter without data gets an array of uCount
         elements in the scope memory category.
  \param pParmName      Name of the parameter.
  \param DataPtr        Data of the parameter, or NULL.
  \param progVarHandle  Shader constant handle of the parameter.
  \param uCount         Number of elements.
  \param ParamFlags     ParamFlags of the parameter.
  \return               The new parameter.
*/
// 0x82C18670: AddParam<rw::math::vpu::Vector4>
// 0x83960210: AddParam<renderengine::Texture *>
// 0x839603C8: AddParam<int>
// 0x83960580: AddParam<bool>
template <typename T>
inline cParam *cParamBlock::AddParam(const Util::PooledString &pParmName, void *DataPtr, renderengine::ProgramVariableHandle &progVarHandle, unsigned int uCount, unsigned int ParamFlags)
{
#line 159
    XCORE_ASSERT_MSG(FindParm(pParmName) == NULL, "Param already exist");

    if ((mFlags & eBlockVirtual) != 0)
        ParamFlags |= eParamVirtual;

    if (DataPtr == NULL && (ParamFlags & eParamAlloc) != 0 && (ParamFlags & eParamVirtual) == 0)
        DataPtr = new (Sk8::Render::ScopeUserInit::mMemCategory, "Scope Param", EA::Allocator::MEM_PERM, cScopeTypeTraits<T>::mAlignment, 0) char[cScopeTypeTraits<T>::mSize * uCount];

    cParam *pParam = new (Sk8::Render::ScopeUserInit::mMemCategory, "cParam", EA::Allocator::MEM_PERM) cParam(pParmName, cScopeTypeTraits<T>::mTypeID, uCount, DataPtr, ParamFlags);
    mParamNameMap[pParam->GetName()] = mParamList.size();
    mParamList.push_back(pParam);
    mProgVarHandleList.push_back(progVarHandle);
    return pParam;
}

} // namespace Scope

#endif // SCOPE_SCOPETEMPLATES_H
