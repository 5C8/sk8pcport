// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceMsgWriter: builds the messages sent to the Juice server.
///
/// A message is a 4-byte length, a 4-byte Command id and the payload, all little-endian (the
/// server is a PC). The length is reserved by NewMsg and filled in by EndMsg. Data that does not
/// fit is dropped: the message being written is rolled back, the buffer marked overfilled and the
/// loss reported through WriteCapacityExceeded once the message ends.

#include "juicecore/juicemsgwriter.h"
#include "juicecore/juicenetwork.h"
#include "threading/juicethreadmanager.h"
#include "juicecore/juicedebugsystem.h"

#include <string.h>

namespace Juice {

/// Console-simulator tracing of the messages sent. Off in this build: the trace calls are
/// compiled in but never reached.
// A macro, defined identically in juicecom.cpp and juicemsgwriter.cpp (both are compiled in one
// bulk-build translation unit).
#define kConSimTrace 0

/**
  \brief Creates the writer's lock; the writer stays unusable until InitWriter.
*/
// 0x837145D0
JuiceMsgWriter::JuiceMsgWriter()
: mInitialized(false)
{
    mWriterMutex.Create();
}

/**
  \brief Destroys the writer's lock.
*/
// 0x83714628
JuiceMsgWriter::~JuiceMsgWriter()
{
    mWriterMutex.Destroy();
}

/**
  \brief Hands the writer its buffer. The first INetwork::JUICE_PACKET_HDR_SIZE bytes are left
         for the network packet header (INetwork::PackBuffer writes it in front of the data).
  \param pBuffer  The buffer, packet header included.
  \param size     Its size in bytes.
  \param warning  Fill level from which WriteCapacityWarning is called; messages longer than
                  size minus this level are reported through WriteDangerousSize.
*/
// 0x83714668
void JuiceMsgWriter::InitWriter(char *pBuffer, unsigned int size, unsigned int warning)
{
    mpBuffer = pBuffer + INetwork::JUICE_PACKET_HDR_SIZE;
    mpHeader = pBuffer;
    mBuffSize = size - INetwork::JUICE_PACKET_HDR_SIZE;
    mMsgStart = 0;
    mNewCommandLength = 0;
    mMessageLength = 0;
    mFillWarningThreshold = warning;
    mDroppedDataSize = 0;
    mInitialized = true;
    mRecordingMsg = false;
    mBufferOverFilled = false;
    mCurrentCommand = NO_MESSAGE;
    mOverFillCommand = NO_MESSAGE;
}

/**
  \brief Starts a message: takes the writer's lock (held until EndMsg), reserves the length and
         writes the command id.
  \param msgType  The message's command.
*/
// 0x83714720
void JuiceMsgWriter::NewMsg(Command msgType)
{
    JUICE_ASSERT(mInitialized);
    mWriterMutex.Lock();
    JUICE_ASSERT(mRecordingMsg == false);
    mRecordingMsg = true;
    mMsgStart = mMessageLength;
    mCurrentCommand = msgType;

    // Only 4 bytes are checked for the 8 of the header; PutInt checks the length on its own.
    if (!mBufferOverFilled && WriteBufferRemaining() >= 4)
    {
        PutInt(0);  // the length, filled in by EndMsg

        int data = msgType;
        mpBuffer[mMessageLength++] = static_cast<char>(data);
        mpBuffer[mMessageLength++] = static_cast<char>(data >> 8);
        mpBuffer[mMessageLength++] = static_cast<char>(data >> 16);
        mpBuffer[mMessageLength++] = static_cast<char>(data >> 24);
        mNewCommandLength += 4;

        ThreadManager::Instance()->HookHit();
        if (kConSimTrace)
            DebugSystem::WinPrint("\nCONSIM:MSGSEND:%d:", msgType);
    }
    else
    {
        CapacityExceeded(8);
    }
}

/**
  \brief Ends the message started by NewMsg: writes its length, releases the lock and reports a
         dropped message, a message too big to be safe or a buffer past the warning level.
*/
// 0x83714908
void JuiceMsgWriter::EndMsg()
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT(mRecordingMsg == true);

    // Kept for the reports below: the members change once the message is closed.
    unsigned int thisCommandsLength;
    Command thisCommandID;
    thisCommandID = mCurrentCommand;
    thisCommandsLength = mNewCommandLength;

    if (!mBufferOverFilled)
    {
        mpBuffer[mMsgStart++] = static_cast<char>(mNewCommandLength);
        mpBuffer[mMsgStart++] = static_cast<char>(mNewCommandLength >> 8);
        mpBuffer[mMsgStart++] = static_cast<char>(mNewCommandLength >> 16);
        mpBuffer[mMsgStart++] = static_cast<char>(mNewCommandLength >> 24);
    }

    mRecordingMsg = false;
    mNewCommandLength = 0;
    if (kConSimTrace)
        DebugSystem::WinPrint("%dBytes\n", mNewCommandLength);
    mWriterMutex.Unlock();

