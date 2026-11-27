// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The dynamic atom table: an atom table that grows by adding static atom tables as atoms are
/// registered.

#ifndef RW_CORE_ATOM_DYNAMICATOMTABLE_H
#define RW_CORE_ATOM_DYNAMICATOMTABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "staticatomtable.h"

namespace rw {
namespace core {
namespace atom {

// ***********************************************************************************************************
// Structs + Unions + Classes

/// A growable table of atoms (strings) and their 16 bit ids: an array of static atom tables of 50
/// atom ids each, allocated from a resource allocator when the last one is full. An atom's id is
/// its table's index times 50 plus its id in that table.
class DynamicAtomTable
{
    StaticAtomTable **staticAtomTableArray;
    unsigned int numTables;
    rw::IResourceAllocator *allocator;

public:
    void Register(const char *atom, unsigned short atomID);

    unsigned short Register(const char *atom);

    const char *At(unsigned short id) const;

    unsigned short At(const char *atom) const;

    bool Exists(unsigned short atomID) const;

    bool Exists(const char *atom) const;

    bool FindID(const char *atom, unsigned short &foundAtomID) const;

    bool Empty() const;

    unsigned short NumAtoms() const;

    unsigned int BytesUsedByAtomStrings() const;

    template <class T>
    void RegisterAtomsWith(T &destinationTable) const;

    void Initialize(rw::IResourceAllocator &resourceAllocator);

    void Release();

private:
    void CreateNewTable();

    void *Alloc(unsigned int size);

    void Free(void *buffer);
};

namespace {

unsigned short LocalToGlobal(unsigned short id, const unsigned int tableIndex);

unsigned short GlobalToLocal(unsigned short id, unsigned int &tableIndex);

}

// ***********************************************************************************************************
// Inline Functions
//
// The assert in RegisterAtomsWith passes __LINE__: the functions sit on the lines of the original
// header (Empty's body on line 95, RegisterAtomsWith's on 109, its assert on 114); keep them there
// when editing this file.

/**
  \brief Tells whether the table has no atoms.

  Initialize creates no static table and the first Register creates one, so a table without any
  has no atoms.

  \return  true when no static table has been created yet.

  \see NumAtoms
*/
// 0x833E0078
inline bool DynamicAtomTable::Empty() const
{
    return numTables == 0;
}

/**
  \brief Registers every atom of this table with another table (they get that table's ids).
  \param destinationTable  The table to register the atoms with: any table type with a
                           Register(const char *) member.

  \see StaticAtomTable::RegisterAtomsWith
*/
// 0x833EC9D8: RegisterAtomsWith<StaticAtomTable>
template <class T>
inline void DynamicAtomTable::RegisterAtomsWith(T &destinationTable) const
{
    unsigned int tableLoop;

    for (tableLoop = 0; tableLoop < numTables; ++tableLoop)
    {
        rwASSERT(staticAtomTableArray[tableLoop]);
        staticAtomTableArray[tableLoop]->RegisterAtomsWith(destinationTable);
    }
}

} // namespace atom
} // namespace core
} // namespace rw

#endif // RW_CORE_ATOM_DYNAMICATOMTABLE_H
