// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Database: the registry of the loaded attribute classes and types (DatabasePrivate), the
/// export policies that create and destroy the database, its classes and its collections as
/// vaults load and unload, and the deferred deletion ("garbage collection") of released classes
/// and collections.
/// AttribSys.lib shipped without debug info: this file was rebuilt from the binary (its layout and
/// the names of statics and locals are reconstructions; parameter, local and static names follow
/// the Skate 2 PDB's AttribSys 2.1.1.4 and Skate It's AttribSys 2.0.0.8, whose definition order this
/// file keeps). The classes local to this file have their members in the class bodies (the linker
/// map flags all of them inline).

#include "attribsys/runtime/attribsys.h"
#include "attribsys/runtime/attribloadandgo.h"
#include "attribprivate.h"

#include <string.h>

#include "EASTL/algorithm.h"
#include "EASTL/list.h"
#include "EASTL/set.h"
#include "EASTL/vector.h"

// Attrib::ClassStaticDesc (the game's table of class static data) is declared in the generated
// code for now; its AttribSys header is not known.
#include "generated/attribsys/codegen.h"

namespace Attrib {

/// Allocates a collection table from the game's attribute allocator (not accounted).
// 0x830E4498
inline void *TableAllocFunc(unsigned int bytes)
{
    return Sk8::UserAttribAlloc(bytes, "Attrib::CollectionHashMap");
}

/// Frees a table allocated with TableAllocFunc.
// 0x830E44A8
inline void TableFreeFunc(void *ptr, unsigned int bytes)
{
    Sk8::UserAttribFree(ptr, bytes, "Attrib::CollectionHashMap");
}

/// The database's table of classes, by class key (it does not own them).
class ClassTable : public VecHashMap<unsigned __int64, Class, Class::TablePolicy, false, 16>
{
public:
    // 0x830E7A58
    ClassTable(unsigned int reservationSize)
        : VecHashMap<unsigned __int64, Class, Class::TablePolicy, false, 16>(reservationSize)
    {
    }
};

/// The indexed types (Database::GetIndexedTypeDesc), pointers into the type set.
class TypeDescPtrVec : public eastl::vector<const TypeDesc *>
{
};

/// The database's types, ordered by type key.
class TypeTable : public eastl::set<TypeDesc>
{
};

/// Collections released for good, deleted by the next garbage collection.
class CollectionList : public eastl::list<const Collection *>
{
};

/// Classes released for good, deleted by the next garbage collection.
class ClassList : public eastl::list<const Class *>
{
};

/// The data of the database behind Database: classes, types, and what is waiting to be deleted.
class DatabasePrivate : public Database
{
public:
    ClassTable mClasses;
    unsigned int mNumCompiledTypes;         ///< The vault's types plus type 0.
    TypeDescPtrVec mCompiledTypes;
    TypeTable mTypes;
    CollectionList mGarbageCollections;
    ClassList mGarbageClasses;

    // not in the binary (inline)
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    // 0x830E4D70
    static void *operator new(unsigned int bytes)
    {
        return Alloc(bytes, "Attrib::DatabasePrivate");
    }

    // not in the binary (inline)
    static void operator delete(void *, void *)
    {
    }

    // 0x830E9190
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Free(ptr, bytes, "Attrib::DatabasePrivate");
    }

    /**
      \brief The database of a loaded database record: room for its classes, and its types (type 0
      first, then the record's types in order) as the indexed types.
      \param loadData  The database record; the type sizes follow it, the names are consecutive
                       strings at mTypenames.
    */
    // 0x830E8F10
    DatabasePrivate(const DatabaseLoadData &loadData)
        : Database(*this), mClasses(loadData.mNumClasses)
    {
        mClasses.Reserve(loadData.mNumClasses);
        mNumCompiledTypes = loadData.mNumTypes + 1;
        mCompiledTypes.reserve(mNumCompiledTypes);
        DefaultDataArea(loadData.mDefaultDataSize);

        // Index 0 is the type 0 (what lookups of an unknown type get).
        mCompiledTypes.push_back(&*mTypes.insert(TypeDesc()).first);

        const char *name = loadData.mTypenames;
        const unsigned int *sizes = loadData.GetTypeSizes();
        for (unsigned int i = 0; i < loadData.mNumTypes; ++i)
        {
            mCompiledTypes.push_back(&*mTypes.insert(TypeDesc(name, sizes[i], mCompiledTypes.size())).first);
            name += strlen(name) + 1;
        }
    }

