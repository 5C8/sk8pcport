// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The attribute system ("Attrib") runtime: attribute values (Attribute, TAttrib), instances of
/// database collections (Instance, RefSpec), the database itself (Database), field and type
/// descriptions (Definition, TypeDesc) and binary blobs (Blob).
///
/// Every attribute system class allocates through Attrib::Alloc/Attrib::Free, which account the
/// bytes and forward to the allocator the game supplies (Sk8::UserAttribAlloc/UserAttribFree).

#ifndef ATTRIBSYS_RUNTIME_ATTRIBSYS_H
#define ATTRIBSYS_RUNTIME_ATTRIBSYS_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

#include "attribsys/runtime/attribhash.h"
#include "attribsys/reflection/parser.h"
#include "user/attribuserinclude.h"     // the game's allocator hooks (Sk8::UserAttribAlloc/UserAttribFree)







// The hash map the class table is (attribsys/runtime/vechashmap.h); Class lets it delete classes.
template <typename KeyType, typename T, typename TablePolicy, bool kOwnsValues, int kMaxCollision>
class VecHashMap;

namespace Attrib {

class Array;
class Attribute;
class AttributeIterator;
class Class;
class ClassPrivate;
class Collection;
class Database;
class DatabasePrivate;
class ExportManager;
class Instance;
class ITypeHandler;
class Node;
class RefSpec;
class TypeDesc;

namespace Gen {
class GenericAccessor;
}

/// Adds bytes to (add) or removes them from (!add) the running total of attribute system memory,
/// and keeps the peak.
void AllocationAccounting(unsigned int bytes, bool add);

/// A zero-filled data area at least bytes bytes long: what a lookup returns for a missing attribute.
const void *DefaultDataArea(unsigned int bytes);

/// The 64-bit key of a name (Jenkins' 64-bit hash): attribute, class and collection keys.
unsigned __int64 StringToKey(const char *name);

/// The key of the first len characters of a name.
unsigned __int64 StringToKey(const char *name, unsigned int len);

/// The key of the name in lower case.
unsigned __int64 StringToLowerCaseKey(const char *name);

/// The ID of an asset name (its key).
unsigned __int64 StringToAssetID(const char *name);

/// The collection collectionKey of the class classKey, or NULL when the class or collection is not loaded.
const Collection *FindCollection(unsigned __int64 classKey, unsigned __int64 collectionKey);

/// The key of the collection.
unsigned __int64 GetCollectionKey(const Collection *collection);

/// The key of the collection's class.
unsigned __int64 GetCollectionClassKey(const Collection *collection);

/**
  \brief Allocates attribute system memory from the game's allocator.
  \param bytes  Size of the block; 0 allocates nothing.
  \param name   Debug name of the allocation.
  \return       The block, or NULL when bytes is 0.
*/
// 0x827A64D0
inline void *Alloc(unsigned int bytes, const char *name)
{
    AllocationAccounting(bytes, true);
    if (bytes != 0)
        return Sk8::UserAttribAlloc(bytes, name);
    else
        return NULL;
}

/**
  \brief Frees attribute system memory allocated with Alloc.
  \param ptr    The block (may be NULL).
  \param bytes  Its size, as allocated.
  \param name   Debug name of the allocation.
*/
// 0x830A2DB8
inline void Free(void *ptr, unsigned int bytes, const char *name)
{
    AllocationAccounting(bytes, false);
    if (ptr != NULL && bytes != 0)
        Sk8::UserAttribFree(ptr, bytes, name);
}

/// Handler of one attribute value type: retains, clones, cleans and releases values (implemented
/// by the generated type handlers of generated/attribsys/codegen.h, found through TypeDesc::Lookup).
class ITypeHandler
{
public:
    virtual ~ITypeHandler();

    virtual void *Retain(void *obj) = 0;

    virtual void *Clone(void *obj) = 0;

    virtual void Clean(void *obj) = 0;

