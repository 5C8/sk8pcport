// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateOnlineDownload: downloads one file for an IDownloadable: finds the blob (by content type and slot), gets its
/// URL, reads the file's HTTP headers for its size, then reads the file (over HTTP through a transaction, or in chunks
/// through an rw file system async operation) into the buffer the downloadable creates.

#include "StateOnlineDownload.h"

#include "main/flow/FlowFactory.h"
#include "net/net.h"
#include "net/NetBlobs.h"
#include "net/netoutputevent.h"
#include "net/nettransactions.h"
#include "net/NetUtil.h"
#include "rw/core/filesys/directory.h"

namespace Sk8 {
namespace Flow {

enum
{
    kDownloadWaitTicks = 15,        ///< WaitState: ticks between getting the headers and getting the file.
    kDownloadChunkSize = 0x8000,    ///< ReadNextChunk: bytes read per async read.
    kDownloadErrorRead = -2,        ///< mError: an async read returned less than asked for.
    kDownloadErrorCancelled = -1,   ///< mError: the async operation was cancelled.
    kDownloadErrorOpen = 404,       ///< mError: the async operation failed (reported as HTTP "not found").
    kDownloadHTTPOk = 200,          ///< DownloadComplete result of a file read through the file system.
    kDownloadWaitForever = -1       ///< AsyncOp::GetStatus timeout: until the operation ends (EA::Thread::kTimeoutNone's value).
};

#line 19
static StateRegObject sRegStateOnlineDownload(STATE_OnlineDownload, CreateHelper<StateOnlineDownload>);

/**
  \brief Makes the download state, with nothing to download.
  \param manager  The flow manager.
*/
// 0x82C610A8
#line 26
StateOnlineDownload::StateOnlineDownload(Manager *manager) : StateOnlineBase(manager)
{
    Reset();
}

/** \brief Forgets the download: blob, URL, transaction, downloadable, buffer, file handle and read position. */
// 0x82C4F850
#line 33
void StateOnlineDownload::Reset()
{
    mBlobId = 0;
    mUrl = "";
    mTransaction = NULL;
    mDownloadable = NULL;
    mError = 0;
    mType = Sk8::Net::CT_Unknown;
    mSlot = -1;
    mBuffer = NULL;
    mSize = 0;
    mHandle = NULL;
    mAsyncOp = rw::core::filesys::AsyncOp();
    mReadPos = 0;
    mReadSize = 0;
}

/** \brief Leaving the state: waits for a running file operation, closes the file, stops listening to the network
    and forgets the download. */
// 0x82C4FA08
#line 52
void StateOnlineDownload::OnLeaveState()
{
    if (mAsyncOp.GetStatus() == rw::core::filesys::AsyncOp::OPSTATUS_PENDING)
    {
        mAsyncOp.GetStatus(kDownloadWaitForever);
        mAsyncOp = rw::core::filesys::AsyncOp();
    }

    if (mHandle != NULL)
    {
        mAsyncOp.Close(mHandle, NULL, NULL, 0);
        mAsyncOp.GetStatus(kDownloadWaitForever);
    }

    StateOnlineBase::OnLeaveState();
    Reset();
}

/**
  \brief Downloads the blob of a content type in a slot (the blob is looked up first).
  \param type          The content type.
  \param slot          The slot.
  \param downloadable  Creates the buffer and gets the progress and the result.
*/
// 0x82C782F0
#line 72
void StateOnlineDownload::DoFileDownload(Sk8::Net::ContentType type, int slot, const Sk8::Net::Ptr<Sk8::Net::IDownloadable> &downloadable)
{
    Reset();
    mType = type;
    mSlot = slot;
    mDownloadable = downloadable;

    TransitionTo(&StateOnlineDownload::GetBlobState);
}

/**
  \brief Downloads the file at a URL.
  \param url           The URL.
  \param downloadable  Creates the buffer and gets the progress and the result.
*/
// 0x82C78368
#line 84
void StateOnlineDownload::DoFileDownload(const char *url, const Sk8::Net::Ptr<Sk8::Net::IDownloadable> &downloadable)
{
    Reset();
    mUrl = url;
    mDownloadable = downloadable;

    TransitionTo(&StateOnlineDownload::GetHeadersState);
}

/**
  \brief Downloads a blob (its URL is looked up first).
  \param blobId        The blob.
  \param downloadable  Creates the buffer and gets the progress and the result.
*/
// 0x82C6FDD0
#line 95
void StateOnlineDownload::DoFileDownload(__int64 blobId, const Sk8::Net::Ptr<Sk8::Net::IDownloadable> &downloadable)
{
    Reset();
    mBlobId = blobId;
    mDownloadable = downloadable;

    TransitionTo(&StateOnlineDownload::GetUrlState);
}

/**
  \brief State function: lists the blobs of mType in mSlot (at most one) and gets the URL of the one found.
  \param event  The flow event.
*/
// 0x82C6FE40
#line 106
void StateOnlineDownload::GetBlobState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            XCORE_ASSERT(mType != Net::CT_Unknown && mType != Net::CT_Adidas);
            mTransaction = NULL;
            Sk8::Net::Ptr<Sk8::Net::Transaction_ListContentBlobs> query = new ("QueryBlob") Sk8::Net::Transaction_ListContentBlobs(mType, mSlot, -1);
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(query, this);
        }
            break;