    // 0x830E9258
    virtual ~DatabasePrivate()
    {
        mTypes.clear();
        mCompiledTypes.clear();
    }

    /**
      \brief Queues obj for deletion at the next garbage collection (once).
      \param bag  The queue of obj's kind.
    */
    // 0x830E8420: <Collection>
    // 0x830E8480: <Class>
    template <typename T>
    static void QueueForDelete(const T *obj, eastl::list<const T *> &bag)
    {
        if (eastl::find(bag.begin(), bag.end(), obj) == bag.end())
            bag.push_back(obj);
    }

    /**
      \brief Empties a deletion queue, deleting what is still unreferenced (a class or collection
      referenced again since it was queued stays).
      \param bag  The queue.
    */
    // 0x830E7F68: <Collection>
    // 0x830E7FF8: <Class>
    template <typename T>
    static void CollectGarbageBag(eastl::list<const T *> &bag)
    {
        for (typename eastl::list<const T *>::iterator iter = bag.begin(); iter != bag.end(); iter = bag.begin())
        {
            const T *obj = *iter;
            if (!obj->IsReferenced())
                obj->Delete();
            bag.pop_front();
        }
    }
};

/// Set when the database's vault deinitializes: the next garbage collection deletes the database.
static bool gDatabaseSelfDestruct;

// 0x8459719C
Database *Database::sThis;

/// Export policy of a vault's database record: makes the database (there is one).
class DatabaseExportPolicy : public IExportPolicy
{
public:
    // not in the binary (inline)
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    // 0x830E4540
    static void *operator new(unsigned int bytes)
    {
        return Alloc(bytes, "Attrib::DatabaseExportPolicy");
    }

    // not in the binary (inline)
    static void operator delete(void *, void *)
    {
    }

    // 0x830E4DD0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Free(ptr, bytes, "Attrib::DatabaseExportPolicy");
    }

    // 0x830E4E38
    virtual bool IsExported(const unsigned __int64 &type)
    {
        return true;
    }

    /**
      \brief Makes the database of the record and exports it from the vault (which the database
      references).
      \param data  The DatabaseLoadData record.
    */
    // 0x830E9378
    virtual void Initialize(Vault &v, const unsigned __int64 &type, const unsigned __int64 &id, void *data,
                            unsigned int bytes)
    {
        Database::sThis = new DatabasePrivate(*static_cast<const DatabaseLoadData *>(data));
        v.AddRef(type);
        v.Export(type, id, Database::sThis, 0);
    }

    // 0x830E4E40
    virtual bool AnyReferences(const Vault &v)
    {
        return false;
    }

    /// \return  Whether the exported database still has classes.
    // 0x830E50D0
    virtual bool IsReferenced(const Vault &v, const unsigned __int64 &, const unsigned __int64 &id)
    {
        unsigned int index = v.FindExportID(id);
        const DatabasePrivate *db = static_cast<const DatabasePrivate *>(v.GetExportData(index));
        if (db != NULL)
            return db->mClasses.Size() > 0;
        return false;
    }

    // 0x830E4E48
    virtual void PrepareToClean(Vault &v)
    {
    }

    // 0x830E4E50
    virtual void Clean(Vault &, const unsigned __int64 &, const unsigned __int64 &)
    {
    }

    // 0x830E4E58
    virtual void PrepareToDeinitialize(Vault &v)
    {
    }

    /**
      \brief Deletes what was released, drops the export and the vault's reference, and has the
      next garbage collection delete the database.
    */
    // 0x830E86E8
    virtual void Deinitialize(Vault &v, const unsigned __int64 &type, const unsigned __int64 &id)
    {
        Database::Get().CollectGarbage();
        v.ClearExport(id);
        v.Release(type);
        gDatabaseSelfDestruct = true;
    }
};

/// Export policy of a vault's class records: makes the classes (with their static data) and
/// releases them when the vault goes.
class ClassExportPolicy : public IExportPolicy
{
public:
    // not in the binary (inline)
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    // 0x830E45A0
    static void *operator new(unsigned int bytes)
    {
        return Alloc(bytes, "Attrib::ClassExportPolicy");
    }

    // not in the binary (inline)
    static void operator delete(void *, void *)
    {
    }

