// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EventSys name hashes: Hash32 and Hash64 of strings and data, made with Bob Jenkins' lookup2
/// (32-bit) and lookup8 (64-bit) hash functions.

#include "eventsys/runtime/eventsys.h"

#include "eventsys/runtime/eventsys.h"

#include <string.h>

#define EVENTSYS_HASH32_SEED        0xABCDEF00u             ///< makehash32 initval of every Hash32.
#define EVENTSYS_HASH64_STRING_SEED 0xABCDEF0011223344ui64  ///< makehash64 initval of Hash64(const char *).
#define EVENTSYS_HASH64_DATA_SEED   0xABCDEF00ui64          ///< makehash64 initval of Hash64(const void *, unsigned int).

/// lookup2's mix: mixes three 32-bit values reversibly, so every input bit affects every output
/// bit.
#define EVENTSYS_MIX32(a, b, c) \
    { \
        a -= b; a -= c; a ^= (c >> 13); \
        b -= c; b -= a; b ^= (a << 8); \
        c -= a; c -= b; c ^= (b >> 13); \
        a -= b; a -= c; a ^= (c >> 12); \
        b -= c; b -= a; b ^= (a << 16); \
        c -= a; c -= b; c ^= (b >> 5); \
        a -= b; a -= c; a ^= (c >> 3); \
        b -= c; b -= a; b ^= (a << 10); \
        c -= a; c -= b; c ^= (b >> 15); \
    }

