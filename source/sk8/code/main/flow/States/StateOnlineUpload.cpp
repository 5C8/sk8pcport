// (c) Electronic Arts. All Rights Reserved.
/// \file
/// StateOnlineUpload: uploads a file (replay, photo ...) of the player: signs in, finds an upload server through
/// the play-now file server search (several attempts), joins it, computes the file's CRC on a worker thread, sends
/// the file in batches of chunks from a network thread (each batch resent until the server acknowledges every
/// chunk with a matching CRC), then posts the thumbnail and the content blob, counts the upload in the stats and
/// checks the upload achievements.
#include "StateOnlineUpload.h"
#include "StateOnlineAchievements.h"
#include "StateOnlinePlayNow.h"
#include "StateOnlineSignIn.h"
#include "be/be_online.h"
#include "main/flow/FlowFactory.h"
#include "net/net.h"
#include "net/NetBlobs.h"
#include "net/netinputevent.h"
#include "net/netoutputevent.h"
#include "net/netranking.h"
#include "net/NetUtil.h"
#include "netcontent.h"
#include "netversion.h"
#include "xcore/impl/xallocator.h"
#include <string.h>
namespace Sk8 {
namespace Flow {

typedef SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> > TheNetwork;

enum
{
    kUploadServerId = -2,               ///< Peer id of the upload server (Network::SendMessage destination, OnMessage source).
    kUploadReadBufferSize = 0x8000,     ///< Bytes of mReadBuffer: one CRC read, one batch of chunks.
    kUploadThreadProcessor = 4          ///< Hardware thread of the CRC and network threads.
};

/// mError values: why the upload stopped (Reset passes the matching Net::UploadResult to IUploadable::Close).
enum
{
    kUploadErrorNone = 0,               ///< No error (UR_SUCCESS).
    kUploadErrorNoServer = 1,           ///< Sign-in failed, no upload server, or the connection failed (UR_NO_SERVER).
    kUploadErrorCancelled = 2,          ///< MESSAGE_CancelUpload (UR_CANCEL).
    kUploadErrorOpenFailed = 3,         ///< The uploadable could not be opened (UR_ERROR).
    kUploadErrorStartRefused = 4,       ///< The server refused the upload (Message_UploadStart, UR_ERROR).
    kUploadErrorDisconnected = 6        ///< The network went down (UR_ERROR).
};

/// Seconds Upload's state function idles the network per update while the network thread sends.
#define UPLOAD_IDLE_TIME (1.0f / 75.0f)
#line 25
static cVarFloatRef kAckTimeout("Online", "kAckTimeout", "Ack Timeout Time(ms)", 5000.0, 1.0, 100000.0, NULL);
static cVarIntRef kMaxAttempts("Online", "kMaxAttempts", "Max Upload Attempts", 10, 1, 100, NULL);
static cVarFloatRef kTimeBetweenAttempts("Online", "kTimeBetweenAttempts", "Time Between Attempts", 15.0, 1.0, 100.0, NULL);




static cVarIntRef kMaxBatches("Online", "kMaxBatches", "Max Upload Batches", 2, 1, 10000, NULL);

/** \brief Finds the batch with batch id id. */
// 0x82C1FC00
#line 39
FindBatchById::FindBatchById(unsigned int id) : mId(id) {}

/** \brief Whether ptr is the batch looked for. */
// 0x82C341E0
#line 41
bool FindBatchById::operator()(const Sk8::Net::Ptr<UploadBatch> &ptr)
{
    return ptr->GetBatchId() == mId;
}

/**
  \brief Makes batch batchId (its chunks start at chunk batchId * MAX_UPLOAD_BATCH_SIZE, up to the end of the
         uploadable) and sends it.
  \param batchId     Index of the batch.
  \param uploadable  The content uploaded.
  \param readBuffer  Buffer the batch reads its data into.
*/
// 0x82C4EBD0
#line 59
UploadBatch::UploadBatch(unsigned int batchId, const Sk8::Net::Ptr<Sk8::Net::IUploadable> &uploadable, char *readBuffer)
    : mBatchId(batchId), mCRC(0), mUploadable(uploadable), mReadBuffer(readBuffer), mTimer(rw::core::timer::Stopwatch::UnitsMilliseconds)
{
    mAckMask = 0; mChunkMask = 0; mChunkStart = batchId * Net::MAX_UPLOAD_BATCH_SIZE;
    mChunkEnd = eastl::min_alt(mChunkStart + Net::MAX_UPLOAD_BATCH_SIZE, Net::GetChunkCount(mUploadable->GetContentSize())); const unsigned int chunkNum = mChunkEnd - mChunkStart;
    XCORE_ASSERT(chunkNum != NULL);
    for (unsigned int i = 0; i < chunkNum; ++i)
    {
        mChunkMask |= 1 << i;
    }

    SendChunks();
}

/**
  \brief Resends the chunks not acknowledged yet when the acknowledgement has taken longer than kAckTimeout.
  \return  Whether the server acknowledged every chunk of the batch.
*/
// 0x82C4EEF0
#line 75
bool UploadBatch::Update()
{
    if (mAckMask != mChunkMask)
    {
        if (mTimer.GetElapsedTimeFloat() >= kAckTimeout)
        {
            // The acknowledgement got lost, or the chunks did.

            SendChunks();
        }
    }

    return mAckMask == mChunkMask;
}

/**
  \brief The server's acknowledgement of the batch: the chunks it has. All of them with a CRC other than the
         batch's means the data got corrupted on the way: every chunk is sent again.
  \param ackMask  The chunks the server has, a bit per chunk.
  \param crc      The CRC the server computed over the batch.
*/
// 0x82C4EF90
#line 92
void UploadBatch::OnAck(unsigned int ackMask, unsigned int crc)
{

    if (ackMask == mChunkMask && crc != mCRC)
    {
        ackMask = 0;
    }


    mAckMask = ackMask;

    if (mAckMask != mChunkMask)
    {
        SendChunks();
    }
}

// The shipped code has this function unoptimized (every local on the stack, inline functions called).
#pragma optimize("", off)

/**
  \brief Sends the batch's data, read again from the uploadable: a Message_UploadBatch when its CRC is new or
         changed, then every chunk the server has not acknowledged, and restarts the acknowledgement timer.
*/
// 0x82C40230
#line 115
void UploadBatch::SendChunks()
{

    mTimer.Restart();


    unsigned int begin = Net::GetChunkOffset(mChunkStart);
    unsigned int end = eastl::min_alt(mUploadable->GetContentSize(), Net::GetChunkOffset(mChunkEnd));
    unsigned int size = end - begin;

    if (!mUploadable->Read(begin, size, mReadBuffer))
    {

        XCORE_SPAM("Read error!!\n");
        return;
    }

    unsigned int crc = Net::GetCRC(mReadBuffer, size);
    if (mCRC == 0 || mCRC != crc)
    {
        // The server checks the batch against this CRC.
        mCRC = crc;
        Net::AutoPtr<Net::Message_UploadBatch> ptr;
        ptr->mBatchId = mBatchId;
        ptr->mBatchCRC = mCRC;
        TheNetwork::Get().SendMessage(ptr, kUploadServerId, false);
    }

    for (unsigned int i = 0; i < Net::MAX_UPLOAD_BATCH_SIZE; ++i)
    {
        unsigned int mask = 1 << i;
        if ((mChunkMask & mask) != 0 && (mAckMask & mask) == 0)
        {
            // Sent unreliably: the acknowledgement tells which chunks arrived.
            Net::AutoPtr<Net::Message_UploadChunk> chunk;

            // Offsets in mReadBuffer, which holds the batch.
            unsigned int chunkBegin = i * Net::MAX_UPLOAD_CHUNK_SIZE;
            unsigned int chunkEnd = eastl::min_alt(chunkBegin + Net::MAX_UPLOAD_CHUNK_SIZE, size);
            unsigned int chunkSize = chunkEnd - chunkBegin;

            rw::core::stdc::MemCopy(chunk->mData, mReadBuffer + chunkBegin, chunkSize);
            // Shipped bug, kept: chunk->mSize is only set below, so this compares the message's initial size.
            XCORE_ASSERT(rw::core::stdc::MemCompare( mReadBuffer + chunkBegin, chunk->mData, chunk->mSize) == 0);

            chunk->mChunkId = mChunkStart + i;
            chunk->mSize = static_cast<unsigned short>(chunkSize);
            XCORE_ASSERT(chunk->mSize <= Net::MAX_UPLOAD_CHUNK_SIZE);

            // Flushed one by one, so the chunks do not wait in the send queue.
            TheNetwork::Get().SendMessage(chunk, kUploadServerId, false);
            TheNetwork::Get().Flush();
            // chunk
        }
    }
}

#pragma optimize("", on)
#line 189
static StateRegObject sRegStateOnlineUpload(STATE_OnlineUpload, CreateHelper<StateOnlineUpload>);

/**
  \brief Makes the upload state, idle.
  \param manager  The flow manager.
*/
// 0x82C60C78
#line 197
StateOnlineUpload::StateOnlineUpload(Manager *manager)
    : StateOnlineBase(manager), mTimer(rw::core::timer::Stopwatch::UnitsSeconds), mAllocator(NULL), mReadBuffer(NULL)
{
    Reset();
}

/**
  \brief Ends the upload of mUploadable (closed with the result mError stands for) and forgets the state of
         the transfer.
*/
// 0x82C4F038
#line 204
void StateOnlineUpload::Reset()
{
    if (mUploadable)
    {
        switch (mError)
        {
            case kUploadErrorNone:

                mUploadable->Close(Net::UR_SUCCESS);
                break;

            case kUploadErrorCancelled:

                mUploadable->Close(Net::UR_CANCEL);
                break;

            case kUploadErrorNoServer:

                mUploadable->Close(Net::UR_NO_SERVER);
                break;

            default:

                mUploadable->Close(Net::UR_ERROR);
                break;
        }

        mUploadable = NULL;
    }

    mConnected = false;
    mBegin = false;
    mComplete = NULL;
    mError = kUploadErrorNone;
    mTransaction = NULL;
    mCRC = 0;
    mCalcCRC = true;

    mBatches.clear();
    mBatchNext = 0;
    mBatchCount = 0;
    mUploadDone = false;
    mAttempt = 0;

    mJoinGame = NULL;

    mThumbnailId = Net::INVALID_BLOBID;
    mReadBuffer = NULL;
    mReadBufferSize = 0;

    // Nothing reported yet (UploadStateChanged gets the percentage when it changes).
    mUploadPercent = -1.0f;
}

/**
  \brief Takes the messages of a running upload: the upload server to join, and a cancel.
  \param msg  The message.
  \return     FR_Filtered for MESSAGE_CancelUpload and MESSAGE_JoinGame, else FR_NotFiltered.
*/
// 0x82C4F320
#line 260
FilterResult StateOnlineUpload::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_CancelUpload:
        {
            mError = kUploadErrorCancelled;
            return FR_Filtered;
        }

