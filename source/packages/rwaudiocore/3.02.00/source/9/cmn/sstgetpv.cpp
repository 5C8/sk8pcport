// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_getprogvol: the programmed volume of a stream.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstgetpv.cpp; Skate 2 dropped the code);
/// It sits between ssine.cpp's and ssysserv.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/**
  \brief The programmed volume of a stream: its sound's, or while it has none the first source channel's.
  \param strmHandle  The stream.
  \return            The volume (0 to 127), kSndErrorParam for a stream that does not exist.
*/
// 0x8312D940
int SNDSTRM_getprogvol(int strmHandle)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
        return kSndErrorParam;

    int vol = SNDCTRL_getprogvol(pStream->shandle);
    if (vol < 0)
        return RoundToInt(pStream->sourceChannelState[0].vol * 127.0f);
    return vol;
}
