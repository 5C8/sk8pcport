// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tMassiveData: construction, sizes, entity access and arena callbacks (pointer fixup) of the
/// Massive in-game advertising entities.

#include "pegasus/massivedata.h"

#include "pegasus/pegasus.h"

#include "rw/core/arena/typereg.h"

namespace pegasus {

/// Marker written into each new entity's padding word.
enum
{
    kEntityPadMarker = 0xDEADBEEF
};

/**
  \brief Constructs an empty entity list.
*/
// 0x8375E9A8
#line 15
tMassiveData::tMassiveData()
    : m_iNumEntities(0)
    , m_pEntities(NULL)
{
}

/**
  \brief Empties the list (the memory belongs to the resource).
*/
// 0x8375E9B8
#line 24
void tMassiveData::Release()
{
    m_iNumEntities = 0;
    m_pEntities = NULL;
}

/**
  \brief Returns the arena object type of tMassiveData.
*/
// 0x8375E9C8
#line 33
RwObjectType tMassiveData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_MASSIVEDATA);
}

/**
  \brief Memory of an empty tMassiveData: its size rounded up to the alignment.
*/
// 0x83767928
#line 39
rw::ResourceDescriptor tMassiveData::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment()), GetAlignment());
}

/**
  \brief Alignment of a tMassiveData.
*/
// 0x8375E9D8
#line 48
unsigned int tMassiveData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tMassiveData structure alone.
*/
// 0x8375E9E0
#line 57
unsigned int tMassiveData::GetSize(unsigned int noneed)
{
    return sizeof(tMassiveData);
}

/**
  \brief Size of a tMassiveData with its entities: the structure (rounded up to the alignment) and the entities.
  \param Params  The number of entities.
*/
// 0x83763628
#line 65
unsigned int tMassiveData::GetSize(const tMassiveData::Parameters &Params)
{
    return ALIGNSIZE32(GetSize(0), GetAlignment()) + Params.m_iNumEntities * tEntity::GetSize();
}

/**
  \brief Constructs a tMassiveData in a resource with its entities behind it (aligned), and marks each
         entity's padding word.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The number of entities.
  \return          The tMassiveData.
*/
// 0x83763638
#line 73
tMassiveData *tMassiveData::Initialize(const rw::Resource &resource, const tMassiveData::Parameters &Params)
{
    tMassiveData *pMassiveData = new (resource.GetMemoryResource()) tMassiveData;

    pMassiveData->m_iNumEntities = Params.m_iNumEntities;
    pMassiveData->m_pEntities = ALIGNPTR<tEntity>(pMassiveData + 1, tEntity::GetAlignment());

    for (int i = 0; i < pMassiveData->m_iNumEntities; ++i)
    {
        pMassiveData->m_pEntities[i].m_Pad[0] = kEntityPadMarker;
    }

    return pMassiveData;
}

/**
  \brief Returns entity iNum (asserted to exist).
*/
// 0x8375E9E8
#line 89
tMassiveData::tEntity *tMassiveData::GetEntity(const int iNum) const
{
    rwASSERT(iNum < this->GetNumEntities());
    return &m_pEntities[iNum];
}

/**
  \brief Turns the entity pointer into an offset from the tMassiveData, for saving.
  \return offset.
*/
// 0x837636A8
#line 97
rw::core::arena::SizeAndAlignment *tMassiveData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tMassiveData *pMassiveData = static_cast<tMassiveData *>(ptr);

    Addr2Offset(ptr, pMassiveData->m_pEntities);
    return offset;
}

/**
  \brief Turns the entity offset of unfixed data back into a pointer (as Fixup).
*/
// 0x83767960
#line 121
void tMassiveData::Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Turns the entity offset of loaded data into a pointer.
  \param ptr       The tMassiveData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x837636C0
#line 128
unsigned int tMassiveData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tMassiveData *pMassiveData = static_cast<tMassiveData *>(ptr);


    rwASSERT(iterator->GetArena());

    // (Lines 134-138 of the original produced no code.) The converted copy is never used; the call is kept
    // because the binary makes it.
#line 139
    tEntity *pEntities = pMassiveData->m_pEntities; Offset2Addr(ptr, pEntities);

    // (Lines 140-155 of the original produced no code; the assert below passes __LINE__ 156.)
#line 156
    rwASSERT(iterator->GetArena());
    Offset2Addr(ptr, pMassiveData->m_pEntities);


    return 1;
}

/**
  \brief Registers the callback that fixes up tMassiveData objects when an arena is read (no destructor).
*/
// 0x837637E0
#line 165
void tMassiveData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tMassiveData objects when an arena is written.
*/
// 0x83767968
#line 174
void tMassiveData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
