// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::ArenaDictionaryBuilder: collects named arena objects and builds an EA::ArenaDictionary (by name or by hash).

#include "pegasus/arenadictionary.inl"
#include "pegasus/arenadictionarybuilder.inl"
#include "rw/core/memory/memoryalignedfunctions.h"

#include <stdio.h>
#include <utility>

namespace EA {

/// First seed CreateHashDictionary tries (the djb2 hash start value); it counts up until no two hashes collide.
enum
{
    kInitialHashSeed = 5381
};

/**
  \brief Constructs an empty builder.
*/
// 0x83773BC0
#line 14
ArenaDictionaryBuilder::ArenaDictionaryBuilder()
{
    Reset();
}

/**
  \brief Destroys the builder (the member vectors free the entries).
*/
// 0x83773818
#line 19
ArenaDictionaryBuilder::~ArenaDictionaryBuilder()
{
}

/**
  \brief Removes every entry.
*/
// 0x837738D0
#line 23
void ArenaDictionaryBuilder::Reset()
{
    mStringArray.clear();
    mTypeArray.clear();
    mObjectArray.clear();
    mStringTableSize = 0;
}

/**
  \brief Adds an entry; the name is copied.
  \param name    Name of the object.
  \param type    Its object type.
  \param object  The object.
  \return        Index of the new entry.
*/
// 0x83774A78
#line 31
int ArenaDictionaryBuilder::AddEntry(const char *name, RwObjectType type, void *object)
{
    int entryIndex = mStringArray.size();
    mStringArray.push_back(RwString(name));
    mTypeArray.push_back(type);
    mObjectArray.push_back(object);
    mStringTableSize += strlen(name) + 1;
    return entryIndex;
}

/**
  \brief Adds the entries of an existing dictionary that the builder does not hold yet. A name already present
         with another type or object is an error (asserted, and the entry is added anyway).
  \param dict  The dictionary (with its names, not hashes).
  \return      1.
*/
// 0x83774B90
#line 42
unsigned int ArenaDictionaryBuilder::AddDictionary(const ArenaDictionary *dict)
{
    const ArenaDictionaryEntry *entry = dict->GetArenaDictionaryEntryArray();
    for (int entryIndex = 0; entryIndex < dict->mHeader.mEntryCount; ++entryIndex, ++entry)
    {
        bool isNew = true;

        for (unsigned int stringIndex = 0; stringIndex < mStringArray.size(); ++stringIndex)
        {
            RwString existingName = mStringArray[stringIndex];
            if (existingName == RwString(entry->mName))
            {
                if (entry->mType != mTypeArray[stringIndex] || entry->mObject != mObjectArray[stringIndex])
                {
                    rwASSERTM(0, ("Duplicate dictionary entry found\n"));
                }
                else
                {
                    isNew = false;
                }
            }
        }

        if (isNew)
        {
            AddEntry(entry->mName, entry->mType, entry->mObject);
        }
    }

    return 1;
}

/**
  \brief Memory a dictionary of the builder's entries needs: header, entries and, when looked up by name, the
         string table.
  \param version       Dictionary format version.
  \param lookupMethod  LOOKUP_NAME or LOOKUP_HASH.
  \return              Size in bytes.
*/
// 0x837624B0
#line 79
unsigned int ArenaDictionaryBuilder::GetDictionarySize(unsigned int version, ArenaDictionaryBuilder::LookupMethod lookupMethod) const
{
    if (lookupMethod == LOOKUP_NAME)
    {
        return ArenaDictionary::GetSize(version, mStringArray.size(), mStringTableSize);
    }

    return ArenaDictionary::GetSize(version, mStringArray.size(), 0);
}

/**
  \brief Alignment of a dictionary (always 16, as ArenaDictionary::GetAlignment).
  \param version       Dictionary format version.
  \param lookupMethod  LOOKUP_NAME or LOOKUP_HASH.
  \return              16.
*/
// 0x83762528
#line 98
unsigned int ArenaDictionaryBuilder::GetDictionaryAlignment(unsigned int version, ArenaDictionaryBuilder::LookupMethod lookupMethod) const
{
    return 16;
}

/**
  \brief Sorts the entries by name (exchange sort; names, objects and types are swapped together).
*/
// 0x83771908
#line 102
void ArenaDictionaryBuilder::Sort()
{
    // Note: with no entries count - 1 wraps around and the outer loop runs (to no effect) 2^32 - 1 times;
    // kept as in the binary.



    unsigned int count = mStringArray.size();
    for (unsigned int i = 0; i < count - 1; ++i)
    {
        for (unsigned int j = i + 1; j < count; ++j)
        {
            if (mStringArray[i] > mStringArray[j])
            {
                // Swap entries i and j.
                RwString tempString = mStringArray[i];
                mStringArray[i] = mStringArray[j];
                mStringArray[j] = tempString;

                void *tempObject = mObjectArray[i];
                mObjectArray.at(i) = mObjectArray[j];
                mObjectArray.at(j) = tempObject;

                RwObjectType tempType = mTypeArray[i];
                mTypeArray[i] = mTypeArray[j];
                mTypeArray[j] = tempType;
            }
        }
    }
}

/**
  \brief Builds a dictionary searched by name: header, entries, then the names in a string table.
  \param version       Dictionary format version (stored in the header).
  \param INdictionary  Memory for the dictionary (GetDictionarySize bytes), or NULL to allocate it.
  \return              The dictionary, or NULL when the allocation failed.
*/
// 0x83766A18
#line 133
ArenaDictionary *ArenaDictionaryBuilder::CreateNameDictionary(unsigned int version, void *INdictionary) const
{
    ArenaDictionary *dictionary;



    if (INdictionary != NULL)
    {
        dictionary = static_cast<ArenaDictionary *>(INdictionary);
    }
    else
    {
        unsigned int size = GetDictionarySize(version, LOOKUP_NAME);
        unsigned int alignment = GetDictionaryAlignment(version, LOOKUP_NAME);

        printf("size = %i align = %i\n", size, alignment);

        dictionary = static_cast<ArenaDictionary *>(RwMallocAligned(size, alignment));
    }

    if (dictionary != NULL)
    {
        unsigned int entryCount = mStringArray.size();

        dictionary->mHeader.mVersion = static_cast<unsigned char>(version);
        dictionary->mHeader.mFlags = 0;
        dictionary->mHeader.mEntryCount = static_cast<unsigned short>(entryCount);
        dictionary->mHeader.mHashSeed = kInitialHashSeed;

        // The string table follows the entries.
        ArenaDictionaryEntry *entry = dictionary->GetArenaDictionaryEntryArray();
        char *name = reinterpret_cast<char *>(entry + entryCount);

        for (unsigned int entryIndex = 0; entryIndex < entryCount; ++entryIndex, ++entry)
        {
            entry->mName = name;
            entry->mType = mTypeArray[entryIndex];
            entry->mObject = mObjectArray[entryIndex];
            strncpy(name, mStringArray[entryIndex].c_str(), mStringArray[entryIndex].size() + 1);
            name += mStringArray[entryIndex].size() + 1;
        }
    }

    return dictionary;
}

/**
  \brief Builds a dictionary searched by hash: header and entries, each mName holding the hash of the name. Seeds
         are tried from kInitialHashSeed up until HashEntriesAreUnique accepts the entries.
  \param version       Dictionary format version (stored in the header).
  \param INdictionary  Memory for the dictionary (GetDictionarySize bytes), or NULL to allocate it.
  \return              The dictionary, or NULL when the allocation failed.
*/
// 0x83775268
#line 180
ArenaDictionary *ArenaDictionaryBuilder::CreateHashDictionary(unsigned int version, void *INdictionary) const
{
    ArenaDictionary *dictionary;

    if (INdictionary != NULL)
    {
        dictionary = static_cast<ArenaDictionary *>(INdictionary);
    }
    else
    {
        unsigned int size = GetDictionarySize(version, LOOKUP_HASH);
        unsigned int alignment = GetDictionaryAlignment(version, LOOKUP_HASH);

        printf("size = %i align = %i\n", size, alignment);

        dictionary = static_cast<ArenaDictionary *>(RwMallocAligned(size, alignment));
    }

    if (dictionary != NULL)
    {
        unsigned int entryCount = mStringArray.size();
        ArenaDictionaryEntry *entries = dictionary->GetArenaDictionaryEntryArray();
        unsigned int hashSeed = kInitialHashSeed;

        dictionary->mHeader.mVersion = static_cast<unsigned char>(version);
        dictionary->mHeader.mFlags = kArenaDictionaryHashedNames;
        dictionary->mHeader.mEntryCount = static_cast<unsigned short>(entryCount);

        // Retry with the next seed until no two entries collide.
        do
        {
            dictionary->mHeader.mHashSeed = hashSeed;

            for (unsigned int entryIndex = 0; entryIndex < entryCount; ++entryIndex)
            {
                entries[entryIndex].mName = reinterpret_cast<char *>(ArenaDictionary::Hash(hashSeed, mStringArray[entryIndex].c_str()));
                entries[entryIndex].mType = mTypeArray[entryIndex];
                entries[entryIndex].mObject = mObjectArray[entryIndex];
            }
            ++hashSeed;
        }
        while (!HashEntriesAreUnique(entries, entryCount));
    }

    return dictionary;
}

/**
  \brief Checks that no two entries are the same.
         Note: it compares the entries' mObject pointers (the PDB names the local objectArray), not their name
         hashes (mName), so name hash collisions are not detected; binary behaviour, kept.
  \param array  The entries.
  \param count  Number of entries.
  \return       true when all differ.
*/
// 0x83774F28
#line 227
bool ArenaDictionaryBuilder::HashEntriesAreUnique(const ArenaDictionaryEntry *array, unsigned int count)
{
    RwVector<void *> objectArray(count);
    for (unsigned int entryIndex = 0; entryIndex < count; ++entryIndex)
    {
        objectArray[entryIndex] = array[entryIndex].mObject;
    }
    std::sort(objectArray.begin(), objectArray.end());
    return std::unique(objectArray.begin(), objectArray.end()) == objectArray.end();
}

} // namespace EA
