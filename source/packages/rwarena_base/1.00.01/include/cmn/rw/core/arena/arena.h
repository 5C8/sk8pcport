// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare arenas: blocks of objects loaded and saved together through a dictionary, the
/// contexts that unfix, refix and fix up the pointers between those objects, and the arena groups.

#ifndef RW_CORE_ARENA_ARENA_H
#define RW_CORE_ARENA_ARENA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/atom/dynamicatomtable.h"
#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/hash/hash.h"
#include "rw/core/hash/hashcontainer.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/resource/targetresource.h"

namespace rw {
namespace core {
namespace arena {

class Arena;
struct ArenaDictEntry;
class ArenaGroup;
class ArenaIterator;
class ArenaManagerData;
class ArenaSection;
class ArenaSectionExternalArenas;
class ArenaSectionManifest;
class ArenaSectionSubreferences;
struct ArenaSectionSubreferencesRecord;
class ArenaSectionTypes;
class ArenaTypeReg;
class RefixContextImpl;
class rw_ArenaTypeRegistry;
struct rw_NullArenaHolderType;

} // namespace arena

namespace atom {

class FixupAtoms;
class StaticAtomTable;
class UnfixRefixAtoms;

} // namespace atom
} // namespace core
} // namespace rw

// DynamicArenaSubreferencesData (a member of ArenaIterator); SimpleVector holds a pointer to its
// elements, so their types are only declared here.
#include "rw/core/arena/simplevector.h"

namespace rw {
namespace core {
namespace arena {

struct ArenaDictEntry;
struct ArenaSectionSubreferencesRecord;

/// The subreferences collected while an arena is built: growable arrays of subreference records
/// and of their dictionary entries, kept the same size (AddNewSubreference appends one of each).
class DynamicArenaSubreferencesData
{
    rw::SimpleVector<ArenaSectionSubreferencesRecord> m_records;
    rw::SimpleVector<ArenaDictEntry> m_dict;

public:
    DynamicArenaSubreferencesData(rw::IResourceAllocator &allocator);

    ~DynamicArenaSubreferencesData();

    void Clear();

    ArenaSectionSubreferencesRecord *GetRecords();

    ArenaDictEntry *GetDict();

    unsigned int Size();

    unsigned int AddNewSubreference();

private:
    // not copyable (declared, never defined)
    DynamicArenaSubreferencesData(const DynamicArenaSubreferencesData &);

    DynamicArenaSubreferencesData &operator=(const DynamicArenaSubreferencesData &);
};

} // namespace arena
} // namespace core
} // namespace rw
#line 57

namespace rw {
namespace core {
namespace arena {

/// The magic number at the start of an arena file: prefix, body and suffix bytes.
struct ArenaFileHeaderMagicNumber
{
    unsigned char prefix[4];
    unsigned char body[4];
    unsigned char suffix[4];
};

/// The header of an arena file: the magic number, the byte order and pointer format of the
/// target the arena was built for, and the version and build numbers.
struct ArenaFileHeader
{
    ArenaFileHeaderMagicNumber magicNumber;
    unsigned char isBigEndian;
    unsigned char pointerSizeInBits;
    unsigned char pointerAlignment;
    unsigned char unused;
    unsigned char majorVersion[4];
    unsigned char minorVersion[4];
    unsigned int buildNo;

    bool IsValid() const;
};

/// The state of unfixing an arena (turning the pointers between its objects into ids) to save
/// it: the arena and its sections, the atom table and callback atoms are unfixed with, and the
/// object being unfixed.
class UnfixContextImpl
{
public:
    Arena *m_arena;
    ArenaSectionTypes *m_types;
    ArenaSectionExternalArenas *m_externalArenas;
    ArenaSectionSubreferences *m_subrefs;
    rw::core::atom::DynamicAtomTable *m_unfixAtomTable;
    rw::core::atom::UnfixRefixAtoms *m_unfixAtomCallback;
    void *m_baseObjectPtr;
    ArenaIterator *iterator;

    UnfixContextImpl(Arena &arena, ArenaSectionManifest &sections, rw::core::atom::DynamicAtomTable &atomTable, rw::core::atom::UnfixRefixAtoms *unfixRefixAtoms);

    void Serialize(const void *&object);

    void Serialize(ArenaDictEntry &dictEnt);

    void AddOffset(unsigned int);

    unsigned int ObjectTypeIdToIndex(unsigned int) const;

    unsigned int ConvertExistingObjectToId(void **object);

    unsigned short UnfixAtom(unsigned short globalID);

protected:
    RefixContextImpl &RefixContext();

private:
    ArenaSectionTypes &Types() const;

