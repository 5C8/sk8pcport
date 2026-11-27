// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CryptStp1: the stream encryption of ProtoAries. One side makes a wallet (send and receive
/// ARC4 keys plus a ticket carrying them, encrypted under the shared secret); the other side opens the
/// ticket with the same shared secret. Encrypted packets end with 8 bytes of their MD5 hash.

#include "cryptarc4.h"
#include "cryptmd5.h"
#include "cryptstp1.h"
#include "platform/platform.h"

#include <string.h>

/*** Defines **********************************************************************************/

#define CRYPTSTP1_HASHSIZE      (8)     //!< bytes of MD5 hash at the end of an encrypted packet
#define CRYPTSTP1_TICKETLIFE    (3600)  //!< maximum ticket age (in the time units of uTime)

/*** Private Functions ************************************************************************/

/**
  \brief Make the key that encrypts a ticket: the shared secret, the ticket's IV, the shared secret.
  \param pShared        Shared secret.
  \param pTicket        Ticket (its plain IV).
  \param pMasterSecret  Key (80 bytes).
  \return               Length of the key.
*/
// 0x83A78E88
static unsigned int _CryptStp1MakeMasterSecret(CryptStp1SharedT *pShared, CryptStp1TicketT *pTicket, char *pMasterSecret)
{
    memcpy(pMasterSecret, pShared->strSecret, sizeof(pShared->strSecret));
    memcpy(pMasterSecret+32, pTicket->Plain.IV, sizeof(pTicket->Plain.IV));
    memcpy(pMasterSecret+48, pShared->strSecret, sizeof(pShared->strSecret));
    return(80);
}

/*** Public Functions *************************************************************************/

/**
  \brief Set the shared secret: the first 32 bytes of the data, or shorter data xored into it
         repeatedly.
  \param pShared    Shared secret.
  \param pData      Secret data.
  \param uDataSize  Length of the data.
*/
// 0x83A78C20
void CryptStp1SetShared(CryptStp1SharedT *pShared, const void *pData, unsigned int uDataSize)
{
    if (uDataSize >= sizeof(pShared->strSecret))
    {
        memcpy(pShared->strSecret, pData, sizeof(pShared->strSecret));
    }
    else
    {
        unsigned int i, j;
        const char *pBytes = (const char *)pData;
        for (i = 0, j = 0; i != uDataSize; i += 1)
        {
            pShared->strSecret[j] ^= pBytes[i];
            j = (j+1) % sizeof(pShared->strSecret);
        }
    }
}

/**
  \brief Make a wallet: the send and receive keys (MD5 hashes of strings made from pRandom) and the
         ticket carrying them with the time, encrypted with ARC4 under the master secret.
  \param pWallet  Wallet to fill in.
  \param pShared  Shared secret.
  \param uTime    Creation time (checked by CryptStp1UseTicket).
  \param pRandom  Random string the keys and the ticket IV are made from.
*/
// 0x83A78D08
void CryptStp1MakeWallet(CryptStp1WalletT *pWallet, CryptStp1SharedT *pShared, unsigned int uTime, const char *pRandom)
{
    CryptMD5T MD5;
    CryptArc4T Arc4;
    char strCrypt[256];
    unsigned int uSize;

    // make the send key
    ds_snzprintf(strCrypt, sizeof(strCrypt), "send-%s-send", pRandom);
    CryptMD5Init(&MD5);
    CryptMD5Update(&MD5, strCrypt, -1);
    CryptMD5Final(&MD5, pWallet->Secret.strSend, sizeof(pWallet->Secret.strSend));

    // make the receive key
    ds_snzprintf(strCrypt, sizeof(strCrypt), "recv-%s-recv", pRandom);
    CryptMD5Init(&MD5);
    CryptMD5Update(&MD5, strCrypt, -1);
    CryptMD5Final(&MD5, pWallet->Secret.strRecv, sizeof(pWallet->Secret.strRecv));

    // put the keys and the time in the ticket
    memcpy(&pWallet->Ticket.Encrypted.Secret, &pWallet->Secret, sizeof(pWallet->Ticket.Encrypted.Secret));
    pWallet->Ticket.Encrypted.uTime = uTime;

    // make the ticket IV
    ds_snzprintf(strCrypt, sizeof(strCrypt), "iv-%s-iv", pRandom);
    CryptMD5Init(&MD5);
    CryptMD5Update(&MD5, strCrypt, -1);
    CryptMD5Final(&MD5, pWallet->Ticket.Plain.IV, sizeof(pWallet->Ticket.Plain.IV));

    // encrypt the ticket
    uSize = _CryptStp1MakeMasterSecret(pShared, &pWallet->Ticket, strCrypt);
    CryptArc4Init(&Arc4, (const unsigned char *)strCrypt, uSize, -1);
    CryptArc4Apply(&Arc4, (unsigned char *)&pWallet->Ticket.Encrypted, sizeof(pWallet->Ticket.Encrypted));
}

