// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::filesys::DirtysockConnection: a network connection of the file system driver over a DirtySock socket.

#ifndef NETDRIVER_DIRTYSOCKCONNECTION_H
#define NETDRIVER_DIRTYSOCKCONNECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "inetworkconnection.h"
#include "eathread/eathread_mutex.h"

struct SocketT;

namespace rw {
namespace core {
namespace filesys {

/// INetworkConnection over a DirtySock TCP socket: Listen or Connect opens the socket (mName is "DS:<address>:<port>"),
/// SendMessageWithReply sends a message and reads the reply, Process sends a "ping" once the link has been idle for a
/// while. Copying is declared private and has no definition.
class DirtysockConnection : public INetworkConnection
{
    SocketT *mSocketMessage;
    bool mIsConnected;
    EA::Thread::Mutex mMutex;
    char mName[256];
    char mAddress[256];
    unsigned int mPort;
    unsigned int mLastMessage;

public:
    DirtysockConnection();

    virtual ~DirtysockConnection();

    virtual void Listen(unsigned int port);

    virtual void Connect(const char *address, unsigned int port);

    virtual void Disconnect();

    virtual bool IsConnected() const;

    virtual void Process();

    virtual int SendMessageWithReply(const void *msg, int msgSize, void *replyHeader, int replyHeaderSize, void *reply, int replySize);

private:
    DirtysockConnection(const DirtysockConnection &);

    DirtysockConnection &operator=(const DirtysockConnection &);

    bool Send(const void *buffer, int size);

    bool Receive(void *buffer, int size);

    void InternalConnect();
};

} // namespace filesys
} // namespace core
} // namespace rw

#endif // NETDRIVER_DIRTYSOCKCONNECTION_H
