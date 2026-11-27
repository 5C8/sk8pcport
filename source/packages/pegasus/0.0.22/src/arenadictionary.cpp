// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::ArenaDictionary: its arena type callbacks (unfix, refix, fixup), entry lookup by name or hash, name patterns.

#include "pegasus/arenadictionary.inl"
#include "rw/core/arena/typereg.h"

namespace EA {
/**
  \brief Registers the unfix, refix and fixup callbacks of ArenaDictionary objects with the arena type registry.
*/
// 0x83762460
void ArenaDictionary::RegisterArenaType()
{
    rw::core::arena::ArenaTypeReg *typeReg;

    typeReg = rw::core::arena::ArenaTypeRegGetType(OBJECT_TYPE);
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
    typeReg->fixupCB = Fixup;
}

/**
  \brief Prepares a dictionary for saving: each entry's object pointer becomes the object's arena id and, unless
         the names are hashes, each name pointer is rebased from the dictionary's address to the unfix base.
  \param pointer  The ArenaDictionary.
  \param offset   The unfix context (its iterator's arena gives the ids; base is where the arena is written).
  \return         offset.
*/
// 0x8375DFB8
// (Placed on the original lines: the asserts pass __LINE__.)
#line 24
rw::core::arena::SizeAndAlignment *ArenaDictionary::Unfix(void *pointer, rw::core::arena::SizeAndAlignment *offset)
{
    ArenaDictionary *arenaDictionary = static_cast<ArenaDictionary *>(pointer);

    rwASSERT(pointer != NULL);
    rwASSERT(offset != NULL);

    ArenaDictionaryEntry *entries = arenaDictionary->GetArenaDictionaryEntryArray();

    unsigned int entryCount = arenaDictionary->mHeader.mEntryCount;

    // Objects are saved as their ids in the arena.
    for (unsigned int entryIndex = 0; entryIndex < entryCount; ++entryIndex)
    {
        unsigned int objectId = offset->iterator->m_arena->ObjectToId(entries[entryIndex].mObject);
        entries[entryIndex].mObject = reinterpret_cast<void *>(objectId);
    }

    // Names point into the dictionary's string table: save them relative to where the arena is written
    // (Refix adds the difference back).
    int adjustment = static_cast<char *>(pointer) - static_cast<char *>(offset->base);
    if ((arenaDictionary->mHeader.mFlags & kArenaDictionaryHashedNames) == 0)
    {
        for (unsigned int entryIndex = 0; entryIndex < entryCount; ++entryIndex)
        {
            entries[entryIndex].mName -= adjustment;
        }
    }

    return offset;
}

/**
  \brief Restores a dictionary after saving or loading: name pointers are rebased (unless they are hashes) and
         object ids turned back into object addresses.
  \param pointer   The ArenaDictionary.
  \param offset    The base address the names were saved relative to.
  \param iterator  Arena iterator; its arena turns the ids into objects.
*/
// 0x8375E0E0
#line 69
void ArenaDictionary::Refix(void *pointer, void *offset, rw::core::arena::ArenaIterator *iterator)
{
    ArenaDictionary *arenaDictionary = static_cast<ArenaDictionary *>(pointer);

    rwASSERT(pointer != NULL);
    rwASSERT(offset != NULL);
    rwASSERT(iterator != NULL);

    ArenaDictionaryEntry *entries = arenaDictionary->GetArenaDictionaryEntryArray();
    unsigned int entryCount = arenaDictionary->mHeader.mEntryCount;

    int adjustment = static_cast<char *>(pointer) - static_cast<char *>(offset);
    if ((arenaDictionary->mHeader.mFlags & kArenaDictionaryHashedNames) == 0)
    {
        for (unsigned int entryIndex = 0; entryIndex < entryCount; ++entryIndex)
        {
            entries[entryIndex].mName += adjustment;
        }
    }

    for (unsigned int entryIndex = 0; entryIndex < entryCount; ++entryIndex)
    {
        unsigned int objectId = reinterpret_cast<unsigned int>(entries[entryIndex].mObject);
        entries[entryIndex].mObject = iterator->m_arena->IdToObject(objectId);
    }

}

/**
  \brief Fixes up a loaded dictionary: Refix relative to the iterator's current offset.
  \param pointer   The ArenaDictionary.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x8375E240
#line 118
unsigned int ArenaDictionary::Fixup(void *pointer, rw::core::arena::ArenaIterator *iterator)
{
    // A loaded dictionary's names were saved relative to the iterator's offset.

    rwASSERT(pointer != NULL);
    rwASSERT(iterator != NULL);

    Refix(pointer, iterator->offset, iterator);

    return 1;
}

/**
  \brief Finds an entry by name (string compare), for dictionaries that keep their names.
  \param name  Name of the object.
  \param type  Object type to match, or RWOBJECTTYPE_NULL for any type.
  \return      The first matching entry, or NULL.
*/
// 0x8375E2F8
#line 130
const ArenaDictionaryEntry *ArenaDictionary::GetEntryByName(const char *name, RwObjectType type) const
{
    const ArenaDictionaryEntry *entries = GetArenaDictionaryEntryArray();
    for (unsigned short entryIndex = 0; entryIndex < mHeader.mEntryCount; ++entryIndex)
    {
        if ((type == RWOBJECTTYPE_NULL || type == entries[entryIndex].mType) && strcmp(name, entries[entryIndex].mName) == 0)
        {
            return &entries[entryIndex];
        }
    }
    return NULL;
}

/**
  \brief Finds an entry by the hash of its name, for dictionaries whose mName fields hold name hashes.
  \param name  Name of the object.
  \param type  Object type to match, or RWOBJECTTYPE_NULL for any type.
  \return      The first matching entry, or NULL.
*/
// 0x8375E3B8
#line 143
const ArenaDictionaryEntry *ArenaDictionary::GetEntryByHash(const char *name, RwObjectType type) const
{
    unsigned int hash = Hash(mHeader.mHashSeed, name);
    const ArenaDictionaryEntry *entries = GetArenaDictionaryEntryArray();
    for (unsigned short entryIndex = 0; entryIndex < mHeader.mEntryCount; ++entryIndex)
    {
        if ((type == RWOBJECTTYPE_NULL || type == entries[entryIndex].mType) && reinterpret_cast<unsigned int>(entries[entryIndex].mName) == hash)
        {
            return &entries[entryIndex];
        }
    }

    return NULL;
}

/**
  \brief Finds the first occurrence of a pattern in a string.
  \param sourceString   String to search.
  \param pattern        Pattern to find.
  \param patternLength  Length of the pattern.
  \return               Where the pattern starts in sourceString, or NULL (also for a NULL string or pattern).
*/
// 0x8375E480
#line 162
char *ArenaDictionary::cIterator::PatternAt(char *sourceString, const char *pattern, short patternLength)
{
    if (sourceString != NULL && pattern != NULL)
    {
        short sourceLength = static_cast<short>(strlen(sourceString));

        for (short sourceIndex = 0; sourceIndex < sourceLength - patternLength; ++sourceIndex)
        {
            if (sourceString[sourceIndex] == pattern[0])
            {
                unsigned int match = 1;

                for (short patternIndex = 1; match && patternIndex < patternLength; ++patternIndex)
                {
                    if (sourceString[sourceIndex + patternIndex] != pattern[patternIndex])
                    {
                        match = 0;
                    }
                }

                if (match)
                {
                    return &sourceString[sourceIndex];
                }
            }
        }
    }

    return NULL;
}

} // namespace EA
