// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 MD5 helper: the hex digest of a buffer through LibTomCrypt's md5.c.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <stdio.h>

#include "mycrypt.h"
#include "MassivePlatform.h"

enum
{
    kMD5DigestSize = 16,                            // bytes of an MD5 digest
    kMD5HashStringSize = 2 * kMD5DigestSize + 1     // its hex digits and the terminator
};

/**
 \brief Computes the MD5 hash of a buffer as lowercase hex digits.
 \param pData    The data to hash.
 \param uLength  Length of pData in bytes.
 \return         The 32 hex digits, in a static buffer the next call overwrites.
*/
// 0x834AC618
char *CalculateMD5Hash(const char *pData, unsigned int uLength)
{
    static char s_szHash[kMD5HashStringSize];

    hash_state md;
    unsigned char digest[kMD5DigestSize];
    md5_init(&md);
    md5_process(&md, (const unsigned char *)pData, uLength);
    md5_done(&md, digest);

    // Each digit pair is printed with the size of the whole buffer (as the binary passes it).
    char *pDigits = s_szHash;
    for (unsigned int i = 0; i < kMD5DigestSize; i++)
    {
        _snprintf(pDigits, kMD5HashStringSize, "%02x", digest[i]);
        pDigits += 2;
    }

    return s_szHash;
}