    // 0x830E5608
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Free(ptr, bytes, "Attrib::ClassExportPolicy");
    }

    // 0x830E5670
    virtual bool IsExported(const unsigned __int64 &type)
    {
        return false;
    }

    /**
      \brief Makes the class of the record, unless the database has it already; the record's
      static data first goes into the game's static block of the class (as much as fits).
      \param data  The ClassLoadData record.
    */
    // 0x830E8738
    virtual void Initialize(Vault &v, const unsigned __int64 &, const unsigned __int64 &id, void *data,
                            unsigned int bytes)
    {
        const ClassLoadData *loadData = static_cast<const ClassLoadData *>(data);
        if (Database::Get().GetClass(loadData->mClass) != NULL)
            return;

        if (loadData->mStaticData != NULL && loadData->mStaticSize > 0)
        {
            const ClassStaticDesc *sDesc = ClassStaticDesc::GetStatic(loadData->mClass);
            if (sDesc != NULL)
            {
                memcpy(sDesc->mStruct, loadData->mStaticData,
                       loadData->mStaticSize < sDesc->mSize ? loadData->mStaticSize : sDesc->mSize);
            }
        }
        new ClassPrivate(*loadData, &v);
    }

    /// \return  Whether a class of the vault is referenced from outside it.
    // 0x830E7B18
    virtual bool AnyReferences(const Vault &v)
    {
        Database &db = Database::Get();
        for (unsigned __int64 classkey = db.GetFirstClass(); classkey != 0; classkey = db.GetNextClass(classkey))
        {
            const ClassPrivate *c = static_cast<const ClassPrivate *>(db.GetClass(classkey));
            // The vault holds one reference.
            if (c->GetSource() == &v && c->GetRefs() > 1)
                return true;
        }
        return false;
    }

    // 0x830E5678
    virtual bool IsReferenced(const Vault &v, const unsigned __int64 &, const unsigned __int64 &id)
    {
        return false;
    }

    // 0x830E5680
    virtual void PrepareToClean(Vault &v)
    {
    }

    // 0x830E5688
    virtual void Clean(Vault &v, const unsigned __int64 &, const unsigned __int64 &)
    {
    }

    /// Drops the vault's reference to each of its classes.
    // 0x830E8950
    virtual void PrepareToDeinitialize(Vault &v)
    {
        Database &db = Database::Get();
        for (unsigned __int64 classkey = db.GetFirstClass(); classkey != 0; classkey = db.GetNextClass(classkey))
        {
            const ClassPrivate *c = static_cast<const ClassPrivate *>(db.GetClass(classkey));
            if (c->GetSource() == &v)
                c->Release();
        }
    }

    // 0x830E5690
    virtual void Deinitialize(Vault &v, const unsigned __int64 &, const unsigned __int64 &id)
    {
    }
};

/// Export policy of a vault's collection records: makes the collections and cleans and releases
/// them when the vault goes.
class CollectionExportPolicy : public IExportPolicy
{
public:
    // not in the binary (inline)
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    // 0x830E4600
    static void *operator new(unsigned int bytes)
    {
        return Alloc(bytes, "Attrib::CollectionExportPolicy");
    }

    // not in the binary (inline)
    static void operator delete(void *, void *)
    {
    }

