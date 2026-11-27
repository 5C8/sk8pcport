// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The arena callbacks of the mapped array: unfix, refix and fixup of the volume array of a
/// MappedArray and of every volume in it (the derived aggregates' callbacks forward to these).
///
/// Each function's opening brace is on its line in the original source (blank stretches keep that
/// layout), which puts the asserts on the lines the binary passes.

#include "rw/collision/mappedarray.h"
#include "rw/core/arena/arena.h"
#include "rw/core/base/endianswap.h"
#include "rw/core/base/rwptr/ptrnative.h"

namespace rw {
namespace collision {

// ***********************************************************************************************************
// Arena callbacks
//
// The volume array of a mapped array is in the same block as the mapped array, after it. Unfix
// moves the array pointer by the distance from the start of the arena to the mapped array before
// the arena is written, and Refix and Fixup move it back by the distance to where the mapped array
// is afterwards. The volumes themselves are unfixed, refixed and fixed up one by one.



























/**
\brief Arena unfix callback: unfixes the volumes of a mapped array, then turns its volume array
       pointer into one relative to the start of the arena.
\param ptr     The mapped array.
\param offset  The unfix context; its base is where the arena starts.
\return        The unfix context.
*/
// 0x83428080
rw::core::arena::SizeAndAlignment *MappedArray::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    MappedArray *mappedArray = reinterpret_cast<MappedArray *>(ptr);
    rwASSERT(ptr);
    rwASSERT(offset);

    for (unsigned int i = 0; i < mappedArray->m_numVolumes; i++)
    {
        Volume::Unfix(mappedArray->GetVolume(static_cast<unsigned short>(i)), offset);
    }

    unsigned int relocation = reinterpret_cast<rw::HostPtr>(ptr) - reinterpret_cast<rw::HostPtr>(offset->base);
    mappedArray->m_volumes = RwPtrSubtractOffset(mappedArray->m_volumes, relocation);

    // Put the pointer in the byte order of the target (nothing to do on this platform).
    EndianSwap(mappedArray->m_volumes);

    Aggregate::Unfix(ptr, offset);
    return offset;
}












/**
\brief Arena refix callback: restores the volume array pointer of a mapped array after the arena
       was written, then refixes its volumes.
\param ptr       The mapped array.
\param base      The address the pointer was made relative to.
\param iterator  The arena iterator.
*/
// 0x83428180
void MappedArray::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    MappedArray *mappedArray = reinterpret_cast<MappedArray *>(ptr);

    Aggregate::Refix(ptr, base, iterator);

    // Back to the byte order of this platform (nothing to do on it).
    EndianSwap(mappedArray->m_volumes);

    unsigned int relocation = reinterpret_cast<rw::HostPtr>(ptr) - reinterpret_cast<rw::HostPtr>(base);
    mappedArray->m_volumes = RwPtrAddOffset(mappedArray->m_volumes, relocation);

    for (unsigned int i = 0; i < mappedArray->m_numVolumes; i++)
    {
        Volume::Refix(mappedArray->GetVolume(static_cast<unsigned short>(i)), base, iterator);
    }
}















/**
\brief Arena fixup callback: turns the volume array pointer of a mapped array read from an arena
       back into a pointer, then fixes up its volumes.
\param ptr       The mapped array.
\param iterator  The arena iterator; its offset is the address the pointer was made relative to.
\return          TRUE when every volume was fixed up, FALSE at the first that failed.
*/
// 0x834281F0
unsigned int MappedArray::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    MappedArray *mappedArray = reinterpret_cast<MappedArray *>(ptr);

    // The aggregate part (its bounding box) always fixes up: the result is not checked.
    Aggregate::Fixup(ptr, iterator);

    unsigned int relocation = reinterpret_cast<rw::HostPtr>(ptr) - reinterpret_cast<rw::HostPtr>(iterator->offset);
    mappedArray->m_volumes = RwPtrAddOffset(mappedArray->m_volumes, relocation);

    for (unsigned int i = 0; i < mappedArray->m_numVolumes; i++)
    {
        if (!Volume::Fixup(mappedArray->GetVolume(static_cast<unsigned short>(i)), iterator))
        {
            return FALSE;
        }
    }

    return TRUE;
}

} // namespace collision
} // namespace rw
