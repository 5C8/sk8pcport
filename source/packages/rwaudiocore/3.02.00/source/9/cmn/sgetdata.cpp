// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 data reading: SNDI_getb, which reads a signed big-endian integer of 1 to 4 bytes.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// SNDI_getb is in the Skate 2 sgetdata.cpp (line 7), parameter names from the Skate 2 PDB.

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Reads a big-endian integer and sign-extends it when it has 1 to 3 bytes.
  \param psrc   The data.
  \param bytes  The size of the integer in bytes.
  \return       The value.
*/
// 0x8312ACA0
int SNDI_getb(void *psrc, int bytes)
{
    const unsigned char *pSrc = static_cast<const unsigned char *>(psrc);
    int value = 0;
    int size = bytes;
    for (; bytes != 0; --bytes)
    {
        value = (value << 8) + *pSrc++;
    }

    if (size == 1)
    {
        if (value > 0x7F)
        {
            value -= 0x100;
        }
    }
    else if (size == 2)
    {
        if (value > 0x7FFF)
        {
            value -= 0x10000;
        }
    }
    else if (size == 3)
    {
        if (value > 0x7FFFFF)
        {
            value -= 0x1000000;
        }
    }
    return value;
}
