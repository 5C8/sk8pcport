// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game manager's DirtySock transport: GameManagerConnectionDirtySock (a peer link: a NetGameLink over
/// CommUDP, through the ProtoTunnel when tunnelling is on, plus an optional unsecure link), its statistics
/// (GameManagerConnectionInfoDirtySock) and GameManagerConnectionFactoryDirtySock (the default listen socket,
/// the tunnel and the raw receive hook), and the system packet encoders.

#include "commall.h"
#include "commudp.h"
#include "dirtynet.h"
#include "netgamelink.h"
#include "netgamepkt.h"
#include "prototunnel.h"
#include "fesl/debug.h"
#include "fesl/hubsingle.h"
#include "fesl/threads.h"
#include "fesl/gamemanager/gamemanagerutil.h"
#include "fesl/internal/addressimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/internal/util.h"
#include "fesl/internal/gamemanager/gamemanagerdemangler.h"
#include "fesl/internal/gamemanager/gamemanagerimpl.h"
#include "fesl/internal/gamemanager/gamemanagerutilimpl.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/communicator/plasmauser.h"
#include <stdio.h>
#include <string.h>
#include <winsockx.h>
#include <xtl.h>

/// DirtySock's socket state (private to dirtynetwin.c), up to the receive callback the raw receive hook swaps.
struct SocketT
{
    SocketT *next;
    SocketT *kill;
    int family;
    int type;
    int proto;
    char opened;
    unsigned char imported;
    unsigned char virtual_;
    unsigned char shutdown;
    unsigned int socket;
    struct sockaddr_in local;
    struct sockaddr_in remote;
    unsigned short virtualport;
    unsigned short _pad;
    int callmask;
    unsigned int calllast;
    unsigned int callidle;
    void *callref;
    int (*callback)(SocketT *, int, void *);
};

/// Largest game manager packet (SendData: the system flag byte, then at most this minus 1 bytes of data).
#ifndef GAMEMANAGER_DATA_PACKET_SIZE_MAX
#define GAMEMANAGER_DATA_PACKET_SIZE_MAX 1200
#endif

/// Largest raw UDP packet (CommUDPConstruct's maxwid).
#define GAMEMANAGER_RAW_UDP_MAX 1256
/// Size of the buffer a large NetGameLink packet (head, GAMEMANAGER_RAW_UDP_MAX of body, tail) is built in.
#define GAMEMANAGER_PACKET_BUFFER_SIZE 1280
/// The ports the tunnel carries (and SocketControl 'vadd' virtualizes): game data, then the unsecure link.
#define GAMEMANAGER_TUNNEL_PORT_FIRST 6000
#define GAMEMANAGER_UNSECURE_PORT 6003

namespace Fesl {

class GameManagerConnectionDirtySock;
/// A tunnel client id from a user id: a 32-bit hash (rotate left by 5, xor) of its decimal text.
// 0x833233B0
static int UserIdToClientId(__int64 userId)
{
    char name[32];
    sprintf(name, "%I64d", userId);

    int iChar;
    int iHash;
    int iHigh;
    for (iChar = 0, iHash = 0; name[iChar] != '\0'; iChar++)
    {
        iHigh = iHash & 0xF8000000;
        iHash <<= 5;
        iHash ^= iHigh >> 27;
        iHash ^= name[iChar];
    }

    return iHash;
}
/// Inverts every character of the key (up to keySize or its end), so a second connect try uses another key.
// 0x83323590
static void FlipKeyString(char *key, unsigned int keySize)
{
    for (unsigned int counter = 0; key[counter] != '\0' && counter < keySize; ++counter)
        // (an inverted character is never 0, so the key keeps its length)
        key[counter] = ~key[counter];

}



// 0x83322A48
void FilloutProtoTunnelInfo(ProtoTunnelInfoT *info, unsigned int remoteAddr, unsigned short remotePort, unsigned int remoteClientId)
{
    memset(info, 0, sizeof(*info));
    info->uRemoteAddr = remoteAddr;
    info->uRemotePort = remotePort;
    info->uRemoteClientId = remoteClientId;
    info->aRemotePortList[0] = GAMEMANAGER_TUNNEL_PORT_FIRST;
    info->aPortFlags[0] = 0;
    info->aRemotePortList[1] = GAMEMANAGER_TUNNEL_PORT_FIRST + 1;
    info->aPortFlags[1] = PROTOTUNNEL_PORTFLAG_ENCRYPTED;
    info->aRemotePortList[2] = GAMEMANAGER_TUNNEL_PORT_FIRST + 2;
    info->aPortFlags[2] = PROTOTUNNEL_PORTFLAG_ENCRYPTED;
    info->aRemotePortList[3] = GAMEMANAGER_UNSECURE_PORT;
    info->aPortFlags[3] = 0;
}










GameManagerConnection::~GameManagerConnection() {}  // 0x83322B08
GameManagerConnectionInfo::~GameManagerConnectionInfo() {}  // 0x83322B38
/// The statistics of a DirtySock connection (the NetGameLink's, mData) and its two addresses.
class GameManagerConnectionInfoDirtySock : public GameManagerConnectionInfo
{
public:
    virtual unsigned int GetPing() const  // 0x83336A98
    {
        return (mData != NULL) ? mData->ping : 0;
    }
    // 0x83336B00
    virtual unsigned int GetAvgLatency() const
    {
        return (mData != NULL) ? mData->late : 0;
    }
    // 0x83336B68
    virtual unsigned int GetBytesReceived() const
    {
        return (mData != NULL) ? mData->rcvd : 0;
    }
    // 0x83336BD0
    virtual unsigned int GetBytesSent() const
    {
        return (mData != NULL) ? mData->sent : 0;
    }
    // 0x83336C38
    virtual unsigned int GetBytesPerSecond() const
    {
        return (mData != NULL) ? mData->bps : 0;
    }
    // 0x83336CA0
    virtual unsigned int GetNumPacketsSent() const
    {
        return (mData != NULL) ? mData->packsent : 0;
    }
    // 0x83336D08
    virtual unsigned int GetNumPacketsReceived() const
    {
        return (mData != NULL) ? mData->packrcvd : 0;
    }
    // 0x83336D70
    virtual unsigned int GetNumPacketsLost() const
    {
        return (mData != NULL) ? mData->packlost : 0;
    }

