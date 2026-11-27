// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerConnectionFactoryDirtySock: the game manager's connection factory over DirtySock (a CommUDP
/// listen socket, ProtoTunnel, and raw receiving on the socket for the packet receiver).

#ifndef FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERUTILIMPL_H
#define FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERUTILIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "commudp.h"            // CommUDPRef, ProtoTunnelRefT, SocketT: the members below need the DirtySock
#include "dirtynet.h"            // types; the bulk units that include this header before gamemanager.cpp
#include "prototunnel.h"         // (gamebrowser, playgroupmanager) do not have them yet.
#include "fesl/gamemanager/encodable.h"
#include "fesl/gamemanager/gamemanagergame.h"
#include "fesl/gamemanager/gamemanagerplayer.h"
#include "fesl/gamemanager/voipgroup.h"
#include "fesl/internal/gamemanager/gamemanagerdemangler.h"
#include "fesl/internal/gamemanager/xb360session.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/ariesudp.h"
#include "fesl/internal/heapstore.h"
#include <winsockx.h>

namespace Fesl {

class Address;
class GameManagerConnectionInfo;
class PacketReceiver;

/// Game manager connection to a peer: initialize, connect, send data, idle, connection info and
/// addresses.
class GameManagerConnection : public HeapStore
{
public:
    virtual ~GameManagerConnection();

    virtual void Initialize(int, Functor1<int> &, Functor1<int> &, Functor &, Functor1<GameManagerConnectionPacket const *> &) = 0;

    virtual void Connect(bool, GameManagerDemangler::DemangleArguments *) = 0;

    virtual void Close() = 0;

    virtual int SendData(const void *, unsigned int, bool, bool, bool) = 0;

    virtual const GameManagerConnectionInfo *GetConnectionInfo() const = 0;

    virtual const Address *GetRemoteAddress() const = 0;

    virtual const Address *GetLocalAddress() const = 0;

    virtual void Idle(unsigned long) = 0;

    virtual void IdleUnsecure(unsigned long) = 0;

    virtual bool IsReadyForData() const = 0;

    virtual void SetReadyForData(bool) = 0;
};

/// Creates the game manager connections on a listen port; also sends and receives raw packets.
class GameManagerConnectionFactory : public PacketSender, public HeapStore
{
public:
    virtual ~GameManagerConnectionFactory();

    virtual void SetListenPort(unsigned short) = 0;

    virtual unsigned short GetListenPort() const = 0;

    virtual GameManagerConnection *CreateConnection(const char *, __int64, GameManagerDemanglerType, unsigned short, const char *, bool) = 0;

    virtual void Idle(unsigned long) = 0;

    virtual void StartRawReceiving(PacketReceiver *) = 0;

    virtual void StopRawReceiving() = 0;
};

/// Encoding buffer (1200 bytes) for a game manager system packet; starts with the packet type.
class SystemPacketEncoder : public EncodingBuffer
{
public:
    SystemPacketEncoder(GameManagerPacketType type);
};

/// System packet about one player: the type, then the player ref.
class PlayerSystemPacketEncoder : public SystemPacketEncoder
{
public:
    PlayerSystemPacketEncoder(GameManagerPacketType type, int ref);
};

} // namespace Fesl

namespace Fesl {

class InternetAddress;

/// Creates the CommUDP game connections (through the tunnel when there is one) on the listen port, and sends the
/// game manager's unconnected packets from its socket.
class GameManagerConnectionFactoryDirtySock : public GameManagerConnectionFactory
{
    CommUDPRef *mDefaultListenSocket;
    unsigned short mDefaultPort;
    SocketT *mRawSocket;
    int (*mOldSocketProc)(SocketT *, int, void *);
    void *mOldSocketCallRef;
    PacketReceiver *mRawReceiver;
    ProtoTunnelRefT *mTunnelRef;

public:
    GameManagerConnectionFactoryDirtySock();

    virtual ~GameManagerConnectionFactoryDirtySock();

    virtual void SetListenPort(unsigned short defaultPort);










































































































































































    virtual unsigned short GetListenPort() const { return mDefaultPort; }  // 0x83336610

    virtual void Send(const InternetAddress *to, const void *buffer, int length);

    virtual void Idle(unsigned long millis);

    virtual void StartRawReceiving(PacketReceiver *receiver);

    virtual void StopRawReceiving();
    virtual GameManagerConnection *CreateConnection(const char *connId, __int64 userId, GameManagerDemanglerType demanglerType, unsigned short listenPort, const char *ekey, bool unsafe);

    ProtoTunnelRefT *GetTunnelRef() { return mTunnelRef; }  // 0x833373F8

private:
    /// The socket callback of raw receiving (ref is the factory).
    static int _RawReceiveCb(SocketT *sock, int flags, void *ref);

    void RawReceiveCb();
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERUTILIMPL_H