        case Event_Update:
            if (mError != 0)
            {
                TransitionToExit();
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {

                Sk8::Net::CastPtr<Sk8::Net::Transaction_ListContentBlobs> query(mTransaction);
                if (query)
                {
                    XCORE_ASSERT(query->GetBlobInfoCount() <= 1);

                    if (query->GetBlobInfoCount() != 0)
                    {
                        mBlobId = query->GetBlobInfo(0).blobId;
                    }

                    if (mBlobId != Net::INVALID_BLOBID)
                    {
                        TransitionTo(&StateOnlineDownload::GetUrlState);
                    }
                    else
                    {
                        TransitionToExit();
                    }
                }
                else
                {
                    XCORE_ASSERT(xFAIL);
                    TransitionToExit();
                }
            }

            break;

case Event_RequestExit:
            TransitionToExit();

            break;
    }
#line 167
}

/**
  \brief State function: gets the content of the blob mBlobId, which is the URL of the file, and opens the file.
  \param event  The flow event.
*/
// 0x82C6B3B0
#line 171
void StateOnlineDownload::GetUrlState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            XCORE_ASSERT(mBlobId != Net::INVALID_BLOBID);
            mTransaction = NULL;
            Sk8::Net::Ptr<Sk8::Net::Transaction_GetContentBlob> content = new ("GetContent") Sk8::Net::Transaction_GetContentBlob(mBlobId);
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(content, this);
        }
            break;




        case Event_Update:
            if (mError != 0)
            {
                TransitionToExit();
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {

                Sk8::Net::CastPtr<Sk8::Net::Transaction_GetContentBlob> content(mTransaction);
                if (content)
                {
                    if (content->GetContentSize() != 0)
                    {
                        mUrl = static_cast<const char *>(content->GetContent());
                        TransitionTo(&StateOnlineDownload::OpenFileState);
                    }
                    else
                    {
                        // An empty blob holds no URL.
                        XCORE_ASSERT(xFAIL);
                        TransitionToExit();
                    }
                }
                else
                {

                    XCORE_ASSERT(xFAIL);
                    TransitionToExit();
                }
            }

            break;

        case Event_RequestExit:
            TransitionToExit();

            break;
    }
#line 230
}

/**
  \brief State function: gets the HTTP headers of the file at mUrl for its size, makes the downloadable create a
         buffer that size, then waits a little before getting the file.
  \param event  The flow event.
*/
// 0x82C70178
#line 234
void StateOnlineDownload::GetHeadersState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            XCORE_ASSERT(!mUrl.empty());
            mTransaction = NULL;
            Sk8::Net::Ptr<Sk8::Net::Transaction_GetHTTPFileHeader> header = new ("GetContent") Sk8::Net::Transaction_GetHTTPFileHeader(mUrl.c_str());
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(header, this);
        }
            break;




        case Event_Update:
            if (mError != 0)
            {
                TransitionToExit();
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {

                Sk8::Net::CastPtr<Sk8::Net::Transaction_GetHTTPFileHeader> headers(mTransaction);
                if (headers)
                {
                    mSize = headers->GetFileSize();
                    if (mSize != 0)
                    {
                        mBuffer = mDownloadable->CreateBuffer(mSize);
                        if (mBuffer != NULL)
                        {
                            TransitionTo(&StateOnlineDownload::WaitState);
                        }
                        else
                        {
                            TransitionToExit();
                        }
                    }
                    else
                    {
                        TransitionToExit();
                    }
                }
                else
                {

                    XCORE_ASSERT(xFAIL);
                    TransitionToExit();
                }
            }

            break;

        case Event_RequestExit:
            TransitionToExit();

            break;
    }
