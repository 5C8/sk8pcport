// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The arena system: arenas (blocks of objects that are loaded and saved together), their
/// dictionaries and object ids, unfixing and refixing arenas to save them, fixing them up when they
/// are loaded, arena groups, and the arena manager's global data.

#include "rw/core/arena/arena.h"
#include "rw/core/arena/arenabaseresources.h"
#include "rw/core/arena/arenasections.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/atom/fixupatoms.h"
#include "rw/core/atom/unfixrefixatoms.h"
#include "rw/core/resource/resourceallocatorregistry.h"
#include "rw/core/sharedglobal/sharedglobal.h"

#include "eabase/eabase.h"

#include <string.h>

/// The number of bits of an object id that hold the index of the object in its arena's dictionary;
/// the bits above hold the index of its arena in the external arenas section of the arena that
/// refers to it.
#define RWARENA_OBJECT_IDX_BITS 22

/// The mask of the dictionary index in an object id.
#define RWARENA_OBJECT_IDX_MASK ((1<<(RWARENA_OBJECT_IDX_BITS))-1)

/// The id of the null arena, which rwArenaOpen builds to hold the NULL object.
#define RWARENA_ARENA_ID_NULL 0xFFB00000

/// The alignment of the memory an arena is built in.
#define rw_ARENA_ALIGNMENT 4

/// The first entries of an arena's external arenas section are internal: the arena itself and the
/// pseudo arena of its subreferences (the null arena, between them, is searched like an external
/// arena).
enum
{
    kCurrentArenaIndex = 0,
    kSubreferencesArenaIndex = 2
};

/// The alignment Arena::RefixStart requires of every base resource of an arena it writes out.
enum
{
    kRefixedArenaAlignment = 2048
};

/// The file header every arena starts with: the magic number, a big endian target with 32 bit
/// pointers aligned to 4 bytes, and the arena format version "454"."000".
static const rw::core::arena::ArenaFileHeader rw_ArenaFileHeader = { { { 0x89u, 0x52u, 0x57u, 0x34u }, { 0x78u, 0x62u, 0x32u }, { 0xdu, 0xau, 0x1au, 0xau } }, 1, 0x20u, 4, 0, { 0x34u, 0x35u, 0x34u }, { 0x30u, 0x30u, 0x30u }, 0 };

/// The arena manager's data, shared through rw::SharedGlobal (ArenaManager::Data).
static rw::SharedGlobal<rw::core::arena::ArenaManagerData, 1161361742> sData;

namespace rw {
namespace core {

namespace arena {

/// Adds entries to an arena's dictionary while the arena is built, from a given index up to the
/// end of the dictionary, and remembers the index of the last entry added.
class Adder
{
    ArenaDictEntry *m_entry;
    unsigned int &m_index;
    ArenaDictEntry *m_endEntry;
    unsigned int m_lastIndex;

public:
    Adder(ArenaDictEntry *entry, unsigned int &index, ArenaDictEntry *endEntry);

    void Add(void *const &resource, const rw::BaseResourceDescriptor &descriptor, unsigned int typeId);

    unsigned int GetLastIndex() const;
};

#line 62
/// The default atom fixup callback of the runtime: an atom string loaded with an arena gets the id
/// the global atom table registers it under.
class DefaultRuntimeAtomFixup : public rw::core::atom::FixupAtoms
{
protected:
    virtual unsigned short At(const char *atomString);
};

/// The default unfix/refix atom callback of the runtime: atom ids are those of the global atom
/// table, whatever the object.
class DefaultRuntimeUnfixRefixAtoms : public rw::core::atom::UnfixRefixAtoms
{
protected:
    virtual const char *At(const void *object, unsigned short atomID) const;

