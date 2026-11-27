// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDbankinuse: whether any playing sound uses a sound bank.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sbnkuse.cpp; Skate 2 dropped the code);
/// It sits between satospkr.cpp's and sdriver.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief Whether a sound of a bank is still playing (under the sound system's lock).
  \param bank  The bank.
  \return      1 when a voice with a valid handle plays from the bank, 0 when none does, kSndErrorParam for a bank
               that is not loaded (or still locked).
*/
// 0x83179118
int SNDbankinuse(int bank)
{
    int inUse = 0;
    if (bank < 0 || bank >= sndgs.sso.set.maxbanks)
        return kSndErrorParam;

    BANKLIST *pSlot = &sndgs.banklist[bank];
    if (!pSlot->phdr || pSlot->locked)
        return kSndErrorParam;

    rw::audio::core::System::GetInstance()->Lock();
    for (int chan = 0; chan < sndgs.voicestotal; ++chan)
    {
        if (sndgs.chan[chan].bhandle == bank && SNDVOICEI_get(sndgs.chan[chan].handle) >= 0)
        {
            inUse = 1;
            break;
        }
    }
    rw::audio::core::System::GetInstance()->Unlock();
    return inUse;
}
