// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CryptMD5: the MD5 message digest algorithm of RFC 1321 (based on the RFC, not on its
/// sample code). Limited to hashing no more than 2^32 bytes, after which its results would be
/// incompatible with a fully compliant implementation.

#include "cryptmd5.h"

#include <string.h>

/*** Defines **********************************************************************************/

// the core transformations (ff/gg slightly optimized)
#define FF(x, y, z) (z ^ ((y ^ z) & x))
#define GG(x, y, z) (y ^ ((x ^ y) & z))
#define HH(x, y, z) (x ^ y ^ z)
#define II(x, y, z) (y ^ (x | ~z))

// accumulate the result of the transformation
#define ACC(r, t1, t2, t3, s, x) \
    r += (t1); r += (t2); r+= (t3); r = (r<<s) | (r>>(32-s)); r += x;

/*** Variables ********************************************************************************/

//! digits of the string form of the digest
static char *_MD5_HexChars = "0123456789abcdef";

/*** Private Functions ************************************************************************/

/**
  \brief Incorporate a 512 bit data block into the current context.
  \param pContext  Target MD5 context.
  \param pBlock    Data block (64 bytes).
*/
// 0x83216580
static void _CryptMD5Transform(CryptMD5T *pContext, const unsigned char *pBlock)
{
    register unsigned int a;
    register unsigned int b;
    register unsigned int c;
    register unsigned int d;
    unsigned int uData[16];
    // not really volatile, but keeps gcc optimizer from
    // going crazy and creating really slow code
    volatile unsigned int *pVector = (unsigned int *)pBlock;

    // this is not actually required on a little-endian
    // machine like intel, but gcc screws up the code so
    // badly without it that its faster with this
    // unneeded reordering code than without it.
    if (1)
    {
        // convert the incoming data stream to little endian
        pBlock += 64;
        pVector = uData+16;
        while (pVector != uData)
        {
            // go from end to start since data is in little endian
            // (this is the most efficient method to grab the data)
            b = *--pBlock;
            b = (b << 8) + *--pBlock;
            b = (b << 8) + *--pBlock;
            b = (b << 8) + *--pBlock;
            *--pVector = b;
        }
    }

    // load the register values
    a = pContext->uRegs[0];
    b = pContext->uRegs[1];
    c = pContext->uRegs[2];
    d = pContext->uRegs[3];

    // this magic comes from the rfc
    ACC(a, FF(b, c, d), pVector[ 0],0xd76aa478,  7, b);
    ACC(d, FF(a, b, c), pVector[ 1],0xe8c7b756, 12, a);
    ACC(c, FF(d, a, b), pVector[ 2],0x242070db, 17, d);
    ACC(b, FF(c, d, a), pVector[ 3],0xc1bdceee, 22, c);
    ACC(a, FF(b, c, d), pVector[ 4],0xf57c0faf,  7, b);
    ACC(d, FF(a, b, c), pVector[ 5],0x4787c62a, 12, a);
    ACC(c, FF(d, a, b), pVector[ 6],0xa8304613, 17, d);
    ACC(b, FF(c, d, a), pVector[ 7],0xfd469501, 22, c);
    ACC(a, FF(b, c, d), pVector[ 8],0x698098d8,  7, b);
    ACC(d, FF(a, b, c), pVector[ 9],0x8b44f7af, 12, a);
    ACC(c, FF(d, a, b), pVector[10],0xffff5bb1, 17, d);
    ACC(b, FF(c, d, a), pVector[11],0x895cd7be, 22, c);
    ACC(a, FF(b, c, d), pVector[12],0x6b901122,  7, b);
    ACC(d, FF(a, b, c), pVector[13],0xfd987193, 12, a);
    ACC(c, FF(d, a, b), pVector[14],0xa679438e, 17, d);
    ACC(b, FF(c, d, a), pVector[15],0x49b40821, 22, c);

    ACC(a, GG(b, c, d), pVector[ 1],0xf61e2562,  5, b);
    ACC(d, GG(a, b, c), pVector[ 6],0xc040b340,  9, a);
    ACC(c, GG(d, a, b), pVector[11],0x265e5a51, 14, d);
    ACC(b, GG(c, d, a), pVector[ 0],0xe9b6c7aa, 20, c);
    ACC(a, GG(b, c, d), pVector[ 5],0xd62f105d,  5, b);
    ACC(d, GG(a, b, c), pVector[10],0x02441453,  9, a);
    ACC(c, GG(d, a, b), pVector[15],0xd8a1e681, 14, d);
    ACC(b, GG(c, d, a), pVector[ 4],0xe7d3fbc8, 20, c);
    ACC(a, GG(b, c, d), pVector[ 9],0x21e1cde6,  5, b);
    ACC(d, GG(a, b, c), pVector[14],0xc33707d6,  9, a);
    ACC(c, GG(d, a, b), pVector[ 3],0xf4d50d87, 14, d);
    ACC(b, GG(c, d, a), pVector[ 8],0x455a14ed, 20, c);
    ACC(a, GG(b, c, d), pVector[13],0xa9e3e905,  5, b);
    ACC(d, GG(a, b, c), pVector[ 2],0xfcefa3f8,  9, a);
    ACC(c, GG(d, a, b), pVector[ 7],0x676f02d9, 14, d);
    ACC(b, GG(c, d, a), pVector[12],0x8d2a4c8a, 20, c);

    ACC(a, HH(b, c, d), pVector[ 5],0xfffa3942,  4, b);
    ACC(d, HH(a, b, c), pVector[ 8],0x8771f681, 11, a);
    ACC(c, HH(d, a, b), pVector[11],0x6d9d6122, 16, d);
    ACC(b, HH(c, d, a), pVector[14],0xfde5380c, 23, c);
    ACC(a, HH(b, c, d), pVector[ 1],0xa4beea44,  4, b);
    ACC(d, HH(a, b, c), pVector[ 4],0x4bdecfa9, 11, a);
    ACC(c, HH(d, a, b), pVector[ 7],0xf6bb4b60, 16, d);
    ACC(b, HH(c, d, a), pVector[10],0xbebfbc70, 23, c);
    ACC(a, HH(b, c, d), pVector[13],0x289b7ec6,  4, b);
    ACC(d, HH(a, b, c), pVector[ 0],0xeaa127fa, 11, a);
    ACC(c, HH(d, a, b), pVector[ 3],0xd4ef3085, 16, d);
    ACC(b, HH(c, d, a), pVector[ 6],0x04881d05, 23, c);
    ACC(a, HH(b, c, d), pVector[ 9],0xd9d4d039,  4, b);
    ACC(d, HH(a, b, c), pVector[12],0xe6db99e5, 11, a);
    ACC(c, HH(d, a, b), pVector[15],0x1fa27cf8, 16, d);
    ACC(b, HH(c, d, a), pVector[ 2],0xc4ac5665, 23, c);

    ACC(a, II(b, c, d), pVector[ 0],0xf4292244,  6, b);
    ACC(d, II(a, b, c), pVector[ 7],0x432aff97, 10, a);
    ACC(c, II(d, a, b), pVector[14],0xab9423a7, 15, d);
    ACC(b, II(c, d, a), pVector[ 5],0xfc93a039, 21, c);
    ACC(a, II(b, c, d), pVector[12],0x655b59c3,  6, b);
    ACC(d, II(a, b, c), pVector[ 3],0x8f0ccc92, 10, a);
    ACC(c, II(d, a, b), pVector[10],0xffeff47d, 15, d);
    ACC(b, II(c, d, a), pVector[ 1],0x85845dd1, 21, c);
    ACC(a, II(b, c, d), pVector[ 8],0x6fa87e4f,  6, b);
    ACC(d, II(a, b, c), pVector[15],0xfe2ce6e0, 10, a);
    ACC(c, II(d, a, b), pVector[ 6],0xa3014314, 15, d);
    ACC(b, II(c, d, a), pVector[13],0x4e0811a1, 21, c);
    ACC(a, II(b, c, d), pVector[ 4],0xf7537e82,  6, b);
    ACC(d, II(a, b, c), pVector[11],0xbd3af235, 10, a);
    ACC(c, II(d, a, b), pVector[ 2],0x2ad7d2bb, 15, d);
    ACC(b, II(c, d, a), pVector[ 9],0xeb86d391, 21, c);

    // update the registers
    pContext->uRegs[0] += a;
    pContext->uRegs[1] += b;
    pContext->uRegs[2] += c;
    pContext->uRegs[3] += d;
}

