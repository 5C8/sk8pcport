// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Load-and-go attribute data: the export policies by type (ExportManager) and vaults (Vault): an
/// attribute data file used in place, its chunks (version, dependencies, pointer fixups, export
/// table), the dependencies resolved into it, the pointer fixups applied on Initialize and the
/// exports handed to their types' export policies.
/// AttribSys.lib shipped without debug info: this file was rebuilt from the binary (its layout and
/// the names of locals are reconstructions; names follow the Skate 2 PDB's AttribSys 2.1.1.4 and
/// Skate It's AttribSys 2.0.0.8, whose definition order this file keeps). The vault's chunk types
/// have their members in the class bodies (the linker map flags all of them inline).

#include "attribsys/runtime/attribloadandgo.h"
#include "attribsys/runtime/attribsys.h"

#include "EASTL/algorithm.h"
#include "EASTL/sort.h"

namespace Attrib {

/// The ID of an asset name (its key).
// 0x830F0930
unsigned __int64 StringToAssetID(const char *assetName)
{
    return StringToKey(assetName);
}

/// The ID of an export name (its key).
// 0x830F0938
unsigned __int64 StringToExportID(const char *exportName)
{
    return StringToKey(exportName);
}

/// The ID of an export type name (its key).
// 0x830F0940
unsigned __int64 StringToTypeID(const char *typeName)
{
    return StringToKey(typeName);
}

// 0x830F0948
IGarbageCollector::~IGarbageCollector()
{
}

// 0x830F0958
IExportPolicy::~IExportPolicy()
{
}

/// An export type and its policy (the manager keeps them sorted by type).
class ExportManager::ExportPolicyPair
{
public:
    unsigned __int64 mType;
    IExportPolicy *mPolicy;

    // 0x830F0978
    ExportPolicyPair(const ExportPolicyPair &src)
        : mType(src.mType), mPolicy(src.mPolicy)
    {
    }

    // 0x830F0968
    ExportPolicyPair(unsigned __int64 type, IExportPolicy *policy)
        : mType(type), mPolicy(policy)
    {
    }

    // 0x830F0990
    bool operator<(const ExportPolicyPair &rhs) const
    {
        return mType < rhs.mType;
    }

    // 0x830F09B0
    const ExportPolicyPair &operator=(const ExportPolicyPair &rhs)
    {
        mType = rhs.mType;
        mPolicy = rhs.mPolicy;
        return *this;
    }
};

/// A manager with room for reserve policies.
// 0x830F09C8
ExportManager::ExportManager(unsigned int reserve)
    : mExportPolicys(NULL), mReserve(reserve), mCount(0)
{
    mExportPolicys = static_cast<ExportPolicyPair *>(Alloc(reserve * sizeof(ExportPolicyPair), "Attrib::ExportPolicyPair"));
}

// 0x830F0A40
ExportManager::~ExportManager()
{
    Free(mExportPolicys, mReserve * sizeof(ExportPolicyPair), "Attrib::ExportPolicyPair");
}

/// Adds the policy of a type (Seal sorts them afterwards; no room check).
// 0x830F0AA8
void ExportManager::AddExportPolicy(unsigned __int64 type, IExportPolicy *policy)
{
    mExportPolicys[mCount++] = ExportPolicyPair(type, policy);
}

/// Sorts the policies by type, for the lookups.
// 0x830F2538
void ExportManager::Seal()
{
    eastl::quick_sort(mExportPolicys, mExportPolicys + mCount);
}

/// \return  The policy of type: the first one whose type is not below it, or NULL past the end.
// 0x830F1BE0
IExportPolicy *ExportManager::GetExportPolicy(unsigned __int64 type) const
{
    ExportPolicyPair *end = mExportPolicys + mCount;
    ExportPolicyPair *result = eastl::lower_bound(mExportPolicys, end, ExportPolicyPair(type, NULL));
    if (result < end)
        return result->mPolicy;
    return NULL;
}

// 0x830F0AD0
IExportPolicy *ExportManager::GetExportPolicyByIndex(unsigned int index) const
{
    if (index < mCount)
        return mExportPolicys[index].mPolicy;
    return NULL;
}

// 0x830F0AF8
unsigned __int64 ExportManager::GetExportPolicyTypeByIndex(unsigned int index) const
{
    if (index < mCount)
        return mExportPolicys[index].mType;
    return 0;
}

/// \return  The index of type's policy (as GetExportPolicy finds it), or -1.
// 0x830F1C58
unsigned int ExportManager::GetExportPolicyIndex(unsigned __int64 type) const
{
    ExportPolicyPair *end = mExportPolicys + mCount;
    ExportPolicyPair *result = eastl::lower_bound(mExportPolicys, end, ExportPolicyPair(type, NULL));
    if (result < end)
        return (unsigned int)(result - mExportPolicys);
    return 0xFFFFFFFF;
}

/// \return  Whether any policy says the vault's data is referenced from outside it.
// 0x830F0B20
bool ExportManager::AnyReferences(const Vault &v) const
{
    for (unsigned int i = 0; i < mCount; ++i)
    {
        if (mExportPolicys[i].mPolicy->AnyReferences(v))
            return true;
    }
    return false;
}

// 0x830F0BA0
void ExportManager::PrepareToClean(Vault &v) const
{
    for (unsigned int i = 0; i < mCount; ++i)
        mExportPolicys[i].mPolicy->PrepareToClean(v);
}

// 0x830F0C08
void ExportManager::PrepareToDeinitialize(Vault &v) const
{
    for (unsigned int i = 0; i < mCount; ++i)
        mExportPolicys[i].mPolicy->PrepareToDeinitialize(v);
}

/// Types of the vault file's chunks.
enum
{
    kVersionChunk = 0x56657273,     ///< 'Vers'
    kDependencyChunk = 0x4465704E,  ///< 'DepN'
    kPointerChunk = 0x5074724E,     ///< 'PtrN'
    kExportChunk = 0x4578704E,      ///< 'ExpN'
};

/// A chunk of the vault file: type and size (header included).
struct Vault::ChunkBlock
{
    unsigned int mType;
    unsigned int mSize;

