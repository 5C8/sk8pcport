// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The static atom table: atoms (strings) and their 16 bit ids in one block of memory, which an
/// arena can hold (its arena local atom table), and the runtime's global atom table.

#include "rw/core/atom/staticatomtable.h"

#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/atom/dynamicatomtable.h"
#include "rw/core/hash/hash.h"
#include "rw/core/objecttypes.h"
#include "eabase/eabase.h"

#include <string.h>

/// The string index of an atom id that is not registered (Initialize fills the string indices
/// with 0xFF bytes).
#define rwINVALID_ATOM_STRING_INDEX 0xFFFFFFFF

/// The entry of an empty slot of the id array (Initialize fills it with 0xFF bytes).
#define rwINVALID_ATOM_ID 0xFFFF

namespace rw {
namespace core {
namespace atom {

/// The runtime's global atom table.
StaticAtomTable globalAtomTable;

namespace {

/**
  \brief Unfix callback of arena local atom tables: makes the table's pointers relative to the
         table.
  \param obj           The StaticAtomTable.
  \param unfixContext  The unfix context.
  \return              The unfix context.
*/





// 0x833EC518
rw::core::arena::SizeAndAlignment *UnfixArenaLocalTableCallback(void *obj, rw::core::arena::SizeAndAlignment *unfixContext)
{
    static_cast<StaticAtomTable *>(obj)->Unfix(unfixContext);
    return unfixContext;
}

/**
  \brief Refix callback of arena local atom tables: makes the table's pointers absolute again.
  \param obj           The StaticAtomTable.
  \param offset        Where it is written (unused).
  \param refixContext  The refix context.
*/







// 0x833EC948
void RefixArenaLocalTableCallback(void *obj, void * /* offset */, rw::core::arena::ArenaIterator *refixContext)
{
    static_cast<StaticAtomTable *>(obj)->Refix(refixContext);
}

/**
  \brief Fixup callback of arena local atom tables: nothing to do here (the arena's atoms section
         fixes the table up).
  \return  TRUE.
*/









// 0x833EAC50
unsigned int FixupArenaLocalTableCallback(void * /* obj */, rw::core::arena::ArenaIterator * /* fixupContext */)
{
    return TRUE;
}

} // namespace

/**
  \brief Registers an atom under the first free id from the next available one, unless it is
         registered already.
  \param atom  The atom's string.
  \return      Its id.
*/















// 0x833EC548
unsigned short StaticAtomTable::Register(const char *atom)
{
    unsigned short atomID;



    if (!FindID(atom, atomID))
    {




        // A new atom needs a free id.
        rwASSERTM((Members*)NULL != table, ("NULL table pointer. Initialize may not have been called."));
        rwASSERTM(table->freeAtomIDs > 0, ("No free atom id's, so can't register the new atom '%s'.", atom));
        atomID = table->nextAvailableID;
        while (Exists(atomID))
        {
            ++atomID;
        }
        Register(atom, atomID);
        table->nextAvailableID = atomID + 1;
    }

    return atomID;
}

/**
  \brief Registers an atom under a given id: enters the id in the id array (open addressing from
         the hash of the string) and appends the string to the atom names. Registering an atom
         again is allowed under the same id.
  \param atom    The atom's string.
  \param atomID  The id, which must not be in use.
*/















// 0x833EBD20
void StaticAtomTable::Register(const char *atom, unsigned short atomID)
{


    rwASSERTM((Members*)NULL != table, ("NULL table pointer. Initialize may not have been called"));





    // Probe the id array from the string's hash slot for the string or an empty slot.
    unsigned int index = HashIDArrayIndex(atom);
    const unsigned int startIndex = index;
    unsigned short foundAtomID = table->idArray[index];
    while (foundAtomID != rwINVALID_ATOM_ID)
    {
        const unsigned int atomStringIndex = table->stringIndex[foundAtomID];
        rwASSERT(atomStringIndex != uint32_t(rwINVALID_ATOM_STRING_INDEX));

        if (strcmp(atom, table->atomNames + atomStringIndex) == 0)
        {
            // Already registered.


            rwASSERTM(atomID == foundAtomID, ("Atom '%s' already exists with ID %d. Can't create it again with an id of %d", atom, foundAtomID, atomID));
            return;
        }




        index = (index + 1) % table->numAtomIDs;
        if (startIndex == index)
        {
            // Every slot was probed.
            rwASSERTM(0, ("The atom table is full. No more atoms can be registered."));
        }
        foundAtomID = table->idArray[index];
    }



    // Enter the id in the empty slot and append the string.
    rwASSERTM(!Exists(atomID), ("Atom ID '%d' has already been registered with string '%s'", atomID, At(atomID)));

    rwASSERT(table->freeAtomIDs > 0);










    const unsigned int strLen = static_cast<unsigned int>(strlen(atom));
    rwASSERTM(strLen < BytesAvailable(), ("Atom '%s'to large to fit into this atom table. It does not have enough available memory.", atom));

    table->idArray[index] = atomID;
    table->stringIndex[atomID] = static_cast<unsigned int>(table->atomNameTail - table->atomNames);
    strcpy(table->atomNameTail, atom);
    table->atomNameTail += strLen + 1;
    --table->freeAtomIDs;
}

/**
  \brief Gets the id of an atom, which must be registered.
  \param atom  The atom's string.
  \return      Its id.
*/







// 0x833EBB58
unsigned short StaticAtomTable::At(const char *atom) const
{
    unsigned short resultAtomID;
    if (!FindID(atom, resultAtomID))
    {


        rwASSERTM(0, ("Atom '%s' has not been registered.", atom));
    }
    return resultAtomID;
}

/**
  \brief Tells whether an atom is registered.
  \param atom  The atom's string.
  \return      Whether it is registered.
*/
// 0x833EBBE8
bool StaticAtomTable::Exists(const char *atom) const
{
    unsigned short resultAtomID;
    return FindID(atom, resultAtomID);
}

/// \brief Tells whether an atom id is registered (it has a string).




// 0x833EAC58
bool StaticAtomTable::Exists(unsigned short atomID) const
{

    rwASSERTM((Members*)NULL != table, ("NULL table pointer. Initialize may not have been called"));
    return table->stringIndex[atomID] != rwINVALID_ATOM_STRING_INDEX;
}

/**
  \brief Looks an atom up in the id array, from the slot of its hash.
  \param atom         The atom's string.
  \param foundAtomID  Set to its id when it is found.
  \return             Whether it is registered.
*/


// 0x833EB5B0
bool StaticAtomTable::FindID(const char *atom, unsigned short &foundAtomID) const
{

    rwASSERTM((Members*)NULL != table, ("NULL table pointer. Initialize may not have been called"));

    unsigned int index = HashIDArrayIndex(atom);
    const unsigned int startIndex = index;
    foundAtomID = table->idArray[index];
    while (foundAtomID != rwINVALID_ATOM_ID)
    {
        if (strcmp(atom, table->atomNames + table->stringIndex[foundAtomID]) == 0)
        {
            return true;
        }

        index = (index + 1) % table->numAtomIDs;
        if (startIndex == index)
        {
            break;
        }
        foundAtomID = table->idArray[index];
    }
    return false;
}

/**
  \brief Sets the table up in a block of memory: the header first, then the atom names; the id
         array and the string indices at the end.
  \param buffer             The memory.
  \param bufferSizeInBytes  Its size.
  \param numAtomIDs         The number of atom ids (and id array slots).
*/










// 0x833EB6F0
void StaticAtomTable::Initialize(void *buffer, unsigned int bufferSizeInBytes, unsigned short numAtomIDs)
{


    rwASSERT(buffer);
    rwASSERT(bufferSizeInBytes >= MinTableSizeForAverageAtomLength(numAtomIDs, 2));















    table = static_cast<Members *>(buffer);
    table->numAtomIDs = numAtomIDs;
    table->freeAtomIDs = numAtomIDs;
    table->nextAvailableID = 0;
    table->atomNames = reinterpret_cast<char *>(table + 1);
    table->atomNameTail = table->atomNames;

    // No id has a string, no slot an id.
    table->stringIndex = reinterpret_cast<unsigned int *>(static_cast<char *>(buffer) + bufferSizeInBytes - numAtomIDs * sizeof(unsigned int));
    memset(table->stringIndex, -1, numAtomIDs * sizeof(unsigned int));
    table->idArray = reinterpret_cast<unsigned short *>(static_cast<char *>(buffer) + bufferSizeInBytes - numAtomIDs * sizeof(unsigned int) - numAtomIDs * sizeof(unsigned short));
    memset(table->idArray, -1, numAtomIDs * sizeof(unsigned short));
}

/**
  \brief Creates a static atom table holding the atoms of a dynamic atom table, in one block: the
         StaticAtomTable object followed by its table.
  \param dynamicAtomTable    The atoms, at least one.
  \param resourceAllocator   The allocator of the block.
  \param resourceDescriptor  Set to the block's resource descriptor.
  \return                    The block.
*/
// 0x833ECA90
rw::Resource StaticAtomTable::Create(const DynamicAtomTable &dynamicAtomTable, rw::IResourceAllocator &resourceAllocator, rw::ResourceDescriptor &resourceDescriptor)
{



    rwASSERT(!dynamicAtomTable.Empty());

    const unsigned short numAtomIDs = dynamicAtomTable.NumAtoms();
    const unsigned int size = sizeof(StaticAtomTable) + MinTableSizeForTotalAtomLength(numAtomIDs, dynamicAtomTable.BytesUsedByAtomStrings());
    resourceDescriptor = rw::ResourceDescriptor(size, 1);

    rw::Resource resource = resourceAllocator.Allocate(resourceDescriptor);
    StaticAtomTable *staticAtomTable = static_cast<StaticAtomTable *>(resource.GetMemoryResource());
    staticAtomTable->Initialize(staticAtomTable + 1, size - sizeof(StaticAtomTable), numAtomIDs);
    dynamicAtomTable.RegisterAtomsWith(*staticAtomTable);
    return resource;
}

/**
  \brief Gets the id array slot an atom's hash maps to.
  \param atom  The atom's string.
  \return      The slot index.
*/











// Inline: the binary addresses its literals one by one, as in the COMDAT functions of this build.
// 0x833EAD10
inline unsigned short StaticAtomTable::HashIDArrayIndex(const char *atom) const
{

    rwASSERTM((Members*)NULL != table, ("NULL table pointer. Initialize may not have been called"));
    return static_cast<unsigned short>(rw::RwHash32String(atom, rw::RWHASH32_INIT) % table->numAtomIDs);
}

/**
  \brief Tells whether a new atom fits: a free id and room for its string.
  \param atom  The atom's string.
  \return      Whether it can be registered.
*/



// 0x833EC0F8
bool StaticAtomTable::CanRegisterNewAtom(const char *atom) const
{

    rwASSERTM((Members*)NULL != table, ("NULL table pointer. Initialize may not have been called"));

    if (table->freeAtomIDs == 0)
    {
        return false;
    }
    return strlen(atom) < BytesAvailable();
}

/**
  \brief Unfixes the table (for writing it in an arena): its pointers become offsets from this
         object.
*/








// 0x833EC1E0
void StaticAtomTable::Unfix(void * /* unfixContext */)
{


    rwASSERTM((Members*)NULL != table, ("NULL table pointer. Initialize may not have been called"));

    const HostPtr base = reinterpret_cast<HostPtr>(this);
    table->atomNames -= base;
    table->atomNameTail -= base;
    table->stringIndex = reinterpret_cast<unsigned int *>(reinterpret_cast<HostPtr>(table->stringIndex) - base);
    table->idArray = reinterpret_cast<unsigned short *>(reinterpret_cast<HostPtr>(table->idArray) - base);
    table = reinterpret_cast<Members *>(reinterpret_cast<HostPtr>(table) - base);
}

/// \brief Refixes the table after it is written: its pointers become absolute again.

























// 0x833EC6A8
void StaticAtomTable::Refix(void * /* refixContext */)
{
    RefixMembers();
}

/// \brief Fixes the table up when its arena is loaded: its pointers become absolute.







// 0x833EC6F8
void StaticAtomTable::Fixup(void * /* fixupContext */)
{
    RefixMembers();
}

/// \brief Makes the table's pointers, offsets from this object, absolute.







// 0x833EC2B0
void StaticAtomTable::RefixMembers()
{
    const HostPtr base = reinterpret_cast<HostPtr>(this);
    table = reinterpret_cast<Members *>(reinterpret_cast<HostPtr>(table) + base);
    table->atomNames += base;
    table->atomNameTail += base;
    table->stringIndex = reinterpret_cast<unsigned int *>(reinterpret_cast<HostPtr>(table->stringIndex) + base);
    table->idArray = reinterpret_cast<unsigned short *>(reinterpret_cast<HostPtr>(table->idArray) + base);
}

/// \brief Registers the arena read callback of arena local atom tables.




























// 0x833EADD8
void StaticAtomTable::InitializeArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeRegGetType(RWOBJECTTYPE_ARENALOCALATOMTABLE)->fixupCB = FixupArenaLocalTableCallback;
}

/// \brief Registers the arena write callbacks of arena local atom tables.










// 0x833EC998
void StaticAtomTable::InitializeArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWOBJECTTYPE_ARENALOCALATOMTABLE);
    typeReg->unfixCB = UnfixArenaLocalTableCallback;
    typeReg->refixCB = RefixArenaLocalTableCallback;
}

} // namespace atom
} // namespace core
} // namespace rw
