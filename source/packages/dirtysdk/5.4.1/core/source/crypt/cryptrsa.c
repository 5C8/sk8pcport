// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CryptRSA: RSA public key encryption (and signature decryption) for ProtoSSL. Numbers are
/// big-endian arrays of 16-bit words; the modular exponentiation multiplies by shift-and-add with a
/// modular reduction at every step, with fast paths for the common public exponents 3, 17 and 65537.

#include "cryptrsa.h"
#include "dirtydefs.h"
#include "platform/platform.h"

#include <string.h>

/*** Private Functions ************************************************************************/

/**
  \brief Add two numbers.
  \param pResult  Sum (may be one of the operands).
  \param iWidth   Width of the numbers in words.
  \param pAdd1    First operand.
  \param pAdd2    Second operand.
  \return         The carry out of the most significant word (0 or 1).
*/
// 0x832193B8
static int _Addition(unsigned short *pResult, int iWidth, unsigned short *pAdd1, unsigned short *pAdd2)
{
    unsigned int uAccum;

    // start at the least significant words
    pAdd1 += iWidth;
    pAdd2 += iWidth;
    pResult += iWidth;

    // add the words, carrying in the high half of the accumulator
    for (uAccum = 0; iWidth > 0; --iWidth)
    {
        uAccum += *--pAdd1 + *--pAdd2;
        *--pResult = (unsigned short)uAccum;
        uAccum >>= 16;
    }
    return(uAccum);
}

/**
  \brief Subtract two numbers.
  \param pResult  Difference (may be one of the operands).
  \param iWidth   Width of the numbers in words.
  \param pSub1    Number to subtract from.
  \param pSub2    Number to subtract.
  \return         The borrow out of the most significant word: 1 if pSub2 was greater than pSub1.
*/
// 0x832194C0
static int _Subtract(unsigned short *pResult, int iWidth, unsigned short *pSub1, unsigned short *pSub2)
{
    unsigned int uAccum;

    // start at the least significant words
    pSub1 += iWidth;
    pSub2 += iWidth;
    pResult += iWidth;

    // subtract the words, borrowing through bit 16 of the accumulator
    for (uAccum = 0; iWidth > 0; --iWidth)
    {
        uAccum = *--pSub1 - *--pSub2 - uAccum;
        *--pResult = (unsigned short)uAccum;
        uAccum = (uAccum >> 16) & 1;
    }
    return(uAccum);
}

/**
  \brief Test a bit of a number.
  \param pValue  Number.
  \param iWidth  Width of the number in words.
  \param iBit    Bit to test (0 is the least significant bit).
  \return        Nonzero if the bit is set.
*/
// 0x832195D0
static int _BitTest(unsigned short *pValue, int iWidth, int iBit)
{
    int iStep = 16;
    int iWeight = iBit % iStep;
    int iOffset = (iStep*iWidth - iBit - 1) / iStep;
    unsigned short uResult = pValue[iOffset] & (1 << iWeight);
    return(uResult);
}

/**
  \brief Modular multiplication: pResult = pMul1 * pMul2 mod pMod, by shift and add from the most
         significant bit of pMul1, reducing the accumulator after every step.
  \param pResult  Product (may be one of the operands).
  \param iWidth   Width of the numbers in words (at most 256).
  \param pMul1    First factor.
  \param pMul2    Second factor (less than pMod).
  \param pMod     Modulus.
*/
// 0x83219228
static void _Multiply(unsigned short *pResult, int iWidth, unsigned short *pMul1, unsigned short *pMul2, unsigned short *pMod)
{
    int iCount;
    int iCarry;
    unsigned short Temp1[256];
    unsigned short Temp2[256];
    unsigned short *pCur = Temp1;
    unsigned short *pAlt = Temp2;

    // clear the accumulator
    memset(pCur, 0, iWidth*sizeof(*pCur));

    for (iCount = (iWidth*sizeof(*pMul1)*8)-1; iCount >= 0; --iCount)
    {
        // double the accumulator; reduce it if it reached the modulus (the difference is in pAlt)
        iCarry = _Addition(pCur, iWidth, pCur, pCur);
        if ((_Subtract(pAlt, iWidth, pCur, pMod) == 0) || (iCarry != 0))
        {
            unsigned short *pSwap = pCur;
            pCur = pAlt;
            pAlt = pSwap;
        }

        // add the multiplicand for a set bit, and reduce again
        if (_BitTest(pMul1, iWidth, iCount))
        {
            iCarry = _Addition(pCur, iWidth, pCur, pMul2);
            if ((_Subtract(pAlt, iWidth, pCur, pMod) == 0) || (iCarry != 0))
            {
                unsigned short *pSwap = pCur;
                pCur = pAlt;
                pAlt = pSwap;
            }
        }
    }

    // return the result
    memcpy(pResult, pCur, iWidth*sizeof(*pCur));
}

