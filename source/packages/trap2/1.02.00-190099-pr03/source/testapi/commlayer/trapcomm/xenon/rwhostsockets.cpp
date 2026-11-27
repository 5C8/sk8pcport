// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xenon implementation of rw::Socket, the trap2 test API's socket wrapper, on Xbox 360 winsock
/// (XNet start-up, overlapped sends and receives).
///
/// The trap2 library shipped without debug info, so this file was rebuilt from the binary (names of
/// parameters and locals from the Skate 2 PDB where it has the function; functions in Skate 2's line
/// order, the others where the binary's emission order puts them).

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "testapi/testapi.h"
#include "../rwsockets.h"
#include "rwhostsockets.h"

// The socket layer's assert: the test API's assert hook with a fixed message. The expression text is
// evaluated and dropped, so each assert leaves it in the binary's data, just before its "Trap Assert"
// (that is where the assert expressions below come from).
#define RWS_ASSERT(condition) ((void)#condition, Trap::TestAPI::GetTestAPIOverrider()->Assert((condition), "Trap Assert"))

namespace {

/**
  \brief Converts a winsock address to an rw::SocketAddress.
  \param from  The winsock address.
  \param addr  The rw address to fill.
  \return      The length of the address text, or 0 if it could not be converted.
*/
// 0x831BDCC0
int GetSockAddr(const sockaddr_in *const from, rw::SocketAddress *const addr)
{
    RWS_ASSERT(from != 0);
    RWS_ASSERT(addr != 0);

    addr->port = from->sin_port;
    if (XNetInAddrToString(from->sin_addr, addr->address, sizeof(addr->address)) != 0)
    {
        return 0;
    }
    return strlen(addr->address);
}

/**
  \brief Converts an rw::SocketAddress (numeric IPv4 text only) to a winsock address.
  \param addr     The rw address.
  \param outAddr  The winsock address to fill.
*/
// 0x831BDD80
void SetSockAddr(const rw::SocketAddress *const addr, sockaddr_in *const outAddr)
{
    RWS_ASSERT(addr != 0);
    RWS_ASSERT(outAddr != 0);

    outAddr->sin_family = AF_INET;
    // Host names are not resolved.
    RWS_ASSERT(!isalpha(*addr->address));
    outAddr->sin_addr.s_addr = inet_addr(addr->address);
    outAddr->sin_port = addr->port;
}

} // namespace

