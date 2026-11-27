// (c) Electronic Arts. All Rights Reserved.
/// \file
/// StateOnlineLeaderboard: the smartphone's online leaderboards (overall, trick, race, S.K.A.T.E. and event
/// rankings, as top 50, the player's own position or friends) and the own-the-spot (OTS) leaderboards of a
/// spot: requests the ranking stats, turns them into leaderboard entries, and opens the messenger, gamer card
/// or profile of a listed player.
#include "stateonlineleaderboard.h"
#include "statemessenger.h"
#include "stateonlineprofile.h"
#include "statesmartphone.h"
#include "be/be.h"
#include "be/be_online.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "be/map/be_spotbible.h"
#include "EASTL/sort.h"
#include "fe/online/common/leaderboardmanager.h"
#include "Localizer/localizer.hpp"
#include "main/flow/FlowFactory.h"
#include "net/net.h"
#include "net/netinputevent.h"
#include "net/netoutputevent.h"
#include "net/netranking.h"
#include "net/NetUtil.h"
#include "net/xbox2/netutil.h"
#include <string.h>

namespace Sk8 {
namespace Flow {

typedef SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> > TheNetwork;

// Registers the state with the flow factory at static initialization.
#line 32
static StateRegObject sRegStateOnlineLeaderboard(STATE_OnlineLeaderboard, CreateHelper<StateOnlineLeaderboard>);

/**
  \brief Makes the leaderboard state with no request pending (Reset).
  \param manager  The flow manager.
*/
// 0x82C5AB30
#line 37
StateOnlineLeaderboard::StateOnlineLeaderboard(Manager *manager) : StateOnlineBase(manager)
{
    Reset();
}

/** \brief Clears every request, the OTS spot keys and the profile to view. */
// 0x82C456F8
#line 42
void StateOnlineLeaderboard::Reset()
{
    StatePrintHelper(this).Print("Reseting flow state\n");
    mMessengerOpen = false;
    mGoBack = false;
    mSelectionPending = false;
    mSelectedIndex = 0;
    mDataReady = false;
    mOptionPressed = false;
    mViewGamerCard = false;
    mViewProfile = false;
    mSkaterIndex = 0;
    mSwitchSmartPhoneState = false;
    mIsOTS = false;
    mOTSFromCareer = false;
    mOTSChallengeKey = (unsigned __int64)-1;
    mNewOTSChallengeKey = (unsigned __int64)-1;
    mViewProfileFromGuide = false;
    mGotoProfileFootage = false;
    mUserId = -1;
    mNextLeaderboardType = false;
    mPreviousLeaderboardType = false;


}

/** \brief Opens the smartphone leaderboards: the leaderboard data is requested again. */
// 0x82CA3D98
#line 68
void StateOnlineLeaderboard::DoLeaderboard()
{
    StatePrintHelper(this).Print("DoLeaderboard\n");
    mDataReady = false;

    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();
    leaderboard.Clear();

    TransitionTo(&StateOnlineLeaderboard::LeaderboardOpen);
}

/**
  \brief Opens the OTS leaderboard of a spot from the career (the spot bible's owned spots page through it).
  \param challengeKey  The spot's challenge key.
*/
// 0x82CA1960
#line 84
void StateOnlineLeaderboard::DoOTS(unsigned __int64 challengeKey)
{

    mIsOTS = true;
    mOTSFromCareer = true;
    mOTSChallengeKey = challengeKey;
    mNewOTSChallengeKey = challengeKey;
    StatePrintHelper(this).Print("DoOTS\n");
    mDataReady = false;

    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();
    leaderboard.Clear();


    leaderboard.SetOTSFromCareer(true);
    leaderboard.SetChallengeKey(mOTSChallengeKey);
    static_cast<BE::SpotBibleBackend *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_SPOTBIBLE))->SetCareerNewlyOwnedSpot(mOTSChallengeKey);

    TransitionTo(&StateOnlineLeaderboard::OTSLeaderboardOpen);
}

/** \brief Opens the OTS leaderboard of the current offline own-the-spot spot (not from the career). */
// 0x82CA1A70
#line 110
void StateOnlineLeaderboard::DoOTS()
{

    mIsOTS = true;
    StatePrintHelper(this).Print("DoOTS\n");
    mDataReady = false;

    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();
    leaderboard.Clear();
    mOTSChallengeKey = leaderboard.GetCurrentOwnTheSpot();
    leaderboard.SetChallengeKey(mOTSChallengeKey);
    leaderboard.SetOTSFromCareer(false);
    mNewOTSChallengeKey = mOTSChallengeKey;

    TransitionTo(&StateOnlineLeaderboard::OTSLeaderboardOpen);
}

/**
  \brief The leaderboard is entered through DoLeaderboard/DoOTS only, never by a message.
  \param msg  The message.
  \return     False.
*/
// 0x82C24828
#line 133
bool StateOnlineLeaderboard::AcceptImpl(const Net::Ptr<StateMessage> &msg)
{
    return false;
}

/**
  \brief Takes the smartphone's leaderboard messages: each sets a request the state functions handle on their
         next update. Paging through OTS spots picks the next or previous spot key right away.
  \param msg  The message.
  \return     FR_Filtered for a taken message, FR_Queue to leave the smartphone, else FR_NotFiltered.
*/
// 0x82C5AC70
#line 140
FilterResult StateOnlineLeaderboard::FilterImpl(const Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {

        case MESSAGE_ToggleMessenger:
            mMessengerOpen = true;
            return FR_Filtered;


        case MESSAGE_SetSmartPhoneState:
        {

            mSwitchSmartPhoneState = true;
            // An OTS leaderboard opened from the career stays; else the smartphone leaves the leaderboard.
            if (mIsOTS && mOTSFromCareer)
                return FR_Filtered;

            RequestExit();
            return FR_Queue;
        }


        case MESSAGE_SmartPhoneSelection:
        {
            const StateMessage_SmartPhoneSelection *selection = static_cast<const StateMessage_SmartPhoneSelection *>(msg.get());
            mSelectionPending = true;
            mSelectedIndex = selection->mSelectedIndex;
            return FR_Filtered;
        }

        case MESSAGE_FE_GoBack:
            mGoBack = true;
            return FR_Filtered;


        case MESSAGE_CloseSmartPhone:
            RequestExit();
            return FR_Queue;



        case MESSAGE_ViewGamercard:
            mViewGamerCard = true;
            return FR_Filtered;


        case MESSAGE_FE_ViewProfile:
            mViewProfile = true;
            return FR_Filtered;


        case MESSAGE_FE_OptionPressed:
            mOptionPressed = true;
            return FR_Filtered;


        case MESSAGE_FE_GetNextLeaderboard:
        {
            if (mIsOTS)
            {

                if (mOTSFromCareer)
                {
                    mNewOTSChallengeKey = static_cast<BE::SpotBibleBackend *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_SPOTBIBLE))->GetNextOwnedSpotKey(mOTSChallengeKey);


                    if (mNewOTSChallengeKey == (unsigned __int64)-1)
                    {
                        // No other owned spot: stay on this one.
                        mNewOTSChallengeKey = mOTSChallengeKey;
                        return FR_Filtered;
                    }
                }
                else
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    mNewOTSChallengeKey = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick))->GetLeaderboardManager().GetNextOfflineOwntheSpot();
                }
            }

            mNextLeaderboardType = true;



            return FR_Filtered;
        }

        case MESSAGE_FE_GetPreviousLeaderboard:
        {
            if (mIsOTS)
            {

                if (mOTSFromCareer)
                {
                    mNewOTSChallengeKey = static_cast<BE::SpotBibleBackend *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_SPOTBIBLE))->GetPrevOwnedSpotKey(mOTSChallengeKey);


                    if (mNewOTSChallengeKey == (unsigned __int64)-1)
                    {
                        mNewOTSChallengeKey = mOTSChallengeKey;
                        return FR_Filtered;
                    }
                }
                else
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    mNewOTSChallengeKey = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick))->GetLeaderboardManager().GetPreviousOfflineOwntheSpot();
                }
            }


            mPreviousLeaderboardType = true;


            return FR_Filtered;
        }

        case MESSAGE_FE_ViewProfileFromGuide:
        {
            const StateMessage_FE_ViewProfileFromGuide *viewMsg = static_cast<const StateMessage_FE_ViewProfileFromGuide *>(msg.get());
            mViewProfileFromGuide = true;
            mUserId = viewMsg->mUserId;
            strncpy(mProfileName, viewMsg->mProfileName, sizeof(mProfileName) - 1);
            mProfileName[sizeof(mProfileName) - 1] = '\0';
            mGotoProfileFootage = viewMsg->mGoToFootage;
            return FR_Filtered;
        }
    }

    return FR_NotFiltered;
}

