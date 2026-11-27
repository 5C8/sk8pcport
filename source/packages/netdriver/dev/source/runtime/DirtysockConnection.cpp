// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::filesys::DirtysockConnection: the network file device driver's connection to the host PC over a
/// DirtySock TCP socket. Messages and replies are each preceded by their size (4 bytes, little endian).

#include "dirtydefs.h"
#include "dirtynet.h"
#include "eathread/eathread.h"
#include "netdriver/dirtysockconnection.h"
#include "rw/core/debug/debug.h"
#include "rw/core/endian/endian.h"     // ConvertLittle, PutLittle

#include "rw/core/stdc/string.h"
#include "rw/core/stdc/util.h"       // rw::core::stdc::Min

#include <string.h>
#include <winsockx.h>                // AF_INET, SOCK_STREAM

namespace rw {
namespace core {
namespace filesys {

enum
{
    kLookupTimeout = 5000,              ///< Milliseconds SocketLookup may take to resolve the host.
    kPingInterval = 10000,              ///< Idle time after which Process pings the host.
    kSocketStatus = 'stat',             ///< SocketInfo selector: connection status (> 0 connected, 0 pending, < 0 failed).
    kSocketBoundAddress = 'bind',       ///< SocketInfo selector: the socket's local address.
    kDrainBufferSize = 64               ///< Bytes SendMessageWithReply reads at a time to drop stale input.
};

// Every message is stamped with the time 0 (mLastMessage): this build reads no clock, so Process
// compares 0 - mLastMessage with kPingInterval.

/**
  \brief Creates an unconnected connection.
*/
// 0x833BA9F8
DirtysockConnection::DirtysockConnection()
    : mSocketMessage(NULL)
    , mIsConnected(false)
    , mMutex(NULL, true)
    , mPort(0)
    , mLastMessage(0)
{
    mName[0] = '\0';
}

/**
  \brief Closes the socket.
*/
// 0x833BAA60
DirtysockConnection::~DirtysockConnection()
{
    Disconnect();
}

/**
  \brief Waits for the host to connect on a port.
  \param port  The port to listen on.
*/
// 0x833BA2A8
void DirtysockConnection::Listen(unsigned int port)
{
    mMutex.Lock();

    if (!mIsConnected)
    {
        SocketT *listenSocket = SocketOpen(AF_INET, SOCK_STREAM, 0);

        struct sockaddr bind;
        SockaddrInit(&bind, AF_INET);
        SockaddrInSetPort(&bind, port);
        SocketBind(listenSocket, &bind, sizeof(bind));
        SocketListen(listenSocket, 1);

        struct sockaddr addr;
        int len;

        do
        {
            EA::Thread::ThreadSleep();
            len = sizeof(addr);
            memset(&addr, 0, sizeof(addr));
            mSocketMessage = SocketAccept(listenSocket, &addr, &len);
        }
        while (mSocketMessage == NULL);

        // The listening socket stays open.
        mIsConnected = true;
        SockaddrInGetAddrText(&addr, mAddress, sizeof(mAddress));
        mPort = SockaddrInGetPort(&addr);
        mLastMessage = 0;
    }

    mMutex.Unlock();
}

/**
  \brief Connects to mAddress:mPort and introduces the connection to the host with a "name" message
         (mName, "DS:<local address>:<local port>" unless set).
*/
// 0x833BA3B0
void DirtysockConnection::InternalConnect()
{
    struct sockaddr addr;
    char buf[512];

    HostentT *host = SocketLookup(mAddress, kLookupTimeout);
    if (host != NULL)
    {
        int status;

        do
        {
            EA::Thread::ThreadSleep();
            status = host->Done(host);
        }
        while (status == 0);

        if (status > 0)
        {
            SocketT *socket = SocketOpen(AF_INET, SOCK_STREAM, 0);

            SockaddrInit(&addr, AF_INET);
            SockaddrInSetPort(&addr, mPort);
            SockaddrInSetAddr(&addr, host->addr);
            SocketConnect(socket, &addr, sizeof(addr));

            do
            {
                EA::Thread::ThreadSleep();
                status = SocketInfo(socket, kSocketStatus, 0, NULL, 0);
            }
            while (status == 0);

            if (status > 0)
            {
                mSocketMessage = socket;
                mIsConnected = true;
                mPort = SockaddrInGetPort(&addr);
            }
            else
            {
                SocketClose(socket);
            }
        }

        host->Free(host);
    }

    if (mIsConnected)
    {
        if (mName[0] == '\0')
        {
            SocketInfo(mSocketMessage, kSocketBoundAddress, 0, &addr, sizeof(addr));
            SockaddrInGetAddrText(&addr, buf, sizeof(buf));
            rw::core::stdc::Snprintf(mName, sizeof(mName), "DS:%s:%d", buf, SockaddrInGetPort(&addr));
        }

        // The message: the strings "name" and mName, each preceded by its length.
        const char *command = "name";
        int msgSize = rw::core::stdc::StringLength(command) + 8;
        msgSize += rw::core::stdc::StringLength(mName);

        char *msgPtr = buf;
        unsigned int length = rw::core::stdc::StringLength(command);
        rw::core::endian::PutLittle(msgPtr, length, 4);
        rw::core::stdc::MemCopy(msgPtr + 4, command, length);
        msgPtr += 4 + length;

        length = rw::core::stdc::StringLength(mName);
        rw::core::endian::PutLittle(msgPtr, length, 4);
        rw::core::stdc::MemCopy(msgPtr + 4, mName, length);

        SendMessageWithReply(buf, msgSize, buf, 4, NULL, 0);
    }
}

/**
  \brief Connects to the host.
  \param address  Host name or address.
  \param port     Its port.
*/
// 0x833BA618
void DirtysockConnection::Connect(const char *address, unsigned int port)
{
    mMutex.Lock();

    if (!mIsConnected)
    {
        rw::core::stdc::StringnCopy(mAddress, address, sizeof(mAddress));
        mPort = port;
        InternalConnect();
    }

    mMutex.Unlock();
}

/**
  \brief Closes the socket.
*/
// 0x833BA680
void DirtysockConnection::Disconnect()
{
    if (mIsConnected)
    {
        if (mSocketMessage != NULL)
            SocketClose(mSocketMessage);
        mIsConnected = false;
    }
}

/**
  \brief Whether the connection is open.
*/
// 0x833BA6D0
bool DirtysockConnection::IsConnected() const
{
    return mIsConnected;
}

/**
  \brief Pings the host when the link has been idle for kPingInterval, unless another thread is using it.
*/
// 0x833BA6D8
void DirtysockConnection::Process()
{
    if (0 - mLastMessage > kPingInterval && mMutex.Lock(EA::Thread::kTimeoutImmediate) > 0)
    {
        char buf[4];

        SendMessageWithReply("ping", 4, buf, sizeof(buf), NULL, 0);
        mMutex.Unlock();
    }
}

/**
  \brief Sends a message and reads its reply: a size, then replyHeaderSize bytes of it into replyHeader
         and up to replySize bytes of the rest into reply. Stale input is dropped first; a failed
         exchange reconnects and is repeated until it succeeds.
  \param msg              The message.
  \param msgSize          Its size.
  \param replyHeader      Receives the start of the reply (NULL: read no reply).
  \param replyHeaderSize  Its size.
  \param reply            Receives the rest of the reply (NULL: not read).
  \param replySize        Its size.
  \return                 The size of the reply after the header, or 0 when not connected.
*/
// 0x833BAAD0
int DirtysockConnection::SendMessageWithReply(const void *msg, int msgSize, void *replyHeader, int replyHeaderSize, void *reply, int replySize)
{
    mMutex.Lock();

    if (mIsConnected && mSocketMessage != NULL)
    {
        char data[kDrainBufferSize];

        while (SocketRecvfrom(mSocketMessage, data, sizeof(data), 0, NULL, NULL) > 0)
            EA::Thread::ThreadSleep();

        int replyBytes = 0;
        int nMessageBytes = rw::core::endian::ConvertLittle(msgSize);
        bool ok;

        do
        {
            ok = Send(&nMessageBytes, sizeof(nMessageBytes));
            if (ok)
                ok = Send(msg, msgSize);

            if (ok && replyHeader != NULL && replyHeaderSize > 0)
            {
                int msgHeader = 0;

                ok = Receive(&msgHeader, sizeof(msgHeader));
                if (ok)
                {
                    const int replyLength = rw::core::endian::ConvertLittle(msgHeader);

                    replyHeaderSize = rw::core::stdc::Min(replyHeaderSize, replyLength);
                    replyBytes = replyLength - replyHeaderSize;

                    ok = Receive(replyHeader, replyHeaderSize);
                    if (!ok)
                    {
                        replyBytes = 0;
                    }
                    else if (reply != NULL && replySize > 0 && replyBytes > 0)
                    {
                        replySize = rw::core::stdc::Min(replySize, replyBytes);

                        ok = Receive(reply, replySize);
                        if (!ok)
                            replyBytes = 0;
                    }
                }
            }

            if (!ok)
            {
                Disconnect();
                InternalConnect();
            }
        }
        while (!ok);

        mLastMessage = 0;
        mMutex.Unlock();
        return replyBytes;
    }

    mMutex.Unlock();
    return 0;
}

/**
  \brief Sends a buffer, in as many pieces as the socket takes.
  \param buffer  The data.
  \param size    Its size.
  \return        false when not connected or the send failed or the connection was lost.
*/
// 0x833BA758
bool DirtysockConnection::Send(const void *buffer, int size)
{
    mMutex.Lock();

    if (!mIsConnected || mSocketMessage == NULL)
    {
        mMutex.Unlock();
        return false;
    }

    int sent = 0;

    while (sent < size)
    {
        int result = SocketSendto(mSocketMessage, (const char *)buffer + sent, size - sent, 0, NULL, 0);
        if (result < 0)
        {
#line 305
            rwMESSAGE(("DirtysockConnection: Send Failed %d\n", result));
            mMutex.Unlock();
            return false;
        }

        sent += result;

        if (SocketInfo(mSocketMessage, kSocketStatus, 0, NULL, 0) == 0)
        {
#line 321
            rwMESSAGE(("DirtysockConnection: Lost Connection\n"));
            mMutex.Unlock();
            return false;
        }

        if (sent < size)
            EA::Thread::ThreadSleep(1);
    }

    mMutex.Unlock();
    return true;
}

/**
  \brief Receives a buffer, in as many pieces as the socket delivers.
  \param buffer  Receives the data.
  \param size    Its size.
  \return        false when not connected or the receive failed or the connection was lost.
*/
// 0x833BA8A8
bool DirtysockConnection::Receive(void *buffer, int size)
{
    mMutex.Lock();

    if (!mIsConnected || mSocketMessage == NULL)
    {
        mMutex.Unlock();
        return false;
    }

    int received = 0;

    while (received < size)
    {
        int result = SocketRecvfrom(mSocketMessage, (char *)buffer + received, size - received, 0, NULL, NULL);
        if (result < 0)
        {
#line 364
            rwMESSAGE(("DirtysockConnection: Receive failed %d\n", result));
            mMutex.Unlock();
            return false;
        }

        received += result;

        if (SocketInfo(mSocketMessage, kSocketStatus, 0, NULL, 0) == 0)
        {
#line 381
            rwMESSAGE(("DirtysockConnection: Lost Connection\n"));
            mMutex.Unlock();
            return false;
        }

        if (received < size)
            EA::Thread::ThreadSleep(1);
    }

    mMutex.Unlock();
    return true;
}

} // namespace filesys
} // namespace core
} // namespace rw
