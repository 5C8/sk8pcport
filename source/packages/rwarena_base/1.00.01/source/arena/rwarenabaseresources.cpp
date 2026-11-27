// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Base resources in arenas: an object's base resources other than main memory are entered in
/// the arena's dictionary just before the object's own entry, and are written out after the
/// dictionary, each kind padded so that the next kind starts aligned.

#include "rw/core/arena/arenabaseresources.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/debug/debug.h"

// The asserts pass __LINE__: every function's opening brace and every assert sit on the line of
// the original file (#line).

// xtl.h (windef.h) defines a max macro, which the original build did not see: the binary has the
// max template below.
#ifdef max
#undef max
#endif

namespace {

/**
  \brief Gets the larger of two values.
  \param a  The first value.
  \param b  The second value.
  \return   a when it is greater than b, otherwise b.
*/
// 0x833E1530: max<unsigned int>
#line 86
template <typename T>
T max(T a, T b)
{
    return (a > b) ? a : b;
}

/**
  \brief Gets the alignment the end of a base resource must be padded to: the alignment of the
         next base resource that is written out (initialized and not empty), raised to the extra
         alignment required for it.
  \param currentResDesc     The sizes and alignments of the base resources.
  \param extraAlignments    Further alignments the base resources need.
  \param baseResourceIndex  The base resource whose end is padded (BASERESOURCE_*).
  \return                   The alignment, 1 when no later base resource is written out.
*/
// 0x833E2608
#line 107
unsigned int CalculateRequiredSizeAlignment(const rw::ResourceDescriptor &currentResDesc,
                                            const rw::ResourceDescriptor &extraAlignments,
                                            unsigned int baseResourceIndex)
{
    unsigned int requiredAlignment = 1;
    for (unsigned int i = baseResourceIndex + 1; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        // Uninitialized base resources take no space where the arena is written.
        if (!rw::Resource::IsBaseResourceTypeUninitialized(i) && currentResDesc.GetBaseResourceDescriptor(i).GetSize() > 0)
        {
            requiredAlignment = max(currentResDesc.GetBaseResourceDescriptor(i).GetAlignment(),
                                    extraAlignments.GetBaseResourceDescriptor(i).GetAlignment());
            break;
        }
    }

    return requiredAlignment;
}

} // namespace

