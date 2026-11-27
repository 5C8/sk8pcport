// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDbankremove: removes a sound bank (or all of them), stopping its sounds.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sbremove.cpp; Skate 2 dropped the code);
/// It sits between salloc.cpp's and sctrldry.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/// SNDbankremove's bank handle for every bank.
enum
{
    kAllBanks = -1
};

/// Bytes of a patch's type tag ("PT" for a timbre patch, "GSTR" for a generic one, SNDI_patchtohdr); its timbres
/// follow it.
enum
{
    kPatchTagSize = 4
};

/**
  \brief Removes a bank (under the sound system's lock): stops every sound playing from it, tells the user data
         clients about the user data of each of its patches' timbres (kUserDataBankRemoved) and frees its slot.
         The bank's memory belongs to the caller.
  \param bank  The bank, or kAllBanks to remove every bank.
  \return      0, or kSndErrorParam for a bank that is not loaded (or still locked).
*/
// 0x83185E30
int SNDbankremove(int bank)
{
    if (bank == kAllBanks)
    {
        for (int each = 0; each < sndgs.sso.set.maxbanks; ++each)
        {
            SNDbankremove(each);
        }
        return kSndErrorNone;
    }

    if (bank < 0 || bank >= sndgs.sso.set.maxbanks)
        return kSndErrorParam;

    BANKLIST *pSlot = &sndgs.banklist[bank];
    if (!pSlot->phdr || pSlot->locked)
        return kSndErrorParam;

    rw::audio::core::System::GetInstance()->Lock();
    BANKVER5 *pBank = sndgs.banklist[bank].phdr;
    for (int chan = 0; chan < sndgs.voicestotal; ++chan)
    {
        if (sndgs.chan[chan].bhandle == bank)
            SNDstop(sndgs.chan[chan].handle);
    }

    for (int patch = 0; patch < pBank->numpatches; ++patch)
    {
        TAGGEDPATCH *pPatch = SNDBANKI_getppatch(pBank, patch);
        if (pPatch)
        {
            void *pData = (char *)pPatch + kPatchTagSize;
            SNDIPATCHHEADER header;
            int more;
            do
            {
                more = SNDI_parsetimbre(&pData, &header);
                SNDBANKI_userdatacallback(&header, -1, kUserDataBankRemoved);
            } while (more);
        }
    }

    sndgs.banklist[bank].phdr = 0;
    sndgs.banklist[bank].locked = 0;
    rw::audio::core::System::GetInstance()->Unlock();
    return kSndErrorNone;
}
