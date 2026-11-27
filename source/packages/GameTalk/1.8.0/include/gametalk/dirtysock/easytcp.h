// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameTalk 1.8.0: EasyTCP, an easy-to-use interface to a DirtySock TCP connection, which reports
/// received data and disconnection through callbacks.
///
/// GameTalk shipped without debug info, so this header was rebuilt from the binary (the class from its
/// mangled names and code, member names in the style of GameTalk 4.5.4's EasyTCP.h; the path is Skate 2's
/// GameTalk 2.5.8 one, UNPROVEN for 1.8.0).

#ifndef GAMETALK_DIRTYSOCK_EASYTCP_H
#define GAMETALK_DIRTYSOCK_EASYTCP_H

#if defined _MSC_VER
    #pragma once
#endif

struct SocketT;

namespace EasyTCP
{

/// What happened on a connection, as passed to its callbacks: a disconnection, or data received
/// into the connection's receive buffer.
struct Event
{
    /// The kind of event.
    enum Type
    {
        kDisconnected = 0,
        kReceivedData = 1
    };

    Type mType;
    unsigned int mNumBytes;
    unsigned char *mBytes;

    // 0x830F7218
    Event(Type type, unsigned char *bytes, unsigned int numBytes)
    : mType(type),
      mNumBytes(numBytes),
      mBytes(bytes)
    {
    }
};

/// A TCP connection to the GameTalk host (or, listening, from it): connects or listens
/// synchronously, then receives through a DirtySock receive callback into the caller's buffer.
class Connection
{
public:
    /// A callback for a connection's events, with the user data passed back to it.
    struct EventCallback
    {
        void (*mFunction)(const Event &event, Connection *connection, void *userData);
        void *mUserData;

        // 0x830F7228
        EventCallback()
        : mFunction(0),
          mUserData(0)
        {
        }

        // 0x830F6BC8
        EventCallback(void (*function)(const Event &event, Connection *connection, void *userData), void *userData)
        : mFunction(function),
          mUserData(userData)
        {
        }

        // 0x830F7238
        void CallFrom(Connection *connection, const Event &event)
        {
            if (mFunction)
                mFunction(event, connection, mUserData);
        }
    };

    Connection(unsigned char *receiveBuffer, unsigned int receiveBufferSize);

    ~Connection();

    void SetTimeout_InMilliseconds(unsigned short timeOut_InMilliseconds);

    // 0x830F6BD8
    void SetDisconnectedCallback(EventCallback newCallback)
    {
        mDisconnectedCallback = newCallback;
    }

    // 0x830F6BE0
    void SetReceivedDataCallback(EventCallback newCallback)
    {
        mReceivedDataCallback = newCallback;
    }

    bool Connect(const char *hostName, unsigned short tcpPort);

    bool IsConnected() const;

    bool Listen(unsigned short tcpPort);

    void IdlePulse();

    bool Send(const unsigned char *bytes, unsigned int numToSend);

    void Disconnect();

protected:
    void AcceptConnection();

    bool LookupIPAddress(const char *hostName, unsigned int *ipAddress);

    bool ConnectToServer(unsigned int ipAddress, unsigned short tcpPort);

    bool ListenToServer(unsigned short tcpPort);

    bool SendWholeMsg(const unsigned char *bytes, unsigned int numToSend);

    bool OnReceivedDirtySockCallback();

    static int DirtySockRecvCallback(SocketT *socket, int flags, Connection *connection);

    SocketT *mSocket;
    unsigned char *mReceiveBuffer;
    unsigned int mReceiveBufferSize;
    unsigned int mTimeout : 16;          ///< DNS lookup timeout and socket callback idle rate, in milliseconds.
    unsigned int mConnectionError : 1;   ///< Set by a failed send or receive; IdlePulse then disconnects.
    EventCallback mDisconnectedCallback;
    EventCallback mReceivedDataCallback;
};

} // namespace EasyTCP

#endif // GAMETALK_DIRTYSOCK_EASYTCP_H
