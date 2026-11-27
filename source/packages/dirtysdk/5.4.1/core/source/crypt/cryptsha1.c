// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CryptSha1: SHA1 as defined in RFC 3174 (a straightforward implementation of the algorithm
/// description in sections 3 through 6, not of the C code in section 7).

#include "cryptsha1.h"

#include <string.h>

/*** Defines **********************************************************************************/

// A circular left shift, see RFC 3174 section 3.c
//
// gcc understands the two shift idiom and replaces this
// with single rotate instruction on platforms that have it.
//
#define CRYPTSHA1_rol(n, x) (((x)<<(n))|((x)>>(32-(n))))

/*** Private Functions ************************************************************************/

/**
  \brief Extract the SHA1 hash and copy it to a byte buffer.
  \param pSha1    SHA1 state.
  \param pBuffer  Where to store the hash.
  \param uLength  How many bytes of the hash to extract (at most CRYPTSHA1_HASHSIZE are).
*/
// 0x832162C0
static void _CryptSha1CopyHash(CryptSha1T *pSha1, void *pBuffer, unsigned int uLength)
{
    unsigned char *pOutput = (unsigned char *)pBuffer;
    unsigned int i;

    if (uLength > CRYPTSHA1_HASHSIZE)
    {
        uLength = CRYPTSHA1_HASHSIZE;
    }

    for (i = 0; i != uLength; i += 1)
    {
        pOutput[i] = pSha1->H[(i/4)]>>((3-(i%4))*8);
    }
}

/**
  \brief SHA1 a 64-byte block of data: a literal translation of Method 1 of RFC 3174 section 6.1
         (the variable names match the ones used there).
  \param pSha1  SHA1 state.
  \param M      Start of the 64 bytes to be processed.
*/
// 0x83215AF8
static void _CryptSha1ProcessBlock(CryptSha1T *pSha1, const unsigned char *M)
{
    unsigned int i;
    unsigned int t;
    unsigned A, B, C, D, E;
    unsigned int W[80];

    // RFC 3174 section 6.1.a, divide input into 16 words (big-endian format)
    for (i = 0; i != 16; i += 1)
    {
        W[i] = (M[i*4]<<24)|(M[i*4+1]<<16)|(M[i*4+2]<<8)|M[i*4+3];
    }

    // RFC 3174 section 6.1.b
    for (t = 16; t != 80; t += 1)
    {
        W[t] = CRYPTSHA1_rol(1, W[t-3] ^ W[t-8] ^ W[t-14] ^ W[t-16]);
    }

    // RFC 3174 section 6.1.c
    A = pSha1->H[0];
    B = pSha1->H[1];
    C = pSha1->H[2];
    D = pSha1->H[3];
    E = pSha1->H[4];

    // RFC 3174 section 6.1.d split into 4 groups one for each variation of
    // f as defined in RFC 3174 section 5.
    for (t = 0; t != 20; t += 1)
    {
        unsigned int TEMP = CRYPTSHA1_rol(5, A) + ((B&C)|((~B)&D)) + E + W[t] + 0x5A827999;
        E = D; D = C; C = CRYPTSHA1_rol(30, B); B = A; A = TEMP;
    }
    for (t = 20; t != 40; t += 1)
    {
        unsigned int TEMP = CRYPTSHA1_rol(5, A) + (B^C^D) + E + W[t] + 0x6ED9EBA1;
        E = D; D = C; C = CRYPTSHA1_rol(30, B); B = A; A = TEMP;
    }
    for (t = 40; t != 60; t += 1)
    {
        unsigned int TEMP = CRYPTSHA1_rol(5, A) + ((B&C)|(B&D)|(C&D)) + E + W[t] + 0x8F1BBCDC;
        E = D; D = C; C = CRYPTSHA1_rol(30, B); B = A; A = TEMP;
    }
    for (t = 60; t != 80; t += 1)
    {
        unsigned int TEMP = CRYPTSHA1_rol(5, A) + (B^C^D) + E + W[t] + 0xCA62C1D6;
        E = D; D = C; C = CRYPTSHA1_rol(30, B); B = A; A = TEMP;
    }

    // Section 6.1.e
    pSha1->H[0] += A;
    pSha1->H[1] += B;
    pSha1->H[2] += C;
    pSha1->H[3] += D;
    pSha1->H[4] += E;
}

/*** Public Functions *************************************************************************/