    virtual void Release(void *obj) = 0;
};

/// One attribute of an instance: a typed value (or array of values) found through the instance's
/// collection, with a direct pointer to the data when it has one.
class Attribute
{
    const Instance *mInstance;
    const Collection *mCollection;
    Node *mInternal;
    void *mDataPointer;         ///< The value itself, when the attribute is a single value held directly.

    // Collection::Get makes attributes of its nodes (as in AttribSys 1.0.8.5's attribsys.h).
    friend class Collection;
    Attribute(const Instance &, const Collection *, Node *);

public:
    Attribute();

    Attribute(const Attribute &);

    ~Attribute();

    const Attribute &operator=(const Attribute &);

    bool operator==(const Attribute &) const;

    bool operator!=(const Attribute &) const;

    bool IsValid() const;

    bool IsInherited() const;

    bool IsMutable() const;

    unsigned __int64 GetKey() const;

    unsigned __int64 GetType() const;

    const Instance *GetInstance() const;

    const Collection *GetCollection() const;

    unsigned int GetSize() const;

    unsigned int GetLength() const;

    bool SetLength(unsigned int);

    const void *GetDataAddress() const;

    void SendChangeMsg() const;

    Node *GetInternal() const;

    /**
      \brief Copies element index of the attribute into result.
      \param index   Element index (0 for a single value).
      \param result  Receives the element; unchanged when there is none.
      \return        true when the element exists.
    */
    // 0x830A54C8: Get<const char *>
    template <typename T>
    bool Get(unsigned int index, T &result) const
    {
        const void *element = GetElementPointer(index);
        if (element == NULL)
            return false;
        result = *static_cast<const T *>(element);
        return true;
    }

    template <typename T>
    const T &Get(unsigned int index) const;

protected:
    /**
      \brief The address of element index of the attribute's data.
      \param index  Element index; a value held directly has only element 0.
      \return       The element, or NULL when there is none.
    */
    // 0x8290CC68
    void *GetElementPointer(unsigned int index) const
    {
        // This block order is the one every inlined Get<T> in the binary has (game62).
        if (mDataPointer != NULL)
        {
            if (index != 0)
                return NULL;
            return mDataPointer;
        }
        return GetInternalPointer(index);
    }

private:
    void *GetInternalPointer(unsigned int) const;

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);
};

/// An Attribute whose values are known to be of type TYPE.
template <typename TYPE>
class TAttrib : private Attribute
{
    typedef TYPE TypeOf;

    TAttrib(unsigned __int64, Instance &, Collection *, Node *);

public:
    // 0x82921FD0: TAttrib<float>
    // 0x82922068: TAttrib<Sk8::PointNegGraphData4>
    TAttrib()
    {
    }

    // 0x829220A8: TAttrib<Sk8::PointNegGraphData4>
    TAttrib(const TAttrib<TYPE> &src)
        : Attribute(src)
    {
    }

    // 0x829220E8: TAttrib<Sk8::PointNegGraphData4>
    TAttrib(const Attribute &src)
        : Attribute(src)
    {
    }

    const Attribute &GetBase() const;

    /// The untyped attribute.
    // 0x82922138: TAttrib<float>
    Attribute &GetBase()
    {
        return *this;
    }

    /// Refers to the attribute src (no type check).
    // 0x82929080: TAttrib<float>
    const TAttrib<TYPE> &operator=(const Attribute &src)
    {
        Attribute::operator=(src);
        return *this;
    }

    // The untyped queries stay available on the typed attribute (as in AttribSys 1.0.8.5).
    using Attribute::IsValid;
    using Attribute::IsInherited;
    using Attribute::IsMutable;
    using Attribute::GetKey;
    using Attribute::GetType;
    using Attribute::GetInstance;
    using Attribute::GetLength;
    using Attribute::SetLength;
    using Attribute::SendChangeMsg;

    unsigned int GetSize() const;

    bool Get(unsigned int, TYPE &) const;

    const TYPE &Get(unsigned int) const;