    if (mBufferOverFilled)
        WriteCapacityExceeded(mOverFillCommand, mDroppedDataSize);
    if (thisCommandsLength > mBuffSize - mFillWarningThreshold)
        WriteDangerousSize(thisCommandID, thisCommandsLength);
    if (mMessageLength >= mFillWarningThreshold)
        WriteCapacityWarning();
}

/**
  \brief Reports data dropped because the buffer was full, and breaks.
  \param commandID    The command whose message overflowed first.
  \param droppedData  The bytes dropped.
*/
// 0x83714B38
void JuiceMsgWriter::WriteCapacityExceeded(Command commandID, unsigned int droppedData)
{
    DebugSystem::WinPrint("JuiceMsgWriter: Error exceeded capacity; command %d, length %d\n",
                          commandID, droppedData);
    DebugSystem::Break();
}

/**
  \brief Reports a message longer than GetSafeWriteMsgSize, and breaks.
  \param commandID      The message's command.
  \param commandLength  Its length.
*/
// 0x83714B78
void JuiceMsgWriter::WriteDangerousSize(Command commandID, unsigned int commandLength)
{
    DebugSystem::WinPrint("JuiceMsgWriter: Error unsafe message size; command %d, length %d\n",
                          commandID, commandLength);
    DebugSystem::Break();
}

/**
  \return  The longest message that does not trigger WriteDangerousSize.
*/
// 0x83714BB8
int JuiceMsgWriter::GetSafeWriteMsgSize()
{
    return mBuffSize - mFillWarningThreshold;
}

/**
  \brief Appends a 32-bit integer (little-endian) to the current message.
*/
// 0x83714BD8
void JuiceMsgWriter::PutInt(int data)
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT(mRecordingMsg == true);

    if (!mBufferOverFilled && WriteBufferRemaining() >= 4)
    {
        mpBuffer[mMessageLength++] = static_cast<char>(data);
        mpBuffer[mMessageLength++] = static_cast<char>(data >> 8);
        mpBuffer[mMessageLength++] = static_cast<char>(data >> 16);
        mpBuffer[mMessageLength++] = static_cast<char>(data >> 24);
        mNewCommandLength += 4;
    }
    else
    {
        CapacityExceeded(4);
    }
}

/**
  \brief Appends one character to the current message.
*/
// 0x83714D38
void JuiceMsgWriter::PutChar(char data)
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT(mRecordingMsg == true);

    if (!mBufferOverFilled && WriteBufferRemaining() >= 1)
    {
        mpBuffer[mMessageLength++] = data;
        mNewCommandLength++;
    }
    else
    {
        CapacityExceeded(1);
    }
}

/**
  \brief Appends a float to the current message: its bit pattern, little-endian.
*/
// 0x83714DF8
void JuiceMsgWriter::PutFloat(float data)
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT(mRecordingMsg == true);

    if (!mBufferOverFilled && WriteBufferRemaining() >= 4)
    {
        union
        {
            float f;
            int i;
        } bits;
        bits.f = data;
        mpBuffer[mMessageLength++] = static_cast<char>(bits.i);
        mpBuffer[mMessageLength++] = static_cast<char>(bits.i >> 8);
        mpBuffer[mMessageLength++] = static_cast<char>(bits.i >> 16);
        mpBuffer[mMessageLength++] = static_cast<char>(bits.i >> 24);
        mNewCommandLength += 4;
    }
    else
    {
        CapacityExceeded(4);
    }
}

/**
  \brief Appends a string with its terminating zero to the current message; NULL is written as
         an empty string.
*/
// 0x83714F60
void JuiceMsgWriter::PutString(const char *string)
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT(mRecordingMsg == true);

    int length = 1;
    if (string != NULL)
    {
        length += strlen(string);
        if (!mBufferOverFilled && WriteBufferRemaining() >= length)
        {
            memcpy(&mpBuffer[mMessageLength], string, length);
            mMessageLength += length;
            mNewCommandLength += length;
            return;
        }
    }
    else if (!mBufferOverFilled && WriteBufferRemaining() >= length)
    {
        mpBuffer[mMessageLength] = '\0';
        mMessageLength += length;
        mNewCommandLength += length;
        return;
    }

    CapacityExceeded(length);
}

/**
  \brief Appends a block of bytes, preceded by its length, to the current message.
*/
// 0x837150D0
void JuiceMsgWriter::PutBytes(unsigned int length, const char *data)
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT(mRecordingMsg == true);

    PutInt(length);
    if (!mBufferOverFilled && WriteBufferRemaining() >= static_cast<int>(length))
    {
        memcpy(&mpBuffer[mMessageLength], data, length);
        mMessageLength += length;
        mNewCommandLength += length;
    }
    else
    {
        CapacityExceeded(length);
    }
}

