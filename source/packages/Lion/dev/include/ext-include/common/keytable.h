// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cKeyValueTable and cKeyStringTable: Lion's small lookup tables from a key to a value or a name.
/// The Lion library shipped without debug information: this header was rebuilt from the binary (the
/// header name, member names and parameter names are reconstructions; the layouts come from the code).

#ifndef EXT_INCLUDE_COMMON_KEYTABLE_H
#define EXT_INCLUDE_COMMON_KEYTABLE_H

#if defined _MSC_VER
    #pragma once
#endif

/// One key and its value in a cKeyValueTable (8 bytes).
struct sKeyValue
{
    unsigned int mKey;
    unsigned int mValue;
};

/// One key and its name in a cKeyStringTable (12 bytes); mHash is the name's ELFHASH, filled in by
/// cKeyStringTable::BuildHashes.
struct sKeyString
{
    unsigned int mKey;
    char *mpString;
    unsigned int mHash;
};

/// A table of key/value pairs searched linearly (8 bytes: the count and the pairs, owned by the caller).
class cKeyValueTable
{
public:
    // 0x831DF330: checks the table on construction.
    cKeyValueTable(sKeyValue *apTable, unsigned int aCount)
    {
        mCount = aCount;
        mpTable = apTable;
        Validate();
    }

    unsigned int GetKey(unsigned int aValue) const;
    unsigned int GetValue(unsigned int aKey) const;
    bool IsKeyInTable(unsigned int aKey) const;
    bool IsValueInTable(unsigned int aValue) const;
    bool Validate() const;

private:
    unsigned int mCount;
    sKeyValue *mpTable;
};

/// A table of keys and their names searched linearly, by key or by name (8 bytes: the count and the
/// entries, owned by the caller). Names compare by hash first, then by strcmp.
class cKeyStringTable
{
public:
    // 0x831CA4C0: hashes the names and checks the table on construction.
    cKeyStringTable(sKeyString *apTable, unsigned int aCount)
    {
        mCount = aCount;
        mpTable = apTable;
        BuildHashes();
        Validate();
    }

    // 0x831CA500
    unsigned int GetCount() const
    {
        return mCount;
    }

    // 0x831CA508
    unsigned int GetKeyFromIndex(unsigned int aIndex)
    {
        return mpTable[aIndex].mKey;
    }

    // 0x831CA520
    char *GetpStringFromIndex(unsigned int aIndex)
    {
        return mpTable[aIndex].mpString;
    }

    unsigned int GetKey(const char *apString) const;
    char *GetpString(unsigned int aKey) const;
    bool IsKeyInTable(unsigned int aKey) const;
    bool IsStringInTable(const char *apString) const;
    bool Validate() const;
    void BuildHashes();

private:
    unsigned int mCount;
    sKeyString *mpTable;
};

#endif // EXT_INCLUDE_COMMON_KEYTABLE_H