    bool Set(unsigned int, const TYPE &);

    const TYPE *Locate() const;

private:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);
};

/// Iterates over the attribute keys of a collection: its own attributes first, then those of its
/// class layout.
class AttributeIterator
{
    unsigned __int64 mCurrentKey;
    const Collection *mCollection;
    bool mInLayout;

public:
    AttributeIterator(const Collection *);

    /// \return  The key the iterator is on (0 once it has passed the last one).
    // 0x830F2A58
    unsigned __int64 GetKey() const
    {
        return mCurrentKey;
    }

    /// \return  Whether the iterator is on an attribute.
    // 0x830F2A60
    bool Valid()
    {
        return mCurrentKey != 0;
    }

    bool Advance();
};

/// An instance of a database class: a view of one collection (and its parents) through which
/// attributes are looked up, optionally with a cached layout (the collection's fixed-layout data).
class Instance
{
public:
    enum Flags
    {
        kDynamic = 1,   ///< The instance owns a dynamic collection of its own.
    };

private:
    // Attributes read their instance's collection and layout (as in AttribSys 1.0.8.5).
    friend class Attribute;

    const Collection *mCollection;
    void *mLayoutPtr;
    unsigned int mMsgPort;
    unsigned int mFlags;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    Instance(const RefSpec &, unsigned int);

    Instance(const Collection *, unsigned int);

    Instance(const Instance &);

    ~Instance();

    const Instance &operator=(const Instance &);

    // Inline: neither the final map nor the PDB-derived sources have an out-of-line copy, while
    // cChallengeCharacterManager::TestBBoxAgainstTree compares two instances (entity vs the
    // security guard). Two instances are equal when they view the same collection.
    bool operator==(const Instance &rhs) const
    {
        return mCollection == rhs.mCollection;
    }

    bool operator!=(const Instance &rhs) const
    {
        return mCollection != rhs.mCollection;
    }

    unsigned __int64 GetClass() const;

    unsigned __int64 GetCollection() const;

    unsigned __int64 GetParent() const;

    void SetParent(unsigned __int64);

    /// Whether the instance refers to a collection.
    // 0x827F4550
    bool IsValid() const
    {
        return mCollection != NULL;
    }

    /// Whether the instance owns a dynamic collection.
    // 0x830E9410
    bool IsDynamic() const
    {
        return (mFlags & kDynamic) != 0;
    }

    /// The instance's own dynamic collection, or NULL when it has none.
    // 0x830E9420
    Collection *GetDynamicCollection() const
    {
        return IsDynamic() ? const_cast<Collection *>(mCollection) : NULL;
    }

    const Collection *GetConstCollection() const;

    const Collection *GetParentCollection() const;

    Attribute Get(unsigned __int64) const;

    bool Lookup(unsigned __int64, Attribute &) const;

    bool Contains(unsigned __int64) const;

    AttributeIterator Iterator() const;

    unsigned int LocalAttribCount() const;

    bool Add(unsigned __int64, unsigned int);

    bool Remove(unsigned __int64);

    const Gen::GenericAccessor *operator->() const;

    Gen::GenericAccessor *operator->();

    void Change(const RefSpec &);

    void Change(const Collection *);

    void ChangeWithDefault(const RefSpec &);

    bool Modify(unsigned __int64, unsigned int);

    void Unmodify();

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Reserve(unsigned int);

    void Flatten();

    void Clone(const Instance &);

    void Merge(const Instance &);

    unsigned int GetMsgPort() const;

    void SetMsgPort(unsigned int);

protected:
    bool ModifyInternal(unsigned __int64, unsigned __int64, unsigned int);

    unsigned __int64 GUKeyInternal(unsigned __int64, const char *) const;

    const void *GetAttributePointer(unsigned __int64, unsigned int) const;

    void SetDefaultLayout(unsigned int bytes) const;

