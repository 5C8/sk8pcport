// (c) Electronic Arts. All Rights Reserved.
/// \file
/// StateOnlineMovie: plays an online video: gets the URL stored in the video's blob, swaps a flash video (.flv) for
/// the VP6 AVI the server keeps next to it, then either downloads that file (StateOnlineDownload) or streams it
/// into the front end's Apt movie player, which the front end drives with the MoviePlay/Stop/Exit messages.
#include "StateOnlineMovie.h"
#include "StateOnlineDownload.h"
#include "fe/apt/aptintegration.h"
#include "fe/apt/aptmovieintegration.h"
#include "main/flow/FlowFactory.h"
#include "net/net.h"
#include "net/NetBlobs.h"
#include "net/nethttpfile.h"
#include "net/netoutputevent.h"
#include "net/nettransactions.h"
#include "net/NetUtil.h"

#include <string.h>

namespace Sk8 {
namespace Flow {

/**
  \brief Tells whether a movie URL names a flash video.
  \param url  The movie URL.
  \return     True when the URL contains ".flv".
*/
// 0x82C20418
#line 28
bool IsFlvMovie(const char *url)
{
    return strstr(url, ".flv") != NULL;
}

/**
  \brief Copies a movie URL and replaces its three-letter extension with "avi".
  \param url         The movie URL; at least 8 characters, with a '.' four characters from the end.
  \param buffer      Receives the AVI URL.
  \param bufferSize  Size of buffer; longer than url.
*/
// 0x82C20460
#line 35
void MakeAviName(const char *url, char *buffer, unsigned int bufferSize)
{
    unsigned int length = strlen(url);
    XCORE_ASSERT(length < bufferSize);
    XCORE_ASSERT(length >= 8);
    XCORE_ASSERT(url[length-4] == '.');
    rw::core::stdc::StringnCopy(buffer, url, bufferSize);
    buffer[length - 3] = 'a';
    buffer[length - 2] = 'v';
    buffer[length - 1] = 'i';
    buffer[length] = '\0';
}

static StateRegObject sRegStateOnlineMovie(STATE_OnlineMovie, CreateHelper<StateOnlineMovie>);

/**
  \brief Makes the movie state, with no movie.
  \param manager  The flow manager.
*/
// 0x82C62E90
#line 53
StateOnlineMovie::StateOnlineMovie(Manager *manager) : StateOnlineBase(manager)
{
    Reset();
}

/** \brief Forgets the movie: blob, URL, error, download target, transaction, queued message and the disconnect. */
// 0x82C51AA0
#line 60
void StateOnlineMovie::Reset()
{
    mBlobId = 0;
    mUrl = "";
    mError = 0;
    mDownloadable = NULL;
    mTransaction = NULL;
    mMessage = NULL;
    mDisconnected = false;
}

/** \brief Leaving the state: stops listening to the network and forgets the movie. */
// 0x82C51C68
#line 73
void StateOnlineMovie::OnLeaveState()
{
    StateOnlineBase::OnLeaveState();
    Reset();
}

/**
  \brief Takes the front end's movie control messages (play, stop, exit) one at a time; PlayState handles the
         kept message on its next update.
  \param msg  The message.
  \return     FR_Filtered when kept, FR_Queue while another one waits, else FR_NotFiltered.
*/
// 0x82C51CC8
#line 81
FilterResult StateOnlineMovie::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_MoviePlay:
        case MESSAGE_MovieStop:
        case MESSAGE_MovieExit:

            if (!mMessage)
            {
                mMessage = msg;
                return FR_Filtered;
            }
            return FR_Queue;
    }




    return FR_NotFiltered;
}

/**
  \brief Starts downloading a movie: gets its URL, then hands the file to StateOnlineDownload.
  \param blobId        Blob holding the movie's URL.
  \param downloadable  Receives the downloaded file.
*/
// 0x82C83270
#line 105
void StateOnlineMovie::DoMovieDownload(__int64 blobId, const Sk8::Net::Ptr<Sk8::Net::IDownloadable> &downloadable)
{
    Reset();

    mBlobId = blobId;
    mDownloadable = downloadable;
    TransitionTo(&StateOnlineMovie::GetUrlState);
}