#line 299
}

/**
  \brief State function: waits kDownloadWaitTicks ticks, then gets the file.
  \param event  The flow event.
*/
// 0x82C6B6F8
#line 303
void StateOnlineDownload::WaitState(EventType event)
{
    switch (event)
    {
        case Event_Update:
#line 315
            if (GetTicksInState() > kDownloadWaitTicks)
            {
                TransitionTo(&StateOnlineDownload::GetFileState);
            }
            break;

        case Event_RequestExit:
#line 323
            TransitionToExit();
            break;
    }
#line 332
}

/**
  \brief State function: gets the file at mUrl over HTTP into the buffer and hands it to the downloadable.
  \param event  The flow event.
*/
// 0x82C613C0
#line 336
void StateOnlineDownload::GetFileState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            XCORE_ASSERT(mBuffer != NULL && mSize != 0);
            mTransaction = NULL;
            Sk8::Net::Ptr<Sk8::Net::Transaction_GetHTTPFile> file = new ("GetFile") Sk8::Net::Transaction_GetHTTPFile(mUrl.c_str(), mBuffer, mSize);
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(file, this);
        }
            break;




        case Event_Update:
            if (mError != 0)
            {
                TransitionToExit();
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {

                Sk8::Net::CastPtr<Sk8::Net::Transaction_GetHTTPFile> file(mTransaction);
                if (file)
                {
                    mDownloadable->DownloadComplete(file->GetHTTPResult(), file->GetFile(), file->GetFileSize());
                }
                else
                {


                    XCORE_ASSERT(xFAIL);
                }
                TransitionToExit();

            }
            break;

        case Event_RequestExit:
            TransitionToExit();
            break;
    }
#line 386
}

/**
  \brief State function: opens the file at mUrl through the file system, makes the downloadable create a buffer
         the file's size and reads the file (ReadFileState). Failures end in ErrorState.
  \param event  The flow event.
*/
// 0x82C61678
#line 390
void StateOnlineDownload::OpenFileState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            XCORE_ASSERT(mHandle == NULL);

            char realUrl[256];
            Sk8::Net::FixupUrl(mUrl.c_str(), realUrl, sizeof(realUrl));

            mAsyncOp.Open(realUrl, rw::core::filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, 0);

            mDownloadable->DownloadProgress(0);
        }
            break;




        case Event_Update:
            if (mError != 0)
            {
                mAsyncOp.Cancel();
            }

            switch (mAsyncOp.GetStatus())
            {
                case rw::core::filesys::AsyncOp::OPSTATUS_FAILED:

                    StatePrintHelper(this).Print("Open Failed!, exiting\n");
                    TransitionToError(kDownloadErrorOpen);
                    break;

                case rw::core::filesys::AsyncOp::OPSTATUS_CANCELLED:

                    StatePrintHelper(this).Print("Canceled Failed!, exiting\n");
                    TransitionToError(kDownloadErrorCancelled);
                    break;



                case rw::core::filesys::AsyncOp::OPSTATUS_PENDING:
                    break;



                case rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE:
                    mHandle = mAsyncOp.GetResultHandle();
                    mSize = static_cast<unsigned int>(rw::core::filesys::GetSize(mHandle));

                    StatePrintHelper(this).Print("File Is Size: %u bytes\n", mSize);
                    if (mSize != 0)
                    {
                        mBuffer = mDownloadable->CreateBuffer(mSize);
                        if (mBuffer != NULL)
                        {
                            TransitionTo(&StateOnlineDownload::ReadFileState);
                        }
                        else
                        {
                            TransitionToExit();
                        }
                    }
                    else
                    {
                        StatePrintHelper(this).Print("Error: File Is Size 0\n");
                        TransitionToExit();
                    }
                    break;

                default:
                    XCORE_ASSERT_MSG(xFAIL, "Unknown Async Op Result %d!", mAsyncOp.GetStatus());
                    break;
            }
            break;



        case Event_RequestExit:
            mAsyncOp.Cancel();
            break;
    }
