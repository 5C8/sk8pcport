// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDBANK_patchinfo: the sample format, attributes and data of a patch of a sound bank.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sbpatinf.cpp; Skate 2 dropped the code);
/// It sits between satospkr.cpp's and sdriver.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief Reads a patch's sample format, attributes and sample data (under the sound system's lock). The time-stretch
         data SNDI_patchtohdr allocates for the attributes is freed again: the caller gets none.
  \param bank   The bank.
  \param patch  The patch number.
  \param pssf   Receives the sample format.
  \param pssa   Receives the sample attributes.
  \param pssd   Receives the frame count and the channels' samples.
  \return       0, or kSndErrorParam for a bank that is not loaded (or still locked) or a patch it does not have.
*/
// 0x83179268
int SNDBANK_patchinfo(int bank, int patch, SNDSAMPLEFORMAT *pssf, SNDSAMPLEATTR *pssa, SNDSAMPLEDESC *pssd)
{
    if (bank < 0 || bank >= sndgs.sso.set.maxbanks)
        return kSndErrorParam;

    BANKLIST *pSlot = &sndgs.banklist[bank];
    if (!pSlot->phdr || pSlot->locked)
        return kSndErrorParam;

    TAGGEDPATCH *pPatch = SNDBANKI_getppatch(pSlot->phdr, patch);
    if (!pPatch)
        return kSndErrorParam;

    rw::audio::core::System::GetInstance()->Lock();
    SNDI_patchtohdr(sndgs.banklist[bank].phdr, pPatch, pssf, pssa, pssd, 0);
    for (int channel = 0; channel < pssf->channels; ++channel)
    {
        if (pssa->ptsdata[channel])
        {
            SNDMEMI_free(pssa->ptsdata[channel]);
            pssa->ptsdata[channel] = 0;
            pssa->tsdatasize[channel] = 0;
        }
    }
    rw::audio::core::System::GetInstance()->Unlock();
    return kSndErrorNone;
}
