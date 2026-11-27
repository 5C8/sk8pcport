// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tVersionData: construction, sizes and arena callbacks of the pegasus data version, and adding,
/// finding and checking it in an arena.

#include "pegasus/versiondata.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/resource/resourceallocatorregistry.h"

namespace pegasus {

/**
  \brief Constructs a version 0.0.
*/
// 0x8375EF30
#line 15
tVersionData::tVersionData()
{
    m_uiVersion = 0;
    m_uiRevision = 0;
}

/**
  \brief Clears the version.
*/
// 0x8375EF40
#line 24
void tVersionData::Release()
{
    m_uiVersion = 0;
    m_uiRevision = 0;
}

/**
  \brief Returns the arena object type of tVersionData.
*/
// 0x8375EF50
#line 33
RwObjectType tVersionData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_VERSIONDATA);
}

/**
  \brief Memory of a tVersionData: its size rounded up to the alignment.
*/
// 0x83768E48
#line 39
rw::ResourceDescriptor tVersionData::GetResourceDescriptor()
{

    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tVersionData.
*/
// 0x8375EF60
#line 48
unsigned int tVersionData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of a tVersionData.
*/
// 0x8375EF68
#line 57
unsigned int tVersionData::GetSize(unsigned int noneed)
{
    return sizeof(tVersionData);
}

/**
  \brief Constructs a version 0.0 in a resource.
  \return The tVersionData (NULL when the resource has no memory).
*/
// 0x83764BC8
#line 64
tVersionData *tVersionData::Initialize(const rw::Resource &resource)
{
    return new (resource.GetMemoryResource()) tVersionData;
}

/**
  \brief Nothing to unfix: a version holds no pointers.
  \return offset.
*/
// 0x8375EF70
#line 71
rw::core::arena::SizeAndAlignment *tVersionData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    // (Lines 73-78 of the original produced no code.)
#line 79
    return offset;
}

/**
  \brief Nothing to refix (as Fixup).
*/
// 0x83764BF0
#line 83
void tVersionData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Nothing to fix up: a version holds no pointers; only checks the arena.
  \param iterator  Arena iterator (only asserted).
  \return          1 (success).
*/
// 0x8375EF78
#line 90
unsigned int tVersionData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    // (Lines 92-94 of the original produced no code.)
#line 95
    rwASSERT(iterator->GetArena());
    // (Lines 96-103 of the original produced no code.)
#line 104
    rwASSERT(iterator->GetArena());


    return 1;
}

/**
  \brief Registers the callback that "fixes up" tVersionData objects when an arena is read (no destructor).
*/
// 0x8375F040
#line 112
void tVersionData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->destructCB = NULL;
    typeReg->fixupCB = Fixup;
}

/**
  \brief Registers the callbacks that unfix and refix tVersionData objects when an arena is written.
*/
// 0x83764BF8
#line 121
void tVersionData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

/**
  \brief Adds the current version (VERSION.REVISION) to an arena, in memory of the default allocator.
  \param pArena  The arena being built.
*/
// 0x83768E80
#line 133
void tVersionData::AddToArena(rw::core::arena::Arena *pArena)
{


    unsigned int id = pArena->AddObject(rw::ResourceAllocatorRegistry::GetDefaultAllocator().Allocate(GetResourceDescriptor()), GetRwType(), GetResourceDescriptor());
    tVersionData *pVersionData = static_cast<tVersionData *>(pArena->IdToObject(id));

    pVersionData->m_uiVersion = VERSION;
    pVersionData->m_uiRevision = REVISION;
}

/**
  \brief Finds the version among the objects an arena exports.
  \param pArena  The loaded arena.
  \return        The first exported tVersionData, or NULL when the arena has none.
*/
// 0x83768F10
#line 149
const tVersionData *tVersionData::GetFromArena(rw::core::arena::Arena *pArena)
{
    for (unsigned int i = 0; i < pArena->GetNumExportedObjects(); ++i)
    {
        rw::core::arena::ArenaExportedObject object;

        pArena->GetExportedObjectByIndex(i, &object);

        if (object.typeId == GetRwType())
        {
            return static_cast<const tVersionData *>(object.ptr);
        }
    }
    return NULL;
}

/**
  \brief Checks that an arena's pegasus data has the current version.
  \param pArena  The loaded arena.
  \return        true when the arena has no version data or its version is VERSION.
*/
// 0x83768FE0
#line 171
bool tVersionData::CheckArenaVersion(rw::core::arena::Arena *pArena)
{
    // An arena without version data is accepted.
    const tVersionData *pVersionData;
    if ((pVersionData = GetFromArena(pArena)) == NULL)
        return true;

    return pVersionData->m_uiVersion == VERSION;
}

} // namespace pegasus