/// lookup8's mix64: the same for three 64-bit values.
#define EVENTSYS_MIX64(a, b, c) \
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
  \brief Hashes a block of bytes into 32 bits (Bob Jenkins' lookup2 hash).
  \param k        The bytes.
  \param length   Number of bytes.
  \param initval  Seed (or the previous hash, to chain blocks).
  \return         The hash.
*/
// 0x8371F088
static unsigned int makehash32(const unsigned char *k, unsigned int length, unsigned int initval)
{
    unsigned int a = 0x9E3779B9;    // the golden ratio; an arbitrary value
    unsigned int b = 0x9E3779B9;
    unsigned int c = initval;
    unsigned int len = length;

    // Most of the key, 12 bytes at a time.
    while (len >= 12)
    {
        a += k[0] + ((unsigned int)k[1] << 8) + ((unsigned int)k[2] << 16) + ((unsigned int)k[3] << 24);
        b += k[4] + ((unsigned int)k[5] << 8) + ((unsigned int)k[6] << 16) + ((unsigned int)k[7] << 24);
        c += k[8] + ((unsigned int)k[9] << 8) + ((unsigned int)k[10] << 16) + ((unsigned int)k[11] << 24);
        EVENTSYS_MIX32(a, b, c);
        k += 12;
        len -= 12;
    }

    // The last 11 bytes; the first byte of c is reserved for the length. Every case falls
    // through.
    c += length;
    switch (len)
    {
        case 11: c += (unsigned int)k[10] << 24;
        case 10: c += (unsigned int)k[9] << 16;
        case 9:  c += (unsigned int)k[8] << 8;
        case 8:  b += (unsigned int)k[7] << 24;
        case 7:  b += (unsigned int)k[6] << 16;
        case 6:  b += (unsigned int)k[5] << 8;
        case 5:  b += k[4];
        case 4:  a += (unsigned int)k[3] << 24;
        case 3:  a += (unsigned int)k[2] << 16;
        case 2:  a += (unsigned int)k[1] << 8;
        case 1:  a += k[0];
        // case 0: nothing left to add
    }

    EVENTSYS_MIX32(a, b, c);
    return c;
}

namespace EventSys {

/**
  \brief Hashes a name.
  \param k  The name (NULL or empty: the hash is 0).
*/
// 0x8371F348
Hash32::Hash32(const char *k)
    : Value(0)
{
    if (k != NULL && *k != '\0')
        Value = makehash32(reinterpret_cast<const unsigned char *>(k), strlen(k), EVENTSYS_HASH32_SEED);
}

/**
  \brief Hashes a block of data.
  \param pdata   The data (NULL: the hash is 0).
  \param datlen  Its size in bytes (0: the hash is 0).
*/
// 0x8371F3D0
Hash32::Hash32(const void *pdata, unsigned int datlen)
    : Value(0)
{
    if (pdata != NULL && datlen != 0)
        Value = makehash32(static_cast<const unsigned char *>(pdata), datlen, EVENTSYS_HASH32_SEED);
}

} // namespace EventSys

/**
  \brief Hashes a block of bytes into 64 bits (Bob Jenkins' lookup8 hash).
  \param k        The bytes.
  \param length   Number of bytes.
  \param initval  Seed (or the previous hash, to chain blocks).
  \return         The hash.
*/
// 0x8371F430
static unsigned __int64 makehash64(const unsigned char *k, unsigned int length, unsigned __int64 initval)
{
    unsigned __int64 a = initval;
    unsigned __int64 b = initval;
    unsigned __int64 c = 0x9E3779B97F4A7C13ui64;   // the golden ratio; an arbitrary value
    unsigned int len = length;

    // Most of the key, 24 bytes at a time.
    while (len >= 24)
    {
        a += k[0] + ((unsigned __int64)k[1] << 8) + ((unsigned __int64)k[2] << 16) + ((unsigned __int64)k[3] << 24)
           + ((unsigned __int64)k[4] << 32) + ((unsigned __int64)k[5] << 40) + ((unsigned __int64)k[6] << 48) + ((unsigned __int64)k[7] << 56);
        b += k[8] + ((unsigned __int64)k[9] << 8) + ((unsigned __int64)k[10] << 16) + ((unsigned __int64)k[11] << 24)
           + ((unsigned __int64)k[12] << 32) + ((unsigned __int64)k[13] << 40) + ((unsigned __int64)k[14] << 48) + ((unsigned __int64)k[15] << 56);
        c += k[16] + ((unsigned __int64)k[17] << 8) + ((unsigned __int64)k[18] << 16) + ((unsigned __int64)k[19] << 24)
           + ((unsigned __int64)k[20] << 32) + ((unsigned __int64)k[21] << 40) + ((unsigned __int64)k[22] << 48) + ((unsigned __int64)k[23] << 56);
        EVENTSYS_MIX64(a, b, c);
        k += 24;
        len -= 24;
    }

    // The last 23 bytes; the first byte of c is reserved for the length. Every case falls
    // through.
    c += length;
    switch (len)
    {
        case 23: c += (unsigned __int64)k[22] << 56;
        case 22: c += (unsigned __int64)k[21] << 48;
        case 21: c += (unsigned __int64)k[20] << 40;
        case 20: c += (unsigned __int64)k[19] << 32;
        case 19: c += (unsigned __int64)k[18] << 24;
        case 18: c += (unsigned __int64)k[17] << 16;
        case 17: c += (unsigned __int64)k[16] << 8;
        case 16: b += (unsigned __int64)k[15] << 56;
        case 15: b += (unsigned __int64)k[14] << 48;
        case 14: b += (unsigned __int64)k[13] << 40;
        case 13: b += (unsigned __int64)k[12] << 32;
        case 12: b += (unsigned __int64)k[11] << 24;
        case 11: b += (unsigned __int64)k[10] << 16;
        case 10: b += (unsigned __int64)k[9] << 8;
        case 9:  b += k[8];
        case 8:  a += (unsigned __int64)k[7] << 56;
        case 7:  a += (unsigned __int64)k[6] << 48;
        case 6:  a += (unsigned __int64)k[5] << 40;
        case 5:  a += (unsigned __int64)k[4] << 32;
        case 4:  a += (unsigned __int64)k[3] << 24;
        case 3:  a += (unsigned __int64)k[2] << 16;
        case 2:  a += (unsigned __int64)k[1] << 8;
        case 1:  a += k[0];
        // case 0: nothing left to add
    }

    EVENTSYS_MIX64(a, b, c);
    return c;
}

#undef EVENTSYS_MIX32
#undef EVENTSYS_MIX64

namespace EventSys {

/**
  \brief Hashes a name.
  \param k  The name (NULL or empty: the hash is 0).
*/
// 0x8371F8B0
Hash64::Hash64(const char *k)
    : Value(0)
{
    // A different seed than Hash64(const void *, unsigned int) (as shipped): a name hashed as
    // data gets another hash.
    if (k != NULL && *k != '\0')
        Value = makehash64(reinterpret_cast<const unsigned char *>(k), strlen(k), EVENTSYS_HASH64_STRING_SEED);
}

/**
  \brief Hashes a block of data.
  \param pdata   The data (NULL: the hash is 0).
  \param datlen  Its size in bytes (0: the hash is 0).
*/
// 0x8371F940
Hash64::Hash64(const void *pdata, unsigned int datlen)
    : Value(0)
{
    if (pdata != NULL && datlen != 0)
        Value = makehash64(static_cast<const unsigned char *>(pdata), datlen, EVENTSYS_HASH64_DATA_SEED);
}

} // namespace EventSys