    ArenaSectionExternalArenas &ExternalArenas() const;

    void UpdateArenaSubreferencesLinks();

    unsigned int AddSubref(const void *obj, unsigned int objectId, unsigned int subObjectOffset);

    unsigned int FindBaseObject(Arena &arena, const void *obj, unsigned int &objectIndex);

    unsigned int FindExistingSubObject(const void *obj, unsigned int &objectIndex);

    unsigned int FindNewSubObject(Arena &arena, const void *obj, unsigned int &objectIndex, unsigned int &offset);

    ArenaSectionSubreferences &Subrefs() const;
};

/// The context an arena's objects are unfixed with (Arena::UnfixContext): the unfix state, plus
/// the base address and the size, extra size and alignment gathered while unfixing.
struct SizeAndAlignment : public UnfixContextImpl
{
    void *base;
    unsigned int size;
    unsigned int extraSize;
    unsigned int alignment;

    /**
      \brief Constructs the context for unfixing arena; base and the sizes are left unset.
      \param arena            The arena to unfix.
      \param sections         Its sections.
      \param atoms            The atom table atoms are unfixed with.
      \param unfixRefixAtoms  The atom id callback, or NULL for the runtime's global atom table.
    */
    // 0x833E1918
    SizeAndAlignment(Arena &arena, ArenaSectionManifest &sections, rw::core::atom::DynamicAtomTable &atoms, rw::core::atom::UnfixRefixAtoms *unfixRefixAtoms)
        : UnfixContextImpl(arena, sections, atoms, unfixRefixAtoms)
    {
    }
};

/// An entry of an arena's dictionary: one object (its address, relocation, size and alignment)
/// and its type.
struct ArenaDictEntry
{
    void *ptr;
    void *reloc;
    unsigned int size;
    unsigned int align;
    unsigned int typeIndex;
    unsigned int typeId;

    /**
      \brief Gets the memory the entry's object takes.
      \return  A main memory descriptor of the object's size and alignment.
    */
    // 0x833E1940
    rw::MemoryResourceDescriptor GetDescriptor() const
    {
        return rw::MemoryResourceDescriptor(size, align);
    }
};

/// An object an arena exports (Arena::GetExportedObjectByIndex): its type id, address, resource
/// and resource descriptor.
struct ArenaExportedObject
{
    unsigned int typeId;
    void *ptr;
    rw::Resource resource;
    rw::ResourceDescriptor resourceDescriptor;

    /**
      \brief Constructs an empty exported object: type 0, NULL address, no resources.
    */
    // 0x82891860
    ArenaExportedObject()
        : typeId(0),
          ptr(NULL),
          resource(),
          resourceDescriptor()
    {
    }

    ArenaExportedObject(unsigned int, void *, const rw::Resource &, const rw::ResourceDescriptor &);
};

// Defined at the end of this file; the default arena group of Arena's GetResourceDescriptor and
// Initialize.
inline ArenaGroup &GetGlobalArenaGroup();

/// An arena: a block of objects that are loaded and saved together. A dictionary lists its
/// objects (an object's id is its arena's id and its dictionary index); its sections hold the
/// object types, the external arenas it refers to, the subreferences and the atoms.
class Arena
{
    typedef ArenaIterator FixupContext;
    typedef SizeAndAlignment UnfixContext;
    typedef ArenaIterator RefixContext;
public:
    ArenaFileHeader fileHeader;
    unsigned int id;
    unsigned int numEntries;
    unsigned int numUsed;
    unsigned int alignment;
    unsigned int virt;
    ArenaDictEntry *dictStart;
    ArenaSectionManifest *sections;
    void *base;
private:
    SizeAndAlignment *m_unfixContext;
    ArenaIterator *m_fixContext;
    rw::ResourceDescriptor m_resourceDescriptor;
    rw::ResourceDescriptor m_resourcesUsed;
    rw::TargetResource m_resource;
    ArenaGroup *m_arenaGroup;

public:
    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int dictSize, unsigned int virt_, unsigned int arenaId, ArenaSection *sections_, const rw::ResourceDescriptor &bodyDescriptor, const ArenaGroup &arenaGroup = GetGlobalArenaGroup());

    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int dictSize, unsigned int virt_, unsigned int poolSize, unsigned int arenaId, ArenaSection *sections_, const ArenaGroup &arenaGroup);

    /**
      \brief Gets the memory the arena takes.
      \return  Its resource descriptor.
    */
    // 0x831F80B0
    const rw::ResourceDescriptor &GetResourceDescriptor() const
    {
        return m_resourceDescriptor;
    }

