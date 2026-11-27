// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 packet player helpers: the packet player playing on a voice, the channel of a sound with the highest
/// voice, and the memory a packet player needs.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// SNDPKTPLAYI_voicetopackethandle is in the Skate 2 spktctoh.cpp (line 7, parameter name of the Skate 2 PDB);
/// the other three (not in Skate 2) follow it in the bulk unit before spktplay.cpp's code, so they may belong to
/// either file (UNPROVEN). Names of the other parameters and of locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"

/// Returned when no packet player or channel is found.
#define SND_PACKET_NONE (-1)

/**
  \brief Finds the packet player whose sound plays on a voice.
  \param chan  The master voice (sndgs.chan index).
  \return      The packet player handle, or -1 when no packet player plays there.
*/
// 0x8312CB60
int SNDPKTPLAYI_voicetopackethandle(int chan)
{
    for (int packetinstancehandle = 0; packetinstancehandle < sndgs.sso.set.maxstreams; ++packetinstancehandle)
    {
        SNDPACKETCHAN *ppc = sndpps.ppc[packetinstancehandle];
        if (ppc != NULL && SNDVOICEI_get(ppc->shandle) == chan)
        {
            return packetinstancehandle;
        }
    }
    return SND_PACKET_NONE;
}

/**
  \brief Finds which of a sound's channels plays on its highest voice.
  \param chan     The sound's master voice (sndgs.chan index).
  \param numchan  Number of the sound's channels (voices) to look at.
  \return         Index of the channel with the highest voice number, or -1 when numchan is 0.
*/
// 0x8312CC10
int SNDPKTPLAYI_gethighchannel(int chan, int numchan)
{
    int highvoice = -1;
    int highchannel = -1;
    for (int channel = 0; channel < numchan; ++channel)
    {
        if (sndgs.chan[chan].voices[channel] > highvoice)
        {
            highvoice = sndgs.chan[chan].voices[channel];
            highchannel = channel;
        }
    }
    return highchannel;
}

/**
  \brief Memory a packet player needs for a number of packets: the instance (which holds one entry) and one more
         entry per packet.
  \param maxpackets  Packets the player must hold.
  \return            Bytes to give SNDPKTPLAY_create.
*/
// 0x8312CC70
int SNDPKTPLAYI_overhead(int maxpackets)
{
    return maxpackets * sizeof(SNDPACKETENTRY) + sizeof(SNDPACKETCHAN);
}

/**
  \brief Memory a packet player needs for a number of packets (the public SNDPKTPLAYI_overhead).
  \param maxpackets  Packets the player must hold.
  \return            Bytes to give SNDPKTPLAY_create.
*/
// 0x8312CC80
int SNDPKTPLAY_overhead(int maxpackets)
{
    // Inlined: the binary's code is SNDPKTPLAYI_overhead's (whether the original forwarded or repeated the
    // expression cannot be told).
    return SNDPKTPLAYI_overhead(maxpackets);
}
