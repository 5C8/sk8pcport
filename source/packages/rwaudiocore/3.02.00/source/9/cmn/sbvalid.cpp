// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDBANKI_valid: whether a bank handle names a usable bank.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sbvalid.cpp; Skate 2 dropped the code);
/// It sits between sattrdef.cpp's and sclcptch.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief Whether a bank handle names a loaded bank that is not locked.
  \param bank  The bank.
  \return      0, kSndErrorParam for a handle out of range or a free slot, kSndErrorInUse for a locked bank.
*/
// 0x8312A7E0
int SNDBANKI_valid(int bank)
{
    if (bank < 0 || bank >= sndgs.sso.set.maxbanks || !sndgs.banklist[bank].phdr)
        return kSndErrorParam;
    return sndgs.banklist[bank].locked ? kSndErrorInUse : kSndErrorNone;
}
