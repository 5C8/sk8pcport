// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The static atom table: atoms (strings) and their 16 bit ids, kept in one fixed-size memory
/// block that can be stored in and loaded from an arena.

#ifndef RW_CORE_ATOM_STATICATOMTABLE_H
#define RW_CORE_ATOM_STATICATOMTABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/rwptr/ptrnative.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena

namespace atom {

class DynamicAtomTable;

// ***********************************************************************************************************
// Structs + Unions + Classes

/// A table of atoms (strings) and their 16 bit ids in one memory block: the Members header, the
/// strings growing up from it, and at the end of the block the id hash array (idArray, indexed by
/// the hash of a string) and each id's offset into the strings (stringIndex).
class StaticAtomTable
{
public:
    /// The header at the start of the table's memory block.
    struct Members
    {
        char *atomNames;
        char *atomNameTail;
        unsigned int *stringIndex;
        unsigned short *idArray;
        unsigned short numAtomIDs;
        unsigned short freeAtomIDs;
        unsigned short nextAvailableID;
    };

private:
    StaticAtomTable::Members *table;

public:
    void Register(const char *atom, unsigned short atomID);

    unsigned short Register(const char *atom);

    const char *At(unsigned short atomID) const;

    unsigned short At(const char *atom) const;

    bool Exists(unsigned short atomID) const;

    bool Exists(const char *atom) const;

    bool FindID(const char *atom, unsigned short &foundAtomID) const;

    bool Empty() const;

    unsigned short NumAtoms() const;

    unsigned int BytesUsedByAtomStrings() const;

    void Initialize(void *buffer, unsigned int bufferSizeInBytes, unsigned short numAtomIDs);

    static rw::Resource Create(const DynamicAtomTable &dynamicAtomTable, rw::IResourceAllocator &resourceAllocator, rw::ResourceDescriptor &resourceDescriptor);

    unsigned int BytesAvailable() const;

    unsigned int FreeAtomIDs() const;

    static unsigned int MinTableSizeForAverageAtomLength(unsigned short numAtomIDs, unsigned int averageAtomLength);

    static unsigned int MinTableSizeForTotalAtomLength(unsigned short numAtomIDs, unsigned int totalAtomLength);

    template <class T>
    void RegisterAtomsWith(T &destinationTable) const;

    bool CanRegisterNewAtom(const char *atom) const;

    void Unfix(void *formal);

    void Refix(void *formal);

    void Fixup(void *formal);

    static void InitializeArenaReadCallbacks();

    static void InitializeArenaWriteCallbacks();

private:
    unsigned short HashIDArrayIndex(const char *atom) const;

    void RefixMembers();
};

} // namespace atom
} // namespace core

bool InitializeArenaReadCallbacks();

bool InitializeArenaWriteCallbacks();

