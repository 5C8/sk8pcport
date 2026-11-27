// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameTalk 1.8.0: GameTalkProtocol, the IGameTalkProtocol over an EasyTCP connection (DirtySock).

#ifndef GAMETALK_DIRTYSOCK_GAMETALKPROTOCOL_H
#define GAMETALK_DIRTYSOCK_GAMETALKPROTOCOL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "gametalk/igametalkprotocol.h"

// GameTalk's TCP wrapper over DirtySock (its code is in GameTalk.lib, without a header in the tree).
namespace EasyTCP
{
    struct Event;
    class Connection;
}

namespace EA {
namespace GameTalk {

/// GameTalk transport over an EasyTCP connection: sends whole messages and reassembles the
/// received byte stream into messages (each prefixed with its size, a little-endian 32-bit word)
/// for the receiver callback.
class GameTalkProtocol : public IGameTalkProtocol
{
public:
    /// Connection state bits.
    struct Flags
    {
        unsigned int mShouldDisconnect : 1;
        unsigned int mPartialMsgSize : 12;
        unsigned int mReserved : 19;
    };

protected:
    static const int RECEIVE_BUFFER_SIZE;     // 16384 (mReceiveBuffer)
    static const int MAX_BUFFER_SIZE;         // 65536 (mBufferMessage, mBufferMessageTemp)
    EasyTCP::Connection *mConnection;
    unsigned char mReceiveBuffer[16384];
    unsigned int mBufferMsgIndex;
    unsigned int mBufferMsgSize;
    unsigned char mBufferMessage[65536];
    unsigned char mBufferMessageTemp[65536];
    GameTalkProtocol::Flags mFlags;

public:
    GameTalkProtocol(const unsigned int port);

    GameTalkProtocol(const char *hostname, const unsigned int port);

    virtual ~GameTalkProtocol();

    virtual bool IsConnected();

    virtual bool Send(void *msg, int msgSize);

    virtual void Poll();

protected:
    static void OnReceivedData(const EasyTCP::Event &event, EasyTCP::Connection *connection, void *userData);

    static void OnDisconnected(const EasyTCP::Event &event, EasyTCP::Connection *connection, void *userData);

    void DigestReceivedData(unsigned char *receivedBytes, unsigned int numReceivedBytes);

    bool GetMessageSize(unsigned char *receivedBytes, unsigned int numReceivedBytes, unsigned int *msgSizeRequirements);
};

} // namespace GameTalk
} // namespace EA

#endif // GAMETALK_DIRTYSOCK_GAMETALKPROTOCOL_H
