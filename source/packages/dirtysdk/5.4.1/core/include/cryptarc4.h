// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CryptArc4 (C linkage): ARC4 (RC4-compatible) stream cipher: key setup, encryption and
/// decryption (the same operation) and skipping key stream bytes.

#ifndef CRYPTARC4_H
#define CRYPTARC4_H

#if defined _MSC_VER
    #pragma once
#endif

/// ARC4 cipher state: the 256-byte permutation and the two walk indexes (258 bytes; all fields private).
typedef struct CryptArc4T
{
    unsigned char state[256];
    unsigned char walk;
    unsigned char swap;
} CryptArc4T;

#ifdef __cplusplus
extern "C" {
#endif

void CryptArc4Init(CryptArc4T *pState, const unsigned char *pKeyBuf, int iKeyLen, int iIter);

void CryptArc4Apply(CryptArc4T *pState, unsigned char *pBuffer, int iLength);

void CryptArc4Advance(CryptArc4T *pState, int iLength);

#ifdef __cplusplus
}
#endif

#endif // CRYPTARC4_H
