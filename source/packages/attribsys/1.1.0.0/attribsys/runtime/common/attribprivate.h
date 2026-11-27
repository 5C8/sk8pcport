// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AttribSys internals behind the public classes: the class data (ClassPrivate) and its
/// collection table, collections (Collection), the load records of a vault's database, class and
/// collection exports, and the key scan of the hash tables.
/// AttribSys.lib shipped without debug info: this file was rebuilt from the binary (its layout and
/// the names of locals are reconstructions; parameter names follow the Skate 2 PDB's AttribSys).
/// Class::TablePolicy, ClassPrivate and the load records were in generated/attribsys/codegen.h,
/// Collection in rw/audio/core/private/collection.h (generator); they moved here unchanged.

#ifndef ATTRIBSYS_RUNTIME_COMMON_ATTRIBPRIVATE_H
#define ATTRIBSYS_RUNTIME_COMMON_ATTRIBPRIVATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <new>

#include "attribsys/runtime/attribsys.h"
#include "attribsys/runtime/attribloadandgo.h"
#include "attribsys/runtime/vechashmap.h"
#include "attribsys/runtime/common/attribhashmap.h"

/// The table size to rebuild a full table with: 1 for none yet, else a quarter more than
/// tableSize, rounded up to a multiple of 4.
// 0x830E4388
inline int ATTRIB_GROWTABLE(int tableSize, int)
{
    if (tableSize == 0)
        return 1;
    return (tableSize * 20 / 16 + 3) & ~3;
}

namespace Attrib {

class Vault;

/// Allocation, growth and indexing of the collection tables (memory named
/// "Attrib::CollectionHashMap").
class Class::TablePolicy
{
public:
    /**
      \brief Allocates a collection table straight from the game's attribute allocator (not
      counted by Attrib::AllocationAccounting).
      \param bytes  Size of the table.
      \return       The table.
    */
    // 0x830E44B8
    static void *Alloc(unsigned int bytes)
    {
        return Sk8::UserAttribAlloc(bytes, "Attrib::CollectionHashMap");
    }

    /**
      \brief Frees a collection table allocated with Alloc.
      \param ptr    The table (the tables check it for NULL first).
      \param bytes  Its size, as allocated.
    */
    // 0x830E44C8
    static void Free(void *ptr, unsigned int bytes)
    {
        Sk8::UserAttribFree(ptr, bytes, "Attrib::CollectionHashMap");
    }

    /**
      \brief The number of entries to rebuild a full (or too clustered) table for.
      \param tableSize  Current number of nodes.
      \return           1 for a table not made yet, else a quarter more, rounded up to a
                        multiple of 4.
    */
    // 0x830E44D8
    static unsigned int GrowRequest(unsigned int tableSize, bool)
    {
        if (tableSize == 0)
            return 1;
        return ((int)(tableSize * 20) / 16 + 3) & ~3;
    }

    /// \return  The number of nodes of a table for count entries.
    // 0x830E4508
    static unsigned int TableSize(unsigned int count) { return AdjustHashTableSize(count); }

    /// \return  The home node of key: the low 32 bits of key rotated left by keyShift
    ///          (RotateNTo32), modulo tableSize.
    // 0x830E4C90
    static unsigned int KeyIndex(unsigned __int64 key, unsigned int tableSize, unsigned int keyShift)
    {
        return RotateNTo32(key, keyShift) % tableSize;
    }

    /// \return  index wrapped around the end of the table.
    // 0x830E4510
    static unsigned int WrapIndex(unsigned int index, unsigned int tableSize, unsigned int)
    {
        return index % tableSize;
    }
};

/// A class record of a loaded attribute database: key, collection reserve, definitions, static
/// data and layout size.
class ClassLoadData
{
public:
    unsigned __int64 mClass;
    unsigned int mCollectionReserve;
    unsigned int mNumDefinitions;
    Definition *mDefinitions;
    unsigned int mStaticSize;
    void *mStaticData;
    unsigned int mLayoutSize;
    unsigned short mLayoutKeyShift;
    unsigned short mLayoutCount;
};

/// A collection record of a loaded attribute database: key, class, parent, table sizing, attribute
/// types, entries and layout. The type keys follow the record, the entries follow them.
class CollectionLoadData
{
public:
    /// One attribute of the record: key, data, type index, node flags and entry flags.
    struct AttribEntry
    {
        unsigned __int64 mKey;
        void *mData;
        unsigned short mType;
        unsigned char mNodeFlags;
        unsigned char mEntryFlags;
    };

    unsigned __int64 mKey;
    unsigned __int64 mClass;
    unsigned __int64 mParent;
    unsigned int mTableReserve;
    unsigned int mTableKeyShift;
    unsigned int mNumEntries;
    unsigned short mNumTypes;
    unsigned short mTypesLen;
    void *mLayout;

