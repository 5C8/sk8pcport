// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameTalk 1.8.0: EasyTCP::Connection, an easy-to-use interface to a DirtySock TCP connection.
///
/// GameTalk shipped without debug info, so this file was rebuilt from the binary (names and comments
/// after GameTalk 4.5.4's EasyTCP.cpp where the code matches; the definition order follows it, UNPROVEN;
/// the asserts on the lines the binary passes). All connection maintenance runs on the game thread.

#include "gametalk/gametalk.h"
#include "gametalk/dirtysock/easytcp.h"
#include "dirtydefs.h"
#include "dirtynet.h"
#include "netconn.h"

/// SocketInfo selector: the connection status (positive when connected, 0 while connecting,
/// negative on failure).
#define EASYTCP_SOCKINFO_STATUS 'stat'










/**
  \brief Constructor (does not connect): data will be received into the given buffer; the timeout
         defaults to half a second.
  \param receiveBuffer      Where received data goes.
  \param receiveBufferSize  Its size in bytes.
*/
// 0x830F7260
EasyTCP::Connection::Connection(unsigned char *receiveBuffer, unsigned int receiveBufferSize)
: mSocket(NULL),
  mReceiveBuffer(receiveBuffer),
  mReceiveBufferSize(receiveBufferSize)
{
    mTimeout = 500;
    mConnectionError = false;
}










/**
  \brief Destructor: tears down the connection, if necessary.
*/
// 0x830F7500
EasyTCP::Connection::~Connection()
{
    Disconnect();
}










/**
  \brief Sets the timeout of host name lookups and the idle rate of the receive callback.
  \param timeOut_InMilliseconds  The timeout, in milliseconds.
*/
// 0x830F7298
void EasyTCP::Connection::SetTimeout_InMilliseconds(unsigned short timeOut_InMilliseconds)
{
    mTimeout = timeOut_InMilliseconds;
}










/**
  \brief Establishes a connection to the server on the given TCP port (synchronous: blocks until
         the connection completes or fails).
  \param hostName  The server's DNS name or IP address (in text form).
  \param tcpPort   The server's listening TCP port.
  \return          true if connected (or already connected).
*/
// 0x830F7970
bool EasyTCP::Connection::Connect(const char *hostName, unsigned short tcpPort)
{
    if (!mSocket)
    {
        unsigned int ipAddress;
        return LookupIPAddress(hostName, &ipAddress) && ConnectToServer(ipAddress, tcpPort);
    }
    return true;
}










/**
  \brief Listens on the given TCP port for the server to connect (IdlePulse accepts it).
  \param tcpPort  The TCP port to listen on.
  \return         true if listening (or already connected).
*/
// 0x830F7570
bool EasyTCP::Connection::Listen(unsigned short tcpPort)
{
    if (!mSocket)
        return ListenToServer(tcpPort);
    return true;
}










/**
  \brief Call this frequently (not necessarily every frame) to give the network system a slice of
         time; disconnects after a connection error, and accepts a connection while listening.
*/
// 0x830F7630
void EasyTCP::Connection::IdlePulse()
{
    NetConnIdle();

    if (mSocket)
    {
        if (mConnectionError)
            Disconnect();
        else if (!IsConnected())
            AcceptConnection();
    }
}









/**
  \brief Sends data to the server; a failure marks the connection broken.
  \param bytes      The payload.
  \param numToSend  The size of the payload.
  \return           true if all of it was sent.
*/
// 0x830F79F8
bool EasyTCP::Connection::Send(const unsigned char *bytes, unsigned int numToSend)
{
    if (mSocket && SendWholeMsg(bytes, numToSend))
        return true;

    mConnectionError = true;
    return false;
}









/**
  \brief Checks whether the socket is connected.
  \return  true if connected.
*/
// 0x830F72A0
bool EasyTCP::Connection::IsConnected() const
{
    return SocketInfo(mSocket, EASYTCP_SOCKINFO_STATUS, 0, NULL, 0) > 0;
}









/**
  \brief Tears down the connection, if it exists, and reports the disconnection.
*/
// 0x830F72F0
void EasyTCP::Connection::Disconnect()
{
    if (mSocket)
    {
        SocketClose(mSocket);
        Event event(Event::kDisconnected, NULL, 0);
        mSocket = NULL;
        mDisconnectedCallback.CallFrom(this, event);
    }
}









/**
  \brief Accepts a connection on the listening socket, if one is waiting, and receives on it from
         then on.
*/
// 0x830F75B0
void EasyTCP::Connection::AcceptConnection()
{
    sockaddr addr;
    int addrLen = sizeof(addr);
    USER_GAMETALK_MEMSET(&addr, 0, sizeof(addr));

    SocketT *sock = SocketAccept(mSocket, &addr, &addrLen);
    if (sock != NULL)
    {
        // The accepted socket replaces the listening one.
        mSocket = sock;
        mConnectionError = false;
        SocketCallback(sock, CALLB_RECV, mTimeout, this, (int (*)(SocketT *, int, void *))DirtySockRecvCallback);
    }
}