/**
  \brief Never called (AcceptImpl takes no message): fails the state.
  \param msg  The message.
*/
// 0x82C5B008
#line 275
void StateOnlineLeaderboard::EnterImpl(const Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(xFAIL);
    TransitionToFail();
}

/**
  \brief State function: the smartphone leaderboard. Handles the requests FilterImpl set (messenger, a listed
         player's gamer card or profile, the next filter or leaderboard type) and, while the data is not ready,
         requests the stats of the current type and filter (top 50, the player's own position, friends) and
         waits for them (WaitingForData).
  \param event  The flow event.
*/
// 0x82CA1B68
#line 285
void StateOnlineLeaderboard::LeaderboardOpen(EventType event)
{
    switch (event)
    {







        case Event_Update:
        {


            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                RequestExit();
            }
            else if (mSwitchSmartPhoneState)
            {

                TransitionToExit();
            }
            else if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateOnlineLeaderboard::MessengerOpen, messenger);


                mMessengerOpen = false;
            }
            else if (mSelectionPending)
            {
                mSelectionPending = false;

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();

                if (leaderboard.GetNumEntries() > 0)
                {
                    mSkaterIndex = mSelectedIndex;

                    // The choice popup offers the listed player's gamer card and profile (MESSAGE_ViewGamercard,
                    // MESSAGE_FE_ViewProfile).

                    be_sk->OpenXboxProfileChoicePopup(leaderboard.GetEntry(mSkaterIndex).mSkaterName.c_str());
                }
            }
















            else if (mGoBack)
            {
                mGoBack = false;
                TransitionToExit();
            }
            else if (mOptionPressed)
            {
                mOptionPressed = false;

                // The next filter (top 50, my score, friends): requested again below.
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();
                leaderboard.SetNextFilter();
                leaderboard.Clear();

                mDataReady = false;
            }
            else if (mViewGamerCard)
            {
                mViewGamerCard = false;

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();

                unsigned __int64 myXUID = leaderboard.GetEntry(mSkaterIndex).mPlatformData.xuid;
                if (Net::CanUserViewGamercardForUser(Net::Xbox2_GetUserIndex(), &myXUID))
                {
                    TheNetwork::Get().PostEvent(Net::InputEvent_ShowGamerCard(leaderboard.GetEntry(mSkaterIndex).mPlatformData));
                }
                else
                {
                    StateManagerBackEnd &popupManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *popupSidekick = static_cast<BackEndState_Sidekick *>(popupManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    popupSidekick->OpenCannotViewGamerCardForUserPopup();
                }
            }



            else if (mViewProfile)
            {
                mViewProfile = false;

                BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_EXTERNAL);

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();

                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfile(leaderboard.GetEntry(mSkaterIndex).mUserId, leaderboard.GetEntry(mSkaterIndex).mSkaterName.c_str(), false, false))
                {
                    TransitionToSubState(&StateOnlineLeaderboard::ViewProfile, profile);
                }
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateOnlineLeaderboard::LeaderboardOpen, profile);     // shipped: waits in this state, not ViewProfile
                }
            }
            else if (mNextLeaderboardType)
            {
                mNextLeaderboardType = false;
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();
                if (leaderboard.GetType() != FE::eLBTYPE_OVERALL)
                {
                    leaderboard.SetNextType();
                    leaderboard.Clear();
                    mDataReady = false;
                }
            }
            else if (mPreviousLeaderboardType)
            {
                mPreviousLeaderboardType = false;
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();
                if (leaderboard.GetType() != FE::eLBTYPE_OVERALL)
                {
                    leaderboard.SetPreviousType();
                    leaderboard.Clear();
                    mDataReady = false;
                }
            }
            else if (!mDataReady)
            {
                // Request the current leaderboard's data.
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();






                const FE::eLeaderboardFilter mode = leaderboard.GetMode();

                leaderboard.SetIsReady(false);
                switch (leaderboard.GetType())
                {
                case FE::eLBTYPE_OVERALL:
                {
                    switch (mode)
                    {
                        case FE::eLBFILTER_TOP50:
                        {
                            Net::Ptr<Net::ITransaction> transaction1 = new ("Transaction_GetOverallStatsForTOPNUsers") Net::Transaction_GetOverallStatsForTopNUsers(1, 50);
                            TheNetwork::Get().StartTransaction(transaction1, this);
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;
                        }

                        case FE::eLBFILTER_FRIENDS:
                            // The friends list comes back to OnEvent, which requests their stats.
                            TheNetwork::Get().PostEvent(Net::InputEvent_GetFriendList());
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;


                        case FE::eLBFILTER_MYSCORE:
                        {
                            __int64 userIds[Net::MAX_STATS_NUM_USERS];
                            userIds[0] = Net::GetLocalPeerID();
                            Net::Ptr<Net::ITransaction> transaction2 = new ("Transaction_GetOverallStatsForUsers") Net::Transaction_GetOverallStatsForUsers(userIds, 1, false);
                            TheNetwork::Get().StartTransaction(transaction2, this);
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;
                        }
                    }
                    break;
                }


                case FE::eLBTYPE_OVERALL_TRICK:
                {
                    switch (mode)
                    {
                        case FE::eLBFILTER_TOP50:
                        {
                            Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetSkillOverallStatsForTopNUsers") Net::Transaction_GetSkillOverallStatsForTopNUsers(1, 50, Net::Skill_Trick);
                            TheNetwork::Get().StartTransaction(transaction, this);
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;
                        }

                        case FE::eLBFILTER_FRIENDS:
                            // The friends list comes back to OnEvent, which requests their stats.
                            TheNetwork::Get().PostEvent(Net::InputEvent_GetFriendList());
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;



                        case FE::eLBFILTER_MYSCORE:
                        {
                            __int64 userIds[Net::MAX_STATS_NUM_USERS];
                            userIds[0] = Net::GetLocalPeerID();
                            Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetSkillOverallStatsForUsers") Net::Transaction_GetSkillOverallStatsForUsers(userIds, 1, Net::Skill_Trick, false);
                            TheNetwork::Get().StartTransaction(transaction, this);
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;
                        }
                    }
                    break;
                }

                case FE::eLBTYPE_OVERALL_RACE:
                {
                    switch (mode)
                    {
                        case FE::eLBFILTER_TOP50:
                        {
                            Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetSkillOverallStatsForTopNUsers") Net::Transaction_GetSkillOverallStatsForTopNUsers(1, 50, Net::Skill_Race);
                            TheNetwork::Get().StartTransaction(transaction, this);
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;
                        }

                        case FE::eLBFILTER_FRIENDS:
                            // The friends list comes back to OnEvent, which requests their stats.
                            TheNetwork::Get().PostEvent(Net::InputEvent_GetFriendList());
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;



                        case FE::eLBFILTER_MYSCORE:
                        {
                            __int64 userIds[Net::MAX_STATS_NUM_USERS];
                            userIds[0] = Net::GetLocalPeerID();
                            Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetSkillOverallStatsForUsers") Net::Transaction_GetSkillOverallStatsForUsers(userIds, 1, Net::Skill_Race, false);
                            TheNetwork::Get().StartTransaction(transaction, this);
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;
                        }
                    }
                    break;
                }



                case FE::eLBTYPE_EVENT0:
                {
                    switch (mode)
                    {
                        case FE::eLBFILTER_TOP50:
                        {
                            Net::Ptr<Net::ITransaction> transaction1 = new ("Transaction_GetSKATEStatsForTopNUsers") Net::Transaction_GetSKATEStatsForTopNUsers(1, 50);
                            TheNetwork::Get().StartTransaction(transaction1, this);
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;
                        }

                        case FE::eLBFILTER_FRIENDS:
                            // The friends list comes back to OnEvent, which requests their stats.
                            TheNetwork::Get().PostEvent(Net::InputEvent_GetFriendList());
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;



                        case FE::eLBFILTER_MYSCORE:
                        {
                            __int64 userIds[Net::MAX_STATS_NUM_USERS];
                            userIds[0] = Net::GetLocalPeerID();
                            Net::Ptr<Net::ITransaction> transaction2 = new ("Transaction_GetSKATEStatsForUsers") Net::Transaction_GetSKATEStatsForUsers(userIds, 1, false);
                            TheNetwork::Get().StartTransaction(transaction2, this);
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;
                        }
                    }
                    break;
                }







                case FE::eLBTYPE_EVENT1:
                case FE::eLBTYPE_EVENT2:
                case FE::eLBTYPE_EVENT3:
                case FE::eLBTYPE_EVENT4:
                case FE::eLBTYPE_EVENT5:
                case FE::eLBTYPE_EVENT6:
                case FE::eLBTYPE_EVENT7:
                case FE::eLBTYPE_EVENT8:
                case FE::eLBTYPE_EVENT9:
                {


                    const Net::ChallengeType challengeType = static_cast<Net::ChallengeType>(leaderboard.GetType() - FE::eLBTYPE_EVENT_START);
                    StatePrintHelper(this).Print("Event #%d selected\n", challengeType);
                    switch (mode)
                    {
                        case FE::eLBFILTER_TOP50:
                        {
                            Net::Ptr<Net::ITransaction> transaction1 = new ("GetChallengeStatsForTopNUsers") Net::Transaction_GetChallengeStatsForTopNUsers(1, 50, challengeType);
                            TheNetwork::Get().StartTransaction(transaction1, this);
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;
                        }

                        case FE::eLBFILTER_FRIENDS:
                            // The friends list comes back to OnEvent, which requests their stats.
                            TheNetwork::Get().PostEvent(Net::InputEvent_GetFriendList());
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;



                        case FE::eLBFILTER_MYSCORE:
                        {
                            __int64 userIds[Net::MAX_STATS_NUM_USERS];
                            userIds[0] = Net::GetLocalPeerID();
                            Net::Ptr<Net::ITransaction> transaction2 = new ("Transaction_GetChallengeStatsForUsers") Net::Transaction_GetChallengeStatsForUsers(challengeType, userIds, 1, true);
                            TheNetwork::Get().StartTransaction(transaction2, this);
                            TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                            break;
                        }
                    }
                    break;
                }

                case FE::eLBTYPE_EVENT10:

                    XCORE_ASSERT_MSG(false, "Online freeskate doesn't have a leaderboard!\n");
                    break;
                }
            }
            break;
        }



        case Event_RequestExit:

            TransitionToExit();
            break;





    }
}

