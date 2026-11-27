// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 SHA-1: the RFC 3174 reference implementation (sha1.c/sha1.h, compiled as C++) with a hex digest
/// helper and the HMAC-SHA1 (RFC 2104) that signs and verifies the server messages.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions; the SHA-1 functions keep RFC 3174's names, which the binary's symbols
/// show, and its comments).

#include <stdio.h>
#include <string.h>

#include "MassivePlatform.h"

// sha1.h (RFC 3174), with the stdint types spelled as the binary's symbols and code show them (the block index is
// unsigned).
#ifndef _SHA_enum_
#define _SHA_enum_
enum
{
    shaSuccess = 0,
    shaNull,            // Null pointer parameter
    shaInputTooLong,    // input data too long
    shaStateError       // called Input after Result
};
#endif
#define SHA1HashSize 20

/// SHA-1 context (104 bytes): the state of one hash computation.
typedef struct SHA1Context
{
    unsigned int Intermediate_Hash[SHA1HashSize / 4];   // Message Digest

    unsigned int Length_Low;                            // Message length in bits
    unsigned int Length_High;                           // Message length in bits

    unsigned short Message_Block_Index;                 // Index into message block array
    unsigned char Message_Block[64];                    // 512-bit message blocks

    int Computed;                                       // Is the digest computed?
    int Corrupted;                                      // Is the message digest corrupted?
} SHA1Context;

// Define the SHA1 circular left shift macro
#define SHA1CircularShift(bits, word) (((word) << (bits)) | ((word) >> (32 - (bits))))

enum
{
    kHMACBlockSize = 64,        // SHA-1 block size: HMAC key pads
    kHMACInnerPad = 0x36,
    kHMACOuterPad = 0x5C
};

// Hex digest of CalculateSHA1Hash: two digits per byte (each "%02X " write leaves a space the next one overwrites).
signed char sha1string[2 * SHA1HashSize + 1];

void SHA1PadMessage(SHA1Context *);
void SHA1ProcessMessageBlock(SHA1Context *);

/**
  \brief Initializes the context in preparation for computing a new SHA-1 message digest.
  \param context  The context to reset.
  \return         shaSuccess, shaNull without a context.
*/
// 0x834B7DA0
int SHA1Reset(SHA1Context *context)
{
    if (!context)
    {
        return shaNull;
    }

    context->Length_Low = 0;
    context->Length_High = 0;
    context->Message_Block_Index = 0;

    context->Intermediate_Hash[0] = 0x67452301;
    context->Intermediate_Hash[1] = 0xEFCDAB89;
    context->Intermediate_Hash[2] = 0x98BADCFE;
    context->Intermediate_Hash[3] = 0x10325476;
    context->Intermediate_Hash[4] = 0xC3D2E1F0;

    context->Computed = 0;
    context->Corrupted = 0;

    return shaSuccess;
}

/**
  \brief Processes the next 512 bits of the message stored in the Message_Block array. Many of the variable names
         in this code, especially the single character names, were used because those were the names used in the
         publication.
  \param context  The context.
*/
// 0x834B7E10
void SHA1ProcessMessageBlock(SHA1Context *context)
{
    const unsigned int K[] =    // Constants defined in SHA-1
    {
        0x5A827999,
        0x6ED9EBA1,
        0x8F1BBCDC,
        0xCA62C1D6
    };
    int t;                      // Loop counter
    unsigned int temp;          // Temporary word value
    unsigned int W[80];         // Word sequence
    unsigned int A, B, C, D, E; // Word buffers

    // Initialize the first 16 words in the array W
    for (t = 0; t < 16; t++)
    {
        W[t] = context->Message_Block[t * 4] << 24;
        W[t] |= context->Message_Block[t * 4 + 1] << 16;
        W[t] |= context->Message_Block[t * 4 + 2] << 8;
        W[t] |= context->Message_Block[t * 4 + 3];
    }

    for (t = 16; t < 80; t++)
    {
        W[t] = SHA1CircularShift(1, W[t - 3] ^ W[t - 8] ^ W[t - 14] ^ W[t - 16]);
    }

    A = context->Intermediate_Hash[0];
    B = context->Intermediate_Hash[1];
    C = context->Intermediate_Hash[2];
    D = context->Intermediate_Hash[3];
    E = context->Intermediate_Hash[4];

    for (t = 0; t < 20; t++)
    {
        temp = SHA1CircularShift(5, A) + ((B & C) | ((~B) & D)) + E + W[t] + K[0];
        E = D;
        D = C;
        C = SHA1CircularShift(30, B);
        B = A;
        A = temp;
    }

    for (t = 20; t < 40; t++)
    {
        temp = SHA1CircularShift(5, A) + (B ^ C ^ D) + E + W[t] + K[1];
        E = D;
        D = C;
        C = SHA1CircularShift(30, B);
        B = A;
        A = temp;
    }

    for (t = 40; t < 60; t++)
    {
        temp = SHA1CircularShift(5, A) + ((B & C) | (B & D) | (C & D)) + E + W[t] + K[2];
        E = D;
        D = C;
        C = SHA1CircularShift(30, B);
        B = A;
        A = temp;
    }

    for (t = 60; t < 80; t++)
    {
        temp = SHA1CircularShift(5, A) + (B ^ C ^ D) + E + W[t] + K[3];
        E = D;
        D = C;
        C = SHA1CircularShift(30, B);
        B = A;
        A = temp;
    }

    context->Intermediate_Hash[0] += A;
    context->Intermediate_Hash[1] += B;
    context->Intermediate_Hash[2] += C;
    context->Intermediate_Hash[3] += D;
    context->Intermediate_Hash[4] += E;

    context->Message_Block_Index = 0;
}

