// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tTriggerInstanceData: construction, sizes and arena callbacks (collision model ids and pointer
/// fixup) of the trigger instances.

#include "pegasus/triggerinstancedata.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs an empty trigger instance list.
*/
// 0x8375E8C0
#line 11
tTriggerInstanceData::tTriggerInstanceData()
{
    m_TypeID = 0;
    m_uiNumInstances = 0;
    m_Instances.Offset = 0;
    m_uiNumStrings = 0;
    m_StringList.Offset = 0;
}

/**
  \brief Empties the list (the memory belongs to the resource).
*/
// 0x8375E8E0
#line 23
void tTriggerInstanceData::Release()
{
    m_TypeID = 0;
    m_uiNumInstances = 0;
    m_Instances.Offset = 0;
    m_uiNumStrings = 0;
    m_StringList.Offset = 0;
}

/**
  \brief Returns the arena object type of tTriggerInstanceData.
*/
// 0x8375E900
#line 35
RwObjectType tTriggerInstanceData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_TRIGGERINSTANCEDATA);
}

/**
  \brief Memory of an empty tTriggerInstanceData: its size rounded up to the alignment.
*/
// 0x83767548
#line 41
rw::ResourceDescriptor tTriggerInstanceData::GetResourceDescriptor()
{

    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tTriggerInstanceData.
*/
// 0x83762F30
#line 50
unsigned int tTriggerInstanceData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Alignment of a tTriggerInstanceData.
*/
// 0x8375E910
#line 57
unsigned int tTriggerInstanceData::GetAlignment()
{
    return 16;
}

/**
  \brief Size of the tTriggerInstanceData structure alone.
*/
// 0x8375E918
#line 65
unsigned int tTriggerInstanceData::GetSize(unsigned int numValues)
{
    return sizeof(tTriggerInstanceData);
}

/**
  \brief Constructs an empty tTriggerInstanceData in a resource.
  \return The tTriggerInstanceData (NULL when the resource has no memory).
*/
// 0x83762F38
#line 72
tTriggerInstanceData *tTriggerInstanceData::Initialize(const rw::Resource &resource)
{
    return new (resource.GetMemoryResource()) tTriggerInstanceData;
}

/**
  \brief Size of a tTriggerInstanceData with its data: the structure (rounded up to the alignment), the
         instances and the string list.
  \param Params  The number of instances and the size of the string list.
*/
// 0x83762F68
#line 81
unsigned int tTriggerInstanceData::GetSize(const tTriggerInstanceData::Parameters &Params)
{
    return ALIGNSIZE32(GetSize(0), GetAlignment(0))
        + Params.m_uiNumInstances * sizeof(tTriggerInstance)
        + Params.m_uiStringSize;
}

/**
  \brief Constructs a tTriggerInstanceData in a resource with its instances, then the string list, behind it
         (m_TypeID and m_uiNumStrings are left 0). Note: the instances start right behind the structure, not at
         the aligned size GetSize(Params) counts (binary behaviour, kept).
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The number of instances.
  \return          The tTriggerInstanceData.
*/
// 0x83762F80
#line 90
tTriggerInstanceData *tTriggerInstanceData::Initialize(const rw::Resource &resource, const tTriggerInstanceData::Parameters &Params)
{
    tTriggerInstanceData *pInstanceData = new (resource.GetMemoryResource()) tTriggerInstanceData;

    pInstanceData->m_uiNumInstances = Params.m_uiNumInstances;
    pInstanceData->m_Instances.Pointer = reinterpret_cast<tTriggerInstance *>(pInstanceData + 1);
    pInstanceData->m_StringList.Pointer = reinterpret_cast<unsigned char *>(pInstanceData->m_Instances.Pointer + Params.m_uiNumInstances);
    return pInstanceData;
}

/**
  \brief Prepares the instances for saving: the instance and string list pointers become offsets from the
         tTriggerInstanceData; each instance's collision model (when set) becomes an arena object id, and its
         name an offset.
  \param ptr     The tTriggerInstanceData.
  \param offset  Unfix context (its iterator's arena gives the ids).
  \return        offset.
*/
// 0x83767580
#line 101
rw::core::arena::SizeAndAlignment *tTriggerInstanceData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tTriggerInstanceData *pInstanceData = static_cast<tTriggerInstanceData *>(ptr);
    rw::core::arena::Arena *pArena = offset->iterator->GetArena();
    rwASSERT(pArena);

    // The instances are walked through their address, read before it becomes an offset.
    // (Lines 108-112 of the original produced no code.)
#line 113
    tTriggerInstance *pInstances = pInstanceData->m_Instances.Pointer;
    unsigned int iNumInstances = pInstanceData->m_uiNumInstances;

    Addr2Offset(ptr, pInstanceData->m_Instances.Pointer);
    Addr2Offset(ptr, pInstanceData->m_StringList.Pointer);

    // (Lines 119-120 of the original produced no code.)
#line 121
    for (unsigned int i = 0; i < iNumInstances; ++i)
    {
        tTriggerInstance &instance = pInstances[i];

        // (Lines 125-127 of the original produced no code.)
#line 128
        if (instance.m_pCModel != NULL)
            pArena->ReplaceObjectWithId(instance.m_pCModel);

        // (Lines 131-133 of the original produced no code.)
#line 134
        Addr2Offset(ptr, instance.m_Name.Pointer);
    }

    // (Lines 137-146 of the original produced no code.)
#line 147
    return offset;
}

