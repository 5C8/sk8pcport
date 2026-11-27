// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cStringTable: fixed-size pool of unique strings (each string stored once, looked up by content).

#ifndef SCOPE_STRINGTABLE_H
#define SCOPE_STRINGTABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

#include <string.h>

// AddString passes __LINE__ (XCORE_ASSERT_MSG): the #line directive puts the assert on its line in the
// shipped header.

/// Pool of N bytes of zero-terminated strings stored back to back; ResolveString returns the pooled
/// copy of a string, adding it when it is new (cRECEffectResolver keeps a cStringTable<1024>).
template <int N>
class cStringTable
{
    char mStringTable[N];
    int mTableSize;
    char *mTableEndPtr;
    int mNumString;

public:
    cStringTable();

    ~cStringTable();

    const char *ResolveString(const char *pString);

    const char *FindString(const char *pString);

private:
    const char *AddString(const char *pString);

    const char *GetNextString(const char *pString);
};

/// Constructor: empty table.
// 0x8395F850: cStringTable<1024>
template <int N>
inline cStringTable<N>::cStringTable()
: mTableSize(0),
  mTableEndPtr(mStringTable),
  mNumString(0)
{
}

// 0x8395F868: cStringTable<1024>
template <int N>
inline cStringTable<N>::~cStringTable()
{
}

/**
  \brief Returns the table's copy of a string, adding the string when the table does not hold it yet.
  \param pString  The string (NULL gives NULL).
  \return         The pooled string.
*/
// 0x8395FCD8: cStringTable<1024>
template <int N>
inline const char *cStringTable<N>::ResolveString(const char *pString)
{
    if (pString == NULL)
        return NULL;

    const char *pPooled = FindString(pString);
    if (pPooled == NULL)
        return AddString(pString);
    return pPooled;
}

/**
  \brief Looks a string up by content.
  \param pString  The string.
  \return         The table's copy, or NULL when the table does not hold it.
*/
// 0x8395FAB0: cStringTable<1024>
template <int N>
inline const char *cStringTable<N>::FindString(const char *pString)
{
    const char *pCurrent = mStringTable;
    for (int stringIndex = 0; stringIndex < mNumString; ++stringIndex)
    {
        if (strcmp(pString, pCurrent) == 0)
            return pCurrent;
        pCurrent = GetNextString(pCurrent);
    }

    return NULL;
}

/**
  \brief Appends a string to the table (asserts when it does not fit).
  \param pString  The string.
  \return         The table's copy.
*/
// 0x8395F870: cStringTable<1024>
template <int N>
inline const char *cStringTable<N>::AddString(const char *pString)
{
    int newTableSize = mTableSize + strlen(pString) + 1;
#line 51
    XCORE_ASSERT_MSG(newTableSize < N, "String Table : out of memory ");
    char *pNewString = &mStringTable[mTableSize];
    strcpy(pNewString, pString);
    mTableSize = newTableSize;
    mTableEndPtr = &mStringTable[newTableSize];
    ++mNumString;
    return pNewString;
}

/**
  \brief Returns the string that follows a string of the table.
  \param pString  A string of the table.
  \return         The next string, or NULL after the last one.
*/
// 0x8395F928: cStringTable<1024>
template <int N>
inline const char *cStringTable<N>::GetNextString(const char *pString)
{
    const char *pNext = pString + strlen(pString) + 1;
    if (pNext >= mTableEndPtr)
        return NULL;
    return pNext;
}

#endif // SCOPE_STRINGTABLE_H