/**
  \brief Init the SHA1 state.
  \param pSha1  SHA1 state.
*/
// 0x832158C0
void CryptSha1Init(CryptSha1T *pSha1)
{
    pSha1->uCount = 0;
    pSha1->uPartialCount = 0;
    // All the constants come from RFC 3174 section 6.1
    pSha1->H[0] = 0x67452301;
    pSha1->H[1] = 0xEFCDAB89;
    pSha1->H[2] = 0x98BADCFE;
    pSha1->H[3] = 0x10325476;
    pSha1->H[4] = 0xC3D2E1F0;
}

/**
  \brief Hash the input and add it to the state.
  \param pSha1      SHA1 state.
  \param pInput     The input.
  \param uInputLen  Length of input in bytes.
*/
// 0x83215948
void CryptSha1Update(CryptSha1T *pSha1, const unsigned char *pInput, unsigned int uInputLen)
{
    if (pSha1->uPartialCount != 0)
    {
        unsigned int uWant = sizeof(pSha1->strData) - pSha1->uPartialCount;
        unsigned int uHave = uWant > uInputLen ? uInputLen : uWant;
        memcpy(&pSha1->strData[pSha1->uPartialCount], pInput, uHave);
        pInput += uHave;
        uInputLen -= uHave;
        if (uHave == uWant)
        {
            _CryptSha1ProcessBlock(pSha1, pSha1->strData);
            pSha1->uCount += sizeof(pSha1->strData);
            pSha1->uPartialCount = 0;
        }
        else
        {
            pSha1->uPartialCount += uHave;
        }
    }

    while (uInputLen >= sizeof(pSha1->strData))
    {
        _CryptSha1ProcessBlock(pSha1, pInput);
        pSha1->uCount += sizeof(pSha1->strData);
        uInputLen -= sizeof(pSha1->strData);
        pInput += sizeof(pSha1->strData);
    }

    if (uInputLen != 0)
    {
        memcpy(&pSha1->strData[pSha1->uPartialCount], pInput, uInputLen);
        pSha1->uPartialCount += uInputLen;
    }
}

/**
  \brief Generate the final hash from the SHA1 state (not idempotent).
  \param pSha1    The SHA1 state.
  \param pBuffer  Where the hash should be written.
  \param uLength  The number of bytes to write, [0..CRYPTSHA1_HASHSIZE] (larger values are silently
                  truncated to CRYPTSHA1_HASHSIZE).
*/
// 0x83216098
void CryptSha1Final(CryptSha1T *pSha1, void *pBuffer, unsigned int uLength)
{
    unsigned int i;
    unsigned char uPad = 0x80;
    unsigned int uSpace = sizeof(pSha1->strData) - pSha1->uPartialCount;

    pSha1->uCount += pSha1->uPartialCount;
    if (uSpace < 9)
    {
        pSha1->strData[pSha1->uPartialCount] = uPad;
        for (i = pSha1->uPartialCount+1; i < sizeof(pSha1->strData); i += 1)
        {
            pSha1->strData[i] = 0x0;
        }
        _CryptSha1ProcessBlock(pSha1, pSha1->strData);
        uPad = 0x0;
        pSha1->uPartialCount = 0;
    }
    pSha1->strData[pSha1->uPartialCount] = uPad;
    for (i = pSha1->uPartialCount+1; i < sizeof(pSha1->strData)-8; i += 1)
    {
        pSha1->strData[i] = 0x0;
    }

    /* Append length in bits, as per RFC 3174 section 4.c except we only
       support a 32-bit byte length / 35-bit bit length.  Uses some
       bit shifting to avoid having to explicitly calculate
       pSha1->uCount*8 which could overflow 32-bits. */
    pSha1->strData[56] = 0;
    pSha1->strData[57] = 0;
    pSha1->strData[58] = 0;
    pSha1->strData[59] = (pSha1->uCount>>(32-3))&0xFF;
    pSha1->strData[60] = (pSha1->uCount>>(24-3))&0xFF;
    pSha1->strData[61] = (pSha1->uCount>>(16-3))&0xFF;
    pSha1->strData[62] = (pSha1->uCount>>(8-3))&0xFF;
    pSha1->strData[63] = (pSha1->uCount<<3)&0xFF;
    _CryptSha1ProcessBlock(pSha1, pSha1->strData);
    _CryptSha1CopyHash(pSha1, pBuffer, uLength);
}