/*** Public Functions *************************************************************************/

/**
  \brief Init the MD5 context.
  \param pContext  Target MD5 context.
*/
// 0x83216390
void CryptMD5Init(CryptMD5T *pContext)
{
    // reset the byte count
    pContext->uCount = 0;

    // init as per RFC1321
    pContext->uRegs[0] = 0x67452301;  // word A
    pContext->uRegs[1] = 0xefcdab89;  // word B
    pContext->uRegs[2] = 0x98badcfe;  // word C
    pContext->uRegs[3] = 0x10325476;  // word D
}

/**
  \brief Add data to the MD5 context (hash the data).
  \param pContext  Target MD5 context.
  \param _pBuffer  Input data to hash.
  \param iLength   Length of the data (negative: _pBuffer is a zero-terminated string).
*/
// 0x83216400
void CryptMD5Update(CryptMD5T *pContext, const void *_pBuffer, int iLength)
{
    int uAdd;
    unsigned int uCount;
    const unsigned char *pBuffer = (const unsigned char *)_pBuffer;

    // allow easy string access
    if (iLength < 0)
    {
        for (iLength = 0; pBuffer[iLength] != 0; ++iLength)
            ;
    }

    // get index into block buffer
    uCount = pContext->uCount&63;
    pContext->uCount += iLength;

    // see if we need to append to existing data
    if (uCount > 0)
    {
        // figure out number to fill block
        uAdd = 64-uCount;

        // if less than a full block
        if (iLength < uAdd)
        {
            memcpy(pContext->strData+uCount, pBuffer, iLength);
            return;
        }

        // finish off the block and transform
        memcpy(pContext->strData+uCount, pBuffer, uAdd);
        pBuffer += uAdd;
        iLength -= uAdd;
        _CryptMD5Transform(pContext, pContext->strData);
    }

    // do 64 byte blocks of data
    while (iLength >= 64)
    {
        _CryptMD5Transform(pContext, pBuffer);
        pBuffer += 64;
        iLength -= 64;
    }

    // store leftover data
    if (iLength > 0)
    {
        memcpy(pContext->strData, pBuffer, iLength);
    }
}

