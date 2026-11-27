// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 profiling: SNDPROFILE_voices, the number of voices in use.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sprofvoc.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Names of parameters and
/// locals are reconstructions.

#include <string.h>
#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Counts the voices of the main CPU's range (the first sndgs.sso.set.voicesmaincpu) that are in use.
  \return  The count.
*/
// 0x8312D1D8
int SNDPROFILEI_voicesinrange()
{
    int count = 0;
    for (int voice = 0; voice < sndgs.sso.set.voicesmaincpu; ++voice)
    {
        if (sndgs.chan[voice].status != kChanStatusFree)
        {
            ++count;
        }
    }
    return count;
}

/**
  \brief Reports the voice use of the sound system.
  \param pVoices  Receives the voice use.
  \return         The number of voices in use.
*/
// 0x8312D220
int SNDPROFILE_voices(SNDPROFVOICES *pVoices)
{
    memset(pVoices, 0, sizeof(*pVoices));
    pVoices->currentmaincpu = static_cast<unsigned short>(SNDPROFILEI_voicesinrange());
    return pVoices->currentmaincpu;
}
