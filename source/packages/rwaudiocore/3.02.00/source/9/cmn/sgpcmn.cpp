// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers shared by the generic player's AIFF and WAVE format drivers: chunk search, chunk header reading and the
/// conversion of AIFF's 80-bit IEEE extended sample rate.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name and
/// findchunk/ConvertFromIeeeExtended come from the Skate 2 PDB (rwaudiocore 4.04.00, source\9\cmn\sgpcmn.cpp);
/// ReadIeeeExtendedHighLow and readchunktype are placed here by emission order (UNPROVEN). Names of statics and
/// locals are reconstructions.

#include <math.h>
#include <string.h>
#include "../../extern/endian.h"
#include "sgp.h"

namespace Snd9 {

/// Positive infinity, the value of an infinite or NaN extended number. A writable static in the binary's .data (not
/// the CRT's HUGE_VAL, which is the _HUGE variable), so it is spelled by its bits.
static union
{
    unsigned int bits[2];
    double value;
} sInfinity = { { 0x7FF00000, 0x00000000 } };

/**
  \brief Searches memory for a chunk by its four-character id.
  \param pMem     Where to start searching (the id may start at any byte).
  \param findid   The chunk id, its four characters packed big-endian ('data' is 0x64617461).
  \param memsize  How many start positions to try.
  \return         The chunk found, or NULL. A 'data' chunk only counts with a non-zero size.
*/
// 0x8312BBB0
char *findchunk(char *pMem, unsigned int findid, int memsize)
{
    char id0 = static_cast<char>(findid >> 24);
    char id1 = static_cast<char>(findid >> 16);
    char id2 = static_cast<char>(findid >> 8);
    char id3 = static_cast<char>(findid);

    for (int count = memsize; count > 0; --count, ++pMem)
    {
        if (pMem[0] == id0 && pMem[1] == id1 && pMem[2] == id2 && pMem[3] == id3)
        {
            // Skip an empty 'data' chunk (a placeholder written before the real one).
            if (id0 != 'd' || id1 != 'a' || id2 != 't' || id3 != 'a' || *reinterpret_cast<unsigned int *>(pMem + 4) > 0)
                return pMem;
        }
    }

    return NULL;
}

// Converts an unsigned 32-bit integer to double through a signed conversion.
#define UnsignedToFloat(u) (((double)((long)((u) - 2147483647L - 1))) + 2147483648.0)

/**
  \brief Converts an 80-bit IEEE extended number (AIFF COMM sample rate) to double: Apple's well-known routine.
  \param bytes  The ten bytes of the number, big-endian.
  \return       Its value; infinity for an infinite or NaN number.
*/
// 0x8312BC68
double ConvertFromIeeeExtended(char *bytes)
{
    double f;
    int expon;
    unsigned long hiMant;
    unsigned long loMant;

    expon = ((bytes[0] & 0x7F) << 8) | (bytes[1] & 0xFF);
    hiMant = ((unsigned long)(bytes[2] & 0xFF) << 24) | ((unsigned long)(bytes[3] & 0xFF) << 16) |
             ((unsigned long)(bytes[4] & 0xFF) << 8) | ((unsigned long)(bytes[5] & 0xFF));
    loMant = ((unsigned long)(bytes[6] & 0xFF) << 24) | ((unsigned long)(bytes[7] & 0xFF) << 16) |
             ((unsigned long)(bytes[8] & 0xFF) << 8) | ((unsigned long)(bytes[9] & 0xFF));

    if (expon == 0 && hiMant == 0 && loMant == 0)
    {
        f = 0;
    }
    else
    {
        if (expon == 0x7FFF)
        {
            // Infinity or NaN.
            f = sInfinity.value;
        }
        else
        {
            expon -= 16383;
            f = ldexp(UnsignedToFloat(hiMant), expon -= 31);
            f += ldexp(UnsignedToFloat(loMant), expon -= 32);
        }
    }

    if (bytes[0] & 0x80)
        return -f;
    else
        return f;
}

/**
  \brief Reads an 80-bit IEEE extended number from possibly unaligned memory as a float.
  \param pMem  The ten bytes of the number, big-endian.
  \return      Its value.
*/
// 0x8312BDA0
float ReadIeeeExtendedHighLow(char *pMem)
{
    char bytes[10];

    for (int i = 0; i < 10; ++i)
        bytes[i] = *pMem++;

    return static_cast<float>(ConvertFromIeeeExtended(bytes));
}

/**
  \brief Copies a RIFF chunk header and returns its size.
  \param pMem    The chunk header in the file.
  \param pChunk  Receives the header.
  \return        The chunk's size (stored little-endian), rounded up to an even byte count (RIFF pads chunks).
*/
// 0x8318F388
int readchunktype(unsigned char *pMem, CHUNK *pChunk)
{
    int size;

    memcpy(pChunk, pMem, sizeof(CHUNK));
    ENDIAN::PutL(size, *reinterpret_cast<int *>(pChunk->size));
    if (size & 1)
        ++size;
    return size;
}

} // namespace Snd9
