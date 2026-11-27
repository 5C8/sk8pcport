// (c) Electronic Arts. All Rights Reserved.

/// \file
/// An atom fixup callback that registers a loaded arena's atoms in a given dynamic atom table.

#ifndef RW_CORE_ATOM_FIXUPTOLOCALTABLE_H
#define RW_CORE_ATOM_FIXUPTOLOCALTABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/atom/fixupatoms.h"

namespace rw {
namespace core {
namespace atom {

class DynamicAtomTable;

/// Fixes up atom ids to those of a caller-supplied DynamicAtomTable instead of the runtime's
/// global atom table: each atom string is registered in that table and gets its id there.
class FixupAtomIDToLocalTable : public FixupAtoms
{
protected:
    DynamicAtomTable &fixupAtomTable;

public:
    FixupAtomIDToLocalTable(DynamicAtomTable &atomTable);

protected:
    virtual unsigned short At(const char *atomString);

    // Declared, never defined: the reference member makes the class unassignable (PDB: protected,
    // not compiler-generated).
    FixupAtomIDToLocalTable &operator=(const FixupAtomIDToLocalTable &);
};

} // namespace atom
} // namespace core
} // namespace rw

#endif // RW_CORE_ATOM_FIXUPTOLOCALTABLE_H