/**
  \brief State function: an own-the-spot (OTS) leaderboard. As LeaderboardOpen, for the spot of mOTSChallengeKey;
         paging (FilterImpl) changes the spot (mNewOTSChallengeKey), which is requested anew. Opened from the
         career, the messenger and the smartphone state messages are ignored.
  \param event  The flow event.
*/
// 0x82C9DB60
#line 692
void StateOnlineLeaderboard::OTSLeaderboardOpen(EventType event)
{
    switch (event)
    {







        case Event_Update:
        {


            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                TransitionToExit();
            }

            else if (mMessengerOpen && !mOTSFromCareer)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateOnlineLeaderboard::MessengerOpen, messenger);


                mMessengerOpen = false;
            }
            else if (mSwitchSmartPhoneState && !mOTSFromCareer)
            {

                TransitionToExit();
            }
            else if (mSelectionPending)
            {
                mSelectionPending = false;

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();

                if (leaderboard.GetNumEntries() > 0)
                {
                    mSkaterIndex = mSelectedIndex;


                    be_sk->OpenXboxProfileChoicePopup(leaderboard.GetEntry(mSkaterIndex).mSkaterName.c_str());
                }
            }








            else if (mGoBack)
            {
                mGoBack = false;
                TransitionToExit();
            }
            else if (mOptionPressed)
            {
                mOptionPressed = false;


                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();
                leaderboard.SetNextFilter();
                leaderboard.Clear();

                mDataReady = false;
            }
            else if (mNewOTSChallengeKey != mOTSChallengeKey)
            {
                mOTSChallengeKey = mNewOTSChallengeKey;
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();
                leaderboard.Clear();
                if (mOTSFromCareer)
                {
                    leaderboard.SetChallengeKey(mOTSChallengeKey);
                }
                else
                {
                    if (mPreviousLeaderboardType)
                    {
                        mPreviousLeaderboardType = false;
                        leaderboard.SetPreviousOfflineOwntheSpot();
                    }
                    else
                    {
                        mNextLeaderboardType = false;
                        leaderboard.SetNextOfflineOwntheSpot();
                    }
                }

                mDataReady = false;
            }
            else if (mViewGamerCard)
            {
                mViewGamerCard = false;

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();

                unsigned __int64 myXUID = leaderboard.GetEntry(mSkaterIndex).mPlatformData.xuid;
                if (Net::CanUserViewGamercardForUser(Net::Xbox2_GetUserIndex(), &myXUID))
                {
                    TheNetwork::Get().PostEvent(Net::InputEvent_ShowGamerCard(leaderboard.GetEntry(mSkaterIndex).mPlatformData));
                }
                else
                {
                    StateManagerBackEnd &popupManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *popupSidekick = static_cast<BackEndState_Sidekick *>(popupManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    popupSidekick->OpenCannotViewGamerCardForUserPopup();
                }
            }



            else if (mViewProfile)
            {

                mViewProfile = false;
                BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_EXTERNAL);

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();

                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfile(leaderboard.GetEntry(mSkaterIndex).mUserId, leaderboard.GetEntry(mSkaterIndex).mSkaterName.c_str(), false, true))
                {
                    TransitionToSubState(&StateOnlineLeaderboard::ViewProfile, profile);
                }
            }
            else if (!mDataReady)
            {
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();


                leaderboard.SetIsReady(false);




                switch (leaderboard.GetMode())
                {
                    case FE::eLBFILTER_TOP50:
                    {
                        Net::Ptr<Net::ITransaction> transaction1 = new ("Transaction_GetOTSStatsForTopNUsers") Net::Transaction_GetOTSStatsForTopNUsers(1, 50, mOTSChallengeKey);
                        TheNetwork::Get().StartTransaction(transaction1, this);
                        TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                        break;
                    }

                    case FE::eLBFILTER_FRIENDS:
                        // The friends list comes back to OnEvent, which requests their stats.
                        TheNetwork::Get().PostEvent(Net::InputEvent_GetFriendList());
                        TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                        break;


                    case FE::eLBFILTER_MYSCORE:
                    {
                        __int64 userIds[Net::MAX_STATS_NUM_USERS];
                        userIds[0] = Net::GetLocalPeerID();
                        Net::Ptr<Net::ITransaction> transaction2 = new ("Transaction_GetOTSStatsForUsers") Net::Transaction_GetOTSStatsForUsers(mOTSChallengeKey, userIds, 1, true);
                        TheNetwork::Get().StartTransaction(transaction2, this);
                        TransitionTo(&StateOnlineLeaderboard::WaitingForData);
                        break;
                    }
                }
            }
            break;
        }



        case Event_RequestExit:

            TransitionToExit();
            break;





    }
}

/**
  \brief State function: waits for the requested leaderboard data (OnEvent sets mDataReady), with the loading icon
         up and the smartphone's input locked; then goes back to the leaderboard.
  \param event  The flow event.
*/
// 0x82C9E448
#line 910
void StateOnlineLeaderboard::WaitingForData(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            be_sk->ShowOnlineLoadingIcon();
            beManager.LockInput();

            break;
        }



        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                // Shipped: the requests below are still handled.
                TransitionToExit();
            }

            if (mSelectionPending)
            {
                mSelectionPending = false;
            }


            if (mOptionPressed)
            {
                mOptionPressed = false;
            }

            if (mGoBack)
            {
                mGoBack = false;
                TransitionToExit();
            }
            if (mDataReady)
            {
                if (mIsOTS)
                {
                    TransitionTo(&StateOnlineLeaderboard::OTSLeaderboardOpen);
                }
                else
                {
                    TransitionTo(&StateOnlineLeaderboard::LeaderboardOpen);
                }
            }

            break;
        }
        case Event_RequestExit:

            TransitionToExit();

            break;

        case Event_Exit:
        {
            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            be_sk->RemoveOnlineLoadingIcon();
            beManager.UnlockInput();
            break;
        }
    }
}

