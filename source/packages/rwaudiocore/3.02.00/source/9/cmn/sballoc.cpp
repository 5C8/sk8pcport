// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDBANKI_alloc and SNDBANKI_getppatch: a free slot of the bank list, and a bank's patch.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sballoc.cpp; Skate 2 dropped the code);
/// Both sit between sattrdef.cpp's and sclcptch.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief Finds a free slot in the bank list.
  \return  The slot, kSndErrorNoMemory when every slot is used.
*/
// 0x8312A740
int SNDBANKI_alloc()
{
    for (int bank = 0; bank < sndgs.sso.set.maxbanks; ++bank)
    {
        if (!sndgs.banklist[bank].phdr)
            return bank;
    }
    return kSndErrorNoMemory;
}

/**
  \brief A patch of a bank: the patch[] entry holds the patch's offset from the entry itself.
  \param pBank  The bank.
  \param patch  The patch number.
  \return       The patch, NULL when the number is out of range or the bank has no such patch.
*/
// 0x8312A780
TAGGEDPATCH *SNDBANKI_getppatch(BANKVER5 *pBank, int patch)
{
    if (patch >= pBank->numpatches)
        return 0;
    if (!pBank->patch[patch])
        return 0;
    return (TAGGEDPATCH *)((char *)&pBank->patch[patch] + pBank->patch[patch]);
}
