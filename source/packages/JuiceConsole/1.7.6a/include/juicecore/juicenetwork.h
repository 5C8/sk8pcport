// (c) Electronic Arts. All Rights Reserved.

/// \file
/// INetwork: the transport Juice talks to its server through.

#ifndef JUICECORE_JUICENETWORK_H
#define JUICECORE_JUICENETWORK_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Juice {

/// A network extension (the game provides one, e.g. JuiceXNet). Every packet starts with a
/// JUICE_PACKET_HDR_SIZE-byte header (size, channel, size again) written by PackBuffer.
class INetwork
{
public:
    static const int JUICE_PACKET_HDR_SIZE = 12;
private:
    friend class JuiceHook;     // JuiceHook::PreInitialize sets sCurrentNetExtention

    static INetwork *sCurrentNetExtention;

public:
    virtual int Connect(const char *host, int port) = 0;

    virtual int IsConnected() = 0;

    virtual int Recv(char *buf, int *channel, int size) = 0;

    virtual int PeekHdr(char *data) = 0;

    virtual int Send(int length, int channel, char *sendBuffer) = 0;

    virtual int IsEnabled() = 0;

    virtual int Initialize() = 0;

    virtual int Disconnect() = 0;

    virtual void MaintainConn() = 0;

    virtual void TearDown() = 0;

    virtual void FreeEverything() = 0;

    virtual const char *GetMac() = 0;

    int ExtractChannel(char *recvbuffer);

    int ExtractSize(char *recvbuffer);

    int PackBuffer(int length, int channel, char **sendbuffer);

    virtual const char *GetLocalIpAddress() = 0;

    virtual const char *GetConnectionKey() = 0;

    // 0x8371BF18
    static INetwork *ActiveNetExtension()
    {
        return INetwork::sCurrentNetExtention;
    }

protected:
    INetwork();

    virtual ~INetwork();
};

} // namespace Juice

#endif // JUICECORE_JUICENETWORK_H
