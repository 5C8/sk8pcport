// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceMsgReader: takes apart the messages received from the Juice server.

#ifndef JUICECORE_JUICEMSGREADER_H
#define JUICECORE_JUICEMSGREADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juice/inireader.h"

namespace Juice {

/// Reads messages (a length, a Command id, then the payload) out of a buffer filled by LoadData.
class JuiceMsgReader
{
protected:
    char *mpBuffer;
    unsigned int mBufferSize;
    unsigned int mBufferFilledLength;
    unsigned int mBufferCursor;
    unsigned int mCommandLength;
    unsigned int mExpectedCommandLength;
    bool mInitialized;

public:
    Command GetMsgID();

    unsigned int GetMsgLength();

    int GetInt();

    char GetChar();

    float GetFloat();

    char *GetString();

    char *GetNBytes(unsigned int length);

    char *GetBytes(unsigned int &length);

    char PeekChar();

    bool HasNBytes(unsigned int length);

    bool HasUnprocessedMsg();

    void ResetReadBuffer();

    /// Hook called when a message has been read; does nothing here.
    // 0x8371BEC8
    virtual void ReadEvent()
    {
    }

    virtual ~JuiceMsgReader();

    JuiceMsgReader();

    void InitReader(char *pBuffer, unsigned int size, unsigned int preLoadedDataSize);

    void LoadData(const char *pData, unsigned int size);

    void LoadData(unsigned int preLoadedDataSize);
};

} // namespace Juice

#endif // JUICECORE_JUICEMSGREADER_H
