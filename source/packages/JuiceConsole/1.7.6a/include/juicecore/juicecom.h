// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cJuiceCom: the Juice console's connection to the Juice server.

#ifndef JUICECORE_JUICECOM_H
#define JUICECORE_JUICECOM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicemsgreader.h"
#include "juicemsgwriter.h"
#include "juicemutex.h"

namespace Juice {

/**
  \brief The communicator: talks to the Juice server through the network extension (INetwork).

  Outgoing messages collect in mWriteBuffer (the JuiceMsgWriter base) until Send; Read fetches
  what arrived into mReadBuffer, where the JuiceMsgReader base takes the messages apart. A failed
  send, or no data for longer than the extension's heartbeat time-out, makes it reconnect or
  drop the connection, as the extension chooses.
*/
class cJuiceCom : public JuiceMsgWriter, public JuiceMsgReader
{
public:
    /// Brings up the network layer (mISPConnected says whether it came up).
    void InitComLayer();

    /**
      \brief Connects to pcHost:nPort, waiting as long as the extension's initial connection
             retries allow, and remembers the address for Reconnect.
      \return  What the network's Connect returned; -1 while the network layer is down.
    */
    int Connect(const char *pcHost, int nPort);

    /// Shuts the connection down. \return What the network's Disconnect returned (0 when not
    /// connected).
    int Disconnect();

    /// Connects again to the last address.
    // 0x8371BF28
    void Reconnect() { Connect(mLastIP, mLastPort); }

    /// Tears the network layer down.
    void TearDownComLayer();

    /// \return  Nonzero while connected.
    const int IsConnected() const;

    /**
      \brief Fetches what arrived into the read buffer and counts the time since data last came;
             past the extension's heartbeat time-out the connection is re-established, or dropped
             and Juice disabled.
      \return  The bytes received.
    */
    int Read();

    /// Sends the messages this communicator has written; when that fails, reconnects if the
    /// extension asks for it. \return The network's result (-1 on failure).
    int Send();

    /// Sends the messages writer has written. \return The network's result (-1 on failure, 0
    /// when there was nothing to send).
    int Send(JuiceMsgWriter *writer);

    /// \return  Milliseconds since data last arrived (as Read counts them).
    unsigned int GetTimeSinceDataArrival();

    /// \return  The console's MAC address, from the network extension (asked once).
    const char *GetMacAddress();

    /// \return  The console's IP address, from the network extension.
    const char *GetLocalIpAddress();

    /**
      \brief Re-establishes a lost connection (once the first connection has succeeded, and not
             while it is paused): pauses the game, retries Reconnect, then registers with the
             server again and syncs the message serials (MSG_SYNC), or disables Juice when every
             retry failed.
    */
    void AttemptReconnect();

    /// The write buffer is filling up: sends it.
    virtual void WriteCapacityWarning();

    /// A message did not fit: sends, empties the write buffer and logs a Juice system error.
    virtual void WriteCapacityExceeded(Command commandID, unsigned int droppedData);

    /// A message is larger than the safe size: sends and logs a Juice system error (remote file
    /// writes excepted).
    virtual void WriteDangerousSize(Command commandID, unsigned int commandLength);

    cJuiceCom();

    virtual ~cJuiceCom();

    static const int JUICE_COMMAND_HDR_SIZE = 8;        ///< Bytes of a command's header.
    static const int mkMaxConnectAttempt = 20;
    static const int mkDefaultServerPort = 31001;       ///< The Juice server's port.
    static const int mkReadBufferSize = 2048;
    static const int mkSendBufferSize = 2048;
    static const int mkSendThreshold = 1024;            ///< Buffered bytes that make the writer send (WriteCapacityWarning).
    static const int mkStreamRequestThreshold = 1639;   ///< About 80% of the read buffer.

private:
    JuiceMutex mMutex;                      ///< Held while sending.
    int mComConnected;
    int mLastMsgSerial;                     ///< Serial of the last message received.
    int mCurrentConsoleMsgSerial;           ///< Messages sent.
    int mISPConnected;                      ///< The network layer is up.
    char mReadBuffer[mkReadBufferSize];
    char mWriteBuffer[mkSendBufferSize];
    char mLastIP[32];                       ///< The address Reconnect uses.
    int mLastPort;
    unsigned int mTimeSinceLastDataReceived;
    unsigned int mDataReceivedAtTime;
    bool mDataReceiveTimerInitialized;
};

} // namespace Juice

#endif // JUICECORE_JUICECOM_H
