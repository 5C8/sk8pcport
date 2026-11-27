// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scope: named, typed shader parameters (cParam) grouped in parameter blocks (cParamBlock) inside a
/// hierarchy of scopes (cScope) that the material system binds to shader constants.

#ifndef SCOPE_SCOPE_H
#define SCOPE_SCOPE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/vector.h"
#include "renderengine/programbuffer.h"
#include "scaffold/util/StringPool.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/impl/assert.h"

// SetDataPtr and ReleaseInstance pass __LINE__ (XCORE_ASSERT): the #line directives put each assert on
// its line in the shipped header.

namespace Scope {

/// cParamBlock flags.
enum BlockFlags
{
    eBlockVirtual = 1,
};

/// cParam flags: data allocated (owned) by the scope, shared, virtual (a placeholder without data until
/// it is pointed at some; every parameter of a virtual block is virtual).
enum ParamFlags
{
    eParamAlloc = 1,
    eParamShared = 2,
    eParamVirtual = 4,
};

/// Type of a parameter's elements (cScopeTypeTraits gives each C++ type's ParamType).
enum ParamType
{
    eNONE = 0,
    eBOOL = 1,
    eINT = 2,
    eFLOAT = 3,
    eVECTOR2 = 4,
    eVECTOR3 = 5,
    eVECTOR4 = 6,
    eMATRIX33 = 7,
    eMATRIX44 = 8,
    eMATRIX34 = 9,
    eTEXTURE = 10,
    eSAMPLER = 11,
    eSTRING = 12,
};

/// cScope flags.
enum ScopeFlags
{
    eScopeVirtual = 1,
    eScopeInstance = 2,
};

/// One named parameter: mNumElements elements of type mTypeID at mData (owned when eParamAlloc), with
/// the handle of the shader constant it is bound to.
class cParam
{
    friend class cParamBlock;
    friend class cScope;

    const ParamType mTypeID;
    unsigned int mFlags;
    unsigned int mNumElements;
    Util::PooledString mName;
    int mHandle;
    void *mData;
    renderengine::ProgramVariableHandle mProgVarHandle;

public:
    cParam(const cParam &param);

    cParam(const Util::PooledString &name, ParamType Type, int count, void *DataPtr, int Flags);

    ~cParam();

    // 0x8395F660
    void SetHandle(int Handle)
    {
        mHandle = Handle;
    }

    /// Points the parameter at data it does not own; it is no longer virtual.
    // 0x8392DA60
    void SetDataPtr(void *ptr)
    {
#line 47
        XCORE_ASSERT(~mFlags & eParamAlloc);
        mData = ptr;
        mFlags &= ~eParamVirtual;
    }

    // 0x83775520
    int GetHandle() const
    {
        return mHandle;
    }

    // 0x82BE9280
    const Util::PooledString &GetName() const
    {
        return mName;
    }

    // 0x83775528
    int GetNumElement() const
    {
        return mNumElements;
    }

    void SetNumElement(int numElements)
    {
        mNumElements = numElements;
    }

    // 0x82EDDD90
    ParamType GetType() const
    {
        return mTypeID;
    }

    unsigned int GetTypeSize() const;

    // 0x83775530
    unsigned int GetFlags() const
    {
        return mFlags;
    }

    // 0x83775538
    int IsVirtual()
    {
        return mFlags & eParamVirtual;
    }

    // 0x83775548
    int IsShared()
    {
        return mFlags & eParamShared;
    }

    // 0x828BD660
    int IsAllocated()
    {
        return mFlags & eParamAlloc;
    }

    void Print();

    // 0x82BE9290
    void *GetDataPointer() const
    {
        return mData;
    }

    const renderengine::ProgramVariableHandle &GetVariableHandle() const;

    // 0x8395F668
    void SetVariableHandle(renderengine::ProgramVariableHandle ProgVarHandle)
    {
        mProgVarHandle = ProgVarHandle;
    }

    template <typename T>
    const T &Get(int index) const;

    template <typename T>
    void Set(const T *reference);
};

/// Named block of parameters (a shader constant block): the parameters, their index by name and the
/// shader constant handle of each.
class cParamBlock
{
    friend class cScope;

    Util::PooledString mName;
    unsigned int mFlags;
    eastl::vector<cParam *,eastl::allocator> mParamList;
    xcore::xhash_map<Util::PooledString,unsigned int,40,0,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0> mParamNameMap;
public:
    eastl::vector<renderengine::ProgramVariableHandle,eastl::allocator> mProgVarHandleList;
private:
    unsigned int m_uiParams;
    unsigned int m_uiParamsMax;
    cParam *mParamBuffer;

public:
    cParamBlock(const Util::PooledString &BlockName, unsigned int flags, unsigned int numParams);

