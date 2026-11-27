// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameTalk 1.8.0: GameTalkProtocol, GameTalk messaging over an EasyTCP connection (DirtySock).
///
/// GameTalk shipped without debug info, so this file was rebuilt from the binary (names and comments
/// after GameTalk 4.5.4's GameTalkProtocol.cpp where the code matches; the definition order follows
/// Skate 2's GameTalk 2.5.8 lines for the functions it has, UNPROVEN for the rest).

#include "gametalk/gametalk.h"
#include "gametalk/dirtysock/gametalkprotocol.h"
#include "gametalk/dirtysock/easytcp.h"

/**
  \brief Constructor: connects to the GameTalk server, or, failing that, listens for it on the port.
  \param hostname  Host name or IP address (in text form) of the server.
  \param port      The TCP port where the GameTalk server listens.
*/
// 0x830F7000
EA::GameTalk::GameTalkProtocol::GameTalkProtocol(const char *hostname, const unsigned int port)
: IGameTalkProtocol(hostname, port),
  mBufferMsgIndex(0),
  mBufferMsgSize(0)
{
    mGameTalkReceiverFnc = NULL;
    mFlags.mPartialMsgSize = 0;

    mConnection = new EasyTCP::Connection(mReceiveBuffer, sizeof(mReceiveBuffer));
    if (mConnection)
    {
        mConnection->SetReceivedDataCallback(EasyTCP::Connection::EventCallback(OnReceivedData, this));
        mConnection->SetDisconnectedCallback(EasyTCP::Connection::EventCallback(OnDisconnected, this));
        mFlags.mShouldDisconnect = false;

        if (!mConnection->Connect(hostname, (unsigned short)port) && !mConnection->Listen((unsigned short)port))
        {
            delete mConnection;
            mConnection = NULL;
        }
    }
}

/**
  \brief Constructor: listens for the GameTalk server to connect on the port.
  \param port  The TCP port to listen on.
*/
// 0x830F7120
EA::GameTalk::GameTalkProtocol::GameTalkProtocol(const unsigned int port)
: IGameTalkProtocol(port),
  mBufferMsgIndex(0),
  mBufferMsgSize(0)
{
    mGameTalkReceiverFnc = NULL;
    mFlags.mPartialMsgSize = 0;

    mConnection = new EasyTCP::Connection(mReceiveBuffer, sizeof(mReceiveBuffer));
    if (mConnection)
    {
        mConnection->SetReceivedDataCallback(EasyTCP::Connection::EventCallback(OnReceivedData, this));
        mConnection->SetDisconnectedCallback(EasyTCP::Connection::EventCallback(OnDisconnected, this));
        mFlags.mShouldDisconnect = false;

        if (!mConnection->Listen((unsigned short)port))
        {
            delete mConnection;
            mConnection = NULL;
        }
    }
}

/**
  \brief Destructor: closes the connection.
*/
// 0x830F6C38
EA::GameTalk::GameTalkProtocol::~GameTalkProtocol()
{
    delete mConnection;
    mConnection = NULL;
}

/**
  \brief Determines whether we are connected to the GameTalk server.
  \return  true if connected.
*/
// 0x830F6CA8
bool EA::GameTalk::GameTalkProtocol::IsConnected()
{
    return mConnection->IsConnected();
}

/**
  \brief Sends a GameTalk message to the server.
  \param msg      What to send.
  \param msgSize  How much to send.
  \return         true if successful.
*/
// 0x830F6CB0
bool EA::GameTalk::GameTalkProtocol::Send(void *msg, int msgSize)
{
    if (IsConnected())
        return mConnection && mConnection->Send((const unsigned char *)msg, msgSize);

    return false;
}

/**
  \brief Heartbeat hook, called once per frame: closes the connection after a disconnection, else
         gives the network a slice of time (received data arrives through OnReceivedData).
*/
// 0x830F6D28
void EA::GameTalk::GameTalkProtocol::Poll()
{
    if (mConnection)
    {
        if (!mFlags.mShouldDisconnect)
        {
            mConnection->IdlePulse();
        }
        else
        {
            delete mConnection;
            mConnection = NULL;
        }
    }
}