    // 0x830E5A08
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Free(ptr, bytes, "Attrib::CollectionExportPolicy");
    }

    // 0x830E5A70
    virtual bool IsExported(const unsigned __int64 &type)
    {
        return false;
    }

    /**
      \brief Makes the collection of the record when its class is loaded and does not have it yet.
      \param data  The CollectionLoadData record.
    */
    // 0x830E7BE8
    virtual void Initialize(Vault &v, const unsigned __int64 &, const unsigned __int64 &id, void *data,
                            unsigned int bytes)
    {
        const CollectionLoadData *loadData = static_cast<const CollectionLoadData *>(data);
        Class *c = Database::Get().GetClass(loadData->mClass);
        if (c != NULL && c->GetCollection(loadData->mKey) == NULL)
            new Collection(*loadData, &v);
    }

    /// \return  Whether a collection of the vault is referenced from outside it.
    // 0x830E7C80
    virtual bool AnyReferences(const Vault &v)
    {
        Database &db = Database::Get();
        for (unsigned __int64 classkey = db.GetFirstClass(); classkey != 0; classkey = db.GetNextClass(classkey))
        {
            const Class *c = db.GetClass(classkey);
            for (unsigned __int64 collectkey = c->GetFirstCollection(); collectkey != 0;
                 collectkey = c->GetNextCollection(collectkey))
            {
                const Collection *collect = c->GetCollection(collectkey);
                // The vault holds one reference.
                if (collect->GetSource() == &v && collect->GetRefs() > 1)
                    return true;
            }
        }
        return false;
    }

    // 0x830E5A78
    virtual bool IsReferenced(const Vault &v, const unsigned __int64 &, const unsigned __int64 &id)
    {
        return false;
    }

    /// Cleans the vault's collections (drops the data they hold).
    // 0x830E7D90
    virtual void PrepareToClean(Vault &v)
    {
        Database &db = Database::Get();
        for (unsigned __int64 classkey = db.GetFirstClass(); classkey != 0; classkey = db.GetNextClass(classkey))
        {
            const Class *c = db.GetClass(classkey);
            for (unsigned __int64 collectkey = c->GetFirstCollection(); collectkey != 0;
                 collectkey = c->GetNextCollection(collectkey))
            {
                const Collection *collect = c->GetCollection(collectkey);
                if (collect->GetSource() == &v)
                    collect->Clean();
            }
        }
    }

    // 0x830E5A80
    virtual void Clean(Vault &v, const unsigned __int64 &, const unsigned __int64 &id)
    {
    }

    /// Cleans every collection and drops the vault's reference to each of its own.
    // 0x830E8AE8
    virtual void PrepareToDeinitialize(Vault &v)
    {
        Database &db = Database::Get();
        for (unsigned __int64 classkey = db.GetFirstClass(); classkey != 0; classkey = db.GetNextClass(classkey))
        {
            const Class *c = db.GetClass(classkey);
            for (unsigned __int64 collectkey = c->GetFirstCollection(); collectkey != 0;
                 collectkey = c->GetNextCollection(collectkey))
            {
                const Collection *collect = c->GetCollection(collectkey);
                collect->Clean();
                if (collect->GetSource() == &v)
                    collect->Release(0);
            }
        }
    }

    // 0x830E5A88
    virtual void Deinitialize(Vault &v, const unsigned __int64 &, const unsigned __int64 &id)
    {
    }
};

// The export types (their dynamic initializers are 0x841F3D58, 0x841F3D88, 0x841F3DB8) and the
// export policies of the database, its classes and collections.
// 0x845971B8
static unsigned __int64 gDatabaseType = StringToTypeID("Attrib::DatabaseLoadData");
// 0x845971A0
static DatabaseExportPolicy *gDatabaseExportPolicy;
// 0x845971B0
static unsigned __int64 gClassType = StringToTypeID("Attrib::ClassLoadData");
// 0x845971A4
static ClassExportPolicy *gClassExportPolicy;
// 0x845971C0
static unsigned __int64 gCollectionType = StringToTypeID("Attrib::CollectionLoadData");
// 0x845971A8
static CollectionExportPolicy *gCollectionExportPolicy;
// 0x845971AC
static ExportManager *gExportPolicies;

/**
  \brief The export policies of the attribute system's own types (database, class and
  collection records), made on the first call.
*/
// 0x830E6DD8
ExportManager &Database::GetExportPolicies()
{
    if (gExportPolicies == NULL)
    {
        gExportPolicies = new ExportManager(3);
        gDatabaseExportPolicy = new DatabaseExportPolicy;
        gClassExportPolicy = new ClassExportPolicy;
        gCollectionExportPolicy = new CollectionExportPolicy;
        gExportPolicies->AddExportPolicy(gDatabaseType, gDatabaseExportPolicy);
        gExportPolicies->AddExportPolicy(gClassType, gClassExportPolicy);
        gExportPolicies->AddExportPolicy(gCollectionType, gCollectionExportPolicy);
        gExportPolicies->Seal();
    }
    return *gExportPolicies;
}

/// Deletes the export policies GetExportPolicies made.
// 0x830E5BE8
void Database::ReleaseExportPolicies()
{
    if (gExportPolicies != NULL)
    {
        delete gExportPolicies;
        gExportPolicies = NULL;
        delete gDatabaseExportPolicy;
        delete gClassExportPolicy;
        delete gCollectionExportPolicy;
    }
}

/// The database object of privates (the DatabasePrivate this Database is the base of).
// 0x830E4730
Database::Database(DatabasePrivate &privates)
    : mPrivates(privates)
{
}

// 0x830E47B0
Database::~Database()
{
}

/// \return  The class k, or NULL when it is not loaded.
// 0x830E6F58
Class *Database::GetClass(unsigned __int64 k) const
{
    return mPrivates.mClasses.Find(k);
}

