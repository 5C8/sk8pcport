// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 socket, Xbox 360 implementation: a non-blocking Winsock TCP connection to one ad server.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "MassiveSocket.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

/**
  \brief Creates a closed socket.
*/
// 0x834B8570
CMassiveSocket::CMassiveSocket()
    : CMassiveBaseObject("CMassiveSocket"),
      m_hSocket(INVALID_SOCKET),
      m_u32Address(0),
      m_u16Port(0)
{
}

/**
  \brief Closes the socket if it is open.
*/
// 0x834B85C8
CMassiveSocket::~CMassiveSocket()
{
    if (m_hSocket != INVALID_SOCKET)
    {
        closesocket(m_hSocket);
    }
}

/**
  \brief Polls whether a pending non-blocking connect has completed (the socket is writable).
  \return Nonzero once the socket is connected; 0 while connecting or on a socket error.
*/
// 0x834B8618
int CMassiveSocket::IsConnected()
{
    fd_set writeSet;
    timeval timeout;

    FD_ZERO(&writeSet);
    FD_SET(m_hSocket, &writeSet);
    timeout.tv_sec = 0;
    timeout.tv_usec = 0;

    // A zero timeout makes select a poll.
    int iReadyCount = select(0, NULL, &writeSet, NULL, &timeout);
    if (iReadyCount != SOCKET_ERROR)
    {
        return iReadyCount > 0;
    }
    return 0;
}

/**
  \brief Sends data on the socket.
  \param pData    The bytes to send.
  \param iLength  Their count.
  \return         The number of bytes sent, or SOCKET_ERROR.
*/
// 0x834B8690
int CMassiveSocket::Send(const char *pData, int iLength)
{
    int iSent = send(m_hSocket, pData, iLength, 0);
    if (iSent == SOCKET_ERROR)
    {
        return SOCKET_ERROR;
    }
    return iSent;
}

/**
  \brief Receives data from the socket.
  \param pBuffer  Where the bytes go.
  \param iLength  The buffer size.
  \return         The number of bytes received, 0 when the server closed the connection, or SOCKET_ERROR.
*/
// 0x834B86C0
int CMassiveSocket::Receive(char *pBuffer, int iLength)
{
    int iReceived = recv(m_hSocket, pBuffer, iLength, 0);
    if (iReceived == SOCKET_ERROR)
    {
        return SOCKET_ERROR;
    }
    return iReceived;
}

/**
  \brief Logs the last Winsock error and says whether it ends the connection.
  \return 0 for a harmless error (the operation would block, the socket is already connected), 1 for a fatal one.
*/
// 0x834B86F0
int CMassiveSocket::ProcessError()
{
    int iError = WSAGetLastError();

    switch (iError)
    {
    case WSAEWOULDBLOCK:
        return 0;

    case WSAENOTSOCK:
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "%d: Invalid socket", iError);
        m_hSocket = INVALID_SOCKET;
        return 1;

    case WSAECONNABORTED:
        CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "%d: Connection Already Aborted.", iError);
        break;

    case WSAECONNRESET:
        CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "%d: Connection closed by server.", iError);
        break;

    case WSAEISCONN:
        CLog::Log(LOG_LEVEL_INFO, m_szModuleName, "%d: Socket already connected.", iError);
        return 0;

    case WSAENOTCONN:
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "%d: Not Connected.", iError);
        break;

    default:
        CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "Socket Error(%d):Unrecognized!!!.", iError);
        break;
    }
    return 1;
}

/**
  \brief Opens a non-blocking TCP socket and starts connecting it to a server.
  \param u32Address          Server IPv4 address, network order.
  \param u16Port             Server port, network order.
  \param iSendBufferSize     Socket send buffer size (SO_SNDBUF).
  \param iReceiveBufferSize  Socket receive buffer size (SO_RCVBUF).
  \return                    1 when the connect started (completion is polled with IsConnected), 0 when the socket
                             is already open, could not be created or the connect failed.
*/
// 0x834B8838
int CMassiveSocket::Connect(unsigned int u32Address, unsigned short u16Port, int iSendBufferSize,
                            int iReceiveBufferSize)
{
    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = u32Address;
    serverAddress.sin_port = u16Port;

    m_u32Address = u32Address;
    m_u16Port = u16Port;

    if (m_hSocket == INVALID_SOCKET)
    {
        m_hSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (m_hSocket == INVALID_SOCKET)
        {
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Could not create new Winsock.");
        }
        else
        {
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Created new Winsock(%d)", m_hSocket);

            unsigned long uNonBlocking = 1;
            ioctlsocket(m_hSocket, FIONBIO, &uNonBlocking);

            // Both calls return 0 on success, so a nonzero sum means one of them failed.
            int iSendResult =
                setsockopt(m_hSocket, SOL_SOCKET, SO_SNDBUF, (const char *)&iSendBufferSize, sizeof(int));
            int iReceiveResult =
                setsockopt(m_hSocket, SOL_SOCKET, SO_RCVBUF, (const char *)&iReceiveBufferSize, sizeof(int));
            if (iReceiveResult + iSendResult != 0)
            {
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName,
                          "Could not set platform level socket send/receive buffer sizes", m_hSocket);
            }

            unsigned int uSendBufferSize = 0;
            unsigned int uReceiveBufferSize = 0;
            int iOptionLength = sizeof(int);
            iSendResult = getsockopt(m_hSocket, SOL_SOCKET, SO_SNDBUF, (char *)&uSendBufferSize, &iOptionLength);
            iReceiveResult =
                getsockopt(m_hSocket, SOL_SOCKET, SO_RCVBUF, (char *)&uReceiveBufferSize, &iOptionLength);
            if (iReceiveResult + iSendResult != 0)
            {
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName,
                          "Could not get platform level socket send/receive buffer sizes", m_hSocket);
            }
            else
            {
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Send Buffer Size: %d bytes", uSendBufferSize);
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Receive Buffer Size: %d bytes", uReceiveBufferSize);
            }

            // A non-blocking connect normally fails with WSAEWOULDBLOCK, which ProcessError does not count as
            // fatal.
            if (connect(m_hSocket, (sockaddr *)&serverAddress, sizeof(serverAddress)) != SOCKET_ERROR ||
                !ProcessError())
            {
                return 1;
            }
        }
    }
    return 0;
}

/**
  \brief Closes the socket.
  \return 1 when it was closed, 0 when it was not open or closing it failed fatally.
*/
// 0x834B8A00
int CMassiveSocket::Disconnect()
{
    if (m_hSocket != INVALID_SOCKET)
    {
        int iResult = closesocket(m_hSocket);
        m_hSocket = INVALID_SOCKET;
        if (iResult != SOCKET_ERROR || !ProcessError())
        {
            return 1;
        }
    }
    else
    {
        // The binary resets the handle here too, although it is already INVALID_SOCKET.
        m_hSocket = INVALID_SOCKET;
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Can't disconnect an invalid socket");
    }
    return 0;
}

} // namespace MassiveAdClient3
