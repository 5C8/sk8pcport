// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cJuiceCom: the Juice console's connection to the Juice server (connect, send, receive,
/// reconnect), on top of the game's network extension.

#include "error/juiceerrormanager.h"
#include "juicecore/juicecom.h"
#include "juicecore/juicecore.h"
#include "juicecore/juiceextension.h"
#include "juicecore/juicenetwork.h"
#include "system/juicesystemmanager.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

#include <stdio.h>
#include <string.h>

namespace Juice {

/// Console-simulator tracing of the packets sent. Off in this build: the trace call is compiled in
/// but never reached.
// A macro, defined identically in juicecom.cpp and juicemsgwriter.cpp (both are compiled in one
// bulk-build translation unit).
#define kConSimTrace 0

/**
  \brief Creates the send lock, gives the writer and reader their buffers and brings up the
         network layer.
*/
// 0x8370BF08
cJuiceCom::cJuiceCom()
{
    mMutex.Create();
    mISPConnected = 0;
    mComConnected = 0;
    mLastMsgSerial = 0;
    mTimeSinceLastDataReceived = 0;
    mDataReceivedAtTime = 0;
    mCurrentConsoleMsgSerial = 0;
    mDataReceiveTimerInitialized = false;
    InitWriter(mWriteBuffer, mkSendBufferSize, mkSendThreshold);
    InitReader(mReadBuffer, mkReadBufferSize, 0);
    InitComLayer();
}

/**
  \brief Initializes the network extension; when it comes up, starts maintaining the connection.
*/
// 0x8370C008
void cJuiceCom::InitComLayer()
{
    if (INetwork::ActiveNetExtension()->Initialize())
    {
        INetwork::ActiveNetExtension()->MaintainConn();
        mISPConnected = 1;
    }
    else
    {
        mISPConnected = 0;
    }
}

/**
  \brief Sends the messages this communicator has written.

  A successful send counts one more console message (the serial MSG_SYNC reports); a failed one
  re-establishes the connection when the extension asks for that.

  \return  The network's result (-1 on failure).
*/
// 0x8370C090
int cJuiceCom::Send()
{
    int attempt = Send(this);

    if (attempt != -1)
        mCurrentConsoleMsgSerial++;
    else if (IExtension::ActiveExtension()->GetReconnectOnSendError())
        AttemptReconnect();

    return attempt;
}

/**
  \brief Re-establishes a lost connection.

  Only once the first connection has succeeded and while the connection is not paused: pauses the
  game and retries Reconnect up to the extension's reconnect retries. When a retry connects, the
  console registers with the server again and sends MSG_SYNC with the serial of the last message
  received and the number of messages sent; when none does, Juice is disabled. The game is
  unpaused either way (twice when every retry failed).
*/
// 0x8370C118
void cJuiceCom::AttemptReconnect()
{
    if (JuiceHook::Instance()->InitialConnectionSucceded() && !JuiceHook::Instance()->IsConnectionPaused())
    {
        unsigned int tries;
        unsigned int retries;

        DebugSystem::WinPrint("Attempting reconnection\n");
        mComConnected = 0;
        DebugSystem::WinPrint("Pausing Game\n");
        IExtension::ActiveExtension()->PauseGame();
        DebugSystem::WinPrint("Game Paused\n");

        tries = IExtension::ActiveExtension()->GetReconnectRetries();

        retries = 0;
        while (retries < tries)
        {
            DebugSystem::WinPrint("Reconnect attempt %d \n", retries);
            Reconnect();

            if (mComConnected)
                break;

            retries++;
        }

        if (!mComConnected)
        {
            DebugSystem::WinPrint("Reconnection attempts failed, disabling Juice\nUnpausing");
            IExtension::ActiveExtension()->UnPauseGame();
            JuiceHook::Instance()->DisableJuice();
        }
        else if (JuiceMgrAccess::pJuiceSystemMgr)
        {
            DebugSystem::WinPrint("Reconnection Succeded, shaking hands");

            // The handshake goes through a writer of its own: this communicator's write buffer
            // may still hold the messages whose send failed.
            JuiceMsgWriter writer;
            char buff[128];

            writer.InitWriter(buff, sizeof(buff), sizeof(buff));
            JuiceMgrAccess::pJuiceSystemMgr->RegisterWithServer(JuiceMgrAccess::pJuiceSystemMgr->GetGameSessionID(), this, &writer);
            INetwork::ActiveNetExtension()->MaintainConn();

            writer.NewMsg(MSG_SYNC);
            writer.PutInt(mLastMsgSerial);
            writer.PutInt(mCurrentConsoleMsgSerial);
            writer.EndMsg();
            Send(&writer);
            DebugSystem::WinPrint("Unpausing Game");
        }

        IExtension::ActiveExtension()->UnPauseGame();
    }
}

/**
  \brief Sends what writer has written, under the send lock, as one packet whose channel is the
         console's message serial; the buffer is emptied when the send succeeded.
  \param writer  The writer whose messages go out (this communicator, or a handshake writer).
  \return        The network's result (-1 on failure), 0 when there was nothing to send.
*/
// 0x8370C3E0
int cJuiceCom::Send(JuiceMsgWriter *writer)
{
    unsigned int dataToSend = writer->WriteBufferConsumed();
    int successful = 0;

    if (dataToSend > 0)
    {
        // Lock first, then take the size again: another thread may have written meanwhile.
        writer->LockWriter();
        dataToSend = writer->WriteBufferConsumed();

        mMutex.Lock();
        successful = INetwork::ActiveNetExtension()->Send(dataToSend, mCurrentConsoleMsgSerial, writer->GetDataWriteBuffer());
        mMutex.Unlock();

        if (kConSimTrace)
            DebugSystem::WinPrint("\nCONSIM:PACKETSEND:%dBytes\n", dataToSend);

        if (successful != -1)
            writer->ResetWriteBuffer();

        INetwork::ActiveNetExtension()->MaintainConn();
        writer->UnlockWriter();
    }

    return successful;
}

/**
  \brief The write buffer has passed its warning threshold: sends it.
*/
// 0x8370C4E0
void cJuiceCom::WriteCapacityWarning()
{
    Send();
}

/**
  \brief A message is larger than the safe size: sends what is buffered and logs a Juice system
         error (except for remote file writes, which are large by design).
  \param commandID      The message's command.
  \param commandLength  Its size in bytes.
*/
// 0x8370C508
void cJuiceCom::WriteDangerousSize(Command commandID, unsigned int commandLength)
{
    if (commandID != REMOTE_FILE_WRITE)
    {
        char buff[192];

        Send();
        sprintf(buff, "JuiceCom: Dangerously large command detected.\nBytes:     %d\nSafe Size: %d\nCommand:   %d",
                commandLength, GetSafeWriteMsgSize(), commandID);
        ErrorManager::InstanceFunction()->LogJuiceSystemError(buff);
    }
}

/**
  \brief A message did not fit in the write buffer: sends what is buffered, empties the buffer
         and logs a Juice system error.
  \param commandID    The message's command.
  \param droppedData  The bytes that were dropped.
*/
// 0x8370C588
void cJuiceCom::WriteCapacityExceeded(Command commandID, unsigned int droppedData)
{
    char buff[192];

    Send();
    ResetWriteBuffer();
    sprintf(buff, "JuiceCom: Send buffer size exceeded, data dropped.\nBytes:     %d\nSafe Size: %d\nCommand:   %d",
            droppedData, GetSafeWriteMsgSize(), commandID);
    ErrorManager::InstanceFunction()->LogJuiceSystemError(buff);
}

/**
  \brief Fetches the next packet into the read buffer.

  A packet's channel carries the server's message serial, kept for MSG_SYNC. When nothing has
  arrived for longer than the extension's heartbeat time-out, the connection is re-established,
  or dropped and Juice disabled (and the console reset when automation asks for that).

  \return  The bytes received (0 when nothing arrived).
*/
// 0x8370C600
int cJuiceCom::Read()
{
    int fullPacketSize = 0;
    int msgSerial = 0;
    int len = 0;
    int unused = 0;

    if (!mDataReceiveTimerInitialized)
    {
        mDataReceivedAtTime = SystemManager::Instance()->GetCurrentSystemTime();
        mDataReceiveTimerInitialized = true;
    }

    ResetReadBuffer();
    fullPacketSize = INetwork::ActiveNetExtension()->PeekHdr(mReadBuffer);
    msgSerial = INetwork::ActiveNetExtension()->ExtractChannel(mReadBuffer);
    INetwork::ActiveNetExtension()->MaintainConn();

    if (fullPacketSize > 0)
    {
        len = INetwork::ActiveNetExtension()->Recv(mReadBuffer, &unused, fullPacketSize);
        JUICE_ASSERT(len <= mkReadBufferSize);
        LoadData(len);
        INetwork::ActiveNetExtension()->MaintainConn();

        if (msgSerial)
            mLastMsgSerial = msgSerial;

        mTimeSinceLastDataReceived = 0;
        mDataReceivedAtTime = SystemManager::Instance()->GetCurrentSystemTime();
    }
    else
    {
        mTimeSinceLastDataReceived += SystemManager::Instance()->GetTimeElapsed(mDataReceivedAtTime);

        if (mTimeSinceLastDataReceived > IExtension::ActiveExtension()->GetHeartBeatTimeOut())
        {
            DebugSystem::WinPrint("JuiceCom has not received data for %dms\nJuiceCom dropping connection\n", mTimeSinceLastDataReceived);

            if (IExtension::ActiveExtension()->GetReconnectOnReceiveTimeOut())
            {
                mTimeSinceLastDataReceived = 0;
                mDataReceivedAtTime = SystemManager::Instance()->GetCurrentSystemTime();
                AttemptReconnect();
            }
            else
            {
                DebugSystem::WinPrint("JuiceCom dropping connection\n");
                Disconnect();
                JuiceHook::Instance()->DisableJuice();

                if (SystemManager::Instance()->InAutomationMode() && SystemManager::Instance()->AutomationDisconnectReboot())
                    SystemManager::Instance()->ResetConsole();
            }
        }
    }

    return len;
}

/**
  \brief Returns the milliseconds since data last arrived, as Read counts them.
*/
// 0x8370C8F8
unsigned int cJuiceCom::GetTimeSinceDataArrival()
{
    return mTimeSinceLastDataReceived;
}

/**
  \brief Connects to the server and remembers its address for Reconnect.

  After the network's Connect, polls the connection state (maintaining the connection and
  waiting the extension's interval between polls) up to the extension's initial connection
  retries; when the retries run out, the connection is torn down.

  \param pcHost  The server's address.
  \param nPort   The server's port.
  \return        What the network's Connect returned; -1 while the network layer is down.
*/
// 0x8370C908
int cJuiceCom::Connect(const char *pcHost, int nPort)
{
    int err = -1;

    if (mISPConnected)
    {
        int retries = IExtension::ActiveExtension()->InitialConnectionRetries();
        int waitTime = IExtension::ActiveExtension()->WaitBetweenInitialConnectionRretries();

        mComConnected = 0;
        JuiceHook::Instance()->SetConnected(mComConnected);
        strcpy(mLastIP, pcHost);
        mLastPort = nPort;

        DebugSystem::WinPrint("connecting >>>>> on %s:%d\n", pcHost, nPort);
        err = INetwork::ActiveNetExtension()->Connect(pcHost, nPort);
        DebugSystem::WinPrint("JuiceCom::Connect Connect returned value %d\n", err);

        while (!IsConnected() && retries--)
        {
            IExtension::ActiveExtension()->ThreadYield(waitTime);
            INetwork::ActiveNetExtension()->MaintainConn();
            mComConnected = INetwork::ActiveNetExtension()->IsConnected();
            JuiceHook::Instance()->SetConnected(mComConnected);
        }

        // Out of retries (the post-decrement took the count below zero): give up.
        if (retries < 0)
        {
            mComConnected = 0;
            JuiceHook::Instance()->SetConnected(mComConnected);
            INetwork::ActiveNetExtension()->Disconnect();
            INetwork::ActiveNetExtension()->FreeEverything();
        }

        if (mComConnected)
        {
            mTimeSinceLastDataReceived = 0;
            mDataReceivedAtTime = SystemManager::Instance()->GetCurrentSystemTime();
        }

        DebugSystem::WinPrint("JuiceCom::Connect returned with trys left at %d\n", retries);
    }

    return err;
}

/**
  \brief Destroys the send lock.
*/
// 0x8370CBB0
cJuiceCom::~cJuiceCom()
{
    mMutex.Destroy();
}

/**
  \brief Shuts the connection down and frees the network's resources.
  \return  What the network's Disconnect returned (0 when not connected).
*/
// 0x8370CC30
int cJuiceCom::Disconnect()
{
    int ret = 0;

    if (mComConnected)
    {
        DebugSystem::WinPrint("\nJuiceCom : Shutting connection down...");
        mComConnected = 0;
        JuiceHook::Instance()->SetConnected(mComConnected);
        ret = INetwork::ActiveNetExtension()->Disconnect();
        INetwork::ActiveNetExtension()->FreeEverything();
    }

    return ret;
}

/**
  \brief Tears the network layer down.
*/
// 0x8370CCF8
void cJuiceCom::TearDownComLayer()
{
    INetwork::ActiveNetExtension()->TearDown();
}

/**
  \brief Returns whether the connection is up.
  \return  Nonzero while connected.
*/
// 0x8370CD38
const int cJuiceCom::IsConnected() const
{
    return mComConnected;
}

/**
  \brief Returns the console's MAC address, asked from the network extension on the first call.
  \return  The address without its leading '$', or "0FFFFFFDD" when the extension has none.
*/
// 0x8370CD48
const char *cJuiceCom::GetMacAddress()
{
    static const char *address = INetwork::ActiveNetExtension()->GetMac();

    if (address)
    {
        if (address[0] == '$')
            return address + 1;

        return address;
    }
    else
    {
        return "0FFFFFFDD";
    }
}

/**
  \brief Returns the console's IP address, from the network extension.
*/
// 0x8370CE28
const char *cJuiceCom::GetLocalIpAddress()
{
    const char *localIpAddress = INetwork::ActiveNetExtension()->GetLocalIpAddress();

    return localIpAddress;
}

} // namespace Juice
