// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDtimeremaining: how long a sound has left to play.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists stimerem.cpp; Skate 2 dropped the code);
/// Its position between sreallocbuf.cpp's and svol.cpp's code fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/// Final pitch (4096 = unity) at or below which a sound counts as stopped: its remaining time is endless.
enum
{
    kMinPlayingPitch = 16
};

/// Remaining time of a sound that does not end by itself (all its voices loop) or has no position.
#define SND_TIMEREMAINING_NONE kSndErrorDataFormat

/// Longest remaining time (a sound at a pitch too low to move).
#define SND_TIMEREMAINING_ENDLESS 0x7FFFFFFF

/**
  \brief The time a sound has left: over every non-looping voice of the sound and of the other sounds sharing its
         patch key, the frames left at the voice's sample rate, final pitch and time multiplier; the longest wins.
  \param shandle  The sound handle.
  \return         The time left in 100ths of a second, kSndErrorDataFormat (-7) when the handle is not valid or no
                  voice ends by itself.
*/
// 0x83167BD8
int SNDtimeremaining(int shandle)
{
    int timeRemaining = SND_TIMEREMAINING_NONE;
    int chan = SNDVOICEI_get(shandle);
    if (chan >= 0)
    {
        int setchan = -1;
        while (iSNDpatchkey(chan, &setchan))
        {
            CHANPUB *pSet = &sndgs.chan[setchan];
            if (pSet->sustainend <= 0)
            {
                int frame = SNDPLATFORM_getcurframe(setchan);
                if (frame >= 0)
                {
                    int remaining;
                    if (pSet->finalpitch > kMinPlayingPitch)
                    {
                        // Frames left in 100ths of a second, then scaled by the pitch and the time multiplier
                        // (both 4096 = unity).
                        remaining = 100 * ((int)pSet->frames - frame) / pSet->samplerate;
                        remaining = (remaining << 12) / pSet->finalpitch;
                        remaining = (remaining << 12) / pSet->timemult;
                    }
                    else
                    {
                        remaining = SND_TIMEREMAINING_ENDLESS;
                    }
                    if (remaining > timeRemaining)
                        timeRemaining = remaining;
                }
            }
        }
    }
    return timeRemaining;
}
