// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CryptSha1 (C linkage): SHA1 message digest as defined in RFC 3174 (used by ProtoSSL).

#ifndef CRYPTSHA1_H
#define CRYPTSHA1_H

#if defined _MSC_VER
    #pragma once
#endif

/*** Defines **********************************************************************************/

#define CRYPTSHA1_HASHSIZE (160/8)  //!< length of SHA1 hash

/*** Type Definitions *************************************************************************/

/// SHA1 state (92 bytes; all fields are private).
typedef struct CryptSha1T
{
    unsigned int uCount;            //!< total length of hash data in bytes
    unsigned int uPartialCount;     //!< # bytes in the strData
    unsigned int H[5];              //!< message digest
    unsigned char strData[64];      //!< partial data block
} CryptSha1T;

/*** Functions ********************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

void CryptSha1Init(CryptSha1T *pSha1);

void CryptSha1Update(CryptSha1T *pSha1, const unsigned char *pInput, unsigned int uInputLen);

void CryptSha1Final(CryptSha1T *pSha1, void *pBuffer, unsigned int uLength);

#ifdef __cplusplus
}
#endif

#endif // CRYPTSHA1_H
