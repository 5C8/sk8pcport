// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The dynamic atom table: a list of static atom tables of 50 atom ids each, which grows by one
/// table when the last one is full.

#include "rw/core/atom/dynamicatomtable.h"
#include "rw/core/resource/resourceallocator.h"

#include <string.h>

/// The size of the static tables a dynamic atom table creates: the number of atom ids of each
/// (an atom's dynamic id is its table's index times this plus its id in the table), and the
/// length of all the atom strings each can hold.
enum
{
    kNumAtomIDsPerTable = 50,
    kTableTotalAtomLength = 2000
};

namespace rw {
namespace core {
namespace atom {
namespace {

/**
  \brief Converts the id of an atom in one of the static tables to its dynamic table id.
  \param id          The atom's id in its static table.
  \param tableIndex  The index of the static table.
  \return            The atom's dynamic table id.
*/















// 0x833EABE8
unsigned short LocalToGlobal(unsigned short id, const unsigned int tableIndex)
{
    return static_cast<unsigned short>(kNumAtomIDsPerTable * tableIndex + id);
}

/**
  \brief Converts a dynamic table atom id to the static table holding the atom and its id there.
  \param id          The atom's dynamic table id.
  \param tableIndex  Set to the index of the static table.
  \return            The atom's id in that table.
*/




// 0x833EAC00
unsigned short GlobalToLocal(unsigned short id, unsigned int &tableIndex)
{
    tableIndex = id / kNumAtomIDsPerTable;
    return static_cast<unsigned short>(id % kNumAtomIDsPerTable);
}

} // namespace

/**
  \brief Allocates main memory from the table's allocator.
  \param size  The size of the block in bytes.
  \return      The block.
*/












// 0x833EB940
void *DynamicAtomTable::Alloc(unsigned int size)
{
    return allocator->AllocateMemoryResource(size, 1);
}

/**
  \brief Frees a block of main memory allocated with Alloc.
  \param buffer  The block.
*/






// 0x833EB090
void DynamicAtomTable::Free(void *buffer)
{
    allocator->Free(buffer);
}

/**
  \brief Initializes an empty table (the first Register creates its first static table).
  \param resourceAllocator  The allocator of the table array and the static tables.
*/







// 0x833EAC40
void DynamicAtomTable::Initialize(rw::IResourceAllocator &resourceAllocator)
{
    allocator = &resourceAllocator;
    numTables = 0;
}

/**
  \brief Frees the static tables and the table array; the table is empty afterwards.
*/





// 0x833EB0E8
void DynamicAtomTable::Release()
{


    if (numTables != 0)
    {
        rwASSERT(staticAtomTableArray);

        for (unsigned int i = 0; i < numTables; ++i)
        {
            rwASSERT(staticAtomTableArray[i]);
            Free(staticAtomTableArray[i]);
        }

        Free(staticAtomTableArray);
        numTables = 0;
    }
}

/**
  \brief Adds a new, empty static table at the end of the table array (which is reallocated one
         entry bigger).
*/


// 0x833EB9A0
void DynamicAtomTable::CreateNewTable()
{
    StaticAtomTable **newTableArray = static_cast<StaticAtomTable **>(Alloc(sizeof(StaticAtomTable *) * (numTables + 1)));
    if (numTables != 0)
    {
        memcpy(newTableArray, staticAtomTableArray, sizeof(StaticAtomTable *) * numTables);
        Free(staticAtomTableArray);
    }
    staticAtomTableArray = newTableArray;

    // The static table and its buffer are one allocation: the buffer follows the table.
    const unsigned int tableSize = StaticAtomTable::MinTableSizeForTotalAtomLength(kNumAtomIDsPerTable, kTableTotalAtomLength);
    const unsigned int allocationSize = sizeof(StaticAtomTable) + tableSize;
    StaticAtomTable *newTable = static_cast<StaticAtomTable *>(Alloc(allocationSize));
    newTable->Initialize(newTable + 1, allocationSize - sizeof(StaticAtomTable), kNumAtomIDsPerTable);

    staticAtomTableArray[numTables] = newTable;
    ++numTables;
}

/**
  \brief Registers an atom with the next free id (an atom that is already registered keeps its
         id). A new static table is created when the last one cannot hold the atom.
  \param atom  The atom string.
  \return      The atom's id.
*/


























// 0x833EC820
unsigned short DynamicAtomTable::Register(const char *atom)
{
    unsigned short searchID;




    if (FindID(atom, searchID))
    {
        return searchID;
    }

    // New atoms go into the last table, or into a new one when it is full.
    if (numTables != 0)
    {
        StaticAtomTable *head = staticAtomTableArray[numTables - 1];
        if (head->CanRegisterNewAtom(atom))
        {
            const unsigned short localID = head->Register(atom);
            return LocalToGlobal(localID, numTables - 1);
        }
    }

    CreateNewTable();
    StaticAtomTable *head = staticAtomTableArray[numTables - 1];
    rwASSERTM(head->CanRegisterNewAtom(atom), ("Atom '%s' is to large to be allocated", atom));

    const unsigned short localID = head->Register(atom);
    return LocalToGlobal(localID, numTables - 1);
}

/**
  \brief Registers an atom with a given id, creating the static tables up to the one that holds
         the id. Registering an atom again with the same id does nothing.
  \param atom    The atom string.
  \param atomID  Its id, which no other atom may have.
*/









// 0x833EC310
void DynamicAtomTable::Register(const char *atom, unsigned short atomID)
{
    unsigned short searchID;



    if (FindID(atom, searchID))
    {


        rwASSERTM(searchID == atomID, ("Atom '%s' has already been registered with ID %d. Can't re-register it with ID %d.", atom, searchID, atomID));
    }
    else
    {





        rwASSERTM(!Exists(atomID), ("Atom ID %d has already been assigned to '%s'. Can't re-assign it to '%s'.", atomID, At(atomID), atom));

        // The id decides the table: create the tables up to the one that holds it.




        unsigned int tableIndex;
        const unsigned short localID = GlobalToLocal(atomID, tableIndex);


        while (tableIndex >= numTables)
        {

            CreateNewTable();
        }


        StaticAtomTable *table = staticAtomTableArray[tableIndex];




        rwASSERTM(table->CanRegisterNewAtom(atom), ("Ran out of memory in table to allocate atom %d:'%s'. DynamicAtomTables store a list of StaticAtomTables, the static atom table for this Atom is not big enough. You need to up the default atom table size for StaticAtomTables.", atomID, atom));
        table->Register(atom, localID);
    }
}

/**
  \brief Gets the id of an atom (asserts that it is registered).
  \param atom  The atom string.
  \return      Its id.
*/




// 0x833EBC68
unsigned short DynamicAtomTable::At(const char *atom) const
{
    unsigned short resultID;


    if (!FindID(atom, resultID))
    {
        rwASSERTM(0, ("AtomID '%s' does not exist.", atom));
    }

    return resultID;
}

/**
  \brief Gets the string of an atom id (asserts that its table exists).
  \param id  The atom's id.
  \return    The atom string.
*/
// 0x833EB248
const char *DynamicAtomTable::At(unsigned short id) const
{
    unsigned int tableIndex;
    const unsigned short localID = GlobalToLocal(id, tableIndex);

    rwASSERTM(tableIndex < numTables, ("AtomID '%d' does not exist", id));
    return staticAtomTableArray[tableIndex]->At(localID);
}

/**
  \brief Tells whether an atom is registered.
  \param atom  The atom string.
  \return      true when it is.
*/
// 0x833EBCF8
bool DynamicAtomTable::Exists(const char *atom) const
{
    unsigned short unusedResult;
    return FindID(atom, unusedResult);
}

/**
  \brief Tells whether an atom id is registered.
  \param atomID  The atom's id.
  \return        true when it is.
*/

// 0x833EB310
bool DynamicAtomTable::Exists(unsigned short atomID) const
{
    unsigned int tableIndex;
    const unsigned short localID = GlobalToLocal(atomID, tableIndex);



    if (tableIndex >= numTables)
    {
        return false;
    }


    rwASSERT(staticAtomTableArray[tableIndex]);
    return staticAtomTableArray[tableIndex]->Exists(localID);
}

/**
  \brief Looks an atom up in the static tables.
  \param atom         The atom string.
  \param foundAtomID  Set to its id when it is found.
  \return             true when the atom is registered.
*/



// 0x833EBAD0
bool DynamicAtomTable::FindID(const char *atom, unsigned short &foundAtomID) const
{
    for (unsigned int tableIndex = 0; tableIndex < numTables; ++tableIndex)
    {
        if (staticAtomTableArray[tableIndex]->FindID(atom, foundAtomID))
        {
            foundAtomID = LocalToGlobal(foundAtomID, tableIndex);
            return true;
        }
    }

    return false;
}

/**
  \brief Counts the registered atoms.
  \return  The number of atoms of all the static tables.
*/


// 0x833EB3E0
unsigned short DynamicAtomTable::NumAtoms() const
{
    unsigned short numAtoms = 0;


    for (unsigned int tableLoop = 0; tableLoop < numTables; ++tableLoop)
    {
        rwASSERT(staticAtomTableArray[tableLoop]);
        numAtoms += staticAtomTableArray[tableLoop]->NumAtoms();
    }

    return numAtoms;
}

/**
  \brief Adds up the memory the atom strings take.
  \return  The bytes used by the atom strings of all the static tables.
*/
// 0x833EB498
unsigned int DynamicAtomTable::BytesUsedByAtomStrings() const
{
    unsigned int bytesUsed = 0;


    for (unsigned int tableLoop = 0; tableLoop < numTables; ++tableLoop)
    {
        rwASSERT(staticAtomTableArray[tableLoop]);
        bytesUsed += staticAtomTableArray[tableLoop]->BytesUsedByAtomStrings();
    }

    return bytesUsed;
}

} // namespace atom
} // namespace core
} // namespace rw
