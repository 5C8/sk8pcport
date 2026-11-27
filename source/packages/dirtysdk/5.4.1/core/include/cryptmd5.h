// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CryptMD5 (C linkage): the MD5 message digest of RFC 1321 (context setup, hashing of
/// data and the final digest); limited to hashing at most 2^32 bytes.

#ifndef CRYPTMD5_H
#define CRYPTMD5_H

#if defined _MSC_VER
    #pragma once
#endif

/*** Defines **********************************************************************************/

#define MD5_BINARY_OUT 16       //!< length of binary output
#define MD5_STRING_OUT 33       //!< length of string output

/*** Type Definitions *************************************************************************/

typedef struct CryptMD5T CryptMD5T;

/// MD5 context: the partial data block (8 bytes extra for the padding), the total byte count and the
/// four digest registers (92 bytes; all fields private).
struct CryptMD5T
{
    unsigned char strData[64 + 8];
    unsigned int uCount;
    unsigned int uRegs[4];
};

#ifdef __cplusplus
extern "C" {
#endif

void CryptMD5Init(CryptMD5T *pContext);

void CryptMD5Update(CryptMD5T *pContext, const void *pBuffer, int iLength);

void CryptMD5Final(CryptMD5T *pContext, void *pBuffer, int iLength);

#ifdef __cplusplus
}
#endif

#endif // CRYPTMD5_H
