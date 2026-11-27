// (c) Electronic Arts. All Rights Reserved.

/// \file
/// tHashName32: a 32-bit hash of a name string, and GetHashValue32.

#ifndef UTIL_HASHNAME_H
#define UTIL_HASHNAME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

/// The value no name may hash to (getHashValue asserts it).
enum { kInvalidHashValue32 = 0xFFFFFFFF };

/// A 32-bit name hash, also readable as its four bytes (mChar).
struct tHashName32
{
    union
    {
        char mChar[4];
        unsigned int mHashValue;
    };

    /**
      \brief Hashes a name (PJW hash: four bits per character, the top nibble folded back into the
             low bits) and stores the hash in mHashValue.
      \param pString  The name, NUL-terminated.
      \return         The hash; an empty name hashes to 0.
    */
    // 0x830A2930
    unsigned int getHashValue(const char *pString)
    {
        unsigned int h = 0;

        while (*pString != 0)
        {
            h = (h << 4) + *pString++;

            // Move the top nibble down to bits 5-8 and clear it, so no bits are shifted out.
            unsigned int g = h & 0xF0000000;
            if (g != 0)
            {
                h ^= (g >> 23) ^ g;
            }
        }

        // (An empty name leaves h at 0: the compiled code skips this check for it.)
        XCORE_ASSERT(h != kInvalidHashValue32);
        mHashValue = h;
        return h;
    }
};

unsigned int GetHashValue32(const char *pString);

#endif // UTIL_HASHNAME_H
