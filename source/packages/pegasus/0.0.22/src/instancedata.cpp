// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tInstanceData: construction, sizes and arena callbacks (model ids and pointer fixup) of the
/// instances of one type placed in the world.

#include "pegasus/instancedata.h"

#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs an empty instance list.
*/
// 0x8375E860
#line 16
tInstanceData::tInstanceData()
    : m_TypeID(0)
    , m_uiNumInstances(0)
{
    m_Instances.Offset = 0;
    m_uiNumStrings = 0;
    m_StringList.Offset = 0;
}

/**
  \brief Empties the list (the memory belongs to the resource).
*/
// 0x8375E880
#line 28
void tInstanceData::Release()
{
    m_TypeID = 0;
    m_uiNumInstances = 0;
    m_Instances.Offset = 0;
    m_uiNumStrings = 0;
    m_StringList.Offset = 0;
}

/**
  \brief Returns the arena object type of tInstanceData.
*/
// 0x8375E8A0
#line 40
RwObjectType tInstanceData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_INSTANCEDATA);
}

/**
  \brief Memory of an empty tInstanceData: its size rounded up to the alignment.
*/
// 0x83767090
#line 46
rw::ResourceDescriptor tInstanceData::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment()), GetAlignment());
}

/**
  \brief Alignment of a tInstanceData.
*/
// 0x83762E80
#line 55
unsigned int tInstanceData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Alignment of a tInstanceData.
*/
// 0x8375E8B0
#line 62
unsigned int tInstanceData::GetAlignment()
{
    return 16;
}

/**
  \brief Size of the tInstanceData structure alone.
*/
// 0x8375E8B8
#line 70
unsigned int tInstanceData::GetSize(unsigned int numValues)
{
    return sizeof(tInstanceData);
}

/**
  \brief Constructs an empty tInstanceData in a resource.
  \return The tInstanceData (NULL when the resource has no memory).
*/
// 0x83762E88
#line 77
tInstanceData *tInstanceData::Initialize(const rw::Resource &resource)
{
    return new (resource.GetMemoryResource()) tInstanceData;
}

/**
  \brief Size of a tInstanceData with its data: the structure (rounded up to the alignment), the instances and
         the string list.
  \param Params  The number of instances and the size of the string list.
*/
// 0x83762EB8
#line 86
unsigned int tInstanceData::GetSize(const tInstanceData::Parameters &Params)
{
    return ALIGNSIZE32(GetSize(0), GetAlignment())
        + Params.m_uiNumInstances * sizeof(tInstance)
        + Params.m_uiStringSize;
}

/**
  \brief Constructs a tInstanceData in a resource with its instances, then the string list, right behind it
         (m_uiNumStrings is left 0).
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The number of instances and the size of the string list.
  \return          The tInstanceData.
*/
// 0x83762ED8
#line 95
tInstanceData *tInstanceData::Initialize(const rw::Resource &resource, const tInstanceData::Parameters &Params)
{
    tInstanceData *pInstanceData = new (resource.GetMemoryResource()) tInstanceData;

    pInstanceData->m_uiNumInstances = Params.m_uiNumInstances;
    pInstanceData->m_Instances.Pointer = reinterpret_cast<tInstance *>(pInstanceData + 1);
    pInstanceData->m_StringList.Pointer = reinterpret_cast<unsigned char *>(pInstanceData->m_Instances.Pointer + Params.m_uiNumInstances);
    return pInstanceData;
}

/**
  \brief Prepares the instances for saving: their render and collision models (those that are set) become
         arena object ids; the instance and string list pointers and each instance's name, description,
         component and category become offsets from the tInstanceData.
  \param ptr     The tInstanceData.
  \param offset  Unfix context (its iterator's arena gives the ids).
  \return        offset.
*/
// 0x837670C8
#line 106
rw::core::arena::SizeAndAlignment *tInstanceData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tInstanceData *pInstanceData = static_cast<tInstanceData *>(ptr);
    rw::core::arena::Arena *pArena = offset->iterator->GetArena();
    rwASSERT(pArena);

    // The instances are walked through their address, read before it becomes an offset.
    tInstance *pInstances = pInstanceData->m_Instances.Pointer;
    unsigned int iNumInstances = pInstanceData->m_uiNumInstances;

    Addr2Offset(ptr, pInstanceData->m_Instances.Pointer);
    Addr2Offset(ptr, pInstanceData->m_StringList.Pointer);

    for (unsigned int i = 0; i < iNumInstances; ++i)
    {
        tInstance &instance = pInstances[i];

        if (instance.m_pRModel != NULL)
            pArena->ReplaceObjectWithId(instance.m_pRModel);
        if (instance.m_pCModel != NULL)
            pArena->ReplaceObjectWithId(instance.m_pCModel);

        Addr2Offset(ptr, instance.m_Name.Pointer);
        Addr2Offset(ptr, instance.m_Description.Pointer);
        Addr2Offset(ptr, instance.m_Component.Pointer);
        Addr2Offset(ptr, instance.m_Category.Pointer);
    }

    return offset;
}

/**
  \brief Turns the ids and offsets of unfixed instances back into objects and pointers (as Fixup).
*/
// 0x8376A110
#line 158
void tInstanceData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up loaded instances: the instance and string list offsets and each instance's name,
         description, component and category become pointers; the render and collision model ids (those
         that are set) become objects of the arena.
  \param ptr       The tInstanceData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x837671E8
#line 165
unsigned int tInstanceData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tInstanceData *pInstanceData = static_cast<tInstanceData *>(ptr);


    rwASSERT(iterator->GetArena());

    // (Lines 171-181 of the original produced no code.) The converted copy is never used; the call is kept
    // because the binary makes it.
#line 182
    tInstance *pInstance = pInstanceData->m_Instances.Pointer; Offset2Addr(ptr, pInstance);

    // (Lines 183-206 of the original produced no code; the assert below passes __LINE__ 209.)
#line 207
    rw::core::arena::Arena *pArena = iterator->GetArena();

    rwASSERT(pArena);

    Offset2Addr(ptr, pInstanceData->m_Instances.Pointer);
    Offset2Addr(ptr, pInstanceData->m_StringList.Pointer);

    unsigned int iNumInstances = pInstanceData->m_uiNumInstances;
    tInstance *pInstances = pInstanceData->m_Instances.Pointer;

    for (unsigned int i = 0; i < iNumInstances; ++i)
    {
        tInstance &instance = pInstances[i];

        if (instance.m_pRModel != NULL)
            pArena->ReplaceIdWithObject(instance.m_pRModel);
        if (instance.m_pCModel != NULL)
            pArena->ReplaceIdWithObject(instance.m_pCModel);

        Offset2Addr(ptr, instance.m_Name.Pointer);
        Offset2Addr(ptr, instance.m_Description.Pointer);
        Offset2Addr(ptr, instance.m_Component.Pointer);
        Offset2Addr(ptr, instance.m_Category.Pointer);
    }

    return 1;
}

/**
  \brief Registers the callback that fixes up tInstanceData objects when an arena is read (no destructor).
*/
// 0x83767508
#line 238
void tInstanceData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tInstanceData objects when an arena is written.
*/
// 0x8376A118
#line 247
void tInstanceData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
