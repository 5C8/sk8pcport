// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 banks: SNDBANK_play, which plays a patch of a bank.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sbplay.cpp; UNPROVEN for
/// 3.02.00), its position (after sbadd.cpp's SNDbankadd) checked against the bulk unit's alphabetical emission
/// order (strip96). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Plays a patch of a bank with the given play options (their time multiplier clamped first).
  \param bank   The bank.
  \param patch  The patch number.
  \param pOpts  The play options.
  \return       The sound handle (SNDBANKI_playpatch), kSndErrorParam for a bank that is not loaded (or still locked)
                or a patch number out of range.
*/
// 0x8318E250
int SNDBANK_play(int bank, int patch, SNDPLAYOPTS *pOpts)
{
    SNDI_checkplayopts(pOpts);
    if (bank < 0 || bank >= sndgs.sso.set.maxbanks)
        return kSndErrorParam;

    BANKLIST *pSlot = &sndgs.banklist[bank];
    if (!pSlot->phdr || pSlot->locked || patch < 0 || patch >= pSlot->phdr->numpatches)
        return kSndErrorParam;

    // The patch[] entry holds the patch's offset from the entry itself (0 = no patch); the range is checked above.
    BANKVER5 *pBank = pSlot->phdr;
    TAGGEDPATCH *pPatch;
    if (!pBank->patch[patch])
        pPatch = 0;
    else
        pPatch = (TAGGEDPATCH *)((char *)&pBank->patch[patch] + pBank->patch[patch]);
    return SNDBANKI_playpatch(pBank, pPatch, bank, patch, pOpts);
}