    /// The instance's layout data (see SetDefaultLayout).
    // 0x827F4570
    void *GetLayoutPointer() const
    {
        return mLayoutPtr;
    }

private:
    void MergeCollection(Collection *, const Instance &, const Collection *, bool);

    void LockReleased() const;
};

/// The definition of one field of a database class: its key, type, place in the class layout,
/// size, array capacity and flags.
class Definition
{
public:
    enum Flags
    {
        kArray = 1,             ///< The field is an array (up to mMaxCount elements).
        kInLayout = 2,          ///< The field lives in the class's fixed layout.
        kIsBound = 4,
        kIsNotSearchable = 8,
        kIsStatic = 16,         ///< One value shared by every collection of the class.
    };

private:
    unsigned __int64 mKey;
    unsigned __int64 mType;
    unsigned short mOffset;
    unsigned short mSize;
    unsigned short mMaxCount;
    unsigned char mFlags;       ///< Flags.
    unsigned char mAlignment;

public:
    // The library's inline accessors below were emitted out of line in its objects (unreferenced
    // copies); the addresses are those copies.

    // 0x830E5150
    unsigned __int64 GetKey() const { return mKey; }

    // 0x830E5158
    unsigned __int64 GetType() const { return mType; }

    // 0x830F2A80
    unsigned int GetSize() const { return mSize; }

    unsigned int GetAlignment() const;

    // 0x830EABE0
    unsigned int GetMaxCount() const { return mMaxCount; }

    // 0x830E5160
    unsigned int GetOffset() const { return mOffset; }

    /// Whether the field is an array.
    // 0x82B2B210
    bool IsArray() const
    {
        return (mFlags & kArray) != 0;
    }

    /// Whether the field lives in the class's layout.
    // 0x830E57A8
    bool InLayout() const { return GetFlag(kInLayout); }

    bool IsBound() const;

    // 0x830E57B8
    bool IsStatic() const { return GetFlag(kIsStatic); }

    // 0x830E57C8
    bool IsNotSearchable() const { return GetFlag(kIsNotSearchable); }

    /// Definitions are sorted by key (Class::GetDefinition searches them with lower_bound).
    // 0x830EABE8
    bool operator<(const Definition &rhs) const { return mKey < rhs.mKey; }

private:
    // Class looks definitions up by key with a key-only Definition.
    friend class Class;

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x830EAC08
    Definition(unsigned __int64 key) : mKey(key) {}

    /// Whether any of the flags f is set.
    // 0x82B23A78
    bool GetFlag(unsigned int f) const
    {
        return (mFlags & f) != 0;
    }
};

/// An attribute class: its key, definitions and the table of its collections (the data lives in
/// ClassPrivate, the class this one is the base of; attribsys/runtime/common/attribprivate.h).
class Class
{
public:
    /// Allocation, growth and indexing of the collection tables (defined in attribprivate.h).
    class TablePolicy;

    // The class table compiles VecHashMap::Clear's delete of its values (it does not own them).
    friend class ::VecHashMap<unsigned __int64, Class, TablePolicy, false, 16>;

    friend class DatabasePrivate;
    friend class Database;
    friend class Collection;
    friend class Instance;
    friend class ClassPrivate;
    friend class EditRecord;    // live link edits add and remove collections
    friend void *GetCollectionStaticData(const Collection *);

private:
    unsigned __int64 mKey;
    ClassPrivate &mPrivates;

public:
    void AddRef(unsigned __int64) const;

    void Release(unsigned __int64) const;

    bool IsReferenced() const;

    // 0x830E3C10
    unsigned __int64 GetKey() const
    {
        return mKey;
    }

    const Definition *GetDefinition(unsigned __int64) const;

    unsigned int GetNumDefinitions() const;

    unsigned __int64 GetFirstDefinition() const;

    unsigned __int64 GetNextDefinition(unsigned __int64) const;

    const Collection *GetCollection(unsigned __int64) const;

    const Collection *GetCollectionWithDefault(unsigned __int64) const;

    unsigned int GetNumCollections() const;

