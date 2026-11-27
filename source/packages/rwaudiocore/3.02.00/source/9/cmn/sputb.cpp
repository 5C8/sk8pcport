// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 data writing: SNDI_putb, which writes a big-endian integer of 1 to 4 bytes.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sputb.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Names of parameters and
/// locals are reconstructions.

#include "sndcmn.h"

/**
  \brief Writes the low bytes of a value as a big-endian integer (the counterpart of SNDI_getb).
  \param pdst   Where to write.
  \param value  The value.
  \param bytes  The size of the integer in bytes (1 to 4).
*/
// 0x8312D260
void SNDI_putb(void *pdst, unsigned int value, int bytes)
{
    unsigned char *pDst = static_cast<unsigned char *>(pdst);
    // Move the bytes to write to the top of the word, then write them from the top down.
    value <<= 8 * (4 - bytes);
    while (bytes != 0)
    {
        --bytes;
        *pDst++ = static_cast<unsigned char>(value >> 24);
        value <<= 8;
    }
}