/**
  \brief Convert a big-endian byte string to words.
  \param pResult  Number (iWidth words).
  \param iWidth   Width of the result in words (negative: the width of the byte string).
  \param pSource  Byte string.
  \param iLength  Length of the byte string.
  \return         Width of the byte string in words.
*/
// 0x832196B8
static int _ToWords(unsigned short *pResult, int iWidth, const unsigned char *pSource, int iLength)
{
    int iFullWordCount = iLength/2;
    int iWordCount = (iLength+1)/2;

    if (iWidth < 0)
    {
        iWidth = iWordCount;
    }

    // zero the extra high words
    for (; iWidth > iWordCount; --iWidth)
    {
        *pResult++ = 0;
    }

    // an odd length starts with a single byte
    if (iFullWordCount != iWordCount)
    {
        *pResult++ = *pSource++;
        --iWidth;
    }

    // convert the rest
    for (; iWidth > 0; --iWidth)
    {
        *pResult++ = (pSource[0] << 8) | pSource[1];
        pSource += 2;
    }
    return(iWordCount);
}

/**
  \brief Convert the low words of a number to a big-endian byte string.
  \param pSource  Number.
  \param iWidth   Width of the number in words.
  \param pResult  Byte string.
  \param iLength  Length of the byte string (even).
*/
// 0x83219818
static void _FromWords(const unsigned short *pSource, int iWidth, unsigned char *pResult, int iLength)
{
    // skip the high words that do not fit
    iLength /= 2;
    pSource += iWidth-iLength;

    for (; iLength > 0; --iLength)
    {
        *pResult++ = (unsigned char)(*pSource >> 8);
        *pResult++ = (unsigned char)*pSource;
        pSource += 1;
    }
}

/**
  \brief Modular exponentiation: pResult = pPowerof ^ pExponent mod pModulus (byte strings).
  \param pResult    Result (iModSize bytes; may be pPowerof).
  \param pPowerof   Base (iModSize bytes).
  \param pModulus   Modulus.
  \param iModSize   Length of the modulus.
  \param pExponent  Exponent (at most 4 bytes).
  \param iExpSize   Length of the exponent.
*/
// 0x83218E28
static void _Exponentiate(unsigned char *pResult, unsigned char *pPowerof, const unsigned char *pModulus, int iModSize, const unsigned char *pExponent, int iExpSize)
{
    int iIndex;
    int iWidth;
    unsigned int uExponent;
    unsigned short Modulus[256];
    unsigned short Powerof[256];
    unsigned short Accumul[256];

    // convert the modulus and the base to words
    iWidth = _ToWords(Modulus, -1, pModulus, iModSize);
    _ToWords(Powerof, -1, pPowerof, iModSize);

    // get the exponent
    uExponent = 0;
    for (iIndex = 0; iIndex < iExpSize; ++iIndex)
    {
        uExponent = (uExponent << 8) | pExponent[iIndex];
    }

    if (uExponent == 3)
    {
        // x^3: square, multiply
        _Multiply(Accumul, iWidth, Powerof, Powerof, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Powerof, Modulus);
    }
    else if (uExponent == 17)
    {
        // x^17: square four times, multiply
        _Multiply(Accumul, iWidth, Powerof, Powerof, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Powerof, Modulus);
    }
    else if (uExponent == 65537)
    {
        // x^65537: square sixteen times, multiply
        _Multiply(Accumul, iWidth, Powerof, Powerof, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Accumul, Modulus);
        _Multiply(Accumul, iWidth, Accumul, Powerof, Modulus);
    }
    else
    {
        NetPrintfCode("cryptrsa: warning; executing general case code, which is likely to be slow\n");

        // square and multiply from the low exponent bit, starting with one
        memset(Accumul, 0, sizeof(Accumul));
        Accumul[iWidth-1] = 1;
        for (; uExponent != 0; uExponent >>= 1)
        {
            if (uExponent & 1)
            {
                _Multiply(Accumul, iWidth, Accumul, Powerof, Modulus);
            }
            _Multiply(Powerof, iWidth, Powerof, Powerof, Modulus);
        }
    }

    // convert the result back to bytes
    _FromWords(Accumul, iWidth, pResult, iModSize);
}

