// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateOnlineAchievements: grants the achievements that depend on online data (the player's ranking
/// statistics after a game or an upload, the reviews of the player's uploaded content).

#include "StateOnlineAchievements.h"

#include "main/flow/FlowFactory.h"
#include "net/net.h"
#include "net/netachievements.h"
#include "net/NetBlobs.h"
#include "net/netinputevent.h"
#include "net/netoutputevent.h"
#include "net/netranking.h"
#include "net/NetUtil.h"

// The online skill rating that grants Enduring Icon.
static const float kEnduringIconSkillThreshold = 2000.0f;
namespace Sk8 {
namespace Flow {

/**
  \brief Whether content of a type can be uploaded (and reviewed): videos and screenshots.
  \param ct  The content type.
  \return    True for CT_Video and CT_ScreenShot.
*/
// 0x82C203D8
#line 28
bool IsValidUploadableContent(Sk8::Net::ContentType ct)
{
    return ct == Sk8::Net::CT_Video || ct == Sk8::Net::CT_ScreenShot;
}

// Registers the state with the flow factory at static initialization.
static StateRegObject sRegStateOnlineAchievements(STATE_OnlineAchievements, CreateHelper<StateOnlineAchievements>);

/**
  \brief Makes the achievements state, with no transaction running.
  \param manager  The flow manager.
*/
// 0x82C62868
#line 37
StateOnlineAchievements::StateOnlineAchievements(Manager *manager) : StateOnlineBase(manager)
{
    Reset();
}

/** \brief Clears the last error and drops the transaction. */
// 0x82C51468
#line 42
void StateOnlineAchievements::Reset()
{
    mError = 0;
    mTransaction = NULL;
}

/**
  \brief Checks the Skate Celebrity achievement (enough reviews of an uploaded video or photo) unless
         it is already granted; then the state fails at once.
*/
// 0x82C6BFF8
#line 50
void StateOnlineAchievements::DoCheckSkateCelebrity()
{
    Reset();

    if (!Sk8::Net::IsAchievementGranted(Sk8::Net::AT_SkateCelebrity))
    {
        TransitionTo(&StateOnlineAchievements::CheckSkateCelebrityAchievement);
    }
    else
    {
        // Nothing left to check.
        TransitionToFail();
    }

}

/** \brief Checks the achievements granted by the player's online statistics after a game. */
// 0x82C62AA8
#line 68
void StateOnlineAchievements::DoCheckPostGameAchievements()
{
    Reset();

    TransitionTo(&StateOnlineAchievements::CheckPostGameAchievements);
}

/** \brief Checks the achievements granted by the player's upload counts after an upload. */
// 0x82C62B08
#line 77
void StateOnlineAchievements::DoCheckPostUploadAchievements()
{
    Reset();

    TransitionTo(&StateOnlineAchievements::CheckPostUploadAchievements);
}

/**
  \brief State function: fetches the local player's achievement statistics and grants the streak,
         session, skill and win achievements they reach, then exits.
  \param event  The flow event.
*/
// 0x82C51510
#line 86
void StateOnlineAchievements::CheckPostGameAchievements(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("CheckPostGameAchievements...\n");
            mTransaction = NULL;

            Sk8::Net::Ptr<Sk8::Net::Transaction_GetAchievementStats> ptr = new ("Net::Transaction_GetAchievementStats") Sk8::Net::Transaction_GetAchievementStats(Sk8::Net::GetLocalPeerID());
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(ptr, this);
        }
            break;