    /// \return  The type keys of the record, stored right after it.
    // 0x830F2CA0
    const unsigned __int64 *GetTypes() const
    {
        return reinterpret_cast<const unsigned __int64 *>(this + 1);
    }

    /// \return  The attribute entries of the record, stored after its type keys.
    // 0x830F2CA8
    const CollectionLoadData::AttribEntry *GetEntries() const
    {
        return reinterpret_cast<const AttribEntry *>(GetTypes() + mTypesLen);
    }
};

/// Header of a loaded attribute database: class count, default data size, type names and sizes
/// (the sizes follow the header).
class DatabaseLoadData
{
public:
    unsigned int mNumClasses;
    unsigned int mDefaultDataSize;
    unsigned int mNumTypes;
    const char *mTypenames;

    // 0x830E4D68
    const unsigned int *GetTypeSizes() const
    {
        return reinterpret_cast<const unsigned int *>(this + 1);
    }
};

/// The data of an attribute class behind Class: layout table (its reference count is the class's),
/// collection table, definitions, source vault and static data.
class ClassPrivate : public Class
{
public:
    /// The table of a class's collections, keyed by collection key.
    class CollectionHashMap : public VecHashMap<unsigned __int64,Collection,Class::TablePolicy,1,96>
    {
    public:
        // 0x830E8258
        CollectionHashMap(unsigned int reservationSize)
            : VecHashMap<unsigned __int64, Collection, Class::TablePolicy, 1, 96>(reservationSize)
        {
        }
    };

    HashMap mLayoutTable;
    ClassPrivate::CollectionHashMap mCollections;
    unsigned short mLayoutSize;
    unsigned short mNumDefinitions;
    Definition *mDefinitions;
    Vault *mSource;
    void *mStaticData;

    // not in the binary (inline)
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    // 0x830E5598
    static void *operator new(unsigned int bytes)
    {
        return Alloc(bytes, "Attrib::ClassPrivate");
    }

    // not in the binary (inline)
    static void operator delete(void *, void *)
    {
    }

    // 0x830EAC20
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Free(ptr, bytes, "Attrib::ClassPrivate");
    }

    /**
      \brief The class of a loaded class record: puts its laid out and static fields in the layout
      table and adds the class to the database.
      \param loadData  The class record.
      \param v         The vault it came from (referenced while the class lives).
    */
    // 0x830E8538
    ClassPrivate(const ClassLoadData &loadData, Vault *v)
        : Class(loadData.mClass, *this), mLayoutTable(loadData.mLayoutCount, loadData.mLayoutKeyShift, true),
          mCollections(loadData.mCollectionReserve)
    {
        mLayoutSize = (unsigned short)loadData.mLayoutSize;
        mNumDefinitions = (unsigned short)loadData.mNumDefinitions;
        mSource = v;
        mDefinitions = loadData.mDefinitions;
        v->AddRef(mKey);

        // Fields in the layout or static data that lookups may find get a node (the node holds
        // the field's offset).
        for (unsigned int i = 0; i < mPrivates.mNumDefinitions; ++i)
        {
            const Definition &definition = mPrivates.mDefinitions[i];
            if ((definition.InLayout() || definition.IsStatic()) && !definition.IsNotSearchable())
            {
                const unsigned char flags = (unsigned char)((definition.IsArray() ? Node::kArray : 0) |
                                                            (definition.InLayout() ? Node::kLaidOut : Node::kStatic));
                mPrivates.mLayoutTable.Add(definition.GetKey(), definition.GetType(),
                                           reinterpret_cast<void *>(definition.GetOffset()), false, flags, true, NULL);
            }
        }
        Database::Get().AddClass(this);
    }

    /// Releases the vault and takes the class out of the database.
    // 0x830EBBB8
    ~ClassPrivate()
    {
        // The layout table holds offsets only: nothing to release.
        mLayoutTable.ClearForRelease();
        mSource->Release(mKey);
        Database::Get().RemoveClass(this);
    }

    // 0x830EAC88
    void AddRef() const
    {
        mLayoutTable.AddRef();
    }

    /// Drops a reference; the database deletes the class (at its next garbage collection) after
    /// the last one.
    // 0x830E8900
    void Release() const
    {
        if (mLayoutTable.Release())
            Database::Get().Delete(this);
    }

    // 0x830E55F8
    unsigned int GetRefs() const
    {
        return mLayoutTable.GetRefs();
    }

    // 0x830EACA0
    bool IsReferenced() const
    {
        return mLayoutTable.IsReferenced();
    }

    // 0x830E5600
    Vault *GetSource() const
    {
        return mSource;
    }
};

