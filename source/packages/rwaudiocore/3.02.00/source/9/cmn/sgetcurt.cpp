// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDCTRL_getcurtime: the play position of a sound in milliseconds.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sgetcurt.cpp; Skate 2 dropped the code);
/// It sits between sfxlevel.cpp's and sgpaiff.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief The play position of a sound: the current frame of the first voice (of the sound and of the other sounds
         sharing its patch key) that has one, at that voice's sample rate.
  \param shandle  The sound handle.
  \return         The position in milliseconds, kSndErrorParam when the handle is not valid or no voice has a
                  position.
*/
// 0x831663F8
int SNDCTRL_getcurtime(int shandle)
{
    int chan = SNDVOICEI_get(shandle);
    if (chan < 0)
        return kSndErrorParam;

    int setchan = -1;
    while (iSNDpatchkey(chan, &setchan))
    {
        int frame = SNDPLATFORM_getcurframe(setchan);
        if (frame >= 0)
            return RoundToInt(frame * 1000.0f / sndgs.chan[setchan].samplerate);
    }
    return kSndErrorParam;
}
