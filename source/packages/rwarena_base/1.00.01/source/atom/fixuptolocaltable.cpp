// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FixupAtomIDToLocalTable: fixes up a loaded arena's atom ids to those of a given dynamic atom table.

#include "rw/core/atom/fixuptolocaltable.h"

#include "rw/core/atom/dynamicatomtable.h"

namespace rw {
namespace core {
namespace atom {

/**
  \brief Creates a fixup callback that registers atoms in the given table.
  \param atomTable  The table the atoms are registered in; it must outlive the callback.
*/
// 0x833EB540
FixupAtomIDToLocalTable::FixupAtomIDToLocalTable(DynamicAtomTable &atomTable)
: fixupAtomTable(atomTable)
{
}

/**
  \brief Gets the id of an atom: registers its string in the table given at construction.
  \param atomString  The atom's string.
  \return            The atom's id in that table.
*/
// 0x833EC940
unsigned short FixupAtomIDToLocalTable::At(const char *atomString)
{
    return fixupAtomTable.Register(atomString);
}

} // namespace atom
} // namespace core
} // namespace rw