namespace core {
namespace atom {
namespace {

rw::core::arena::SizeAndAlignment *UnfixArenaLocalTableCallback(void *obj, rw::core::arena::SizeAndAlignment *unfixContext);

void RefixArenaLocalTableCallback(void *obj, void *formal, rw::core::arena::ArenaIterator *refixContext);

unsigned int FixupArenaLocalTableCallback(void *obj, rw::core::arena::ArenaIterator *fixupContext);

}

// ***********************************************************************************************************
// Inline Functions
//
// The asserts in these functions pass __LINE__: each body sits on the line of the original header.

/**
  \brief Gets the string of an atom id.
  \param atomID  The atom id, which must exist.
  \return        The atom's string, stored in the table.

  \see At(const char *) for the id of a string.
*/
// 0x833E1798
inline const char *StaticAtomTable::At(unsigned short atomID) const
{

    rwASSERTM(0 != RwPtrToHostPtr(table), ("StaticAtomTable has not been initialized."));
    rwASSERTM(Exists(atomID), ("Atom id %d does not exist.", atomID));
    return &table->atomNames[table->stringIndex[atomID]];
}


/**
  \brief Gets the free space left for new atom strings.

  The strings grow up from the header towards the id array, which sits with the string index at
  the end of the memory block: the space between the end of the last string and the id array is
  free. Atoms cannot be removed (there is no Unregister), so this space only shrinks as atoms are
  registered.

  \return  The number of free bytes.

  \note A new atom also needs a free atom id: CanRegisterNewAtom checks both (a string of length
        n fits when n < BytesAvailable(), as its terminator takes one more byte).

  \see BytesUsedByAtomStrings, CanRegisterNewAtom
*/
// 0x833EBC50
inline unsigned int StaticAtomTable::BytesAvailable() const
{
    return reinterpret_cast<char *>(table->idArray) - table->atomNameTail;
}


// ***********************************************************************************************************
// Table sizes
//
// The memory block of a table holds, in this order: the Members header; the atom strings, growing
// up; the free space; the id array (an unsigned short per atom id: a hash table of the ids by
// string); the string index (an unsigned int per atom id: the offset of its string in
// atomNames, or 0xFFFFFFFF for an unused id).

/**
  \brief Gets the memory block size a table needs for a number of atom ids with strings of a
         given average length.

  Initialize asserts that its buffer holds at least MinTableSizeForAverageAtomLength(numAtomIDs, 2):
  strings of one character and a terminator on average.


  \param numAtomIDs         The number of atom ids.
  \param averageAtomLength  The average string length, terminator included.
  \return                   The size in bytes.

  \see MinTableSizeForTotalAtomLength, Initialize
*/
// 0x833EAE80
inline unsigned int StaticAtomTable::MinTableSizeForAverageAtomLength(unsigned short numAtomIDs, unsigned int averageAtomLength)
{

    rwASSERT(averageAtomLength > 0);
    rwASSERT(numAtomIDs > 0);
    return StaticAtomTable::MinTableSizeForTotalAtomLength(numAtomIDs, numAtomIDs * averageAtomLength);
}

/**
  \brief Gets the memory block size a table needs for a number of atom ids and strings of a given
         total length.
  \param numAtomIDs       The number of atom ids.
  \param totalAtomLength  The length of all strings, terminators included.
  \return                 The size in bytes.

  \see MinTableSizeForAverageAtomLength, Initialize
*/
// 0x833EAB18
inline unsigned int StaticAtomTable::MinTableSizeForTotalAtomLength(unsigned short numAtomIDs, unsigned int totalAtomLength)
{

    rwASSERT(totalAtomLength > 0);
    rwASSERT(numAtomIDs > 0);
    // the header, then per atom id a string index and an id array entry, then the strings
    return sizeof(Members) + numAtomIDs * (sizeof(unsigned int) + sizeof(unsigned short)) + totalAtomLength;
}

/**
  \brief Registers every atom of this table with another table.

  The atoms get the destination table's ids (Register(const char *)), not necessarily the ones
  they have here; atoms the destination already has keep their id there.

  \param destinationTable  The table to register the atoms with: any table type with a
                           Register(const char *) member (a StaticAtomTable or DynamicAtomTable).

  \see DynamicAtomTable::RegisterAtomsWith
*/
// 0x833EC748: RegisterAtomsWith<StaticAtomTable>
template <class T>
inline void StaticAtomTable::RegisterAtomsWith(T &destinationTable) const
{

    rwASSERTM(0 != RwPtrToHostPtr(table), ("StaticAtomTable has not been initialized."));
    for (unsigned short atomID = 0; atomID < table->numAtomIDs; ++atomID)
    {
        // Initialize fills the string index with 0xFF bytes: ids never registered have no string
        const unsigned int stringOffset = table->stringIndex[atomID];
        if (stringOffset != 0xFFFFFFFF)
        {
            destinationTable.Register(&table->atomNames[stringOffset]);
        }
    }
}


/**
  \brief Gets the number of registered atoms: the table's atom ids less the free ones.

  \return  The number of atom ids in use.

  \see FreeAtomIDs, Empty
*/
// 0x833EAF48
inline unsigned short StaticAtomTable::NumAtoms() const
{

    rwASSERTM(0 != RwPtrToHostPtr(table), ("StaticAtomTable has not been initialized."));
    return table->numAtomIDs - table->freeAtomIDs;
}

/**
  \brief Gets the space used by the atom strings.
  \return  The number of bytes, terminators included.
*/
// 0x833EAFF0
inline unsigned int StaticAtomTable::BytesUsedByAtomStrings() const
{

    rwASSERTM(0 != RwPtrToHostPtr(table), ("StaticAtomTable has not been initialized."));
    return table->atomNameTail - table->atomNames;
}

/// The runtime's global atom table (staticatomtable.cpp).
extern StaticAtomTable globalAtomTable;

} // namespace atom
} // namespace core
} // namespace rw

#endif // RW_CORE_ATOM_STATICATOMTABLE_H
