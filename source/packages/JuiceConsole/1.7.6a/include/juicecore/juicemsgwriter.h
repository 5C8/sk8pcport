// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceMsgWriter: builds the messages sent to the Juice server.

#ifndef JUICECORE_JUICEMSGWRITER_H
#define JUICECORE_JUICEMSGWRITER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicemutex.h"
#include "juice/inireader.h"

namespace Juice {

/// Writes messages (a Command id, a length, then the payload) into a buffer given to InitWriter;
/// the virtual hooks report a buffer that fills up or overflows.
class JuiceMsgWriter
{
    JuiceMutex mWriterMutex;
    char *mpBuffer;
    char *mpHeader;
    int mBuffSize;
    unsigned int mMsgStart;
    unsigned int mNewCommandLength;
    unsigned int mMessageLength;
    unsigned int mFillWarningThreshold;
    unsigned int mDroppedDataSize;
    bool mInitialized;
    bool mRecordingMsg;
    bool mBufferOverFilled;
    Command mCurrentCommand;
    Command mOverFillCommand;

public:
    JuiceMsgWriter();

    virtual ~JuiceMsgWriter();

    void InitWriter(char *pBuffer, unsigned int size, unsigned int warning);

    void NewMsg(Command msgType);

    void EndMsg();

    void PutInt(int data);

    void PutChar(char data);

    void PutFloat(float data);

    void PutString(const char *string);

    void PutBytes(unsigned int length, const char *data);

    void PutRawBytes(unsigned int length, const char *data);

    void PutMsg(const char *data);

    // The pointers themselves are const: the compiler mangles that into these symbols.
    void PutArray(unsigned int length, char *const *const data);

    void PutArray(unsigned int length, const float *const data);

    void PutArray(unsigned int length, const int *const data);

    void ResetWriteBuffer();

    void RollBackMessage();

    void LockWriter();

    void UnlockWriter();

    char *GetDataWriteBuffer();

    int GetSafeWriteMsgSize();

    int WriteBufferRemaining();

    int WriteBufferConsumed();

    /// Hook called when the buffered messages reach the warning threshold; does nothing here.
    // 0x8371C140
    virtual void WriteCapacityWarning()
    {
    }

    virtual void WriteDangerousSize(Command commandID, unsigned int commandLength);

    virtual void WriteCapacityExceeded(Command commandID, unsigned int droppedData);

private:
    void CapacityExceeded(unsigned int length);
};

} // namespace Juice

#endif // JUICECORE_JUICEMSGWRITER_H