/**
  \brief Convert the MD5 state into its final output form: the digest bytes, or as a string of hex
         digits when the output buffer can hold it.
  \param pContext  The MD5 state.
  \param _pBuffer  The digest output.
  \param iLength   Length of the output buffer: MD5_STRING_OUT (33) or more for the zero-terminated
                   hex string, else up to MD5_BINARY_OUT (16) bytes of binary digest.
*/
// 0x83218470
void CryptMD5Final(CryptMD5T *pContext, void *_pBuffer, int iLength)
{
    int uIndex;
    unsigned int uZero;
    unsigned int *pZero;
    unsigned int uData = 0;
    unsigned char *pBuffer = (unsigned char *)_pBuffer;

    // add ending marker
    uIndex = pContext->uCount & 63;
    pContext->strData[uIndex++] = 0x80;

    // transform block if no room for length data
    if (uIndex > 56)
    {
        // zero rest of the buffer
        // (we have 8 extra bytes so this can run over)
        pContext->strData[uIndex+0] = 0;
        pContext->strData[uIndex+1] = 0;
        pContext->strData[uIndex+2] = 0;
        pContext->strData[uIndex+3] = 0;
        pContext->strData[uIndex+4] = 0;
        pContext->strData[uIndex+5] = 0;
        pContext->strData[uIndex+6] = 0;
        pContext->strData[uIndex+7] = 0;
        // transform the block
        _CryptMD5Transform(pContext, pContext->strData);
        uIndex = 0;
    }

    // force zero to next int
    pContext->strData[uIndex+0] = 0;
    pContext->strData[uIndex+1] = 0;
    pContext->strData[uIndex+2] = 0;
    // zero to end of block
    uZero = (uIndex+3)>>2;
    pZero = ((unsigned int *)pContext->strData)+uZero;
    do
    {
        *pZero++ = 0;
    }
    while (++uZero < 64/4);

    // setup length mask
    pContext->strData[56] = (unsigned char)(pContext->uCount<<3);
    pContext->strData[57] = (unsigned char)(pContext->uCount>>5);
    pContext->strData[58] = (unsigned char)(pContext->uCount>>13);
    pContext->strData[59] = (unsigned char)(pContext->uCount>>21);
    pContext->strData[60] = (unsigned char)(pContext->uCount>>29);
    // final transformation
    _CryptMD5Transform(pContext, pContext->strData);

    // extract data from buffer and save
    for (uIndex = 0; uIndex < 16; ++uIndex)
    {
        // see if we need to fetch a byte
        if ((uIndex & 3) == 0)
        {
            uData = pContext->uRegs[uIndex>>2];
        }
        // store the byte
        if (iLength >= MD5_STRING_OUT)
        {
            *pBuffer++ = _MD5_HexChars[(uData>>4)&15];
            *pBuffer++ = _MD5_HexChars[(uData>>0)&15];
        }
        else if (uIndex < iLength)
        {
            *pBuffer++ = (unsigned char)uData;
        }
        // shift down the data
        uData >>= 8;
    }

    // add final terminator if needed
    if (iLength >= MD5_STRING_OUT)
    {
        *pBuffer = 0;
    }
}
