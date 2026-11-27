// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_setpriority: sets the read priority of a stream's rwcore stream.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstsetpr.cpp; Skate 2 dropped the code);
/// It sits between ssine.cpp's and ssysserv.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Sets the read priority of a stream's rwcore stream (Stream::SetPriority).
  \param strmHandle  The stream.
  \param priority    The priority.
  \param level       The priority level.
  \return            0, or kSndErrorParam for a stream that does not exist.
*/
// 0x8312DDF0
int SNDSTRM_setpriority(int strmHandle, int priority, int level)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
        return kSndErrorParam;

    pStream->pRwCoreStream->SetPriority(priority, level);
    return kSndErrorNone;
}