    /**
      \brief Gets the memory the arena takes.
      \return  Its resource descriptor.
    */
    // 0x82880D10
    rw::ResourceDescriptor &GetResourceDescriptor()
    {
        return m_resourceDescriptor;
    }

    static Arena *Initialize(const rw::Resource &resource, unsigned int dictSize, unsigned int virt_, unsigned int arenaId, ArenaSection *sections_, const rw::ResourceDescriptor &bodyDescriptor, const ArenaGroup &arenaGroup = GetGlobalArenaGroup());

    static Arena *Initialize(const rw::Resource &resource, unsigned int dictSize, unsigned int virt_, unsigned int poolSize, unsigned int arenaId, ArenaSection *sections_, const ArenaGroup &arenaGroup);

    static unsigned int GetAlignment(unsigned int dictSize, unsigned int virt_, unsigned int poolSize, unsigned int arenaId, ArenaSection *sections_);

    static unsigned int GetSize(unsigned int dictSize, unsigned int virt_, unsigned int poolSize, unsigned int arenaId, ArenaSection *sections_);

    static Arena *InitializeFromMemoryDump(const rw::Resource &resource, rw::core::atom::FixupAtoms *fixupAtomsCallback, ArenaGroup &arenaGroup);

    static Arena *InitializeFromMemoryDump(Arena *arena, rw::core::atom::FixupAtoms *fixupAtomsCallback, ArenaGroup &arenaGroup);

    void Release();

    /**
      \brief Gets the memory the arena was built in.
      \return  Its resource (the target resource as a resource).
    */
    // 0x8288A4F0
    rw::Resource GetResource() const
    {
        return m_resource.ToResource();
    }

    unsigned int AddObject(const rw::Resource &obj, unsigned int typeId, const rw::ResourceDescriptor &resourceDescriptor);

    rw::Resource Allocate(const rw::ResourceDescriptor &resourceDescriptor);

    unsigned int ObjectToId(const void *object);

    const void *IdToObject(unsigned int id_) const;

    void *IdToObject(unsigned int id_);

    /**
      \brief Replaces the object id held in a pointer with the address of that object (when the
             arena is fixed up).
      \param ptr  The pointer: an object id on entry, the object's address on return.
    */
    // 0x833E3998: ReplaceIdWithObject<rw::core::atom::StaticAtomTable>
    // 0x833FFDC8: ReplaceIdWithObject<void>
    // 0x83404A60: ReplaceIdWithObject<renderengine::IndexBuffer>
    // 0x83404A98: ReplaceIdWithObject<renderengine::VertexBuffer>
    // 0x83404BB8: ReplaceIdWithObject<renderengine::ProgramBuffer const>
    // 0x83404BF0: ReplaceIdWithObject<renderengine::ProgramVariableBuffer const>
    // 0x83404C60: ReplaceIdWithObject<D3DSurface>
    // 0x83404CD0: ReplaceIdWithObject<renderengine::VertexDescriptor const>
    // 0x8340EC18: ReplaceIdWithObject<rw::collision::Aggregate>
    // 0x8342ED08: ReplaceIdWithObject<rw::physics::AssemblyDefinition const>
    // 0x8342ED40: ReplaceIdWithObject<rw::BitTable const>
    // 0x8342EDB0: ReplaceIdWithObject<rw::BitTable>
    // 0x8343C4C0: ReplaceIdWithObject<rw::physics::Part>
    // 0x8343C4F8: ReplaceIdWithObject<rw::physics::Drive>
    // 0x8343C5D8: ReplaceIdWithObject<rw::physics::JointFrames>
    // 0x8343C610: ReplaceIdWithObject<rw::physics::JointLimits>
    // 0x8343C648: ReplaceIdWithObject<rw::physics::Joint>
    // 0x8343C798: ReplaceIdWithObject<rw::collision::Volume const>
    // 0x8343C7D0: ReplaceIdWithObject<rw::math::vpu::Matrix44Affine const>
    // 0x8343C808: ReplaceIdWithObject<rw::physics::Inertia const>
    // 0x8343C840: ReplaceIdWithObject<rw::physics::RigidBody>
    // 0x8343C878: ReplaceIdWithObject<rw::physics::Material const>
    // 0x8343C8E8: ReplaceIdWithObject<rw::collision::Volume>
    // 0x837660E0: ReplaceIdWithObject<pegasus::tRModelData>
    // 0x83766118: ReplaceIdWithObject<pegasus::tCModelData>
    // 0x83766380: ReplaceIdWithObject<renderengine::VertexDescriptor>
    // 0x837663B8: ReplaceIdWithObject<renderengine::MeshHelper>
    // 0x837663F0: ReplaceIdWithObject<pegasus::tRMeshData>
    // 0x83766460: ReplaceIdWithObject<pegasus::tRBlendShapeData>
    // 0x837664D0: ReplaceIdWithObject<pegasus::tRMaterial>
    // 0x83766578: ReplaceIdWithObject<pegasus::tWorldPainterQuadTreeData>
    // 0x837665B0: ReplaceIdWithObject<pegasus::tWorldPainterDictionaryData>
    template <class T>
    void ReplaceIdWithObject(T *&ptr)
    {
        ptr = static_cast<T *>(IdToObject(reinterpret_cast<unsigned int>(ptr)));
    }