/**
  \brief Starts playing a movie: gets its URL, then streams it into the Apt movie player.
  \param blobId  Blob holding the movie's URL.
*/
// 0x82C832E0
#line 116
void StateOnlineMovie::DoMovieView(__int64 blobId)
{
    Reset();
    mBlobId = blobId;
    TransitionTo(&StateOnlineMovie::GetUrlState);
}

/**
  \brief State function: gets the content of the blob mBlobId, which is the movie's URL. A flash video goes on to
         TryGetAviState; anything else, or no URL, fails.
  \param event  The flow event.
*/
// 0x82C7DCE8
#line 125
void StateOnlineMovie::GetUrlState(EventType event)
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

            if (mError != 0 || mDisconnected)
            {
                TransitionTo(&StateOnlineMovie::PlayMovieFailed);
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {

                Sk8::Net::CastPtr<Sk8::Net::Transaction_GetContentBlob> content(mTransaction);
                if (content)
                {
                    if (content->GetContentSize() != 0)
                    {
                        mUrl = static_cast<const char *>(content->GetContent());
                        StatePrintHelper(this).Print("Url is %s\n", mUrl.c_str());

                        const bool isFlv = IsFlvMovie(mUrl.c_str());

                        if (isFlv)
                        {
                            TransitionTo(&StateOnlineMovie::TryGetAviState);
                        }
                        else
                        {
                            // Only flash videos are played (through their AVI copy).
                            TransitionTo(&StateOnlineMovie::PlayMovieFailed);
                        }
                    }
                    else
                    {
                        TransitionTo(&StateOnlineMovie::PlayMovieFailed);
                    }
                }
                else
                {


                    XCORE_ASSERT(xFAIL);
                    TransitionTo(&StateOnlineMovie::PlayMovieFailed);
                }
            }
            break;


        case Event_RequestExit:
            TransitionToExit();
            break;


        case Event_Exit:
            mTransaction = NULL;
            break;
    }

}

/**
  \brief State function: asks the web server for the header of the movie's AVI copy. When it is there, the AVI URL
         replaces the movie URL and the file is downloaded (DoMovieDownload, as the sub state StateOnlineDownload)
         or played (PlayState); otherwise the movie fails.
  \param event  The flow event.
*/
// 0x82C79008
#line 199
void StateOnlineMovie::TryGetAviState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Trying to get the VP6-Flipped movie\n");
            XCORE_ASSERT(!mUrl.empty());
            char aviName[256];
            MakeAviName(mUrl.c_str(), aviName, sizeof(aviName));

            mTransaction = NULL;
            Sk8::Net::Ptr<Sk8::Net::Transaction_GetHTTPFileHeader> ptr = new ("GetContent") Sk8::Net::Transaction_GetHTTPFileHeader(aviName);
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(ptr, this);
        }
            break;



        case Event_Update:

            if (mError != 0 || mDisconnected)
            {
                TransitionTo(&StateOnlineMovie::PlayMovieFailed);
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {

                Sk8::Net::CastPtr<Sk8::Net::Transaction_GetHTTPFileHeader> header(mTransaction);
                if (header)
                {
                    if (header->GetHTTPResult() == 200 && header->GetFileSize() != 0)
                    {
                        mUrl = header->GetUrl();
                        StatePrintHelper(this).Print("Avi Url is %s\n", mUrl.c_str());

                        if (mDownloadable)
                        {
                            StateOnlineDownload *download = GetState<StateOnlineDownload>();
                            download->DoFileDownload(mUrl.c_str(), mDownloadable);
                            TransitionToSubState(&StateOnlineMovie::DownloadState, download);
                        }
                        else
                        {
                            TransitionTo(&StateOnlineMovie::PlayState);
                        }
                    }
                    else
                    {
                        // No AVI copy on the server.
                        TransitionTo(&StateOnlineMovie::PlayMovieFailed);
                    }
                }
                else
                {





                    XCORE_ASSERT(xFAIL);
                    TransitionTo(&StateOnlineMovie::PlayMovieFailed);
                }
            }

            break;

        case Event_RequestExit:
            TransitionToExit();

            break;

        case Event_Exit:
            mTransaction = NULL;
            break;
    }

}