    // 0x830F0C70
    ChunkBlock *Next()
    {
        return reinterpret_cast<ChunkBlock *>(reinterpret_cast<char *>(this) + mSize);
    }

    char *Data();
};

/// The version chunk.
struct Vault::VersionNode : public Vault::ChunkBlock
{
    unsigned __int64 mVersion;
};

/// The dependency chunk: mCount asset IDs (the vault's own first), their name offsets, the names.
struct Vault::DependencyNode : public Vault::ChunkBlock
{
    unsigned __int64 mCount;

    // 0x830F0C80
    unsigned __int64 *GetAssetIDs()
    {
        return reinterpret_cast<unsigned __int64 *>(this + 1);
    }

    // 0x830F0C88
    unsigned int *GetNameOffsets()
    {
        return reinterpret_cast<unsigned int *>(GetAssetIDs() + (unsigned int)mCount);
    }

    // 0x830F0CA0
    const char *GetNameBlock()
    {
        return reinterpret_cast<const char *>(GetNameOffsets() + (unsigned int)mCount);
    }

    // 0x830F0CC0
    const char *GetName(unsigned int index)
    {
        return GetNameBlock() + GetNameOffsets()[index];
    }
};

/// A pointer fixup of the vault: where (mFixupOffset from the current target block) and what to
/// store (mPtrType: kPtrNull, kPtrSetTarget selects dependency mIndex's data as the target block,
/// kPtrOffset its data plus mOffset, kPtrExport export mExportID of dependency mIndex).
struct PtrRef
{
    enum
    {
        kPtrNull = 1,
        kPtrSetTarget = 2,
        kPtrOffset = 3,
        kPtrExport = 4,
    };

    unsigned int mFixupOffset;
    unsigned short mPtrType;
    unsigned short mIndex;
    union
    {
        unsigned __int64 mExportID;
        unsigned __int64 mOffset;
    };
};

/// The pointer fixup chunk: fixups up to one of another type.
struct Vault::PointerNode : public Vault::ChunkBlock
{
    // 0x830F0CF8
    PtrRef *GetPointers()
    {
        return reinterpret_cast<PtrRef *>(this + 1);
    }
};

/// An export of the vault file: ID, type, size and offset of its data.
struct Vault::ExportEntry
{
    unsigned __int64 mID;
    unsigned __int64 mType;
    unsigned int mDataBytes;
    unsigned int mDataOffset;
};

/// The export chunk: mCount entries.
struct Vault::ExportNode : public Vault::ChunkBlock
{
    unsigned __int64 mCount;

    // 0x830F0D00
    ExportEntry *GetExports()
    {
        return reinterpret_cast<ExportEntry *>(this + 1);
    }
};

/// A block of data of the vault (a resolved dependency, or an export): pointer, size and kind
/// (the kind of an asset, or the export's policy index).
struct Vault::DataBlock
{
private:
    void *mData;
    unsigned int mKind : 8;
    unsigned int mSize : 24;

public:
    // 0x830F0D08
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    // 0x830F0D10
    DataBlock()
        : mData(NULL), mKind(IGarbageCollector::kInvalidKind), mSize(0)
    {
    }

