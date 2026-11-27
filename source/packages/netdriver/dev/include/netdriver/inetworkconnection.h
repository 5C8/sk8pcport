// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::filesys::INetworkConnection: the connection interface the network file device driver talks through.

#ifndef NETDRIVER_INETWORKCONNECTION_H
#define NETDRIVER_INETWORKCONNECTION_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {
namespace filesys {

/// A message connection to the host PC: Listen or Connect opens it, SendMessageWithReply sends a request and reads
/// the reply (header and body), Process keeps an idle link alive. DirtysockConnection implements it.
class INetworkConnection
{
public:
    // 0x833B7E48
    virtual ~INetworkConnection()
    {
    }

    virtual void Listen(unsigned int port) = 0;

    virtual void Connect(const char *address, unsigned int port) = 0;

    virtual void Disconnect() = 0;

    virtual bool IsConnected() const = 0;

    virtual void Process() = 0;

    virtual int SendMessageWithReply(const void *msg, int msgSize, void *replyHeader, int replyHeaderSize, void *reply, int replySize) = 0;
};

} // namespace filesys
} // namespace core
} // namespace rw

#endif // NETDRIVER_INETWORKCONNECTION_H
