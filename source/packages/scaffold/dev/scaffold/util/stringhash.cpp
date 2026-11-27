// (c) Electronic Arts. All Rights Reserved.

/// \file
/// stringhash32 and stringhash64: Bob Jenkins' lookup2 (32-bit) and lookup8 (64-bit) hashes of
/// strings and memory blocks.

#include "stringhash.h"

#include <string.h>

enum
{
    kGoldenRatio32 = 0x9E3779B9,                // the golden ratio; an arbitrary value
    kStringHash32Seed = 0xABCDEF00              // default seed of stringhash32
};

#define GOLDEN_RATIO_64     0x9E3779B97F4A7C13ULL   // the golden ratio; an arbitrary value
#define STRING_HASH_64_SEED 0xABCDEF0011223344ULL   // default seed of stringhash64

/// Mixes three 32-bit values reversibly (lookup2).
#define mix32(a, b, c) \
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

/// Mixes three 64-bit values reversibly (lookup8).
#define mix64(a, b, c) \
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
  \brief Hashes a block of bytes into 32 bits (Bob Jenkins' lookup2 hash()).
  \param k        The bytes to hash.
  \param length   Number of bytes.
  \param initval  Seed (any previous hash, or an arbitrary value).
  \return         The 32-bit hash.
*/
// 0x837330E8
static unsigned int hash32(const unsigned char *k, unsigned int length, unsigned int initval)
{
    unsigned int a = kGoldenRatio32;
    unsigned int b = kGoldenRatio32;
    unsigned int c = initval;
    unsigned int len = length;

    // Most of the key: 12 bytes at a time, little-endian.
    while (len >= 12)
    {
        a += k[0] + ((unsigned int)k[1] << 8) + ((unsigned int)k[2] << 16) + ((unsigned int)k[3] << 24);
        b += k[4] + ((unsigned int)k[5] << 8) + ((unsigned int)k[6] << 16) + ((unsigned int)k[7] << 24);
        c += k[8] + ((unsigned int)k[9] << 8) + ((unsigned int)k[10] << 16) + ((unsigned int)k[11] << 24);
        mix32(a, b, c);
        k += 12;
        len -= 12;
    }

    // The last 11 bytes; the low byte of c is reserved for the length.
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
    mix32(a, b, c);

    return c;
}

/**
  \brief Hashes a zero-terminated string into 32 bits.
  \param k  The string.
  \return   The hash, or 0 for a NULL or empty string.
*/
// 0x837333A8
unsigned int stringhash32(const char *k)
{
    if (k == 0 || *k == 0)
        return 0;
    return hash32((const unsigned char *)k, (unsigned int)strlen(k), kStringHash32Seed);
}

/**
  \brief Hashes a block of memory into 32 bits.
  \param k      The bytes.
  \param bytes  Number of bytes.
  \return       The hash, or 0 for a NULL or empty block.
*/
// 0x837333F8
unsigned int stringhash32(const void *k, unsigned int bytes)
{
    if (k != 0 && bytes != 0)
        return hash32((const unsigned char *)k, bytes, kStringHash32Seed);
    else
        return 0;
}

/**
  \brief Hashes a block of memory into 32 bits with a given seed.
  \param k      The bytes.
  \param bytes  Number of bytes.
  \param seed   Seed of the hash.
  \return       The hash, or 0 for a NULL or empty block.
*/
// 0x83733420
unsigned int stringhash32(const void *k, unsigned int bytes, unsigned int seed)
{
    if (k != 0 && bytes != 0)
        return hash32((const unsigned char *)k, bytes, seed);
    else
        return 0;
}

/**
  \brief Hashes a block of bytes into 64 bits (Bob Jenkins' lookup8 hash()).
  \param k        The bytes to hash.
  \param length   Number of bytes.
  \param initval  Seed (any previous hash, or an arbitrary value).
  \return         The 64-bit hash.
*/
// 0x83733440
static unsigned __int64 hash64(const unsigned char *k, unsigned int length, unsigned __int64 initval)
{
    unsigned __int64 a, b, c;
    unsigned int len = length;

    a = b = initval;
    c = GOLDEN_RATIO_64;

    // Most of the key: 24 bytes at a time, little-endian.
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
        mix64(a, b, c);
        k += 24;
        len -= 24;
    }

    // The last 23 bytes; the low byte of c is reserved for the length.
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
        case 9:  b += (unsigned __int64)k[8];
        case 8:  a += (unsigned __int64)k[7] << 56;
        case 7:  a += (unsigned __int64)k[6] << 48;
        case 6:  a += (unsigned __int64)k[5] << 40;
        case 5:  a += (unsigned __int64)k[4] << 32;
        case 4:  a += (unsigned __int64)k[3] << 24;
        case 3:  a += (unsigned __int64)k[2] << 16;
        case 2:  a += (unsigned __int64)k[1] << 8;
        case 1:  a += (unsigned __int64)k[0];
        // case 0: nothing left to add
    }
    mix64(a, b, c);

    return c;
}

/**
  \brief Hashes a zero-terminated string into 64 bits.
  \param k  The string.
  \return   The hash, or 0 for a NULL or empty string.
*/
// 0x837338C0
unsigned __int64 stringhash64(const char *k)
{
    if (k == 0 || *k == 0)
        return 0;
    return hash64((const unsigned char *)k, (unsigned int)strlen(k), STRING_HASH_64_SEED);
}

/**
  \brief Hashes a block of memory into 64 bits.
  \param k      The bytes.
  \param bytes  Number of bytes.
  \return       The hash, or 0 for a NULL or empty block.
*/
// 0x83733918
unsigned __int64 stringhash64(const void *k, unsigned int bytes)
{
    if (k == 0 || bytes == 0)
        return 0;
    return hash64((const unsigned char *)k, bytes, STRING_HASH_64_SEED);
}

/**
  \brief Hashes a block of memory into 64 bits with a given seed.
  \param k      The bytes.
  \param bytes  Number of bytes.
  \param seed   Seed of the hash.
  \return       The hash, or 0 for a NULL or empty block.
*/
// 0x83733948
unsigned __int64 stringhash64(const void *k, unsigned int bytes, unsigned __int64 seed)
{
    if (k != 0 && bytes != 0)
        return hash64((const unsigned char *)k, bytes, seed);
    else
        return 0;
}