/**
  \brief Appends bytes as they are, outside NewMsg/EndMsg (it takes the lock itself), e.g. a
         message already built elsewhere.
*/
// 0x837151B0
void JuiceMsgWriter::PutRawBytes(unsigned int length, const char *data)
{
    JUICE_ASSERT(mInitialized);
    mWriterMutex.Lock();

    if (!mBufferOverFilled && WriteBufferRemaining() >= static_cast<int>(length))
    {
        memcpy(&mpBuffer[mMessageLength], data, length);
        mMessageLength += length;
        mNewCommandLength += length;
    }
    else
    {
        CapacityExceeded(length);
    }

    mWriterMutex.Unlock();
}

/**
  \brief Appends a complete message (it starts with its own little-endian length), outside
         NewMsg/EndMsg. A message built in place at the end of the buffer is only accounted for.
*/
// 0x83715288
void JuiceMsgWriter::PutMsg(const char *data)
{
    JUICE_ASSERT(mInitialized);
    mWriterMutex.Lock();

    int loadedMsgLength = data[0] & 0xFF;
    loadedMsgLength += (data[1] << 8) & 0xFF00;
    loadedMsgLength += (data[2] << 16) & 0xFF0000;
    loadedMsgLength += (data[3] << 24) & 0xFF000000;

    if (!mBufferOverFilled && WriteBufferRemaining() >= loadedMsgLength)
    {
        if (&mpBuffer[mMessageLength] != data)
            memcpy(&mpBuffer[mMessageLength], data, loadedMsgLength);
        mMessageLength += loadedMsgLength;
        mNewCommandLength += loadedMsgLength;
    }
    else
    {
        CapacityExceeded(loadedMsgLength);
    }

    mWriterMutex.Unlock();
}

/**
  \brief Appends an array of integers, preceded by its element count.
*/
// 0x837153F0
void JuiceMsgWriter::PutArray(unsigned int length, const int *const data)
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT(mRecordingMsg == true);

    PutInt(length);
    for (unsigned int index = 0; index < length; index++)
        PutInt(data[index]);
}

/**
  \brief Appends an array of floats, preceded by its element count.
*/
// 0x83715490
void JuiceMsgWriter::PutArray(unsigned int length, const float *const data)
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT(mRecordingMsg == true);

    PutInt(length);
    for (unsigned int index = 0; index < length; index++)
        PutFloat(data[index]);
}

/**
  \brief Appends an array of strings, preceded by its element count.
*/
// 0x83715530
void JuiceMsgWriter::PutArray(unsigned int length, char *const *const data)
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT(mRecordingMsg == true);

    // The total size of the strings is computed but not used.
    int size = 0;
    unsigned int index;
    for (index = 0; index < length; index++)
        size += strlen(data[index]) + 1;

    PutInt(length);
    for (index = 0; index < length; index++)
        PutString(data[index]);
}

/**
  \brief Empties the buffer (after it has been sent) and clears the overflow state.
*/
// 0x83715628
void JuiceMsgWriter::ResetWriteBuffer()
{
    mWriterMutex.Lock();
    mMsgStart = 0;
    mNewCommandLength = 0;
    mMessageLength = 0;
    mDroppedDataSize = 0;
    mBufferOverFilled = false;
    mCurrentCommand = NO_MESSAGE;
    mOverFillCommand = NO_MESSAGE;
    mWriterMutex.Unlock();
}

// 0x837156B8
void JuiceMsgWriter::LockWriter()
{
    mWriterMutex.Lock();
}

// 0x837156E8
void JuiceMsgWriter::UnlockWriter()
{
    mWriterMutex.Unlock();
}

// 0x83715718
char *JuiceMsgWriter::GetDataWriteBuffer()
{
    return mpBuffer;
}

/**
  \return  The free bytes left in the buffer.
*/
// 0x83715728
int JuiceMsgWriter::WriteBufferRemaining()
{
    JUICE_ASSERT(mInitialized);
    return mBuffSize - mMessageLength;
}

/**
  \return  The bytes written to the buffer.
*/
// 0x83715770
int JuiceMsgWriter::WriteBufferConsumed()
{
    JUICE_ASSERT(mInitialized);
    return mMessageLength;
}

/**
  \brief Drops what has been written of the current message, counting it as dropped data.
*/
// 0x837157B0
void JuiceMsgWriter::RollBackMessage()
{
    mDroppedDataSize += mNewCommandLength;
    mMessageLength -= mNewCommandLength;
    mNewCommandLength = 0;
}

/**
  \brief Handles data that does not fit: remembers the first command that overflowed, drops the
         current message and marks the buffer overfilled (nothing more is written until reset).
  \param length  The bytes that did not fit.
*/
// 0x83715800
void JuiceMsgWriter::CapacityExceeded(unsigned int length)
{
    if (mOverFillCommand == NO_MESSAGE)
        mOverFillCommand = mCurrentCommand;
    RollBackMessage();
    mDroppedDataSize += length;
    mBufferOverFilled = true;
}

} // namespace Juice