        case MESSAGE_JoinGame:
        {
            // The file server the play-now search found (FindUploadServer connects to it).
            mJoinGame = static_cast<StateMessage_JoinGame *>(msg.get());
            return FR_Filtered;
        }
    }


    return FR_NotFiltered;
}

/** \brief Stops listening to the network and ends the upload. */
// 0x82C4F440
#line 284
void StateOnlineUpload::OnLeaveState()
{
    StateOnlineBase::OnLeaveState();
    Reset();
}

/**
  \brief Starts uploading uploadable: signs in first when not connected to the online service.
  \param uploadable  The content to upload.
*/
// 0x82C98C38
#line 292
void StateOnlineUpload::DoFileUpload(const Sk8::Net::Ptr<Sk8::Net::IUploadable> &uploadable)
{
    Reset();
    mUploadable = uploadable;

    if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
    {
        StartUpload();
    }
    else
    {
        StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
        XCORE_ASSERT(signIn);
        signIn->DoSignIn(false, true);
        TransitionToSubState(&StateOnlineUpload::FileUploadSignInState, signIn);
    }

}

/** \brief Looks for an upload server: the play-now state searches for a file server of this protocol version. */
// 0x82C97A60
#line 314
void StateOnlineUpload::StartUpload()
{
    StateOnlinePlayNow *playNow = GetState<StateOnlinePlayNow>();
    XCORE_ASSERT(playNow);
    playNow->DoFindFileServer(Net::GetFileServerProtocolVersion(), false);

    TransitionToSubState(&StateOnlineUpload::FindUploadServer, playNow);
}