    /**
      \brief Replaces an object's address held in a pointer with the object's id (when the arena
             is unfixed).
      \param ptr  The pointer: the object's address on entry, its id on return.
    */
    // 0x833EA5B0: ReplaceObjectWithId<rw::core::atom::StaticAtomTable>
    // 0x834049B8: ReplaceObjectWithId<void>
    // 0x834049F0: ReplaceObjectWithId<renderengine::IndexBuffer>
    // 0x83404A28: ReplaceObjectWithId<renderengine::VertexBuffer>
    // 0x83404B48: ReplaceObjectWithId<renderengine::ProgramBuffer const>
    // 0x83404B80: ReplaceObjectWithId<renderengine::ProgramVariableBuffer const>
    // 0x83404C28: ReplaceObjectWithId<D3DSurface>
    // 0x83404C98: ReplaceObjectWithId<renderengine::VertexDescriptor const>
    // 0x8340EBE0: ReplaceObjectWithId<rw::collision::Aggregate>
    // 0x8342EC98: ReplaceObjectWithId<rw::physics::AssemblyDefinition const>
    // 0x8342ECD0: ReplaceObjectWithId<rw::BitTable const>
    // 0x8342ED78: ReplaceObjectWithId<rw::BitTable>
    // 0x8343C450: ReplaceObjectWithId<rw::physics::Part>
    // 0x8343C488: ReplaceObjectWithId<rw::physics::Drive>
    // 0x8343C530: ReplaceObjectWithId<rw::physics::JointFrames>
    // 0x8343C568: ReplaceObjectWithId<rw::physics::JointLimits>
    // 0x8343C5A0: ReplaceObjectWithId<rw::physics::Joint>
    // 0x8343C680: ReplaceObjectWithId<rw::collision::Volume const>
    // 0x8343C6B8: ReplaceObjectWithId<rw::math::vpu::Matrix44Affine const>
    // 0x8343C6F0: ReplaceObjectWithId<rw::physics::Inertia const>
    // 0x8343C728: ReplaceObjectWithId<rw::physics::RigidBody>
    // 0x8343C760: ReplaceObjectWithId<rw::physics::Material const>
    // 0x8343C8B0: ReplaceObjectWithId<rw::collision::Volume>
    // 0x83766070: ReplaceObjectWithId<pegasus::tRModelData>
    // 0x837660A8: ReplaceObjectWithId<pegasus::tCModelData>
    // 0x837662D8: ReplaceObjectWithId<renderengine::VertexDescriptor>
    // 0x83766310: ReplaceObjectWithId<renderengine::MeshHelper>
    // 0x83766348: ReplaceObjectWithId<pegasus::tRMeshData>
    // 0x83766428: ReplaceObjectWithId<pegasus::tRBlendShapeData>
    // 0x83766498: ReplaceObjectWithId<pegasus::tRMaterial>
    // 0x83766508: ReplaceObjectWithId<pegasus::tWorldPainterQuadTreeData>
    // 0x83766540: ReplaceObjectWithId<pegasus::tWorldPainterDictionaryData>
    template <class T>
    void ReplaceObjectWithId(T *&ptr)
    {
        ptr = reinterpret_cast<T *>(ObjectToId(ptr));
    }

    unsigned int ConvertExistingObjectToId(void **object);

    unsigned int UnfixStart(ArenaIterator *iterator, void *base_);

    static unsigned int UnfixNext(ArenaIterator *iterator);

    static unsigned int RefixStart(ArenaIterator *iterator, unsigned int (*writeCB)(void *, unsigned int, unsigned int));

    static unsigned int RefixStart(ArenaIterator *iterator, unsigned int (*writeCB)(void *, unsigned int, unsigned int, void *), void *data);

private:
    static unsigned int RefixStart(ArenaIterator *iterator);

public:
    static unsigned int RefixNext(ArenaIterator *iterator);

    static unsigned int FixupStart(Arena *arena, ArenaIterator *iterator, const rw::Resource &resource, unsigned int *isFixupOk);

