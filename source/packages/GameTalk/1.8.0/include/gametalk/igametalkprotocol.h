// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameTalk 1.8.0: IGameTalkProtocol, the transport GameTalkManager sends and receives messages
/// through.

#ifndef GAMETALK_IGAMETALKPROTOCOL_H
#define GAMETALK_IGAMETALKPROTOCOL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "gametalk/gametalk.h"

namespace EA {
namespace GameTalk {

/// Receiver of the raw bytes of each message the transport receives (GameTalkManager's).
typedef void GameTalkReceiverFnc(void *buffer, int sizeInBytes);

/// Transport of GameTalk messages (a connection to the PC tool): connection state, sending, and
/// polling, which hands received data to the registered receiver callback.
class IGameTalkProtocol
{
public:
    enum
    {
        DEFAULT_GAMETALK_PORT = 9876,
    };

protected:
    GameTalkReceiverFnc *mGameTalkReceiverFnc;

public:
    // 0x830F6B60
    IGameTalkProtocol(const int port = DEFAULT_GAMETALK_PORT)
    {
    }

    IGameTalkProtocol(const char *const ipAddress, const int port = DEFAULT_GAMETALK_PORT)
    {
    }

    // 0x830F6B70
    virtual ~IGameTalkProtocol()
    {
    }

    virtual bool IsConnected() = 0;

    virtual bool Send(void *buffer, int msgSize) = 0;

    virtual void Poll() = 0;

    // 0x830F5180
    void RegisterReceiverCallback(GameTalkReceiverFnc *callback)
    {
        mGameTalkReceiverFnc = callback;
    }

private:
    IGameTalkProtocol(const IGameTalkProtocol &protocol);

    IGameTalkProtocol &operator=(const IGameTalkProtocol &protocol);
};

} // namespace GameTalk
} // namespace EA

#endif // GAMETALK_IGAMETALKPROTOCOL_H
