// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CryptRSA (C linkage): EA's from-scratch 1024-bit RSA public key encryption (used by ProtoSSL
/// for the premaster secret and certificate signatures).

#ifndef CRYPTRSA_H
#define CRYPTRSA_H

#if defined _MSC_VER
    #pragma once
#endif

/*** Type Definitions *************************************************************************/

/// Random number state of the RSA module (8 bytes).
typedef struct CryptRSARandomT
{
    unsigned int u0;
    unsigned int u1;
} CryptRSARandomT;

/// RSA state (1304 bytes): the input/output block, the key modulus and exponent (sizes and data) and the
/// random number state.
typedef struct CryptRSAT
{
    unsigned char EncryptBlock[1024];
    int iKeyModSize;
    unsigned char KeyModData[129];
    int iKeyExpSize;
    unsigned char KeyExpData[129];
    CryptRSARandomT Random;
} CryptRSAT;

/*** Functions ********************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

void CryptRSAInit(CryptRSAT *pState, const unsigned char *pModulus, int iModSize, const unsigned char *pExponent, int iExpSize);

void CryptRSAInitMaster(CryptRSAT *pState, const unsigned char *pMaster, int iMasterLen);

void CryptRSAInitSignature(CryptRSAT *pState, const unsigned char *pSig, int iSigLen);

void CryptRSAEncrypt(CryptRSAT *pState);

#ifdef __cplusplus
}
#endif

#endif // CRYPTRSA_H