/**
  \brief Pads the message to the next even multiple of 512 bits: the first padding bit is a 1, the last 64 bits
         hold the length of the original message, the bits between are 0. Processes the last block(s).
  \param context  The context.
*/
// 0x834B8078
void SHA1PadMessage(SHA1Context *context)
{
    // Check to see if the current message block is too small to hold the initial padding bits and length. If so, we
    // will pad the block, process it, and then continue padding into a second block.
    if (context->Message_Block_Index > 55)
    {
        context->Message_Block[context->Message_Block_Index++] = 0x80;
        while (context->Message_Block_Index < 64)
        {
            context->Message_Block[context->Message_Block_Index++] = 0;
        }

        SHA1ProcessMessageBlock(context);

        while (context->Message_Block_Index < 56)
        {
            context->Message_Block[context->Message_Block_Index++] = 0;
        }
    }
    else
    {
        context->Message_Block[context->Message_Block_Index++] = 0x80;
        while (context->Message_Block_Index < 56)
        {
            context->Message_Block[context->Message_Block_Index++] = 0;
        }
    }

    // Store the message length as the last 8 octets
    context->Message_Block[56] = context->Length_High >> 24;
    context->Message_Block[57] = context->Length_High >> 16;
    context->Message_Block[58] = context->Length_High >> 8;
    context->Message_Block[59] = context->Length_High;
    context->Message_Block[60] = context->Length_Low >> 24;
    context->Message_Block[61] = context->Length_Low >> 16;
    context->Message_Block[62] = context->Length_Low >> 8;
    context->Message_Block[63] = context->Length_Low;

    SHA1ProcessMessageBlock(context);
}

/**
  \brief Returns the 160-bit message digest. The first octet of the hash is stored in element 0, the last in
         element 19.
  \param context         The context to use to calculate the SHA-1 hash.
  \param Message_Digest  Where the digest is returned.
  \return                shaSuccess, shaNull or the context's error.
*/
// 0x834B8198
int SHA1Result(SHA1Context *context, unsigned char Message_Digest[SHA1HashSize])
{
    short i;

    if (!context || !Message_Digest)
    {
        return shaNull;
    }

    if (context->Corrupted)
    {
        return context->Corrupted;
    }

    if (!context->Computed)
    {
        SHA1PadMessage(context);
        for (i = 0; i < 64; ++i)
        {
            // message may be sensitive, clear it out
            context->Message_Block[i] = 0;
        }
        context->Length_Low = 0;    // and clear length
        context->Length_High = 0;
        context->Computed = 1;
    }

    for (i = 0; i < SHA1HashSize; ++i)
    {
        Message_Digest[i] = context->Intermediate_Hash[i >> 2] >> 8 * (3 - (i & 0x03));
    }

    return shaSuccess;
}

