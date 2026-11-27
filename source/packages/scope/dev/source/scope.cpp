// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scope: named parameters (cParam) in named blocks (cParamBlock) of a scope (cScope), the shader constants a
/// render effect or material sets; scopes are cloned and instanced from their parent scope.

#include "scope/scope.h"
#include "scope/scopetemplates.h"
#include "scope/scopetypetraits.h"
#include "render/renderman.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/vector4.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"

#include "EASTL/algorithm.h"

#include <stdio.h>
#include <string.h>

namespace Scope {

/// Names of the ParamType values (cParam::Print); defined at the end of the file.
extern const Util::PooledString gParamTypesStringTable[13];

/// Index of a parameter in its block, or of a block in its scope, by name.
typedef xcore::xhash_map<Util::PooledString, unsigned int, 40, 0, eastl::hash<Util::PooledString>, eastl::equal_to<Util::PooledString>, 0> NameIndexMap;

/// The element sizes and alignments of the parameter types, built on first use.
// 0x837755C8
cTypeInfoTable &cTypeInfoTable::Get()
{
    static cTypeInfoTable TypeInfoTable;
    return TypeInfoTable;
}

/**
  \brief Makes a parameter.
  \param name     Name of the parameter.
  \param Type     Type of its elements.
  \param count    Number of elements.
  \param DataPtr  The elements (NULL for none yet).
  \param Flags    ParamFlags.
*/
// 0x837764C0
cParam::cParam(const Util::PooledString &name, ParamType Type, int count, void *DataPtr, int Flags)
    : mTypeID(Type),
      mFlags(Flags),
      mNumElements(count),
      mName(name),
      mHandle(0),
      mData(DataPtr)
{
}

/// Copies a parameter (sharing its data); the shader constant handle is not copied.
// 0x83776510
cParam::cParam(const cParam &param)
    : mTypeID(param.mTypeID),
      mFlags(param.mFlags),
      mNumElements(param.mNumElements),
      mName(param.mName),
      mHandle(param.mHandle),
      mData(param.mData)
{
}

/// Releases the name; the data belongs to the block.
// 0x83775C70
cParam::~cParam()
{
}

/// Prints the parameter: name, type, count, address and flags, then the values of float, vector and matrix
/// parameters.
// 0x83775C88
void cParam::Print()
{
    const char *name = mName.c_str();
    const char *typeName = gParamTypesStringTable[mTypeID].c_str();
    printf(" \t\tName = %-32s \t Type = %-10s\t\t Count = %d\t\t Address = 0x%-8x", name, typeName, mNumElements, mData);
    printf("\tFlags = ");
    if (IsVirtual())
        printf("Virtual,");
    if (IsShared())
        printf("Shared,");
    if (IsAllocated())
        printf("Alloc");
    printf("\n");

    switch (mTypeID)
    {
        case eFLOAT:
            if (mData != NULL)
            {
                for (unsigned int i = 0; i < mNumElements; ++i)
                {
                    printf("\t\t\t\t\t");
                    printf("%-10.4f", Get<float>(i));
                    printf("\t\t\t");
                }
                printf("\n");
            }
            break;

        case eVECTOR4:
            if (mData != NULL)
            {
                for (unsigned int i = 0; i < mNumElements; ++i)
                {
                    const rw::math::vpu::Vector4 &v = Get<rw::math::vpu::Vector4>(i);
                    printf("\t\t\t\t\t");
                    printf("%-10.4f \t\t\t %-10.4f  \t\t\t %-10.4f \t\t\t %-10.4f ", (float)v.GetX(), (float)v.GetY(), (float)v.GetZ(), (float)v.GetW());
                    printf("\n");
                }
                printf("\n");
            }
            break;

        case eMATRIX44:
            if (mData != NULL)
            {
                for (unsigned int i = 0; i < mNumElements; ++i)
                {
                    const rw::math::vpu::Matrix44 &m = Get<rw::math::vpu::Matrix44>(i);
                    printf("\t\t\t\t\t");
                    printf("%-10.4f \t\t\t %-10.4f  \t\t\t %-10.4f \t\t\t %-10.4f ", (float)m.xAxis.GetX(), (float)m.xAxis.GetY(), (float)m.xAxis.GetZ(), (float)m.xAxis.GetW());
                    printf("\n");
                    printf("\t\t\t\t\t");
                    printf("%-10.4f \t\t\t %-10.4f  \t\t\t %-10.4f \t\t\t %-10.4f ", (float)m.yAxis.GetX(), (float)m.yAxis.GetY(), (float)m.yAxis.GetZ(), (float)m.yAxis.GetW());
                    printf("\n");
                    printf("\t\t\t\t\t");
                    printf("%-10.4f \t\t\t %-10.4f  \t\t\t %-10.4f \t\t\t %-10.4f ", (float)m.zAxis.GetX(), (float)m.zAxis.GetY(), (float)m.zAxis.GetZ(), (float)m.zAxis.GetW());
                    printf("\n");
                    printf("\t\t\t\t\t");
                    printf("%-10.4f \t\t\t %-10.4f  \t\t\t %-10.4f \t\t\t %-10.4f ", (float)m.wAxis.GetX(), (float)m.wAxis.GetY(), (float)m.wAxis.GetZ(), (float)m.wAxis.GetW());
                    printf("\n");
                }
                printf("\n");
            }
            break;

        default:
            break;
    }
}

/**
  \brief Makes a block with room for numParams parameters (reserved lists and the buffer CopyParam builds
         copies in).
  \param BlockName  Name of the block.
  \param flags      BlockFlags.
  \param numParams  Number of parameters to reserve room for (0 for none).
*/
// 0x83777570
cParamBlock::cParamBlock(const Util::PooledString &BlockName, unsigned int flags, unsigned int numParams)
    : mName(BlockName),
      mFlags(flags),
      m_uiParams(0),
      m_uiParamsMax(numParams),
      mParamBuffer(NULL)
{
    if (numParams != 0)
    {
        mParamList.reserve(numParams);
        mProgVarHandleList.reserve(numParams);
        const unsigned int bufferSize = m_uiParamsMax * sizeof(cParam);
        mParamBuffer = reinterpret_cast<cParam *>(new (Sk8::Render::ScopeUserInit::mMemCategory, "ScopeParamList", EA::Allocator::MEM_PERM) char[bufferSize]);
        memset(mParamBuffer, 0, bufferSize);
    }
}

/// Frees the data the block owns and destroys its copied parameters (the shared ones belong to another scope).
// 0x83776FF0
cParamBlock::~cParamBlock()
{
    for (eastl::vector<cParam *>::iterator it = mParamList.begin(); it != mParamList.end(); ++it)
    {
        cParam *param = *it;
        if (!(param->mFlags & eParamShared))
        {
            // A virtual block's parameters only point at data owned elsewhere.
            if ((param->mFlags & eParamAlloc) && (~mFlags & eBlockVirtual))
            {
                if (param->mData)
                    delete[] static_cast<char *>(param->mData);
            }

            if (param->mFlags & eParamAlloc)
                (*it)->~cParam();
        }
    }

    mParamNameMap.clear();
    mParamList.clear();
    mProgVarHandleList.clear();
    if (m_uiParamsMax > 0)
        delete[] reinterpret_cast<char *>(mParamBuffer);
}

/**
  \brief Finds a parameter by name.
  \param pParmName  Name of the parameter.
  \return           The parameter, or NULL.
*/
// 0x837766A0
cParam *cParamBlock::FindParm(const Util::PooledString &pParmName)
{
    NameIndexMap::const_iterator it = mParamNameMap.find(pParmName);
    if (it != mParamNameMap.end())
        return mParamList[it->second];
    return NULL;
}

/**
  \brief Finds a parameter and its shader constant handle by name.
  \param pParmName      Name of the parameter.
  \param ppParam        Gets the parameter, or NULL.
  \param progVarHandle  Gets the parameter's handle (unchanged when there is no such parameter).
  \return               Index of the parameter, or -1.
*/
// 0x83776718
int cParamBlock::FindParmAndParmHandle(const Util::PooledString &pParmName, cParam **ppParam, renderengine::ProgramVariableHandle &progVarHandle)
{
    NameIndexMap::const_iterator it = mParamNameMap.find(pParmName);
    if (it != mParamNameMap.end())
    {
        *ppParam = mParamList[it->second];
        progVarHandle = mProgVarHandleList[it->second];
        return it->second;
    }

    *ppParam = NULL;
    return -1;
}

/**
  \brief Finds the shader constant handle of a parameter by name.
  \param pParmName      Name of the parameter.
  \param progVarHandle  Gets the parameter's handle (unchanged when there is no such parameter).
  \return               Index of the parameter, or -1.
*/
// 0x837767C8
int cParamBlock::FindParmHandle(const Util::PooledString &pParmName, renderengine::ProgramVariableHandle &progVarHandle)
{
    NameIndexMap::const_iterator it = mParamNameMap.find(pParmName);
    if (it != mParamNameMap.end())
    {
        progVarHandle = mProgVarHandleList[it->second];
        return it->second;
    }
    return -1;
}

/// Whether the block holds a parameter.
// 0x83775998
bool cParamBlock::ParamExist(cParam *param)
{
    return eastl::find(mParamList.begin(), mParamList.end(), param) != mParamList.end();
}

/**
  \brief Adds a parameter of another block (it becomes shared) with its shader constant handle.
  \param pParam         The parameter.
  \param progVarHandle  Its handle.
*/
// 0x837771A8
void cParamBlock::AddParm(cParam *pParam, renderengine::ProgramVariableHandle &progVarHandle)
{
#line 242
    XCORE_ASSERT_MSG(FindParm(pParam->GetName()) == NULL, "Param already exist");
    pParam->mFlags |= eParamShared;
    mParamNameMap[pParam->GetName()] = mParamList.size();
    mParamList.push_back(pParam);
    mProgVarHandleList.push_back(progVarHandle);
}

/**
  \brief Adds a copy of a parameter (built in the block's buffer, sharing the data) with a shader constant
         handle.
  \param paramToCopy    The parameter.
  \param progVarHandle  The handle.
  \return               The copy.
*/
// 0x837772B8
cParam *cParamBlock::CopyParam(const cParam &paramToCopy, renderengine::ProgramVariableHandle &progVarHandle)
{
#line 253
    XCORE_ASSERT_MSG(FindParm(paramToCopy.GetName()) == NULL, "Param already exist");

    // The copies live in mParamBuffer, sized when the block was made.
#line 256
    XCORE_ASSERT(m_uiParams < m_uiParamsMax);
    cParam *pParam = new (&mParamBuffer[m_uiParams]) cParam(paramToCopy);
    ++m_uiParams;

    pParam->mFlags |= eParamShared;
    mParamNameMap[pParam->GetName()] = mParamList.size();
    mParamList.push_back(pParam);
    mProgVarHandleList.push_back(progVarHandle);
    return pParam;
}

/// Prints the block's parameters.
// 0x83776160
void cParamBlock::Print()
{
    for (eastl::vector<cParam *>::iterator it = mParamList.begin(); it != mParamList.end(); ++it)
        (*it)->Print();
}

/// The number of virtual parameters (placeholders without data) of the block.
// 0x837759D8
int cParamBlock::GetNumVirtualParams()
{
    int numVirtualParams = 0;
    for (eastl::vector<cParam *>::iterator it = mParamList.begin(); it != mParamList.end(); ++it)
    {
        if ((*it)->IsVirtual())
            ++numVirtualParams;
    }
    return numVirtualParams;
}

/**
  \brief Makes a scope a clone of this one: same flags and parent, and a copy of every parameter of the
         blocks that have virtual parameters.
  \param clone  The scope to fill.
*/
// 0x83777C78
void cScope::CreateClone(cScope *clone)
{
    clone->mFlags = mFlags;
    clone->mParent = mParent;

    for (eastl::vector<cParamBlock *>::iterator blockIt = mParamBlockList.begin(); blockIt != mParamBlockList.end(); ++blockIt)
    {
        cParamBlock *block = *blockIt;
        const int numVirtualParams = block->GetNumVirtualParams();
        if (numVirtualParams != 0)
        {
            clone->AddBlock(block->GetName(), 0, numVirtualParams);

            eastl::vector<renderengine::ProgramVariableHandle>::iterator handleIt = block->mProgVarHandleList.begin();
            for (eastl::vector<cParam *>::iterator paramIt = block->mParamList.begin(); paramIt != block->mParamList.end(); ++paramIt, ++handleIt)
                clone->CopyParam(block->GetName(), **paramIt, *handleIt);
        }
    }
}

/**
  \brief Makes an empty scope.
  \param ScopeName    Name of the scope.
  \param Parent       The parent scope, or NULL.
  \param scopeFlags   ScopeFlags.
*/
// 0x83777488
cScope::cScope(const Util::PooledString &ScopeName, cScope *Parent, unsigned int scopeFlags)
    : mFlags(scopeFlags),
      mParent(Parent),
      mName(ScopeName),
      mRefCount(0)
{
}

/**
  \brief Deletes the blocks; parameters the parent scope also holds stay shared (their data is the parent's),
         the others are released with their block. An instance releases its parent.
*/
// 0x83777698
cScope::~cScope()
{
#line 341
    XCORE_ASSERT_MSG(mRefCount == 0, "The refcount for this scope is not NULL");

    for (eastl::vector<cParamBlock *>::iterator blockIt = mParamBlockList.begin(); blockIt != mParamBlockList.end(); ++blockIt)
    {
        cParamBlock *block = *blockIt;
        for (eastl::vector<cParam *>::iterator paramIt = block->mParamList.begin(); paramIt != block->mParamList.end(); ++paramIt)
        {
            cParam *param = *paramIt;
            if (mParent == NULL || !mParent->ParamExist(param))
                param->mFlags &= ~eParamShared;
        }

        delete *blockIt;
    }

    mParamBlockList.clear();
    mParamBlockNameMap.clear();
    if (IsInstance())
        mParent->ReleaseInstance(this);
}

/// Whether one of the scope's blocks holds a parameter.
// 0x83775A18
bool cScope::ParamExist(cParam *param)
{
    for (eastl::vector<cParamBlock *>::iterator it = mParamBlockList.begin(); it != mParamBlockList.end(); ++it)
    {
        if ((*it)->ParamExist(param))
            return true;
    }
    return false;
}

/**
  \brief Adds a block (virtual in a virtual scope).
  \param pBlockName  Name of the block.
  \param flags       BlockFlags.
  \param numParams   Number of parameters to reserve room for.
  \return            The block.
*/
// 0x83777860
cParamBlock *cScope::AddBlock(const Util::PooledString &pBlockName, unsigned int flags, unsigned int numParams)
{
#line 387
    XCORE_ASSERT_MSG(FindBlockByName(pBlockName) == NULL, "Block already exist");
    if (mFlags & eScopeVirtual)
        flags |= eBlockVirtual;

    cParamBlock *pParamBlock = new (Sk8::Render::ScopeUserInit::mMemCategory, "cParamBlock", EA::Allocator::MEM_PERM) cParamBlock(pBlockName, flags, numParams);
    mParamBlockNameMap[pBlockName] = mParamBlockList.size();
    mParamBlockList.push_back(pParamBlock);
    return pParamBlock;
}

/**
  \brief Adds a parameter of another scope to a block (made when missing).
  \param pBlockName     Name of the block.
  \param pParam         The parameter.
  \param progVarHandle  Its shader constant handle.
*/
// 0x83777970
void cScope::AddParam(const Util::PooledString &pBlockName, cParam *pParam, renderengine::ProgramVariableHandle &progVarHandle)
{
    cParamBlock *block = FindBlockByName(pBlockName);
    if (block == NULL)
        block = AddBlock(pBlockName, 0, 0);
    block->AddParm(pParam, progVarHandle);
}

/**
  \brief Adds a copy of a parameter to a block (made when missing).
  \param pBlockName     Name of the block.
  \param paramToCopy    The parameter.
  \param progVarHandle  The copy's shader constant handle.
  \return               The copy.
*/
// 0x837779C0
cParam *cScope::CopyParam(const Util::PooledString &pBlockName, cParam &paramToCopy, renderengine::ProgramVariableHandle &progVarHandle)
{
    cParamBlock *block = FindBlockByName(pBlockName);
    if (block == NULL)
        block = AddBlock(pBlockName, 0, 0);
    return block->CopyParam(paramToCopy, progVarHandle);
}

/**
  \brief Finds a parameter of a block.
  \param pBlockName  Name of the block.
  \param pParmName   Name of the parameter.
  \return            The parameter, or NULL.
*/
// 0x83776B68
cParam *cScope::GetParam(const Util::PooledString &pBlockName, const Util::PooledString &pParmName)
{
    cParamBlock *block = FindBlockByName(pBlockName);
    if (block == NULL)
        return NULL;
    return block->FindParm(pParmName);
}

/**
  \brief Finds a parameter in the scope's blocks, first block first.
  \param pParmName  Name of the parameter.
  \return           The parameter, or NULL.
*/
// 0x83776850
cParam *cScope::GetParam(const Util::PooledString &pParmName)
{
    for (eastl::vector<cParamBlock *>::iterator it = mParamBlockList.begin(); it != mParamBlockList.end(); ++it)
    {
        cParam *param = (*it)->FindParm(pParmName);
        if (param != NULL)
            return param;
    }
    return NULL;
}

/**
  \brief Finds a parameter in the scope or, failing that, its ancestors.
  \param ParmName  Name of the parameter.
  \return          The parameter, or NULL.
*/
// 0x83776908
cParam *cScope::GetParamHierarchy(const Util::PooledString &ParmName)
{
    cScope *scope = this;
    cParam *param;
    do
    {
        param = scope->GetParam(ParmName);
        if (param != NULL)
            break;
        scope = scope->mParent;
    }
    while (scope != NULL);
    return param;
}

/**
  \brief Finds a block by name.
  \param pBlockName  Name of the block.
  \return            The block, or NULL.
*/
// 0x83776960
cParamBlock *cScope::FindBlockByName(const Util::PooledString &pBlockName)
{
    NameIndexMap::const_iterator it = mParamBlockNameMap.find(pBlockName);
    if (it != mParamBlockNameMap.end())
        return mParamBlockList[it->second];
    return NULL;
}

/// FindBlockByName with the name passed by value.
// 0x837769D8
cParamBlock *cScope::FindBlock(Util::PooledString pBlockName)
{
    return FindBlockByName(pBlockName);
}

/**
  \brief Makes a scope an instance of this one: this becomes its parent (with one more instance) and it gets
         a copy of each virtual parameter, with data of its own when the copy is allocated and the instance
         is not virtual.
  \param pScope  The scope to make an instance.
*/
// 0x83777A10
void cScope::CreateInstance(cScope *pScope)
{
    pScope->mParent = this;
    pScope->mFlags |= eScopeInstance;
    ++mRefCount;

    for (eastl::vector<cParamBlock *>::iterator blockIt = mParamBlockList.begin(); blockIt != mParamBlockList.end(); ++blockIt)
    {
        cParamBlock *block = *blockIt;
        const int numVirtualParams = block->GetNumVirtualParams();
        if (numVirtualParams != 0)
        {
            pScope->AddBlock(block->GetName(), 0, numVirtualParams);

            eastl::vector<renderengine::ProgramVariableHandle>::iterator handleIt = block->mProgVarHandleList.begin();
            for (eastl::vector<cParam *>::iterator paramIt = block->mParamList.begin(); paramIt != block->mParamList.end(); ++paramIt, ++handleIt)
            {
                cParam *param = *paramIt;
                if (param->mFlags & eParamVirtual)
                {
                    cParam *instanceParam = pScope->CopyParam(block->GetName(), *param, *handleIt);
                    instanceParam->mFlags &= ~eParamShared;
                    if ((~pScope->mFlags & eScopeVirtual) && instanceParam->IsAllocated())
                    {
                        instanceParam->mData = new (Sk8::Render::ScopeUserInit::mMemCategory, "Scope Param", EA::Allocator::MEM_PERM, 16, 0)
                                               char[cTypeInfoTable::Get().GetTypeSize(param->GetType()) * param->GetNumElement()];
                        instanceParam->mFlags &= ~eParamVirtual;
                    }
                }
            }
        }
    }
}

/// Prints the scope's blocks and their parameters.
// 0x837761B8
void cScope::Print()
{
    printf("\n****************************************************\n");
    for (eastl::vector<cParamBlock *>::iterator it = mParamBlockList.begin(); it != mParamBlockList.end(); ++it)
    {
        cParamBlock *block = *it;
        printf("\nBlock Name = %s \n", block->GetName().c_str());
        block->Print();
    }
}

const Util::PooledString gParamTypesStringTable[13] =
{
    "NONE",
    "BOOL",
    "INT",
    "FLOAT",
    "VECTOR2",
    "VECTOR3",
    "VECTOR4",
    "MATRIX33",
    "MATRIX44",
    "MATRIX34",
    "TEXTURE",
    "SAMPLER",
    "STRING"
};

} // namespace Scope

/// Does nothing.
// 0x83775638
void ScopeTest()
{
}
