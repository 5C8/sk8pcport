// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::ArenaDictionaryBuilder: collects the entries of an arena dictionary and builds the dictionary.

#ifndef PEGASUS_ARENADICTIONARYBUILDER_INL
#define PEGASUS_ARENADICTIONARYBUILDER_INL

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/objecttypes.h"
#include "rw/core/stltypes.h"

namespace EA {

class ArenaDictionary;
struct ArenaDictionaryEntry;

/// Collects the entries (name, RwObjectType, object pointer) of an arena dictionary and builds the EA::ArenaDictionary, looked
/// up by name or by hash (LookupMethod). AddEntry keeps the name in mStringArray; AddDictionary adds the entries of an existing
/// dictionary (asserting "Duplicate dictionary entry found"); Sort orders the entries; GetDictionarySize and
/// GetDictionaryAlignment give the memory a dictionary of a version needs, which CreateNameDictionary or CreateHashDictionary
/// build (HashEntriesAreUnique checks the hashes). The copy members are private and never defined. CreateDictionary and the
/// entry getters are declared but not in the binary.
class ArenaDictionaryBuilder
{
public:
    /// How the built dictionary is searched: by the entry names or by their hashes.
    enum LookupMethod
    {
        LOOKUP_NAME = 0,
        LOOKUP_HASH = 1,
    };

private:
    RwVector<std::basic_string<char,std::char_traits<char>,RwAllocator<char> > > mStringArray;
    RwVector<void *> mObjectArray;
    RwVector<RwObjectType> mTypeArray;
    unsigned int mStringTableSize;

public:
    ArenaDictionaryBuilder();

    ~ArenaDictionaryBuilder();

    void Reset();

    int AddEntry(const char *name, RwObjectType type, void *object);

    unsigned int AddDictionary(const ArenaDictionary *dict);

    const int NumStrings() const;

    const unsigned int GetNumEntries() const;

    const char *GetEntryName(int) const;

    RwObjectType GetEntryType(int) const;

    void *GetEntryObject(int) const;

    void Sort();

    ArenaDictionary *CreateDictionary(unsigned int, ArenaDictionaryBuilder::LookupMethod, void *) const;

    unsigned int GetDictionarySize(unsigned int version, ArenaDictionaryBuilder::LookupMethod lookupMethod) const;

    unsigned int GetDictionaryAlignment(unsigned int version, ArenaDictionaryBuilder::LookupMethod lookupMethod) const;

private:
    ArenaDictionaryBuilder(const ArenaDictionaryBuilder &);

    static bool HashEntriesAreUnique(const ArenaDictionaryEntry *array, unsigned int count);

    ArenaDictionary *CreateNameDictionary(unsigned int version, void *INdictionary) const;

    ArenaDictionary *CreateHashDictionary(unsigned int version, void *INdictionary) const;

    ArenaDictionaryBuilder &operator=(const ArenaDictionaryBuilder &);
};

} // namespace EA

#endif // PEGASUS_ARENADICTIONARYBUILDER_INL