/// A record of the attribute database (AttribSys): the attributes one instance of an Attrib class holds, in a hash
/// table (mTable, which also carries the reference count: the last Release has the Database delete the collection),
/// with an optional parent collection the other attributes come from, its key, its class, the block of attribute data
/// laid out by the class (mLayout) and the Vault it was loaded from (mSource; IsDynamic when there is none).
class Collection
{
    HashMap mTable;
    const Collection *mParent;
    unsigned __int64 mKey;
    Class *mClass;
    void *mLayout;
    Vault *mSource;

public:
    // not in the binary (inline)
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    // 0x830E59A0
    static void *operator new(unsigned int bytes)
    {
        return Alloc(bytes, "Attrib::Collection");
    }

    // not in the binary (inline)
    static void operator delete(void *, void *)
    {
    }

    // 0x830E5530
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Free(ptr, bytes, "Attrib::Collection");
    }

private:
    // Private and never defined: collections are not copied (the PDB lists it as a user-declared member, no symbol in the binary).
    Collection(const Collection &);

public:
    Collection(const Collection &, unsigned __int64);

    Collection(const CollectionLoadData &, Vault *);

    Collection(Class *, const Collection *, unsigned __int64, unsigned int);

    ~Collection();

    // 0x830E3C70
    const Collection *Parent() const
    {
        return mParent;
    }

    // 0x830E3C78
    Class *ContainingClass() const
    {
        return mClass;
    }

    /// Adds a reference (who: key of the referrer, not used).
    // 0x830E3C80
    void AddRef(unsigned __int64 who) const
    {
        mTable.AddRef();
    }

    /// Drops a reference; the database deletes the collection (at its next garbage collection)
    /// after the last one.
    // 0x830E3C90
    void Release(unsigned __int64 who) const
    {
        if (mTable.Release())
            Database::Get().Delete(this);
    }

    // 0x830E5A00
    unsigned int GetRefs() const
    {
        return mTable.GetRefs();
    }

    // 0x830E4528
    bool IsReferenced() const
    {
        return mTable.IsReferenced();
    }

    /// \return  Whether the collection was made at run time (it has no source vault).
    // 0x830E9448
    bool IsDynamic() const
    {
        return mSource == NULL;
    }

    // 0x830E3CD8
    Vault *GetSource() const
    {
        return mSource;
    }

    /// \return  The key of the collection's class (0 without one).
    // 0x830E3CE0
    unsigned __int64 GetClass() const
    {
        return mClass != NULL ? mClass->GetKey() : 0;
    }

    /// \return  The key of the parent collection (0 without one).
    // 0x830E9EF0
    unsigned __int64 GetParent() const
    {
        return mParent != NULL ? mParent->GetKey() : 0;
    }

    // 0x830E3D00
    unsigned __int64 GetKey() const
    {
        return mKey;
    }

    Node *GetNode(unsigned __int64, const Collection *&) const;

    Attribute Get(const Instance &, unsigned __int64) const;

    void *GetData(unsigned __int64, unsigned int) const;

    // 0x830E9458
    void *GetLayout() const
    {
        return mLayout;
    }

    unsigned int LocalCount() const;

    unsigned int LayoutCount() const;

    unsigned int Count() const;

    bool Contains(unsigned __int64) const;

    unsigned __int64 FirstKey(bool &) const;

    unsigned __int64 NextKey(unsigned __int64, bool &) const;

    void SetParent(unsigned __int64);

    bool AddAttribute(unsigned __int64, unsigned int);

    bool CopyAttribute(unsigned __int64, const Collection &);

    bool RemoveAttribute(unsigned __int64);

    void Reserve(unsigned int);

    // 0x830E9460
    unsigned int Capacity() const
    {
        return mTable.Capacity();
    }

    unsigned int TableCount() const;

    unsigned int WorstCollision() const;

    Node *GetNodeAtIndex(unsigned int) const;

    void Clear();

    void Clean() const;

    void FreeNodeData(bool, void *, bool, const TypeDesc &);

    void Delete() const;
};

/**
  \brief The key after index in a hash table (HashMap, ClassTable, CollectionHashMap).
  \param v      The table.
  \param index  Node index to scan from (exclusive).
  \return       The key of the next node holding one, or 0 when there is none.
*/
// 0x830E66E8: ScanForValidKey<Attrib::ClassTable>
// 0x830EB358: ScanForValidKey<Attrib::ClassPrivate::CollectionHashMap>
// 0x830F2E18: ScanForValidKey<Attrib::HashMap>
template <typename T>
unsigned __int64 ScanForValidKey(const T &v, unsigned int index)
{
    index = v.GetNextValidIndex(index);
    if (v.ValidIndex(index))
        return v.GetKeyAtIndex(index);
    return 0;
}

} // namespace Attrib

#endif // ATTRIBSYS_RUNTIME_COMMON_ATTRIBPRIVATE_H
