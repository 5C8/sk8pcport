// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_fxlevel: sets a stream's effect (wet) level on one effect bus.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstfxlev.cpp; Skate 2 dropped the code);
/// Its position between sreallocbuf.cpp's and svol.cpp's code fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Sets a stream's effect level on one effect bus: keeps it in the stream's levels and applies it to every
         voice of the stream's sound.
  \param strmHandle  The stream.
  \param bus         The effect bus.
  \param level       The effect level (0 to 127).
  \return            0, or kSndErrorParam for a stream that does not exist.
*/
// 0x83167668
int SNDSTRM_fxlevel(int strmHandle, int bus, int level)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
        return kSndErrorParam;

    pStream->pFxVolume[bus].fxLevel = level * (1.0f / 127.0f);

    int chan = SNDVOICEI_get(pStream->shandle);
    if (chan >= 0)
    {
        for (int channel = 0; channel < pStream->cursf.channels; ++channel)
        {
            sndgs.chan[sndgs.chan[chan].voices[channel]].pFxVolume[bus].fxLevel = pStream->pFxVolume[bus].fxLevel;
        }
        SNDfxlevel(pStream->shandle, bus, level);
    }
    return kSndErrorNone;
}
