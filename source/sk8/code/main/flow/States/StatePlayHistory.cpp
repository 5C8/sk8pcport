// (c) Electronic Arts. All Rights Reserved.
/// \file
/// StatePlayHistory: the smartphone's play history: asks the online service for the recent online games of the
/// player's game type and fills the sidekick's play history list with them, and opens the messenger or a profile
/// (from the Xbox guide) over it.
#include "stateplayhistory.h"
#include "netchallenge.h"
#include "statemessenger.h"
#include "stateonlineprofile.h"
#include "statesmartphone.h"
#include "be/be_online.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "fe/online/common/playhistorymanager.h"
#include "fesl/hubsingle.h"
#include "generated/attribsys/classes/challenges.h"
#include "Localizer/localizer.hpp"
#include "main/flow/FlowFactory.h"
#include "net/net.h"
#include "net/netoutputevent.h"
#include "net/nettransactions.h"
#include "net/NetUtil.h"
#include "scaffold/attrib/attribsysutils.h"
#include <string.h>
namespace Sk8 {
namespace Flow {
#line 22
static StateRegObject sRegStatePlayHistory(STATE_PlayHistory, CreateHelper<StatePlayHistory>);

enum
{
    kPlayHistoryTransactionType = 16    ///< Transaction_GetPlayHistory::GetType().
};

/**
  \brief Makes the play history state, idle.
  \param manager  The flow manager.
*/
// 0x82C5BA30
#line 28
StatePlayHistory::StatePlayHistory(Manager *manager) : StateOnlineBase(manager)
{
    Reset();
}

/** \brief Forgets the requests (messenger, back, selection, guide profile) and the received data. */
// 0x82C45BC8
#line 33
void StatePlayHistory::Reset()
{
    StatePrintHelper(this).Print("Reseting flow state\n");
    mMessengerOpen = false;
    mGoBack = false;
    mSelectionPending = false;
    mSelectedIndex = 0;
    mDataReady = false;
    mViewProfileFromGuide = false;
    mGotoProfileFootage = false;
    mUserId = -1;
}

/** \brief Opens the play history: empties the sidekick's play history list and gets the games again. */
// 0x82CA2EE0
#line 46
void StatePlayHistory::DoPlayHistory()
{
    StatePrintHelper(this).Print("DoPlayHistory\n");
    mDataReady = false;

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    FE::PlayHistoryManager *playHistory = be_sk->GetPlayHistoryManager();
    playHistory->Reset();

    TransitionTo(&StatePlayHistory::PlayHistoryOpen);
}

/**
  \brief The play history is not entered by a message.
  \param msg  The message.
  \return     False.
*/
// 0x82C24848
#line 63
bool StatePlayHistory::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/**
  \brief Takes the smartphone's messages while the play history is open: closing the smartphone (exit, queued),
         the messenger toggle, a selection, back, and a profile to view from the Xbox guide.
  \param msg  The message.
  \return     FR_Queue to close the smartphone, FR_Filtered for the other messages it handles, else FR_NotFiltered.
*/
// 0x82C380A8
#line 70
FilterResult StatePlayHistory::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_ToggleMessenger:

            mMessengerOpen = true;
            return FR_Filtered;


        case MESSAGE_CloseSmartPhone:
        case MESSAGE_SetSmartPhoneState:

            RequestExit();

            return FR_Queue;


        case MESSAGE_SmartPhoneSelection:

            return FR_Filtered;

        case MESSAGE_FE_GoBack:
            mGoBack = true;

            return FR_Filtered;


        case MESSAGE_FE_ViewProfileFromGuide:
        {
            const StateMessage_FE_ViewProfileFromGuide *guide = static_cast<const StateMessage_FE_ViewProfileFromGuide *>(msg.get());



            mViewProfileFromGuide = true;

            mUserId = guide->mUserId;

            strncpy(mProfileName, guide->mProfileName, sizeof(mProfileName) - 1);
            mProfileName[sizeof(mProfileName) - 1] = 0;

            mGotoProfileFootage = guide->mGoToFootage;
            return FR_Filtered;
        }

        default:
            return FR_NotFiltered;
    }
}

/**
  \brief The play history is not entered by a message (AcceptImpl takes none): fails.
  \param msg  The message.
*/
// 0x82C5BBB8
#line 121
void StatePlayHistory::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(xFAIL);
    TransitionToFail();
}

