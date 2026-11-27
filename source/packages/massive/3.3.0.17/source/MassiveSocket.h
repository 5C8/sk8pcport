// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 socket: a non-blocking TCP socket to one ad server.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVESOCKET_H
#define MASSIVESOCKET_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>

#include "MassiveBaseObject.h"

namespace MassiveAdClient3 {

/// Platform socket wrapper (32 bytes: the base object, the Winsock handle, INVALID_SOCKET while closed, and the
/// address and port of the last Connect); the Xbox 360 implementation is MassiveSocketX360.cpp. CNetworkManager owns
/// one; IsFatalError (ProcessError) logs the last Winsock error and says whether the connection is lost.
class CMassiveSocket : public CMassiveBaseObject
{
public:
    CMassiveSocket();

    virtual ~CMassiveSocket();

    int IsConnected();
    int Send(const char *pData, int iLength);
    int Receive(char *pBuffer, int iLength);
    int Connect(unsigned int u32Address, unsigned short u16Port, int iSendBufferSize, int iReceiveBufferSize);
    int Disconnect();

    // 0x834AF460
    int IsFatalError()
    {
        return ProcessError();
    }

    // 0x834AF468
    unsigned int GetAddress()
    {
        return m_u32Address;
    }

    // 0x834AF470
    unsigned short GetPort()
    {
        return m_u16Port;
    }

private:
    int ProcessError();

    SOCKET m_hSocket;           // 0x14
    unsigned int m_u32Address;  // 0x18: IPv4 address in network order
    unsigned short m_u16Port;   // 0x1C
};

} // namespace MassiveAdClient3

#endif // MASSIVESOCKET_H
