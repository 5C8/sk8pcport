// (c) Electronic Arts. All Rights Reserved.

/// \file
/// UnfixRefixAtomIDToLocalTable: unfixes and refixes atom ids through a given dynamic atom table.

#include "rw/core/atom/unfixrefixtolocaltable.h"

#include "rw/core/atom/dynamicatomtable.h"

namespace rw {
namespace core {
namespace atom {

/**
  \brief Creates an unfix/refix callback that looks atoms up in the given table.
  \param atomTable  The table the atoms are looked up in; it must outlive the callback.
*/
// 0x833EB880
UnfixRefixAtomIDToLocalTable::UnfixRefixAtomIDToLocalTable(DynamicAtomTable &atomTable)
: unfixRefixAtomTable(atomTable)
{
}

/**
  \brief Gets the string of an atom id from the table given at construction.
  \param atomID  The atom's id in that table (the object is not used).
  \return        The atom's string.
*/
// 0x833EB8F0
const char *UnfixRefixAtomIDToLocalTable::At(const void * /*object*/, unsigned short atomID) const
{
    return unfixRefixAtomTable.At(atomID);
}

/**
  \brief Gets the id of an atom string in the table given at construction, where it must already
         be registered (it is looked up, not registered).
  \param atomString  The atom's string (the object is not used).
  \return            The atom's id in that table.
*/
// 0x833EC300
unsigned short UnfixRefixAtomIDToLocalTable::At(const void * /*object*/, const char *atomString) const
{
    return unfixRefixAtomTable.At(atomString);
}

} // namespace atom
} // namespace core
} // namespace rw