/**
  \brief State function: StateOnlineProfile (a sub state) shows a listed player's profile; then back to the
         leaderboard.
  \param event  The flow event.
*/
// 0x82C37B78
#line 984
void StateOnlineLeaderboard::ViewProfile(EventType event)
{
    switch (event)
    {







        case Event_SubstateExit:
        {
            // Back to the leaderboard the profile was opened from.

            if (mIsOTS)
            {
                TransitionTo(&StateOnlineLeaderboard::OTSLeaderboardOpen);
            }
            else
            {
                TransitionTo(&StateOnlineLeaderboard::LeaderboardOpen);
            }

            break;
        }







    }
}

/**
  \brief State function: the messenger (a sub state) is open; when it closes, back to the leaderboard.
  \param event  The flow event.
*/
// 0x82CA2E48
#line 1022
void StateOnlineLeaderboard::MessengerOpen(EventType event)
{
    switch (event)
    {






        case Event_SubstateExit:
        {
            // The messenger closed.

            if (mIsOTS)
            {
                TransitionTo(&StateOnlineLeaderboard::OTSLeaderboardOpen);
            }
            else
            {
                TransitionTo(&StateOnlineLeaderboard::LeaderboardOpen);
            }
            break;
        }
        case Event_RequestExit:

            TransitionToExit();
            break;





    }
}

/** \brief Leaving the state: stops listening to the network and clears every request. */
// 0x82C5B078
#line 1058
void StateOnlineLeaderboard::OnLeaveState()
{
    StateOnlineBase::OnLeaveState();
    Reset();
}

/**
  \brief Switches the smartphone to a sub screen.
  \param screen  The screen.
*/
// 0x82C5B0D8
#line 1064
void StateOnlineLeaderboard::LoadScreen(eSmartphoneScreens screen)
{
    XCORE_ASSERT_MSG(screen < eSMARTPHONE_SCREEN_Count, "Screen out of range");

    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
    be_sk->SwitchSidekickSubScreen(StateSmartPhone::gSmartphoneScreens[screen]);
}

/**
  \brief The local player has no rank on the current leaderboard: adds an unranked entry for the player (and
         makes it the local user's stats).
  \param platData  The player's platform data.
*/
// 0x82C67AF8
#line 1073
void StateOnlineLeaderboard::HandleUserHasNoRank(Net::PlatformData platData)
{
    char rankString[128];
    char scoreString[128];
    char locationString[16];
    char ppgString[16];

    // Unranked: the rank sorts last.












    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
    EA::Localizer::LocalizerManager::FormatNumber(scoreString, 0, true);
    rw::core::stdc::Snprintf(locationString, sizeof(locationString), "#-");
    EA::Localizer::LocalizerManager::FormatNumber(ppgString, 0.0f, true, 3);
    FE::sLeaderboardEntry entry(Net::GetLocalPeerID(), platData, 0x7FFFFFFF, rankString, Net::GetLocalUserName(), scoreString, locationString, ppgString);


    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();
    leaderboard.AddEntry(entry);
    leaderboard.SetLocalUserStats(entry);
}

