// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Base resources in arenas: the type ids of the non main memory base resources of an object and
/// the helpers that add, accumulate and write them.

#ifndef RW_CORE_ARENA_ARENABASERESOURCES_H
#define RW_CORE_ARENA_ARENABASERESOURCES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace core {
namespace arena {

class Arena;
struct ArenaDictEntry;
class ArenaIterator;

void rw_RegisterBaseResourceTypes();

unsigned int ArenaAccumulateNextResource(unsigned int currentIndex, ArenaDictEntry *dictStart, const ArenaDictEntry *end, rw::Resource &resource, ArenaDictEntry *&currentRetval, unsigned int &nextIndex);

rw::ResourceDescriptor ArenaAccumulateResourceDescriptorForExportedObject(ArenaDictEntry *current, ArenaDictEntry *dictStart);

rw::Resource ArenaAccumulateResourceForExportedObject(ArenaDictEntry *current, ArenaDictEntry *dictStart);

rw::ResourceDescriptor ArenaCalculateFinalResourceDescriptor(ArenaIterator *iterator);

void ArenaWriteAdditionalBaseResources(Arena &arena, ArenaIterator *iterator);

/**
  \brief Tells whether a type id is that of an object in main memory, not of one of the base
         resources of an object (RWOBJECTTYPE_BASERESOURCE_START to _RESERVEDTO).
  \param typeId  The type id.
  \return        Non-zero for an object in main memory.
*/
// 0x833E0578
inline unsigned int IsTypeIdOfMemoryResource(unsigned int typeId)
{
    return typeId < RWOBJECTTYPE_BASERESOURCE_START || typeId > RWOBJECTTYPE_BASERESOURCE_RESERVEDTO;
}

/**
  \brief Gets the type id a base resource of an object is entered in an arena's dictionary with.
  \param typeIndex  The base resource index (BASERESOURCE_*).
  \return           RWOBJECTTYPE_BASERESOURCE_START for the first resource after main memory, and
                    so on; 0 for main memory, which takes the object's own type id.
*/
// 0x833E0590
inline unsigned int BaseResourceIndexToTypeId(unsigned int typeIndex)
{
    if (typeIndex == rw::BASERESOURCE_MAINMEMORY)
    {
        return 0;
    }
    return RWOBJECTTYPE_BASERESOURCE_START + typeIndex - 1;
}

/**
  \brief Gets the base resource index of a dictionary entry's type id (the inverse of
         BaseResourceIndexToTypeId).
  \param typeId  The type id.
  \return        The base resource index, or BASERESOURCE_MAINMEMORY for an object type.
*/
// 0x833E05A8
inline unsigned int TypeIdToBaseResourceIndex(unsigned int typeId)
{
    if (IsTypeIdOfMemoryResource(typeId))
    {
        return rw::BASERESOURCE_MAINMEMORY;
    }
    return typeId - RWOBJECTTYPE_BASERESOURCE_START + 1;
}

/**
  \brief Adds an object to an arena's dictionary: first each of its base resources other than main
         memory that it has (with the base resource type ids), then its main memory with its type.
  \param resource    The object's resource.
  \param descriptor  Its resource descriptor.
  \param mainTypeId  The object's type id.
  \param adder       What adds the dictionary entries (Adder).
*/
// 0x833E38F0: AddResourceToArena<rw::core::arena::Adder>
template <class ADDER>
inline void AddResourceToArena(const rw::Resource &resource, const rw::ResourceDescriptor &descriptor, unsigned int mainTypeId, ADDER &adder)
{
    for (unsigned int i = rw::BASERESOURCE_MAINMEMORY + 1; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        void *baseResource = resource.GetBaseResource(i);
        if (baseResource != NULL)
        {
            rw::BaseResourceDescriptor baseResourceDescriptor = descriptor.GetBaseResourceDescriptor(i);
            adder.Add(baseResource, baseResourceDescriptor, BaseResourceIndexToTypeId(i));
        }
    }

    adder.Add(resource.GetMemoryResource(), descriptor.GetMemoryResourceDescriptor(), mainTypeId);
}

} // namespace arena
} // namespace core
} // namespace rw

#endif // RW_CORE_ARENA_ARENABASERESOURCES_H