    ~cParamBlock();

    void AddParm(cParam *pParam, renderengine::ProgramVariableHandle &progVarHandle);

    cParam *CopyParam(const cParam &paramToCopy, renderengine::ProgramVariableHandle &progVarHandle);

    cParam *FindParm(const Util::PooledString &pParmName);

    int FindParmAndParmHandle(const Util::PooledString &pParmName, cParam **ppParam, renderengine::ProgramVariableHandle &progVarHandle);

    int FindParmHandle(const Util::PooledString &pParmName, renderengine::ProgramVariableHandle &progVarHandle);

    // 0x82EDDDA0
    const Util::PooledString &GetName()
    {
        return mName;
    }

    // 0x82EF27D8
    int GetNumParams()
    {
        return mParamList.size();
    }

    int GetNumVirtualParams();

    // 0x82EF27F8
    cParam *GetParamByIndex(int id)
    {
        return mParamList[id];
    }

    // 0x8395F9F0
    renderengine::ProgramVariableHandle &GetVariableHandle(int id)
    {
        return mProgVarHandleList[id];
    }

    // 0x82BF2C70
    void SetVariableHandle(int id, renderengine::ProgramVariableHandle &progVarHandle)
    {
        mProgVarHandleList[id] = progVarHandle;
    }

    void Print();

    template <typename T>
    cParam *AddParam(const Util::PooledString &pParmName, void *DataPtr, renderengine::ProgramVariableHandle &progVarHandle, unsigned int uCount, unsigned int ParamFlags);

private:
    bool ParamExist(cParam *param);
};

/// Named scope of parameter blocks; a parameter not found in a scope is looked up in its parent.
/// Instances share their parent's blocks (reference counted).
class cScope
{
protected:
    unsigned int mFlags;
    eastl::vector<cParamBlock *,eastl::allocator> mParamBlockList;
    xcore::xhash_map<Util::PooledString,unsigned int,40,0,eastl::hash<Util::PooledString>,eastl::equal_to<Util::PooledString>,0> mParamBlockNameMap;
    cScope *mParent;
    Util::PooledString mName;
    int mRefCount;

public:
    cScope(const Util::PooledString &ScopeName, cScope *Parent, unsigned int scopeFlags);

    ~cScope();

    cParamBlock *AddBlock(const Util::PooledString &pBlockName, unsigned int flags, unsigned int numParams);

    void CreateClone(cScope *clone);

protected:
    void AddParam(const Util::PooledString &pBlockName, cParam *pParam, renderengine::ProgramVariableHandle &progVarHandle);

public:
    template <typename T>
    cParam *AddParam(const Util::PooledString &pBlockName, const Util::PooledString &pParmName, void *DataPtr, renderengine::ProgramVariableHandle &progVarHandle, unsigned int uCount, unsigned int ParamFlags);

    template <typename T>
    void SetParamPointer(const Util::PooledString &pBlockName, const Util::PooledString &pParmName, const T *Reference, unsigned int numElements);

    // 0x82BF2D00
    int GetNumBlocks()
    {
        return mParamBlockList.size();
    }

    // 0x82BF2D20
    cParamBlock *GetBlockByIndex(int id)
    {
        return mParamBlockList[id];
    }

protected:
    cParam *GetParam(const Util::PooledString &pParmName);

public:
    cParam *GetParam(const Util::PooledString &pBlockName, const Util::PooledString &pParmName);

    // 0x82EDDDA8
    const Util::PooledString &GetName()
    {
        return mName;
    }

    // 0x82DEFA80
    cScope *GetParent()
    {
        return mParent;
    }

    cParamBlock *FindBlockByName(const Util::PooledString &pBlockName);

    cParamBlock *FindBlock(Util::PooledString pBlockName);

    void CreateInstance(cScope *pScope);

    // 0x83775558
    int IsInstance()
    {
        return mFlags & eScopeInstance;
    }

    int IsVirtual();

    void Print();

protected:
    cParam *CopyParam(const Util::PooledString &pBlockName, cParam &paramToCopy, renderengine::ProgramVariableHandle &progVarHandle);

    bool ParamExist(cParam *param);

    /// Drops an instance's reference; returns the references left.
    // 0x83775568
    int ReleaseInstance(cScope *pScope)
    {
#line 230
        XCORE_ASSERT(mRefCount>0);
        return --mRefCount;
    }

    cParam *GetParamHierarchy(const Util::PooledString &ParmName);
};

} // namespace Scope

void ScopeTest();

#endif // SCOPE_SCOPE_H
