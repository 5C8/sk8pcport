// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_lowpass: sets the low-pass cut-off of a stream.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstlowp.cpp; Skate 2 dropped the code);
/// It sits between spktplay.cpp's and sstop.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Sets the low-pass cut-off of a stream: keeps it in the stream's play options and applies it to the stream's sound.
  \param strmHandle  The stream.
  \param value       The low-pass cut-off.
  \return            0, or kSndErrorParam for a stream that does not exist.
*/
// 0x8317B278
int SNDSTRM_lowpass(int strmHandle, int value)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
        return kSndErrorParam;

    pStream->po.lowpasscutoff = (unsigned short)value;
    SNDCTRL_lowpass(pStream->shandle, value);
    return kSndErrorNone;
}