namespace rw {
namespace core {
namespace arena {

/**
  \brief Registers the type ids of the base resources (and type id 0, that of main memory) with
         the passthrough callbacks: their memory holds no pointers to fix up, unfix or refix.
*/
// 0x833E4998
#line 139
void rw_RegisterBaseResourceTypes()
{
    for (unsigned int i = 0; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        ArenaTypeReg *typeReg = ArenaTypeRegGetType(BaseResourceIndexToTypeId(i));
        typeReg->fixupCB = rw_PassthroughFixupCB;
        typeReg->unfixCB = rw_PassthroughUnfixCB;
        typeReg->refixCB = rw_PassthroughRefixCB;
    }
}

/**
  \brief Takes the next entry of an arena's dictionary while it is refixed.
  \param currentIndex   The index of the entry.
  \param dictStart      The first entry of the dictionary.
  \param end            The end of the dictionary's used entries.
  \param resource       Receives the entry's size, in the slot of its base resource kind.
  \param currentRetval  Receives the entry.
  \param nextIndex      Receives the index of the entry after it.
  \return               TRUE, or FALSE (and nothing received) at the end of the dictionary.
*/
// 0x833E2690
#line 162
unsigned int ArenaAccumulateNextResource(unsigned int currentIndex, ArenaDictEntry *dictStart, const ArenaDictEntry *end, rw::Resource &resource, ArenaDictEntry *&currentRetval, unsigned int &nextIndex)
{
    ArenaDictEntry *entry = &dictStart[currentIndex];
    if (entry != end)
    {
        // The slot gets the entry's size, not its pointer (as shipped; Arena::RefixNext, the only
        // caller, does not use the resource).
        if (IsTypeIdOfMemoryResource(entry->typeId))
        {
            resource.GetMemoryResource() = reinterpret_cast<void *>(entry->size);
        }
        else
        {
            resource.GetBaseResource(TypeIdToBaseResourceIndex(entry->typeId)) = reinterpret_cast<void *>(entry->size);
        }

        currentRetval = entry;
        nextIndex = currentIndex + 1;
        return TRUE;
    }

    return FALSE;
}

/**
  \brief Gets the resource descriptor of an exported object from the arena's dictionary: the
         object's own entry and the entries of its other base resources, which precede it.
  \param current    The object's entry.
  \param dictStart  The first entry of the dictionary.
  \return           The sizes and alignments of the object's base resources.
*/
// 0x833E4A18
#line 203
rw::ResourceDescriptor ArenaAccumulateResourceDescriptorForExportedObject(ArenaDictEntry *current, ArenaDictEntry *dictStart)
{
    rw::ResourceDescriptor resourceDescriptor;

    // Walk back from the object's entry over the entries of its other base resources.
    ArenaDictEntry *next = current;
    ArenaDictEntry *entry;
    do
    {
        entry = next--;
        resourceDescriptor.GetBaseResourceDescriptor(TypeIdToBaseResourceIndex(entry->typeId)) = entry->GetDescriptor();
    }
    while (entry != dictStart && !IsTypeIdOfMemoryResource(next->typeId));

    return resourceDescriptor;
}

/**
  \brief Gets the resource of an exported object from the arena's dictionary: the object's own
         entry and the entries of its other base resources, which precede it.
  \param current    The object's entry.
  \param dictStart  The first entry of the dictionary.
  \return           The object's base resources (NULL for the kinds it has none of).
*/
// 0x833E2720
#line 238
rw::Resource ArenaAccumulateResourceForExportedObject(ArenaDictEntry *current, ArenaDictEntry *dictStart)
{
    rw::Resource resource;

    // Walk back from the object's entry over the entries of its other base resources.
    ArenaDictEntry *next = current;
    ArenaDictEntry *entry;
    do
    {
        entry = next--;
        const unsigned int baseResourceTypeId = TypeIdToBaseResourceIndex(entry->typeId);

        // Each kind is entered once per object.
#line 255
        rwASSERT(!resource.GetBaseResource(baseResourceTypeId));
        resource.GetBaseResource(baseResourceTypeId) = entry->ptr;
    }
    while (entry != dictStart && !IsTypeIdOfMemoryResource(next->typeId));

    return resource;
}

/**
  \brief Calculates the resource descriptor of an arena that is written out: each base resource
         that is used is padded so that the base resource written after it starts aligned.
  \param iterator  The refix iterator, with the memory the arena uses and its alignment
                   requirements.
  \return          The arena's final resource descriptor.
*/
// 0x833E2800
#line 268
rw::ResourceDescriptor ArenaCalculateFinalResourceDescriptor(ArenaIterator *iterator)
{
    rw::ResourceDescriptor resourceDescriptor = iterator->GetResourceDescriptor();
    const rw::ResourceDescriptor alignRequirements = iterator->m_alignmentRequirements;

    // The offset at which the next base resource is written; uninitialized base resources are
    // padded too, but are not written.
    unsigned int offset = 0;
    for (unsigned int i = 0; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        const unsigned int alignment = CalculateRequiredSizeAlignment(resourceDescriptor, alignRequirements, i);
        const unsigned int size = resourceDescriptor.GetBaseResourceDescriptor(i).GetSize();
        if (size != 0)
        {
            if (!rw::Resource::IsBaseResourceTypeUninitialized(i))
            {
                offset += size;
            }

            const unsigned int padding = rw::SizeAlign(offset, alignment) - offset;
            const unsigned int paddedSize = padding + size;
            if (!rw::Resource::IsBaseResourceTypeUninitialized(i))
            {
                offset += padding;
            }

            resourceDescriptor.GetBaseResourceDescriptor(i).SetSize(paddedSize);
            resourceDescriptor.GetBaseResourceDescriptor(i).SetAlignment(
                max(resourceDescriptor.GetBaseResourceDescriptor(i).GetAlignment(),
                    alignRequirements.GetBaseResourceDescriptor(i).GetAlignment()));
        }
    }

    return resourceDescriptor;
}

/**
  \brief Writes the temporary refix storage of one base resource kind, where the arena's objects
         were refixed, through the iterator's write callback.
  \param iterator           The refix iterator.
  \param baseResourceIndex  The base resource kind (BASERESOURCE_*, not main memory).
*/
// 0x833E2948
#line 326
void ArenaWriteAdditionalBaseResourcesForObjects(Arena & /*arena*/, ArenaIterator *iterator, unsigned int baseResourceIndex)
{
    void *ptr = iterator->GetTemporaryRefixStorage().GetBaseResource(baseResourceIndex);
    unsigned int size = iterator->GetTemporaryRefixStorageUsage().GetBaseResourceDescriptor(baseResourceIndex).GetSize();

#line 335
    rwASSERTM(!ptr || (size > 0), ("A resource has been allocated for base resource %u, but the size is 0.", baseResourceIndex));

    if (size != 0)
    {
#line 339
        rwASSERTM(ptr, ("Need to write %u bytes for base resource %u, but the resource ptr is null.", size, baseResourceIndex));
        iterator->WriteCallback(ptr, size, 0);
        iterator->offset = static_cast<char *>(iterator->offset) + size;
    }
}

/**
  \brief Writes out the base resources of a refixed arena after its dictionary: each kind that is
         initialized (main memory has already been written), followed by the padding that aligns
         the next kind, checked against the arena's final resource descriptor.
  \param arena     The arena.
  \param iterator  The refix iterator.
*/
// 0x833E4B30
#line 359
void ArenaWriteAdditionalBaseResources(Arena &arena, ArenaIterator *iterator)
{
    // RefixStart replaced the alignment requirements with the arena's final resource descriptor
    // (ArenaCalculateFinalResourceDescriptor).
    const RefixContextImpl *refixContext = iterator;
    const rw::ResourceDescriptor &arenaResourceDescriptor = refixContext->m_alignmentRequirements;

    unsigned int arenaOffset = 0;
    for (unsigned int i = 0; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        if (rw::Resource::IsBaseResourceTypeUninitialized(i))
        {
            continue;
        }

        unsigned int size;
        if (i == rw::BASERESOURCE_MAINMEMORY)
        {
            // Main memory was written first, from offset 0.
            size = reinterpret_cast<unsigned int>(iterator->offset);
        }
        else
        {
            void *startOffset = iterator->offset;
            ArenaWriteAdditionalBaseResourcesForObjects(arena, iterator, i);
            size = static_cast<char *>(iterator->offset) - static_cast<char *>(startOffset);
        }
        arenaOffset += size;

        const unsigned int alignment = CalculateRequiredSizeAlignment(arenaResourceDescriptor, rw::ResourceDescriptor(), i);
        const unsigned int padding = rw::SizeAlign(arenaOffset, alignment) - arenaOffset;
        iterator->WriteCallback(NULL, 0, padding);
        iterator->offset = static_cast<char *>(iterator->offset) + padding;
        arenaOffset += padding;

        const unsigned int paddedSize = padding + size;
#line 406
        rwASSERTM(paddedSize == arenaResourceDescriptor.GetBaseResourceDescriptor(i).GetSize(), ("Expected base resource %u size of %u, value was %u", i, arenaResourceDescriptor.GetBaseResourceDescriptor(i).GetSize(), paddedSize));
    }
}

} // namespace arena
} // namespace core
} // namespace rw
