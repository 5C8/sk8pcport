// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlineUpload: the online flow state that uploads a file (replay, photo ...) to the upload server.

#ifndef MAIN_FLOW_STATES_STATEONLINEUPLOAD_H
#define MAIN_FLOW_STATES_STATEONLINEUPLOAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"
#include "eathread/eathread_thread.h"

namespace Sk8 {
namespace Flow {

class Manager;

} // namespace Flow

namespace Net {

class OutputEvent;

} // namespace Net

namespace Flow {

// UploadBatch comes first: the PDB puts its inline members on lines 27-30 of the original header,
// before StateOnlineUpload's (line 56 on).

/// One batch of chunks of the uploadable (mChunkStart to mChunkEnd), sent from mReadBuffer and resent
/// until the server acknowledges every chunk (mAckMask against mChunkMask) with a matching CRC.
class UploadBatch : public Sk8::Net::PtrBase
{
    unsigned int mBatchId;
    unsigned int mCRC;
    Sk8::Net::Ptr<Sk8::Net::IUploadable> mUploadable;
    char *mReadBuffer;
    xcore::StopWatch mTimer;
    unsigned int mChunkStart;
    unsigned int mChunkEnd;
    unsigned int mAckMask;
    unsigned int mChunkMask;

public:
    UploadBatch(unsigned int batchId, const Sk8::Net::Ptr<Sk8::Net::IUploadable> &uploadable, char *readBuffer);

    bool Update();

    void OnAck(unsigned int ackMask, unsigned int crc);

    // 0x82C1F9A8
    unsigned int GetBatchId() const
    {
        return mBatchId;
    }

    unsigned int GetBatchCRC() const;

    // 0x82C1F9B8
    static void *operator new(unsigned int size, const char *debugName)
    {
        return Sk8::Net::OnlineAlloc(size, debugName);
    }

    // 0x82C4EDD0
    static void operator delete(void *ptr)
    {
        Sk8::Net::OnlineFree(ptr);
    }

    static void operator delete(void *, const char *);

private:
    void SendChunks();
};

/// Predicate for finding the UploadBatch with a given batch id.
struct FindBatchById
{
private:
    unsigned int mId;

public:
    FindBatchById(unsigned int id);

    bool operator()(const Sk8::Net::Ptr<UploadBatch> &ptr);
};

/// Uploads an IUploadable: signs in, finds and connects to an upload server, computes the CRC and
/// sends the file in UploadBatch batches (worker threads for the CRC and the network), then posts the
/// thumbnail and blob, updates the stats and checks the upload achievements.
class StateOnlineUpload : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 4,
    };

private:
    Sk8::Net::Ptr<Sk8::Net::IUploadable> mUploadable;
    bool mConnected;
    bool mBegin;
    int mError;
    Sk8::Net::Ptr<Sk8::Net::Message_UploadComplete> mComplete;
    Sk8::Net::Ptr<Sk8::Net::ITransaction> mTransaction;
    Sk8::Net::Ptr<StateMessage_JoinGame> mJoinGame;
    unsigned int mCRC;
    eastl::fixed_vector<Sk8::Net::Ptr<UploadBatch>,32,1,eastl::allocator> mBatches;
    unsigned int mBatchCount;
    volatile unsigned int mBatchNext;
    volatile bool mCalcCRC;
    volatile bool mUploadDone;
    float mUploadPercent;
    xcore::StopWatch mTimer;
    EA::Thread::Thread mThread;
    volatile bool mUpdate;
    xcore::Allocator *mAllocator;
    char *mReadBuffer;
    unsigned int mReadBufferSize;
    __int64 mThumbnailId;
    int mAttempt;
    bool mIsConnecting;

public:
    // 0x82C60D88, 0x82C60D98 (both on one line of the original header)
    virtual StateType GetType() const { return STATE_OnlineUpload; }
    virtual const char *GetName() const { return "StateOnlineUpload"; }

    StateOnlineUpload(Manager *manager);

    void DoFileUpload(const Sk8::Net::Ptr<Sk8::Net::IUploadable> &uploadable);

private:
    void Reset();

    void StartUpload();

    void FileUploadSignInState(EventType event);

    void FindUploadServer(EventType event);

    void WaitForNextAttempt(EventType event);

    void ConnectToUploadServer(EventType event);

    void CalcCRCState(EventType event);

    void StartUploadState(EventType event);

    void Upload(EventType event);

    void EndUpload(EventType event);

    void DeleteBlob(EventType event);

    void PostThumbnail(EventType event);

    void PostBlob(EventType event);

    void UpdateStats(EventType event);

    void CheckAchievements(EventType event);

    void DisconnectFromUploadServer(EventType event);

    void SendMetaData();

    static int CalcCRCProc(void *context);

    static int UpdateNetworkProc(void *context);

    void CalcCRC();

    void UpdateNetwork();

    void UpdateBatches();

    bool OpenThumbnail();

    void AllocateReadBuffer();

    void FreeReadBuffer();

    // 0x82C60DA8
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return false; }

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    // Never entered by message (the binary's assert reports line 98 of the original header).
    // 0x82C60DB8
#line 98
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { XCORE_ASSERT(xFAIL); }

    virtual void OnLeaveState();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    virtual void OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINEUPLOAD_H
