// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::Socket: the small RenderWare-style socket wrapper the trap2 test API talks to the TRAP server
/// through (the host implementation is xenon/rwhostsockets.cpp).
///
/// The trap2 library shipped without debug info, so this header was rebuilt from the binary (class layout
/// and member order from the Skate 2 PDB, which the Skate 1 code matches).

#ifndef TRAPCOMM_RWSOCKETS_H
#define TRAPCOMM_RWSOCKETS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "trap2_stdint.h"
#include "xenon/private_hostsockets.h"
#include "xenon/rwhostsockets.h"

/// Boolean of the RenderWare socket layer (the Skate 2 PDB lists it for each socket unit).
typedef bool RwBool;

/// Socket types of rw::Socket::Initialize (winsock's values; names from the binary's assert texts).
#define RwSOCK_STREAM 1
#define RwSOCK_DGRAM 2

/// The error result of the socket functions (winsock's SOCKET_ERROR; checked in Socket::Select).
#define RwSOCKET_ERROR (-1)

namespace rw {

/// The directions of Socket::Shutdown (winsock's SD_ values; checked in Socket::StartupLib).
enum SocketShutdown
{
    SOCKETSHUTDOWN_RECEIVE = 0,
    SOCKETSHUTDOWN_SEND = 1,
    SOCKETSHUTDOWN_BOTH = 2
};

/// A socket address: the port and the dotted IPv4 address text.
struct SocketAddress
{
    short port;
    char address[16];
};

/// One buffer of a scattered send.
struct SocketPacket
{
    int length;
    const unsigned char *buffer;
};

/// A socket placed in caller-provided memory (Initialize, Accept): blocking or overlapped
/// send/receive, all failures returning -1 (or NULL) as winsock does.
class Socket
{
    static unsigned int m_refCount;
    rw::SocketData m_data;

    Socket(const rw::Socket &);

    Socket(const rw::SocketData &);

    ~Socket();

public:
    static unsigned int GetAlignment();

    static unsigned int GetSize();

    static rw::Socket *Initialize(void *const, unsigned int, int);

    static rw::Socket *Initialize(void *const, int);

    static bool StartupLib(rw::StartupData *const);

    static bool ShutdownLib();

    static int GetLocalAddress(rw::SocketAddress &);

    static int GetLastError();

private:
    rw::Socket &operator=(const rw::Socket &);

public:
    void Release();

    int IOControl(int, unsigned int *);

    int SetOption(int, int, const unsigned char *const, int) const;

    int Shutdown(int) const;

    int Close();

    int Bind(const rw::SocketAddress *const) const;

    int Listen(int) const;

    rw::Socket *Accept(void *const, unsigned int, rw::SocketAddress *const) const;

    rw::Socket *Accept(void *const, rw::SocketAddress *const) const;

    int Connect(const rw::SocketAddress *const) const;

    int Select(bool *, bool *, bool *, unsigned int);

    int Receive(unsigned char *const, int, int, bool);

    int ReceiveFrom(unsigned char *const, int, rw::SocketAddress *const, int, bool);

    int Send(const unsigned char *const, int, int, bool);

    int SendTo(const unsigned char *const, int, const rw::SocketAddress *const, int, bool);

    int SendScattered(const rw::SocketPacket *const, int, int, bool);

    int SendScatteredTo(const rw::SocketPacket *const, int, const rw::SocketAddress *const, int, bool);

    int WaitSend();

    int WaitReceive();

    int GetAddress(rw::SocketAddress *) const;

    // 0x831BDCB8
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    // not in the binary (placement delete, called only if a constructor threw)
    static void operator delete(void *, void *)
    {
    }
};

} // namespace rw

#endif // TRAPCOMM_RWSOCKETS_H
