// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LIONPROXY: a table of keys that stand for pointers.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "lionproxy.h"

#include <stddef.h>

namespace LIONPROXY
{

enum { kKeyLimit = 1024 };

// The map puts the table in LionProxy.obj. Key 0 is never handed out (KeyFind returns it for "not found").
void *mKeys[kKeyLimit];

/**
  \brief Clears every key.
*/
// 0x83A455C0
void AppInit()
{
    for (unsigned int key = 0; key < kKeyLimit; ++key)
    {
        mKeys[key] = NULL;
    }
}

// 0x83A455E8
void AppDeInit()
{
}

/**
  \brief Stores a pointer under the first free key from 1 up.
  \param apValue  The pointer.
  \return         Its key; kKeyLimit when the table is full (nothing stored).
*/
// 0x83A455F0
unsigned int KeyCreate(void *apValue)
{
    unsigned int key = 1;

    while (key < kKeyLimit && mKeys[key] != NULL)
    {
        ++key;
    }

    if (key < kKeyLimit)
    {
        mKeys[key] = apValue;
    }

    return key;
}

/**
  \brief Frees a key.
  \param aKey  The key (kKeyLimit or more is ignored).
*/
// 0x83A45660
void KeyDelete(unsigned int aKey)
{
    if (aKey < kKeyLimit)
    {
        mKeys[aKey] = NULL;
    }
}

/**
  \brief Stores a pointer under a given key.
  \param aKey     The key (kKeyLimit or more is ignored).
  \param apValue  The pointer.
*/
// 0x83A45680
void KeySet(unsigned int aKey, void *apValue)
{
    if (aKey < kKeyLimit)
    {
        mKeys[aKey] = apValue;
    }
}

/**
  \brief Finds the key of a pointer.
  \param apValue  The pointer (NULL finds the first free key, 0 included).
  \return         Its first key, 0 when it has none.
*/
// 0x83A456A0
unsigned int KeyFind(void *apValue)
{
    for (unsigned int key = 0; key < kKeyLimit; ++key)
    {
        if (mKeys[key] == apValue)
        {
            return key;
        }
    }

    return 0;
}

/**
  \brief Pointer stored under a key.
  \param aKey  The key.
  \return      The pointer; NULL for kKeyLimit or more.
*/
// 0x83A456D8
void *KeyGetValue(unsigned int aKey)
{
    void *pValue = NULL;

    if (aKey < kKeyLimit)
    {
        pValue = mKeys[aKey];
    }

    return pValue;
}

} // namespace LIONPROXY