    static unsigned int FixupStart(Arena *arena, ArenaIterator *iterator, unsigned int *isFixupOk);

    static unsigned int FixupNext(ArenaIterator *iterator);

    static void DestructStart(Arena *arena, ArenaIterator *iterator);

    static unsigned int DestructNext(ArenaIterator *iterator);

    // 0x833E01D0
    unsigned int GetId() const
    {
        return id;
    }

    unsigned int GetNumExportedObjects() const;

    unsigned int GetExportedObjectByIndex(unsigned int objectIndex, ArenaExportedObject *retVal);

    // 0x82880D20
    void SetArenaGroup(ArenaGroup *arenaGroup)
    {
        m_arenaGroup = arenaGroup;
    }

    // 0x833E01D8
    ArenaGroup *GetArenaGroup()
    {
        return m_arenaGroup;
    }

    unsigned int GetUserVersionNumber() const;

    void SetUserVersionNumber(const unsigned int);

private:
    static void WriteDictionary(Arena &arena, ArenaIterator *iterator);
};

/// The state of fixing up a loaded arena (turning ids back into pointers): where to report
/// whether the fixup succeeded, the arena's local atom table and the callback atoms are fixed
/// up with.
class FixupContextImpl
{
protected:
    unsigned int *m_isFixupOk;
    const rw::core::atom::StaticAtomTable *m_fixupAtomTable;
    rw::core::atom::FixupAtoms *fixupAtomCallback;

public:
    FixupContextImpl();

    void Serialize(ArenaDictEntry &entry);

    unsigned short FixupAtom(unsigned short arenaLocalID) const;

    // 0x833E01E0
    void SetArenaLocalAtomTable(const rw::core::atom::StaticAtomTable &table)
    {
        m_fixupAtomTable = &table;
    }

    // 0x833E01E8
    void SetFixupCallback(rw::core::atom::FixupAtoms *fixupCallback)
    {
        fixupAtomCallback = fixupCallback;
    }

private:
    ArenaSectionTypes &Types();

    ArenaIterator &Iterator();
};

/// The debug copy of a refix context's write callbacks, with the number of bytes written so
/// far (checked by ArenaIterator::DebugCheckWritten).
struct rw_DebugWriteCBStruct
{
    unsigned int (*m_writeCB)(void *, unsigned int, unsigned int);
    unsigned int (*m_writeCBWithData)(void *, unsigned int, unsigned int, void *);
    void *m_writeCBData;
    unsigned int m_sizeWritten;
};

/// The state of refixing an arena (writing it out with ids for pointers): the alignment needed,
/// the write callback (with or without user data), the temporary storage, the atom table and
/// callback atoms are refixed with, and the object being refixed.
class RefixContextImpl
{
public:
    rw::ResourceDescriptor m_alignmentRequirements;
protected:
    unsigned int (*m_writeCB)(void *, unsigned int, unsigned int);
    unsigned int (*m_writeCBWithData)(void *, unsigned int, unsigned int, void *);
    void *m_writeCBData;
    rw_DebugWriteCBStruct m_DebugCBStruct;
    rw::IResourceAllocator *m_refixStorageAllocator;
    rw::Resource m_refixStorage;
    rw::ResourceDescriptor m_refixStorageUsage;
    const rw::core::atom::DynamicAtomTable *m_refixAtomTable;
    rw::core::atom::UnfixRefixAtoms *m_refixAtomCallback;
    void *m_baseObjectPtr;

public:
    RefixContextImpl();

    ~RefixContextImpl();

    void AllocateTemporaryRefixStorage(const rw::ResourceDescriptor &requirements);

    void SetTemporaryRefixStorageAllocator(rw::IResourceAllocator *allocator);

    rw::Resource GetTemporaryRefixStorage() const;

    rw::ResourceDescriptor GetTemporaryRefixStorageUsage() const;

    unsigned short RefixAtom(unsigned short arenaLocalID) const;

    void Serialize(ArenaDictEntry &entry);

    // 0x833E01F0
    void SetRefixAtomTable(const rw::core::atom::DynamicAtomTable *atoms)
    {
        m_refixAtomTable = atoms;
    }

protected:
    /**
      \brief Sets the callback that writes the refixed data.
      \param writeCB  The write callback.
    */
    // 0x833E01F8
    void SetWriteCB(unsigned int (*&writeCB)(void *, unsigned int, unsigned int))
    {
        m_writeCB = writeCB;
        m_writeCBWithData = NULL;
        m_writeCBData = NULL;
    }

