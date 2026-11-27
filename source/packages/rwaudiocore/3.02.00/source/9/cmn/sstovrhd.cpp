// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_overheadtap and SNDSTRM_overhead: the memory a stream needs.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstovrhd.cpp; Skate 2 dropped the code);
/// It sits between ssine.cpp's and ssysserv.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/// Alignment slack SNDSTRMI_create may need for the rwcore stream's buffer.
enum
{
    kStreamBufferAlignSlack = 16
};

/**
  \brief The memory a stream that reads a tap needs: the stream record with its effect levels, the requests and the
         packet player.
  \param maxrequests  Requests the stream can queue.
  \param maxpackets   Packets its packet player can hold.
  \return             Bytes.
*/
// 0x8312DA70
int SNDSTRM_overheadtap(int maxrequests, int maxpackets)
{
    return sizeof(SNDSTREAMCHANNEL) + Snd9::gMaxFxBuses * sizeof(SNDSTREAMFXVOLUME) +
           maxrequests * sizeof(SNDSTREAMREQUEST) + SNDPKTPLAY_overhead(maxpackets);
}

/**
  \brief The memory a stream with its own rwcore stream needs besides the stream buffer: as SNDSTRM_overheadtap,
         plus the buffer's alignment.
  \param maxrequests  Requests the stream can queue.
  \param maxpackets   Packets its packet player can hold.
  \return             Bytes.
*/
// 0x8312DAA0
int SNDSTRM_overhead(int maxrequests, int maxpackets)
{
    return sizeof(SNDSTREAMCHANNEL) + Snd9::gMaxFxBuses * sizeof(SNDSTREAMFXVOLUME) +
           maxrequests * sizeof(SNDSTREAMREQUEST) + SNDPKTPLAY_overhead(maxpackets) + kStreamBufferAlignSlack;
}
