// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ELFHASH::BuildHash: the case-insensitive ELF string hash.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "ext-include/common/elfhash.h"

/**
  \brief Hashes a string with the ELF hash, upper case letters folded to lower case.
  \param apString     The string.
  \param aTerminator  A character that ends the string early (0: hash the whole string).
  \return             The hash (0 for an empty string).
*/
// 0x831EB2C0
unsigned int ELFHASH::BuildHash(const char *apString, char aTerminator)
{
    unsigned int hash = 0;

    for (char c = *apString; c != 0; c = *++apString)
    {
        if (c == aTerminator)
        {
            break;
        }

        if (c >= 'A' && c <= 'Z')
        {
            c += 'a' - 'A';
        }

        hash = (hash << 4) + c;

        const unsigned int high = hash & 0xF0000000;

        if (high != 0)
        {
            hash ^= high >> 24;
        }

        hash &= ~high;
    }

    return hash;
}