    /**
      \brief Sets a callback with user data that writes the refixed data.
      \param writeCB  The write callback.
      \param data     The user data passed to it.
    */
    // 0x833E0210
    void SetWriteCB(unsigned int (*&writeCB)(void *, unsigned int, unsigned int, void *), void *data)
    {
        m_writeCB = NULL;
        m_writeCBWithData = writeCB;
        m_writeCBData = data;
    }

    /**
      \brief Writes data through the write callback that is set.
      \param ptr     The data.
      \param size    Its size in bytes.
      \param prePad  The padding to write before it.
      \return        What the callback returns.
    */
    // 0x833E0228
    unsigned int CallWriteCB(void *ptr, unsigned int size, unsigned int prePad) const
    {
        if (m_writeCB != NULL)
        {
            return m_writeCB(ptr, size, prePad);
        }
        return m_writeCBWithData(ptr, size, prePad, m_writeCBData);
    }

private:
    ArenaSectionTypes &Types();

    ArenaIterator &Iterator();
};

/// The iterator that walks an arena's dictionary to fix up, refix or destruct its objects. It
/// is the arena's fixup and refix context, and keeps the current offset, the atom table and
/// subreferences gathered and the memory used while the arena is written.
class ArenaIterator : public FixupContextImpl, public RefixContextImpl
{
    // Arena's static members (the fixup, refix and destruct walks) use its private and protected
    // members directly.
    friend class Arena;

public:
    Arena *m_arena;
    void *offset;
    rw::DeprecatedProxiedPtrType<Arena> arena;
    rw::DeprecatedProxiedPtrType<void> origOffset;
    rw::DeprecatedProxiedPtrType<void> dictStart;
    rw::DeprecatedProxied<unsigned int> align;
    rw::DeprecatedProxied<unsigned int> dictEntry;
    rw::DeprecatedProxied<unsigned int (__cdecl*)(void *,unsigned int,unsigned int)> writeCB;
    rw::DeprecatedProxiedPtrType<unsigned int> isFixupOk;
private:
    void *m_origOffset;
    void *m_dictStart;
    unsigned int m_align;
    unsigned int m_dictEntry;
    bool m_arenaLocalAtomTableAdded;
    rw::core::atom::DynamicAtomTable m_unfixRefixAtomTable;
    rw::core::atom::UnfixRefixAtoms *m_unfixRefixAtoms;
    rw::ResourceDescriptor m_resourceDescriptor;
    rw::IResourceAllocator *m_temporaryStorageAllocator;
    DynamicArenaSubreferencesData m_subreferencesData;
    rw::Resource m_subreferencesResource;

public:
    ArenaIterator();

    ~ArenaIterator();

    /**
      \brief Advances the write offset by a number of bytes, adding them to the main memory used.
      \param addVal  The number of bytes.
    */
    // 0x833E1978
    void AddOffset(unsigned int addVal)
    {
        offset = static_cast<char *>(offset) + addVal;
        m_resourceDescriptor.GetBaseResourceDescriptor(rw::BASERESOURCE_MAINMEMORY) += rw::BaseResourceDescriptor(addVal, 1);
    }

    /**
      \brief Aligns the write offset, and the main memory used, to a number of bytes.
      \param alignTo  The alignment (a power of 2).
    */
    // 0x833E19B0
    void Align(unsigned int alignTo)
    {
        offset = rw::MemAlign(offset, alignTo);
        rw::MemoryResourceDescriptor &mainMemory = m_resourceDescriptor.GetMemoryResourceDescriptor();
        mainMemory.Align(rw::MemoryResourceDescriptor(0, alignTo));
    }

    // 0x833E0260
    rw::ResourceDescriptor &GetResourceDescriptor()
    {
        return m_resourceDescriptor;
    }

    /**
      \brief Writes data through the refix context's write callback.
      \param ptr     The data.
      \param size    Its size in bytes.
      \param prePad  The padding to write before it.
      \return        What the callback returns.
    */
    // 0x833E0268
    unsigned int WriteCallback(void *ptr, unsigned int size, unsigned int prePad) const
    {
        return CallWriteCB(ptr, size, prePad);
    }

    // 0x833E02A0
    Arena *GetArena() const
    {
        return m_arena;
    }

    void SetUnfixRefixAtomIDCallback(rw::core::atom::UnfixRefixAtoms *);

    void Serialize(const void *&object) const;

    void SetTemporaryStorageAllocator(rw::IResourceAllocator *allocator);

    rw::IResourceAllocator &GetTemporaryStorageAllocator();

    void UpdateSubreferencesData();

    unsigned int AddNewSubreference();

    ArenaSectionSubreferences &Subrefs() const;