    virtual const InternetAddress *GetRemoteAddress() const;

    virtual const InternetAddress *GetLocalAddress() const;


    // 0x83336A20
    GameManagerConnectionInfoDirtySock() : mData(NULL), mConnection(NULL)
    {
    }
    virtual ~GameManagerConnectionInfoDirtySock()  // 0x83336E28
    {
        mData = NULL;
        mConnection = NULL;
    }

    void SetDataRef(const NetGameLinkStatT *data) { mData = data; }  // 0x83338598
    void SetConnection(GameManagerConnectionDirtySock *connection) { mConnection = connection; }  // 0x83337080
    void SetRemoteAddress(const InternetAddress *address) { mRemoteAddress = *address; }  // 0x833392A8
    void SetLocalAddress(const InternetAddress *address) { mLocalAddress = *address; }  // 0x833392E0

private:
    const NetGameLinkStatT *mData;
    GameManagerConnectionDirtySock *mConnection;
    InternetAddress mRemoteAddress;
    InternetAddress mLocalAddress;
};

/// A game manager connection to one peer over DirtySock: a NetGameLink on a pair of CommUDP endpoints (A
/// listens, B connects; the server side listens on A), tunnelled to the address the demangler found, plus an
/// unsecure link on port 6003 when the title enables it. Idle drives the links; SendData sends a packet.
class GameManagerConnectionDirtySock : public GameManagerConnection, public GameManagerDemanglerListener
{
public:

    // 0x83336720
    GameManagerConnectionDirtySock(const char *connId, __int64 userId, unsigned short listenPort, GameManagerDemanglerType demanglerType, SocketT *globalSocketRef, GameManagerConnectionFactoryDirtySock *connectionFactory, const char *ekey, bool unsafe)
        : GameManagerConnection(), GameManagerDemanglerListener()
    {
        // The largest raw packet must hold the largest data packet and the NetGameLink overhead.



        // Constant: only the message pointer is tested.

        FESL_VERIFY((GAMEMANAGER_RAW_UDP_MAX >= GAMEMANAGER_DATA_PACKET_SIZE_MAX + 16) &&
            "WARNING: GAMEMANAGER_RAW_UDP_MAX needs to be at least 16 bytes larger than GAMEMANAGER_DATA_PACKET_SIZE_MAX\n");


        mConnectionFactory = connectionFactory;

        mListenPort = listenPort;
        Utilities::StringCopy(mConnId, sizeof(mConnId), connId);
        mClientId = userId;
        mDemanglerType = demanglerType;
        mGlobalSocketRef = globalSocketRef;

        mReceiveRef = 0;
        mServer = false;
        mDemanglerSessionId = -1;
        mCommRefA = NULL;
        mCommRefB = NULL;
        mNetGameLink = NULL;
        mNetGameLinkUnsecure = NULL;
        mCommRefAUnsecure = NULL;
        mCommRefBUnsecure = NULL;
        mLocalAddress = NULL;
        mRemoteAddress = NULL;
        mVirtualAddress = 0;
        mConnectStartTime = 0;
        mMissedReceive = false;
        mUnsafeDeliveries = unsafe;
        mSecondConnectTry = false;
        mReadyForData = false;

        unsigned long timeoutMS = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetGameNetworkTimeoutMS();
        mGameNetworkTimeout = timeoutMS;
        mGameNetworkWarningTimeout = timeoutMS / 2;
        mLastWarningTime = 0;
        mConnectTimeout = timeoutMS;

        if (ekey != NULL)
        {
            Utilities::StringCopy(mEKEY, sizeof(mEKEY), ekey);
        }
        else
        {
            Utilities::StringCopy(mEKEY, sizeof(mEKEY), "E_KEY");
        }
    }
    // 0x83339370
    virtual ~GameManagerConnectionDirtySock()
    {
        Close();
        mConnectCb.Clear();
        mDisconnectCb.Clear();
        mWarningCb.Clear();
        mReceiveCb.Clear();
    }

    // 0x83336ED0
    virtual void Initialize(int ref, Functor1<int> &connectCb, Functor1<int> &disconnectCb, Functor &activityWarningCb, Functor1<GameManagerConnectionPacket const *> &receiveCb)
    {
        mReceiveRef = ref;
        mConnectCb = connectCb;
        mDisconnectCb = disconnectCb;
        mWarningCb = activityWarningCb;
        mReceiveCb = receiveCb;

        mConnectionInfo.SetConnection(this);
    }
    // 0x833370B0
    virtual void Close()
    {
        if (mNetGameLink != NULL)
        {
            NetGameLinkDestroy(mNetGameLink);
            mNetGameLink = NULL;
            mCommRefA = mCommRefB = NULL;  // the link destroyed its endpoint
        }

        if (mCommRefA != NULL)
        {
            CommUDPDestroy(mCommRefA);
            mCommRefA = NULL;
        }

        if (mCommRefB != NULL)
        {
            CommUDPDestroy(mCommRefB);
            mCommRefB = NULL;
        }

        if (mNetGameLinkUnsecure != NULL)
        {
            NetGameLinkDestroy(mNetGameLinkUnsecure);
            mNetGameLinkUnsecure = NULL;
            mCommRefAUnsecure = mCommRefBUnsecure = NULL;  // the link destroyed its endpoint
        }

        if (mCommRefAUnsecure != NULL)
        {
            CommUDPDestroy(mCommRefAUnsecure);
            mCommRefAUnsecure = NULL;
        }

        if (mCommRefBUnsecure != NULL)
        {
            CommUDPDestroy(mCommRefBUnsecure);
            mCommRefBUnsecure = NULL;
        }

        // The tunnel to the peer.

        if (mConnectionFactory != NULL && mConnectionFactory->GetTunnelRef() != NULL)
        {
            if (mVirtualAddress != 0)
            {

                ProtoTunnelFree(mConnectionFactory->GetTunnelRef(), mVirtualAddress, mEKEY);
                mVirtualAddress = 0;
            }
        }

        if (mLocalAddress != NULL)
        {
            delete mLocalAddress;
            mLocalAddress = NULL;
        }

        if (mRemoteAddress != NULL)
        {
            delete mRemoteAddress;
            mRemoteAddress = NULL;
        }

        if (mDemanglerSessionId != -1)
        {
            // The demangler stops working for this connection.
            GameManagerDemangler *demangler = static_cast<GameManagerImpl *>(HubSingle::Instance()->GetGameManager())->GetGameManagerDemangler();
            demangler->RemoveListener(this);
            demangler->CancelDemangling(mDemanglerSessionId);
            mDemanglerSessionId = -1;
        }

        mReadyForData = false;
    }

