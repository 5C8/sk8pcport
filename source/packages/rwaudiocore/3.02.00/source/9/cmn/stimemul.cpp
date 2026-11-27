// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 sound control: SNDCTRL_timemult, the time multiplier (playback speed) of a sound.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists stimemul.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Names of parameters and
/// locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"

/// Time multiplier range of SNDCTRL_timemult (0x1000 = unity): half to twice the normal speed.
enum
{
    kCtrlMinTimeMult = 0x800,
    kCtrlMaxTimeMult = 0x2000
};

/**
  \brief Sets the time multiplier of a sound on every voice of the sound and of the other sounds sharing its patch
         key.
  \param shandle   The sound handle.
  \param timemult  The time multiplier, 0x1000 = unity; clamped to 0x800..0x2000.
  \return          0.
*/
// 0x8317BB28
int SNDCTRL_timemult(int shandle, int timemult)
{
    if (timemult > kCtrlMaxTimeMult)
    {
        timemult = kCtrlMaxTimeMult;
    }
    else if (timemult < kCtrlMinTimeMult)
    {
        timemult = kCtrlMinTimeMult;
    }

    int chan = SNDVOICEI_get(shandle);
    if (chan >= 0)
    {
        int setchan = -1;
        while (iSNDpatchkey(chan, &setchan))
        {
            sndgs.chan[setchan].timemult = static_cast<unsigned short>(timemult);
            SNDPLATFORM_timemult(setchan, timemult);
        }
    }
    return 0;
}