    ArenaSectionExternalArenas &ExternalArenas() const;

    /**
      \brief Asserts that the write offset matches the number of bytes the write callbacks wrote.
    */
    // 0x833E02A8 (#line: the original header has this function on line 1150, its assert on 1153)
    void DebugCheckWritten()
#line 1150
    {
        // offset counts from 0 while refixing, so it is the number of bytes that should have
        // been written.
        rwASSERTM(reinterpret_cast<HostPtr>(offset) == m_DebugCBStruct.m_sizeWritten, ("Data written / data offset mismatch"));
    }
#line 685 // back to this file's own line numbers (keep in step when editing above)

private:
    UnfixContextImpl &UnfixContext();

    RefixContextImpl &RefixContext();

    FixupContextImpl &FixupContext();

    // Not copyable (declared, never defined).
    ArenaIterator(const ArenaIterator &);

    ArenaIterator &operator=(const ArenaIterator &);
};

/// The hash traits of the arena id map: arenas hashed by their 32-bit id, 0xFFFFFFFF marking an
/// empty slot.
class ArenaIdMapHashTraits
{
public:
    typedef unsigned int KeyType;
    typedef Arena *DatumType;
    typedef rw::SeparateKeyAndDatumContained<unsigned int,Arena *> Contained;

    /**
      \brief Gets the key that marks an empty slot.
      \return  0xFFFFFFFF, an id no arena has.
    */
    // 0x833E0330
    static const KeyType BadKey()
    {
        return 0xFFFFFFFF;
    }

    /**
      \brief Gets the contents of an empty slot.
      \return  The bad key without an arena.
    */
    // 0x833E1A58
    static const Contained DefaultContained()
    {
        return Contained(BadKey(), NULL);
    }

    // 0x833E1A70
    static const KeyType &GetKey(const Contained &obj)
    {
        return obj.GetKey();
    }

    static DatumType &GetData(Contained &);

    static const DatumType &GetData(const Contained &);

    /**
      \brief Hashes an arena id.
      \param hashSize  The number of slots.
      \param key       The arena id.
      \return          The slot index.
    */
    // 0x833E0338
    static unsigned int Hash(unsigned int hashSize, const KeyType &key)
    {
        return rw::RwHash32UInt32(key, rw::RWHASH32_INIT) % hashSize;
    }

    // 0x833E0388
    static bool EqualTo(const KeyType &lhs, const KeyType &rhs)
    {
        return lhs == rhs;
    }

    static unsigned int GetAlign();
};

/// The map from arena ids to arenas of an arena group.
typedef rw::HashContainer<rw::PreallocatedBufferPolicy<ArenaIdMapHashTraits>, ArenaIdMapHashTraits> ArenaIdMap;

/// The arena manager: gives access to the arena system's global data. GetGlobalArenaGroup makes
/// one on the stack to reach the global arena group.
class ArenaManager
{
public:
    // 0x833E03A0
    ArenaManager()
    {
    }

    // 0x833E03B0
    virtual ~ArenaManager()
    {
    }

    virtual ArenaManagerData &Data() const;
};

/// A group of arenas, which find each other by id through the group's arena id map.
class ArenaGroup
{
    ArenaIdMap *m_ArenaIdMap;

public:
    /**
      \brief Constructs a group without an arena id map.
    */
    // 0x833E0408
    ArenaGroup()
        : m_ArenaIdMap(NULL)
    {
    }

    ArenaGroup(ArenaIdMap *arenaIdMap);

    ~ArenaGroup();

    Arena *FindArena(unsigned int id) const;

    void AddArena(Arena *arena);

    void RemoveArena(Arena *arena);

    /**
      \brief Adds an arena that is shared with other groups.
      \param arena  The arena.
    */
    // 0x833E8020
    void AddSharedArena(Arena *arena)
    {
        DoAddArena(arena);
    }

    /**
      \brief Removes an arena that is shared with other groups.
      \param arena  The arena.
    */
    // 0x833E8028
    void RemoveSharedArena(Arena *arena)
    {
        DoRemoveArena(arena);
    }

    // 0x833E0418
    ArenaIdMap *&GetArenaIdMap()
    {
        return m_ArenaIdMap;
    }

private:
    void DoAddArena(Arena *arena);

    void DoRemoveArena(Arena *arena);
};

/// Owns an arena group and the buffer of its arena id map (sized for a given number of arenas).
class ArenaGroupHolder
{
    rw::SeparateKeyAndDatumContained<unsigned int,Arena *> *m_buffer;
    ArenaGroup *m_arenaGroup;

public:
    ArenaGroupHolder(unsigned int mapSize);

