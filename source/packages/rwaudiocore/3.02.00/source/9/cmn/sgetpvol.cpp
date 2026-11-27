// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDCTRL_getprogvol: the programmed volume of a sound.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sgetpvol.cpp; Skate 2 dropped the code);
/// It sits between sgetdata.cpp's and sgpwave.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief The programmed volume of a sound (without fade, envelope and LFO).
  \param shandle  The sound handle.
  \return         The volume (0 to 127), kSndErrorParam when the handle is not valid.
*/
// 0x8312AD20
int SNDCTRL_getprogvol(int shandle)
{
    int chan = SNDVOICEI_get(shandle);
    if (chan < 0)
        return kSndErrorParam;
    return RoundToInt(sndgs.chan[chan].programmedVol * 127.0f);
}