/**
  \brief State function: waits for the sign-in, then looks for an upload server.
  \param event  The flow event.
*/
// 0x82C97B18
#line 326
void StateOnlineUpload::FileUploadSignInState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        case Event_Update:
        case Event_Exit:
            break;

        case Event_SubstateExit:
            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                StartUpload();
            }
            else
            {
                mError = kUploadErrorNoServer;
                TransitionToExit();
            }
            break;








        case Event_RequestExit:

            TransitionToExit();
            break;
    }



}

/**
  \brief State function: one attempt to find an upload server. When the search (the play-now sub state) ends
         with a server, connects to it; else waits for the next attempt, up to kMaxAttempts.
  \param event  The flow event.
*/
// 0x82C97208
#line 366
void StateOnlineUpload::FindUploadServer(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            ++mAttempt;
            mUploadable->UploadStateChanged(Net::US_FINDING_SERVERS, mAttempt);
            break;





        case Event_Update:

            if (GetSubState() == NULL)
            {
                // The search has ended: a server was found when FilterImpl got its MESSAGE_JoinGame.
                if (mJoinGame)
                {

                    TransitionTo(&StateOnlineUpload::ConnectToUploadServer);
                }
                else if (mAttempt < kMaxAttempts)
                {

                    TransitionTo(&StateOnlineUpload::WaitForNextAttempt);
                }
                else if (mError != kUploadErrorNone)
                {


                    TransitionToExit();
                }
                else
                {

                    Net::ShowOnlineError(BE::eONLINE_ERROR_NO_FILESERVER_FOR_UPLOAD);
                    mError = kUploadErrorNoServer;
                    TransitionToExit();
                }
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }






}

