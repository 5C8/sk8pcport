// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CryptArc4: a from-scratch ARC4 implementation (output compatible with the RC4 stream
/// cipher); the key setup can be repeated for slightly improved security (not RC4 compatible).

#include "cryptarc4.h"

/*** Public Functions *************************************************************************/

/**
  \brief Initialize the state for ARC4 encryption/decryption.
  \param pState   Module state.
  \param pKeyBuf  Crypt key.
  \param iKeyLen  Length of the crypt key (sixteen for RC4-128).
  \param iIter    Number of key setup passes (1=RC4 compatible, larger for slightly improved security).
*/
// 0x832187D0
void CryptArc4Init(CryptArc4T *pState, const unsigned char *pKeyBuf, int iKeyLen, int iIter)
{
    unsigned int uWalk;
    unsigned char uSwap;
    unsigned char uTemp0;
    unsigned char uTemp1;

    // clamp iteration count
    if (iIter < 1)
    {
        iIter = 1;
    }

    // reset the permutators
    pState->walk = 0;
    pState->swap = 0;

    // init the state array
    for (uWalk = 0; uWalk < 256; ++uWalk)
    {
        pState->state[uWalk] = (unsigned char)uWalk;
    }

    // only do setup if key is valid
    if (iKeyLen > 0)
    {
        // mixup the state table, once per iteration
        for (uSwap = 0; iIter > 0; --iIter)
        {
            for (uWalk = 0; uWalk < 256; ++uWalk)
            {
                // determine the swap point
                uSwap += pState->state[uWalk] + pKeyBuf[uWalk % iKeyLen];

                // swap the entries
                uTemp0 = pState->state[uWalk];
                uTemp1 = pState->state[uSwap];
                pState->state[uWalk] = uTemp1;
                pState->state[uSwap] = uTemp0;
            }
        }
    }
}

/**
  \brief Apply the cipher to the data. Uses reversible XOR, so calling twice undoes the encryption
         (assuming the key state has been reset).
  \param pState   Module state.
  \param pBuffer  Buffer to encrypt/decrypt.
  \param iLength  Length of the buffer.
*/
// 0x83218950
void CryptArc4Apply(CryptArc4T *pState, unsigned char *pBuffer, int iLength)
{
    unsigned int uTemp0;
    unsigned int uTemp1;
    unsigned int uWalk = pState->walk;
    unsigned int uSwap = pState->swap;

    // do each data byte
    for (; iLength > 0; --iLength)
    {
        // determine the swap points
        uWalk = (uWalk+1)&255;
        uSwap = (uSwap+pState->state[uWalk])&255;

        // swap the state entries
        uTemp0 = pState->state[uWalk];
        uTemp1 = pState->state[uSwap];
        pState->state[uWalk] = uTemp1;
        pState->state[uSwap] = uTemp0;

        // apply the cypher
        *pBuffer++ ^= pState->state[(uTemp0+uTemp1)&255];
    }

    // update the state
    pState->walk = uWalk;
    pState->swap = uSwap;
}

/**
  \brief Advance the cipher state by iLength bytes (as if that much data had been ciphered).
  \param pState   Module state.
  \param iLength  Length to advance.
*/
// 0x83218A98
void CryptArc4Advance(CryptArc4T *pState, int iLength)
{
    unsigned int uTemp0;
    unsigned int uTemp1;
    unsigned int uWalk = pState->walk;
    unsigned int uSwap = pState->swap;

    // do each data byte
    for (; iLength > 0; --iLength)
    {
        // determine the swap points
        uWalk = (uWalk+1)&255;
        uSwap = (uSwap+pState->state[uWalk])&255;

        // swap the state entries
        uTemp0 = pState->state[uWalk];
        uTemp1 = pState->state[uSwap];
        pState->state[uWalk] = uTemp1;
        pState->state[uSwap] = uTemp0;
    }

    // update the state
    pState->walk = uWalk;
    pState->swap = uSwap;
}