        case Event_Update:
            if (mError != 0)
            {
                TransitionToExit();
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {
                Sk8::Net::CastPtr<Sk8::Net::Transaction_GetAchievementStats> ptr(mTransaction);
                const Sk8::Net::Transaction_GetAchievementStats::Result &result = ptr->GetResult();

                if (result.streak >= 3)
                {
                    Sk8::Net::GrantAchievement(Sk8::Net::AT_WarmingUp, 0);
                }

                if (result.streak >= 6)
                {
                    Sk8::Net::GrantAchievement(Sk8::Net::AT_EnFuego, 0);
                }

                if (result.sessions >= 50)
                {
                    Sk8::Net::GrantAchievement(Sk8::Net::AT_OnlineAddict, 0);
                }

                if (result.skill >= kEnduringIconSkillThreshold)
                {
                    Sk8::Net::GrantAchievement(Sk8::Net::AT_EnduringIcon, 0);
                }

                if (result.wins >= 20)
                {
                    Sk8::Net::GrantAchievement(Sk8::Net::AT_Youreawinner, 0);
                }

                TransitionToExit();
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
  \brief State function: fetches the local player's achievement statistics and grants the photo and
         video upload achievements they reach, then exits.
  \param event  The flow event.
*/
// 0x82C517E0
#line 159
void StateOnlineAchievements::CheckPostUploadAchievements(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("CheckPostUploadAchievement...\n");
            mTransaction = NULL;

            Sk8::Net::Ptr<Sk8::Net::Transaction_GetAchievementStats> ptr = new ("Net::Transaction_GetAchievementStats") Sk8::Net::Transaction_GetAchievementStats(Sk8::Net::GetLocalPeerID());
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(ptr, this);
        }
            break;






        case Event_Update:
            if (mError != 0)
            {
                TransitionToExit();
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {
                Sk8::Net::CastPtr<Sk8::Net::Transaction_GetAchievementStats> ptr(mTransaction);
                const Sk8::Net::Transaction_GetAchievementStats::Result &result = ptr->GetResult();

                if (result.photoUploads >= 6)
                {
                    Sk8::Net::GrantAchievement(Sk8::Net::AT_SkatesTopModel, 0);
                }

                if (result.videoUploads >= 1)
                {
                    Sk8::Net::GrantAchievement(Sk8::Net::AT_Exhibitionist, 0);
                }

                TransitionToExit();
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
  \brief State function: lists the player's uploaded content and grants Skate Celebrity when a video
         or a photo has at least 20 reviews, then exits.
  \param event  The flow event.
*/
// 0x82C62B68
#line 217
void StateOnlineAchievements::CheckSkateCelebrityAchievement(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Checking the SkateCelebrity Achievement...\n");
            mTransaction = NULL;

            Sk8::Net::Ptr<Sk8::Net::Transaction_ListContentBlobs> ptr = new ("Net::Transaction_ListContentBlobs") Sk8::Net::Transaction_ListContentBlobs(Sk8::Net::CT_Unknown, -1, -1);
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(ptr, this);
        }
            break;






        case Event_Update:
            if (mError != 0)
            {
                TransitionToExit();
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {
                Sk8::Net::CastPtr<Sk8::Net::Transaction_ListContentBlobs> ptr(mTransaction);
                if (ptr && ptr->GetBlobInfoCount() != 0)
                {
                    const unsigned int blobCount = ptr->GetBlobInfoCount();
                    for (unsigned int i = 0; i < blobCount; ++i)
                    {
                        const Sk8::Net::BlobInfo &info = ptr->GetBlobInfo(i);

                        if (IsValidUploadableContent(info.contentType) && info.reviewCount >= 20)
                        {

                            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(Sk8::Net::InputEvent_GrantAchievement(Sk8::Net::AT_SkateCelebrity));
                        }
                    }
                }
                TransitionToExit();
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
  \brief Network events while attached: a disconnection or an error ends the running check (mError),
         a completed transaction is kept for the state function.
  \param event  The network event.
*/
// 0x82C51A50
#line 277
void StateOnlineAchievements::OnEvent(const Sk8::Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Sk8::Net::OE_Error:
        {
            const Sk8::Net::OutputEvent_Error &error = static_cast<const Sk8::Net::OutputEvent_Error &>(event);
            mError = error.mCode;
            break;
        }

        case Sk8::Net::OE_Disconnected:
            mError = -1;
            break;


        case Sk8::Net::OE_OnTransactionCompleted:
            mTransaction = static_cast<const Sk8::Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;
            break;
    }
}

} // namespace Flow
} // namespace Sk8