    /// Connects to the peer: through the demangler first (OnDemanglingComplete connects) when there is an
    /// address and a demangler type, else directly (ConnectInternal).
    // 0x83337458
    virtual void Connect(bool server, GameManagerDemangler::DemangleArguments *args)
    {
        mServer = server;

        if (args->address != NULL && mDemanglerType != GAMEMANAGER_DEMANGLER_TYPE_NONE)
        {
            // The demangler reports to OnDemanglingComplete.
            GameManagerDemangler *demangler = static_cast<GameManagerImpl *>(HubSingle::Instance()->GetGameManager())->GetGameManagerDemangler();
            demangler->AddListener(this);

            args->type = mDemanglerType;
            args->socketHandle = mGlobalSocketRef;
            mDemanglerSessionId = demangler->StartDemangling(args);
        }
        else
        {
            mSecondConnectTry = false;
            ConnectInternal(args->address);
        }
    }

    /// The demangler's answer for this connection's session: connects to the address it found (the
    /// connection keeps a copy as its remote address); a failed demangle reports a disconnect.
    // 0x83337590
    virtual void OnDemanglingComplete(int err, int session, Address *address, void *userData)
    {
        if (session == mDemanglerSessionId)
        {
            // The session is over for the demangler.
            GameManagerDemangler *demangler = static_cast<GameManagerImpl *>(HubSingle::Instance()->GetGameManager())->GetGameManagerDemangler();
            demangler->RemoveListener(this);
            mDemanglerSessionId = -1;

            if (err == ERR_OK)
            {
                // The demangled address becomes the remote address.
                if (address != NULL)
                    mRemoteAddress = address->Clone();

                // The first connect try.
                mSecondConnectTry = false;


                ConnectInternal(address);
            }
            else
            {
                mDisconnectCb(1);
            }
        }
    }
    /// Opens the endpoints to the peer: the tunnel (if any) maps its demangled address to a virtual one, the A and
    /// B endpoints (and the unsecure pair) are built; the server listens on A and connects B, the client the other
    /// way round. IdleInternal makes the NetGameLink once an endpoint is online.
    // 0x833376D0
    void ConnectInternal(const Address *address)
    {
        // A second try waits from now.
        mConnectStartTime = Threads::Instance()->GetCurMillis();


        InternetAddress demAddress(0, 0);
        if (address != NULL && address->GetDemangledAddress()->IsValid())
        {
            demAddress = *address->GetDemangledAddress();
        }

        // Only the server side may connect without an address (it listens).
        FESL_VERIFY((mServer || address != NULL) && "No address to connect to!");

        // Through the tunnel the peer is a virtual address.
        if (mConnectionFactory->GetTunnelRef() != NULL)
        {
            unsigned int remoteClientId = UserIdToClientId(mClientId);

            ProtoTunnelInfoT info;

            FilloutProtoTunnelInfo(&info, demAddress.GetAddress(), demAddress.GetPort(), remoteClientId);

            mVirtualAddress = ProtoTunnelAlloc(mConnectionFactory->GetTunnelRef(), &info, mEKEY);



            demAddress.SetAddress(mVirtualAddress);
        }

        // The endpoints, sized by the game manager's packet queue lengths.


        mCommRefA = CommUDPConstruct(GAMEMANAGER_RAW_UDP_MAX, HubSingle::Instance()->GetGameManager()->GetMaxNumberOfIncomingPackets(), HubSingle::Instance()->GetGameManager()->GetMaxNumberOfOutgoingPackets());


        mCommRefB = CommUDPConstruct(GAMEMANAGER_RAW_UDP_MAX, HubSingle::Instance()->GetGameManager()->GetMaxNumberOfIncomingPackets(), HubSingle::Instance()->GetGameManager()->GetMaxNumberOfOutgoingPackets());

        if (ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetUnsecureChannelEnabled() == true)
        {


            mCommRefAUnsecure = CommUDPConstruct(GAMEMANAGER_RAW_UDP_MAX, HubSingle::Instance()->GetGameManager()->GetMaxNumberOfIncomingPackets(), HubSingle::Instance()->GetGameManager()->GetMaxNumberOfOutgoingPackets());


            mCommRefBUnsecure = CommUDPConstruct(GAMEMANAGER_RAW_UDP_MAX, HubSingle::Instance()->GetGameManager()->GetMaxNumberOfIncomingPackets(), HubSingle::Instance()->GetGameManager()->GetMaxNumberOfOutgoingPackets());
        }

        // CommUDP addresses: "address:local port:remote port#connection id".
        char connectAddr[256];
        char listenAddr[256];

        sprintf(listenAddr, "0.0.0.0:%i:0#%s", mListenPort, mConnId);

        unsigned int addr = demAddress.GetAddress();





        sprintf(connectAddr, "%hu.%hu.%hu.%hu:%i:%i#%s", (unsigned char)(addr >> 24), (unsigned char)(addr >> 16), (unsigned char)(addr >> 8), (unsigned char)addr, mListenPort, mListenPort, mConnId);

        char connectAddrUnsecure[256];
        char listenAddrUnsecure[256];
        sprintf(listenAddrUnsecure, "0.0.0.0:%i:0#%s", GAMEMANAGER_UNSECURE_PORT, mConnId);






        sprintf(connectAddrUnsecure, "%hu.%hu.%hu.%hu:%i:%i#%s", (unsigned char)(addr >> 24), (unsigned char)(addr >> 16), (unsigned char)(addr >> 8), (unsigned char)addr, GAMEMANAGER_UNSECURE_PORT, GAMEMANAGER_UNSECURE_PORT, mConnId);



        if (mServer)
        {
            // The server listens on A and connects B.
            CommUDPListen(mCommRefA, listenAddr);


            if (address != NULL && demAddress.IsValid())
                CommUDPConnect(mCommRefB, connectAddr);

            if (ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetUnsecureChannelEnabled() == true)
            {

                CommUDPListen(mCommRefAUnsecure, listenAddrUnsecure);


                if (address != NULL && demAddress.IsValid())
                    CommUDPConnect(mCommRefBUnsecure, connectAddrUnsecure);
            }
        }
        else
        {
            // The client listens on B and connects A.
            CommUDPListen(mCommRefB, listenAddr);


            if (address != NULL && demAddress.IsValid())
                CommUDPConnect(mCommRefA, connectAddr);

            if (ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetUnsecureChannelEnabled() == true)
            {

                CommUDPListen(mCommRefBUnsecure, listenAddrUnsecure);


                if (address != NULL && demAddress.IsValid())
                    CommUDPConnect(mCommRefAUnsecure, connectAddrUnsecure);
            }
        }
    }