/*** Public Functions *************************************************************************/

/**
  \brief Init the RSA state with the public key.
  \param pState     Module state.
  \param pModulus   Key modulus.
  \param iModSize   Length of the modulus.
  \param pExponent  Key exponent.
  \param iExpSize   Length of the exponent.
*/
// 0x83218BA0
void CryptRSAInit(CryptRSAT *pState, const unsigned char *pModulus, int iModSize, const unsigned char *pExponent, int iExpSize)
{
    pState->iKeyModSize = iModSize;
    pState->iKeyExpSize = iExpSize;
    memcpy(pState->KeyModData, pModulus, iModSize);
    memcpy(pState->KeyExpData, pExponent, iExpSize);
}

/**
  \brief Set up the master shared secret for encryption: a PKCS #1 type 2 block (zero, 2, nonzero random
         padding, zero, the secret) as long as the key modulus.
  \param pState      Module state.
  \param pMaster     The master shared secret to encrypt.
  \param iMasterLen  The length of the master shared secret.
*/
// 0x83218C10
void CryptRSAInitMaster(CryptRSAT *pState, const unsigned char *pMaster, int iMasterLen)
{
    int iIndex;
    unsigned int uRandom = NetTick();

    // seed the block from the bits of the tick
    for (iIndex = 0; iIndex < pState->iKeyModSize; iIndex++)
    {
        pState->EncryptBlock[iIndex] = (uRandom & (1 << (iIndex & 31))) != 0;
    }
    // stir in a simple Knuth RNG; the padding bytes must be nonzero
    for (iIndex = 0; iIndex < pState->iKeyModSize; iIndex++)
    {
        do
        {
            uRandom = (uRandom * 69069) + 69069;
            pState->EncryptBlock[iIndex] ^= (char)uRandom;
        }
        while (pState->EncryptBlock[iIndex] == 0);
    }

    // set PKCS public key signature
    pState->EncryptBlock[0] = 0;        // zero pad
    pState->EncryptBlock[1] = 2;        // public key is type 2
    // add data to encrypt block
    iIndex = pState->iKeyModSize - iMasterLen;
    pState->EncryptBlock[iIndex-1] = 0; // zero byte prior to data
    memcpy(pState->EncryptBlock+iIndex, pMaster, iMasterLen);
}

/**
  \brief Set up the encrypted signature for decryption.
  \param pState   Module state.
  \param pSig     The encrypted signature.
  \param iSigLen  The length of the encrypted signature.
*/
// 0x83218DA0
void CryptRSAInitSignature(CryptRSAT *pState, const unsigned char *pSig, int iSigLen)
{
    memcpy(pState->EncryptBlock, pSig, iSigLen);
}

/**
  \brief Encrypt (or decrypt) the block in place with the key: EncryptBlock = EncryptBlock ^ exponent
         mod modulus.
  \param pState  Module state.
*/
// 0x83218DD8
void CryptRSAEncrypt(CryptRSAT *pState)
{
    _Exponentiate(pState->EncryptBlock, pState->EncryptBlock, pState->KeyModData, pState->iKeyModSize, pState->KeyExpData, pState->iKeyExpSize);
}