/**
  \brief Resolves the host name into an IP address (through a DNS lookup or by reading it as an
         address); synchronous: blocks until the answer comes, the network fails or the lookup
         times out.
  \param hostName   DNS name or IP address in text form.
  \param ipAddress  [out] The IP address.
  \return           true if successful.
*/
// 0x830F76D0
bool EasyTCP::Connection::LookupIPAddress(const char *hostName, unsigned int *ipAddress)
{
    USER_GAMETALK_ASSERT(!mSocket, "Connection already exists");

    HostentT *host = SocketLookup(hostName, mTimeout);
    bool wasSuccessful = false;

    if (host)
    {
        int success;

        for (success = 0; !success; success = host->Done(host))
            IdlePulse();

        if (success > 0)
        {
            *ipAddress = host->addr;
            wasSuccessful = true;
        }

        host->Free(host);
    }

    return wasSuccessful;
}











/**
  \brief Opens a socket listening on the given TCP port for the server to connect.
  \param tcpPort  The TCP port to listen on.
  \return         true (the bind and listen results are not checked).
*/
// 0x830F7360
bool EasyTCP::Connection::ListenToServer(unsigned short tcpPort)
{
    USER_GAMETALK_ASSERT(!mSocket, "Connection already exists");

    mSocket = SocketOpen(AF_INET, SOCK_STREAM, 0);

    sockaddr addr;
    SockaddrInit(&addr, AF_INET);
    SockaddrInSetPort(&addr, tcpPort);
    SocketBind(mSocket, &addr, sizeof(addr));
    SocketListen(mSocket, 5);

    mConnectionError = false;
    return true;
}













/**
  \brief Connects to the server at the given address and TCP port (synchronous: blocks until the
         connection completes or fails), then receives through the DirtySock callback.
  \param ipAddress  The server's IP address.
  \param tcpPort    The server's TCP port.
  \return           true if connected.
*/
// 0x830F7780
bool EasyTCP::Connection::ConnectToServer(unsigned int ipAddress, unsigned short tcpPort)
{
    USER_GAMETALK_ASSERT(!mSocket, "Connection already exists");

    mSocket = SocketOpen(AF_INET, SOCK_STREAM, 0);

    sockaddr addr;
    SockaddrInit(&addr, AF_INET);
    SockaddrInSetPort(&addr, tcpPort);
    SockaddrInSetAddr(&addr, ipAddress);
    SocketConnect(mSocket, &addr, sizeof(addr));

    // The socket is non-blocking: poll its status until the connection completes or fails.
    int success;
    do
    {
        success = SocketInfo(mSocket, EASYTCP_SOCKINFO_STATUS, 0, NULL, 0);
        IdlePulse();
    }
    while (!success);

    if (success <= 0)
    {
        // Closed without Disconnect: there was no connection to report the loss of.
        SocketClose(mSocket);
        mSocket = NULL;
        return false;
    }

    mConnectionError = false;
    SocketCallback(mSocket, CALLB_RECV, mTimeout, this, (int (*)(SocketT *, int, void *))DirtySockRecvCallback);
    return true;
}







/**
  \brief Sends all of the given data, as long as the socket stays connected.
  \param bytes      The data to send.
  \param numToSend  How much data to send.
  \return           true if all data was sent; false on a network error or a lost connection.
*/
// 0x830F78A8
bool EasyTCP::Connection::SendWholeMsg(const unsigned char *bytes, unsigned int numToSend)
{
    USER_GAMETALK_ASSERT(mSocket, "No Connection");

    unsigned int totalSent = 0;
    while (totalSent < numToSend)
    {
        const int numSent = SocketSendto(mSocket, (const char *)bytes + totalSent, numToSend - totalSent, 0, NULL, 0);
        if (numSent > 0)
            totalSent += numSent;
        else if (numSent < SOCKERR_NONE)
            break;

        IdlePulse();
        if (!SocketInfo(mSocket, EASYTCP_SOCKINFO_STATUS, 0, NULL, 0))
            break;
    }
    return totalSent == numToSend;
}






































/**
  \brief Receives what the socket has into the receive buffer and passes it to the received-data
         callback; a receive error marks the connection broken.
  \return  false on a receive error, or when there is no usable connection.
*/
// 0x830F7410
bool EasyTCP::Connection::OnReceivedDirtySockCallback()
{
    if (!mSocket || mConnectionError)
        return false;

    bool success = true;
    const int numReceived = SocketRecvfrom(mSocket, (char *)mReceiveBuffer, mReceiveBufferSize, 0, NULL, NULL);
    if (numReceived > 0)
    {
        USER_GAMETALK_ASSERT((unsigned int)numReceived <= mReceiveBufferSize, "Buffer is too small for data");
    }
    else if (numReceived < SOCKERR_NONE)
    {
        success = false;
        mConnectionError = true;
    }

    if (numReceived > 0)
    {
        Event event(Event::kReceivedData, mReceiveBuffer, numReceived);
        mReceivedDataCallback.CallFrom(this, event);
    }
    return success;
}

/**
  \brief The DirtySock receive callback of the connection's socket.
  \param socket      The socket.
  \param flags       The callback reason (CALLB_RECV).
  \param connection  The connection the socket belongs to.
  \return            0.
*/
// 0x830F7588
int EasyTCP::Connection::DirtySockRecvCallback(SocketT *socket, int flags, Connection *connection)
{
    connection->OnReceivedDirtySockCallback();
    return 0;
}
