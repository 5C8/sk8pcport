// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_timemult: sets the time multiplier of a stream.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists ssttmul.cpp; Skate 2 dropped the code);
/// It sits between sserver.cpp's and cpuloadbalancer.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Sets the time multiplier of a stream (clamped to kMinTimeMult..kMaxTimeMult): keeps it in the stream's
         play options and applies it to the stream's sound.
  \param strmHandle  The stream.
  \param timemult    The time multiplier (0x1000 = unity).
  \return            0, or kSndErrorParam for a stream that does not exist.
*/
// 0x83188EF0
int SNDSTRM_timemult(int strmHandle, int timemult)
{
    if (timemult > kMaxTimeMult)
        timemult = kMaxTimeMult;
    else if (timemult < kMinTimeMult)
        timemult = kMinTimeMult;

    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
        return kSndErrorParam;

    pStream->po.timemult = (unsigned short)timemult;
    SNDCTRL_timemult(pStream->shandle, timemult);
    return kSndErrorNone;
}