    unsigned __int64 GetFirstCollection() const;

    unsigned __int64 GetNextCollection(unsigned __int64) const;

    void Reserve(unsigned int);

    void SetTableBuffer(void *, unsigned int);

    unsigned int GetTableNodeSize() const;

private:
    // not in the binary (inline)
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    // not in the binary (inline)
    static void *operator new(unsigned int bytes)
    {
        return Alloc(bytes, "Attrib::Class");
    }

    // not in the binary (inline)
    static void operator delete(void *, void *)
    {
    }

    // 0x830E4CD8
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Free(ptr, bytes, "Attrib::Class");
    }

    Class(unsigned __int64, ClassPrivate &);

    ~Class();

    void Delete() const;

    bool AddCollection(Collection *);

    bool RemoveCollection(Collection *);

    void *AllocLayout() const;

    void *CloneLayout(void *) const;

    void CopyLayout(void *, void *) const;

    void FreeLayout(void *) const;
};

/// The attribute database: the registry of classes (and through them collections) and of the
/// attribute types. There is one, reached through Get().
class Database
{
    DatabasePrivate &mPrivates;
    static Database *sThis;

public:
    /// The database.
    // 0x8290CC98
    static Database &Get()
    {
        return *sThis;
    }

    static bool IsInitialized();

    static ExportManager &GetExportPolicies();

    static void ReleaseExportPolicies();

    Class *GetClass(unsigned __int64) const;

    unsigned int GetNumClasses() const;

    unsigned __int64 GetFirstClass() const;

    unsigned __int64 GetNextClass(unsigned __int64) const;

    unsigned int GetNumIndexedTypes() const;

    const TypeDesc &GetIndexedTypeDesc(unsigned short) const;

    const TypeDesc &GetTypeDesc(unsigned __int64) const;

    unsigned __int64 AddType(const char *, unsigned int);

    void CollectGarbage();

    void DumpContents(unsigned __int64) const;

private:
    // not in the binary (inline)
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    // not in the binary (inline)
    static void *operator new(unsigned int bytes)
    {
        return Alloc(bytes, "Attrib::Database");
    }

    // not in the binary (inline)
    static void operator delete(void *, void *)
    {
    }

    // 0x830E4748
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Free(ptr, bytes, "Attrib::Database");
    }

    Database(DatabasePrivate &);

    virtual ~Database();

    // Classes and collections have the database delete them on their last Release; a class's
    // data adds and removes it, the database data and its export policy make the database.
    friend class Class;
    friend class Collection;
    friend class ClassPrivate;
    friend class DatabasePrivate;
    friend class DatabaseExportPolicy;

    void Delete(const Collection *);

    void Delete(const Class *);

    bool AddClass(Class *);

    void RemoveClass(const Class *);
};

/// An attribute type: its hashed name, name, size, index among the indexed types, and the handler
/// that copies/compares/frees values of the type.
class TypeDesc
{
    unsigned __int64 mType;
    const char *mName;
    unsigned int mSize;
    unsigned int mIndex;
    ITypeHandler *mHandler;

    // The database makes the types (its type set and indexed types) with the private constructors.
    friend class Database;
    friend class DatabasePrivate;

public:
    // 0x830E4288
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static unsigned __int64 NameToType(const char *name);

    static ITypeHandler *Lookup(unsigned __int64 t);

private:
    /// A type of the database: its key is its name's, its handler the one registered for it.
    // 0x830E4338
    TypeDesc(const char *name, unsigned int size, unsigned int index)
        : mType(NameToType(name)), mName(name), mSize(size), mIndex(index), mHandler(Lookup(mType))
    {
    }

    /// The type 0 (no type): no name (an empty string), no size, no handler.
    // 0x830E4D40
    TypeDesc() : mType(0), mName(""), mSize(0), mIndex(0), mHandler(NULL)
    {
    }

