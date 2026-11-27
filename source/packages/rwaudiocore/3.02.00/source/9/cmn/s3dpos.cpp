// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND3dpos: sets the azimuth of a playing sound's mono voices.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name is a reconstruction (UNPROVEN): the Snd9 C API files are named for their function (sst3dpos.cpp
/// holds SNDSTRM_setazimuth), and SND3dpos sits right before saemssp.cpp's code, which fits the ALPHA order of the
/// 9\cmn files (no Skate 2 or Skate It file has it). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief Moves every mono voice of a sound and of the other sounds sharing its patch key to an azimuth (on top of
         the voice's built-in azimuth and its channel's offset); voices of multichannel sounds are left alone.
  \param shandle  The sound handle.
  \param azimuth  The azimuth to add.
  \return         The sound's master voice, kSndErrorParam when the handle is not valid.
*/
// 0x83184898
int SND3dpos(int shandle, int azimuth, int)
{
    int chan = SNDVOICEI_get(shandle);
    if (chan >= 0)
    {
        int setchan = -1;
        while (iSNDpatchkey(chan, &setchan))
        {
            CHANPUB *pSet = &sndgs.chan[setchan];
            if (pSet->numchan == 1)
            {
                pSet->azimuth = static_cast<unsigned short>(pSet->azimuthOffsets[0] + pSet->builtinazimuth + azimuth);
                Snd9::Hal::SetPan(setchan);
            }
        }
    }
    return chan;
}
