// (c) Electronic Arts. All Rights Reserved.

/// \file
/// An atom unfix/refix callback that maps atom ids through a given dynamic atom table.

#ifndef RW_CORE_ATOM_UNFIXREFIXTOLOCALTABLE_H
#define RW_CORE_ATOM_UNFIXREFIXTOLOCALTABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/atom/unfixrefixatoms.h"

namespace rw {
namespace core {
namespace atom {

class DynamicAtomTable;

/// Unfixes and refixes atom ids with a caller-supplied DynamicAtomTable instead of the runtime's
/// global atom table, whatever the object.
class UnfixRefixAtomIDToLocalTable : public UnfixRefixAtoms
{
protected:
    DynamicAtomTable &unfixRefixAtomTable;

public:
    UnfixRefixAtomIDToLocalTable(DynamicAtomTable &atomTable);

protected:
    virtual const char *At(const void *object, unsigned short atomID) const;

    virtual unsigned short At(const void *object, const char *atomString) const;

    // Declared, never defined: the reference member makes the class unassignable (PDB: protected,
    // not compiler-generated).
    UnfixRefixAtomIDToLocalTable &operator=(const UnfixRefixAtomIDToLocalTable &);
};

} // namespace atom
} // namespace core
} // namespace rw

#endif // RW_CORE_ATOM_UNFIXREFIXTOLOCALTABLE_H