/**
  \brief The connection's received-data callback: reassembles the data into messages.
  \param event       The event (the received bytes).
  \param connection  The connection.
  \param userData    The GameTalkProtocol.
*/
// 0x830F6FE8
void EA::GameTalk::GameTalkProtocol::OnReceivedData(const EasyTCP::Event &event, EasyTCP::Connection *connection, void *userData)
{
    static_cast<GameTalkProtocol *>(userData)->DigestReceivedData(event.mBytes, event.mNumBytes);
}

/**
  \brief The connection's disconnected callback: Poll closes the connection on its next call.
  \param event       The event.
  \param connection  The connection.
  \param userData    The GameTalkProtocol.
*/
// 0x830F6E00
void EA::GameTalk::GameTalkProtocol::OnDisconnected(const EasyTCP::Event &event, EasyTCP::Connection *connection, void *userData)
{
    static_cast<GameTalkProtocol *>(userData)->mFlags.mShouldDisconnect = true;
}

/**
  \brief Appends received bytes to the message buffer and hands each complete message to the
         receiver callback; an incomplete message stays at the start of the buffer. Data that would
         overflow the buffer is dropped.
  \param receivedBytes     The received bytes.
  \param numReceivedBytes  How many there are.
*/
// 0x830F6E88
void EA::GameTalk::GameTalkProtocol::DigestReceivedData(unsigned char *receivedBytes, unsigned int numReceivedBytes)
{
    if (mBufferMsgSize + numReceivedBytes <= sizeof(mBufferMessage))
    {
        USER_GAMETALK_MEMCPY(&mBufferMessage[mBufferMsgSize], receivedBytes, numReceivedBytes);
        mBufferMsgSize += numReceivedBytes;

        unsigned int msgSize = 0;
        bool gotSize = GetMessageSize(&mBufferMessage[mBufferMsgIndex], mBufferMsgSize - mBufferMsgIndex, &msgSize);
        while (msgSize <= mBufferMsgSize - mBufferMsgIndex && gotSize)
        {
            if (mGameTalkReceiverFnc)
                mGameTalkReceiverFnc(&mBufferMessage[mBufferMsgIndex], msgSize);

            mBufferMsgIndex += msgSize;
            gotSize = GetMessageSize(&mBufferMessage[mBufferMsgIndex], mBufferMsgSize - mBufferMsgIndex, &msgSize);
        }

        // Move the incomplete rest to the start of the buffer (through the second buffer: the
        // ranges may overlap).
        USER_GAMETALK_MEMCPY(mBufferMessageTemp, &mBufferMessage[mBufferMsgIndex], mBufferMsgSize - mBufferMsgIndex);
        USER_GAMETALK_MEMCPY(mBufferMessage, mBufferMessageTemp, mBufferMsgSize - mBufferMsgIndex);
        mBufferMsgSize -= mBufferMsgIndex;
        mBufferMsgIndex = 0;
    }
}

/**
  \brief Reads the size of the message at the start of the bytes: a little-endian 32-bit size of
         the message body, which follows it.
  \param receivedBytes        The bytes.
  \param numReceivedBytes     How many there are.
  \param msgSizeRequirements  [out] The size of the whole message, size word included.
  \return                     false if the size word is not complete yet.
*/
// 0x830F6DA0
bool EA::GameTalk::GameTalkProtocol::GetMessageSize(unsigned char *receivedBytes, unsigned int numReceivedBytes, unsigned int *msgSizeRequirements)
{
    if (numReceivedBytes >= sizeof(unsigned int))
    {
        *msgSizeRequirements = EndianSwap::SwapLE32(*(unsigned int *)receivedBytes) + sizeof(unsigned int);
        return true;
    }
    return false;
}
