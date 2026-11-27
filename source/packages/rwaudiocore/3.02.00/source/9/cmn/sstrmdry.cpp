// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_drylevel: sets the dry level of a stream.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstrmdry.cpp; Skate 2 dropped the code);
/// It sits between sserver.cpp's and cpuloadbalancer.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Sets the dry level of a stream: keeps it in the stream's play options and applies it to the stream's sound.
  \param strmHandle  The stream.
  \param value       The dry level.
  \return            0, or kSndErrorParam for a stream that does not exist.
*/
// 0x83188E78
int SNDSTRM_drylevel(int strmHandle, int value)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
        return kSndErrorParam;

    pStream->po.drylevel = (signed char)value;
    SNDCTRL_drylevel(pStream->shandle, value);
    return kSndErrorNone;
}