    // 0x830F0D30
    void Set(void *data, unsigned int bytes, unsigned char kind)
    {
        mData = data;
        mSize = bytes;
        mKind = kind;
    }

    // 0x830F0D48
    bool Inited() const
    {
        return mData != NULL && mKind != IGarbageCollector::kInvalidKind;
    }

    /// Hands the data back to the garbage collector and empties the block.
    // 0x830F0D70
    void ReleaseAsset(unsigned __int64 id, IGarbageCollector *gc)
    {
        if (Inited())
            gc->ReleaseData(GetKind(), id, GetData(), GetSize());
        Set(NULL, 0, IGarbageCollector::kInvalidKind);
    }

    // 0x830F0E08
    void *GetData() const
    {
        return mData;
    }

    // 0x830F0E10
    unsigned int GetSize() const
    {
        return mSize;
    }

    // 0x830F0E20
    unsigned char GetKind() const
    {
        return (unsigned char)mKind;
    }
};

/**
  \brief A vault over a loaded attribute data file (used in place: the file must stay valid).
  \param mgr    The export policies.
  \param id     The file's asset ID (the dependency chunk lists it first).
  \param data   The file.
  \param bytes  Its size.
  \param kind   Its asset kind (for the garbage collector).
  \param gc     Receives the dependencies' data when the vault is done with them.
*/
// 0x830F1CC8
Vault::Vault(ExportManager &mgr, unsigned __int64 id, void *data, unsigned int bytes, unsigned char kind,
             IGarbageCollector *gc)
    : mVersion(0), mUserID(0), mRefCount(1), mExportMgr(mgr), mGC(gc), mDependencies(NULL), mDepData(NULL),
      mResolvedCount(0), mPointers(NULL), mTransientData(NULL), mExports(NULL), mNumExports(0),
      mNumAllocExports(0), mNumLoadedExports(0), mInited(false), mDeinited(false)
{
    ChunkBlock *endofdata = reinterpret_cast<ChunkBlock *>(static_cast<char *>(data) + bytes);
    for (ChunkBlock *chunk = static_cast<ChunkBlock *>(data); chunk < endofdata; chunk = chunk->Next())
    {
        switch (chunk->mType)
        {
        case kVersionChunk:
            mVersion = static_cast<VersionNode *>(chunk)->mVersion;
            break;
        case kPointerChunk:
            mPointers = static_cast<PointerNode *>(chunk);
            break;
        case kDependencyChunk:
            mDependencies = static_cast<DependencyNode *>(chunk);
            break;
        case kExportChunk:
            mExports = static_cast<ExportNode *>(chunk);
            break;
        }
    }
    mTransientData = static_cast<unsigned char *>(data);
    mNumDependencies = (unsigned int)mDependencies->mCount;
    mNumLoadedExports = (unsigned int)mExports->mCount;

    // Room for the exports whose policies keep them (IsExported) plus the explicit Export calls.
    ExportEntry *exportTable = mExports->GetExports();
    for (unsigned int i = 0; i < mNumLoadedExports; ++i)
    {
        IExportPolicy *policy = mExportMgr.GetExportPolicy(exportTable[i].mType);
        if (policy != NULL && policy->IsExported(exportTable[i].mType))
            ++mNumAllocExports;
    }

    mDepData = static_cast<DataBlock *>(Alloc((mNumAllocExports + mNumDependencies) * sizeof(DataBlock), "Attrib::DataBlocks"));
    mExportData = mDepData + mNumDependencies;
    for (unsigned int i = 0; i < mNumAllocExports + mNumDependencies; ++i)
        new (&mDepData[i]) DataBlock;

    mDepIDs = static_cast<unsigned __int64 *>(Alloc((mNumAllocExports + mNumDependencies) * sizeof(unsigned __int64), "Attrib::AssetIDs"));
    mExportIDs = mDepIDs + mNumDependencies;
    for (unsigned int i = 0; i < mNumDependencies; ++i)
        mDepIDs[i] = mDependencies->GetAssetIDs()[i];

    // Dependency 0 is the vault's own file.
    mDepData[0].Set(data, bytes, kind);
    ++mResolvedCount;
}

/// Deinitializes the vault if it was initialized and frees its tables.
// 0x830F1658
Vault::~Vault()
{
    if (mInited && !mDeinited)
        Deinitialize();
    Free(mDepData, (mNumDependencies + mNumAllocExports) * sizeof(DataBlock), "Attrib::DataBlocks");
    Free(mDepIDs, (mNumDependencies + mNumAllocExports) * sizeof(unsigned __int64), "Attrib::AssetIDs");
}

/// Adds a reference (who: the referrer's key, not used).
// 0x830F0E28
void Vault::AddRef(unsigned __int64 who) const
{
    ++const_cast<Vault *>(this)->mRefCount;
}

/// Drops a reference; the last one deletes the vault. \return  Whether it was deleted.
// 0x830F1968
bool Vault::Release(unsigned __int64 who) const
{
    if (--const_cast<Vault *>(this)->mRefCount == 0)
    {
        delete this;
        return true;
    }
    return false;
}

/// \return  The asset IDs of the dependencies (without the vault itself); count receives how many.
// 0x830F0E38
const unsigned __int64 *Vault::GetDependencyList(unsigned int &count) const
{
    count = mNumDependencies - 1;
    return mDepIDs + 1;
}

// 0x830F0E50
const char *Vault::GetDependencyName(unsigned int index) const
{
    return mDependencies->GetName(index + 1);
}

// 0x830F0E88
bool Vault::IsAssetDependency(unsigned int index) const
{
    return mDepIDs[index + 1] != 0;
}

/// Gives the vault dependency index's data.
// 0x830F0EB0
void Vault::ResolveDependency(unsigned int index, void *data, unsigned int bytes, unsigned char kind)
{
    DataBlock &block = mDepData[index + 1];
    if (!block.Inited())
        ++mResolvedCount;
    block.Set(data, bytes, kind);
}

// 0x830F0F10
bool Vault::HasUnresolvedDependency() const
{
    return mResolvedCount < mNumDependencies;
}

/// \return  How many exports of the file have type type.
// 0x830F0F28
unsigned int Vault::CountExportInstances(unsigned __int64 type) const
{
    unsigned int count = 0;
    const ExportEntry *exportTable = mExports->GetExports();
    for (unsigned int i = 0; i < mExports->mCount; ++i)
    {
        if (exportTable[i].mType == type)
            ++count;
    }
    return count;
}

/**
  \brief Applies the pointer fixups (the dependencies must be resolved) and hands each export of
  the file to its type's policy; then gives back the file's own data block (the data stays in use
  in place) and forgets the dependency and pointer chunks.
*/
// 0x830F1FC8
void Vault::Initialize()
{
    char *fixuptarget = NULL;
    bool endOfPtrs = false;
    for (PtrRef *ptr = mPointers->GetPointers(); !endOfPtrs; ++ptr)
    {
        char **targetptr = reinterpret_cast<char **>(fixuptarget + ptr->mFixupOffset);
        switch (ptr->mPtrType)
        {
        case PtrRef::kPtrNull:
            *targetptr = NULL;
            break;
        case PtrRef::kPtrSetTarget:
            fixuptarget = static_cast<char *>(mDepData[ptr->mIndex].GetData());
            break;
        case PtrRef::kPtrOffset:
            *targetptr = static_cast<char *>(mDepData[ptr->mIndex].GetData()) + ptr->mOffset;
            break;
        case PtrRef::kPtrExport:
        {
            const Vault *dependency = static_cast<const Vault *>(mDepData[ptr->mIndex].GetData());
            unsigned int exportindex = dependency->FindExportID(ptr->mExportID);
            if (exportindex == 0xFFFFFFFF)
                *targetptr = NULL;
            else
                *targetptr = static_cast<char *>(dependency->GetExportData(exportindex));
            break;
        }
        default:
            endOfPtrs = true;
            break;
        }
    }

    ExportEntry *exportTable = mExports->GetExports();
    mExports = NULL;
    for (unsigned int i = 0; i < mNumLoadedExports; ++i)
    {
        IExportPolicy *policy = mExportMgr.GetExportPolicy(exportTable[i].mType);
        if (policy != NULL)
        {
            policy->Initialize(*this, exportTable[i].mType, exportTable[i].mID,
                               mTransientData + exportTable[i].mDataOffset, exportTable[i].mDataBytes);
        }
    }

    mDepData[0].ReleaseAsset(mDepIDs[0], mGC);
    mDependencies = NULL;
    mPointers = NULL;
    mInited = true;
}

/// Has the policies clean the exports (last first).
// 0x830F0F70
void Vault::Clean()
{
    mExportMgr.PrepareToClean(*this);
    for (unsigned int i = mNumExports; i != 0;)
    {
        --i;
        const DataBlock &block = mExportData[i];
        IExportPolicy *policy = mExportMgr.GetExportPolicyByIndex(block.GetKind());
        if (policy != NULL)
            policy->Clean(*this, mExportMgr.GetExportPolicyTypeByIndex(block.GetKind()), mExportIDs[i]);
    }
}

/**
  \brief Has the policies deinitialize the exports (last first; only while the vault is
  referenced), deletes what was released and gives the dependencies' data back.
*/
// 0x830F1030
void Vault::Deinitialize()
{
    if (mRefCount != 0)
    {
        mExportMgr.PrepareToDeinitialize(*this);
        for (unsigned int i = mNumExports; i != 0;)
        {
            --i;
            const DataBlock &block = mExportData[i];
            IExportPolicy *policy = mExportMgr.GetExportPolicyByIndex(block.GetKind());
            if (policy != NULL)
                policy->Deinitialize(*this, mExportMgr.GetExportPolicyTypeByIndex(block.GetKind()), mExportIDs[i]);
        }
    }
    Database::Get().CollectGarbage();
    mDeinited = true;
    for (unsigned int d = 1; d < mNumDependencies; ++d)
        mDepData[d].ReleaseAsset(mDepIDs[d], mGC);
}

/**
  \brief Exports data from the vault (export policies call it for what they make).
  \param type  The export type.
  \param id    The export ID.
*/
// 0x830F2210
void Vault::Export(const unsigned __int64 &type, const unsigned __int64 &id, void *data, unsigned int bytes)
{
    unsigned int index = mNumExports++;
    mExportIDs[index] = id;
    mExportData[index].Set(data, bytes, (unsigned char)mExportMgr.GetExportPolicyIndex(type));
}

/// Drops an export's data (the ID stays).
// 0x830F19E0
void Vault::ClearExport(const unsigned __int64 &id)
{
    unsigned int index = FindExportID(id);
    if (index < mNumExports)
        mExportData[index].Set(NULL, 0, IGarbageCollector::kInvalidKind);
}

// 0x830F11B0
unsigned int Vault::CountExplicitExports() const
{
    return mNumExports;
}

/// \return  The index of export id, or -1.
// 0x830F1788
unsigned int Vault::FindExportID(unsigned __int64 id) const
{
    unsigned int result = (unsigned int)(eastl::find(mExportIDs, mExportIDs + mNumExports, id) - mExportIDs);
    if (result < mNumExports)
        return result;
    return 0xFFFFFFFF;
}

// 0x830F11B8
const unsigned __int64 Vault::GetExportID(unsigned int index) const
{
    return mExportIDs[index];
}

/// \return  The type of export index (from the file's table while it is there).
// 0x830F11C8
const unsigned __int64 Vault::GetExportType(unsigned int index) const
{
    if (mExports != NULL)
        return mExports->GetExports()[index].mType;
    return mExportMgr.GetExportPolicyTypeByIndex(mExportData[index].GetKind());
}

// 0x830F1228
void *Vault::GetExportData(unsigned int index) const
{
    return mExportData[index].GetData();
}

// 0x830F1238
unsigned int Vault::GetExportSize(unsigned int index) const
{
    return mExportData[index].GetSize();
}

/// \return  Whether export index's policy says it is referenced.
// 0x830F1250
bool Vault::IsExportReferenced(unsigned int index) const
{
    const DataBlock &block = mExportData[index];
    IExportPolicy *policy = mExportMgr.GetExportPolicyByIndex(block.GetKind());
    if (policy != NULL)
        return policy->IsReferenced(*this, mExportMgr.GetExportPolicyTypeByIndex(block.GetKind()), mExportIDs[index]);
    return false;
}

/// \return  Whether anything of the vault is still referenced.
// 0x830F1308
bool Vault::ExportsReferenced() const
{
    if (mExportMgr.AnyReferences(*this))
        return true;
    for (unsigned int i = 0; i < mNumExports; ++i)
    {
        if (IsExportReferenced(i))
            return true;
    }
    return false;
}

/// \return  Whether every export's data has been cleared.
// 0x830F1398
bool Vault::ExportsCleared() const
{
    for (unsigned int i = 0; i < mNumExports; ++i)
    {
        if (mExportData[i].GetData() != NULL)
            return false;
    }
    return true;
}

} // namespace Attrib
