// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceComStreamReader: a JuiceMsgReader that streams data from the Juice server on request.

#ifndef JUICECORE_JUICECOMSTREAMREADER_H
#define JUICECORE_JUICECOMSTREAMREADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicemsgreader.h"
#include "juicemutex.h"
#include "juice/inireader.h"

namespace Juice {

class cJuiceCom;

/// Message reader over a buffer the Juice server fills in pieces: once the previous request has
/// been answered and fewer than mBufferSize - mStreamRequestThreshold bytes are left unread (by
/// default 1/mkBufferSizeRequestRatio of the buffer), it sends mRequestDataCommand through
/// mJuiceCom to ask for enough bytes to fill the buffer again.
class JuiceComStreamReader : public JuiceMsgReader
{
public:
    static const unsigned int mkBufferSizeRequestRatio = 5;
private:
    JuiceMutex mRequestMutex;
    Command mRequestDataCommand;
    cJuiceCom *mJuiceCom;
    int mStreamRequestThreshold;
    bool mReceivedRequestedStreamBytes;
    bool mEnabled;

public:
    JuiceComStreamReader();

    virtual ~JuiceComStreamReader();

    void InitReader(char *pBuffer, unsigned int size, cJuiceCom *jCom, Command requestDataMsgID);

    void Receive();

    void SetRequestThreshold(int numBytesRemaining);

    void Enable();

    void Disable();

    bool HasNBytes(unsigned int length, unsigned int timeout);

private:
    void LoadData(const char *pData, unsigned int size);

    virtual void ReadEvent();

    void RequestData();
};

} // namespace Juice

#endif // JUICECORE_JUICECOMSTREAMREADER_H
