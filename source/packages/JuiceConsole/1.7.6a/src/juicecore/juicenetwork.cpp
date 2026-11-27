// (c) Electronic Arts. All Rights Reserved.

/// \file
/// INetwork: the packet header (size, channel, size again, each a big-endian int) that the
/// network extensions put in front of every Juice packet.

#include "juicecore/juicenetwork.h"

namespace Juice {

INetwork *INetwork::sCurrentNetExtention;

/**
  \brief Registers the new extension as the one Juice talks through.
*/
// 0x83715A20
INetwork::INetwork()
{
    sCurrentNetExtention = this;
}

/**
  \brief Reads the channel of a received packet out of its header (bytes 4-7).
  \param recvbuffer  The packet, header first.
  \return            The channel.
*/
// 0x83715A50
int INetwork::ExtractChannel(char *recvbuffer)
{
    int channel = 0;

    channel = 0x000000FF & (recvbuffer[7]);
    channel += 0x0000FF00 & (recvbuffer[6] << 8);
    // Shipped bug: the mask should be 0x00FF0000; as written, byte 5 never counts.
    channel += 0x0000FF00 & (recvbuffer[5] << 16);
    channel += 0xFF000000 & (recvbuffer[4] << 24);

    return channel;
}

/**
  \brief Reads the payload size of a received packet out of its header (the second size field,
         bytes 8-11, which counts the header too).
  \param recvbuffer  The packet, header first.
  \return            The number of bytes after the header.
*/
// 0x83715AE0
int INetwork::ExtractSize(char *recvbuffer)
{
    int size = 0;

    size = 0x000000FF & (recvbuffer[11]);
    size += 0x0000FF00 & (recvbuffer[10] << 8);
    size += 0x00FF0000 & (recvbuffer[9] << 16);
    size += 0xFF000000 & (recvbuffer[8] << 24);

    return size - JUICE_PACKET_HDR_SIZE;
}

/**
  \brief Writes the packet header in the JUICE_PACKET_HDR_SIZE bytes in front of the data and
         moves the send pointer back to it.
  \param length      The size of the data.
  \param channel     The channel the packet goes to.
  \param sendbuffer  Points at the data on entry; at the header on return. The caller must have
                     left room for the header before the data.
  \return            The size of the packet, header included.
*/
// 0x83715B70
int INetwork::PackBuffer(int length, int channel, char **sendbuffer)
{
    int newLength = length + JUICE_PACKET_HDR_SIZE;
    char *newbuffer = *sendbuffer - JUICE_PACKET_HDR_SIZE;

    newbuffer[0] = (char)(newLength >> 24);
    newbuffer[1] = (char)(newLength >> 16);
    newbuffer[2] = (char)(newLength >> 8);
    newbuffer[3] = (char)(newLength);

    newbuffer[4] = (char)(channel >> 24);
    newbuffer[5] = (char)(channel >> 16);
    newbuffer[6] = (char)(channel >> 8);
    newbuffer[7] = (char)(channel);

    newbuffer[8] = (char)(newLength >> 24);
    newbuffer[9] = (char)(newLength >> 16);
    newbuffer[10] = (char)(newLength >> 8);
    newbuffer[11] = (char)(newLength);

    *sendbuffer = newbuffer;
    return newLength;
}

/**
  \brief INetwork destructor; sCurrentNetExtention is not cleared.
*/
// 0x83715C98
INetwork::~INetwork()
{
}

} // namespace Juice