namespace rw {

/**
  \brief The memory a socket needs (Initialize, Accept).
  \return  Its size in bytes.
*/
// 0x831BDE48
unsigned int Socket::GetSize()
{
    return sizeof(Socket);
}

/**
  \brief The alignment the memory of a socket needs.
  \return  The alignment in bytes.
*/
// 0x831BDE50
unsigned int Socket::GetAlignment()
{
    return 4;
}

/**
  \brief Creates a socket in caller-provided memory.
  \param ptr   The memory (GetSize() bytes, GetAlignment() aligned).
  \param type  RwSOCK_STREAM or RwSOCK_DGRAM (winsock's values).
  \return      The socket, or NULL if winsock could not create one.
*/
// 0x831BEE68
Socket *Socket::Initialize(void *const ptr, int type)
{
    RWS_ASSERT(ptr != 0);
    RWS_ASSERT(0 == intptr_t(ptr) % GetAlignment());
    RWS_ASSERT(m_refCount > 0);
    RWS_ASSERT(RwSOCK_DGRAM == type || RwSOCK_STREAM == type);

    SocketData socketData;
    socketData.sock = socket(AF_INET, type, 0);
    if (socketData.sock != INVALID_SOCKET)
    {
        return new (ptr) Socket(socketData);
    }
    return NULL;
}

/**
  \brief Creates a socket in caller-provided memory of a given size.
  \param ptr   The memory (GetAlignment() aligned).
  \param size  Its size (at least GetSize()).
  \param type  SOCK_STREAM or SOCK_DGRAM.
  \return      The socket, or NULL if winsock could not create one.
*/
// 0x831BEF98
Socket *Socket::Initialize(void *const ptr, unsigned int size, int type)
{
    RWS_ASSERT(size >= GetSize());
    return Initialize(ptr, type);
}

/**
  \brief Closes the socket (back in blocking mode) and its events; the memory stays the caller's.
*/
// 0x831BDE58
void Socket::Release()
{
    CloseHandle(m_data.receiveOverlapped.hEvent);
    CloseHandle(m_data.sendOverlapped.hEvent);

    if (m_data.sock != INVALID_SOCKET)
    {
        u_long nVal = 0;
        ioctlsocket(m_data.sock, FIONBIO, &nVal);
        closesocket(m_data.sock);
        m_data.sock = INVALID_SOCKET;
    }
}

/**
  \brief Starts the network stack (XNet and winsock) on the first call; later calls only count.
  \param startupData  The start-up parameters, or NULL for the defaults (security bypassed,
                      winsock 2.2).
  \return             Whether the stack is running.
*/
// 0x831BDEC8
bool Socket::StartupLib(StartupData *const startupData)
{
    RwBool result = true;

    if (m_refCount++ == 0)
    {
        // The rw shutdown codes must be winsock's (Shutdown passes them on).
        RWS_ASSERT(SOCKETSHUTDOWN_RECEIVE == SD_RECEIVE);
        RWS_ASSERT(SOCKETSHUTDOWN_SEND == SD_SEND);
        RWS_ASSERT(SOCKETSHUTDOWN_BOTH == SD_BOTH);

        if (startupData != NULL)
        {
            RWS_ASSERT(sizeof(XNetStartupParams) == startupData->xnetStartupParams.cfgSizeOfStruct);
            result = XNetStartup(&startupData->xnetStartupParams) == 0;
            if (result)
            {
                result = WSAStartup(startupData->version, &startupData->wsaData) == 0;
            }
        }
        else
        {
            XNetStartupParams xnetStartupParams = { 0 };
            xnetStartupParams.cfgSizeOfStruct = sizeof(XNetStartupParams);
            xnetStartupParams.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;
            result = XNetStartup(&xnetStartupParams) == 0;
            if (result)
            {
                StartupData data = { MAKEWORD(2, 2) };
                result = WSAStartup(data.version, &data.wsaData) == 0;
                RWS_ASSERT(data.wsaData.wVersion == data.version);
            }
        }
    }

    if (!result)
    {
        --m_refCount;
    }
    return result;
}

/**
  \brief Stops the network stack when the last user calls it.
  \return  Whether winsock and XNet shut down cleanly (true while other users remain).
*/
// 0x831BE080
bool Socket::ShutdownLib()
{
    RWS_ASSERT(m_refCount > 0);

    RwBool result = true;
    if (--m_refCount == 0)
    {
        result = WSACleanup() == 0;
        if (XNetCleanup() != 0)
        {
            result = false;
        }
    }
    return result;
}

/**
  \brief The title's own IP address (waits until XNet has one).
  \param addr  Receives the address text (the port is left as it is).
  \return      0, or -1 if XNet has no address.
*/
// 0x831BE110
int Socket::GetLocalAddress(SocketAddress &addr)
{
    RWS_ASSERT(m_refCount > 0);

    addr.address[0] = '\0';

    // Wait until XNet has acquired the address.
    XNADDR titleAddress;
    DWORD status = XNetGetTitleXnAddr(&titleAddress);
    while (status == XNET_GET_XNADDR_PENDING)
    {
        status = XNetGetTitleXnAddr(&titleAddress);
    }

    if (status != XNET_GET_XNADDR_NONE)
    {
        sprintf(addr.address, "%d.%d.%d.%d", titleAddress.ina.S_un.S_un_b.s_b1, titleAddress.ina.S_un.S_un_b.s_b2,
                titleAddress.ina.S_un.S_un_b.s_b3, titleAddress.ina.S_un.S_un_b.s_b4);
        return 0;
    }
    return -1;
}

/**
  \brief The last winsock error.
  \return  WSAGetLastError().
*/
// 0x831BE1D0
int Socket::GetLastError()
{
    RWS_ASSERT(m_refCount > 0);
    return WSAGetLastError();
}

/**
  \brief Takes over a winsock socket and creates its overlapped I/O events.
  \param data  The socket data (handle).
*/
// 0x831BE220
Socket::Socket(const SocketData &data)
: m_data(data)
{
    m_data.sendInProgress = false;
    m_data.receiveInProgress = false;
    m_data.sendOverlapped.hEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
    m_data.receiveOverlapped.hEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
}

/**
  \brief Nothing to do (Release closes the socket).
*/
// 0x831BE298
Socket::~Socket()
{
}

/**
  \brief ioctlsocket on the socket (the argument is passed by copy, a result is not returned).
  \param cmd   FIONBIO or FIONREAD.
  \param argp  The argument.
  \return      The winsock result.
*/
// 0x831BE2A0
int Socket::IOControl(int cmd, unsigned int *argp)
{
    RWS_ASSERT(FIONBIO == cmd || FIONREAD == cmd);
    RWS_ASSERT(argp != 0);
    RWS_ASSERT(m_data.sock != INVALID_SOCKET);

    u_long arg = *argp;
    return ioctlsocket(m_data.sock, cmd, &arg);
}

/**
  \brief setsockopt on the socket.
  \param level    The option level.
  \param optname  The option.
  \param optval   Its value.
  \param optlen   The value's size.
  \return         The winsock result.
*/
// 0x831BE378
int Socket::SetOption(int level, int optname, const unsigned char *const optval, int optlen) const
{
    RWS_ASSERT(optval != 0);
    return setsockopt(m_data.sock, level, optname, (const char *)optval, optlen);
}

/**
  \brief shutdown on the socket.
  \param how  SD_RECEIVE, SD_SEND or SD_BOTH.
  \return     The winsock result.
*/
// 0x831BE3E0
int Socket::Shutdown(int how) const
{
    return shutdown(m_data.sock, how);
}

/**
  \brief Closes the socket handle.
  \return  0, or -1 on failure.
*/
// 0x831BE3E8
int Socket::Close()
{
    if (closesocket(m_data.sock) == 0)
    {
        m_data.sock = INVALID_SOCKET;
        return 0;
    }
    return -1;
}

/**
  \brief Binds the socket to a local port on any interface.
  \param addr  The port (the address text is ignored), or NULL for any port.
  \return      The winsock result.
*/
// 0x831BE440
int Socket::Bind(const SocketAddress *const addr) const
{
    sockaddr_in localAddress = { 0 };
    localAddress.sin_addr.s_addr = INADDR_ANY;
    localAddress.sin_family = AF_INET;
    localAddress.sin_port = (addr != NULL) ? addr->port : 0;

    return bind(m_data.sock, (const sockaddr *)&localAddress, sizeof(localAddress));
}

/**
  \brief Makes the socket listen for connections.
  \param backlog  The queue length.
  \return         The winsock result.
*/
// 0x831BE4B0
int Socket::Listen(int backlog) const
{
    return listen(m_data.sock, backlog);
}

/**
  \brief Waits for a connection and creates its socket in caller-provided memory.
  \param ptr   The memory for the new socket (GetSize() bytes, GetAlignment() aligned).
  \param addr  Receives the peer's address (may be NULL).
  \return      The new socket, or NULL on failure.
*/
// 0x831BE4B8
Socket *Socket::Accept(void *const ptr, SocketAddress *const addr) const
{
    RWS_ASSERT(ptr != 0);
    RWS_ASSERT(0 == intptr_t(ptr) % GetAlignment());

    SOCKET sock;
    if (addr != NULL)
    {
        sockaddr_in from;
        int fromlen = sizeof(from);
        sock = accept(m_data.sock, (sockaddr *)&from, &fromlen);
        if (sock != INVALID_SOCKET)
        {
            GetSockAddr(&from, addr);
        }
    }
    else
    {
        sock = accept(m_data.sock, NULL, NULL);
    }

    if (sock != INVALID_SOCKET)
    {
        SocketData socketData;
        socketData.sock = sock;
        return new (ptr) Socket(socketData);
    }
    return NULL;
}

/**
  \brief Waits for a connection and creates its socket in caller-provided memory of a given size.
  \param ptr   The memory for the new socket (GetAlignment() aligned).
  \param size  Its size (at least GetSize()).
  \param addr  Receives the peer's address (may be NULL).
  \return      The new socket, or NULL on failure.
*/
// 0x831BE5C8
Socket *Socket::Accept(void *const ptr, unsigned int size, SocketAddress *const addr) const
{
    RWS_ASSERT(size >= GetSize());
    return Accept(ptr, addr);
}

/**
  \brief Connects the socket to a server.
  \param addr  The server's address (numeric IPv4 text and port).
  \return      The winsock result.
*/
// 0x831BE628
int Socket::Connect(const SocketAddress *const addr) const
{
    RWS_ASSERT(addr != 0);

    sockaddr_in remoteAddr = { 0 };
    SetSockAddr(addr, &remoteAddr);
    return connect(m_data.sock, (const sockaddr *)&remoteAddr, sizeof(remoteAddr));
}

/**
  \brief Waits until the socket is readable, writable or has an error.
  \param read     Receives whether it is readable (NULL: not checked).
  \param write    Receives whether it is writable (NULL: not checked).
  \param except   Receives whether it has an error (NULL: not checked).
  \param timeout  The longest wait in seconds.
  \return         The select() result.
*/
// 0x831BE6C0
int Socket::Select(bool *read, bool *write, bool *except, unsigned int timeout)
{
    fd_set readSet;
    fd_set writeSet;
    fd_set exceptSet;
    fd_set *readSetPtr = NULL;
    fd_set *writeSetPtr = NULL;
    fd_set *exceptSetPtr = NULL;

    if (read != NULL)
    {
        FD_ZERO(&readSet);
        FD_SET(m_data.sock, &readSet);
        readSetPtr = &readSet;
    }
    if (write != NULL)
    {
        FD_ZERO(&writeSet);
        FD_SET(m_data.sock, &writeSet);
        writeSetPtr = &writeSet;
    }
    if (except != NULL)
    {
        FD_ZERO(&exceptSet);
        FD_SET(m_data.sock, &exceptSet);
        exceptSetPtr = &exceptSet;
    }

    timeval time;
    time.tv_sec = timeout;
    time.tv_usec = 0;
    const int result = select(0, readSetPtr, writeSetPtr, exceptSetPtr, &time);

    if (read != NULL)
    {
        *read = FD_ISSET(m_data.sock, &readSet) != 0;
    }
    if (write != NULL)
    {
        *write = FD_ISSET(m_data.sock, &writeSet) != 0;
    }
    if (exceptSetPtr != NULL)
    {
        *except = FD_ISSET(m_data.sock, &exceptSet) != 0;
    }

    // The rw error code must be winsock's (the results are passed on).
    RWS_ASSERT(SOCKET_ERROR == RwSOCKET_ERROR);
    return result;
}

/**
  \brief Receives data, blocking or overlapped (then finished by WaitReceive).
  \param buf           Where to receive.
  \param len           Its size.
  \param flags         Unused (winsock gets no flags).
  \param asynchronous  Overlapped receive.
  \return              The bytes received, 0 while an overlapped receive is pending, or -1.
*/
// 0x831BE7F0
int Socket::Receive(unsigned char *const buf, int len, int flags, bool asynchronous)
{
    DWORD bytesReceived = 0;
    DWORD recvFlags = 0;

    RWS_ASSERT(buf != 0);
    RWS_ASSERT(len > 0);
    RWS_ASSERT(m_data.receiveInProgress == FALSE);

    m_data.bytesReceived = 0;

    // Static: an overlapped receive may still use it after the call returns.
    static WSABUF buffer;
    buffer.buf = (char *)buf;
    buffer.len = len;

    const int result = WSARecv(m_data.sock, &buffer, 1, &bytesReceived, &recvFlags,
                               asynchronous ? &m_data.receiveOverlapped : NULL, NULL);
    if (result == 0)
    {
        m_data.bytesReceived = bytesReceived;
        return bytesReceived;
    }
    if (result == SOCKET_ERROR && WSAGetLastError() == WSA_IO_PENDING)
    {
        m_data.receiveInProgress = true;
        return 0;
    }
    return -1;
}

/**
  \brief Receives a datagram, blocking or overlapped (then finished by WaitReceive).
  \param buf           Where to receive.
  \param len           Its size.
  \param addr          The sender's address is requested from winsock when this is not NULL, but
                       never stored into it (binary behavior, kept).
  \param flags         Unused (winsock gets no flags).
  \param asynchronous  Overlapped receive.
  \return              The bytes received, 0 while an overlapped receive is pending, or -1.
*/
// 0x831BE920
int Socket::ReceiveFrom(unsigned char *const buf, int len, SocketAddress *const addr, int flags, bool asynchronous)
{
    DWORD bytesReceived = 0;
    DWORD recvFlags = 0;
    sockaddr_in from;
    int fromlen = sizeof(from);
    sockaddr *fromPtr = NULL;
    int *fromlenPtr = NULL;

    RWS_ASSERT(buf != 0);
    RWS_ASSERT(len > 0);
    RWS_ASSERT(m_data.receiveInProgress == FALSE);

    m_data.bytesReceived = 0;

    // Static: an overlapped receive may still use it after the call returns.
    static WSABUF buffer;
    buffer.buf = (char *)buf;
    buffer.len = len;

    if (addr != NULL)
    {
        fromPtr = (sockaddr *)&from;
        fromlenPtr = &fromlen;
    }

    const int result = WSARecvFrom(m_data.sock, &buffer, 1, &bytesReceived, &recvFlags, fromPtr, fromlenPtr,
                                   asynchronous ? &m_data.receiveOverlapped : NULL, NULL);
    if (result == 0)
    {
        m_data.bytesReceived = bytesReceived;
        return bytesReceived;
    }
    if (result == SOCKET_ERROR && WSAGetLastError() == WSA_IO_PENDING)
    {
        m_data.receiveInProgress = true;
        return 0;
    }
    return -1;
}

/**
  \brief Sends data, blocking or overlapped (then finished by WaitSend).
  \param buf           The data.
  \param len           Its size.
  \param flags         winsock send flags.
  \param asynchronous  Overlapped send.
  \return              The bytes sent, 0 while an overlapped send is pending, or -1.
*/
// 0x831BEFF0
int Socket::Send(const unsigned char *const buf, int len, int flags, bool asynchronous)
{
    RWS_ASSERT(buf != 0);
    RWS_ASSERT(len > 0);

    SocketPacket buffer;
    buffer.buffer = buf;
    buffer.length = len;
    return SendScattered(&buffer, 1, flags, asynchronous);
}

/**
  \brief Sends a datagram, blocking or overlapped (then finished by WaitSend).
  \param buf           The data.
  \param len           Its size.
  \param addr          The receiver's address.
  \param flags         winsock send flags.
  \param asynchronous  Overlapped send.
  \return              The bytes sent, 0 while an overlapped send is pending, or -1.
*/
// 0x831BF090
int Socket::SendTo(const unsigned char *const buf, int len, const SocketAddress *const addr, int flags,
                   bool asynchronous)
{
    RWS_ASSERT(buf != 0);
    RWS_ASSERT(len > 0);

    SocketPacket buffer;
    buffer.buffer = buf;
    buffer.length = len;
    return SendScatteredTo(&buffer, 1, addr, flags, asynchronous);
}

/**
  \brief Sends several buffers as one stream, blocking or overlapped (then finished by WaitSend).
  \param buffers       The buffers.
  \param numBuffers    How many (at most SocketData::MAX_BUFFERS).
  \param flags         winsock send flags.
  \param asynchronous  Overlapped send.
  \return              The bytes sent, 0 while an overlapped send is pending, or -1.
*/
// 0x831BEA80
int Socket::SendScattered(const SocketPacket *const buffers, int numBuffers, int flags, bool asynchronous)
{
    DWORD bytesSent = 0;

    RWS_ASSERT(m_data.sendInProgress == FALSE);
    RWS_ASSERT(numBuffers <= SocketData::MAX_BUFFERS);

    m_data.bytesSent = 0;
    for (int i = 0; i < numBuffers; ++i)
    {
        m_data.sendBuffers[i].buf = (char *)buffers[i].buffer;
        m_data.sendBuffers[i].len = buffers[i].length;
    }

    const int result = WSASend(m_data.sock, m_data.sendBuffers, numBuffers, &bytesSent, flags,
                               asynchronous ? &m_data.sendOverlapped : NULL, NULL);
    if (result == 0)
    {
        m_data.bytesSent = bytesSent;
        return bytesSent;
    }
    if (result == SOCKET_ERROR && WSAGetLastError() == WSA_IO_PENDING)
    {
        m_data.sendInProgress = true;
        return 0;
    }
    return -1;
}

/**
  \brief Sends several buffers as one datagram, blocking or overlapped (then finished by WaitSend).
  \param buffers       The buffers.
  \param numBuffers    How many (at most SocketData::MAX_BUFFERS).
  \param addr          The receiver's address.
  \param flags         winsock send flags.
  \param asynchronous  Overlapped send.
  \return              The bytes sent, 0 while an overlapped send is pending, or -1.
*/
// 0x831BEBB8
int Socket::SendScatteredTo(const SocketPacket *const buffers, int numBuffers, const SocketAddress *const addr,
                            int flags, bool asynchronous)
{
    DWORD bytesSent = 0;
    sockaddr_in remoteAddr = { 0 };

    RWS_ASSERT(m_data.sendInProgress == FALSE);
    RWS_ASSERT(numBuffers <= SocketData::MAX_BUFFERS);

    m_data.bytesSent = 0;
    SetSockAddr(addr, &remoteAddr);
    for (int i = 0; i < numBuffers; ++i)
    {
        m_data.sendBuffers[i].buf = (char *)buffers[i].buffer;
        m_data.sendBuffers[i].len = buffers[i].length;
    }

    const int result = WSASendTo(m_data.sock, m_data.sendBuffers, numBuffers, &bytesSent, flags,
                                 (const sockaddr *)&remoteAddr, sizeof(remoteAddr),
                                 asynchronous ? &m_data.sendOverlapped : NULL, NULL);
    if (result == 0)
    {
        m_data.bytesSent = bytesSent;
        return bytesSent;
    }
    if (result == SOCKET_ERROR && WSAGetLastError() == WSA_IO_PENDING)
    {
        m_data.sendInProgress = true;
        return 0;
    }
    return -1;
}

/**
  \brief Waits for a pending overlapped send to finish.
  \return  The bytes the last send sent.
*/
// 0x831BED28
int Socket::WaitSend()
{
    if (m_data.sendInProgress == true)
    {
        DWORD flags = 0;
        DWORD bytes = 0;
        while (WSAWaitForMultipleEvents(1, &m_data.sendOverlapped.hEvent, FALSE, INFINITE, FALSE) != WSA_WAIT_EVENT_0)
        {
        }
        WSAGetOverlappedResult(m_data.sock, &m_data.sendOverlapped, &bytes, TRUE, &flags);
        m_data.sendInProgress = false;
        m_data.bytesSent = bytes;
    }
    return m_data.bytesSent;
}

/**
  \brief Waits for a pending overlapped receive to finish.
  \return  The bytes the last receive received.
*/
// 0x831BEDA8
int Socket::WaitReceive()
{
    if (m_data.receiveInProgress == true)
    {
        DWORD flags = 0;
        DWORD bytes = 0;
        while (WSAWaitForMultipleEvents(1, &m_data.receiveOverlapped.hEvent, FALSE, INFINITE, FALSE)
               != WSA_WAIT_EVENT_0)
        {
        }
        WSAGetOverlappedResult(m_data.sock, &m_data.receiveOverlapped, &bytes, TRUE, &flags);
        m_data.receiveInProgress = false;
        m_data.bytesReceived = bytes;
    }
    return m_data.bytesReceived;
}

/**
  \brief The socket's own address: not implemented on Xenon (asserts).
  \param addr  Unused.
  \return      -1.
*/
// 0x831BEE28
int Socket::GetAddress(SocketAddress *addr) const
{
    RWS_ASSERT(FALSE);
    return -1;
}

} // namespace rw