/**
  \brief Get the keys and the ticket out of a wallet.
  \param pWallet  Wallet.
  \param pSecret  Optional storage for the keys.
  \param pTicket  Optional storage for the ticket.
  \return         1.
*/
// 0x83A78EF8
int CryptStp1OpenWallet(CryptStp1WalletT *pWallet, CryptStp1SecretT *pSecret, CryptStp1TicketT *pTicket)
{
    if (pSecret != NULL)
    {
        memcpy(pSecret, &pWallet->Secret, sizeof(*pSecret));
    }
    if (pTicket != NULL)
    {
        memcpy(pTicket, &pWallet->Ticket, sizeof(*pTicket));
    }
    return(1);
}

/**
  \brief Start encrypting a stream with the wallet's keys (the side that made the wallet).
  \param pStream  Stream state.
  \param pSecret  Keys (NULL: no encryption).
  \return         Nonzero if the stream is encrypted.
*/
// 0x83A78F68
int CryptStp1UseSecret(CryptStp1StreamT *pStream, CryptStp1SecretT *pSecret)
{
    pStream->bEncrypt = 0;
    if (pSecret != NULL)
    {
        pStream->bEncrypt = 1;
        pStream->bDecrypt = 0;
        CryptArc4Init(&pStream->SendArc4, (const unsigned char *)pSecret->strSend, sizeof(pSecret->strSend), -1);
        CryptArc4Init(&pStream->RecvArc4, (const unsigned char *)pSecret->strRecv, sizeof(pSecret->strRecv), -1);
    }
    return(pStream->bEncrypt);
}

/**
  \brief Start encrypting a stream with the keys in a ticket (the side that received the ticket): the
         peer's send key is our receive key and its receive key our send key.
  \param pStream  Stream state.
  \param pTicket  Ticket (NULL: no encryption).
  \param pShared  Shared secret.
  \param uTime    Current time.
  \return         1 if the stream is encrypted, 0 without a ticket, -1 if the ticket is from the
                  future or older than CRYPTSTP1_TICKETLIFE.
*/
// 0x83A79000
int CryptStp1UseTicket(CryptStp1StreamT *pStream, CryptStp1TicketT *pTicket, CryptStp1SharedT *pShared, unsigned int uTime)
{
    CryptArc4T Arc4;
    CryptStp1TicketT Ticket;
    unsigned int uSize;
    char strCrypt[256];

    if (pTicket == NULL)
    {
        pStream->bEncrypt = 0;
        return(0);
    }

    // decrypt a copy of the ticket
    memcpy(&Ticket, pTicket, sizeof(Ticket));
    uSize = _CryptStp1MakeMasterSecret(pShared, &Ticket, strCrypt);
    CryptArc4Init(&Arc4, (const unsigned char *)strCrypt, uSize, -1);
    CryptArc4Apply(&Arc4, (unsigned char *)&Ticket.Encrypted, sizeof(Ticket.Encrypted));

    // check the ticket age
    if ((Ticket.Encrypted.uTime > uTime) || (uTime-Ticket.Encrypted.uTime > CRYPTSTP1_TICKETLIFE))
    {
        return(-1);
    }

    CryptArc4Init(&pStream->RecvArc4, (const unsigned char *)Ticket.Encrypted.Secret.strSend, sizeof(Ticket.Encrypted.Secret.strSend), -1);
    CryptArc4Init(&pStream->SendArc4, (const unsigned char *)Ticket.Encrypted.Secret.strRecv, sizeof(Ticket.Encrypted.Secret.strRecv), -1);
    pStream->bEncrypt = 1;
    pStream->bDecrypt = 0;
    return(1);
}