/**
  \brief State function: waits kTimeBetweenAttempts seconds (counting down in UploadStateChanged), then looks
         for an upload server again.
  \param event  The flow event.
*/
// 0x82C406B0
#line 426
void StateOnlineUpload::WaitForNextAttempt(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Join Failed, waiting for next attempt\n");
            break;





        case Event_Update:

            if (mError != kUploadErrorNone)
            {
                TransitionToExit();
            }
            else if (GetSecondsInState() >= kTimeBetweenAttempts)
            {

                StartUpload();
            }
            else
            {
                const float secondsLeft = kTimeBetweenAttempts - GetSecondsInState();
                mUploadable->UploadStateChanged(Net::US_WAITING_FOR_NEXT_ATTEMPT, (int)secondsLeft);
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }






}

/**
  \brief State function: joins the upload server found (mJoinGame) as a game; once joined (OnEvent sets
         mConnected) computes the file's CRC.
  \param event  The flow event.
*/
// 0x82C96040
#line 472
void StateOnlineUpload::ConnectToUploadServer(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            XCORE_ASSERT(mJoinGame);
            TheNetwork::Get().PostEvent(Net::InputEvent_JoinGame(mJoinGame->mLobbyRef, mJoinGame->mGameRef, true));

            mUploadable->UploadStateChanged(Net::US_CONNECTING, 0);
            mIsConnecting = true;
            break;





        case Event_Update:

            if (mError != kUploadErrorNone)
            {
                TransitionToExit();
            }
            else if (mConnected)
            {

                TransitionTo(&StateOnlineUpload::CalcCRCState);
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:

            mIsConnecting = false;
            break;
    }

}

/**
  \brief State function: sends the upload's meta data and waits for the server's answer (OnMessage sets mBegin),
         then uploads.
  \param event  The flow event.
*/
// 0x82C94708
#line 517
void StateOnlineUpload::StartUploadState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            DEBUG_SetOnlineStatus("Starting Upload");

            SendMetaData();
            break;




        case Event_Update:
            if (mBegin)
            {

                TransitionTo(&StateOnlineUpload::Upload);
            }
            else if (!mConnected)
            {

                TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            }
            else if (mError != kUploadErrorNone)
            {

                TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            }
            break;

        case Event_RequestExit:

            TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            break;
    }






}

/** \brief The CRC thread: sums the CRCs of the uploadable's data in mReadBuffer-sized reads into mCRC (until done or mCalcCRC is cleared). */
// 0x82C34278
#line 564
void StateOnlineUpload::CalcCRC()
{
    unsigned int offset = 0;
    unsigned int stride = kUploadReadBufferSize;

    mCRC = 0;
    unsigned int size = mUploadable->GetContentSize();

    while (size != 0 && mCalcCRC)
    {
        unsigned int readSize = eastl::min_alt(stride, size);

        XCORE_ASSERT(mUploadable->Read( offset, readSize, mReadBuffer ));

        mCRC += Net::GetCRC(mReadBuffer, readSize);
        offset += readSize;
        size -= readSize;
    }

    mCalcCRC = false;
}

/** \brief Thread function of the CRC thread (context: the StateOnlineUpload). */
// 0x82C34408
#line 588
int StateOnlineUpload::CalcCRCProc(void *context)
{
    static_cast<StateOnlineUpload *>(context)->CalcCRC();
    return 0;
}

/** \brief Thread function of the network thread (context: the StateOnlineUpload). */
// 0x82C888A0
#line 596
int StateOnlineUpload::UpdateNetworkProc(void *context)
{
    static_cast<StateOnlineUpload *>(context)->UpdateNetwork();
    return 0;
}

/** \brief The network thread: sends the batches until every one is acknowledged (or mUpdate is cleared). */
// 0x82C82640
#line 604
void StateOnlineUpload::UpdateNetwork()
{
    while ((mBatchNext != mBatchCount || !mBatches.empty()) && mUpdate)
    {
        UpdateBatches();
        TheNetwork::Get().Idle();
        EA::Thread::ThreadSleep(1);
    }

    mUploadDone = true;
}

/**
  \brief Updates the batches in flight (dropping the acknowledged ones) and starts new ones: at most kMaxBatches
         at once, none while the batches in flight are more than kMaxBatches ids apart.
*/
// 0x82C7BC20
#line 618
void StateOnlineUpload::UpdateBatches()
{
    unsigned int batchIdMin = 0xFFFFFFFF;
    unsigned int batchIdMax = 0;

    for (eastl::fixed_vector<Sk8::Net::Ptr<UploadBatch>,32,1,eastl::allocator>::iterator it = mBatches.begin(); it != mBatches.end(); )
    {
        Net::Ptr<UploadBatch> batch = *it;
        batchIdMin = eastl::min_alt(batchIdMin, batch->GetBatchId());
        batchIdMax = eastl::max_alt(batchIdMax, batch->GetBatchId());
        if (batch->Update())
        {
            // Every chunk acknowledged.
            it = mBatches.erase(it);
        }
        else
        {
            ++it;
        }
    }

    if (!mBatches.empty())
    {
        // A batch the server does not acknowledge holds back the new ones.
        if (batchIdMax - batchIdMin > kMaxBatches) return;
    }






    while (mBatches.size() < kMaxBatches && mBatchNext != mBatchCount)
    {
        Net::Ptr<UploadBatch> batch = new ("UploadBatch") UploadBatch(mBatchNext, mUploadable, mReadBuffer);
        mBatches.push_back(batch);
        ++mBatchNext;
    }

}

