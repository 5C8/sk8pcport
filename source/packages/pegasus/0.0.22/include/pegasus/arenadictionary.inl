// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::ArenaDictionary: the name dictionary of a pegasus arena (entries by name and object type, found by hash).

#ifndef PEGASUS_ARENADICTIONARY_INL
#define PEGASUS_ARENADICTIONARY_INL

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/objecttypes.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace EA {

class ArenaDictionaryBuilder;
struct ArenaDictionaryEntry;

/// Header of an arena dictionary: format version, flags, entry count and the seed of the name hash.

struct ArenaDictionaryHeader
{
    unsigned char mVersion;
    unsigned char mFlags;
    unsigned short mEntryCount;
    unsigned int mHashSeed;
};

/// ArenaDictionaryHeader::mFlags bit: the entries' mName fields hold name hashes (built by
/// ArenaDictionaryBuilder::CreateHashDictionary, searched by GetEntryByHash), not pointers into the string table.
enum
{
    kArenaDictionaryHashedNames = 1
};

/// Arena object (OBJECT_TYPE 0xEC0010): the header followed by mEntryCount ArenaDictionaryEntry records and the string
/// table of their names; looked up by name and type (GetEntry), or walked with a cIterator.
class ArenaDictionary
{
public:
    /// Walks the entries that match a search: all, a name pattern or substring, an object type, or one object.
    class cIterator
    {
    public:
        /// What the iterator searches for.
        enum eSearchType
        {
            eSearchType_None = 0,
            eSearchType_Name = 1,
            eSearchType_SubString = 2,
            eSearchType_Type = 3,
            eSearchType_Object = 4,
        };

    protected:
        const ArenaDictionary *mDict;
        ArenaDictionary::cIterator::eSearchType mSearchType;
        short mCurIndex;
        char *mParamNamePattern;
        short mParamNameLength;
        RwObjectType mParamObjectType;
        const void *mParamObjectPtr;

    private:
        cIterator();

    public:
        cIterator(const ArenaDictionary *, bool);

        cIterator(const ArenaDictionary *, const void *);

        cIterator(const ArenaDictionary *, RwObjectType);

        cIterator(const ArenaDictionary *, ArenaDictionary::cIterator::eSearchType, const char *, RwObjectType);

        ArenaDictionary::cIterator operator++(int);

        ArenaDictionary::cIterator &operator++();

        ArenaDictionary::cIterator operator--(int);

        ArenaDictionary::cIterator &operator--();

        bool operator!=(const ArenaDictionary::cIterator &) const;

        bool operator==(const ArenaDictionary::cIterator &) const;

        const ArenaDictionaryEntry *CurrentEntry();

    protected:
        void SearchNext();

        void SearchPrev();

    private:
        char *PatternAt(char *sourceString, const char *pattern, short patternLength);
    };

    enum
    {
        OBJECT_TYPE = 15466512,
    };

private:
    // The builder fills in the header and entries of the dictionaries it creates and reads those it merges.
    friend class ArenaDictionaryBuilder;

    ArenaDictionaryHeader mHeader;

public:
    static void RegisterArenaType();

    static RwObjectType GetRwType();

    /**
      \brief Size of a dictionary: the header, numEntries entries of 12 bytes (ArenaDictionaryEntry) and the string table.
    */
    // 0x8375DF48
    static unsigned int GetSize(unsigned int, unsigned int numEntries, unsigned int stringTableSize)
    {
        return 12 * numEntries + stringTableSize + sizeof(ArenaDictionaryHeader);
    }

    // 0x8375DF60
    static unsigned int GetAlignment(unsigned int, unsigned int, unsigned int)
    {
        return 16;
    }

    static rw::core::arena::SizeAndAlignment *Unfix(void *pointer, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *pointer, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *pointer, rw::core::arena::ArenaIterator *iterator);

    const ArenaDictionaryEntry *GetEntry(const char *, RwObjectType) const;

    ArenaDictionary::cIterator Begin(const char *, unsigned int, RwObjectType);

    ArenaDictionary::cIterator Begin(RwObjectType);

    ArenaDictionary::cIterator Begin(const void *);

    ArenaDictionary::cIterator Begin();

    ArenaDictionary::cIterator End();

    unsigned int GetVersion() const;

    // 0x8375DF68
    unsigned int GetFlags() const
    {
        return mHeader.mFlags;
    }

    unsigned int GetEntryCount() const;

    /**
      \brief Hashes a name: hash = hash * 33 ^ c over its (signed) characters, starting from the given seed.
      \param hash    Seed (the dictionary's mHashSeed).
      \param string  Name to hash.
      \return        The hash.
    */
    // 0x8375DF70
    static unsigned int Hash(unsigned int hash, const char *string)
    {
        for (int character = *string; character != 0; character = *string)
        {
            ++string;
            hash = (33 * hash) ^ character;
        }

        return hash;
    }

private:
    // The entries follow the header.
    // 0x8375DFA8
    const ArenaDictionaryEntry *GetArenaDictionaryEntryArray() const
    {
        return reinterpret_cast<const ArenaDictionaryEntry *>(this + 1);
    }

    // 0x8375DFB0
    ArenaDictionaryEntry *GetArenaDictionaryEntryArray()
    {
        return reinterpret_cast<ArenaDictionaryEntry *>(this + 1);
    }

    const ArenaDictionaryEntry *GetEntryByName(const char *name, RwObjectType type) const;

    const ArenaDictionaryEntry *GetEntryByHash(const char *name, RwObjectType type) const;

    ArenaDictionary();

    ~ArenaDictionary();
};

/// One dictionary entry: the object's name (in the string table), type and address (arena offsets while unfixed).
struct ArenaDictionaryEntry
{
    char *mName;
    RwObjectType mType;
    void *mObject;
};

/// A tag and its value (int, size, float or pointer), chained into a list with operator+ (dictionary builder options).
struct TagValuePair
{
    unsigned int mTag;
    union
    {
        int mInt;
        unsigned int mSize;
        float mFloat;
        const void *mPointer;
    } mValue;
    const TagValuePair *mNext;

    TagValuePair(unsigned int, const void *);

    TagValuePair(unsigned int, float);

    TagValuePair(unsigned int, unsigned int);

    TagValuePair(unsigned int, int);

    const TagValuePair &operator+(const TagValuePair &) const;
};

} // namespace EA

#endif // PEGASUS_ARENADICTIONARY_INL
