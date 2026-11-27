// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The callback interface that fixes up the atom ids of a loaded arena to runtime atom ids.

#ifndef RW_CORE_ATOM_FIXUPATOMS_H
#define RW_CORE_ATOM_FIXUPATOMS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "staticatomtable.h"

namespace rw {
namespace core {
namespace atom {

/// Fixes up atom ids when an arena is loaded: an id local to the arena's atom table becomes the
/// id the implementation's At gives the atom's string (the runtime's global atom table by
/// default, rw::core::arena::DefaultRuntimeAtomFixup).
class FixupAtoms
{
public:
    // 0x833E0090
    virtual ~FixupAtoms()
    {
    }

    /**
      \brief Fixes up an atom id.
      \param atomID               The id in the arena's local atom table.
      \param arenaLocalAtomTable  The arena's local atom table.
      \return                     The runtime id of the atom.
    */
    // 0x833E1898
    unsigned short Fixup(unsigned short atomID, const StaticAtomTable &arenaLocalAtomTable)
    {
        return At(arenaLocalAtomTable.At(atomID));
    }

protected:
    virtual unsigned short At(const char *atomString) = 0;
};

} // namespace atom
} // namespace core
} // namespace rw

#endif // RW_CORE_ATOM_FIXUPATOMS_H