    /// A key-only type to look types up by (the database's type set is ordered by key).
    // 0x830E42E8
    TypeDesc(unsigned __int64 t) : mType(t), mName(NULL), mSize(0), mIndex(0), mHandler(Lookup(t))
    {
    }

public:
    // 0x830E4290
    TypeDesc(const TypeDesc &src)
        : mType(src.mType), mName(src.mName), mSize(src.mSize), mIndex(src.mIndex), mHandler(src.mHandler)
    {
    }

    /// Types are ordered by key.
    // 0x830E42C0
    bool operator<(const TypeDesc &rhs) const
    {
        return mType < rhs.mType;
    }

    /// The type's hashed name.
    // 0x830E42E0
    unsigned __int64 GetType() const
    {
        return mType;
    }

    /// The type's name.
    // 0x83777EA8
    const char *GetName() const
    {
        return mName;
    }

    // 0x830EA230
    unsigned int GetSize() const
    {
        return mSize;
    }

    // 0x830E5168
    unsigned short GetIndex() const
    {
        return (unsigned short)mIndex;
    }

    // 0x830EA238
    ITypeHandler *GetHandler() const
    {
        return mHandler;
    }
};

/// A reference to a collection by class key and collection key, with the collection pointer
/// cached once it has been looked up (and released again by Clean).
class RefSpec
{
    unsigned __int64 mClassKey;
    unsigned __int64 mCollectionKey;
    const Collection *mCollectionPtr;   ///< The looked-up collection, or NULL.

public:
    static void *operator new(unsigned int, void *);

    // 0x827A6540
    static void *operator new(unsigned int bytes)
    {
        return Alloc(bytes, "Attrib::RefSpec");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    RefSpec(unsigned __int64);

    RefSpec(const RefSpec &);

    /// A reference to the collection collectionKey of the class classKey.
    // 0x82EE5BF8
    RefSpec(unsigned __int64 classKey, unsigned __int64 collectionKey)
        : mClassKey(classKey)
        , mCollectionKey(collectionKey)
        , mCollectionPtr(NULL)
    {
    }

    /// A null reference.
    // 0x828BD940
    RefSpec()
        : mClassKey(0)
        , mCollectionKey(0)
        , mCollectionPtr(NULL)
    {
    }

    // 0x827A51F0
    ~RefSpec()
    {
        if (mCollectionPtr != NULL)
            Clean();
    }

    /// Releases the cached collection, then copies the keys and shares (references) other's collection.
    const RefSpec &operator=(const RefSpec &other);

    void SetCollection(const Collection *);

    void SetCollection(unsigned __int64);

    bool operator==(const RefSpec &) const;

    bool operator!=(const RefSpec &) const;

    bool operator<(const RefSpec &) const;

    const Class *GetClass() const;

    const Collection *GetCollection() const;

    const Collection *GetCollectionWithDefault() const;

    // 0x829B2970
    unsigned __int64 GetClassKey() const
    {
        return mClassKey;
    }

    // 0x828BD960
    unsigned __int64 GetCollectionKey() const
    {
        return mCollectionKey;
    }

    void Clean() const;
};

/// A block of binary data held by an attribute.
class Blob
{
    unsigned int mSize;
    const void *mData;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    Blob(unsigned int, const void *);

    Blob();

    // 0x83777EB0
    unsigned int GetSize() const
    {
        return mSize;
    }

    // 0x83777EB8
    const void *GetData() const
    {
        return mData;
    }

    bool operator==(const Blob &) const;

    bool operator!=(const Blob &) const;
};

/// Header in front of an array attribute in a class layout (_Array_<name> in the generated layout
/// structs): the Array header itself; GetLength gives the element count.
class Private
{
    unsigned char mData[8];

public:
    unsigned int GetLength() const;

    // not in the binary (inline, as in AttribSys 1.0.8.5)
    Array *ToArray()
    {
        return reinterpret_cast<Array *>(this);
    }

