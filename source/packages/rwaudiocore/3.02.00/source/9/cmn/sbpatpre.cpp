// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDbankpatpresent: whether a sound bank has a given patch.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sbpatpre.cpp; Skate 2 dropped the code);
/// Its position between saemssp.cpp's and sdriver.cpp's code fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief Whether a bank has a patch.
  \param bank   The bank.
  \param patch  The patch number.
  \return       1 when the patch is present, 0 when not, kSndErrorParam for a bank that is not loaded (or still
                locked).
*/
// 0x83165D60
int SNDbankpatpresent(int bank, int patch)
{
    if (bank < 0 || bank >= sndgs.sso.set.maxbanks)
        return kSndErrorParam;

    BANKLIST *pSlot = &sndgs.banklist[bank];
    if (!pSlot->phdr || pSlot->locked)
        return kSndErrorParam;

    return SNDBANKI_getppatch(pSlot->phdr, patch) != 0;
}