/**
  \brief State function: computes the file's CRC on the CRC thread (Open failing ends the upload), then starts
         the upload.
  \param event  The flow event.
*/
// 0x82C94860
#line 661
void StateOnlineUpload::CalcCRCState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Calculating CRC\n");

            mUploadable->UploadStateChanged(Net::US_PREPARING_UPLOAD, 0);

            AllocateReadBuffer();

            mCalcCRC = true;

            if (mUploadable->Open())
            {

                EA::Thread::ThreadParameters params;

                params.mpName = "CRCThread";

                params.mnPriority = EA::Thread::kThreadPriorityDefault;
                params.mnProcessor = kUploadThreadProcessor;




                mThread.Begin(StateOnlineUpload::CalcCRCProc, this, &params);
            }
            else
            {
                StatePrintHelper(this).Print("Error! Open Failed!\n");
                mError = kUploadErrorOpenFailed;
            }
        }
            break;





        case Event_Update:
        case Event_SubstateExit:
            if (mThread.GetStatus() == EA::Thread::Thread::kStatusEnded && !mCalcCRC)
            {
                // Done.
                StatePrintHelper(this).Print("File CRC: %u [0x%08x]\n", mCRC, mCRC);
                TransitionTo(&StateOnlineUpload::StartUploadState);
            }
            else if (!mConnected)
            {

                StatePrintHelper(this).Print("Lost Connection\n");
                TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            }
            else if (mError != kUploadErrorNone)
            {

                StatePrintHelper(this).Print("Error Calculating CRC\n");
                TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            }
            break;







        case Event_Exit:
            mCalcCRC = false;
            mThread.WaitForEnd();

            FreeReadBuffer();
            break;
    }

}

/**
  \brief State function: sends the file in batches from the network thread (UpdateNetwork) while idling the
         network and reporting the progress here, then waits for the server's answer.
  \param event  The flow event.
*/
// 0x82C8A490
#line 742
void StateOnlineUpload::Upload(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Starting Upload\n");

            mUploadable->UploadStateChanged(Net::US_UPLOADING, 0);


            mBatchCount = Net::GetBatchCount(Net::GetChunkCount(mUploadable->GetContentSize()));

            mBatchNext = 0;
            mUploadDone = false;
            mUpdate = true;

            mTimer.Restart();

            AllocateReadBuffer();


            EA::Thread::ThreadParameters params;

            params.mnPriority = EA::Thread::kThreadPriorityDefault;
            params.mpName = "UploadThread";

            params.mnProcessor = kUploadThreadProcessor;




            mThread.Begin(StateOnlineUpload::UpdateNetworkProc, this, &params);
        }
            break;






        case Event_Update:

            if (mError != kUploadErrorNone)
            {

                StatePrintHelper(this).Print("Exiting Upload Due To Error\n");
                TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            }
            else if (!mConnected)
            {

                StatePrintHelper(this).Print("Exiting Upload Due To Lost Connection\n");
                TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            }
            else if (mUploadDone)
            {

                const float seconds = mTimer.GetElapsedTimeFloat();
                const unsigned int size = mUploadable->GetContentSize();
                StatePrintHelper(this).Print("Upload Completed in %f seconds = %fKB/sec\n", seconds, size / seconds / 1024.0f);



                TransitionTo(&StateOnlineUpload::EndUpload);
            }
            else
            {
                // The network thread sends; this one keeps the network going for a while each update.
                xcore::StopWatch timer(rw::core::timer::Stopwatch::UnitsSeconds);
                timer.Restart();
                while (timer.GetElapsedTimeFloat() <= UPLOAD_IDLE_TIME)
                {
                    TheNetwork::Get().Idle();
                }




                const float uploadPercent = (float)mBatchNext / (float)mBatchCount * 100.0f;
                if (uploadPercent != mUploadPercent)
                {
                    char msg[256];
                    mUploadPercent = uploadPercent;
                    rw::core::stdc::Snprintf(msg, sizeof(msg), "Uploading %2.1f%% complete", uploadPercent);
                    DEBUG_SetOnlineStatus(msg);
                    StatePrintHelper(this).Print("%s\n", msg);

                    mUploadable->UploadStateChanged(Net::US_UPLOADING, (int)mUploadPercent);
                }
            }
            break;

        case Event_RequestExit:

            TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            break;

        case Event_Exit:

            mUpdate = false;
            mThread.WaitForEnd();

            FreeReadBuffer();

            mAllocator = NULL;
            mReadBuffer = NULL;
            break;
    }

}

