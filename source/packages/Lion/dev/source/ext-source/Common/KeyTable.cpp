// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cKeyValueTable and cKeyStringTable: lookups by key, value and name, and the table checks.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the warnings sit on the lines the binary passes, through
/// #line).

#include "ext-include/common/keytable.h"
#include "ext-include/common/elfhash.h"
#include "xcore/impl/print.h"

#include <string.h>

/**
  \brief Finds the key of a value.
  \param aValue  The value.
  \return        The key of the first pair with that value, 0 when there is none.
*/
// 0x831D53C8
unsigned int cKeyValueTable::GetKey(unsigned int aValue) const
{
    for (unsigned int index = 0; index < mCount; ++index)
    {
        if (mpTable[index].mValue == aValue)
        {
            return mpTable[index].mKey;
        }
    }

    return 0;
}

/**
  \brief Finds the value of a key.
  \param aKey  The key.
  \return      The value of the first pair with that key, 0 when there is none.
*/
// 0x831D5410
unsigned int cKeyValueTable::GetValue(unsigned int aKey) const
{
    for (unsigned int index = 0; index < mCount; ++index)
    {
        if (mpTable[index].mKey == aKey)
        {
            return mpTable[index].mValue;
        }
    }

    return 0;
}

// 0x831D5460
bool cKeyValueTable::IsKeyInTable(unsigned int aKey) const
{
    for (unsigned int index = 0; index < mCount; ++index)
    {
        if (mpTable[index].mKey == aKey)
        {
            return true;
        }
    }

    return false;
}

// 0x831D54A0
bool cKeyValueTable::IsValueInTable(unsigned int aValue) const
{
    for (unsigned int index = 0; index < mCount; ++index)
    {
        if (mpTable[index].mValue == aValue)
        {
            return true;
        }
    }

    return false;
}

/**
  \brief Checks that the keys are exactly 0..count-1 (in any order), with a warning for each fault.
  \return  true when the table is valid.
*/
// 0x831D54E8
bool cKeyValueTable::Validate() const
{
    bool valid = true;

    for (unsigned int key = 0; key < mCount; ++key)
    {
        if (mpTable[key].mKey >= mCount)
        {
#line 121
            XCORE_PRINT("Particle", "cKeyValueTable::Validate() : WARNING : Key exceeds count\n");
            valid = false;
        }

        // The index of the pair with this key; for a missing key the search stops at mCount and the
        // check reads the entry one past the table, as the shipped code does.
        unsigned int index;

        for (index = 0; index < mCount; ++index)
        {
            if (mpTable[index].mKey == key)
            {
                break;
            }
        }

        if (mpTable[index].mKey != key)
        {
#line 133
            XCORE_PRINT("Particle", "cKeyValueTable::Validate() : WARNING : Missing key value\n");
            valid = false;
        }
    }

    return valid;
}

/**
  \brief Finds the key of a name.
  \param apString  The name (compared case-sensitively; NULL finds nothing).
  \return          The key of the first entry with that name, 0 when there is none.
*/
// 0x831D55D8
unsigned int cKeyStringTable::GetKey(const char *apString) const
{
    if (apString == NULL)
    {
        return 0;
    }

    const unsigned int hash = ELFHASH::BuildHash(apString, 0);

    for (unsigned int index = 0; index < mCount; ++index)
    {
        if (hash == mpTable[index].mHash && strcmp(apString, mpTable[index].mpString) == 0)
        {
            return mpTable[index].mKey;
        }
    }

    return 0;
}

/**
  \brief Finds the name of a key.
  \param aKey  The key.
  \return      The name of the first entry with that key, NULL when there is none.
*/
// 0x831D56A0
char *cKeyStringTable::GetpString(unsigned int aKey) const
{
    for (unsigned int index = 0; index < mCount; ++index)
    {
        if (mpTable[index].mKey == aKey)
        {
            return mpTable[index].mpString;
        }
    }

    return NULL;
}

// 0x831D56F8
bool cKeyStringTable::IsKeyInTable(unsigned int aKey) const
{
    for (unsigned int index = 0; index < mCount; ++index)
    {
        if (mpTable[index].mKey == aKey)
        {
            return true;
        }
    }

    return false;
}

// 0x831D5738
bool cKeyStringTable::IsStringInTable(const char *apString) const
{
    if (apString == NULL)
    {
        return false;
    }

    const unsigned int hash = ELFHASH::BuildHash(apString, 0);

    for (unsigned int index = 0; index < mCount; ++index)
    {
        if (hash == mpTable[index].mHash && strcmp(apString, mpTable[index].mpString) == 0)
        {
            return true;
        }
    }

    return false;
}

/**
  \brief Checks that the keys are exactly 0..count-1 and that every entry has a name, with a warning
         for each fault.
  \return  true when the table is valid.
*/
// 0x831D57F8
bool cKeyStringTable::Validate() const
{
    bool valid = true;

    for (unsigned int key = 0; key < mCount; ++key)
    {
        if (mpTable[key].mKey >= mCount)
        {
#line 271
            XCORE_PRINT("Particle", "cKeyStringTable::Validate() : WARNING : Key exceeds count\n");
            valid = false;
        }

        if (mpTable[key].mpString == NULL)
        {
#line 276
            XCORE_PRINT("Particle", "cKeyStringTable::Validate() : WARNING : null string\n");
            valid = false;
        }

        if (!IsKeyInTable(key))
        {
#line 281
            XCORE_PRINT("Particle", "cKeyStringTable::Validate() : WARNING : missing key\n");
            valid = false;
        }
    }

    return valid;
}

/**
  \brief Stores the ELFHASH of every entry's name, for the lookups by name.
*/
// 0x831D5928
void cKeyStringTable::BuildHashes()
{
    for (unsigned int index = 0; index < mCount; ++index)
    {
        if (mpTable[index].mpString != NULL)
        {
            mpTable[index].mHash = ELFHASH::BuildHash(mpTable[index].mpString, 0);
        }
        else
        {
#line 308
            XCORE_PRINT("Particle", "uh oh\n");
        }
    }
}
