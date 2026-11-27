// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Load-and-go attribute data: a Vault is one attribute data file loaded in place, with the other
/// vaults and assets it depends on and the collections, classes and types it exports.

#ifndef ATTRIBSYS_RUNTIME_ATTRIBLOADANDGO_H
#define ATTRIBSYS_RUNTIME_ATTRIBLOADANDGO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {

class IExportPolicy;
class Vault;

/// The ID of an export name (its key).
unsigned __int64 StringToExportID(const char *exportName);

/// The ID of an export type name (its key).
unsigned __int64 StringToTypeID(const char *typeName);

// IExportPolicy and ExportManager were in generated/attribsys/codegen.h, IGarbageCollector in
// the generator's main_lib.h.

/// Callback through which the attribute system hands back vault data it no longer uses
/// (implemented by the game's Sk8::Internal::GarbageCollector).
class IGarbageCollector
{
public:
    enum
    {
        kInvalidKind = 0,
    };

    virtual ~IGarbageCollector();

    virtual void ReleaseData(unsigned char kind, unsigned __int64 id, void *data, unsigned int bytes) = 0;
};

/// Interface through which an exported attribute type initializes, reference-checks, cleans and
/// deinitializes its data in a vault.
class IExportPolicy
{
public:
    virtual ~IExportPolicy();

    virtual bool IsExported(const unsigned __int64 &) = 0;

    virtual void Initialize(Vault &, const unsigned __int64 &, const unsigned __int64 &, void *, unsigned int) = 0;

    virtual bool AnyReferences(const Vault &) = 0;

    virtual bool IsReferenced(const Vault &, const unsigned __int64 &, const unsigned __int64 &) = 0;

    virtual void PrepareToClean(Vault &) = 0;

    virtual void Clean(Vault &, const unsigned __int64 &, const unsigned __int64 &) = 0;

    virtual void PrepareToDeinitialize(Vault &) = 0;

    virtual void Deinitialize(Vault &, const unsigned __int64 &, const unsigned __int64 &) = 0;
};

/// The export policies of the attribute types, by type key: asked whether a vault's data is still
/// referenced and to clean it up.
class ExportManager
{
    class ExportPolicyPair;
    ExportManager::ExportPolicyPair *mExportPolicys;
    unsigned int mReserve;
    unsigned int mCount;

public:
    static void *operator new(unsigned int, void *);

    // 0x830E43D0
    static void *operator new(unsigned int bytes)
    {
        return Alloc(bytes, "Attrib::ExportManager");
    }

    static void operator delete(void *, void *);

    // 0x830E4430
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Free(ptr, bytes, "Attrib::ExportManager");
    }

    ExportManager(unsigned int);

    ~ExportManager();

    void AddExportPolicy(unsigned __int64, IExportPolicy *);

    void Seal();

    IExportPolicy *GetExportPolicy(unsigned __int64) const;

    IExportPolicy *GetExportPolicyByIndex(unsigned int) const;

    unsigned __int64 GetExportPolicyTypeByIndex(unsigned int) const;

    unsigned int GetExportPolicyIndex(unsigned __int64) const;

    bool AnyReferences(const Vault &) const;

    void PrepareToClean(Vault &) const;

    void PrepareToDeinitialize(Vault &) const;
};

/// A loaded attribute data file. It is reference counted (AddRef/Release; the last Release deletes
/// it), lists its dependencies (resolved one by one with ResolveDependency before Initialize) and
/// exports data blocks by ID and type.
class Vault
{
    class avoid_warning;
    struct VersionNode;
    struct ChunkBlock;
    struct DataBlock;
    struct ExportEntry;
    struct DependencyNode;
    struct PointerNode;
    struct ExportNode;

    unsigned __int64 mVersion;
    unsigned __int64 mUserID;
    unsigned int mRefCount;
    ExportManager &mExportMgr;
    IGarbageCollector *mGC;
    Vault::DependencyNode *mDependencies;
    Vault::DataBlock *mDepData;             ///< One block per dependency, filled by ResolveDependency.
    unsigned __int64 *mDepIDs;
    unsigned int mNumDependencies;
    unsigned int mResolvedCount;            ///< Dependencies resolved so far.
    Vault::PointerNode *mPointers;
    unsigned char *mTransientData;
    Vault::ExportNode *mExports;
    Vault::DataBlock *mExportData;
    unsigned __int64 *mExportIDs;
    unsigned int mNumExports;
    unsigned int mNumAllocExports;
    unsigned int mNumLoadedExports;
    bool mInited;
    bool mDeinited;

public:
    static void *operator new(unsigned int, void *);

    // 0x82BFDDD0
    static void *operator new(unsigned int bytes)
    {
        return Alloc(bytes, "Attrib::Vault");
    }

    static void operator delete(void *, void *);

    // 0x830F08C8
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Free(ptr, bytes, "Attrib::Vault");
    }

    Vault(ExportManager &, unsigned __int64, void *, unsigned int, unsigned char, IGarbageCollector *);

    unsigned __int64 Version() const;

    // 0x830E5998
    unsigned __int64 UserID() const
    {
        return mUserID;
    }

    void SetUserID(unsigned __int64);

    IGarbageCollector *GarbageCollector() const;

    void AddRef(unsigned __int64) const;

    bool Release(unsigned __int64) const;

    bool IsReferenced() const;

    const unsigned __int64 *GetDependencyList(unsigned int &) const;

    const char *GetDependencyName(unsigned int) const;

    bool IsAssetDependency(unsigned int) const;

    void *GetDependency(unsigned int, unsigned int &) const;

    void ResolveDependency(unsigned int, void *, unsigned int, unsigned char);

    bool HasUnresolvedDependency() const;

    unsigned int CountExportInstances(unsigned __int64) const;

    void Initialize();

    void Clean();

    void Deinitialize();

    void Export(const unsigned __int64 &, const unsigned __int64 &, void *, unsigned int);

    void ClearExport(const unsigned __int64 &);

    unsigned int CountExplicitExports() const;

    unsigned int FindExportID(unsigned __int64) const;

    const unsigned __int64 GetExportID(unsigned int) const;

    const unsigned __int64 GetExportType(unsigned int) const;

    void *GetExportData(unsigned int) const;

    unsigned int GetExportSize(unsigned int) const;

    bool IsExportReferenced(unsigned int) const;

    bool ExportsReferenced() const;

    bool ExportsCleared() const;

private:
    ~Vault();
};

} // namespace Attrib

#endif // ATTRIBSYS_RUNTIME_ATTRIBLOADANDGO_H
