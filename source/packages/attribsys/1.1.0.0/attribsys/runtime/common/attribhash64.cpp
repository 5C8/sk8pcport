// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::StringHash64: the 64-bit hash behind every attribute, class and collection key (Bob
/// Jenkins' lookup8 hash, public domain).
/// AttribSys.lib shipped without debug info: this file was rebuilt from the binary (its layout is a
/// reconstruction; names follow the Skate 2 PDB's AttribSys and lookup8.c).

#include "attribsys/runtime/attribhash.h"

#include <string.h>

namespace Attrib {

/// The initial value (lookup8's "level") of every attribute system hash: StringToKey(name) is
/// StringHash64(name) with it.
static const unsigned __int64 kHashInitVal = 0xABCDEF0011223344ull;

/// lookup8's mix: mixes three 64-bit values reversibly.
#define ATTRIB_HASH64_MIX(a, b, c) \
    { \
        a -= b; a -= c; a ^= (c >> 43); \
        b -= c; b -= a; b ^= (a << 9); \
        c -= a; c -= b; c ^= (b >> 8); \
        a -= b; a -= c; a ^= (c >> 38); \
        b -= c; b -= a; b ^= (a << 23); \
        c -= a; c -= b; c ^= (b >> 5); \
        a -= b; a -= c; a ^= (c >> 35); \
        b -= c; b -= a; b ^= (a << 49); \
        c -= a; c -= b; c ^= (b >> 11); \
        a -= b; a -= c; a ^= (c >> 12); \
        b -= c; b -= a; b ^= (a << 18); \
        c -= a; c -= b; c ^= (b >> 22); \
    }

/**
  \brief Bob Jenkins' lookup8 hash (the byte-by-byte version, independent of alignment and byte
  order) of a block of memory.
  \param k        The bytes.
  \param length   How many.
  \param initval  The initial value (the previous hash, or an arbitrary value).
  \return         The 64-bit hash.
*/
// 0x830F2550
static unsigned __int64 hash64(const unsigned char *k, unsigned int length, unsigned __int64 initval)
{
    unsigned __int64 a, b, c;
    unsigned int len;

    len = length;
    a = b = initval;
    c = 0x9E3779B97F4A7C13ull;  // the golden ratio, an arbitrary value

    // Most of the key, 24 bytes at a time.
    while (len >= 24)
    {
        a += (k[0] + ((unsigned __int64)k[1] << 8) + ((unsigned __int64)k[2] << 16) + ((unsigned __int64)k[3] << 24)
              + ((unsigned __int64)k[4] << 32) + ((unsigned __int64)k[5] << 40) + ((unsigned __int64)k[6] << 48)
              + ((unsigned __int64)k[7] << 56));
        b += (k[8] + ((unsigned __int64)k[9] << 8) + ((unsigned __int64)k[10] << 16) + ((unsigned __int64)k[11] << 24)
              + ((unsigned __int64)k[12] << 32) + ((unsigned __int64)k[13] << 40) + ((unsigned __int64)k[14] << 48)
              + ((unsigned __int64)k[15] << 56));
        c += (k[16] + ((unsigned __int64)k[17] << 8) + ((unsigned __int64)k[18] << 16) + ((unsigned __int64)k[19] << 24)
              + ((unsigned __int64)k[20] << 32) + ((unsigned __int64)k[21] << 40) + ((unsigned __int64)k[22] << 48)
              + ((unsigned __int64)k[23] << 56));
        ATTRIB_HASH64_MIX(a, b, c);
        k += 24;
        len -= 24;
    }

    // The last 23 bytes; the low byte of c is reserved for the length.
    c += length;
    switch (len)
    {
    case 23: c += ((unsigned __int64)k[22] << 56);
    case 22: c += ((unsigned __int64)k[21] << 48);
    case 21: c += ((unsigned __int64)k[20] << 40);
    case 20: c += ((unsigned __int64)k[19] << 32);
    case 19: c += ((unsigned __int64)k[18] << 24);
    case 18: c += ((unsigned __int64)k[17] << 16);
    case 17: c += ((unsigned __int64)k[16] << 8);
    case 16: b += ((unsigned __int64)k[15] << 56);
    case 15: b += ((unsigned __int64)k[14] << 48);
    case 14: b += ((unsigned __int64)k[13] << 40);
    case 13: b += ((unsigned __int64)k[12] << 32);
    case 12: b += ((unsigned __int64)k[11] << 24);
    case 11: b += ((unsigned __int64)k[10] << 16);
    case 10: b += ((unsigned __int64)k[9] << 8);
    case 9: b += ((unsigned __int64)k[8]);
    case 8: a += ((unsigned __int64)k[7] << 56);
    case 7: a += ((unsigned __int64)k[6] << 48);
    case 6: a += ((unsigned __int64)k[5] << 40);
    case 5: a += ((unsigned __int64)k[4] << 32);
    case 4: a += ((unsigned __int64)k[3] << 24);
    case 3: a += ((unsigned __int64)k[2] << 16);
    case 2: a += ((unsigned __int64)k[1] << 8);
    case 1: a += ((unsigned __int64)k[0]);
        // case 0: nothing left to add
    }
    ATTRIB_HASH64_MIX(a, b, c);
    return c;
}

/**
  \brief The hash of a string (without its terminator).
  \param k  The string.
  \return   The hash, or 0 for NULL or an empty string.
*/
// 0x830F29D0
unsigned __int64 StringHash64(const char *k)
{
    if (k == NULL || *k == '\0')
        return 0;
    return hash64(reinterpret_cast<const unsigned char *>(k), (unsigned int)strlen(k), kHashInitVal);
}

/**
  \brief The hash of a block of memory.
  \param k      The bytes.
  \param bytes  How many.
  \return       The hash, or 0 for NULL or no bytes.
*/
// 0x830F2A28
unsigned __int64 StringHash64(const void *k, unsigned int bytes)
{
    if (k == NULL || bytes == 0)
        return 0;
    return hash64(static_cast<const unsigned char *>(k), bytes, kHashInitVal);
}

} // namespace Attrib
