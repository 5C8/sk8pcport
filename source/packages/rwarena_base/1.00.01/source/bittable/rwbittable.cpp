// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The bit table's out-of-line functions: initializing a bit table in a block of memory, and the
/// arena callbacks of its object type (RWOBJECTTYPE_BITTABLE).
///
/// Initialize as the reference (rwcollision_volumes 6.14 source/bittable/rwbittable.cpp).

#include <new>

#include "rw/core/arena/typereg.h"
#include "rw/core/bittable/bittable.h"
#include "rw/core/objecttypes.h"

namespace rw {

/**
  \brief Initializes a memory block as a bit table object with the specified number of rows and
         columns, with all the bits set to zero.
  \param resource  The memory (main memory of GetResourceDescriptor(numRows, numCols)).
  \param numRows   Number of rows in the bit table.
  \param numCols   Number of columns in the bit table.
  \return          The initialized bit table.
*/
// 0x833ECDB0
#line 110
BitTable *BitTable::Initialize(const Resource &resource, unsigned int numRows, unsigned int numCols)
{
    BitTable *bitTable = new (resource.GetMemoryResource()) BitTable(numRows, numCols);
    bitTable->ClearTable();
    return bitTable;
}

/**
  \brief Initializes a block of main memory as a bit table (deprecated: pass a Resource).
  \param memPtr   The memory.
  \param numRows  Number of rows in the bit table.
  \param numCols  Number of columns in the bit table.
  \return         The initialized bit table.
*/
// 0x833ECE18
#line 133
BitTable *BitTable::Initialize(void *memPtr, unsigned int numRows, unsigned int numCols)
{
#line 136
    rwDEPRECATED();
    return Initialize(Resource(memPtr), numRows, numCols);
}

/**
  \brief Arena unfix callback: a bit table holds no pointers, so there is nothing to convert.
  \param ptr     The bit table.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x833ECBE8
#line 149
core::arena::SizeAndAlignment *BitTable::Unfix(void *ptr, core::arena::SizeAndAlignment *offset)
{
#line 152
    rwASSERT((ptr != NULL) && (offset != NULL));
    return offset;
}

/**
  \brief Arena refix callback: nothing to restore.
  \param ptr       The bit table.
  \param iterator  The arena iterator.
*/
// 0x833ECC60
#line 177
void BitTable::Refix(void *ptr, void * /* offset */, core::arena::ArenaIterator *iterator)
{
#line 180
    rwASSERT((ptr != NULL) && (iterator != NULL));
}

/**
  \brief Arena fixup callback: nothing to fix up.
  \param ptr       The bit table.
  \param iterator  The arena iterator.
  \return          TRUE (the fixup succeeded).
*/
// 0x833ECCC8
#line 208
unsigned int BitTable::Fixup(void *ptr, core::arena::ArenaIterator *iterator)
{
#line 211
    rwASSERT((ptr != NULL) && (iterator != NULL));
    return TRUE;
}

/**
  \brief Registers the arena callbacks needed to load bit tables (fixup).
*/
// 0x833ECD38
#line 235
void BitTable::RegisterArenaReadCallbacks()
{
    core::arena::ArenaTypeReg *typeReg = core::arena::ArenaTypeRegGetType(RWOBJECTTYPE_BITTABLE);
    typeReg->fixupCB = BitTable::Fixup;
}

/**
  \brief Registers the arena callbacks needed to save bit tables (unfix, refix).
*/
// 0x833ECD70
#line 256
void BitTable::RegisterArenaWriteCallbacks()
{
    core::arena::ArenaTypeReg *typeReg = core::arena::ArenaTypeRegGetType(RWOBJECTTYPE_BITTABLE);
    typeReg->unfixCB = BitTable::Unfix;
    typeReg->refixCB = BitTable::Refix;
}

} // namespace rw
