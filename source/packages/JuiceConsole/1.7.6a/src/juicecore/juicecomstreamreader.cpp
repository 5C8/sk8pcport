// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceComStreamReader: a message reader whose buffer the Juice server fills in pieces, on
/// request (used for data streamed from the server, such as remote file reads).

#include "juicecore/juicecom.h"
#include "juicecore/juicecomstreamreader.h"
#include "juicecore/juicecore.h"
#include "system/juicesystemmanager.h"
#include "juicecore/juicedebugsystem.h"

#include <string.h>

namespace Juice {

/**
  \brief Creates the request lock; the reader stays unusable until InitReader.
*/
// 0x8370CE70
JuiceComStreamReader::JuiceComStreamReader()
{
    mRequestMutex.Create();
}

/**
  \brief Destroys the request lock.
*/
// 0x8370CEC8
JuiceComStreamReader::~JuiceComStreamReader()
{
    mRequestMutex.Destroy();
}

/**
  \brief Gives the reader its buffer and the communicator its data requests go through.

  By default more data is requested once less than 1/mkBufferSizeRequestRatio of the buffer is
  left unread (SetRequestThreshold changes that).

  \param pBuffer           The buffer the streamed data is collected in.
  \param size              Its size in bytes.
  \param jCom              The communicator the requests are sent through.
  \param requestDataMsgID  The command that asks the server for more data.
*/
// 0x8370CF10
void JuiceComStreamReader::InitReader(char *pBuffer, unsigned int size, cJuiceCom *jCom, Command requestDataMsgID)
{
    JuiceMsgReader::InitReader(pBuffer, size, 0);
    mJuiceCom = jCom;
    mRequestDataCommand = requestDataMsgID;
    mStreamRequestThreshold = size - size / mkBufferSizeRequestRatio;
    mReceivedRequestedStreamBytes = true;
}

/**
  \brief Starts streaming: asks the server for data.
*/
// 0x8370CF98
void JuiceComStreamReader::Enable()
{
    mEnabled = true;
    RequestData();
}

/**
  \brief Stops streaming and drops what is buffered.
*/
// 0x8370CFD0
void JuiceComStreamReader::Disable()
{
    mEnabled = false;
    ResetReadBuffer();
}

/**
  \brief Waits until length bytes are buffered, updating Juice (which receives the streamed data)
         while it waits.
  \param length   The bytes wanted.
  \param timeout  How long to wait, in milliseconds.
  \return         true once the bytes are there; false when the connection is lost or the time
                  runs out.
*/
// 0x8370D008
bool JuiceComStreamReader::HasNBytes(unsigned int length, unsigned int timeout)
{
    unsigned int timeToWait = timeout;
    unsigned int startTime = SystemManager::Instance()->GetCurrentSystemTime();
    unsigned int timeDiff = 0;
    bool gotThem = false;

    for (;;)
    {
        gotThem = JuiceMsgReader::HasNBytes(length);
        if (gotThem)
            return true;

        if (JuiceHook::Instance()->IsConnected())
            JuiceHook::Instance()->JuiceUpdate();
        else
            return false;

        timeDiff += SystemManager::Instance()->GetTimeElapsed(startTime);
        if (timeDiff > timeToWait)
            return false;
    }
}

/**
  \brief Appends streamed data to the buffer; when it would not fit behind the buffered data,
         the unread bytes are first moved to the front of the buffer.
  \param pData  The data.
  \param size   Its size in bytes (at most the buffer's free space plus the bytes already read).
*/
// 0x8370D0F0
void JuiceComStreamReader::LoadData(const char *pData, unsigned int size)
{
    JUICE_ASSERT(size <= mBufferSize - (mBufferFilledLength - mBufferCursor));

    if (mBufferFilledLength + size >= mBufferSize)
    {
        memcpy(mpBuffer, mpBuffer + mBufferCursor, mBufferFilledLength - mBufferCursor);
        mBufferFilledLength -= mBufferCursor;
        mBufferCursor = 0;
    }

    memcpy(mpBuffer + mBufferFilledLength, pData, size);
    mBufferFilledLength += size;
    mReceivedRequestedStreamBytes = true;
}

/**
  \brief Takes the streamed bytes of the communicator's current message into this reader.
*/
// 0x8370D208
void JuiceComStreamReader::Receive()
{
    unsigned int numBytes = 0;
    const char *pData = mJuiceCom->GetBytes(numBytes);

    LoadData(pData, numBytes);
}

/**
  \brief A message has been read: requests more data when the buffer runs low.
*/
// 0x8370D258
void JuiceComStreamReader::ReadEvent()
{
    RequestData();
}

/**
  \brief Asks the server for enough bytes to fill the buffer again, when streaming is on, the
         previous request has been answered and fewer than mBufferSize - mStreamRequestThreshold
         bytes are left unread.
*/
// 0x8370D280
void JuiceComStreamReader::RequestData()
{
    mRequestMutex.Lock();

    if (mEnabled && mReceivedRequestedStreamBytes &&
        mBufferFilledLength - mBufferCursor < mBufferSize - mStreamRequestThreshold)
    {
        mJuiceCom->NewMsg(mRequestDataCommand);
        mJuiceCom->PutInt(mBufferSize - (mBufferFilledLength - mBufferCursor));
        mJuiceCom->EndMsg();
        mJuiceCom->Send();
        mReceivedRequestedStreamBytes = false;
    }

    mRequestMutex.Unlock();
}

/**
  \brief Sets when more data is requested.
  \param numBytesRemaining  Data is requested once fewer than (buffer size - numBytesRemaining)
                            bytes are left unread.
*/
// 0x8370D370
void JuiceComStreamReader::SetRequestThreshold(int numBytesRemaining)
{
    mStreamRequestThreshold = numBytesRemaining;
}

} // namespace Juice