/**
  \brief State function: waits for the server's Message_UploadComplete (OnMessage keeps it in mComplete): on
         success deletes the old blobs and posts the new ones.
  \param event  The flow event.
*/
// 0x82C888D0
#line 856
void StateOnlineUpload::EndUpload(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            DEBUG_SetOnlineStatus("Waiting for Server Response");
            StatePrintHelper(this).Print("Waiting for Server Response\n");

            mUploadable->UploadStateChanged(Net::US_WAITING_FOR_RESPONSE, 0);
            break;





        case Event_Update:
            if (mError != kUploadErrorNone)
            {
                TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            }
            else if (!mConnected)
            {
                TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            }
            else if (mComplete)
            {
                switch (mComplete->mResult)
                {
                    case Net::Message_UploadComplete::UR_Success:

                        StatePrintHelper(this).Print("Upload Success! Posting blob\n");
                        StatePrintHelper(this).Print("Data URL %s\n", mComplete->mUrl.c_str());
                        TransitionTo(&StateOnlineUpload::DeleteBlob);
                        break;

                    case Net::Message_UploadComplete::UR_FailedToCopyFile:

                        StatePrintHelper(this).Print("Upload FAILED! Server return error\n");
                        TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
                        break;

                    default:
                        TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
                        XCORE_ASSERT(xFAIL);
                        break;
                }
            }
            break;


        case Event_RequestExit:

            TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            break;
    }






}

/**
  \brief State function: leaves the upload server, then ends the state once disconnected.
  \param event  The flow event.
*/
// 0x82C40810
#line 922
void StateOnlineUpload::DisconnectFromUploadServer(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            DEBUG_SetOnlineStatus("Disconnecting...");
            TheNetwork::Get().PostEvent(Net::InputEvent_LeaveGame());
            break;




        case Event_Update:

            if (mError != kUploadErrorNone)
            {
                TransitionToExit();
            }
            else if (!mConnected || Net::GetGame() == NULL)
            {
                TransitionToExit();
            }
            break;


        case Event_RequestExit:

            TransitionToExit();
            break;
    }






}

/**
  \brief State function: deletes the blobs of the content slot, then posts the thumbnail (when the uploadable
         has one) or the blob.
  \param event  The flow event.
*/
// 0x82C82708
#line 963
void StateOnlineUpload::DeleteBlob(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            DEBUG_SetOnlineStatus("Deleting old blobs");
            mTransaction = NULL;

            mUploadable->UploadStateChanged(Net::US_POSTING_BLOB, 0);

            Net::Ptr<Net::Transaction_DeleteContentBlob> ptr = new ("DeleteBlob") Net::Transaction_DeleteContentBlob(mUploadable->GetContentType(), mUploadable->GetContentSlot());
            TheNetwork::Get().StartTransaction(ptr, this);
        }
            break;




        case Event_Update:
            if (mError != kUploadErrorNone)
            {
                TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            }
            else if (mTransaction)
            {
                // OpenThumbnail reads the thumbnail into mReadBuffer for PostThumbnail.
                if (OpenThumbnail())
                {
                    TransitionTo(&StateOnlineUpload::PostThumbnail);
                }
                else
                {
                    TransitionTo(&StateOnlineUpload::PostBlob);
                }
            }
            break;


        case Event_RequestExit:

            TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            break;
    }






}

/**
  \brief State function: posts the thumbnail OpenThumbnail read (its blob id goes with the content blob), then
         the blob; frees the thumbnail on leaving.
  \param event  The flow event.
*/
// 0x82C7BFF8
#line 1017
void StateOnlineUpload::PostThumbnail(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            mUploadable->UploadStateChanged(Net::US_POSTING_BLOB, 0);

            DEBUG_SetOnlineStatus("Posting new thumbnail");
            StatePrintHelper(this).Print("Posting new thumbnail\n");
            mTransaction = NULL;

            XCORE_ASSERT(mReadBuffer != NULL);
            Net::Ptr<Net::ITransaction> ptr = new ("Thumbnail") Net::Transaction_PostThumbnailBlob(mUploadable->GetContentType(), mReadBuffer, mReadBufferSize, mUploadable->GetContentSlot());
            TheNetwork::Get().StartTransaction(ptr, this);
        }
            break;




        case Event_Update:
            if (mError != kUploadErrorNone)
            {
                TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            }
            else if (mTransaction)
            {

                Net::CastPtr<Net::Transaction_PostThumbnailBlob> ptr(mTransaction);
                mThumbnailId = ptr->GetBlobId();

                TransitionTo(&StateOnlineUpload::PostBlob);
            }
            break;

        case Event_RequestExit:

            TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            break;

        case Event_Exit:
            // The thumbnail's buffer (OpenThumbnail).
            XCORE_ASSERT(mAllocator);
            XCORE_ASSERT(mReadBuffer);
            mAllocator->Free(mReadBuffer, 0);
            SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().ReleaseContainerAllocator();

            mAllocator = NULL;
            mReadBuffer = NULL;
            break;
    }

}