    ~ArenaGroupHolder();

    // 0x833E0420
    ArenaGroup &GetArenaGroup()
    {
        return *m_arenaGroup;
    }

private:
    // Not copyable (declared, never defined).
    ArenaGroupHolder(ArenaGroupHolder &);

    ArenaGroupHolder &operator=(ArenaGroupHolder &);
};

/// The arena system's global data: the type registry, the global arena group, the storage the
/// null arena is built in, and whether the system is open.
class ArenaManagerData
{
    rw_ArenaTypeRegistry *m_typeRegistry;
    ArenaGroup m_ArenaGroup;
    unsigned char m_NullArena[1024];
    rw_NullArenaHolderType *m_NullArenaHolder;
    unsigned int m_isOpen;

public:
    /**
      \brief Constructs the data of a closed arena system: no type registry, no arena id map,
             no null arena.
    */
    // 0x833E1A78
    ArenaManagerData()
        : m_typeRegistry(NULL),
          m_ArenaGroup(),
          m_NullArenaHolder(NULL),
          m_isOpen(0)
    {
    }

    /**
      \brief Empties the global arena id map, if there is one.
    */
    // 0x833E62E8
    ~ArenaManagerData()
    {
        ArenaIdMap *arenaIdMap = GetArenaIdMap();
        if (arenaIdMap != NULL)
        {
            arenaIdMap->Clear();
        }
    }

    // 0x833E0428
    rw_ArenaTypeRegistry *&TypeRegistry()
    {
        return m_typeRegistry;
    }

    // 0x833E0430
    ArenaGroup &GetArenaGroup()
    {
        return m_ArenaGroup;
    }

    // 0x833E0438
    ArenaIdMap *&GetArenaIdMap()
    {
        return m_ArenaGroup.GetArenaIdMap();
    }

    // 0x833E0440
    rw_NullArenaHolderType *&NullArenaHolder()
    {
        return m_NullArenaHolder;
    }

    /**
      \brief Gets the null arena, which is built in place in this object's storage.
      \return  The null arena holder.
    */
    // 0x833E0448
    rw_NullArenaHolderType *NullArena()
    {
        return reinterpret_cast<rw_NullArenaHolderType *>(m_NullArena);
    }

    // 0x833E0450
    unsigned int &IsOpen()
    {
        return m_isOpen;
    }
};

/// Reads an arena from a block of memory: its header, the rest of its main memory and its other
/// base resources, from a position that advances as it reads.
class ArenaReaderFromMemoryResource
{
    void *m_resource;
    rw::BaseResourceDescriptor m_descriptor;
    unsigned int m_pos;

public:
    ArenaReaderFromMemoryResource(void *const &, const rw::BaseResourceDescriptor &);

    void ReadHeader(Arena &);

    void ReadRemainingMainMemory(void *, unsigned int);

    void ReadBaseResource(unsigned int, rw::Resource &, void *, unsigned int);
};

/// A subreference: a pointer into an object of an arena, as the object's id and the offset in it.
struct ArenaSectionSubreferencesRecord
{
    unsigned int objectId;
    unsigned int offset;
};

/// The header of the arena type registry: the number of entries and of entries used.
struct rw_ArenaTypeRegHeader
{
    unsigned int numEntries;
    unsigned int numUsed;
};

Arena *rw_FindArena(unsigned int arenaId);

ArenaTypeReg *rw_FindTypeReg(unsigned int typeId);

ArenaIdMap *GetDefaultArenaMap();

void rwArenaOpen(void *buf, unsigned int bufSize, ArenaIdMap *arenaIdMap);

void rwArenaClose();

Arena *ArenaFind(unsigned int id);

void ArenaSystemAddArena(Arena *arena);

void ArenaSystemRemoveArena(Arena *arena);

/**
  \brief Gets the global arena group: the group of the arena manager's data.
  \return  The global arena group.
*/
// 0x833E0458
inline ArenaGroup &GetGlobalArenaGroup()
{
    return ArenaManager().Data().GetArenaGroup();
}

/**
  \brief Checks that a value fits the 32-bit fields of arenas (it survives a round trip
         through unsigned int).
  \param value  The value.
  \return       Non-zero when it fits.
*/
// 0x833E14B8: IsSmallEnoughForuint32_t<int>
// 0x833E14E0: IsSmallEnoughForuint32_t<unsigned int>
template <class T>
inline unsigned int IsSmallEnoughForuint32_t(const T &value)
{
    return static_cast<T>(static_cast<unsigned int>(value)) == value;
}

} // namespace arena
} // namespace core
} // namespace rw

#endif // RW_CORE_ARENA_ARENA_H