    /// Drives the secure link; without the unsecure channel it also reports the connection (mConnectCb).
    // 0x83337E08
    virtual void Idle(unsigned long curMillis)
    {
        bool unsecure = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetUnsecureChannelEnabled() == true;

        IdleInternal(curMillis, mNetGameLink, mCommRefA, mCommRefB, ReceiveCb, !unsecure);
    }
    /// Drives the unsecure link once the secure link is up; it reports the connection.
    // 0x83337ED0
    virtual void IdleUnsecure(unsigned long curMillis)
    {
        bool unsecure = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetUnsecureChannelEnabled() == true;


        if (unsecure && mNetGameLink != NULL)
            // (only once the secure link exists)
            IdleInternal(curMillis, mNetGameLinkUnsecure, mCommRefAUnsecure, mCommRefBUnsecure, ReceiveCbUnsecure, true);
    }
    /// Drives one link: connected, it delivers a missed receive, updates the statistics and reports a closed link,
    /// silence or a timeout; connecting, it may retry an address pair at its other half, reports failed endpoints
    /// and makes the NetGameLink on the first endpoint online.
    // 0x83337FB0
    void IdleInternal(unsigned long curMillis, NetGameLinkRefT *&netGameLink, CommUDPRef *&commRefA, CommUDPRef *&commRefB, void (*receiveCb)(void *, int), bool callConnect)
    {
        // Connected.

        if (netGameLink != NULL)
        {
            // A receive OnReceive could not handle (Plasma was busy) is handled now.






            if (mMissedReceive)
            {


                if (NetGameLinkPeek(netGameLink, NULL) > 0)
                {
                    OnReceive(netGameLink);
                }


                mMissedReceive = false;
            }

            // The link's statistics.

            const NetGameLinkStatT *status = NetGameLinkStatus(netGameLink);
            mConnectionInfo.SetDataRef(status);

            if (!status->isopen)
            {
                Close();

                // The peer closed the link.
                mDisconnectCb(0);
                return;
            }
            else
            if (status->tick - status->rcvdlast > mGameNetworkWarningTimeout && status->rcvdlast != mLastWarningTime)
            {
                mWarningCb();
                mLastWarningTime = status->rcvdlast;
            }
            // Nothing received for the whole network timeout.
            else if (status->tick - status->rcvdlast > mGameNetworkTimeout)
            {
                Close();


                mDisconnectCb(1);
                return;
            }
        }
        // Connecting.

        else if (commRefA != NULL && commRefB != NULL)
        {
            // The endpoints' states (COMM_*).
            int commUDPStatusA = CommUDPStatus(commRefA);
            int commUDPStatusB = CommUDPStatus(commRefB);

            // Half the connect timeout gone without a connection to a tunnelled address pair: a second
            // try, at the pair's other address (external instead of internal or back) with a new tunnel
            // and new endpoints. The key is flipped so the peer's stale packets from the first try do not
            // decode.





            if (!mSecondConnectTry && mRemoteAddress != NULL && mRemoteAddress->GetType() == AddressInternetPair && curMillis > mConnectStartTime && curMillis - mConnectStartTime > mConnectTimeout / 2)
            {
                if (mConnectionFactory->GetTunnelRef() != NULL)
                {

                    ProtoTunnelFree(mConnectionFactory->GetTunnelRef(), mVirtualAddress, mEKEY);
                    mVirtualAddress = 0;
                }

                CommUDPDestroy(commRefA);
                CommUDPDestroy(commRefB);
                commRefA = commRefB = NULL;


                FlipKeyString(mEKEY, sizeof(mEKEY));

                InternetAddressPair *pair = (InternetAddressPair *)mRemoteAddress;
                if (pair->GetDemangledAddress()->GetAddress() != pair->GetExternalAddress()->GetAddress())
                {
                    pair->SetDemangledAddress(pair->GetExternalAddress());
                }
                else
                {
                    pair->SetDemangledAddress(pair->GetInternalAddress());
                }
                ConnectInternal(mRemoteAddress);


                mSecondConnectTry = true;
                commUDPStatusA = commUDPStatusB = COMM_CONNECTING;
            }
            // The whole connect timeout gone: failed.

            else
            if (curMillis > mConnectStartTime && curMillis - mConnectStartTime > mConnectTimeout)
            {

                commUDPStatusA = commUDPStatusB = COMM_FAILURE;
            }

            if (commUDPStatusA == COMM_OFFLINE && commUDPStatusB == COMM_OFFLINE)
            {
                // Both endpoints went offline.
                Close();


                mDisconnectCb(0); return;
            } else
            // Both failed.
            if (commUDPStatusA == COMM_FAILURE && commUDPStatusB == COMM_FAILURE)
            {

                Close();


                mDisconnectCb(1); return;
            } else
            // An endpoint is online.
            if (commUDPStatusA == COMM_ONLINE || commUDPStatusB == COMM_ONLINE)
            {
                // The endpoint that came online carries the NetGameLink; the other one goes. The link owns
                // its endpoint from now on.



                CommUDPRef *ref = NULL;
                if (commUDPStatusA == COMM_ONLINE)
                {
                    ref = commRefA;
                    CommUDPDestroy(commRefB);
                }
                else
                {
                    ref = commRefB;
                    CommUDPDestroy(commRefA);
                }
                commRefA = commRefB = NULL;


                netGameLink = NetGameLinkCreate(ref, 1, 0);
                NetGameLinkCallback(netGameLink, this, receiveCb);


                const NetGameLinkStatT *status = NetGameLinkStatus(netGameLink);
                mConnectionInfo.SetDataRef(status);

                // The addresses the endpoint connected through.
                SetAddressFromCommUDPRef(ref);

                if (callConnect == true)
                    // (the unsecure link connects quietly when the secure one reports)
                    mConnectCb(0);
            }
        }
    }
    // 0x833385C8
    virtual int SendData(const void *data, unsigned int dataSize, bool system, bool reliable, bool encrypted)
    {
        int result = -1;
        if (dataSize <= GAMEMANAGER_DATA_PACKET_SIZE_MAX - 1 && mNetGameLink != NULL)
        {
            // Encrypted data on the secure link, the rest on the unsecure one (if enabled).
            NetGameLinkRefT *netGameLink = NULL;
            if (encrypted == true)
                netGameLink = mNetGameLink;
            else if (ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetUnsecureChannelEnabled() == true)
                netGameLink = mNetGameLinkUnsecure;
            else
            {
                Debug::Instance()->Log("SendData: Warning: Trying to send unsecure data with unsecure channel disabled! Sending as secure.\n");
                netGameLink = mNetGameLink;
            }

            if (netGameLink == NULL)
            {
                Debug::Instance()->Logf(256, "SendData: Error: netGameLink is NULL! Data not sent! (encrypted=%d)\n", encrypted);
            }
            else
            {
                // A packet larger than a NetGamePacketT body is built in a larger buffer.

                NetGamePacketT *packet = NULL;
                if (dataSize > NETGAME_DATAPKT_DEFSIZE)
                {

                    unsigned char uPacketBuffer[GAMEMANAGER_PACKET_BUFFER_SIZE];
                    packet = (NetGamePacketT *)uPacketBuffer;
                    packet->head.len = (unsigned short)(dataSize + 1);
                    packet->head.kind = (unsigned char)(GAME_PACKET_USER + !reliable);
                    packet->body.data[0] = system ? 1 : 0;
                    memcpy(&packet->body.data[1], data, dataSize);

                    if (NetGameLinkSend(netGameLink, packet, 1) > 0)
                        result = ERR_OK;
                }
                else
                {
                    // A small packet fits a NetGamePacketT.
                    NetGamePacketT packet;
                    packet.head.len = (unsigned short)(dataSize + 1);
                    packet.head.kind = (unsigned char)(GAME_PACKET_USER + !reliable);
                    packet.body.data[0] = system ? 1 : 0;
                    memcpy(&packet.body.data[1], data, dataSize);

                    if (NetGameLinkSend(netGameLink, &packet, 1) > 0)
                        result = ERR_OK;
                }
            }
        }
        else
        {
            if (dataSize > GAMEMANAGER_DATA_PACKET_SIZE_MAX - 1)
            {

                Debug::Instance()->Logf(1024, "SendData: Error: dataSize too large! (system=%d, reliable=%d, encrypted=%d, dataSize=%d, packetSize=%d)\n", system, reliable, encrypted, dataSize, GAMEMANAGER_DATA_PACKET_SIZE_MAX - 1);
            }
        }

        return result;
    }
    // 0x833388C8
    virtual const GameManagerConnectionInfo *GetConnectionInfo() const
    {
        return (mNetGameLink != NULL) ? &mConnectionInfo : NULL;
    }
    // 0x83338928
    virtual const Address *GetLocalAddress() const
    {
        return mLocalAddress;
    }
    // 0x83338958
    virtual const Address *GetRemoteAddress() const
    {
        return mRemoteAddress;
    }
    // 0x83338988
    virtual bool IsReadyForData() const
    {
        return mReadyForData;
    }
    // 0x833389B8
    virtual void SetReadyForData(bool ready)
    {
        mReadyForData = ready;
    }

private:
    /// NetGameLink's receive callback of the secure link (data is the connection).
    // 0x833389E8
    static void ReceiveCb(void *data, int)
    {
        // (the int is unused)
        ((GameManagerConnectionDirtySock *)data)->OnReceive(((GameManagerConnectionDirtySock *)data)->mNetGameLink);
    }
    /// NetGameLink's receive callback of the unsecure link.
    // 0x83338A20
    static void ReceiveCbUnsecure(void *data, int)
    {

        ((GameManagerConnectionDirtySock *)data)->OnReceive(((GameManagerConnectionDirtySock *)data)->mNetGameLinkUnsecure);
    }
    /// Hands the link's user packets to mReceiveCb (unsafely, without Plasma's lock, if the title allows it).
    // 0x83338A58
    void OnReceive(NetGameLinkRefT *netGameLink)
    {
        // Plasma's lock; held while the listeners run.

        if (Threads::Instance()->TryEnter())
        {
            if (mReadyForData)
            {
                // Every packet waiting on the link.



                NetGamePacketT *pkt = NULL;
                unsigned char uPacketBuffer[GAMEMANAGER_PACKET_BUFFER_SIZE];
                pkt = (NetGamePacketT *)uPacketBuffer;

                while (netGameLink != NULL && NetGameLinkRecv(netGameLink, pkt, 1) != 0)
                {
                    // Only user packets carry game manager data (system flag, then the data).
                    if (pkt->head.kind == GAME_PACKET_USER || pkt->head.kind == GAME_PACKET_USER_UNRELIABLE)
                    {
                        GameManagerConnectionPacket recvPkt;
                        recvPkt.system = (pkt->body.data[0] == 1) ? true : false;
                        recvPkt.data = &pkt->body.data[1];
                        recvPkt.dataSize = pkt->head.len - 1;
                        recvPkt.unsafe = false;
                        recvPkt.ref = mReceiveRef;
                        mReceiveCb(&recvPkt);
                    }
                }
            }
            else
            {
                // Not ready: reliable user data waits; unreliable user data is dropped.
                NetGamePacketT *pktPtr;
                while (netGameLink != NULL && NetGameLinkPeek(netGameLink, &pktPtr) != 0)
                {

                    if (pktPtr->body.data[0] == 0)
                    {
                        // Game data.


                        if (pktPtr->head.kind == GAME_PACKET_USER_UNRELIABLE)
                        {
                            // Taken off the link and dropped.



                            NetGamePacketT *pkt = NULL;
                            unsigned char uPacketBuffer[GAMEMANAGER_PACKET_BUFFER_SIZE];
                            pkt = (NetGamePacketT *)uPacketBuffer;
                            NetGameLinkRecv(netGameLink, pkt, 1);




                            Debug::Instance()->Log("OnReceive() - Not ready for game data. Dropped unreliable packet\n");
                        }
                        else
                        {
                            // It waits for SetReadyForData.
                            mMissedReceive = true;
                            break;
                        }
                    }
                    else
                    {
                        // System data goes through.

                        if (pktPtr->head.kind == GAME_PACKET_USER || pktPtr->head.kind == GAME_PACKET_USER_UNRELIABLE)
                        {


                            NetGamePacketT *pkt = NULL;
                            unsigned char uPacketBuffer[GAMEMANAGER_PACKET_BUFFER_SIZE];
                            pkt = (NetGamePacketT *)uPacketBuffer;
                            NetGameLinkRecv(netGameLink, pkt, 1);





                            GameManagerConnectionPacket recvPkt;
                            recvPkt.system = (pkt->body.data[0] == 1) ? true : false;
                            recvPkt.data = &pkt->body.data[1];
                            recvPkt.dataSize = pkt->head.len - 1;



                            recvPkt.unsafe = false;
                            recvPkt.ref = mReceiveRef;
                            mReceiveCb(&recvPkt);
                        }
                    }
                }
            }
            Threads::Instance()->Leave();
        }
        else if (mUnsafeDeliveries)
        {
            if (mReadyForData)
            {
                // Unreliable game data is delivered at once (unsafe: Plasma is busy elsewhere).
                NetGamePacketT *pktPtr;
                while (netGameLink != NULL && NetGameLinkPeek(netGameLink, &pktPtr) != 0)
                {


                    if ((pktPtr->head.kind == GAME_PACKET_USER || pktPtr->head.kind == GAME_PACKET_USER_UNRELIABLE) && pktPtr->body.data[0] == 0)
                    {
                        GameManagerConnectionPacket recvPkt;
                        recvPkt.system = false;
                        recvPkt.data = &pktPtr->body.data[1];
                        recvPkt.dataSize = pktPtr->head.len - 1;
                        recvPkt.unsafe = true;
                        recvPkt.ref = mReceiveRef;
                        mReceiveCb(&recvPkt);

                        // Taken off the link only after the listener ran: the packet data stays valid while
                        // it runs.




                        NetGamePacketT *pkt = NULL;
                        unsigned char uPacketBuffer[GAMEMANAGER_PACKET_BUFFER_SIZE];
                        pkt = (NetGamePacketT *)uPacketBuffer;
                        NetGameLinkRecv(netGameLink, pkt, 1);
                    }
                    else
                    {
                        // A system packet waits for the lock.
                        mMissedReceive = true;
                        Debug::Instance()->Log("GM: Unsafe allowed, but this is a system packet.\n");
                        break;
                    }
                }
            }
            else
            {
                mMissedReceive = true;
                Debug::Instance()->Log("GM: Unsafe allowed, but not ready for data.\n");
            }
        }
        else
        {
            // Everything waits for the lock.

            mMissedReceive = true;
            Debug::Instance()->Log("GM: Message delayed because of Plasma idle call.  You may wish to enable unsafe deliveries.\n");
        }
    }
    /// Sets the connection's remote and local addresses from the endpoint that connected (through the tunnel the
    /// peer address is virtual: the physical one is the tunnel's).
    // 0x83338E88
    void SetAddressFromCommUDPRef(CommUDPRef *ref)
    {

        InternetAddress demAddress;
        demAddress.SetAddress(((::CommRef *)ref)->peerip);
        demAddress.SetPort(((::CommRef *)ref)->peerport);

        InternetAddress physicalAddress(demAddress);
        if (mConnectionFactory->GetTunnelRef() != NULL)
        {
            // Through the tunnel the peer address is virtual: the tunnel knows the real one.

            struct sockaddr physicalAddr;
            if (ProtoTunnelStatus(mConnectionFactory->GetTunnelRef(), 'vtop', demAddress.GetAddress(), &physicalAddr, sizeof(physicalAddr)) != 0)
            {
                physicalAddress.SetAddress(SockaddrInGetAddr(&physicalAddr));
                physicalAddress.SetPort(SockaddrInGetPort(&physicalAddr));
            }
        }


        mConnectionInfo.SetRemoteAddress(&physicalAddress);

        if (mRemoteAddress == NULL)
        {
            // A peer known only from the connection: its XNADDR from the physical address.


            XNADDR addr;
            IN_ADDR inaddr;
            inaddr.s_addr = physicalAddress.GetAddress();
            XNetInAddrToXnAddr(inaddr, &addr, NULL);
            mRemoteAddress = CreateXnaddrAddress(&addr, 0, NULL);
        }

        mRemoteAddress->SetDemangledAddress(&demAddress);

        // An address pair with one half unknown (zero) takes the physical address there, unless the other half
        // already is that address.

        if (mRemoteAddress->GetType() == AddressInternetPair)
        {
            InternetAddress zero(0, 0);
            InternetAddressPair *pair = (InternetAddressPair *)mRemoteAddress;

            if (*pair->GetInternalAddress() == zero && *pair->GetExternalAddress() != physicalAddress)
            {
                pair->SetInternalAddress(&physicalAddress);
            }
            else
            if (*pair->GetExternalAddress() == zero && *pair->GetInternalAddress() != physicalAddress)
            {
                pair->SetExternalAddress(&physicalAddress);
            }
        }

        // The local address: this console's XNADDR with the endpoint's port.




        XNADDR xnaddr;
        XNetGetTitleXnAddr(&xnaddr);
        mLocalAddress = CreateXnaddrAddress(&xnaddr, ((::CommRef *)ref)->hostport, NULL);

        // The local IP address for the statistics.






        InternetAddress localAddress(ServiceHubImpl::Instance()->GetLocalIPAddress(), 0);
        mConnectionInfo.SetLocalAddress(&localAddress);
    }

private:
    GameManagerConnectionFactoryDirtySock *mConnectionFactory;
    NetGameLinkRefT *mNetGameLink;
    CommUDPRef *mCommRefA;
    CommUDPRef *mCommRefB;
    NetGameLinkRefT *mNetGameLinkUnsecure;
    CommUDPRef *mCommRefAUnsecure;
    CommUDPRef *mCommRefBUnsecure;
    SocketT *mGlobalSocketRef;
    int mReceiveRef;
    Functor1<int> mConnectCb;
    Functor1<int> mDisconnectCb;
    Functor mWarningCb;
    Functor1<GameManagerConnectionPacket const *> mReceiveCb;
    GameManagerConnectionInfoDirtySock mConnectionInfo;
    char mConnId[32];
    __int64 mClientId;
    unsigned short mListenPort;
    GameManagerDemanglerType mDemanglerType;
    bool mServer;
    char mEKEY[17];
    unsigned long mGameNetworkTimeout;
    unsigned long mGameNetworkWarningTimeout;
    unsigned long mLastWarningTime;
    unsigned long mConnectTimeout;
    Address *mLocalAddress;
    Address *mRemoteAddress;
    unsigned int mVirtualAddress;
    bool mSecondConnectTry;
    int mDemanglerSessionId;
    unsigned int mConnectStartTime;
    bool mMissedReceive;
    bool mUnsafeDeliveries;
    bool mReadyForData;
};


















// 0x83322B68
const InternetAddress *GameManagerConnectionInfoDirtySock::GetRemoteAddress() const
{
    return &mRemoteAddress;
}
// 0x83322B98
const InternetAddress *GameManagerConnectionInfoDirtySock::GetLocalAddress() const
{
    return &mLocalAddress;
}






// 0x83322BC8
GameManagerConnectionFactory::~GameManagerConnectionFactory()
{
}




/// A factory without listen socket or tunnel (SetListenPort makes them); with tunnelling on, the game
/// manager's four ports are made virtual sockets ('vadd').
// 0x83322C00
GameManagerConnectionFactoryDirtySock::GameManagerConnectionFactoryDirtySock() : mDefaultListenSocket(NULL), mDefaultPort(0), mRawSocket(NULL), mOldSocketProc(NULL), mOldSocketCallRef(NULL), mTunnelRef(NULL)
{
    // Tunnelling, unless the title switched it off.
    bool useTunnel = !ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetDisableTunnelingOverride();
    if (useTunnel)
    {
        SocketControl(NULL, 'vadd', GAMEMANAGER_TUNNEL_PORT_FIRST, NULL, NULL);
        SocketControl(NULL, 'vadd', GAMEMANAGER_TUNNEL_PORT_FIRST + 1, NULL, NULL);
        SocketControl(NULL, 'vadd', GAMEMANAGER_TUNNEL_PORT_FIRST + 2, NULL, NULL);
        SocketControl(NULL, 'vadd', GAMEMANAGER_UNSECURE_PORT, NULL, NULL);
    }
}

// 0x83322D70
GameManagerConnectionFactoryDirtySock::~GameManagerConnectionFactoryDirtySock()
{
    if (mDefaultListenSocket != NULL)
        CommUDPDestroy(mDefaultListenSocket);

    if (mTunnelRef != NULL)
    {
        ProtoTunnelDestroy(mTunnelRef);
        mTunnelRef = NULL;
    }

    // The virtual ports go again.
    bool useTunnel = !ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetDisableTunnelingOverride();
    if (useTunnel)
    {
        SocketControl(NULL, 'vdel', GAMEMANAGER_TUNNEL_PORT_FIRST, NULL, NULL);
        SocketControl(NULL, 'vdel', GAMEMANAGER_TUNNEL_PORT_FIRST + 1, NULL, NULL);
        SocketControl(NULL, 'vdel', GAMEMANAGER_TUNNEL_PORT_FIRST + 2, NULL, NULL);
        SocketControl(NULL, 'vdel', GAMEMANAGER_UNSECURE_PORT, NULL, NULL);
    }
}


// 0x83322ED0
void GameManagerConnectionFactoryDirtySock::SetListenPort(unsigned short defaultPort)
{
    // The port actually bound (the default port may be taken).
    mDefaultPort = 0;


    GameManagerParameters *gmParams = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams();
    bool useTunnel = !gmParams->GetDisableTunnelingOverride();
    int maxPossiblePlayers = gmParams->GetMaxPossibleGamePlayerCount();

    // With tunnelling the tunnel's socket is the listen socket (and the raw socket); one tunnel per possible
    // player.
    if (useTunnel)
    {
        if (mTunnelRef != NULL)
        {
            ProtoTunnelDestroy(mTunnelRef);
            mTunnelRef = NULL;
        }

        mTunnelRef = ProtoTunnelCreate(maxPossiblePlayers, defaultPort);
        if (mTunnelRef == NULL)
        {
            // The default port is taken: any port.
            Debug::Instance()->Logf(256, "Failed to create default listening port %d.  Attempting random port allocation", defaultPort);
            mTunnelRef = ProtoTunnelCreate(maxPossiblePlayers, 0);
            if (mTunnelRef == NULL)
            {
                Debug::Instance()->Logf(256, "Failed to create tunnel!");
                return;
            }
        }

        // The tunnel's client id is the local user's.
        __int64 id = HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId();
        ProtoTunnelControl(mTunnelRef, 'clid', UserIdToClientId(id), 0, NULL);

        // A dedicated server game uses the server tunnel mode.

        if (gmParams->GetXb360DedicatedServerType() != GameManagerParameters::XB360_DEDICATED_SERVER_TYPE_NONE)
        {
            ProtoTunnelControl(mTunnelRef, 'mode', 2, 0, NULL);
        }
        ProtoTunnelControl(mTunnelRef, 'virt', 1, 0, NULL);
        ProtoTunnelControl(mTunnelRef, 'spam', 1, 0, NULL);

        mDefaultPort = (unsigned short)ProtoTunnelStatus(mTunnelRef, 'lprt', 0, NULL, 0);
        ProtoTunnelStatus(mTunnelRef, 'sock', 0, &mRawSocket, sizeof(mRawSocket));
    }
    else
    {
        if (mDefaultListenSocket != NULL)
            CommUDPDestroy(mDefaultListenSocket);

        char addrBuf[256];
        sprintf(addrBuf, "0.0.0.0:%i:0#DEFAULTPORT", defaultPort);

        int maxinp = HubSingle::Instance()->GetGameManager()->GetMaxNumberOfIncomingPackets();
        int maxout = HubSingle::Instance()->GetGameManager()->GetMaxNumberOfOutgoingPackets();

        mDefaultListenSocket = CommUDPConstruct(GAMEMANAGER_RAW_UDP_MAX, maxinp, maxout);

        int err = 0;

        if ((err = CommUDPListen(mDefaultListenSocket, addrBuf)) != 0)
        {
            CommUDPDestroy(mDefaultListenSocket);
            mDefaultListenSocket = CommUDPConstruct(GAMEMANAGER_RAW_UDP_MAX, maxinp, maxout);
            // The default port is taken: any port.
            sprintf(addrBuf, "0.0.0.0:0:0#DEFAULTPORT");
            err = CommUDPListen(mDefaultListenSocket, addrBuf);
        }

        if (err == 0)
        {
            // The listen socket is the raw socket; the port is the one it bound.

            struct sockaddr SockAddr;
            int len = sizeof(SockAddr);

            mRawSocket = ((::CommRef *)mDefaultListenSocket)->sockptr;
            SocketInfo(mRawSocket, 'bind', 0, &SockAddr, len);
            mDefaultPort = SockaddrInGetPort(&SockAddr);
        }
    }


    Debug::Instance()->Logf(256, "GM: GameManager listening on port %d\n", mDefaultPort);
}

/**
  \brief A DirtySock connection to the peer with the given connection id and user id (on the listen socket's
         socket, if there is one).
*/


// 0x833234A8
GameManagerConnection *GameManagerConnectionFactoryDirtySock::CreateConnection(const char *connId, __int64 userId, GameManagerDemanglerType demanglerType, unsigned short listenPort, const char *ekey, bool unsafe)
{


    GameManagerConnection *connection = new GameManagerConnectionDirtySock(connId, userId, listenPort, demanglerType, (mDefaultListenSocket != NULL) ? ((::CommRef *)mDefaultListenSocket)->sockptr : NULL, this, ekey, unsafe);

    return connection;
}


/// Sends a raw packet from the raw socket.
// 0x83323628
void GameManagerConnectionFactoryDirtySock::Send(const InternetAddress *to, const void *buffer, int length)
{
    struct sockaddr_in dest;
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = SocketHtonl(to->GetAddress());
    dest.sin_port = SocketHtons(to->GetPort());

    SocketSendto(mRawSocket, (const char *)buffer, length, 0, (struct sockaddr *)&dest, sizeof(dest));
}


/// Hooks the raw socket's receive callback (the old one is kept for StopRawReceiving).
// 0x833236C8
void GameManagerConnectionFactoryDirtySock::StartRawReceiving(PacketReceiver *receiver)
{
    mRawReceiver = receiver;
    mOldSocketProc = mRawSocket->callback;
    mOldSocketCallRef = mRawSocket->callref;
    SocketCallback(mRawSocket, CALLB_RECV, 100, this, _RawReceiveCb);
}
/// The raw socket's receive callback: RawReceiveCb under Plasma's lock (skipped when Plasma is busy).
// 0x83323740
int GameManagerConnectionFactoryDirtySock::_RawReceiveCb(SocketT *sock, int flags, void *_ref)
{
    if (Threads::Instance()->TryEnter())
    {
        ((GameManagerConnectionFactoryDirtySock *)_ref)->RawReceiveCb();
        Threads::Instance()->Leave();
    }
    return 0;
}
/// Hands every packet waiting on the raw socket to the raw receiver.
// 0x833237D8
void GameManagerConnectionFactoryDirtySock::RawReceiveCb()
{
    char data[2048];
    struct sockaddr_in fromAddr; int size;
    int addrSize = sizeof(fromAddr);
    while ((size = SocketRecvfrom(mRawSocket, data, sizeof(data), 0, (struct sockaddr *)&fromAddr, &addrSize)) > 0)
    {

        InternetAddress fromAddress;
        fromAddress.SetAddress(SocketNtohl(fromAddr.sin_addr.s_addr));
        fromAddress.SetPort(SocketNtohs(fromAddr.sin_port));
        mRawReceiver->Received(&fromAddress, data, size);
    }
}
/// Gives the raw socket its old receive callback back.
// 0x833238C8
void GameManagerConnectionFactoryDirtySock::StopRawReceiving()
{
    mRawReceiver = NULL;
    SocketCallback(mRawSocket, CALLB_RECV, 100, mOldSocketCallRef, mOldSocketProc);
}
/// Updates the tunnel.
// 0x83323918
void GameManagerConnectionFactoryDirtySock::Idle(unsigned long millis)
{
    if (mTunnelRef != NULL)
    {
        ProtoTunnelUpdate(mTunnelRef);
    }
}










/// A system packet: a GAMEMANAGER_DATA_PACKET_SIZE_MAX buffer starting with the packet type.
// 0x83323958
SystemPacketEncoder::SystemPacketEncoder(GameManagerPacketType type) : EncodingBuffer(GAMEMANAGER_DATA_PACKET_SIZE_MAX)
{
    EncodeChar((char)type);
}

// 0x833239B8
PlayerSystemPacketEncoder::PlayerSystemPacketEncoder(GameManagerPacketType type, int ref) : SystemPacketEncoder(type)
{
    EncodeSint32(ref);
}

} // namespace Fesl