// 0x830E5D20
unsigned int Database::GetNumClasses() const
{
    return mPrivates.mClasses.Size();
}

/// \return  The key of the first class in table order, or 0 when there is none.
// 0x830E6F68
unsigned __int64 Database::GetFirstClass() const
{
    // The scan starts after the given index: -1 starts at the first node.
    return ScanForValidKey(mPrivates.mClasses, 0xFFFFFFFF);
}

/**
  \brief Steps through the classes in table order.
  \param prev  Key of the previous class.
  \return      The key of the next class, or 0 after the last one (or when prev is not loaded).
*/
// 0x830E6F78
unsigned __int64 Database::GetNextClass(unsigned __int64 prev) const
{
    const ClassTable &classes = mPrivates.mClasses;
    unsigned int index = classes.FindIndex(prev);
    if (classes.ValidIndex(index))
        return ScanForValidKey(classes, index);
    return 0;
}

/// \return  The number of indexed types (the vault's types plus type 0).
// 0x830E47C0
unsigned int Database::GetNumIndexedTypes() const
{
    return mPrivates.mNumCompiledTypes;
}

/// \return  The indexed type index (type 0 for an index out of range).
// 0x830E5D30
const TypeDesc &Database::GetIndexedTypeDesc(unsigned short index) const
{
    unsigned int typeIndex = index < mPrivates.mNumCompiledTypes ? index : 0;
    return *mPrivates.mCompiledTypes[typeIndex];
}

/// \return  The type t (type 0 when the database does not have it).
// 0x830E7008
const TypeDesc &Database::GetTypeDesc(unsigned __int64 t) const
{
    TypeTable::const_iterator iter = mPrivates.mTypes.find(TypeDesc(t));
    if (iter != mPrivates.mTypes.end())
        return *iter;
    return *mPrivates.mCompiledTypes[0];
}

/**
  \brief Adds a type at run time (not an indexed type); a type the database has stays as it is.
  \param name  The type's name (kept: it must stay valid).
  \param size  Size of a value of the type.
  \return      The type key.
*/
// 0x830E87F8
unsigned __int64 Database::AddType(const char *name, unsigned int size)
{
    TypeDesc desc(name, size, 0);
    TypeTable::iterator iter = mPrivates.mTypes.find(desc);
    if (iter == mPrivates.mTypes.end())
        mPrivates.mTypes.insert(desc);
    return desc.GetType();
}

/// Queues a released collection for deletion at the next garbage collection.
// 0x830E8888
void Database::Delete(const Collection *c)
{
    DatabasePrivate::QueueForDelete(c, mPrivates.mGarbageCollections);
}

/// Queues a released class for deletion at the next garbage collection.
// 0x830E88A0
void Database::Delete(const Class *c)
{
    DatabasePrivate::QueueForDelete(c, mPrivates.mGarbageClasses);
}

/**
  \brief Deletes the released classes and collections that are still unreferenced (repeating
  while deleting releases more), then the database itself once its vault has gone.
*/
// 0x830E82F0
void Database::CollectGarbage()
{
    while (mPrivates.mGarbageCollections.size() > 0 || mPrivates.mGarbageClasses.size() > 0)
    {
        DatabasePrivate::CollectGarbageBag(mPrivates.mGarbageCollections);
        DatabasePrivate::CollectGarbageBag(mPrivates.mGarbageClasses);
    }
    if (gDatabaseSelfDestruct)
    {
        delete sThis;
        sThis = NULL;
        gDatabaseSelfDestruct = false;
    }
}

/// Adds a class to the class table. \return  false when the table has the key already.
// 0x830E7E88
bool Database::AddClass(Class *c)
{
    return mPrivates.mClasses.Add(c->GetKey(), c);
}

/// Takes a class out of the class table.
// 0x830E8398
void Database::RemoveClass(const Class *c)
{
    mPrivates.mClasses.Remove(c->GetKey());
}

/// Prints the database (nothing in this build).
// 0x830E47D0
void Database::DumpContents(unsigned __int64) const
{
}

/// The key of a name: its StringHash64.
// 0x830E47D8
unsigned __int64 StringToKey(const char *str)
{
    return StringHash64(str);
}

/// The key of the first len characters of str.
// 0x830E47E0
unsigned __int64 StringToKey(const char *str, unsigned int len)
{
    return StringHash64(str, len);
}

} // namespace Attrib
