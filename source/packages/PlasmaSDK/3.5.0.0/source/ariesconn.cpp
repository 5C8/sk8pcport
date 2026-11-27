// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FeslAriesConnImpl: the Aries (FESL) connection on a DirtySock ProtoAries socket, and the
/// AriesConn factory.

#include "fesl/threads.h"
#include "fesl/internal/ariesconn.h"
#include "fesl/internal/heapstore.h"

#include "protoaries.h"

namespace Fesl {

enum
{
    kDefaultActivityTimeout = 240000,   ///< ms of silence after which an idle connection is closed, if enabled.
    kConnectTimeout         = 16000     ///< ms ConnectSocket waits for the connection to be made.
};

/// Error codes of the connection, returned or reported through AriesTransportListener::ConnError.
enum
{
    kErrorConnectTimeout   = -201,  ///< The connection was not made within kConnectTimeout.
    kErrorNoSocket         = -202,  ///< There is no ProtoAries socket (ProtoAriesCreate failed).
    kErrorNotConnected     = -205,  ///< SendPacket while the connection is not made.
    kErrorConnectionClosed = -206   ///< The activity timeout passed, or DebugForceConnectionClosed was called.
};

/// ProtoAriesPeek reports changes of the connection state as packets of kind kAriesStatusKind.
enum
{
    kAriesStatusKind      = -1,
    kAriesStatusConnected = -1,
    kAriesStatusClosed    = (int)0xFEFEFEFE
};

/// Aries connection to "fesl.ea.com" on a ProtoAries socket (28 bytes, allocated through HeapStore). Idle polls
/// the socket and reports ConnMade, ConnBroken, PacketArrived and ConnError to the listener; a connect that takes
/// longer than 16 s (-201) and an idle connection past the activity timeout (-206) are errors that close the socket.
class FeslAriesConnImpl : private AriesConn, private HeapStore
{
    friend class AriesConn;     // AriesConn::Create constructs it (private constructor, private base).

    AriesTransportListener *mListener;
    ProtoAriesRefT *mAriesRef;
    unsigned long mConnectTime;
    unsigned long mActivityTimeout;
    unsigned long mLastActivityTime;
    bool mConnWasMade;
    bool mUseActivityTimeout;
    bool mDebugFoceConnectionClosed;

    /// Creates the connection's ProtoAries socket; no listener, activity timeout off.
    // 0x83257870
    FeslAriesConnImpl(unsigned int fragmentationSize)
    {
        // The socket buffer adds 128 bytes for the packet header.

        mAriesRef = ProtoAriesCreate(fragmentationSize + 128);
        mListener = NULL;
        mConnectTime = 0;
        mActivityTimeout = kDefaultActivityTimeout;
        mLastActivityTime = 0;
        mConnWasMade = false;
        mUseActivityTimeout = false;

        // Not forced closed.
        mDebugFoceConnectionClosed = false;

    }
    // 0x83257FC0
    virtual ~FeslAriesConnImpl()
    {
        ProtoAriesDestroy(mAriesRef);
        mAriesRef = NULL;
        mListener = NULL;
    }
    // 0x83257928
    virtual void SetListener(AriesTransportListener *facl)
    {
        mListener = facl;
    }
    // 0x83257958
    virtual int ConnectSocket(InternetAddress *fa, bool useSSL)
    {
        if (mAriesRef == NULL)
            return kErrorNoSocket;

        mConnectTime = Threads::Instance()->GetCurMillis();
        int result = ProtoAriesConnect(mAriesRef, "fesl.ea.com", fa->GetAddress(), fa->GetPort());
        if (useSSL)
            ProtoAriesSecure(mAriesRef, PROTOARIES_SECURE_SSL);
        return result;
    }
    // 0x83257A38
    virtual int DisconnectSocket()
    {
        mConnectTime = 0;
        mLastActivityTime = 0;
        if (mConnWasMade)
        {
            mConnWasMade = false;
            mListener->ConnBroken();
        }
        return ProtoAriesUnconnect(mAriesRef);
    }
    // 0x83257AC0
    virtual void UseActivityTimeout(unsigned long override)
    {
        mUseActivityTimeout = true;
        mActivityTimeout = kDefaultActivityTimeout;
        if (override > 0)
        {
            mActivityTimeout = override;
        }
    }

    // 0x83257B18
    virtual void DebugForceConnectionClosed()
    {
        mDebugFoceConnectionClosed = true;
    }
    /// Polls the socket: reports connects, breaks and packets to the listener; returns 0, or kErrorNoSocket.
    // 0x83257B48
    virtual int Idle(unsigned long curMillis)
    {
        // A connect or an idle connection that takes too long is closed (as is a forced close).
        if (mAriesRef == NULL)
            return kErrorNoSocket;

        ProtoAriesUpdate(mAriesRef);

        AriesPacket fap;
        char *body;
        int peekRes = ProtoAriesPeek(mAriesRef, &fap.mKind, &fap.mCode, &body);
        if (peekRes >= 0)
        {
            mConnectTime = 0;   // anything received means the connect has finished

            // A status packet or a message.
            if (fap.mKind == kAriesStatusKind)
            {
                if (fap.mCode == kAriesStatusConnected)
                {
                    if (!mConnWasMade)
                    {
                        mConnWasMade = true;
                        mListener->ConnMade();
                    }
                }
                else if (fap.mCode == kAriesStatusClosed)
                {
                    if (mConnWasMade)
                    {
                        mListener->ConnBroken();
                        mConnWasMade = false;
                    }
                }
            }
            else
            {
                if (mConnWasMade)
                {
                    fap.mBody = body;
                    fap.mSize = peekRes;
                    mListener->PacketArrived(fap);
                }
            }

            // Peek left the packet in the socket; drop it.
            ProtoAriesRecv(mAriesRef, &fap.mKind, &fap.mCode, NULL, 0);

            mLastActivityTime = curMillis;
        }

        // Connect timeout.

        if ((mConnectTime != 0) && (curMillis - mConnectTime > kConnectTimeout))
        {
            mListener->ConnError(kErrorConnectTimeout);
            DisconnectSocket();
        }

        // Activity timeout.
        if (mConnWasMade && mUseActivityTimeout && (mActivityTimeout > 0) && (curMillis - mLastActivityTime > mActivityTimeout))
        {
            mListener->ConnError(kErrorConnectionClosed);
            DisconnectSocket();
        }

        // Close forced by DebugForceConnectionClosed.
        if (mDebugFoceConnectionClosed)
        {
            mDebugFoceConnectionClosed = false;
            mListener->ConnError(kErrorConnectionClosed);
            DisconnectSocket();
        }

        // 0 even when the connection broke (the listener was told).
        return 0;
    }
    // 0x83257EF8
    virtual int SendPacket(AriesPacket *fap)
    {
        if (!mConnWasMade)
            return kErrorNotConnected;
        return ProtoAriesSend(mAriesRef, fap->mKind, fap->mCode, fap->mBody, fap->mSize);
    }
};
/**
  \brief Creates the Aries connection implementation (a FeslAriesConnImpl, allocated through HeapStore).
  \param fragmentationSize  Largest packet body.
  \return                   The connection, or NULL when out of memory.
*/
// 0x8321EE50
AriesConn *AriesConn::Create(unsigned int fragmentationSize)
{
    return new FeslAriesConnImpl(fragmentationSize);
}
// 0x8321EEC0: destroys the connection interface.
AriesConn::~AriesConn()
{
}
// 0x8321EEF8: destroys the transport interface.
AriesTransport::~AriesTransport()
{
}

} // namespace Fesl
