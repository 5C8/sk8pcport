// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::JuiceXNet: the Xbox 360 XNet/Winsock implementation of the Juice network interface.

#ifndef JUICE_JUICEXNET_H
#define JUICE_JUICEXNET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicecore/juicenetwork.h"

namespace Juice {

/// The Juice network interface (INetwork) on the console: Initialize starts XNet and Winsock, Connect opens a socket to the
/// remote host (progress goes to the "Juice" channel as "JuiceCom : ..." messages), Send, Recv and PeekHdr exchange data on
/// a numbered channel. GetMac returns the Ethernet address as "$" and 12 hex digits, GetLocalIpAddress the title's IP
/// address as dotted text, GetConnectionKey the development kit's name (DmGetXboxName). The members are the current
/// channel, the connected flag, the socket and those three strings.
class JuiceXNet : public INetwork
{
    int mCurChannel;
    bool mConnected;
    unsigned int mSocket;
    char strMAC[16];
    char mIpAddress[32];
    char mConnectionKeyName[256];
    static const int MAX_WAIT_TIME = 3000;

public:
    JuiceXNet();

    virtual int Connect(const char *host, int port);

    virtual int IsConnected();

    virtual int Recv(char *buf, int *channel, int size);

    virtual int PeekHdr(char *data);

    virtual int Send(int length, int Channel, char *sendBuffer);

    virtual int IsEnabled();

    virtual int Initialize();

    virtual void FreeEverything();

    virtual void MaintainConn();

    virtual int Disconnect();

    virtual void TearDown();

    virtual const char *GetMac();

    virtual const char *GetLocalIpAddress();

    virtual const char *GetConnectionKey();

    virtual ~JuiceXNet();

private:
    void EstablishConnection(unsigned long nRemoteAddr, unsigned short nPort);

    bool ShutdownConnection();

    bool CheckForError();

    int IsPlugged();

    unsigned int GetXboxTitleIP();

    char *InAddrGetText(unsigned char *addr, char *str, int len);
};

} // namespace Juice

#endif // JUICE_JUICEXNET_H
