// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Message: the read message screen (a text message, a game invite or a friend invite).

#include "bestate_message.h"

#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "challenge/sk8challengesystem.h"
#include "fe/apt/aptintegration.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgabandonchallenge.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "sim/sim.h"

namespace Sk8 {
// 0x838D5068
BackEndState_Message::BackEndState_Message()
{
}

// 0x838D50A8
BackEndState_Message::~BackEndState_Message()
{
}
/// No challenge info (Challenge_Count means none).
// 0x838D50E0
void BackEndState_Message::Initialise()
{
    mChallengeType = Net::Challenge_Count;
    mChallengeKey = 0;
    mIsMessageReady = false;
}

// 0x838D5110
void BackEndState_Message::Shutdown()
{
}
/// Asks the flow for the details of the current message's game invite and opens the read message screen.
// 0x838D5118
void BackEndState_Message::OnEnter()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    FE::MessengerManager &mm = fe.GetMessengerManager();

    FE::sMessageInfo gameinvite = mm.GetCurrentMessage();

    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_FE_GetGameInviteDetails *message = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_TEMP) Flow::StateMessage_FE_GetGameInviteDetails();
    message->mUserId = gameinvite.senderId;
    manager.SendMessage(message);

    OpenScreen(FE::eSk8FEScreenState_ReadMessage, NULL);
}

// 0x838D5220
void BackEndState_Message::OnLeave()
{
    CloseScreen(false);
    ClearChallengeInfo();
}

// 0x838D5268
void BackEndState_Message::OnUpdate(unsigned int dT)
{
    mCurrentTimer += dT;
}

// 0x838D5290
bool BackEndState_Message::ReceiveInput(int ScreenId, int keycode, int controller)
{
    StateManagerBackEnd &beState = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
    FE::eMessageType currentMessageType = be_sk->GetCurrentMessageType();

    switch (keycode)
    {
    case FE::eAptInput_AptPrevious:
        beState.PopState();
        AllowInput(false);
        break;

    case FE::eAptInput_AptNext:
        switch (currentMessageType)
        {
        case FE::eMESSAGE_TEXT:
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            FE::MessengerManager &mm = fe.GetMessengerManager();
            mm.DeleteCurrentMessage();
            break;
        }

        case FE::eMESSAGE_GAME_INVITE:
        {
            // Accepting an invite leaves the running challenge.
            TheSimulation::Get().GetChallengeSys().QuittingToFE();

            cMsgAbandonChallenge msg(true);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            FE::MessengerManager &mm = fe.GetMessengerManager();

            FE::sMessageInfo invite = mm.GetCurrentMessage();

            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage_FE_GameInviteResponse *message = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_TEMP) Flow::StateMessage_FE_GameInviteResponse();
            message->mAccepted = true;
            message->mUserName = invite.senderName.c_str();
            manager.SendMessage(message);

            mm.DeleteCurrentMessage();
            break;
        }

        case FE::eMESSAGE_FRIEND_INVITE:
            break;

        default:










            XCORE_ASSERT_MSG(false, "Unknown message type");
            break;
        }

        beState.PopState();
        AllowInput(false);
        break;

    case FE::eAptInput_AptMisc:
        switch (currentMessageType)
        {
        case FE::eMESSAGE_TEXT:
            break;

        case FE::eMESSAGE_GAME_INVITE:
            break;

        case FE::eMESSAGE_FRIEND_INVITE:
            break;

        default:


            XCORE_ASSERT_MSG(false, "Unknown message type");
            break;
        }

        beState.PopState();
        AllowInput(false);
        break;
    }

    return false;
}



/// Stores the invite's challenge and asks the screen to load the message details.
// 0x838D55A0
void BackEndState_Message::SetChallengeInfo(Net::ChallengeType chalType, unsigned __int64 chalKey)
{
    mChallengeType = chalType;
    mChallengeKey = chalKey;
    mIsMessageReady = true;
    LoadMessageDetails();
}

// 0x838D55F8
void BackEndState_Message::ClearChallengeInfo()
{
    mChallengeKey = 0;
    mChallengeType = Net::Challenge_Count;
    mIsMessageReady = false;
}

// 0x838D5628
void BackEndState_Message::LoadMessageDetails()
{
    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(FE::eASCall_LoadMessageDetails, true, NULL, NULL, 0);
}

} // namespace Sk8
