// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceXNet: the Juice client's network connection over Winsock on the Xbox 360 (XNet start-up, TCP connection
/// to the Juice server, packet send and receive with a time limit, the console's MAC and IP address and name).

#include "juicexnet.h"

#include "juicecore/juicecore.h"
#include "xcore/impl/print.h"

#include <string.h>
#include <xtl.h>
#include <winsockx.h>
#include <xbdm.h>

// Digits of GetMac's hexadecimal MAC address.
static const char mHexEncode[17] = "0123456789abcdef";

namespace Juice {

/// Not connected yet; the MAC address is read on the first GetMac.
// 0x82A902A0
JuiceXNet::JuiceXNet()
{
    memset(strMAC, 0, sizeof(strMAC));
}

/**
  \brief Connects to the Juice server.
  \param host  The server's IP address (dotted).
  \param port  Its port.
  \return      0 when connected, -1 otherwise.
*/
// 0x82A9A468
int JuiceXNet::Connect(const char *host, int port)
{
    unsigned long remoteAddr = inet_addr(host);
    if (remoteAddr == INADDR_NONE)
    {
#line 37
        XCORE_PRINT("Juice", "\nJuiceCom : ERROR connecting, could not find remote address");
        mConnected = false;
        return -1;
    }

#line 46
    XCORE_PRINT("Juice", "\nJuiceCom : Connecting to remote host...");
    EstablishConnection(remoteAddr, static_cast<unsigned short>(port));
    if (mSocket == INVALID_SOCKET)
    {
#line 52
        XCORE_PRINT("Juice", "\nJuiceCom : ERROR connecting, EstablishConnection produced an invalid socket");
        mConnected = false;
        return -1;
    }

#line 56
    XCORE_PRINT("Juice", "\nJuiceCom : Connection Successful");
    mConnected = true;
    return 0;
}

/**
  \brief Opens a TCP socket to the server (mSocket is INVALID_SOCKET when that fails).
  \param nRemoteAddr  The server's address.
  \param nPort        Its port.
*/
// 0x82A90308
void JuiceXNet::EstablishConnection(unsigned long nRemoteAddr, unsigned short nPort)
{
    mSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (mSocket == INVALID_SOCKET)
        return;

    sockaddr_in sinRemote;
    sinRemote.sin_addr.s_addr = nRemoteAddr;
    sinRemote.sin_port = nPort;
    sinRemote.sin_family = AF_INET;
    if (connect(mSocket, reinterpret_cast<sockaddr *>(&sinRemote), sizeof(sinRemote)) == SOCKET_ERROR)
        mSocket = INVALID_SOCKET;
}

/// The console's MAC address as "$" and 12 hexadecimal digits (read once).
// 0x82A90390
const char *JuiceXNet::GetMac()
{
    if (strMAC[0] != '$')
    {
        XNADDR XNAddr;
        XNetGetTitleXnAddr(&XNAddr);
        strMAC[0] = '$';
        strMAC[1] = mHexEncode[XNAddr.abEnet[0] >> 4];
        strMAC[2] = mHexEncode[XNAddr.abEnet[0] & 0xF];
        strMAC[3] = mHexEncode[XNAddr.abEnet[1] >> 4];
        strMAC[4] = mHexEncode[XNAddr.abEnet[1] & 0xF];
        strMAC[5] = mHexEncode[XNAddr.abEnet[2] >> 4];
        strMAC[6] = mHexEncode[XNAddr.abEnet[2] & 0xF];
        strMAC[7] = mHexEncode[XNAddr.abEnet[3] >> 4];
        strMAC[8] = mHexEncode[XNAddr.abEnet[3] & 0xF];
        strMAC[9] = mHexEncode[XNAddr.abEnet[4] >> 4];
        strMAC[10] = mHexEncode[XNAddr.abEnet[4] & 0xF];
        strMAC[11] = mHexEncode[XNAddr.abEnet[5] >> 4];
        strMAC[12] = mHexEncode[XNAddr.abEnet[5] & 0xF];
        strMAC[13] = '\0';
    }
    return strMAC;
}

/// The console's IP address (dotted); waits up to MAX_WAIT_TIME for it while the network cable is plugged in.
// 0x82A9A5D0
const char *JuiceXNet::GetLocalIpAddress()
{
    unsigned int elapsed = 0;
    char *ipAddress = mIpAddress;
    unsigned int addressNum = 0;
    unsigned int startTime = JuiceHook::Instance()->GetCurrentSystemTime();
    if (IsPlugged())
    {
        do
        {
            addressNum = GetXboxTitleIP();
            if (!IsPlugged() || elapsed > MAX_WAIT_TIME)
                break;
            elapsed += JuiceHook::Instance()->GetTimeElapsed(startTime);
        }
        while (addressNum == 0);
    }

    InAddrGetText(reinterpret_cast<unsigned char *>(&addressNum), ipAddress, sizeof(mIpAddress));
    return ipAddress;
}

// 0x82A904D0
int JuiceXNet::IsConnected()
{
    return mConnected;
}

/**
  \brief Receives the data of a packet whose header PeekHdr read.
  \param buf      Receives the data.
  \param channel  Receives the packet's channel.
  \param size     The size of the data.
  \return         The size received, or 0 when nothing is waiting, on an error or after MAX_WAIT_TIME.
*/
// 0x82A9D678
int JuiceXNet::Recv(char *buf, int *channel, int size)
{
    unsigned int startTime = JuiceHook::Instance()->GetCurrentSystemTime();
    fd_set socketSet;
    socketSet.fd_count = 1;
    socketSet.fd_array[0] = mSocket;
    timeval waitTime;
    waitTime.tv_usec = 0;
    waitTime.tv_sec = 0;
    unsigned int elapsed = 0;
    int received = 0;
    if (select(0, &socketSet, NULL, NULL, &waitTime) > 0)
    {
        *channel = mCurChannel;
        while (size != 0)
        {
            elapsed += JuiceHook::Instance()->GetTimeElapsed(startTime);
            int bytes = recv(mSocket, buf, size, 0);
            if (bytes == SOCKET_ERROR || CheckForError() || elapsed > MAX_WAIT_TIME)
                return 0;

            size -= bytes;
            buf += bytes;
            received += bytes;
        }
        return received;
    }
    return 0;
}

/**
  \brief Closes the connection.
  \return  1, or -1 when the socket could not be shut down and closed.
*/
// 0x82A9A6B0
int JuiceXNet::Disconnect()
{
    mConnected = false;
#line 196
    XCORE_PRINT("Juice", "\nJuiceCom : Shutting connection down...");
    if (ShutdownConnection())
    {
#line 199
        XCORE_PRINT("Juice", "\nJuiceCom : Connection is down.");
        return 1;
    }

#line 204
    XCORE_PRINT("Juice", "\nJuiceCom : ERROR durring connection shut down");
    return -1;
}

/// Shuts XNet and Winsock down.
// 0x82A904E0
void JuiceXNet::TearDown()
{
    XNetCleanup();
    WSACleanup();
}

/**
  \brief Receives a packet header and keeps its channel for Recv.
  \param data  Receives the JUICE_PACKET_HDR_SIZE header bytes.
  \return      The size of the packet's data, or 0 when nothing is waiting, on an error or after MAX_WAIT_TIME.
*/
// 0x82A9D7D0
int JuiceXNet::PeekHdr(char *data)
{
    unsigned int elapsed = 0;
    unsigned int startTime = JuiceHook::Instance()->GetCurrentSystemTime();
    fd_set socketSet;
    socketSet.fd_count = 1;
    socketSet.fd_array[0] = mSocket;
    timeval waitTime;
    waitTime.tv_usec = 0;
    waitTime.tv_sec = 0;
    char *header = data;
    int remaining = JUICE_PACKET_HDR_SIZE;
    if (select(0, &socketSet, NULL, NULL, &waitTime) > 0)
    {
        while (remaining != 0)
        {
            elapsed += JuiceHook::Instance()->GetTimeElapsed(startTime);
            int bytes = recv(mSocket, header, remaining, 0);
            if (bytes == SOCKET_ERROR || CheckForError() || elapsed > MAX_WAIT_TIME)
                return 0;

            remaining -= bytes;
            header += bytes;
        }

        // The time counter is reused for the result (0 when select finds nothing).
        elapsed = ExtractSize(data);
        mCurChannel = ExtractChannel(data);
    }
    return elapsed;
}

/**
  \brief Sends a packet (PackBuffer puts the header in front of the data).
  \param length      The size of the data.
  \param Channel     The channel.
  \param sendBuffer  The data.
  \return            The packet's size, or -1 when sending failed.
*/
// 0x82A9D930
int JuiceXNet::Send(int length, int Channel, char *sendBuffer)
{
    int packetSize = PackBuffer(length, Channel, &sendBuffer);
    int sent = 0;
    for (int remaining = packetSize; remaining > 0; )
    {
        int bytes = send(mSocket, sendBuffer + sent, remaining, 0);
        if (bytes == SOCKET_ERROR)
        {
#line 272
            XCORE_PRINT("Juice", "Send Failed");
            CheckForError();
            return -1;
        }

        remaining -= bytes;
        sent += bytes;
    }

    CheckForError();
    return packetSize;
}

// 0x82A90510
int JuiceXNet::IsEnabled()
{
    return 1;
}

/**
  \brief Starts XNet (without security, so the server's PC can be reached) and Winsock 2.2.
  \return  1, or 0 when either failed.
*/
// 0x82A9A7E8
int JuiceXNet::Initialize()
{
    int result = 1;
    XNetStartupParams XNetParams;
    memset(&XNetParams, 0, sizeof(XNetParams));
    XNetParams.cfgSizeOfStruct = sizeof(XNetParams);
    XNetParams.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;
    if (XNetStartup(&XNetParams) != 0)
    {
#line 304
        XCORE_PRINT("Juice", "\nJuiceCom : ERROR XNetStartup() returned error code ");
        result = 0;
    }

    WSADATA WsaData;
    if (WSAStartup(MAKEWORD(2, 2), &WsaData) != 0)
    {
#line 310
        XCORE_PRINT("Juice", "\nJuiceCom : ERROR WSAStartup() returned error code ");
        result = 0;
    }
    return result;
}

/// The console's name, or NULL when it cannot be read.
// 0x82A90520
const char *JuiceXNet::GetConnectionKey()
{
    const char *connectionKey = NULL;
    // As shipped, the buffer size passed is 0.
    unsigned long size = 0;
    memset(mConnectionKeyName, 0, sizeof(mConnectionKeyName));
    if (DmGetXboxName(mConnectionKeyName, &size) == XBDM_NOERR)
        connectionKey = mConnectionKeyName;
    return connectionKey;
}

// 0x82A905A8
void JuiceXNet::MaintainConn()
{
}

// 0x82A905B0
void JuiceXNet::FreeEverything()
{
}

// 0x82A905B8
JuiceXNet::~JuiceXNet()
{
}

/// Shuts the socket down and closes it; whether both worked.
// 0x82A905D0
bool JuiceXNet::ShutdownConnection()
{
    if (shutdown(mSocket, SD_SEND) == SOCKET_ERROR)
        return false;
    return closesocket(mSocket) != SOCKET_ERROR;
}

/// Whether the network cable is plugged in.
// 0x82A90658
int JuiceXNet::IsPlugged()
{
    return XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE;
}

/// The console's title IP address.
// 0x82A90688
unsigned int JuiceXNet::GetXboxTitleIP()
{
    XNADDR XNAddr;
    XNetGetTitleXnAddr(&XNAddr);
    return XNAddr.ina.s_addr;
}

/**
  \brief Writes an IPv4 address in dotted decimal.
  \param addr  The address's four bytes.
  \param str   Receives the text (at least 16 characters).
  \param len   The size of str.
  \return      str, or NULL when str is too small (then empty, unless len is 0).
*/
// 0x82A906C0
char *JuiceXNet::InAddrGetText(unsigned char *addr, char *str, int len)
{
    char *s = str;

    // make sure buffer has room
    if (len <= 0)
        return NULL;
    if (len < 16)
    {
        *s = 0;
        return NULL;
    }

    // convert to text form
    for (int i = 0; i < 4; ++i)
    {
        int val = addr[i];
        if (val > 99)
        {
            *s++ = static_cast<char>('0' + (val / 100));
            val %= 100;
            *s++ = static_cast<char>('0' + (val / 10));
            val %= 10;
        }
        if (val > 9)
        {
            *s++ = static_cast<char>('0' + (val / 10));
            val %= 10;
        }
        *s++ = static_cast<char>('0' + val);
        if (i < 3)
            *s++ = '.';
    }
    *s = 0;
    return str;
}

/**
  \brief Prints the last Winsock error (as an error or as a warning) and clears it.
  \return  false (as shipped, also for errors).
*/
// 0x82A9A8E0
bool JuiceXNet::CheckForError()
{
    int error = WSAGetLastError();
    switch (error)
    {
    case WSAEACCES:
    case WSAEFAULT:
    case WSAENOTSOCK:
    case WSAEMSGSIZE:
    case WSAENOPROTOOPT:
    case WSAEPROTONOSUPPORT:
    case WSAESOCKTNOSUPPORT:
    case WSAEAFNOSUPPORT:
    case WSAEADDRINUSE:
    case WSAEADDRNOTAVAIL:
    case WSAENETDOWN:
    case WSAENOBUFS:
    case WSAENOTCONN:
    case WSAESHUTDOWN:
    case WSAETIMEDOUT:
    case WSAECONNREFUSED:
    case WSAEHOSTUNREACH:
    case WSASYSNOTREADY:
    case WSAVERNOTSUPPORTED:
    case WSANOTINITIALISED:
    case WSASYSCALLFAILURE:
    case WSAHOST_NOT_FOUND:
    case WSANO_DATA:
#line 452
        XCORE_PRINT("Juice", "JuiceXNet: Error %d\n", error);
        WSASetLastError(0);
        break;

    case ERROR_IO_INCOMPLETE:
    case ERROR_IO_PENDING:
    case WSAEINVAL:
    case WSAEWOULDBLOCK:
    case WSAEINPROGRESS:
    case WSAEALREADY:
    case WSAECONNRESET:
    case WSAEISCONN:
    case WSAECANCELLED:
    case WSATRY_AGAIN:
#line 471
        XCORE_PRINT("Juice", "JuiceXNet: Warning %d\n", error);
        WSASetLastError(0);
        break;
    }
    return false;
}

} // namespace Juice
