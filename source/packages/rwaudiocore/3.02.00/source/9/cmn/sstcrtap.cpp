// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_createtap: creates a stream that reads a tap of another rwcore stream.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstcrtap.cpp; Skate 2 dropped the code);
/// It follows sst.cpp's last run after sndplayer1.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Creates a stream that reads a tap (SNDSTRMI_create with fromtap).
  \param pTapStream    The tap.
  \param pOpts         Play options of the stream.
  \param maxrequests   Requests the stream can queue.
  \param maxpackets    Packets its packet player can hold.
  \param pOverhead     The memory (SNDSTRM_overheadtap bytes).
  \param overheadSize  Its size.
  \return              The stream number or an error.
*/
// 0x83194780
int SNDSTRM_createtap(rw::core::filesys::Stream *pTapStream, SNDPLAYOPTS *pOpts, int maxrequests, int maxpackets,
                      void *pOverhead, int overheadSize)
{
    return SNDSTRMI_create(pOpts, maxrequests, maxpackets, pOverhead, overheadSize, pTapStream, 1, 0);
}