    virtual unsigned short At(const void *object, const char *atomString) const;
};

/**
  \brief Gets the id of an atom: registers its string in the global atom table.
  \param atomString  The atom's string.
  \return            Its id in the global atom table.
*/

























































// 0x833E05D0
unsigned short DefaultRuntimeAtomFixup::At(const char *atomString)
{
    return rw::core::atom::globalAtomTable.Register(atomString);
}

/**
  \brief Gets the string of an atom of the global atom table.
  \param object  The object the atom belongs to (unused).
  \param atomID  The atom's id.
  \return        Its string.
*/


// 0x833E1AB0
const char *DefaultRuntimeUnfixRefixAtoms::At(const void * /* object */, unsigned short atomID) const
{
    return rw::core::atom::globalAtomTable.At(atomID);
}

/**
  \brief Gets the id of an atom string in the global atom table.
  \param object      The object the atom belongs to (unused).
  \param atomString  The atom's string.
  \return            Its id.
*/



// 0x833E05E0
unsigned short DefaultRuntimeUnfixRefixAtoms::At(const void * /* object */, const char *atomString) const
{
    return rw::core::atom::globalAtomTable.At(atomString);
}

namespace {








// The atom callbacks fixup and unfix/refix contexts start with (dynamic initializers 0x841FB0E0
// and 0x841FB0F0, on the lines of the original).
DefaultRuntimeAtomFixup runtimeFixupToGlobalAtomTable;
DefaultRuntimeUnfixRefixAtoms runtimeUnfixRefixToGlobalAtomTable;

} // namespace

/**
  \brief Gets the arena manager's data.
  \return  The data, a shared global.
*/


















// 0x833E9028
ArenaManagerData &ArenaManager::Data() const
{
    return sData.Data();
}

/**
  \brief Finds an arena of the global arena group by its id.
  \param arenaId  The arena's id.
  \return         The arena, or NULL.
*/


























































// 0x833E8030
Arena *rw_FindArena(unsigned int arenaId)
{
    return ArenaManager().Data().GetArenaGroup().FindArena(arenaId);
}

/**
  \brief The write callback debug builds refix through: counts the bytes written, then calls the
         write callback the refix was started with.
  \param ptr     The data to write.
  \param size    Its size.
  \param prePad  The number of padding bytes to write before it.
  \param data    The rw_DebugWriteCBStruct holding the original callback.
  \return        What the original callback returns.
*/





// 0x833E0630
unsigned int rw_DebuggingWriteCB(void *ptr, unsigned int size, unsigned int prePad, void *data)
{
    rw_DebugWriteCBStruct *debugCBStruct = static_cast<rw_DebugWriteCBStruct *>(data);

    debugCBStruct->m_sizeWritten += size + prePad;

    if (debugCBStruct->m_writeCB != NULL)
    {
        return debugCBStruct->m_writeCB(ptr, size, prePad);
    }
    return debugCBStruct->m_writeCBWithData(ptr, size, prePad, debugCBStruct->m_writeCBData);
}

/**
  \brief Routes a refix's writes through rw_DebuggingWriteCB, which counts the bytes written: the
         write callbacks are saved in the debug structure and replaced by it.
  \param nondebugWriteCB          The write callback (set to NULL).
  \param nondebugWriteCBWithData  The write callback with user data (set to rw_DebuggingWriteCB).
  \param nondebugWriteCBData      The user data (set to the debug structure).
  \param debugCBStruct            The debug structure.
*/






// 0x833E0668
void rw_InitDebuggingWrite(unsigned int (*&nondebugWriteCB)(void *, unsigned int, unsigned int), unsigned int (*&nondebugWriteCBWithData)(void *, unsigned int, unsigned int, void *), void *&nondebugWriteCBData, rw_DebugWriteCBStruct &debugCBStruct)
{
    debugCBStruct.m_writeCB = nondebugWriteCB;
    debugCBStruct.m_writeCBWithData = nondebugWriteCBWithData;
    debugCBStruct.m_writeCBData = nondebugWriteCBData;
    debugCBStruct.m_sizeWritten = 0;

    nondebugWriteCB = NULL;
    nondebugWriteCBWithData = rw_DebuggingWriteCB;
    nondebugWriteCBData = &debugCBStruct;
}

/**
  \brief Finds the registration of an arena object type.
  \param typeId  The type id.
  \return        The registration, or NULL when the type is not registered.
*/
















// 0x833E1B70
ArenaTypeReg *rw_FindTypeReg(unsigned int typeId)
{
    ArenaManagerData &arenaManagerData = ArenaManager().Data();
    return arenaManagerData.TypeRegistry()->Find(typeId);
}

/**
  \brief Constructs the state of unfixing an arena. The sections are set up by Arena::UnfixStart.
  \param arena            The arena to unfix.
  \param sections         Its sections (unused here).
  \param atomTable        The atom table atoms are unfixed into.
  \param unfixRefixAtoms  The atom id callback, or NULL for the runtime's global atom table.
*/







// 0x833E06A0
UnfixContextImpl::UnfixContextImpl(Arena &arena, ArenaSectionManifest & /* sections */, rw::core::atom::DynamicAtomTable &atomTable, rw::core::atom::UnfixRefixAtoms *unfixRefixAtoms)
    : m_arena(&arena),
      m_unfixAtomTable(&atomTable),
      m_unfixAtomCallback(&runtimeUnfixRefixToGlobalAtomTable)
{
    if (unfixRefixAtoms != NULL)
    {
        m_unfixAtomCallback = unfixRefixAtoms;
    }
}

/**
  \brief Looks an object up among the objects of an arena's dictionary.
  \param arena        The arena.
  \param obj          The object's address.
  \param objectIndex  Set to the object's dictionary index when it is found.
  \return             Non-zero when the object is found.
*/










// 0x833E1C08
unsigned int UnfixContextImpl::FindBaseObject(Arena &arena, const void *obj, unsigned int &objectIndex)
{
    const ArenaDictEntry *const end = arena.dictStart + arena.numUsed;
    for (const ArenaDictEntry *entry = arena.dictStart; entry != end; ++entry)
    {
        if (entry->ptr == obj)
        {
            objectIndex = static_cast<unsigned int>(entry - arena.dictStart);
            return TRUE;
        }
    }
    return FALSE;
}

/**
  \brief Looks for the object of an arena's dictionary that an address points into.
  \param arena        The arena.
  \param obj          The address.
  \param objectIndex  Set to the dictionary index of the object containing it.
  \param offset       Set to the offset of the address in that object.
  \return             Non-zero when an object contains the address.
*/









// 0x833E1C78
unsigned int UnfixContextImpl::FindNewSubObject(Arena &arena, const void *obj, unsigned int &objectIndex, unsigned int &offset)
{
    const ArenaDictEntry *const end = arena.dictStart + arena.numUsed;
    const ArenaDictEntry *const dictStart = arena.dictStart;
    for (const ArenaDictEntry *entry = dictStart; entry != end; ++entry)
    {
        const HostPtr objectStart = reinterpret_cast<HostPtr>(entry->ptr);
        if (reinterpret_cast<HostPtr>(obj) >= objectStart && reinterpret_cast<HostPtr>(obj) < objectStart + entry->size)
        {
            objectIndex = static_cast<unsigned int>(entry - dictStart);
            offset = reinterpret_cast<HostPtr>(obj) - objectStart;
            return TRUE;
        }
    }
    return FALSE;
}

/**
  \brief Looks an address up among the subreferences already added to the arena.
  \param obj          The address.
  \param objectIndex  Set to the subreference's index when it is found.
  \return             Non-zero when the subreference exists.
*/










// 0x833E1D00
unsigned int UnfixContextImpl::FindExistingSubObject(const void *obj, unsigned int &objectIndex)
{
    const ArenaDictEntry *const end = m_subrefs->dict + m_subrefs->numUsed;
    for (const ArenaDictEntry *entry = m_subrefs->dict; entry != end; ++entry)
    {
        if (entry->ptr == obj)
        {
            objectIndex = static_cast<unsigned int>(entry - m_subrefs->dict);
            return TRUE;
        }
    }
    return FALSE;
}

/**
  \brief Unfixes a pointer: replaces the address it holds with the id of the object it points at,
         in this arena, its subreferences (adding a subreference for a pointer into an object) or
         its external arenas.
  \param object  The pointer to unfix.
*/










// 0x833EA170
void UnfixContextImpl::Serialize(const void *&object)
{
    // An object id holds the index of the object's arena in this arena's external arenas section
    // in its bits from RWARENA_OBJECT_IDX_BITS up, and the object's index in that arena's
    // dictionary below them. The first external arenas are internal: this arena, the null arena
    // (whose one object is NULL) and the pseudo arena of this arena's subreferences, whose
    // dictionary lists the addresses inside objects that are pointed at (each subreference
    // records the id of the object and the offset in it).
    unsigned int objectIndex = 0;
    unsigned int offset = 0;

    // An object of this arena.
    if (FindBaseObject(*m_arena, object, objectIndex))
    {
        object = reinterpret_cast<const void *>(objectIndex);
        return;
    }

    // An address inside an object of this arena that already has a subreference.
    if (FindExistingSubObject(object, objectIndex))
    {
        object = reinterpret_cast<const void *>(objectIndex | (kSubreferencesArenaIndex << RWARENA_OBJECT_IDX_BITS));
        return;
    }

    // An address inside an object of this arena: add a subreference to it.
    if (FindNewSubObject(*m_arena, object, objectIndex, offset))
    {
        object = reinterpret_cast<const void *>(AddSubref(object, objectIndex, offset));
        return;
    }

    // An object of an external arena (the arena itself and its subreferences were searched above).
    const unsigned int numExternalArenas = m_externalArenas->numEntries;
    for (unsigned int arenaIndex = 0; arenaIndex < numExternalArenas; ++arenaIndex)
    {
        if (arenaIndex != kCurrentArenaIndex && arenaIndex != kSubreferencesArenaIndex &&
            FindBaseObject(*m_externalArenas->Record(arenaIndex), object, objectIndex))
        {
            object = reinterpret_cast<const void *>((arenaIndex << RWARENA_OBJECT_IDX_BITS) | objectIndex);
            return;
        }
    }

    // An address inside an object of an external arena: add a subreference to it.
    for (unsigned int arenaIndex = 0; arenaIndex < numExternalArenas; ++arenaIndex)
    {
        if (arenaIndex != kCurrentArenaIndex && arenaIndex != kSubreferencesArenaIndex &&
            FindNewSubObject(*m_externalArenas->Record(arenaIndex), object, objectIndex, offset))
        {
            object = reinterpret_cast<const void *>(AddSubref(object, (arenaIndex << RWARENA_OBJECT_IDX_BITS) | objectIndex, offset));
            return;
        }
    }

























































    // The object cannot be reached from this arena: say whether another arena of the arena group
    // holds it (an arena missing from the external arenas), then assert.
    ArenaIdMap *arenaIdMap = m_arena->GetArenaGroup()->GetArenaIdMap();
    ArenaIdMap::iterator it = arenaIdMap->Begin();
    for (; it != arenaIdMap->End(); ++it)
    {
        Arena *arena = it->GetData();
        if (FindBaseObject(*arena, object, objectIndex))
        {
            rwMESSAGE(("Object at address 0x%p is not in the list of external arenas for the current arena, but was found in the arena id 0x%x", object, arena->id));
            break;
        }
    }

    if (it == arenaIdMap->End())
    {
        rwMESSAGE(("Object at address 0x%p has not been added to any arena", object));
    }

    // Every way of converting the pointer failed.

    rwASSERTM(0, ("Could not convert object at address 0x%p to ID - object is inaccessible from the current arena", object));
}

/**
  \brief Unfixes an object of the arena's dictionary: calls the unfix callback of its type.
  \param dictEnt  The object's dictionary entry.
*/






// 0x833E1D78
void UnfixContextImpl::Serialize(ArenaDictEntry &dictEnt)
{
    // Look the object's type up in the arena's types section, which lists every type of the
    // arena's objects.




    unsigned int typeIndex = 0;
    while (m_arena->sections->Types().dict[typeIndex]->id != dictEnt.typeId)
    {
        ++typeIndex;
        rwASSERT(typeIndex<m_arena->sections->Types().numEntries);
    }

    m_baseObjectPtr = dictEnt.ptr;
    ArenaTypeReg *typeReg = m_arena->sections->Types().dict[typeIndex];

    // The type's unfix callback converts the object's pointers to ids (Serialize) and its atom
    // ids (UnfixAtom), and adds the size of any data it writes after the object to the context's
    // extra size. It returns the context it was given.
    SizeAndAlignment *returnedUnfixContext = typeReg->unfixCB(dictEnt.ptr, static_cast<SizeAndAlignment *>(this));





    rwASSERT(returnedUnfixContext);
}

/**
  \brief Converts a pointer to an object that is in this arena, has a subreference or is in an
         external arena to its id (unlike Serialize, adds no subreference).
  \param object  The pointer to convert.
  \return        Non-zero when the object was found and the pointer converted.
*/



// 0x833E1EC8
unsigned int UnfixContextImpl::ConvertExistingObjectToId(void **object)
{

    rwASSERT(object);

    unsigned int objectIndex = 0;

    if (FindBaseObject(*m_arena, *object, objectIndex))
    {
        *object = reinterpret_cast<void *>(objectIndex);
        return TRUE;
    }

    if (FindExistingSubObject(*object, objectIndex))
    {
        *object = reinterpret_cast<void *>(objectIndex | (kSubreferencesArenaIndex << RWARENA_OBJECT_IDX_BITS));
        return TRUE;
    }

    const unsigned int numExternalArenas = m_externalArenas->numEntries;
    for (unsigned int arenaIndex = 0; arenaIndex < numExternalArenas; ++arenaIndex)
    {
        if (arenaIndex != kCurrentArenaIndex && arenaIndex != kSubreferencesArenaIndex &&
            FindBaseObject(*m_externalArenas->Record(arenaIndex), *object, objectIndex))
        {
            *object = reinterpret_cast<void *>((arenaIndex << RWARENA_OBJECT_IDX_BITS) | objectIndex);
            return TRUE;
        }
    }
    return FALSE;
}

/**
  \brief Unfixes an atom id of the object being unfixed: registers the atom's string in the
         arena's atom table.
  \param globalID  The runtime atom id.
  \return          The atom's id in the arena's atom table.
*/



































// 0x833E06C8
unsigned short UnfixContextImpl::UnfixAtom(unsigned short globalID)
{
    // Both are set by Arena::UnfixStart.


    rwASSERTM(0 != m_unfixAtomCallback, ("The unfix atom callback has not been set on the UnfixContext."));

    rwASSERT(NULL != m_unfixAtomTable);

    return m_unfixAtomCallback->Unfix(m_baseObjectPtr, globalID, *m_unfixAtomTable);
}

/**
  \brief Gets the types section of the arena being unfixed.
  \return  The section.
*/
// 0x833E07B8
ArenaSectionTypes &UnfixContextImpl::Types() const
{
    return *m_types;
}

/**
  \brief Gets the external arenas section of the arena being unfixed.
  \return  The section.
*/

// 0x833E07C0
ArenaSectionExternalArenas &UnfixContextImpl::ExternalArenas() const
{
    return *m_externalArenas;
}

/**
  \brief Gets the subreferences section of the arena being unfixed.
  \return  The section.
*/


// 0x833E07C8
ArenaSectionSubreferences &UnfixContextImpl::Subrefs() const
{
    return *m_subrefs;
}

/**
  \brief Adds a subreference: an entry of the subreferences' dictionary for the address, and the
         record of the object it points into.
  \param obj              The address.
  \param objectId         The id of the object containing it.
  \param subObjectOffset  The offset of the address in that object.
  \return                 The id of the subreference.
*/





// 0x833E9EC8
unsigned int UnfixContextImpl::AddSubref(const void *obj, unsigned int objectId, unsigned int subObjectOffset)
{
    const unsigned int subrefIndex = iterator->AddNewSubreference();
    rwASSERT(IsSmallEnoughForuint32_t(subObjectOffset));
    ArenaDictEntry &entry = m_externalArenas->dict[kSubreferencesArenaIndex][subrefIndex];
    entry.ptr = const_cast<void *>(obj);
    entry.reloc = NULL;
    entry.typeId = 0;
    entry.size = 0;
    entry.align = 0;

    ArenaSectionSubreferencesRecord &record = m_subrefs->Record(subrefIndex);
    record.objectId = objectId;
    record.offset = subObjectOffset;

    return subrefIndex | (kSubreferencesArenaIndex << RWARENA_OBJECT_IDX_BITS);
}

/**
  \brief Zeroes the memory of each base resource of a resource.
  \param resource            The resource.
  \param resourceDescriptor  The sizes of its base resources.
*/








// 0x833E2008
void ZeroResourceMemory(rw::Resource &resource, const rw::ResourceDescriptor &resourceDescriptor)
{
    for (unsigned int i = 0; i < rw::Resource::GetNumberOfBaseResourceTypes(); ++i)
    {
        memset(resource.GetBaseResource(i), 0, resourceDescriptor.GetBaseResourceDescriptor(i).GetSize());
    }
}

/**
  \brief Frees the temporary refix storage, if any was allocated.
*/






// 0x833E2050
RefixContextImpl::~RefixContextImpl()
{
    if (m_refixStorage)
    {
        Iterator().GetTemporaryStorageAllocator().Free(m_refixStorage);
    }
}

/**
  \brief Constructs a refix context: no write callback, no temporary storage, the runtime's
         global atom table as the atom callback.
*/


// 0x833E3D48
RefixContextImpl::RefixContextImpl()
    : m_alignmentRequirements(),
      m_writeCB(NULL),
      m_writeCBWithData(NULL),
      m_writeCBData(NULL),
      m_refixStorageAllocator(NULL),
      m_refixStorage(),
      m_refixStorageUsage(),
      m_refixAtomTable(NULL),
      m_refixAtomCallback(&runtimeUnfixRefixToGlobalAtomTable)
{
}

/**
  \brief Allocates and zeroes the temporary storage the base resources other than main memory are
         refixed into (main memory is written out through the write callback).
  \param requirements  The sizes the base resources need.
*/







// 0x833E3DF0
void RefixContextImpl::AllocateTemporaryRefixStorage(const rw::ResourceDescriptor &requirements)
{
    m_refixStorage = rw::Resource();
    m_refixStorageUsage = rw::ResourceDescriptor();

    rw::ResourceDescriptor tempStorageResDesc = requirements;
    tempStorageResDesc.GetMemoryResourceDescriptor() = rw::MemoryResourceDescriptor();

    bool storageNeeded = false;
    for (unsigned int i = 0; i < rw::ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
    {
        if (tempStorageResDesc.GetBaseResourceDescriptor(i).GetSize() > 0)
        {
            storageNeeded = true;
            break;
        }
    }

    if (storageNeeded)
    {
        m_refixStorage = Iterator().GetTemporaryStorageAllocator().Allocate(tempStorageResDesc);
        ZeroResourceMemory(m_refixStorage, tempStorageResDesc);
    }
}

/**
  \brief Sets the allocator of the temporary refix storage.
  \param allocator  The allocator.
*/










// 0x833E07D0
void RefixContextImpl::SetTemporaryRefixStorageAllocator(rw::IResourceAllocator *allocator)
{
    m_refixStorageAllocator = allocator;
}

/**
  \brief Gets the temporary refix storage.
  \return  The storage.
*/


// 0x833E07D8
rw::Resource RefixContextImpl::GetTemporaryRefixStorage() const
{
    return m_refixStorage;
}

/**
  \brief Gets how much of the temporary refix storage is used.
  \return  The size used of each base resource.
*/

// 0x833E20B8
rw::ResourceDescriptor RefixContextImpl::GetTemporaryRefixStorageUsage() const
{
    return m_refixStorageUsage;
}

/**
  \brief Refixes an object of the arena's dictionary: an object in main memory is written out
         through the write callback and its type's refix callback is called on it; a base resource
         is copied into the temporary refix storage.
  \param entry  The object's dictionary entry; its relocation is set to where it is written.
*/

// 0x833E3F78
void RefixContextImpl::Serialize(ArenaDictEntry &entry)
{
    ArenaIterator &iterator = Iterator();

    unsigned int typeIndex = 0;
    while (Types().dict[typeIndex]->id != entry.typeId)
    {
        ++typeIndex;



        rwASSERT(typeIndex<Types().numEntries);
    }

    ArenaTypeReg *typeReg = Types().dict[typeIndex];
    entry.typeId = typeReg->id;
















    if (IsTypeIdOfMemoryResource(entry.typeId))
    {
        // Write the object at the next offset aligned for it; the main memory size follows the
        // offset.
        void *alignedOffset = rw::MemAlign(iterator.offset, entry.align);
        entry.reloc = alignedOffset;
        const HostPtr padSize = MemCalculateOffset(alignedOffset, iterator.offset);
        iterator.offset = alignedOffset;

        rw::MemoryResourceDescriptor &mainMemory = iterator.GetResourceDescriptor().GetMemoryResourceDescriptor();
        mainMemory = rw::MemoryResourceDescriptor(reinterpret_cast<HostPtr>(entry.reloc), mainMemory.GetAlignment());
        rwASSERT(IsSmallEnoughForuint32_t(padSize));
        void *obj = entry.ptr;
        CallWriteCB(obj, entry.size, static_cast<unsigned int>(padSize));
        iterator.AddOffset(entry.size);

        m_baseObjectPtr = obj;
        typeReg->refixCB(obj, entry.reloc, &iterator);

        // The refix callback must not move the write offset.
        rwASSERTM(iterator.offset == (void *)(HostPtr)(iterator.GetResourceDescriptor().GetMemoryResourceDescriptor().GetSize()), ("Do not change iterator.offset or context.offset in Fixup"));
    }
    else
    {









        // Copy the base resource into the temporary refix storage, after what is already there:
        // the base resources other than main memory are gathered there (AllocateTemporaryRefixStorage)
        // and written out after the dictionary (ArenaWriteAdditionalBaseResources).
        const unsigned int baseResourceIndex = TypeIdToBaseResourceIndex(entry.typeId);
        const unsigned int currentUsage = m_refixStorageUsage.GetBaseResourceDescriptor(baseResourceIndex).GetSize();
        unsigned char *const currentStoragePtr = static_cast<unsigned char *>(m_refixStorage.GetBaseResource(baseResourceIndex)) + currentUsage;
        unsigned char *const alignedStoragePtr = rw::MemAlign(currentStoragePtr, entry.align);
        const ptrdiff_t padding = alignedStoragePtr - currentStoragePtr;
        void *obj = entry.ptr;
        rwASSERT(IsSmallEnoughForuint32_t(MemCalculateOffset(alignedStoragePtr, currentStoragePtr)));
        rwASSERT(currentUsage + static_cast<uint32_t>(padding) + entry.size <= iterator.m_alignmentRequirements.GetBaseResourceDescriptor(baseResourceIndex).GetSize());

        if (entry.size != 0)
        {
            memcpy(alignedStoragePtr, obj, entry.size);
        }

        // The binary records the usage under the type index, not the base resource index.
        m_refixStorageUsage.GetBaseResourceDescriptor(typeIndex).SetSize(currentUsage + padding + entry.size);
    }
}

/**
  \brief Gets the types section of the arena being refixed.
  \return  The section.
*/







// 0x833E20E0
ArenaSectionTypes &RefixContextImpl::Types()
{
    return Iterator().m_arena->sections->Types();
}

/**
  \brief Gets the arena iterator this refix context is part of.
  \return  The iterator.
*/



// 0x833E0800
ArenaIterator &RefixContextImpl::Iterator()
{
    return *static_cast<ArenaIterator *>(this);
}

/**
  \brief Refixes an atom id of the object being refixed: gets the runtime id of an atom of the
         arena's atom table.
  \param arenaLocalID  The atom's id in the arena's atom table.
  \return              The runtime atom id.
*/

// 0x833E0818
unsigned short RefixContextImpl::RefixAtom(unsigned short arenaLocalID) const
{



    rwASSERTM(0 != m_refixAtomCallback, ("The refix atom callback has not been set on the RefixContext."));

    // Set when the arena was unfixed.

    rwASSERTM(0 != m_refixAtomTable, ("There wasn't an atom table in the arena being fixed up. This means that UnfixAtom was not called during Unfix."));

    return m_refixAtomCallback->Refix(m_baseObjectPtr, arenaLocalID, *m_refixAtomTable);
}

/// \brief Constructs a fixup context: the runtime's global atom table as the atom callback.
// 0x833E0918
FixupContextImpl::FixupContextImpl()
    : m_isFixupOk(NULL),
      m_fixupAtomTable(NULL),
      fixupAtomCallback(&runtimeFixupToGlobalAtomTable)
{
}

/**
  \brief Fixes up an object of the arena's dictionary: points the iterator's offset at it and
         calls the fixup callback of its type, clearing the fixup status when that fails.
  \param entry  The object's dictionary entry.
*/







// 0x833E42A8
void FixupContextImpl::Serialize(ArenaDictEntry &entry)
{
    ArenaTypeReg *typeReg = Types().dict[entry.typeIndex];
    Iterator().offset = entry.reloc;

    if (typeReg->fixupCB != NULL)
    {
        if (!typeReg->fixupCB(entry.ptr, &Iterator()))
        {
            *m_isFixupOk = FALSE;
        }
    }
}

/**
  \brief Fixes up an atom id of a loaded arena: gets the runtime id of an atom of the arena's
         atom table.
  \param arenaLocalID  The atom's id in the arena's atom table.
  \return              The runtime atom id.
*/









// 0x833E2108
unsigned short FixupContextImpl::FixupAtom(unsigned short arenaLocalID) const
{
    // Set when the arena's atoms section was fixed up.



    rwASSERTM(0 != m_fixupAtomTable, ("There wasn't an atom table in the arena being fixed up. This means that UnfixAtom was not called during Unfix."));



    rwASSERTM(0 != fixupAtomCallback, ("A Fixup atom callback was not set on the FixupContext, and there are AtomID's that need fixing up."));

    return fixupAtomCallback->Fixup(arenaLocalID, *m_fixupAtomTable);
}

/**
  \brief Gets the types section of the arena being fixed up.
  \return  The section.
*/
// 0x833E2200
ArenaSectionTypes &FixupContextImpl::Types()
{
    return Iterator().m_arena->sections->Types();
}

/**
  \brief Gets the arena iterator this fixup context is part of.
  \return  The iterator.
*/


// 0x833E0938
ArenaIterator &FixupContextImpl::Iterator()
{
    return *static_cast<ArenaIterator *>(this);
}

/**
  \brief Constructs an arena iterator: no arena, empty sizes, the default resource allocator for
         the temporary storage and the subreferences, and its own atom table as the refix atom
         table.
*/

// 0x833E9638
ArenaIterator::ArenaIterator()
    : FixupContextImpl(),
      RefixContextImpl(),
      m_arena(NULL),
      offset(NULL),
      arena(m_arena),
      origOffset(m_origOffset),
      dictStart(m_dictStart),
      align(m_align),
      dictEntry(m_dictEntry),
      writeCB(m_writeCB),
      isFixupOk(m_isFixupOk),
      m_origOffset(NULL),
      m_dictStart(NULL),
      m_align(0),
      m_dictEntry(0),
      m_arenaLocalAtomTableAdded(false),
      m_unfixRefixAtoms(NULL),
      m_resourceDescriptor(),
      m_temporaryStorageAllocator(&rw::ResourceAllocatorRegistry::GetDefaultAllocator()),
      m_subreferencesData(*m_temporaryStorageAllocator),
      m_subreferencesResource()
{
    m_unfixRefixAtomTable.Initialize(rw::ResourceAllocatorRegistry::GetDefaultAllocator());
    SetRefixAtomTable(&m_unfixRefixAtomTable);
}

/**
  \brief Frees the subreferences' storage and releases the atom table.
*/

// 0x833E4328
ArenaIterator::~ArenaIterator()
{
    if (m_subreferencesResource)
    {
        m_temporaryStorageAllocator->Free(m_subreferencesResource);
    }
    m_unfixRefixAtomTable.Release();
}

/**
  \brief Fixes up a pointer: replaces the object id it holds with the address of the object, in
         the arena or one of its external arenas.
  \param object  The pointer to fix up.
*/




// 0x833E43E0
void ArenaIterator::Serialize(const void *&object) const
{
    const unsigned int id = reinterpret_cast<HostPtr>(object);
    object = ExternalArenas().dict[id >> RWARENA_OBJECT_IDX_BITS][id & RWARENA_OBJECT_IDX_MASK].ptr;
}

/**
  \brief Sets the allocator of the temporary storage used while the arena is written.
  \param allocator  The allocator.
*/















// 0x833E0940
void ArenaIterator::SetTemporaryStorageAllocator(rw::IResourceAllocator *allocator)
{
    m_temporaryStorageAllocator = allocator;
}

/**
  \brief Gets the allocator of the temporary storage used while the arena is written.
  \return  The allocator.
*/





// 0x833E0948
rw::IResourceAllocator &ArenaIterator::GetTemporaryStorageAllocator()
{
    return *m_temporaryStorageAllocator;
}

/**
  \brief Points the arena's subreferences section, and its entry in the external arenas section,
         at the subreferences gathered so far (their storage moves as they grow).
*/

// 0x833E4420
void ArenaIterator::UpdateSubreferencesData()
{
    Subrefs().numUsed = m_subreferencesData.Size();
    Subrefs().dict = m_subreferencesData.GetDict();
    Subrefs().records = m_subreferencesData.GetRecords();
    ExternalArenas().dict[kSubreferencesArenaIndex] = m_subreferencesData.GetDict();
}

/**
  \brief Adds a subreference to those gathered while the arena is unfixed.
  \return  Its index.
*/




// 0x833E9760
unsigned int ArenaIterator::AddNewSubreference()
{
    const unsigned int subrefIndex = m_subreferencesData.AddNewSubreference();
    UpdateSubreferencesData();
    return subrefIndex;
}

/**
  \brief Gets the external arenas section of the arena being iterated.
  \return  The section.
*/



// 0x833E2218
ArenaSectionExternalArenas &ArenaIterator::ExternalArenas() const
{
    return m_arena->sections->ExternalArenas();
}

/**
  \brief Gets the subreferences section of the arena being iterated.
  \return  The section.
*/


// 0x833E2230
ArenaSectionSubreferences &ArenaIterator::Subrefs() const
{
    return m_arena->sections->Subreferences();
}

/**
  \brief Gets the iterator's refix context.
  \return  The context.
*/

// 0x833E0950
RefixContextImpl &ArenaIterator::RefixContext()
{
    return *static_cast<RefixContextImpl *>(this);
}

/**
  \brief Gets the iterator's fixup context.
  \return  The context.
*/

// 0x833E0968
FixupContextImpl &ArenaIterator::FixupContext()
{
    return *this;
}

/**
  \brief Gets the arena id map rwArenaOpen can be given: a map of up to 1024 arenas in a static
         buffer.
  \return  The map.
*/





// 0x833E44B8
ArenaIdMap *GetDefaultArenaMap()
{
    static ArenaIdMapHashTraits::Contained buffer[1024];
    static ArenaIdMap arenaIdMap(ArenaIdMap::SPDetails(buffer, 1024));

    return &arenaIdMap;
}

/**
  \brief Opens the arena system: sets up the type registry and the global arena group's id map,
         registers the core arena types, and builds the null arena.
  \param buf         The memory of the type registry.
  \param bufSize     Its size.
  \param arenaIdMap  The id map of the global arena group (GetDefaultArenaMap gives one).
*/





// 0x833E97A8
void rwArenaOpen(void *buf, unsigned int bufSize, ArenaIdMap *arenaIdMap)
{

    rwASSERT(buf);
    rwASSERT(arenaIdMap);

    ArenaManagerData &arenaManagerData = ArenaManager().Data();
    if (!arenaManagerData.IsOpen())
    {
        arenaManagerData.GetArenaIdMap() = arenaIdMap;
        arenaManagerData.TypeRegistry() = rw_ArenaTypeRegistry::Open(buf, bufSize);

        // The null, NA and raw data types are passed through unchanged.
        ArenaTypeReg *typeReg = ArenaTypeRegGetType(RWOBJECTTYPE_NULL);
        typeReg->fixupCB = rw_PassthroughFixupCB;
        typeReg->unfixCB = rw_PassthroughUnfixCB;
        typeReg->refixCB = rw_PassthroughRefixCB;

        typeReg = ArenaTypeRegGetType(RWOBJECTTYPE_NA);
        typeReg->fixupCB = rw_PassthroughFixupCB;
        typeReg->unfixCB = rw_PassthroughUnfixCB;
        typeReg->refixCB = rw_PassthroughRefixCB;

        typeReg = ArenaTypeRegGetType(RWOBJECTTYPE_RAW);
        typeReg->fixupCB = rw_PassthroughFixupCB;
        typeReg->unfixCB = rw_PassthroughUnfixCB;
        typeReg->refixCB = rw_PassthroughRefixCB;

        rw_RegisterBaseResourceTypes();
        ArenaSectionRegisterArenaWriteCallbacks();
        ArenaSectionRegisterArenaReadCallbacks();
        rw::core::atom::StaticAtomTable::InitializeArenaReadCallbacks();
        rw::core::atom::StaticAtomTable::InitializeArenaWriteCallbacks();





















        // The null arena, built in the arena manager's data, holds one object: NULL, so that NULL
        // pointers have an id. Its sections come first.
        rw_NullArenaHolderType *nullArena = arenaManagerData.NullArena();
        arenaManagerData.NullArenaHolder() = nullArena;
        rw_NullSections::Initialize(rw::Resource(&nullArena->sections));

        const unsigned int dictSize = 1;
        ArenaSection *sections = &nullArena->sections.manifest;
        const rw::ResourceDescriptor poolSize;

        rwASSERT(sizeof(rw_NullArenaHolderType) >= Arena::GetResourceDescriptor(dictSize, FALSE, RWARENA_ARENA_ID_NULL, sections, poolSize).GetSize());
        Arena::Initialize(rw::Resource(&nullArena->arena), dictSize, FALSE, RWARENA_ARENA_ID_NULL, sections, poolSize, GetGlobalArenaGroup());

        nullArena->arena.AddObject(rw::Resource(), RWOBJECTTYPE_NULL, rw::ResourceDescriptor());

        rwASSERT(&nullArena->entry == nullArena->arena.dictStart);

        arenaManagerData.IsOpen() = TRUE;
    }
}

/**
  \brief Closes the arena system: releases the null arena, removes the arenas that were not
         released from the global arena group (with a message for each) and empties its id map.
*/


// 0x833E9F58
void rwArenaClose()
{
    ArenaManagerData &arenaManagerData = ArenaManager().Data();
    if (arenaManagerData.IsOpen())
    {
        arenaManagerData.NullArenaHolder()->arena.Release();




        rwASSERT(arenaManagerData.GetArenaIdMap());
        ArenaIdMap *arenaIdMap = arenaManagerData.GetArenaIdMap();

        for (ArenaIdMap::iterator iter = arenaIdMap->Begin(); iter != arenaIdMap->End(); ++iter)
        {
            Arena *arena = iter->GetData();


            rwMESSAGE(("Arena 0x%x not released before the shutdown of the arena module.", arena->id));
            ArenaManager().Data().GetArenaGroup().RemoveArena(arena);
        }

        arenaIdMap->Clear();
    }
}

/**
  \brief Gets the registration of an arena object type, adding it to the type registry when the
         type is not registered yet.
  \param id  The type id.
  \return    The registration.
*/






// 0x833E4590
ArenaTypeReg *ArenaTypeRegGetType(unsigned int id)
{
    rw_ArenaTypeRegistry *typeRegistry = ArenaManager().Data().TypeRegistry();

    ArenaTypeReg *typeReg = typeRegistry->Find(id);
    if (typeReg == NULL)
    {
        typeReg = typeRegistry->Add(id);
    }
    return typeReg;
}

/**
  \brief Finds an arena of the global arena group by its id.
  \param id  The arena's id.
  \return    The arena, or NULL.
*/





// 0x833E8080
Arena *ArenaFind(unsigned int id)
{
    return ArenaManager().Data().GetArenaGroup().FindArena(id);
}

/**
  \brief Checks that an arena file header is one this build can load: the magic number, a target
         with the same byte order and pointer format, and a version that is not newer.
  \return  Whether the arena can be loaded.
*/






// 0x833E0970
bool ArenaFileHeader::IsValid() const
{
    if (memcmp(&magicNumber, &rw_ArenaFileHeader.magicNumber, sizeof(magicNumber)) != 0 ||
        isBigEndian != rw_ArenaFileHeader.isBigEndian ||
        pointerSizeInBits != rw_ArenaFileHeader.pointerSizeInBits ||
        pointerAlignment != rw_ArenaFileHeader.pointerAlignment)
    {

        rwMESSAGE(("Arena target information does not match target build."));
        return false;
    }

    // Arenas of a newer minor version of this build's major version cannot be loaded.
    if (strncmp(reinterpret_cast<const char *>(majorVersion), "454", sizeof(majorVersion)) == 0 && strncmp(reinterpret_cast<const char *>(minorVersion), "000", sizeof(minorVersion)) > 0)
    {
        rwMESSAGE(("Arena version is not supported by this build."));
        return false;
    }
    return true;
}

/**
  \brief Gets the memory an arena takes: the arena, then (unless it is virtual) its sections and
         its body, then its dictionary.
  \param dictSize        The number of entries of the dictionary.
  \param virt_           Non-zero for a virtual arena (one that holds no objects).
  \param arenaId         The arena's id (unused).
  \param sections_       The arena's sections (the manifest).
  \param bodyDescriptor  The memory of the arena's objects.
  \param arenaGroup      The arena group (unused).
  \return                The resource descriptor of the arena.
*/







// 0x833E6300
rw::ResourceDescriptor Arena::GetResourceDescriptor(unsigned int dictSize, unsigned int virt_, unsigned int /* arenaId */, ArenaSection *sections_, const rw::ResourceDescriptor &bodyDescriptor, const ArenaGroup & /* arenaGroup */)
{
    rw::ResourceDescriptor resourceDescriptor(sizeof(Arena), rw_ARENA_ALIGNMENT);

    if (!virt_)
    {


        rwASSERT(sections_);

        ArenaSectionManifest *manifest = static_cast<ArenaSectionManifest *>(sections_);
        resourceDescriptor += ArenaSectionManifest::GetResourceDescriptor(manifest->numEntries);

        for (unsigned int sectionIndex = 0; sectionIndex != manifest->numEntries; ++sectionIndex)
        {
            ArenaSection *section = manifest->dict[sectionIndex];
            if (section != NULL)
            {
                if (section->typeReg->id == RWOBJECTTYPE_SECTIONTYPES)
                {
                    resourceDescriptor += ArenaSectionTypes::GetResourceDescriptor(section->numEntries);
                }
                else if (section->typeReg->id == RWOBJECTTYPE_SECTIONEXTERNALARENAS)
                {
                    resourceDescriptor += ArenaSectionExternalArenas::GetResourceDescriptor(section->numEntries);
                }
                else if (section->typeReg->id == RWOBJECTTYPE_SECTIONSUBREFERENCES)
                {
                    resourceDescriptor += ArenaSectionSubreferences::GetResourceDescriptor();
                }
                else if (section->typeReg->id == RWOBJECTTYPE_SECTIONATOMS)
                {
                    resourceDescriptor += ArenaSectionAtoms::GetResourceDescriptor();
                }
                else
                {
                    rwASSERTM(0, ("Unrecognized section type '%d'", section->typeReg->id));
                }
            }
        }

        resourceDescriptor += bodyDescriptor;
    }

    rwASSERT(dictSize <= RWARENA_OBJECT_IDX_MASK+1);
    resourceDescriptor += rw::ResourceDescriptor(sizeof(ArenaDictEntry) * dictSize, rw_ARENA_ALIGNMENT);

    return resourceDescriptor;
}

/**
  \brief Gets the memory an arena takes, given its pool size (deprecated).
  \param dictSize    The number of entries of the dictionary.
  \param virt_       Non-zero for a virtual arena.
  \param poolSize    The size of the arena's objects in main memory.
  \param arenaId     The arena's id.
  \param sections_   The arena's sections.
  \param arenaGroup  The arena group (unused: the global arena group is passed on).
  \return            The resource descriptor of the arena.
*/




// 0x833E6578
rw::ResourceDescriptor Arena::GetResourceDescriptor(unsigned int dictSize, unsigned int virt_, unsigned int poolSize, unsigned int arenaId, ArenaSection *sections_, const ArenaGroup & /* arenaGroup */)
{


    rwDEPRECATEDM("Use Arena::GetResourceDescriptor which accepts a ResourceDescriptor instead of poolSize.");
    return GetResourceDescriptor(dictSize, virt_, arenaId, sections_, rw::ResourceDescriptor(poolSize, rw_ARENA_ALIGNMENT), GetGlobalArenaGroup());
}

/**
  \brief Builds an empty arena in a block of memory: the header, the sections, the dictionary
         (after the sections and the body, unless the arena is virtual) and the memory used so far,
         and adds the arena to an arena group.
  \param resource        The memory, as big as GetResourceDescriptor says.
  \param dictSize        The number of entries of the dictionary.
  \param virt_           Non-zero for a virtual arena (one that holds no objects).
  \param arenaId         The arena's id: non-zero and not in use in the group.
  \param sections_       The arena's sections (the manifest).
  \param bodyDescriptor  The memory of the arena's objects.
  \param arenaGroup      The arena group to add the arena to.
  \return                The arena.
*/







// 0x833E9038
Arena *Arena::Initialize(const rw::Resource &resource, unsigned int dictSize, unsigned int virt_, unsigned int arenaId, ArenaSection *sections_, const rw::ResourceDescriptor &bodyDescriptor, const ArenaGroup &arenaGroup)
{
    // The arena itself is at the start of the main memory.
    Arena *arena = static_cast<Arena *>(resource.GetMemoryResource());






    rwASSERTALIGN(arena, rw_ARENA_ALIGNMENT);
    rwASSERTM(!arenaGroup.FindArena(arenaId), ("ArenaId 0x%x already in use.", arenaId));
    rwASSERTM(arenaId, ("Arena ID must be non-zero"));
    rwASSERTM(!(dictSize > RWARENA_OBJECT_IDX_MASK+1), ("Dictionary size too big."));

    arena->fileHeader = rw_ArenaFileHeader;
    arena->id = arenaId;
    arena->sections = static_cast<ArenaSectionManifest *>(sections_);

    // The dictionary follows the arena; in an arena that is not virtual, the sections and the body
    // come in between.
    unsigned char *dict = reinterpret_cast<unsigned char *>(arena + 1);
    if (!virt_)
    {
        dict = rw::MemAlign(dict, rw_ARENA_ALIGNMENT);
        dict += rw_ArenaGetSectionsSize(arena->sections->Types().numEntries, arena->sections->ExternalArenas().numEntries);
        dict = rw::MemAlign(dict, rw_ARENA_ALIGNMENT);
        dict += bodyDescriptor.GetMemoryResourceDescriptor().GetSize();
    }

    arena->numEntries = dictSize;
    arena->numUsed = 0;
    arena->dictStart = reinterpret_cast<ArenaDictEntry *>(rw::MemAlign(dict, rw_ARENA_ALIGNMENT));
    arena->m_resourceDescriptor = GetResourceDescriptor(dictSize, virt_, arenaId, sections_, bodyDescriptor, arenaGroup);
    arena->m_resource.FromResource(resource);

    // A virtual arena holds no objects: all its memory counts as used. Otherwise only the arena
    // structure is used so far.
    if (virt_)
    {
        arena->m_resourcesUsed = arena->m_resourceDescriptor;
    }
    else
    {
        arena->m_resourcesUsed = rw::ResourceDescriptor(sizeof(Arena), rw_ARENA_ALIGNMENT);
    }

    arena->base = arena;
    arena->virt = virt_;
    arena->sections->ExternalArenas().SynchronizeInternalArenas(*arena, arena->sections->Subreferences());

    arena->m_arenaGroup = NULL;
    const_cast<ArenaGroup &>(arenaGroup).AddArena(arena);
    return arena;
}

/**
  \brief Builds an empty arena, given its pool size (deprecated).
  \param resource    The memory.
  \param dictSize    The number of entries of the dictionary.
  \param virt_       Non-zero for a virtual arena.
  \param poolSize    The size of the arena's objects in main memory.
  \param arenaId     The arena's id.
  \param sections_   The arena's sections.
  \param arenaGroup  The arena group to add the arena to.
  \return            The arena.
*/


































// 0x833E9358
Arena *Arena::Initialize(const rw::Resource &resource, unsigned int dictSize, unsigned int virt_, unsigned int poolSize, unsigned int arenaId, ArenaSection *sections_, const ArenaGroup &arenaGroup)
{


    rwDEPRECATEDM("Use Arena::Initialize which accepts a ResourceDescriptor instead of poolSize.");
    return Initialize(resource, dictSize, virt_, arenaId, sections_, rw::ResourceDescriptor(poolSize, rw_ARENA_ALIGNMENT), arenaGroup);
}

/**
  \brief Loads an arena from a memory dump: checks its header and that the base resources it
         needs are provided, fixes it up and adds it to an arena group. An arena that fails to fix
         up is destructed again.
  \param resource            The memory the arena was loaded into.
  \param fixupAtomsCallback  The atom fixup callback, or NULL for the runtime's global atom table.
  \param arenaGroup          The arena group to add the arena to.
  \return                    The arena, or NULL when it cannot be loaded.
*/



















// 0x833E9B28
Arena *Arena::InitializeFromMemoryDump(const rw::Resource &resource, rw::core::atom::FixupAtoms *fixupAtomsCallback, ArenaGroup &arenaGroup)
{
    unsigned int isFixupOk = TRUE;
    ArenaIterator iterator;
    if (fixupAtomsCallback != NULL)
    {
        iterator.SetFixupCallback(fixupAtomsCallback);
    }

    Arena *arena = static_cast<Arena *>(resource.GetMemoryResource());




    rwASSERT(arena);
    arena->SetArenaGroup(&arenaGroup);

    if (!arena->fileHeader.IsValid())
    {


        rwMESSAGE(("This Arena is not supported by this build."));
        return NULL;
    }











    // Each base resource the arena has must have been loaded, except the uninitialized ones.
    const rw::ResourceDescriptor arenaResDesc = arena->GetResourceDescriptor();
    for (unsigned int i = rw::BASERESOURCE_MAINMEMORY + 1; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        if (!rw::Resource::IsBaseResourceTypeUninitialized(i) && arenaResDesc.GetBaseResourceDescriptor(i).GetSize() > 0)
        {
            rwASSERTM(resource.GetBaseResource(i), ("Arena ResourceDescriptor specifies %s memory but none has been provided", rw::Resource::GetBaseResourceTypeName(i)));
        }
    }

    if (FixupStart(arena, &iterator, resource, &isFixupOk))
    {
        while (FixupNext(&iterator))
        {
        }

        if (isFixupOk)
        {
            arena->SetArenaGroup(NULL);
            arenaGroup.AddArena(arena);
            return arena;
        }

        while (DestructNext(&iterator))
        {
        }
    }
    return NULL;
}

/**
  \brief Loads an arena from a memory dump in one block of memory that starts with the arena.
  \param arena               The arena.
  \param fixupAtomsCallback  The atom fixup callback, or NULL for the runtime's global atom table.
  \param arenaGroup          The arena group to add the arena to.
  \return                    The arena, or NULL when it cannot be loaded.
*/




























// 0x833E9D50
Arena *Arena::InitializeFromMemoryDump(Arena *arena, rw::core::atom::FixupAtoms *fixupAtomsCallback, ArenaGroup &arenaGroup)
{


    rwASSERT(arena);

    // The base resources follow each other in the block, as the arena's resource descriptor says.
    const rw::ResourceDescriptor descriptor = arena->GetResourceDescriptor();
    rw::Resource resource;
    resource.FromMemoryBlock(arena, descriptor);

    return InitializeFromMemoryDump(resource, fixupAtomsCallback, arenaGroup);
}

/**
  \brief Releases an arena: destructs its objects (unless it is virtual) and removes it from its
         arena group.
*/





// 0x833E9E18
void Arena::Release()
{
    if (!virt)
    {
        ArenaIterator iterator;
        DestructStart(this, &iterator);
        while (DestructNext(&iterator))
        {
        }
    }

    if (m_arenaGroup != NULL)
    {
        ArenaIdMap *arenaIdMap = m_arenaGroup->GetArenaIdMap();
        ArenaIdMap::iterator iter = arenaIdMap->Find(id);
        if (iter != arenaIdMap->End())
        {
            m_arenaGroup->RemoveArena(this);
        }
    }
}

/**
  \brief Constructs an adder of dictionary entries.
  \param entry     The first entry to fill.
  \param index     The arena's count of used entries, advanced with each entry added.
  \param endEntry  The end of the dictionary.
*/



















// 0x833E0A80
Adder::Adder(ArenaDictEntry *entry, unsigned int &index, ArenaDictEntry *endEntry)
    : m_entry(entry),
      m_index(index),
      m_endEntry(endEntry)
{
}

/**
  \brief Adds a dictionary entry for an object or a base resource of one.
  \param resource    The address.
  \param descriptor  Its size and alignment.
  \param typeId      Its type id.
*/
// Inline: the binary addresses its literals one by one, as in the COMDAT functions of this build.

// 0x833E0A90
inline void Adder::Add(void *const &resource, const rw::BaseResourceDescriptor &descriptor, unsigned int typeId)
{

    rwASSERTM(m_entry!=m_endEntry, ("Dictionary full"));

    m_entry->ptr = resource;
    m_entry->reloc = NULL;
    m_entry->typeId = typeId;
    m_entry->typeIndex = 0xFFFFFFFF;  // no index in the types section yet
    m_entry->size = descriptor.GetSize();
    m_entry->align = descriptor.GetAlignment();
    ++m_entry;
    m_lastIndex = m_index;
    ++m_index;
}

/**
  \brief Gets the index of the last entry added.
  \return  The index.
*/
// 0x833E0B88
unsigned int Adder::GetLastIndex() const
{
    return m_lastIndex;
}

/**
  \brief Adds an object to the arena's dictionary: one entry for each of its base resources other
         than main memory, then one for its main memory.
  \param obj                 The object's resource.
  \param typeId              Its type id, which must be registered.
  \param resourceDescriptor  Its resource descriptor.
  \return                    The dictionary index of the object.
*/


























// 0x833E4630
unsigned int Arena::AddObject(const rw::Resource &obj, unsigned int typeId, const rw::ResourceDescriptor &resourceDescriptor)
{
    if (rw_FindTypeReg(typeId) == NULL)
    {
        rw_AssertObjectTypeIdNotFound(typeId, " in type registry");
    }









    // An object may be added once, except NULL and the objects of the pass through types.
    void *objPtr = obj.GetMemoryResource();
    if (typeId != RWOBJECTTYPE_NULL && typeId != RWOBJECTTYPE_NA && typeId != RWOBJECTTYPE_RAW && objPtr != NULL)
    {
        const ArenaDictEntry *const end = dictStart + numUsed;
        for (const ArenaDictEntry *entry = dictStart; entry != end; ++entry)
        {
            rwASSERTM(RwPtrToHostPtr(entry->ptr) != objPtr, ("Object 0x%p already is in the arena!", objPtr));
        }
    }

    Adder adder(dictStart + numUsed, numUsed, dictStart + numEntries);
    AddResourceToArena(obj, resourceDescriptor, typeId, adder);
    return adder.GetLastIndex();
}

/**
  \brief Allocates memory for an object from the arena's own memory, after what is used.
  \param resourceDescriptor  The memory the object needs.
  \return                    The object's memory (NULL for the base resources it needs none of).
*/




// 0x833E4788
rw::Resource Arena::Allocate(const rw::ResourceDescriptor &resourceDescriptor)
{



    rwASSERTM(!virt, ("Cannot allocate space in a virtual arena"));

    rw::Resource resource = GetResource();
    resource += m_resourcesUsed;
    resource.Align(resourceDescriptor);

    for (unsigned int i = 0; i < rw::ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
    {
        if (resourceDescriptor.GetBaseResourceDescriptor(i).GetSize() == 0)
        {
            resource.GetBaseResource(i) = NULL;
        }
    }

    m_resourcesUsed += resourceDescriptor;



    rwASSERTM(m_resourcesUsed <= m_resourceDescriptor, ("Overflowed while allocating from arena"));

    return resource;
}

/**
  \brief Converts a pointer to an object to its id, while the arena is unfixed.
  \param object  The pointer.
  \return        The object's id.
*/



// 0x833EA520
unsigned int Arena::ObjectToId(const void *object)
{


    rwASSERT(m_unfixContext);
    const void *temp = object;
    m_unfixContext->Serialize(temp);
    return reinterpret_cast<HostPtr>(temp);
}

/**
  \brief Gets the object an id refers to, in the arena or one of its external arenas.
  \param id_  The object's id.
  \return     The object.
*/








// 0x833E2248
const void *Arena::IdToObject(unsigned int id_) const
{
    return sections->ExternalArenas().dict[id_ >> RWARENA_OBJECT_IDX_BITS][id_ & RWARENA_OBJECT_IDX_MASK].ptr;
}

/**
  \brief Gets the object an id refers to, in the arena or one of its external arenas.
  \param id_  The object's id.
  \return     The object.
*/












// 0x833E2278
void *Arena::IdToObject(unsigned int id_)
{
    return sections->ExternalArenas().dict[id_ >> RWARENA_OBJECT_IDX_BITS][id_ & RWARENA_OBJECT_IDX_MASK].ptr;
}

/**
  \brief Converts a pointer to an object that already has an id (in the arena, its subreferences
         or its external arenas), while the arena is unfixed.
  \param object  The pointer to convert.
  \return        Non-zero when the pointer was converted.
*/












// 0x833E22A8
unsigned int Arena::ConvertExistingObjectToId(void **object)
{
    return m_unfixContext->ConvertExistingObjectToId(object);
}

/**
  \brief Starts unfixing the arena (converting its pointers to object ids) to write it out at an
         address: sets up the iterator and unfixes the arena's sections.
  \param iterator  The iterator to unfix with (UnfixNext continues).
  \param base_     The address the arena is written at.
  \return          TRUE.
*/





// 0x833E80D0
unsigned int Arena::UnfixStart(ArenaIterator *iterator, void *base_)
{


    rwASSERT(iterator);
    rwASSERTALIGN(base, m_resourceDescriptor.GetAlignment());

    iterator->m_origOffset = base_;
    iterator->m_dictEntry = 0;
    iterator->m_arena = this;
    iterator->offset = base_;
    iterator->GetResourceDescriptor() = rw::ResourceDescriptor();

    // No object has been placed in the output yet.
    for (unsigned int i = 0; i < numUsed; ++i)
    {
        dictStart[i].reloc = NULL;
    }

    // The arena struct comes first, then its sections.
    const unsigned int sectionsSize = rw_ArenaGetSectionsSize(iterator->m_arena->sections->Types().numEntries, iterator->m_arena->sections->ExternalArenas().numEntries);
    iterator->AddOffset(sizeof(Arena));
    iterator->UpdateSubreferencesData();


















    // Unfix the sections (the manifest's unfix callback unfixes each section), with a context
    // for the memory after the arena struct.
    SizeAndAlignment context(*this, *sections, iterator->m_unfixRefixAtomTable, iterator->m_unfixRefixAtoms);
    context.base = reinterpret_cast<void *>(sizeof(Arena));
    context.size = sectionsSize;
    context.extraSize = 0;
    context.alignment = rw_ARENA_ALIGNMENT;
    context.m_types = &sections->Types();
    context.m_externalArenas = &sections->ExternalArenas();
    context.m_subrefs = &sections->Subreferences();
    context.iterator = iterator;
    m_unfixContext = &context;

    // The unfix callback returns the context it was given.
    SizeAndAlignment *returnedUnfixContext = sections->typeReg->unfixCB(sections, &context);
    rwASSERT(returnedUnfixContext);

    iterator->AddOffset(context.extraSize);
    m_unfixContext = NULL;
    return TRUE;
}

/**
  \brief Unfixes the next object of the arena: places it in the output (main memory objects at the
         next offset, base resources after the others of their kind) and calls its type's unfix
         callback on it. Once every object is done, adds the arena local atom table of the atoms
         unfixed (unfixed as one more object), then places the dictionary and unfixes the
         subreferences.
  \param iterator  The iterator UnfixStart set up.
  \return          TRUE while there are objects left.
*/


// 0x833EA630
unsigned int Arena::UnfixNext(ArenaIterator *iterator)
{
    // The atoms the objects were unfixed with go into an arena local atom table, added to the
    // arena after the last object.
    rw::core::atom::StaticAtomTable *atomTable = NULL;
    if (!iterator->m_arenaLocalAtomTableAdded &&
        iterator->m_dictEntry >= iterator->m_arena->numUsed &&
        !iterator->m_unfixRefixAtomTable.Empty())
    {
        rw::ResourceDescriptor arenaLocalResDesc;
        rw::Resource arenaLocalAtomTable = rw::core::atom::StaticAtomTable::Create(iterator->m_unfixRefixAtomTable, rw::ResourceAllocatorRegistry::GetDefaultAllocator(), arenaLocalResDesc);
        iterator->m_arena->AddObject(arenaLocalAtomTable, RWOBJECTTYPE_ARENALOCALATOMTABLE, arenaLocalResDesc);
        atomTable = static_cast<rw::core::atom::StaticAtomTable *>(arenaLocalAtomTable.GetMemoryResource());
        iterator->m_arenaLocalAtomTableAdded = true;
    }

    Arena *arena = iterator->m_arena;
    if (iterator->m_dictEntry >= arena->numUsed)
    {
        // Every object is placed: the dictionary follows them, aligned to 4 bytes.
        iterator->Align(4);
        iterator->m_dictStart = iterator->offset;
        iterator->AddOffset(sizeof(ArenaDictEntry) * iterator->m_arena->numUsed);
        iterator->m_arena->sections->Subreferences().UnfixData(iterator);
        return FALSE;
    }

    ArenaDictEntry *entry = &arena->dictStart[iterator->m_dictEntry];
    ++iterator->m_dictEntry;




































    // Place the object, unless it is already placed.
    if (entry->reloc == NULL)
    {
        if (IsTypeIdOfMemoryResource(entry->typeId))
        {
            // Main memory: at the write offset, aligned as the object needs; the arena's
            // alignment is widened to the object's.
            iterator->Align(entry->align);
            entry->reloc = iterator->offset;
            iterator->AddOffset(entry->size);

            if (entry->align > iterator->GetResourceDescriptor().GetMemoryResourceDescriptor().GetAlignment())
            {
                rwMESSAGE(("Obj 0x%p, widened arena 0x%p alignment to %u", entry->ptr, iterator->m_arena->id, entry->align));
                iterator->GetResourceDescriptor().GetMemoryResourceDescriptor().SetAlignment(entry->align);
            }
        }
        else
        {
            // Another base resource: its relocation is its offset in that base resource of
            // the arena, which grows by its size.
            const unsigned int baseResourceIndex = TypeIdToBaseResourceIndex(entry->typeId);
            rw::BaseResourceDescriptor &baseResourceDescriptor = iterator->GetResourceDescriptor().GetBaseResourceDescriptor(baseResourceIndex);

            if (entry->align > baseResourceDescriptor.GetAlignment())
            {





                rwMESSAGE(("Obj 0x%p, widened %s base resource of arena 0x%p alignment to %u", entry->ptr, rw::Resource::GetBaseResourceTypeName(baseResourceIndex), arena->id, entry->align));
            }

            // The arena is aligned as its most aligned base resource.
            if (entry->align > iterator->GetResourceDescriptor().GetMemoryResourceDescriptor().GetAlignment())
            {





                rwMESSAGE(("Obj 0x%p, widened arena 0x%p alignment to %u", entry->ptr, iterator->m_arena->id, entry->align));
                iterator->GetResourceDescriptor().GetMemoryResourceDescriptor().SetAlignment(entry->align);
            }

            baseResourceDescriptor.Align(rw::BaseResourceDescriptor(0, entry->align));
            entry->reloc = reinterpret_cast<void *>(baseResourceDescriptor.GetSize());
            baseResourceDescriptor += rw::BaseResourceDescriptor(entry->size, entry->align);
        }
    }


























    // Unfix the object (type ids below 6, the null type's, have nothing to unfix).
    if (entry->typeId >= 6)
    {
        SizeAndAlignment context(*iterator->m_arena, *iterator->m_arena->sections, iterator->m_unfixRefixAtomTable, iterator->m_unfixRefixAtoms);
        context.base = entry->reloc;
        context.size = entry->size;
        context.extraSize = 0;
        context.alignment = entry->align;
        context.iterator = iterator;
        context.m_externalArenas = &iterator->m_arena->sections->ExternalArenas();
        context.m_subrefs = &iterator->m_arena->sections->Subreferences();
        iterator->m_arena->m_unfixContext = &context;

        context.Serialize(*entry);

        // The atoms section refers to the atom table added above by its id.
        if (atomTable != NULL)
        {
            iterator->m_arena->sections->Atoms().SetAtomTableAndUnfixIt(atomTable, *iterator->m_arena);
        }

        iterator->m_arena->m_unfixContext = NULL;
        iterator->AddOffset(context.extraSize);

        // The unfix callback may add extra data (extraSize), but must not move the offset.
        rwASSERTM(iterator->offset == (void *)(HostPtr)(iterator->GetResourceDescriptor().GetMemoryResourceDescriptor().GetSize()), ("Do not change iterator->offset or context.offset in Fixup"));
    }
    return TRUE;
}

/**
  \brief Starts refixing (writing out) an unfixed arena through a write callback.
  \param iterator  The iterator the arena was unfixed with.
  \param writeCB   The callback that writes the data.
  \return          TRUE when the arena can be refixed.
*/




// 0x833E93D0
unsigned int Arena::RefixStart(ArenaIterator *iterator, unsigned int (*writeCB)(void *, unsigned int, unsigned int))
{
    iterator->SetWriteCB(writeCB);
    return RefixStart(iterator);
}

/**
  \brief Starts refixing (writing out) an unfixed arena through a write callback with user data.
  \param iterator  The iterator the arena was unfixed with.
  \param writeCB   The callback that writes the data.
  \param data      The user data passed to it.
  \return          TRUE when the arena can be refixed.
*/





// 0x833E93E8
unsigned int Arena::RefixStart(ArenaIterator *iterator, unsigned int (*writeCB)(void *, unsigned int, unsigned int, void *), void *data)
{
    iterator->SetWriteCB(writeCB, data);
    return RefixStart(iterator);
}

/**
  \brief Starts refixing an unfixed arena: allocates the temporary storage of its base resources,
         writes the arena struct (with its pointers set to where things are in the output) and
         refixes its sections. Writes are counted (rw_InitDebuggingWrite) to check the offsets.
  \param iterator  The iterator the arena was unfixed with, its write callback set.
  \return          TRUE when the arena can be refixed: an arena that needs more alignment than the
                   address it is written at cannot be written through a write callback.
*/


// 0x833E8398
unsigned int Arena::RefixStart(ArenaIterator *iterator)
{

    rwASSERTM(iterator->m_arena, ("ArenaIterator has not been initialized."));

    // The refixed arena's base resources are aligned to 2048 bytes.
    for (unsigned int i = 0; i < rw::ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
    {
        iterator->m_alignmentRequirements.GetBaseResourceDescriptor(i).SetAlignment(kRefixedArenaAlignment);
    }
    iterator->m_alignmentRequirements = ArenaCalculateFinalResourceDescriptor(iterator);
    iterator->AllocateTemporaryRefixStorage(iterator->m_alignmentRequirements);












    rwASSERT((void*)iterator->m_arena);
    Arena *arena = iterator->m_arena;

    if (!rw::IsMemAligned(iterator->m_origOffset, iterator->GetResourceDescriptor().GetAlignment()) &&
        (iterator->m_writeCB != NULL || iterator->m_writeCBWithData != NULL))
    {




        rwMESSAGE(("Arena id 0x%p cannot be Refixed with a non-Null writeCB. Its required alignment exceeds that of its reloc pointer", arena->id));
        return FALSE;
    }

    // The sections are written after the arena struct.
    const unsigned int sectionsEnd = sizeof(Arena) + rw_ArenaGetSectionsSize(arena->sections->Types().numEntries, arena->sections->ExternalArenas().numEntries);

    // A copy of the arena struct is written (copied as raw memory: it is not constructed).
    unsigned char arenaCopyMemory[sizeof(Arena)];
    Arena &arenaCopy = *reinterpret_cast<Arena *>(arenaCopyMemory);
    memcpy(&arenaCopy, arena, sizeof(Arena));

    // Without a write callback the data is only measured.
    if (iterator->m_writeCB == NULL && iterator->m_writeCBWithData == NULL)
    {
        iterator->m_writeCB = rw_PassthroughWriteCB;
    }
    rw_InitDebuggingWrite(iterator->m_writeCB, iterator->m_writeCBWithData, iterator->m_writeCBData, iterator->m_DebugCBStruct);

    iterator->m_dictEntry = 0;
    iterator->offset = iterator->m_origOffset;

    // The written arena: its dictionary holds the entries used, its pointers are its address in
    // the output, its dictionary's and the offset of its sections (fixed up by FixupStart).
    arenaCopy.numEntries = arenaCopy.numUsed;
    arenaCopy.base = iterator->m_origOffset;
    arenaCopy.dictStart = static_cast<ArenaDictEntry *>(iterator->m_dictStart);
    arenaCopy.alignment = iterator->GetResourceDescriptor().GetAlignment();
    arenaCopy.m_resourceDescriptor = iterator->m_alignmentRequirements;
    arenaCopy.virt = FALSE;
    arenaCopy.m_unfixContext = NULL;
    arenaCopy.m_fixContext = NULL;
    arenaCopy.sections = reinterpret_cast<ArenaSectionManifest *>(sizeof(Arena));
    arenaCopy.m_resource = rw::Resource();
    arenaCopy.m_arenaGroup = NULL;

    iterator->WriteCallback(&arenaCopy, sizeof(Arena), 0);
    iterator->AddOffset(sizeof(Arena));
    iterator->DebugCheckWritten();

    ArenaSectionManifest::Refix(arena->sections, rw::MemAddOffset(iterator->m_origOffset, sectionsEnd), iterator);
    iterator->DebugCheckWritten();
    return TRUE;
}

/**
  \brief Writes the arena's dictionary after the refixed objects: each entry with its address in
         the output and the index of its type in the types section.
  \param arena     The arena.
  \param iterator  The refix iterator.
*/





























// 0x833E22B0
void Arena::WriteDictionary(Arena &arena, ArenaIterator *iterator)
{
    // The dictionary must start where UnfixNext placed it.







    rwASSERTM(MemAlign(iterator->offset, 4) == iterator->m_dictStart, ("Different sizes of extra data used during Arena unfix and refix. Expected size of 0x%p, calculated 0x%p.", iterator->m_dictStart, MemAlign(iterator->offset, 4)));
    const HostPtr padSize = MemCalculateOffset(iterator->m_dictStart, iterator->offset); // up to the dictionary
    rwASSERT(IsSmallEnoughForuint32_t(padSize));
    iterator->WriteCallback(NULL, 0, static_cast<unsigned int>(padSize));

    for (unsigned int entryIndex = 0; entryIndex < arena.numUsed; ++entryIndex)
    {
        ArenaDictEntry dictEnt = arena.dictStart[entryIndex];

        unsigned int typeIndex = 0;
        while (arena.sections->Types().dict[typeIndex]->id != dictEnt.typeId)
        {
            ++typeIndex;





            rwASSERT(typeIndex<arena.sections->Types().numEntries);
        }

        dictEnt.typeIndex = typeIndex;
        dictEnt.ptr = dictEnt.reloc;
        dictEnt.reloc = NULL;
        iterator->WriteCallback(&dictEnt, sizeof(ArenaDictEntry), 0);
    }

    iterator->Align(4);
    iterator->AddOffset(sizeof(ArenaDictEntry) * arena.numUsed);
}

/**
  \brief Refixes the next object (or the next run of objects sharing a resource) of the arena;
         after the last one, writes the dictionary, the subreferences and the other base
         resources.
  \param iterator  The iterator RefixStart set up.
  \return          TRUE while there are objects left.
*/














// 0x833E6618
unsigned int Arena::RefixNext(ArenaIterator *iterator)
{


    rwASSERT(iterator);

    Arena *arena = iterator->m_arena;
    iterator->DebugCheckWritten();

    rw::Resource resource;
    ArenaDictEntry *current;
    unsigned int next;
    if (!ArenaAccumulateNextResource(iterator->m_dictEntry, arena->dictStart, arena->dictStart + arena->numUsed, resource, current, next))
    {
        WriteDictionary(*arena, iterator);
        iterator->m_arena->sections->Subreferences().RefixData(iterator);
        ArenaWriteAdditionalBaseResources(*arena, iterator);
        return FALSE;
    }

    iterator->m_dictEntry = next;
    iterator->RefixContextImpl::Serialize(*current);
    iterator->DebugCheckWritten();
    return TRUE;
}

/**
  \brief Starts fixing up an arena loaded into memory: relocates it when it was loaded elsewhere
         than where it was built (the dictionary and the objects' addresses; the old addresses go
         to the entries' reloc), and fixes up its sections.
  \param arena      The loaded arena.
  \param iterator   The iterator to fix up with (FixupNext continues).
  \param resource   The memory the arena was loaded into.
  \param isFixupOk  Set to TRUE, and cleared when an object fails to fix up.
  \return           TRUE.
*/
















// 0x833E8790
unsigned int Arena::FixupStart(Arena *arena, ArenaIterator *iterator, const rw::Resource &resource, unsigned int *isFixupOk)
{


    rwASSERT(iterator);
    rwASSERT(arena);

    arena->m_resource.FromResource(resource);












    // Each base resource the arena has must have been loaded.
    for (unsigned int n = 0; n < rw::ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++n)
    {
        // (Unlike InitializeFromMemoryDump, this checks the uninitialized base resources too.)
        rwASSERTM((arena->GetResourceDescriptor().GetBaseResourceDescriptor(n).GetSize() == 0) || arena->GetResource().GetBaseResource(n), ("Require base resource %u for arena", n));
    }

    iterator->m_arena = arena;
    iterator->m_origOffset = arena->base;
    iterator->m_dictEntry = 0;
    iterator->m_isFixupOk = isFixupOk;
    iterator->offset = arena->base;
    *isFixupOk = TRUE;

    // base is where the arena was built: relocate it when it was loaded elsewhere. Main memory
    // objects move with the arena; the other base resources hold offsets into the arena's base
    // resources.
    unsigned char *const oldBase = static_cast<unsigned char *>(arena->base);
    if (reinterpret_cast<unsigned char *>(arena) != oldBase)
    {
        arena->dictStart = reinterpret_cast<ArenaDictEntry *>(reinterpret_cast<unsigned char *>(arena->dictStart) + (reinterpret_cast<unsigned char *>(arena) - oldBase));
        arena->base = arena;

        for (unsigned int i = 0; i < arena->numUsed; ++i)
        {
            ArenaDictEntry &entry = arena->dictStart[i];
            entry.reloc = entry.ptr;

            if (!IsTypeIdOfMemoryResource(entry.typeId))
            {
                entry.ptr = static_cast<unsigned char *>(arena->GetResource().GetBaseResource(TypeIdToBaseResourceIndex(entry.typeId))) + reinterpret_cast<HostPtr>(entry.ptr);
            }
            else
            {
                entry.ptr = reinterpret_cast<unsigned char *>(arena) + (static_cast<unsigned char *>(entry.ptr) - oldBase);
            }
        }
    }

    // The sections follow the arena struct; their manifest's type is stored as a type id.
    iterator->offset = reinterpret_cast<void *>(sizeof(Arena));
    arena->sections = reinterpret_cast<ArenaSectionManifest *>(reinterpret_cast<unsigned char *>(arena->sections) + reinterpret_cast<HostPtr>(arena));
    arena->sections->typeReg = rw_FindTypeReg(reinterpret_cast<HostPtr>(arena->sections->typeReg));
    ArenaSectionManifest::Fixup(arena->sections, iterator);
    return TRUE;
}

/**
  \brief Starts fixing up an arena loaded into one block of memory (deprecated).
  \param arena      The loaded arena.
  \param iterator   The iterator to fix up with.
  \param isFixupOk  Set to TRUE, and cleared when an object fails to fix up.
  \return           TRUE.
*/

























// 0x833E8A48
unsigned int Arena::FixupStart(Arena *arena, ArenaIterator *iterator, unsigned int *isFixupOk)
{

    rwDEPRECATEDM("Use FixupStart(Arena*, ArenaIterator*, const Resource&, RwBool*)");
    return FixupStart(arena, iterator, rw::Resource(arena), isFixupOk);
}

/**
  \brief Fixes up the next object of the arena (entries of the null type are skipped).
  \param iterator  The iterator FixupStart set up.
  \return          TRUE while there are objects left and the fixups succeed.
*/



// 0x833E4900
unsigned int Arena::FixupNext(ArenaIterator *iterator)
{
    Arena *arena = iterator->m_arena;
    ArenaDictEntry *entry;
    do
    {
        if (arena->numUsed <= iterator->m_dictEntry)
        {
            return FALSE;
        }
        entry = &arena->dictStart[iterator->m_dictEntry];
        ++iterator->m_dictEntry;
    }
    while (entry->typeId == RWOBJECTTYPE_NULL);

    iterator->FixupContextImpl::Serialize(*entry);
    return *iterator->m_isFixupOk != FALSE;
}

/**
  \brief Starts destructing the objects of an arena (from the last one).
  \param arena     The arena.
  \param iterator  The iterator to destruct with (DestructNext continues).
*/



















// 0x833E0B90
void Arena::DestructStart(Arena *arena, ArenaIterator *iterator)
{


    rwASSERT(iterator);

    iterator->m_arena = arena;
    iterator->m_dictEntry = arena->numUsed;
}

/**
  \brief Destructs the previous object of the arena: calls its type's destruct callback (entries
         of the null type are skipped).
  \param iterator  The iterator DestructStart set up.
  \return          TRUE while there are objects left.
*/





// 0x833E2530
unsigned int Arena::DestructNext(ArenaIterator *iterator)
{
    // The objects are destructed in the reverse order of the dictionary.
    ArenaDictEntry *entry;
    do
    {
        if (iterator->m_dictEntry == 0)
        {
            return FALSE;
        }
        --iterator->m_dictEntry;
        entry = &iterator->m_arena->dictStart[iterator->m_dictEntry];
    }
    while (entry->typeId == RWOBJECTTYPE_NULL);

    ArenaTypeReg *typeReg = rw_FindTypeReg(entry->typeId);




    rwASSERT(typeReg);

    if (typeReg->destructCB != NULL)
    {
        typeReg->destructCB(entry->ptr);
    }
    return TRUE;
}

/**
  \brief Gets the number of objects the arena exports (every object of its dictionary).
  \return  The number.
*/




// 0x833E0C18
unsigned int Arena::GetNumExportedObjects() const
{
    return numUsed;
}

/**
  \brief Gets an object of the arena: its address, type id, and the resource and resource
         descriptor of it with its other base resources.
  \param objectIndex  The object's dictionary index.
  \param retVal       Set to the object.
  \return             FALSE when there is no such object.
*/


// 0x833E6728
unsigned int Arena::GetExportedObjectByIndex(unsigned int objectIndex, ArenaExportedObject *retVal)
{

    rwASSERT(retVal);

    if (objectIndex < numUsed)
    {
        const ArenaDictEntry *entry = &dictStart[objectIndex];
        ArenaTypeReg *typeReg = rw_FindTypeReg(entry->typeId);
        retVal->ptr = entry->ptr;
        retVal->resource = ArenaAccumulateResourceForExportedObject(&dictStart[objectIndex], dictStart);
        retVal->resourceDescriptor = ArenaAccumulateResourceDescriptorForExportedObject(&dictStart[objectIndex], dictStart);
        retVal->typeId = typeReg != NULL ? typeReg->GetId() : 0;
        return TRUE;
    }

    return FALSE;
}

/**
  \brief Adds an arena to the global arena group.
  \param arena  The arena.
*/















// 0x833E9400
void ArenaSystemAddArena(Arena *arena)
{
    ArenaManager().Data().GetArenaGroup().AddArena(arena);
}

/**
  \brief Removes an arena from the global arena group.
  \param arena  The arena.
*/





// 0x833E9450
void ArenaSystemRemoveArena(Arena *arena)
{
    ArenaManager().Data().GetArenaGroup().RemoveArena(arena);
}

/**
  \brief Constructs an arena group.
  \param arenaIdMap  The map of its arenas by id.
*/







// 0x833E0C20
ArenaGroup::ArenaGroup(ArenaIdMap *arenaIdMap)
    : m_ArenaIdMap(arenaIdMap)
{

    rwASSERT(arenaIdMap);
}




// 0x833E0C98
ArenaGroup::~ArenaGroup()
{
}

/**
  \brief Finds an arena of the group by its id.
  \param id  The arena's id.
  \return    The arena, or NULL.
*/






// 0x833E6858
Arena *ArenaGroup::FindArena(unsigned int id) const
{
    ArenaIdMap::iterator it = m_ArenaIdMap->Find(id);
    if (it != m_ArenaIdMap->End())
    {
        return it->GetData();
    }
    return NULL;
}

/**
  \brief Adds an arena to the group.
  \param arena  The arena, which must not be in a group.
*/












// 0x833E8AB8
void ArenaGroup::AddArena(Arena *arena)
{
    DoAddArena(arena);



    rwASSERTM(arena->GetArenaGroup() == 0, ("Arena %p already has an ArenaGroup", arena->id));
    arena->SetArenaGroup(this);
}

/**
  \brief Removes an arena from the group.
  \param arena  The arena, which must be in this group.
*/











// 0x833E8B58
void ArenaGroup::RemoveArena(Arena *arena)
{
    DoRemoveArena(arena);



    rwASSERTM(arena->GetArenaGroup() == this, ("Arena %p is not in the correct ArenaGroup", arena->id));
    arena->SetArenaGroup(NULL);
}

/**
  \brief Enters an arena in the group's arena id map.
  \param arena  The arena, whose id must not be in use in the group.
*/










// 0x833E68D8
void ArenaGroup::DoAddArena(Arena *arena)
{
    Arena *oldArena = FindArena(arena->GetId());







    if (oldArena)
    {
        if (oldArena != arena)
        {
            rwMESSAGE(("ArenaId 0x%p already in use.", arena->id));
        }
        else
        {
            rwMESSAGE(("Arena already in the ArenaGroup."));
        }
    }
    rwASSERT(!oldArena);

    m_ArenaIdMap->Insert(ArenaIdMapHashTraits::Contained(arena->id, arena));
}

/**
  \brief Removes an arena from the group's arena id map.
  \param arena  The arena, which must be in the map.
*/











// 0x833E69B0
void ArenaGroup::DoRemoveArena(Arena *arena)
{
    ArenaIdMap::iterator iter = m_ArenaIdMap->Find(arena->id);



    rwASSERTM(iter != m_ArenaIdMap->End(), ("Arena %p is not in the ArenaGroup", arena->id));
    m_ArenaIdMap->Erase(iter);
}

/**
  \brief Creates an arena group with an arena id map for a number of arenas, and adds the null
         arena (shared by every group) to it.
  \param mapSize  The capacity of the arena id map.
*/









// 0x833E8BE0
ArenaGroupHolder::ArenaGroupHolder(unsigned int mapSize)
    : m_buffer(new rw::SeparateKeyAndDatumContained<unsigned int, Arena *>[mapSize]),
      m_arenaGroup(new ArenaGroup(new ArenaIdMap(ArenaIdMap::SPDetails(m_buffer, mapSize))))
{
    m_arenaGroup->AddSharedArena(&ArenaManager().Data().NullArenaHolder()->arena);
}

/**
  \brief Removes the null arena from the group and frees the group, its map and the map's
         buffer.
*/


// 0x833E8D00
ArenaGroupHolder::~ArenaGroupHolder()
{
    m_arenaGroup->RemoveSharedArena(&ArenaManager().Data().NullArenaHolder()->arena);

    ArenaIdMap *arenaIdMap = m_arenaGroup->GetArenaIdMap();
    delete m_arenaGroup;
    m_arenaGroup = NULL;
    delete arenaIdMap;
    delete[] m_buffer;
    m_buffer = NULL;
}

} // namespace arena
} // namespace core
} // namespace rw