/**
  \brief State function for a movie that cannot be played: aborts the network file reads and stops the Apt movie
         player, then ends once the player is cleaned up.
  \param event  The flow event.
*/
// 0x82C41BA0
#line 354
void StateOnlineMovie::PlayMovieFailed(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            Sk8::Net::SetNetworkFileAbort(true);

            SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get().getAptMovieInt()->Stop();

            break;



        case Event_Update:

            if (SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get().getAptMovieInt()->IsCleanedUp())
            {
                TransitionToExit();
            }


            break;




        case Event_Exit:

            Sk8::Net::SetNetworkFileAbort(false);

            break;
    }
}

/**
  \brief State function: streams the movie URL into the Apt movie player (paused) and carries out the front end's
         play, stop and exit messages; an error or a disconnect fails the movie.
  \param event  The flow event.
*/
// 0x82C51D90
#line 391
void StateOnlineMovie::PlayState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            char url[256];

            Sk8::Net::FixupUrl(mUrl.c_str(), url, sizeof(url));
            SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get().getAptMovieInt()->Init(url, 1.0f, false);
        }
            break;



        case Event_Update:

            if (mError != 0 || mDisconnected)
            {
                TransitionTo(&StateOnlineMovie::PlayMovieFailed);
            }
            else if (mMessage)  // FilterImpl kept a front end message
            {
                if (mMessage->mType == MESSAGE_MoviePlay)
                {
                    SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get().getAptMovieInt()->Play();
                }
                else if (mMessage->mType == MESSAGE_MovieStop)
                {
                    SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get().getAptMovieInt()->Stop();
                }
                else if (mMessage->mType == MESSAGE_MovieExit)
                {
                    TransitionTo(&StateOnlineMovie::CleanupMovieState);
                }
                else
                {
                    XCORE_ASSERT_MSG(false, "Unknown message type %d\n", mMessage->mType);
                }

                mMessage = NULL;
            }
            break;


        case Event_RequestExit:
            TransitionTo(&StateOnlineMovie::CleanupMovieState);
            break;


        case Event_Exit:
            SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get().getAptMovieInt()->Stop();

            mMessage = NULL;
            mTransaction = NULL;
            break;
    }

}

/**
  \brief State function: stops the Apt movie player and ends once it is cleaned up, half a second at the earliest.
  \param event  The flow event.
*/
// 0x82C41CB8
#line 453
void StateOnlineMovie::CleanupMovieState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Cleaning Up movie\n");
            SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get().getAptMovieInt()->Stop();
            break;






        case Event_Update:

            if (GetSecondsInState() > 0.5f && SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get().getAptMovieInt()->IsCleanedUp())
            {
                StatePrintHelper(this).Print("Cleaning Up Complete!\n");
                TransitionToExit();
            }
            break;
    }










}

/**
  \brief State function while StateOnlineDownload downloads the movie as the sub state; the state ends with it.
  \param event  The flow event.
*/
// 0x82C41DF8
#line 491
void StateOnlineMovie::DownloadState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Downloading movie %s\n", mUrl.c_str());
            break;




        case Event_SubstateExit:

            TransitionToExit();
            break;



        case Event_RequestExit:

            TransitionToExit();
            break;
    }





}

/**
  \brief Network events: a disconnect sets mDisconnected; an error, or a completed transaction that failed, sets
         mError; a completed transaction is kept for the state function.
  \param event  The network event.
*/
// 0x82C52030
#line 524
void StateOnlineMovie::OnEvent(const Sk8::Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Sk8::Net::OE_Disconnected:

            mDisconnected = true;
            break;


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


}

} // namespace Flow
} // namespace Sk8