/**
  \brief State function while the list is shown: opens the messenger (MessengerOpen) or a profile from the guide
         over it, goes back, or, until the data came, asks for the games of the player's online game type
         (WaitingForData). A lost connection exits.
  \param event  The flow event.
*/
// 0x82C9E5F8
#line 131
void StatePlayHistory::PlayHistoryOpen(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Entering PlayHistoryOpen");
            break;





        case Event_Update:

            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)


            {

                if (mMessengerOpen)
                {
                    StatePrintHelper(this).Print("Opening Messenger\n");
                    StateMessenger *messenger = GetState<StateMessenger>();
                    XCORE_ASSERT(messenger);
                    messenger->DoMessenger();
                    TransitionToSubState(&StatePlayHistory::MessengerOpen, messenger);


                    mMessengerOpen = false;
                }
                else if (mGoBack)
                {
                    mGoBack = false;
                    TransitionToExit();
                }
                else if (!mDataReady)
                {
                    // Ask for the games of the player's online game type.
                    BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                    Sk8::Net::Transaction_GetPlayHistory::PlayHistoryFilter filter = Sk8::Net::Transaction_GetPlayHistory::PHF_Any;



                    switch (onlineBackEnd->GetOnlineGameType())
                    {
                        case BE::eONLINE_RANKED:
                            filter = Sk8::Net::Transaction_GetPlayHistory::PHF_Ranked;
                            break;
                        case BE::eONLINE_UNRANKED:
                            filter = Sk8::Net::Transaction_GetPlayHistory::PHF_Unranked;
                            break;
                        default:
                            XCORE_ASSERT_MSG(false, "Invalid game type");
                            break;
                    }

                    Sk8::Net::Ptr<Sk8::Net::ITransaction> transaction1 = new ("Transaction_GetPlayHistory") Sk8::Net::Transaction_GetPlayHistory(filter);
                    SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(transaction1, this);
                    TransitionTo(&StatePlayHistory::WaitingForData);
                }
                else if (mViewProfileFromGuide)
                {
                    mViewProfileFromGuide = false;
                    StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                    XCORE_ASSERT(profile);

                    if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                    {
                        TransitionToSubState(&StatePlayHistory::PlayHistoryOpen, profile);
                    }
                }
            }
            else
            {


                TransitionToExit();
            }
            break;
        case Event_RequestExit: TransitionToExit(); break;
        case Event_Exit:
            StatePrintHelper(this).Print("Exiting PlayHistoryOpen");
            break;
    }

}

/**
  \brief State function while the messenger is open over the list: back to PlayHistoryOpen when it closes.
  \param event  The flow event.
*/
// 0x82C45C48
#line 221
void StatePlayHistory::MessengerOpen(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Entering MessengerOpen");

            break;

        case Event_SubstateExit:
            TransitionTo(&StatePlayHistory::PlayHistoryOpen);
            break;








        case Event_RequestExit:
            TransitionToExit();
            break;


        case Event_Exit:
            StatePrintHelper(this).Print("Exiting MessengerOpen");
            break;
    }

}

/**
  \brief State function while the games are asked for: shows the sidekick's loading icon, drops the requests made
         meanwhile and returns to PlayHistoryOpen once OnEvent has the data. A lost connection or back exits.
  \param event  The flow event.
*/
// 0x82C9E998
#line 257
void StatePlayHistory::WaitingForData(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering WaitingForData");


            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            be_sk->ShowOnlineLoadingIcon();
        }
            break;




        case Event_Update:

            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                TransitionToExit();
            }

            if (mSelectionPending)
            {
                mSelectionPending = false;
            }


            if (mMessengerOpen)
            {
                mMessengerOpen = false;
            }

            if (mGoBack)
            {
                mGoBack = false;
                TransitionToExit();
            }
            if (mDataReady)
            {
                TransitionTo(&StatePlayHistory::PlayHistoryOpen);
            }

            break;

        case Event_RequestExit:

            TransitionToExit();

            break;
        case Event_Exit:
        {
            StatePrintHelper(this).Print("Exiting WaitingForData");


            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            be_sk->RemoveOnlineLoadingIcon();
        }
            break;
    }
}

/** \brief Leaving the state: stops listening to the network and forgets everything. */
// 0x82C5BC28
#line 324
void StatePlayHistory::OnLeaveState()
{
    StateOnlineBase::OnLeaveState();
    Reset();
}

/**
  \brief Switches the sidekick to a smartphone screen.
  \param screen  The screen.
*/
// 0x82C5BCC8
#line 330
void StatePlayHistory::LoadScreen(eSmartphoneScreens screen)
{
    XCORE_ASSERT_MSG(screen < eSMARTPHONE_SCREEN_Count, "Screen out of range");

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
    be_sk->SwitchSidekickSubScreen(StateSmartPhone::gSmartphoneScreens[screen]);
}