/**
  \brief Handles the network events of the leaderboards: a completed stats transaction becomes leaderboard
         entries (or the next request: the local player's stats after a top 50, the ranks around him after
         his own stats), the friends list requests the friends' stats, a disconnect shows what there is.
  \param event  The network output event.
*/
// 0x82C8D3C8
#line 1108
void StateOnlineLeaderboard::OnEvent(const Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Net::OE_OnTransactionCompleted:
        {
            Net::Ptr<Net::ITransaction> ptr = static_cast<const Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;
            switch (ptr->GetType())
            {
                case Net::TT_GetOverallStatsForTopNUsers:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);

                    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();



                    switch (leaderboard.GetMode())
                    {
                        case FE::eLBFILTER_TOP50:
                        {
                            Net::CastPtr<Net::Transaction_GetOverallStatsForTopNUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for Top 50 players: %d stats received\n", statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];
                                char ppgString[128];


                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,overallPoints=%f, numgames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName, statsData->GetPlayerStatsByIndex(i).rank,
                                                             statsData->GetPlayerStatsByIndex(i).overallPoints, statsData->GetPlayerStatsByIndex(i).numGames);

                                EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(i).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(i).overallPoints / numGames, true, 3);









                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, statsData->GetPlayerStatsByIndex(i).rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, "", ppgString);

                                leaderboard.AddEntry(entry);
                            }

                            leaderboard.Print();

                            // Then the local player's own stats.
                            __int64 userIds[Net::MAX_STATS_NUM_USERS];
                            userIds[0] = Net::GetLocalPeerID();
                            Net::Ptr<Net::ITransaction> transaction2 = new ("Transaction_GetOverallStatsForUsers") Net::Transaction_GetOverallStatsForUsers(userIds, 1, false);
                            TheNetwork::Get().StartTransaction(transaction2, this);
                            break;
                        }

                        case FE::eLBFILTER_MYSCORE:
                        {

                            Net::CastPtr<Net::Transaction_GetOverallStatsForTopNUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for My Score: %d stats received\n", statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];
                                char ppgString[128];


                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,overallPoints=%f, numgames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName, statsData->GetPlayerStatsByIndex(i).rank,
                                                             statsData->GetPlayerStatsByIndex(i).overallPoints, statsData->GetPlayerStatsByIndex(i).numGames);

                                EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(i).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(i).overallPoints / numGames, true, 3);









                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, statsData->GetPlayerStatsByIndex(i).rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, "", ppgString);

                                leaderboard.AddEntry(entry);

                                if (entry.mUserId == Net::GetLocalPeerID())
                                {
                                    leaderboard.SetLocalUserStats(entry);
                                }
                            }

                            leaderboard.Print();
                            leaderboard.AddTestData();
                            leaderboard.Sort(FE::SortLeaderBoardEntryByRank());
                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        }
                        break;
                    }


                case Net::TT_GetOverallStatsForUsers:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);

                    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();


                    switch (leaderboard.GetMode())
                    {
                        case FE::eLBFILTER_TOP50:
                        {

                            Net::CastPtr<Net::Transaction_GetOverallStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for user list\n");

                            if (statsData->GetNumberOfPlayers() == 1
                                && statsData->GetPlayerStatsByIndex(0).userId == Net::GetLocalPeerID())
                            {
                                char rankString[128];
                                char scoreString[128];
                                char ppgString[128];



                                StatePrintHelper(this).Print("Local Player userId=%d, username=%s, rank=%d,overallPoints=%f, numgames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(0).userId, statsData->GetPlayerStatsByIndex(0).userName, statsData->GetPlayerStatsByIndex(0).rank,
                                                             statsData->GetPlayerStatsByIndex(0).overallPoints, statsData->GetPlayerStatsByIndex(0).numGames);


                                if (statsData->GetPlayerStatsByIndex(0).rank < 0)
                                {
                                    // Not ranked yet: the localized "unranked" text.

                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(0).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(0).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(0).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(0).overallPoints / numGames, true, 3);









                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(0).userId, statsData->GetPlayerStatsByIndex(0).platformData, statsData->GetPlayerStatsByIndex(0).rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(0).userName, scoreString, "", ppgString);
                                leaderboard.SetLocalUserStats(entry);
                            }

                            leaderboard.AddTestData();

                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        case FE::eLBFILTER_FRIENDS:
                        {
                            Net::CastPtr<Net::Transaction_GetOverallStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for Friends: %d stats received\n", statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];
                                char ppgString[128];


                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,overallPoints=%f, numgames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName, statsData->GetPlayerStatsByIndex(i).rank,
                                                             statsData->GetPlayerStatsByIndex(i).overallPoints, statsData->GetPlayerStatsByIndex(i).numGames);


                                int rank = statsData->GetPlayerStatsByIndex(i).rank;
                                if (rank < 0)
                                {
                                    // Not ranked yet: sorts last, shown as the localized "unranked" text.
                                    rank = 0x7FFFFFFF;
                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(i).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(i).overallPoints / numGames, true, 3);









                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, "", ppgString);

                                leaderboard.AddEntry(entry);

                                if (entry.mUserId == Net::GetLocalPeerID())
                                {
                                    leaderboard.SetLocalUserStats(entry);
                                }
                            }

                            leaderboard.Print();
                            leaderboard.AddTestData();


                            leaderboard.Sort(FE::SortLeaderBoardEntryByRank());

                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        case FE::eLBFILTER_MYSCORE:
                        {
                            Net::CastPtr<Net::Transaction_GetOverallStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for user list\n");

                            const int rank = statsData->GetPlayerStatsByIndex(0).rank;
                            // The 100 ranks from 49 above the player's.
                            int minRank = rank - 49;
                            if (minRank < 1)
                            {
                                minRank = 1;
                            }


                            if (rank < 0)
                            {
                                HandleUserHasNoRank(statsData->GetPlayerStatsByIndex(0).platformData);
                            }
                            Net::Ptr<Net::ITransaction> transaction1 = new ("Transaction_GetOverallStatsForTOPNUsers") Net::Transaction_GetOverallStatsForTopNUsers(minRank, minRank + 99);
                            TheNetwork::Get().StartTransaction(transaction1, this);
                            break;
                        }
                        }
                        break;
                    }


                case Net::TT_GetSkillOverallStatsForUsers:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);

                    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();


                    switch (leaderboard.GetMode())
                    {
                        case FE::eLBFILTER_TOP50:
                        {

                            Net::CastPtr<Net::Transaction_GetSkillOverallStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for user list\n");

                            if (statsData->GetNumberOfPlayers() == 1
                                && statsData->GetPlayerStatsByIndex(0).userId == Net::GetLocalPeerID())
                            {
                                char rankString[128];
                                char scoreString[128];
                                char bestEventString[128];
                                char ppgString[128];



                                StatePrintHelper(this).Print("Local Player userId=%d, username=%s, rank=%d,overallPoints=%f, numgames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(0).userId, statsData->GetPlayerStatsByIndex(0).userName, statsData->GetPlayerStatsByIndex(0).rank,
                                                             statsData->GetPlayerStatsByIndex(0).overallPoints, statsData->GetPlayerStatsByIndex(0).numGames,
                                                             statsData->GetPlayerStatsByIndex(0).indexOfBestEvent);
                                int rank = statsData->GetPlayerStatsByIndex(0).rank;
                                if (rank < 0)
                                {
                                    // Not ranked yet: sorts last, shown as the localized "unranked" text.
                                    rank = 0x7FFFFFFF;
                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(0).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(0).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(0).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(0).overallPoints / numGames, true, 3);



                                if (statsData->GetPlayerStatsByIndex(0).indexOfBestEvent < 0)
                                {
                                    EA::Localizer::LocalizerManager::FormatString(bestEventString, 0x6F422DE5);
                                }
                                else
                                {
                                    rw::core::stdc::StringnCopy(bestEventString, GetOnlineChallengeName(statsData->GetPlayerStatsByIndex(0).indexOfBestEvent), sizeof(bestEventString));
                                }










                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(0).userId, statsData->GetPlayerStatsByIndex(0).platformData, rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(0).userName, scoreString, bestEventString, ppgString);
                                leaderboard.SetLocalUserStats(entry);
                            }

                            leaderboard.AddTestData();

                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        case FE::eLBFILTER_FRIENDS:
                        {
                            Net::CastPtr<Net::Transaction_GetSkillOverallStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for Friends: %d stats received\n", statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];
                                char bestEventString[128];
                                char ppgString[128];


                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,overallPoints=%f, numgames=%f, bestEvent=%d\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName, statsData->GetPlayerStatsByIndex(i).rank,
                                                             statsData->GetPlayerStatsByIndex(i).overallPoints, statsData->GetPlayerStatsByIndex(i).numGames,
                                                             statsData->GetPlayerStatsByIndex(i).indexOfBestEvent);

                                int rank = statsData->GetPlayerStatsByIndex(i).rank;
                                if (rank < 0)
                                {
                                    // Not ranked yet: sorts last, shown as the localized "unranked" text.
                                    rank = 0x7FFFFFFF;
                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(i).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(i).overallPoints / numGames, true, 3);



                                if (statsData->GetPlayerStatsByIndex(i).indexOfBestEvent < 0)
                                {
                                    EA::Localizer::LocalizerManager::FormatString(bestEventString, 0x6F422DE5);
                                }
                                else
                                {
                                    rw::core::stdc::StringnCopy(bestEventString, GetOnlineChallengeName(statsData->GetPlayerStatsByIndex(i).indexOfBestEvent), sizeof(bestEventString));
                                }











                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, bestEventString, ppgString);

                                leaderboard.AddEntry(entry);

                                if (entry.mUserId == Net::GetLocalPeerID())
                                {
                                    leaderboard.SetLocalUserStats(entry);
                                }
                            }

                            leaderboard.Print();
                            leaderboard.AddTestData();


                            leaderboard.Sort(FE::SortLeaderBoardEntryByRank());

                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        case FE::eLBFILTER_MYSCORE:
                        {
                            Net::CastPtr<Net::Transaction_GetSkillOverallStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for user list\n");

                            const int rank = statsData->GetPlayerStatsByIndex(0).rank;
                            // The 100 ranks from 49 above the player's.
                            int minRank = rank - 49;
                            if (minRank < 1)
                            {
                                minRank = 1;
                            }


                            if (rank < 0)
                            {
                                HandleUserHasNoRank(statsData->GetPlayerStatsByIndex(0).platformData);
                            }

                            switch (leaderboard.GetType())
                            {

                                case FE::eLBTYPE_OVERALL_TRICK:
                                {
                                    Net::Ptr<Net::ITransaction> transaction1 = new ("Transaction_GetSkillOverallStatsForTopNUsers") Net::Transaction_GetSkillOverallStatsForTopNUsers(minRank, minRank + 99, Net::Skill_Trick);
                                    TheNetwork::Get().StartTransaction(transaction1, this);
                                    break;
                                }

                                case FE::eLBTYPE_OVERALL_RACE:
                                {
                                    Net::Ptr<Net::ITransaction> transaction1 = new ("Transaction_GetSkillOverallStatsForTopNUsers") Net::Transaction_GetSkillOverallStatsForTopNUsers(minRank, minRank + 99, Net::Skill_Race);
                                    TheNetwork::Get().StartTransaction(transaction1, this);
                                    break;
                                }
                                default:
                                    XCORE_ASSERT_MSG(xFAIL, "Leaderboard type %d should not be using this transaction\n", leaderboard.GetType());
                            }

                            break;
                        }
                        }
                        break;
                    }


                case Net::TT_GetSkillOverallStatsForTopNUsers:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);

                    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();



                    switch (leaderboard.GetMode())
                    {
                        case FE::eLBFILTER_TOP50:
                        {
                            Net::CastPtr<Net::Transaction_GetSkillOverallStatsForTopNUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for Top 50 players: %d stats received\n", statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];
                                char bestEventString[128];
                                char ppgString[128];


                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,overallPoints=%f, numgames=%f, bestEvent=%d\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName, statsData->GetPlayerStatsByIndex(i).rank,
                                                             statsData->GetPlayerStatsByIndex(i).overallPoints, statsData->GetPlayerStatsByIndex(i).numGames,
                                                             statsData->GetPlayerStatsByIndex(i).indexOfBestEvent);

                                int rank = statsData->GetPlayerStatsByIndex(i).rank;
                                if (rank < 0)
                                {
                                    // Not ranked yet: sorts last, shown as the localized "unranked" text.
                                    rank = 0x7FFFFFFF;
                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(i).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(i).overallPoints / numGames, true, 3);



                                if (statsData->GetPlayerStatsByIndex(i).indexOfBestEvent < 0)
                                {
                                    EA::Localizer::LocalizerManager::FormatString(bestEventString, 0x6F422DE5);
                                }
                                else
                                {
                                    rw::core::stdc::StringnCopy(bestEventString, GetOnlineChallengeName(statsData->GetPlayerStatsByIndex(i).indexOfBestEvent), sizeof(bestEventString));
                                }









                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, bestEventString, ppgString);

                                leaderboard.AddEntry(entry);
                            }

                            leaderboard.Print();

                            // Then the local player's own stats.
                            __int64 userIds[Net::MAX_STATS_NUM_USERS];
                            userIds[0] = Net::GetLocalPeerID();

                            switch (leaderboard.GetType())
                            {

                                case FE::eLBTYPE_OVERALL_TRICK:
                                {
                                    Net::Ptr<Net::ITransaction> transaction2 = new ("Transaction_GetSkillOverallStatsForUsers") Net::Transaction_GetSkillOverallStatsForUsers(userIds, 1, Net::Skill_Trick, false);
                                    TheNetwork::Get().StartTransaction(transaction2, this);
                                    break;
                                }
                                case FE::eLBTYPE_OVERALL_RACE:
                                {
                                    Net::Ptr<Net::ITransaction> transaction2 = new ("Transaction_GetSkillOverallStatsForUsers") Net::Transaction_GetSkillOverallStatsForUsers(userIds, 1, Net::Skill_Race, false);
                                    TheNetwork::Get().StartTransaction(transaction2, this);
                                    break;
                                }
                                default:
                                    XCORE_ASSERT_MSG(xFAIL, "Leaderboard type %d should not be using this transaction\n", leaderboard.GetType());
                            }

                            break;
                        }

                        case FE::eLBFILTER_MYSCORE:
                        {

                            Net::CastPtr<Net::Transaction_GetSkillOverallStatsForTopNUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for My Score: %d stats received\n", statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];
                                char bestEventString[128];
                                char ppgString[128];


                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,overallPoints=%f, numgames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName, statsData->GetPlayerStatsByIndex(i).rank,
                                                             statsData->GetPlayerStatsByIndex(i).overallPoints, statsData->GetPlayerStatsByIndex(i).numGames,
                                                             statsData->GetPlayerStatsByIndex(i).indexOfBestEvent);
                                int rank = statsData->GetPlayerStatsByIndex(i).rank;
                                if (rank < 0)
                                {
                                    // Not ranked yet: sorts last, shown as the localized "unranked" text.
                                    rank = 0x7FFFFFFF;
                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(i).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(i).overallPoints / numGames, true, 3);



                                if (statsData->GetPlayerStatsByIndex(i).indexOfBestEvent < 0)
                                {
                                    EA::Localizer::LocalizerManager::FormatString(bestEventString, 0x6F422DE5);
                                }
                                else
                                {
                                    rw::core::stdc::StringnCopy(bestEventString, GetOnlineChallengeName(statsData->GetPlayerStatsByIndex(i).indexOfBestEvent), sizeof(bestEventString));
                                }









                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, bestEventString, ppgString);


                                leaderboard.AddEntry(entry);

                                if (entry.mUserId == Net::GetLocalPeerID())
                                {
                                    leaderboard.SetLocalUserStats(entry);
                                }
                            }

                            leaderboard.Print();
                            leaderboard.AddTestData();
                            leaderboard.Sort(FE::SortLeaderBoardEntryByRank());
                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        }
                        break;
                    }


                case Net::TT_GetChallengeStatsForTopNUsers:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);

                    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();



                    switch (leaderboard.GetMode())
                    {
                        case FE::eLBFILTER_TOP50:
                        {
                            Net::CastPtr<Net::Transaction_GetChallengeStatsForTopNUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for Event %d Top 50 players: %d stats received\n", statsData->GetChallengeType(), statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];
                                char ppgString[128];


                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,points=%f, numgames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName, statsData->GetPlayerStatsByIndex(i).rank,
                                                             statsData->GetPlayerStatsByIndex(i).overallPoints, statsData->GetPlayerStatsByIndex(i).numGames);


                                int rank = statsData->GetPlayerStatsByIndex(i).rank;
                                if (rank < 0)
                                {
                                    // Not ranked yet: sorts last, shown as the localized "unranked" text.
                                    rank = 0x7FFFFFFF;
                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(i).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(i).overallPoints / numGames, true, 3);








                                // Shipped this way: the points per game go in the comment column, the ppg column stays empty.
                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, ppgString, "");

                                leaderboard.AddEntry(entry);
                            }

                            leaderboard.Print();

                            // Then the local player's own stats.
                            __int64 userIds[Net::MAX_STATS_NUM_USERS];
                            userIds[0] = Net::GetLocalPeerID();

                            Net::Ptr<Net::ITransaction> transaction2 = new ("Transaction_GetChallengeStatsForUsers") Net::Transaction_GetChallengeStatsForUsers(statsData->GetChallengeType(), userIds, 1, true);
                            TheNetwork::Get().StartTransaction(transaction2, this);
                            break;
                        }
                        case FE::eLBFILTER_MYSCORE:
                        {
                            Net::CastPtr<Net::Transaction_GetChallengeStatsForTopNUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for Event %d My Score: %d stats received\n", statsData->GetChallengeType(), statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];
                                char ppgString[128];


                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,overall points=%f, numGames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName, statsData->GetPlayerStatsByIndex(i).rank,
                                                             statsData->GetPlayerStatsByIndex(i).overallPoints, statsData->GetPlayerStatsByIndex(i).numGames);

                                int rank = statsData->GetPlayerStatsByIndex(i).rank;
                                if (rank < 0)
                                {
                                    // Not ranked yet: sorts last, shown as the localized "unranked" text.
                                    rank = 0x7FFFFFFF;
                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(i).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(i).overallPoints / numGames, true, 3);









                                // Shipped this way: the points per game go in the comment column, the ppg column stays empty.
                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, ppgString, "");


                                leaderboard.AddEntry(entry);

                                if (entry.mUserId == Net::GetLocalPeerID())
                                {
                                    leaderboard.SetLocalUserStats(entry);
                                }
                            }

                            leaderboard.Print();
                            leaderboard.AddTestData();
                            leaderboard.Sort(FE::SortLeaderBoardEntryByRank());
                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        }
                        break;
                    }


                case Net::TT_GetChallengeStatsForUsers:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);

                    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();


                    switch (leaderboard.GetMode())
                    {
                        case FE::eLBFILTER_TOP50:
                        {

                            Net::CastPtr<Net::Transaction_GetChallengeStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Event Stats received for user list\n");

                            if (statsData->GetNumberOfPlayers() == 1
                                && statsData->GetPlayerStatsByIndex(0).userId == Net::GetLocalPeerID())
                            {
                                char rankString[128];
                                char scoreString[128];
                                char ppgString[128];



                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,overallPoints=%f, numGames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(0).userId, statsData->GetPlayerStatsByIndex(0).userName, statsData->GetPlayerStatsByIndex(0).rank,
                                                             statsData->GetPlayerStatsByIndex(0).overallPoints, statsData->GetPlayerStatsByIndex(0).numGames);

                                int rank = statsData->GetPlayerStatsByIndex(0).rank;
                                if (rank < 0)
                                {
                                    // Not ranked yet: sorts last, shown as the localized "unranked" text.
                                    rank = 0x7FFFFFFF;
                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(0).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(0).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(0).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(0).overallPoints / numGames, true, 3);









                                // Shipped this way: the points per game go in the comment column, the ppg column stays empty.
                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(0).userId, statsData->GetPlayerStatsByIndex(0).platformData, rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(0).userName, scoreString, ppgString, "");
                                leaderboard.SetLocalUserStats(entry);
                            }

                            leaderboard.AddTestData();

                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        case FE::eLBFILTER_FRIENDS:
                        {
                            Net::CastPtr<Net::Transaction_GetChallengeStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats for Event %d received for Friends: %d stats received\n", statsData->GetChallengeType(), statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];
                                char ppgString[128];


                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,overallPoints=%f, numGames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName, statsData->GetPlayerStatsByIndex(i).rank,
                                                             statsData->GetPlayerStatsByIndex(i).overallPoints, statsData->GetPlayerStatsByIndex(i).numGames);


                                int rank = statsData->GetPlayerStatsByIndex(i).rank;
                                if (rank < 0)
                                {
                                    // Not ranked yet: sorts last, shown as the localized "unranked" text.
                                    rank = 0x7FFFFFFF;
                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(i).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(i).overallPoints / numGames, true, 3);









                                // Shipped this way: the points per game go in the comment column, the ppg column stays empty.
                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, ppgString, "");

                                leaderboard.AddEntry(entry);

                                if (entry.mUserId == Net::GetLocalPeerID())
                                {
                                    leaderboard.SetLocalUserStats(entry);
                                }
                            }

                            leaderboard.Print();
                            leaderboard.AddTestData();


                            leaderboard.Sort(FE::SortLeaderBoardEntryByRank());

                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        case FE::eLBFILTER_MYSCORE:
                        {
                            Net::CastPtr<Net::Transaction_GetChallengeStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Event Stats received for user list\n");

                            const int rank = statsData->GetPlayerStatsByIndex(0).rank;
                            // The 100 ranks from 49 above the player's.
                            int minRank = rank - 49;
                            if (minRank < 1)
                            {
                                minRank = 1;
                            }


                            if (rank < 0)
                            {
                                HandleUserHasNoRank(statsData->GetPlayerStatsByIndex(0).platformData);
                            }


                            Net::Ptr<Net::ITransaction> transaction1 = new ("Transaction_GetChallengeStatsForTopNUsers") Net::Transaction_GetChallengeStatsForTopNUsers(minRank, minRank + 99, statsData->GetChallengeType());
                            TheNetwork::Get().StartTransaction(transaction1, this);
                            break;
                        }
                        }
                        break;
                    }


                case Net::TT_GetSKATEStatsForTopNUsers:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);

                    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();



                    switch (leaderboard.GetMode())
                    {
                        case FE::eLBFILTER_TOP50:
                        {
                            Net::CastPtr<Net::Transaction_GetSKATEStatsForTopNUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for Top 50 players: %d stats received\n", statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];
                                char ppgString[128];



                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,overallPoints=%f, numgames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName, statsData->GetPlayerStatsByIndex(i).rank,
                                                             statsData->GetPlayerStatsByIndex(i).overallPoints, statsData->GetPlayerStatsByIndex(i).numGames);

                                EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(i).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(i).overallPoints / numGames, true, 3);








                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, statsData->GetPlayerStatsByIndex(i).rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, "", ppgString);

                                leaderboard.AddEntry(entry);
                            }

                            leaderboard.Print();

                            // Then the local player's own stats.
                            __int64 userIds[Net::MAX_STATS_NUM_USERS];
                            userIds[0] = Net::GetLocalPeerID();
                            Net::Ptr<Net::ITransaction> transaction2 = new ("Transaction_GetSKATEStatsForUsers") Net::Transaction_GetSKATEStatsForUsers(userIds, 1, false);
                            TheNetwork::Get().StartTransaction(transaction2, this);
                            break;
                        }

                        case FE::eLBFILTER_MYSCORE:
                        {

                            Net::CastPtr<Net::Transaction_GetSKATEStatsForTopNUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for My Score: %d stats received\n", statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];
                                char ppgString[128];



                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,overallPoints=%f, numgames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName, statsData->GetPlayerStatsByIndex(i).rank,
                                                             statsData->GetPlayerStatsByIndex(i).overallPoints, statsData->GetPlayerStatsByIndex(i).numGames);

                                EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(i).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(i).overallPoints / numGames, true, 3);








                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, statsData->GetPlayerStatsByIndex(i).rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, "", ppgString);

                                leaderboard.AddEntry(entry);

                                if (entry.mUserId == Net::GetLocalPeerID())
                                {
                                    leaderboard.SetLocalUserStats(entry);
                                }
                            }

                            leaderboard.Print();
                            leaderboard.AddTestData();
                            leaderboard.Sort(FE::SortLeaderBoardEntryByRank());
                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        }
                        break;
                    }


                case Net::TT_GetSKATEStatsForUsers:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);

                    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();


                    switch (leaderboard.GetMode())
                    {
                        case FE::eLBFILTER_TOP50:
                        {

                            Net::CastPtr<Net::Transaction_GetSKATEStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for user list\n");

                            if (statsData->GetNumberOfPlayers() == 1
                                && statsData->GetPlayerStatsByIndex(0).userId == Net::GetLocalPeerID())
                            {
                                char rankString[128];
                                char scoreString[128];
                                char ppgString[128];



                                StatePrintHelper(this).Print("Local Player userId=%d, username=%s, rank=%d,overallPoints=%f, numgames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(0).userId, statsData->GetPlayerStatsByIndex(0).userName, statsData->GetPlayerStatsByIndex(0).rank,
                                                             statsData->GetPlayerStatsByIndex(0).overallPoints, statsData->GetPlayerStatsByIndex(0).numGames);


                                if (statsData->GetPlayerStatsByIndex(0).rank < 0)
                                {
                                    // Not ranked yet: the localized "unranked" text.

                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(0).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(0).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(0).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(0).overallPoints / numGames, true, 3);









                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(0).userId, statsData->GetPlayerStatsByIndex(0).platformData, statsData->GetPlayerStatsByIndex(0).rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(0).userName, scoreString, "", ppgString);
                                leaderboard.SetLocalUserStats(entry);
                            }

                            leaderboard.AddTestData();

                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        case FE::eLBFILTER_FRIENDS:
                        {
                            Net::CastPtr<Net::Transaction_GetSKATEStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for Friends: %d stats received\n", statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];
                                char ppgString[128];


                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,overallPoints=%f, numgames=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName, statsData->GetPlayerStatsByIndex(i).rank,
                                                             statsData->GetPlayerStatsByIndex(i).overallPoints, statsData->GetPlayerStatsByIndex(i).numGames);


                                int rank = statsData->GetPlayerStatsByIndex(i).rank;
                                if (rank < 0)
                                {
                                    // Not ranked yet: sorts last, shown as the localized "unranked" text.
                                    rank = 0x7FFFFFFF;
                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).overallPoints, true, 0);




                                int numGames = (int)statsData->GetPlayerStatsByIndex(i).numGames;
                                if (numGames == 0)
                                {
                                    numGames = 1;
                                }

                                EA::Localizer::LocalizerManager::FormatNumber(ppgString, statsData->GetPlayerStatsByIndex(i).overallPoints / numGames, true, 3);









                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, "", ppgString);

                                leaderboard.AddEntry(entry);

                                if (entry.mUserId == Net::GetLocalPeerID())
                                {
                                    leaderboard.SetLocalUserStats(entry);
                                }
                            }

                            leaderboard.Print();
                            leaderboard.AddTestData();


                            leaderboard.Sort(FE::SortLeaderBoardEntryByRank());

                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        case FE::eLBFILTER_MYSCORE:
                        {
                            Net::CastPtr<Net::Transaction_GetSKATEStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for user list\n");

                            const int rank = statsData->GetPlayerStatsByIndex(0).rank;
                            // The 100 ranks from 49 above the player's.
                            int minRank = rank - 49;
                            if (minRank < 1)
                            {
                                minRank = 1;
                            }


                            if (rank < 0)
                            {
                                HandleUserHasNoRank(statsData->GetPlayerStatsByIndex(0).platformData);
                            }
                            Net::Ptr<Net::ITransaction> transaction1 = new ("Transaction_GetSKATEStatsForTopNUsers") Net::Transaction_GetSKATEStatsForTopNUsers(minRank, minRank + 99);
                            TheNetwork::Get().StartTransaction(transaction1, this);
                            break;
                        }
                        }
                        break;
                    }


                case Net::TT_GetOTSStatsForTopNUsers:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);

                    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();



                    switch (leaderboard.GetMode())
                    {
                        case FE::eLBFILTER_TOP50:
                        {
                            Net::CastPtr<Net::Transaction_GetOTSStatsForTopNUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for Top 50 players: %d stats received\n", statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];




                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,bestScore=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName,
                                                             statsData->GetPlayerStatsByIndex(i).rank, statsData->GetPlayerStatsByIndex(i).bestScore);


                                EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);




                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).bestScore, true, 0);





                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, statsData->GetPlayerStatsByIndex(i).rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, "", "");

                                leaderboard.AddEntry(entry);
                            }

                            leaderboard.Print();

                            // Then the local player's own stats.
                            __int64 userIds[Net::MAX_STATS_NUM_USERS];
                            userIds[0] = Net::GetLocalPeerID();
                            Net::Ptr<Net::ITransaction> transaction2 = new ("Transaction_GetOTSStatsForUsers") Net::Transaction_GetOTSStatsForUsers(mOTSChallengeKey, userIds, 1, true);
                            TheNetwork::Get().StartTransaction(transaction2, this);
                            break;
                        }

                        case FE::eLBFILTER_MYSCORE:
                        {

                            Net::CastPtr<Net::Transaction_GetOTSStatsForTopNUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for My Score: %d stats received\n", statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];




                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,bestScore=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName,
                                                             statsData->GetPlayerStatsByIndex(i).rank, statsData->GetPlayerStatsByIndex(i).bestScore);


                                EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);




                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).bestScore, true, 0);





                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, statsData->GetPlayerStatsByIndex(i).rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, "", "");

                                leaderboard.AddEntry(entry);

                                if (entry.mUserId == Net::GetLocalPeerID())
                                {
                                    leaderboard.SetLocalUserStats(entry);
                                }
                            }

                            leaderboard.Print();

                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        }
                        break;
                    }


                case Net::TT_GetOTSStatsForUsers:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);

                    FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();


                    switch (leaderboard.GetMode())
                    {
                        case FE::eLBFILTER_TOP50:
                        {

                            Net::CastPtr<Net::Transaction_GetOTSStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for user list\n");

                            if (statsData->GetNumberOfPlayers() == 1
                                && statsData->GetPlayerStatsByIndex(0).userId == Net::GetLocalPeerID())
                            {
                                char rankString[128];
                                char scoreString[128];



                                StatePrintHelper(this).Print("Local Player userId=%d, username=%s, rank=%d,overallPoints=%f\n",
                                                             statsData->GetPlayerStatsByIndex(0).userId, statsData->GetPlayerStatsByIndex(0).userName,
                                                             statsData->GetPlayerStatsByIndex(0).rank, statsData->GetPlayerStatsByIndex(0).bestScore);


                                if (statsData->GetPlayerStatsByIndex(0).rank < 0)
                                {
                                    // Not ranked yet: the localized "unranked" text.

                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(0).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(0).bestScore, true, 0);









                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(0).userId, statsData->GetPlayerStatsByIndex(0).platformData, statsData->GetPlayerStatsByIndex(0).rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(0).userName, scoreString, "", "");
                                leaderboard.SetLocalUserStats(entry);
                            }

                            leaderboard.Print();

                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        case FE::eLBFILTER_FRIENDS:
                        {
                            Net::CastPtr<Net::Transaction_GetOTSStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for Friends: %d stats received\n", statsData->GetNumberOfPlayers());

                            for (int i = 0; i < statsData->GetNumberOfPlayers(); ++i)
                            {
                                char rankString[128];
                                char scoreString[128];



                                StatePrintHelper(this).Print("Stats userId=%d, username=%s, rank=%d,bestScore=%f\n",
                                                             statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).userName,
                                                             statsData->GetPlayerStatsByIndex(i).rank, statsData->GetPlayerStatsByIndex(i).bestScore);

                                int rank = statsData->GetPlayerStatsByIndex(i).rank;
                                if (rank < 0)
                                {
                                    // Not ranked yet: sorts last, shown as the localized "unranked" text.
                                    rank = 0x7FFFFFFF;
                                    EA::Localizer::LocalizerManager::FormatString(rankString, 0x6F422DE5);
                                }
                                else
                                {
                                    EA::Localizer::LocalizerManager::FormatNumber(rankString, statsData->GetPlayerStatsByIndex(i).rank, true);
                                }



                                EA::Localizer::LocalizerManager::FormatNumber(scoreString, statsData->GetPlayerStatsByIndex(i).bestScore, true, 0);









                                FE::sLeaderboardEntry entry(statsData->GetPlayerStatsByIndex(i).userId, statsData->GetPlayerStatsByIndex(i).platformData, rank, rankString,
                                                            statsData->GetPlayerStatsByIndex(i).userName, scoreString, "", "");

                                leaderboard.AddEntry(entry);

                                if (entry.mUserId == Net::GetLocalPeerID())
                                {
                                    leaderboard.SetLocalUserStats(entry);
                                }
                            }

                            leaderboard.Print();


                            leaderboard.Sort(FE::SortLeaderBoardEntryByRank());

                            leaderboard.SetIsReady(true);
                            leaderboard.SetIsFirstTime(true);
                            mDataReady = true;
                            break;
                        }
                        case FE::eLBFILTER_MYSCORE:
                        {
                            Net::CastPtr<Net::Transaction_GetOTSStatsForUsers> statsData(ptr);
                            StatePrintHelper(this).Print("Stats received for user list\n");

                            const int rank = statsData->GetPlayerStatsByIndex(0).rank;
                            // The 100 ranks from 49 above the player's.
                            int minRank = rank - 49;
                            if (minRank < 1)
                            {
                                minRank = 1;
                            }


                            if (rank < 0)
                            {
                                HandleUserHasNoRank(statsData->GetPlayerStatsByIndex(0).platformData);
                            }

                            Net::Ptr<Net::ITransaction> transaction1 = new ("Transaction_GetOTSStatsForTopNUsers") Net::Transaction_GetOTSStatsForTopNUsers(minRank, minRank + 99, mOTSChallengeKey);
                            TheNetwork::Get().StartTransaction(transaction1, this);
                            break;
                        }
                        }
                        break;
                    }
            }





            break;
        }
        case Net::OE_FriendList:
        {
            StatePrintHelper(this).Print("friends list received:");
            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);

            FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();

            // Only while the friends leaderboard is shown.

            if (leaderboard.GetMode() == FE::eLBFILTER_FRIENDS)
            {

                const Net::OutputEvent_FriendList &friendList = static_cast<const Net::OutputEvent_FriendList &>(event);

                __int64 userIds[Net::MAX_STATS_NUM_USERS];

                int numUsers = friendList.mFriendList.size();
                StatePrintHelper(this).Print("%d friends", numUsers);

                for (int i = 0; i < numUsers; ++i)
                {
                    userIds[i] = friendList.mFriendList[i].userId;
                }

                // The local player is ranked with his friends.

                userIds[numUsers++] = Net::GetLocalPeerID();


                if (mIsOTS)
                {
                    Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetOTSStatsForUsers") Net::Transaction_GetOTSStatsForUsers(mOTSChallengeKey, userIds, numUsers, true);
                    TheNetwork::Get().StartTransaction(transaction, this);
                }
                else
                {

                    switch (leaderboard.GetType())
                    {

                        case FE::eLBTYPE_OVERALL:
                        {
                            Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetOverallStatsForUsers") Net::Transaction_GetOverallStatsForUsers(userIds, numUsers, false);
                            TheNetwork::Get().StartTransaction(transaction, this);
                            break;
                        }
                        case FE::eLBTYPE_OVERALL_TRICK:
                        {
                            Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetSkillOverallStatsForUsers") Net::Transaction_GetSkillOverallStatsForUsers(userIds, numUsers, Net::Skill_Trick, false);
                            TheNetwork::Get().StartTransaction(transaction, this);
                            break;
                        }
                        case FE::eLBTYPE_OVERALL_RACE:
                        {
                            Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetSkillOverallStatsForUsers") Net::Transaction_GetSkillOverallStatsForUsers(userIds, numUsers, Net::Skill_Race, false);
                            TheNetwork::Get().StartTransaction(transaction, this);
                            break;
                        }
                        case FE::eLBTYPE_EVENT0:
                        {
                            Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetSKATEStatsForUsers") Net::Transaction_GetSKATEStatsForUsers(userIds, numUsers, false);
                            TheNetwork::Get().StartTransaction(transaction, this);
                            break;
                        }
                        case FE::eLBTYPE_EVENT1:
                        case FE::eLBTYPE_EVENT2:
                        case FE::eLBTYPE_EVENT3:
                        case FE::eLBTYPE_EVENT4:
                        case FE::eLBTYPE_EVENT5:
                        case FE::eLBTYPE_EVENT6:
                        case FE::eLBTYPE_EVENT7:
                        case FE::eLBTYPE_EVENT8:
                        case FE::eLBTYPE_EVENT9:
                        {
                            const Net::ChallengeType challengeType = static_cast<Net::ChallengeType>(leaderboard.GetType() - FE::eLBTYPE_EVENT_START);
                            StatePrintHelper(this).Print("Event #%d selected\n", challengeType);
                            Net::Ptr<Net::ITransaction> transaction2 = new ("Transaction_GetChallengeStatsForUsers") Net::Transaction_GetChallengeStatsForUsers(challengeType, userIds, numUsers, true);
                            TheNetwork::Get().StartTransaction(transaction2, this);
                            break;
                        }
                    }
                }
            }
            break;
        }


        case Net::OE_Disconnected:
        {
            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);

            FE::LeaderboardManager &leaderboard = be_sk->GetLeaderboardManager();
            leaderboard.SetIsReady(true);
            leaderboard.SetIsFirstTime(true);
            mDataReady = true;
            be_sk->CloseOnlinePopup();
            break;
        }

    }

}

} // namespace Flow
} // namespace Sk8
