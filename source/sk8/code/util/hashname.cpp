// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GetHashValue32: the 32-bit name hash as a free function.

#include "hashname.h"

/**
  \brief Hashes a name string with tHashName32.
  \param pString  The name to hash.
  \return         Its 32-bit hash value.
*/
// 0x830A2A00
unsigned int GetHashValue32(const char *pString)
{
    tHashName32 hash;

    return hash.getHashValue(pString);
}