/**
  \brief State function: posts the content blob (the server's URL of the uploaded file, with the thumbnail's
         blob id), tells the uploadable its blob id, then updates the stats.
  \param event  The flow event.
*/
// 0x82C77F88
#line 1074
void StateOnlineUpload::PostBlob(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            mUploadable->UploadStateChanged(Net::US_POSTING_BLOB, 0);

            DEBUG_SetOnlineStatus("Posting new blob");
            StatePrintHelper(this).Print("Posting new blob\n");
            mTransaction = NULL;

            Net::Ptr<Net::ITransaction> ptr = new ("PostBlob") Net::Transaction_PostContentBlob(mUploadable->GetContentType(), mComplete->mUrl.c_str(), mUploadable->GetContentSlot(), mUploadable->GetContentSize(), mThumbnailId);
            TheNetwork::Get().StartTransaction(ptr, this);
        }
            break;




        case Event_Update:
            if (mError != kUploadErrorNone)
            {
                TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            }
            else if (mTransaction)
            {

                Net::CastPtr<Net::Transaction_PostContentBlob> ptr(mTransaction);
                mUploadable->UploadComplete(ptr->GetBlobId());

                TransitionTo(&StateOnlineUpload::UpdateStats);
            }
            break;

        case Event_RequestExit:

            TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            break;

        case Event_Exit:

            mTransaction = NULL;
            break;
    }

}

/**
  \brief State function: adds the upload to the player's stats (NUM_PHOTO_UPLOADS or NUM_VIDEO_UPLOADS), then
         checks the upload achievements.
  \param event  The flow event.
*/
// 0x82C6FB80
#line 1124
void StateOnlineUpload::UpdateStats(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            DEBUG_SetOnlineStatus("Updating Upload Stats");
            StatePrintHelper(this).Print("Updating Upload Stats\n");
            mTransaction = NULL;

            const char *statName = "NUM_VIDEO_UPLOADS";
            if (mUploadable->GetContentType() == Net::CT_ScreenShot)
            {
                statName = "NUM_PHOTO_UPLOADS";
            }

            Net::Ptr<Net::ITransaction> ptr = new ("UpdateStat") Net::Transaction_SetStat(statName, 1.0f, Fesl::STAT_UPDATE_INCREMENT);
            TheNetwork::Get().StartTransaction(ptr, this);
        }
            break;




        case Event_Update:
            if (mError != kUploadErrorNone)
            {
                TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            }
            else if (mTransaction)
            {

                StateOnlineAchievements *achievements = GetState<StateOnlineAchievements>();
                achievements->DoCheckPostUploadAchievements();
                TransitionToSubState(&StateOnlineUpload::CheckAchievements, achievements);
            }
            break;

        case Event_RequestExit:

            TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            break;

        case Event_Exit:

            mTransaction = NULL;
            break;
    }

}

/**
  \brief State function: waits for the achievement check (a sub state), then leaves the upload server.
  \param event  The flow event.
*/
// 0x82C40930
#line 1177
void StateOnlineUpload::CheckAchievements(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            DEBUG_SetOnlineStatus("Checking Achievements");
            StatePrintHelper(this).Print("Checking Achievements\n");
            break;










        case Event_SubstateExit:

            TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            break;

        case Event_RequestExit:

            TransitionTo(&StateOnlineUpload::DisconnectFromUploadServer);
            break;
    }

}

/**
  \brief Reads the uploadable's thumbnail into mReadBuffer, allocated from a container allocator kept in
         mAllocator (freed when PostThumbnail leaves).
  \return  Whether the uploadable has a thumbnail.
*/
// 0x82C409E8
#line 1211
bool StateOnlineUpload::OpenThumbnail()
{
    XCORE_ASSERT(mReadBuffer == NULL);

    XCORE_ASSERT(mAllocator == NULL);
    mAllocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().AcquireContainerAllocator();
    XCORE_ASSERT(mAllocator != NULL);

    if (mUploadable->GetThumbnailData(reinterpret_cast<void **>(&mReadBuffer), &mReadBufferSize, *mAllocator))
    {
        XCORE_ASSERT(mReadBuffer != NULL);
        XCORE_ASSERT(mReadBufferSize != 0);
        return true;
    }
    else
    {
        SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().ReleaseContainerAllocator();
        mAllocator = NULL;
        return false;
    }
}