/**
  \brief The string id of a placement (1st to 8th, else "did not finish").
  \param placement   The placement (0: first).
  \param buffer      Gets the string id.
  \param bufferSize  The size of buffer.
*/
// 0x82C24858
#line 339
void StatePlayHistory::GetPlacementString(int placement, char *buffer, unsigned int bufferSize)
{
    switch (placement)
    {
        case 0:
            rw::core::stdc::StringnCopy(buffer, "ID_COMMON_TABLE_1ST", bufferSize);
            break;
        case 1:
            rw::core::stdc::StringnCopy(buffer, "ID_COMMON_TABLE_2ND", bufferSize);
            break;
        case 2:
            rw::core::stdc::StringnCopy(buffer, "ID_COMMON_TABLE_3RD", bufferSize);
            break;
        case 3:
            rw::core::stdc::StringnCopy(buffer, "ID_COMMON_TABLE_4TH", bufferSize);
            break;
        case 4:
            rw::core::stdc::StringnCopy(buffer, "ID_COMMON_TABLE_5TH", bufferSize);
            break;
        case 5:
            rw::core::stdc::StringnCopy(buffer, "ID_COMMON_TABLE_6TH", bufferSize);
            break;
        case 6:
            rw::core::stdc::StringnCopy(buffer, "ID_COMMON_TABLE_7TH", bufferSize);
            break;
        case 7:
            rw::core::stdc::StringnCopy(buffer, "ID_COMMON_TABLE_8TH", bufferSize);
            break;
        default:
            rw::core::stdc::StringnCopy(buffer, "ID_RACE_DNF", bufferSize);
            break;
    }
    buffer[bufferSize - 1] = 0;
}

/**
  \brief Network events: the play history transaction's result fills the sidekick's play history list (one row
         per game with a challenge: name, skill type, location, placement and score) and marks the data ready.
  \param event  The network event.
*/
// 0x82C683F8
#line 374
void StatePlayHistory::OnEvent(const Sk8::Net::OutputEvent &event)
{
    if (event.mType == Sk8::Net::OE_OnTransactionCompleted)
    {


        Sk8::Net::Ptr<Sk8::Net::ITransaction> ptr = static_cast<const Sk8::Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;
        if (ptr->GetType() == kPlayHistoryTransactionType)
        {


            Sk8::Net::CastPtr<Sk8::Net::Transaction_GetPlayHistory> playhistoryData(ptr);

            const int numGames = playhistoryData->GetNumberOfGames();
            StatePrintHelper(this).Print("Play history received with %d entries\n", numGames);

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            FE::PlayHistoryManager *playHistory = be_sk->GetPlayHistoryManager();

            for (int i = 0; i < numGames; ++i)
            {

                if (playhistoryData->GetHistoryGameByIndex(i).challengeKey[0] != 0)
                {

                    StatePrintHelper(this).Print("Game %d, position %d, challengeKey %s, score %d\n", i, playhistoryData->GetHistoryGameByIndex(i).position, playhistoryData->GetHistoryGameByIndex(i).challengeKey, playhistoryData->GetHistoryGameByIndex(i).score);

                    char placementText[128];

                    GetPlacementString(playhistoryData->GetHistoryGameByIndex(i).position, placementText, sizeof(placementText));

                    unsigned __int64 challengeKey;

                    AttribSysUtils::StringToKey(playhistoryData->GetHistoryGameByIndex(i).challengeKey, challengeKey);
                    Attrib::Gen::challenges challenge(challengeKey, 0);



                    if (challenge.IsValid())
                    {

                        const Sk8::Challenge::eChallengeTypes type = challenge.ChallengeType();
                        const Sk8::Net::ChallengeType netType = Sk8::Net::GetNetChallengeType(type);

                        // The challenge's skill type: race or trick.
                        char typeText[128];
                        const Sk8::Net::ChallengeSkillType skillType = Sk8::Net::GetChallengeSkillType(netType);
                        switch (skillType)
                        {
                            case Sk8::Net::Skill_Race:
                                rw::core::stdc::StringnCopy(typeText, "ID_MESSENGER_RACE", sizeof(typeText));
                                break;
                            case Sk8::Net::Skill_Trick:
                                rw::core::stdc::StringnCopy(typeText, "ID_MESSENGER_TRICK", sizeof(typeText));
                                break;
                            default:
                                typeText[0] = 0;
                                break;
                        }

                        eastl::basic_string<char, eastl::allocator> locationString(playhistoryData->GetHistoryGameByIndex(i).challengeKey);   // the key until the challenge names its location

                        if (challenge.LocationID() != NULL)
                        {
                            locationString = challenge.LocationID();
                            StatePrintHelper(this).Print("Location is %s\n", locationString.c_str());
                        }

                        char scoreText[128];

                        EA::Localizer::LocalizerManager::FormatNumber(scoreText, playhistoryData->GetHistoryGameByIndex(i).score, true);


                        StatePrintHelper(this).Print("Challenge name is %s, of type %s, which is of type %s at %s, placed %s with score %s", challenge.DebugName(), Sk8::GetOnlineChallengeName(type), typeText, locationString.c_str(), placementText, scoreText);
                        FE::sPlayHistoryEntry entry(Sk8::GetOnlineChallengeName(type), typeText, locationString, placementText, scoreText);

                        playHistory->AddEntry(entry);
                    }
                }
            }

            playHistory->Print();

            playHistory->SetIsReady(true);
            mDataReady = true;
        }




    }




}

} // namespace Flow
} // namespace Sk8