/**
  \brief Accepts an array of octets as the next portion of the message.
  \param context        The SHA context to update.
  \param message_array  An array of characters representing the next portion of the message.
  \param length         The length of the message in message_array.
  \return               shaSuccess, shaNull, shaStateError after SHA1Result, or the context's error.
*/
// 0x834B8270
int SHA1Input(SHA1Context *context, const unsigned char *message_array, unsigned length)
{
    if (!length)
    {
        return shaSuccess;
    }

    if (!context || !message_array)
    {
        return shaNull;
    }

    if (context->Computed)
    {
        context->Corrupted = shaStateError;
        return shaStateError;
    }

    if (context->Corrupted)
    {
        return context->Corrupted;
    }

    while (length-- && !context->Corrupted)
    {
        context->Message_Block[context->Message_Block_Index++] = (*message_array & 0xFF);

        context->Length_Low += 8;
        if (context->Length_Low == 0)
        {
            context->Length_High++;
            if (context->Length_High == 0)
            {
                // Message is too long
                context->Corrupted = 1;
            }
        }

        if (context->Message_Block_Index == 64)
        {
            SHA1ProcessMessageBlock(context);
        }

        message_array++;
    }

    return shaSuccess;
}

/**
  \brief Computes the SHA-1 hash of a buffer as uppercase hex digits.
  \param pData    The data to hash.
  \param iLength  Length of pData in bytes.
  \return         The hex digits in sha1string (overwritten by the next call), NULL if hashing failed.
*/
// 0x834B8358
const signed char *CalculateSHA1Hash(void *pData, int iLength)
{
    unsigned char digest[SHA1HashSize];
    SHA1Context context;

    if (SHA1Reset(&context) != shaSuccess)
    {
        return NULL;
    }
    if (SHA1Input(&context, (const unsigned char *)pData, iLength) != shaSuccess)
    {
        return NULL;
    }
    if (SHA1Result(&context, digest) != shaSuccess)
    {
        return NULL;
    }

    for (int i = 0; i < SHA1HashSize; i++)
    {
        _snprintf((char *)&sha1string[i * 2], 2 * SHA1HashSize, "%02X ", digest[i]);
    }

    return sha1string;
}

/**
  \brief Computes the HMAC-SHA1 (RFC 2104) of a buffer.
  \param pData       The data.
  \param iLength     Length of pData in bytes.
  \param pKey        The key; a key longer than a block is replaced by its SHA-1 hash.
  \param iKeyLength  Length of pKey in bytes.
  \return            The 20-byte digest in a buffer allocated with InternalMalloc (the caller frees it), NULL if the
                     allocation fails.
*/
// 0x834B8400
const void *CalculateSHA1HMac(unsigned char *pData, int iLength, unsigned char *pKey, int iKeyLength)
{
    unsigned char digest[SHA1HashSize];
    SHA1Context context;
    unsigned char innerPad[kHMACBlockSize + 1];     // key XORd with the inner pad
    unsigned char outerPad[kHMACBlockSize + 1];     // key XORd with the outer pad

    if (iKeyLength > kHMACBlockSize)
    {
        SHA1Reset(&context);
        SHA1Input(&context, pKey, iKeyLength);
        SHA1Result(&context, digest);
        pKey = digest;
        iKeyLength = SHA1HashSize;
    }

    memset(innerPad, 0, sizeof(innerPad));
    memset(outerPad, 0, sizeof(outerPad));
    memcpy(innerPad, pKey, iKeyLength);
    memcpy(outerPad, pKey, iKeyLength);
    for (int i = 0; i < kHMACBlockSize; i++)
    {
        innerPad[i] ^= kHMACInnerPad;
        outerPad[i] ^= kHMACOuterPad;
    }

    // Inner hash: the inner pad, then the data.
    SHA1Reset(&context);
    SHA1Input(&context, innerPad, kHMACBlockSize);
    SHA1Input(&context, pData, iLength);
    SHA1Result(&context, digest);

    // Outer hash: the outer pad, then the inner digest.
    SHA1Reset(&context);
    SHA1Input(&context, outerPad, kHMACBlockSize);
    SHA1Input(&context, digest, SHA1HashSize);
    SHA1Result(&context, digest);

    void *pResult = MassiveAdClient3::InternalMalloc(SHA1HashSize);
    if (pResult == NULL)
    {
        return NULL;
    }

    memcpy(pResult, digest, SHA1HashSize);
    return pResult;
}
