// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The callback interface that converts atom ids between the runtime and an arena's atom table
/// when the arena is unfixed and refixed (saved).

#ifndef RW_CORE_ATOM_UNFIXREFIXATOMS_H
#define RW_CORE_ATOM_UNFIXREFIXATOMS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "dynamicatomtable.h"

namespace rw {
namespace core {
namespace atom {

/// Converts atom ids when an arena is saved: Unfix registers the string of a runtime atom id in
/// the arena's atom table, Refix turns an arena atom id back into a runtime id. The
/// implementation's At overloads map between runtime ids and strings (the runtime's global atom
/// table by default, rw::core::arena::DefaultRuntimeUnfixRefixAtoms).
class UnfixRefixAtoms
{
public:
    // 0x833E00E8
    virtual ~UnfixRefixAtoms()
    {
    }

    /**
      \brief Unfixes an atom id: registers its string in the arena's atom table.
      \param object          The object the atom belongs to.
      \param atomID          The runtime atom id.
      \param unfixAtomTable  The atom table of the arena being unfixed.
      \return                The id of the atom in that table.
    */
    // 0x833E0140
    unsigned short Unfix(const void *object, unsigned short atomID, DynamicAtomTable &unfixAtomTable) const
    {
        return unfixAtomTable.Register(At(object, atomID));
    }

    /**
      \brief Refixes an atom id: gets the runtime id of an atom of the arena's atom table.
      \param object          The object the atom belongs to.
      \param atomID          The id of the atom in the arena's atom table.
      \param refixAtomTable  The atom table of the arena being refixed.
      \return                The runtime atom id.
    */
    // 0x833E0188
    unsigned short Refix(const void *object, unsigned short atomID, const DynamicAtomTable &refixAtomTable) const
    {
        return At(object, refixAtomTable.At(atomID));
    }

protected:
    // Source order (the vtable has the last-declared overload first, as the PDB lists them).
    virtual const char *At(const void *object, unsigned short atomID) const = 0;

    virtual unsigned short At(const void *object, const char *atomString) const = 0;
};

} // namespace atom
} // namespace core
} // namespace rw

#endif // RW_CORE_ATOM_UNFIXREFIXATOMS_H
