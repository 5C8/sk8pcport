// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDbankheadercopy: moves a sound bank's header and data to new memory.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sbhdrcpy.cpp; Skate 2 dropped the code);
/// Its position between saemssp.cpp's and sdriver.cpp's code fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include <string.h>
#include "sndcmn.h"

/**
  \brief Moves a bank (header and sample data) to new memory, which the bank list then points at.
  \param pDst  Where the bank goes (at least SNDbankheadersize bytes).
  \param bank  The bank.
  \return      0, or the (negative) size when the bank's sizes are not valid.
*/
// 0x83165CF8
int SNDbankheadercopy(void *pDst, int bank)
{
    int result = kSndErrorNone;
    int size = SNDbankheadersize(bank);
    if (size < 0)
    {
        result = size;
    }
    else
    {
        memmove(pDst, sndgs.banklist[bank].phdr, size);
        sndgs.banklist[bank].phdr = (BANKVER5 *)pDst;
    }
    return result;
}