/**
  \brief Turns the ids and offsets of unfixed instances back into objects and pointers (as Fixup).
*/
// 0x8376A158
#line 152
void tTriggerInstanceData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up loaded instances: the instance and string list offsets become pointers; each instance's
         collision model id (when set) becomes the object of the arena, and its name offset a pointer.
  \param ptr       The tTriggerInstanceData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x83767658
#line 159
unsigned int tTriggerInstanceData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tTriggerInstanceData *pInstanceData = static_cast<tTriggerInstanceData *>(ptr);

    // (Lines 162-163 of the original produced no code.)
#line 164
    rwASSERT(iterator->GetArena());

    // (Lines 165-175 of the original produced no code.) The instance list is first converted in a local copy
    // that is never used; the call is kept because the binary makes it.
#line 176
    { tTriggerInstance *pInstances = pInstanceData->m_Instances.Pointer; Offset2Addr(ptr, pInstances); }

    // (Lines 177-204 of the original produced no code.)
#line 205
    rw::core::arena::Arena *pArena = iterator->GetArena();

    rwASSERT(pArena);

    Offset2Addr(ptr, pInstanceData->m_Instances.Pointer);
    Offset2Addr(ptr, pInstanceData->m_StringList.Pointer);

    unsigned int iNumInstances = pInstanceData->m_uiNumInstances;
    tTriggerInstance *pInstances = pInstanceData->m_Instances.Pointer;


    for (unsigned int i = 0; i < iNumInstances; ++i)
    {
        tTriggerInstance &instance = pInstances[i];
        if (instance.m_pCModel != NULL)
            pArena->ReplaceIdWithObject(instance.m_pCModel);

        Offset2Addr(ptr, instance.m_Name.Pointer);
    }

    // (Lines 224-225 of the original produced no code.)
#line 226
    return 1;
}

/**
  \brief Registers the callback that fixes up tTriggerInstanceData objects when an arena is read (no
         destructor).
*/
// 0x83767868
#line 231
void tTriggerInstanceData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->destructCB = NULL;
    typeReg->fixupCB = Fixup;
}

/**
  \brief Registers the callbacks that unfix and refix tTriggerInstanceData objects when an arena is written.
*/
// 0x8376A160
#line 240
void tTriggerInstanceData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