/**
  \brief Decrypt received data in place (once encrypting); from the first decrypted packet on, the
         received data is expected to carry hashes.
  \param pStream  Stream state.
  \param pData    Data.
  \param iSize    Length of the data.
*/
// 0x83A79148
void CryptStp1DecryptData(CryptStp1StreamT *pStream, char *pData, int iSize)
{
    if (pStream->bEncrypt)
    {
        CryptArc4Apply(&pStream->RecvArc4, (unsigned char *)pData, iSize);
        pStream->bDecrypt = 1;
    }
}

/**
  \brief Check the hash at the end of decrypted data.
  \param pStream  Stream state.
  \param pData    Decrypted data, ending with the hash.
  \param iSize    Length of the data.
  \return         0 if the hash matches (or nothing is decrypted), -1 if the data is too short for a
                  hash, -2 if the hash does not match.
*/
// 0x83A791A0
int CryptStp1DecryptHash(CryptStp1StreamT *pStream, char *pData, int iSize)
{
    CryptMD5T RecvHash;
    unsigned char strHash[16];

    if ((pStream->bEncrypt == 0) || (pStream->bDecrypt == 0))
    {
        return(0);
    }
    if (iSize < CRYPTSTP1_HASHSIZE)
    {
        return(-1);
    }

    // hash the data and compare with the hash it ends with
    CryptMD5Init(&RecvHash);
    CryptMD5Update(&RecvHash, pData, iSize-CRYPTSTP1_HASHSIZE);
    CryptMD5Final(&RecvHash, strHash, sizeof(strHash));
    if (memcmp(pData+iSize-CRYPTSTP1_HASHSIZE, strHash, CRYPTSTP1_HASHSIZE) != 0)
    {
        return(-2);
    }
    return(0);
}

/**
  \brief Size of received data without its hash.
  \param pStream  Stream state.
  \param iSize    Length of the received data.
  \return         The length without the hash (unchanged if nothing is decrypted).
*/
// 0x83A792A0
int CryptStp1DecryptSize(CryptStp1StreamT *pStream, int iSize)
{
    if ((pStream->bEncrypt != 0) && (pStream->bDecrypt != 0) && (iSize >= CRYPTSTP1_HASHSIZE))
    {
        iSize -= CRYPTSTP1_HASHSIZE;
    }
    return(iSize);
}

/**
  \brief Size of data to send with room for its hash.
  \param pStream  Stream state.
  \param iSize    Length of the data.
  \return         The length with the hash (unchanged if not encrypting).
*/
// 0x83A79308
int CryptStp1EncryptSize(CryptStp1StreamT *pStream, int iSize)
{
    if (pStream->bEncrypt != 0)
    {
        iSize += CRYPTSTP1_HASHSIZE;
    }
    return(iSize);
}

/**
  \brief Hash data to send into its last 8 bytes.
  \param pStream  Stream state.
  \param pData    Data, with room for the hash at the end (see CryptStp1EncryptSize).
  \param iSize    Length of the data including the hash.
  \return         0, or -1 if the data is too short for a hash.
*/
// 0x83A79358
int CryptStp1EncryptHash(CryptStp1StreamT *pStream, char *pData, int iSize)
{
    CryptMD5T SendHash;
    int iHash = iSize-CRYPTSTP1_HASHSIZE;

    if (pStream->bEncrypt == 0)
    {
        return(0);
    }
    if (iHash < 0)
    {
        return(-1);
    }

    CryptMD5Init(&SendHash);
    CryptMD5Update(&SendHash, pData, iHash);
    CryptMD5Final(&SendHash, pData+iHash, CRYPTSTP1_HASHSIZE);
    return(0);
}

/**
  \brief Encrypt data to send in place (if encrypting).
  \param pStream  Stream state.
  \param pData    Data.
  \param iSize    Length of the data.
*/
// 0x83A79428
void CryptStp1EncryptData(CryptStp1StreamT *pStream, char *pData, int iSize)
{
    if (pStream->bEncrypt != 0)
    {
        CryptArc4Apply(&pStream->SendArc4, (unsigned char *)pData, iSize);
    }
}

/**
  \brief Whether the stream is encrypted both ways (encrypting, and encrypted data received).
  \param pStream  Stream state.
  \return         Nonzero if so.
*/
// 0x83A79478
int CryptStp1Enabled(CryptStp1StreamT *pStream)
{
    return((pStream->bEncrypt != 0) && (pStream->bDecrypt != 0));
}