#line 479
}

/**
  \brief State function: reads the open file into the buffer chunk by chunk (reporting the progress), then hands it
         to the downloadable. Failures end in ErrorState.
  \param event  The flow event.
*/
// 0x82C4FB10
#line 483
void StateOnlineDownload::ReadFileState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            XCORE_ASSERT(mHandle != NULL);
            ReadNextChunk();
            break;





        case Event_Update:
            if (mError != 0)
            {
                mAsyncOp.Cancel();
            }

            switch (mAsyncOp.GetStatus())
            {
                case rw::core::filesys::AsyncOp::OPSTATUS_FAILED:

                    StatePrintHelper(this).Print("Open Failed!, exiting\n");
                    TransitionToError(kDownloadErrorOpen);
                    break;

                case rw::core::filesys::AsyncOp::OPSTATUS_CANCELLED:

                    StatePrintHelper(this).Print("Canceled Failed!, exiting\n");
                    TransitionToError(kDownloadErrorCancelled);
                    break;

                case rw::core::filesys::AsyncOp::OPSTATUS_PENDING:
                    break;





                case rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE:

                    if (mAsyncOp.GetResultSize() != mReadSize)
                    {
                        StatePrintHelper(this).Print("Error: Read Error");
                        TransitionToError(kDownloadErrorRead);
                    }
                    else
                    {


                        mReadPos += mReadSize;
                        int percent = static_cast<int>(static_cast<float>(mReadPos) / static_cast<float>(mSize) * 100.0f);
                        mDownloadable->DownloadProgress(percent);
                        if (mReadPos == mSize)
                        {
                            // Done: the file system read stands in for an HTTP download.
                            mDownloadable->DownloadComplete(kDownloadHTTPOk, mBuffer, mSize);
                            TransitionToExit();
                        }
                        else
                        {
                            ReadNextChunk();
                        }
                    }
                    break;

                default:
                    XCORE_ASSERT_MSG(xFAIL, "Unknown Async Op Result %d!", mAsyncOp.GetStatus());
                    break;
            }
            break;



        case Event_RequestExit:
            mAsyncOp.Cancel();
            break;
    }
#line 569
}

/**
  \brief Ends the download with an error (ErrorState).
  \param errorCode  The error (mError).
*/
// 0x82C41140
#line 573
void StateOnlineDownload::TransitionToError(int errorCode)
{
    mError = errorCode;
    TransitionTo(&StateOnlineDownload::ErrorState);
}

/**
  \brief State function after an error: exits on the next update.
  \param event  The flow event.
*/
// 0x82C346D8
#line 581
void StateOnlineDownload::ErrorState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            XCORE_ASSERT(mError != 0);
            break;




        case Event_Update:
            TransitionToExit();
            break;
    }
#line 608
}

/** \brief Starts reading the next chunk (at most kDownloadChunkSize bytes) of the open file into the buffer at
    mReadPos; mReadSize is its size. */
// 0x82C34750
#line 612
void StateOnlineDownload::ReadNextChunk()
{
    const unsigned int readEnd = eastl::min_alt<unsigned int>(mReadPos + kDownloadChunkSize, mSize);

    mReadSize = readEnd - mReadPos;
    mAsyncOp.Read(mHandle, static_cast<char *>(mBuffer) + mReadPos, mReadPos, mReadSize, NULL, NULL, 0);
}

/**
  \brief Network events while attached: a disconnection or an error ends the running step (mError); a completed
         transaction is kept for the state function, its error, if any, in mError.
  \param event  The network event.
*/
// 0x82C4FE68
#line 622
void StateOnlineDownload::OnEvent(const Sk8::Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Sk8::Net::OE_Disconnected:
        {
            const Sk8::Net::OutputEvent_Disconnected msg = static_cast<const Sk8::Net::OutputEvent_Disconnected &>(event);
            mError = msg.mErrorCode;
            break;
        }


        case Sk8::Net::OE_Error:
            mError = static_cast<const Sk8::Net::OutputEvent_Error &>(event).mCode;

            break;

        case Sk8::Net::OE_OnTransactionCompleted:
            mTransaction = static_cast<const Sk8::Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;
            if (mTransaction->HasError())
            {
                mError = mTransaction->GetErrorCode();
            }

            break;
    }
#line 650
}

} // namespace Flow
} // namespace Sk8
