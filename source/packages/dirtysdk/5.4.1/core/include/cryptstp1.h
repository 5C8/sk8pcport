// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CryptStp1 (C linkage): ticket-based stream encryption. A wallet holds the session's
/// send/receive keys and a ticket that carries them, encrypted with a shared secret, to the other
/// side; streams encrypt with ARC4 and append an 8-byte MD5 hash.

#ifndef CRYPTSTP1_H
#define CRYPTSTP1_H

#if defined _MSC_VER
    #pragma once
#endif

#include "cryptarc4.h"

/// Session keys: the 16-byte send and receive ARC4 keys.
typedef struct CryptStp1SecretT
{
    char strSend[16];
    char strRecv[16];
} CryptStp1SecretT;

/// Shared secret (32 bytes) from which the ticket encryption key is made.
typedef struct CryptStp1SharedT
{
    unsigned char strSecret[32];
} CryptStp1SharedT;

/// Stream state: the encryption/decryption flags and the receive and send ARC4 states (524 bytes).
typedef struct CryptStp1StreamT
{
    int bEncrypt;
    int bDecrypt;
    CryptArc4T RecvArc4;
    CryptArc4T SendArc4;
} CryptStp1StreamT;

/// Ticket (52 bytes): a plain IV, then the session keys and the creation time, encrypted with ARC4
/// under a key made from the shared secret and the IV.
typedef struct CryptStp1TicketT
{
    struct
    {
        char IV[16];
    } Plain;
    struct
    {
        CryptStp1SecretT Secret;
        unsigned int uTime;
    } Encrypted;
} CryptStp1TicketT;

/// Wallet (84 bytes): the session keys and the ticket that carries them.
typedef struct CryptStp1WalletT
{
    CryptStp1SecretT Secret;
    CryptStp1TicketT Ticket;
} CryptStp1WalletT;

#ifdef __cplusplus
extern "C" {
#endif

void CryptStp1SetShared(CryptStp1SharedT *pShared, const void *pData, unsigned int uDataSize);

void CryptStp1MakeWallet(CryptStp1WalletT *pWallet, CryptStp1SharedT *pShared, unsigned int uTime, const char *pRandom);

int CryptStp1OpenWallet(CryptStp1WalletT *pWallet, CryptStp1SecretT *pSecret, CryptStp1TicketT *pTicket);

int CryptStp1UseSecret(CryptStp1StreamT *pStream, CryptStp1SecretT *pSecret);

int CryptStp1UseTicket(CryptStp1StreamT *pStream, CryptStp1TicketT *pTicket, CryptStp1SharedT *pShared, unsigned int uTime);

void CryptStp1DecryptData(CryptStp1StreamT *pStream, char *pData, int iSize);

int CryptStp1DecryptHash(CryptStp1StreamT *pStream, char *pData, int iSize);

int CryptStp1DecryptSize(CryptStp1StreamT *pStream, int iSize);

int CryptStp1EncryptSize(CryptStp1StreamT *pStream, int iSize);

int CryptStp1EncryptHash(CryptStp1StreamT *pStream, char *pData, int iSize);

void CryptStp1EncryptData(CryptStp1StreamT *pStream, char *pData, int iSize);

int CryptStp1Enabled(CryptStp1StreamT *pStream);

#ifdef __cplusplus
}
#endif

#endif // CRYPTSTP1_H