    // 0x830E3C18
    const Array *ToArray() const
    {
        return reinterpret_cast<const Array *>(this);
    }
};

/**
  \brief Element index of the attribute as a T.
  \param index  Element index (0 for a single value).
  \return       The element, or a zero T (from the default data area) when there is none.
*/
// 0x829B4D98: Get<bool>
// 0x82ACE700: Get<const char *>
// 0x82AD5E70: Get<float>
// 0x82EEE5A0: Get<int>
// 0x8377A8C8: Get<char>
// 0x8377A918: Get<Attrib::RefSpec>
// 0x8377B100: Get<double>
// 0x8377B150: Get<__int64>
// 0x8377B1A0: Get<short>
// 0x8377B1F0: Get<signed char>
// 0x8377B240: Get<unsigned __int64>
// 0x8377B290: Get<unsigned int>
// 0x8377B2E0: Get<unsigned short>
// 0x8377B330: Get<unsigned char>
// 0x8392E2B8: Get<char *>
// 0x82EEE540: Get<Sk8::Render::tTechniqueData>
// 0x82FA6F60: Get<Sk8::Challenge::tTriggerVolumeInstanceID>
// 0x82FA6FC0: Get<Sk8::Scene::eSceneType>
// 0x82FA7020: Get<Sk8::Challenge::tLocationID>
// 0x82FA7080: Get<Sk8::Challenge::tCameraPanInfo>
// 0x82FA70E0: Get<Sk8::Challenge::tTrickSequenceInfo>
// 0x82FA7140: Get<Sk8::Challenge::tTrickTypeBonus>
// 0x82FA71A0: Get<Sk8::PointNegGraphData4>
// 0x82FA7200: Get<Sk8::PointNegGraphData8>
// 0x82FA7260: Get<Sk8::PointNegGraphData16>
// 0x82FA72C0: Get<Sk8::Challenge::tFollowTheLeaderWarningInfo>
// 0x82FA7320: Get<Sk8::Challenge::tFilmMeasurementObjective>
// 0x82FA7380: Get<Sk8::FE::eSk8HUDSkateShopType>
// 0x82FA73E0: Get<Sk8::Audio::eSk8Spch_Announcer_ID>
// 0x82FA7440: Get<Sk8::FE::eSk8HUDTeleporterType>
// 0x82FA74A0: Get<Sk8::FE::eSk8HUDTrainStationType>
// 0x82FA7500: Get<Sk8::Challenge::tRoundPaths>
// 0x82FA7560: Get<Sk8::Challenge::tSpeechInfo>
// 0x82FA75C0: Get<Sk8::Challenge::tFollowMeSpeechInfo>
// 0x82FA7620: Get<Sk8::Challenge::tOwnSpotSpeechInfo>
// 0x82FA7680: Get<Sk8::Challenge::tContextSpeechInfo>
// 0x82FA76E0: Get<WorldPainter::eLayerID>
// 0x82FA7740: Get<Sk8::Challenge::tSpectatorSpawnInfo>
// 0x82FA7A38: Get<ChallengePrereq::eChallengeLevel>
// 0x82FA7A98: Get<Sk8::Challenge::eFilmChallengeType>
// 0x82FA7AF8: Get<Sk8::Score::ETrickType>
// 0x82FA7B58: Get<Sk8::Challenge::eSkateChallengeType>
// 0x82FA7BB8: Get<Sk8::Challenge::eChallengeTypes>
// 0x82FA7C18: Get<Sk8::Challenge::ePhotoChallengePhotoType>
// 0x82FA7C78: Get<Sk8::Scene::eNISChallengeNotification>
// 0x82FA7CD8: Get<Sk8::BE::ObjectiveType>
// 0x830729B0: Get<Anim::tAnimClipBlock>
// 0x83072D78: Get<Anim::tAnimTransitionInfo>
// 0x83073AC0: Get<Anim::tAnimBranchInfo>
// 0x8395A288: Get<cDepthStateDefinition>
// 0x8395A2E0: Get<cBlendStateDefinition>
// 0x8395A338: Get<cRasterizerStateDefinition>
// 0x8395A390: Get<cSamplerStateDefinition>
template <typename T>
inline const T &Attribute::Get(unsigned int index) const
{
    const T *element = static_cast<const T *>(GetElementPointer(index));
    if (element != NULL)
        return *element;
    return *static_cast<const T *>(DefaultDataArea(sizeof(T)));
}

/// The address of the attribute's data (its first element).
// 0x8392DB80
inline const void *Attribute::GetDataAddress() const
{
    if (mDataPointer != NULL)
        return mDataPointer;
    else
        return GetInternalPointer(0);
}

/**
  \brief Element index of the attribute.
  \param index  Element index (0 for a single value).
  \return       The element, or a zero TYPE (from the default data area) when there is none.
*/
// 0x82922218: TAttrib<Sk8::PointNegGraphData4>
// 0x82922308: TAttrib<float>
template <typename TYPE>
inline const TYPE &TAttrib<TYPE>::Get(unsigned int index) const
{
    const TYPE *element = static_cast<const TYPE *>(GetElementPointer(index));
    if (element != NULL)
        return *element;
    return *static_cast<const TYPE *>(DefaultDataArea(sizeof(TYPE)));
}

/**
  \brief Points the instance's layout at the default (zero) data area when it has no layout, so
         layout reads of an instance without one see zeros.
  \param bytes  Size of the class's layout.
*/
// 0x827F4580
inline void Instance::SetDefaultLayout(unsigned int bytes) const
{
    if (mLayoutPtr == NULL)
        const_cast<Instance *>(this)->mLayoutPtr = const_cast<void *>(DefaultDataArea(bytes));
}

/// The collection the instance refers to.
// 0x829B2980
inline const Collection *Instance::GetConstCollection() const
{
    return mCollection;
}

/// Attribute type keys (Attribute::GetType): Attrib::StringToKey of the EA::Reflection type name.
namespace TypeName {

const unsigned __int64 EA_Reflection_Bool = 0x15C52CB4069556A3ULL;      // EA::Reflection::Bool
const unsigned __int64 EA_Reflection_Char = 0x17DD86DCD2F4252FULL;      // EA::Reflection::Char
const unsigned __int64 EA_Reflection_Int8 = 0x59994C8B5C4040D5ULL;      // EA::Reflection::Int8
const unsigned __int64 EA_Reflection_UInt8 = 0xC1FFB0AC6F9836A8ULL;     // EA::Reflection::UInt8
const unsigned __int64 EA_Reflection_Int16 = 0x67EA4FB28BCCDD3BULL;     // EA::Reflection::Int16
const unsigned __int64 EA_Reflection_UInt16 = 0x008A1E631DA7B4DCULL;    // EA::Reflection::UInt16
const unsigned __int64 EA_Reflection_Int32 = 0x20E3372771C4CC16ULL;     // EA::Reflection::Int32
const unsigned __int64 EA_Reflection_UInt32 = 0x48A9CBC2C7799374ULL;    // EA::Reflection::UInt32
const unsigned __int64 EA_Reflection_Int64 = 0x6D80B94E27A15E1EULL;     // EA::Reflection::Int64
const unsigned __int64 EA_Reflection_UInt64 = 0xD42977C30C2B1007ULL;    // EA::Reflection::UInt64
const unsigned __int64 EA_Reflection_Float = 0xE22228FBB3C209D8ULL;     // EA::Reflection::Float
const unsigned __int64 EA_Reflection_Double = 0x183868503BFFC899ULL;    // EA::Reflection::Double
const unsigned __int64 EA_Reflection_Text = 0x4657A686D9F1A95EULL;      // EA::Reflection::Text
const unsigned __int64 EA_Reflection_Reference = 0xF87715F09C6B367DULL; // EA::Reflection::Reference

} // namespace TypeName
} // namespace Attrib

#endif // ATTRIBSYS_RUNTIME_ATTRIBSYS_H