/** \brief Sends the server the upload's meta data: content type, slot, size, CRC and file extension. */
// 0x82C40BE8
#line 1234
void StateOnlineUpload::SendMetaData()
{
    Net::AutoPtr<Net::Message_UploadMetaData> metaData;
    metaData->mType = mUploadable->GetContentType();
    metaData->mSlot = mUploadable->GetContentSlot();
    metaData->mSize = mUploadable->GetContentSize();
    metaData->mCRC = mCRC;

    const char *extension = mUploadable->GetContentExtension();
    XCORE_ASSERT(strlen(extension) <= 3);
    rw::core::stdc::StringnCopy(metaData->mExtension, extension, sizeof(metaData->mExtension));
    metaData->mExtension[sizeof(metaData->mExtension) - 1] = '\0';


    TheNetwork::Get().SendMessage(metaData, kUploadServerId, false);
}

/** \brief Allocates mReadBuffer (kUploadReadBufferSize bytes) from a container allocator kept in mAllocator. */
// 0x82C40F20
#line 1253
void StateOnlineUpload::AllocateReadBuffer()
{

    XCORE_ASSERT(mAllocator == NULL);
    mAllocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().AcquireContainerAllocator();
    XCORE_ASSERT(mAllocator != NULL);
    mReadBuffer = static_cast<char *>(mAllocator->Alloc(kUploadReadBufferSize, "ReadBuffer", 0));
    XCORE_ASSERT(mReadBuffer != NULL);
}

/** \brief Frees mReadBuffer and gives its container allocator back. */
// 0x82C41030
#line 1264
void StateOnlineUpload::FreeReadBuffer()
{
    XCORE_ASSERT(mAllocator);
    XCORE_ASSERT(mReadBuffer);
    mAllocator->Free(mReadBuffer, 0);
    SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().ReleaseContainerAllocator();
    mAllocator = NULL;
    mReadBuffer = NULL;
}

/**
  \brief Network events while attached: joining and leaving the upload server (mConnected), errors and
         disconnection (mError), and completed transactions (mTransaction).
  \param event  The network event.
*/
// 0x82C4F4A0
#line 1276
void StateOnlineUpload::OnEvent(const Sk8::Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Net::OE_Disconnected:

            mError = kUploadErrorDisconnected;
            break;

        case Net::OE_GameJoined:

            mConnected = true;
            break;

        case Net::OE_GameLeft:

            mConnected = false;
            // Leaving while still connecting: the server could not be joined.
            if (mIsConnecting)
            {
                mError = kUploadErrorNoServer;
            }
            break;

        case Net::OE_Error:

            mError = kUploadErrorNoServer;
            mConnected = false;
            break;

        case Net::OE_OnTransactionCompleted:

            mTransaction = static_cast<const Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;
            break;
    }
}

/**
  \brief Messages of the upload server: whether the upload may start, the acknowledgements of the batches, and
         the upload's result.
  \param msg    The message.
  \param srcId  The sender (only the upload server is expected).
*/
// 0x82C4F5A0
#line 1318
void StateOnlineUpload::OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId)
{
    if (srcId != kUploadServerId)
    {
        XCORE_ASSERT(0);
        return;
    }

    switch (msg->GetType())
    {
        case Net::MT_UploadStart:
        {
            Net::CastPtr<Net::Message_UploadStart> startMsg(msg);
            if (startMsg->mResult == Net::Message_UploadStart::SR_Ok)
            {
                StatePrintHelper(this).Print("Ready to start upload\n");
                mBegin = true;
            }
            else
            {
                StatePrintHelper(this).Print("Can't start upload. Reason [%d]\n", startMsg->mResult);
                mError = kUploadErrorStartRefused;
            }
        }
            break;
        case Net::MT_UploadComplete:
        {
            Net::CastPtr<Net::Message_UploadComplete> completeMsg(msg);
            mComplete = completeMsg;
        }
            break;
        case Net::MT_UploadResponse:
        {
            Net::CastPtr<Net::Message_UploadResponse> ackMsg(msg);
            const unsigned int batchId = ackMsg->mBatchId;
            eastl::fixed_vector<Sk8::Net::Ptr<UploadBatch>,32,1,eastl::allocator>::iterator it = eastl::find_if(mBatches.begin(), mBatches.end(), FindBatchById(batchId));
            if (it != mBatches.end())
            {
                (*it)->OnAck(ackMsg->mMask, ackMsg->mCRC);
            }
            else
            {
                StatePrintHelper(this).Print("Received ack message for dead batch %d\n", batchId);
            }
        }
            break;
    }


}

} // namespace Flow
} // namespace Sk8
