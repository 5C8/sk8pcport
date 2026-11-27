// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGameRootFlow: the root flow state of the game: enters the main front end, a single player, online or
/// replay game with the smart phone as sub state, and checks for pending game invites while idle.

#include "stategamerootflow.h"

#include "StateOnlineUpload.h"
#include "StateReplay.h"
#include "stateloading.h"
#include "statemaingame.h"
#include "statemainmenu.h"
#include "statesmartphone.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/States/memcard/statememcard.hpp"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"
#include "net/xbox2/netutil.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization.
#line 10
static StateRegObject sRegStateGameRootFlow(STATE_Begin, CreateHelper<StateGameRootFlow>);

/**
  \brief Makes the root flow state.
  \param manager  The flow manager.
*/
// 0x82C20D78
#line 13
StateGameRootFlow::StateGameRootFlow(Manager *manager) : State(manager)
{
}

/**
  \brief Accepts the messages that enter the front end or a game.
  \param msg  The message.
  \return     True for the join game, enter main front end, enter game and enter replay messages.
*/
// 0x82C35958
#line 19
bool StateGameRootFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_JoinGameByUserId:
        case MESSAGE_JoinGameInvite:
        case MESSAGE_JoinGame:
        case MESSAGE_EnterMainFE:
        case MESSAGE_EnterGame:
        case MESSAGE_EnterMainFE_OpenSmartPhone:
        case MESSAGE_EnterReplay:
            // EnterImpl picks the sub and branch states.
            return true;
    }

#line 36
    return false;
}

/**
  \brief Swallows the streaming stall and replay exit messages: the root flow handles neither.
  \param msg  The message.
  \return     FR_Filtered for MESSAGE_StreamingStalled and MESSAGE_ExitReplay, else FR_NotFiltered.
*/
// 0x82C35A70
#line 41
FilterResult StateGameRootFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_StreamingStalled:
        case MESSAGE_ExitReplay:
            // Not handled at the root.
            return FR_Filtered;
    }

#line 54
    return FR_NotFiltered;
}

/**
  \brief Enters the front end or a game: the smart phone is activated as the sub state and the main menu or
         main game flow, told what to do, becomes the branch state of MainGameState. An online game without a
         connection goes to the main menu instead.
  \param msg  The message (one AcceptImpl takes).
*/
// 0x82CAC850
#line 59
void StateGameRootFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));

    switch (msg->mType)
    {
        case MESSAGE_EnterMainFE:
        {
            StatePrintHelper(this).Print("FLOW: EnterImpl MESSAGE_EnterMainFE\n");
            EnterMainMenu(msg);
            break;
        }

        case MESSAGE_EnterMainFE_OpenSmartPhone:
        {
#line 74
            StatePrintHelper(this).Print("FLOW: EnterImpl MESSAGE_EnterMainFE_OpenSmartPhone\n");

            StateMainMenu *mainMenu = GetState<StateMainMenu>();
            XCORE_ASSERT(mainMenu);
            mainMenu->DoEnterMainFEOpenSmartPhone();

            StateSmartPhone *smartPhone = GetState<StateSmartPhone>();
            XCORE_ASSERT(smartPhone);
            smartPhone->DoActivateSmartPhone();

            TransitionToBranch(&StateGameRootFlow::MainGameState, smartPhone, mainMenu);
            break;
        }

        case MESSAGE_EnterReplay:
        {
#line 90
            StatePrintHelper(this).Print("FLOW: EnterImpl MESSAGE_EnterReplay\n");

            StateSmartPhone *smartPhone = GetState<StateSmartPhone>();
            XCORE_ASSERT(smartPhone);
            smartPhone->DoActivateSmartPhone();

            StateMainGameFlow *game = GetState<StateMainGameFlow>();
            XCORE_ASSERT(game);
            game->DoStartReplay(msg);

            TransitionToBranch(&StateGameRootFlow::MainGameState, smartPhone, game);
            break;
        }

        case MESSAGE_EnterGame:
        {
#line 106
            StatePrintHelper(this).Print("FLOW: EnterImpl MESSAGE_EnterGame\n");

            StateSmartPhone *smartPhone = GetState<StateSmartPhone>();
            XCORE_ASSERT(smartPhone);
            smartPhone->DoActivateSmartPhone();

            StateMainGameFlow *game = GetState<StateMainGameFlow>();
            XCORE_ASSERT(game);
            game->DoStartSinglePlayerGame();

            TransitionToBranch(&StateGameRootFlow::MainGameState, smartPhone, game);
            break;
        }

        case MESSAGE_JoinGameByUserId:
        case MESSAGE_JoinGameInvite:
        case MESSAGE_JoinGame:
        {
            // An online game needs the connection to the online service.
#line 124
            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                StatePrintHelper(this).Print("FLOW: EnterImpl MESSAGE_EnterOnlineGame\n");
                StateSmartPhone *smartPhone = GetState<StateSmartPhone>();
                XCORE_ASSERT(smartPhone);
                smartPhone->DoActivateSmartPhone();

                StateMainGameFlow *game = GetState<StateMainGameFlow>();
                XCORE_ASSERT(game);
                game->DoStartOnlineGame(msg);

                // The game flow joins the session.
#line 136
                TransitionToBranch(&StateGameRootFlow::MainGameState, smartPhone, game);
            }
            else
            {
                // Disconnected: back to the main menu.
#line 140
                StatePrintHelper(this).Print("FLOW: EnterImpl MESSAGE_EnterOnlineGame disconnected, enter main menu\n");
                EnterMainMenu(msg);
            }
            break;
        }

        default:
            // AcceptImpl takes nothing else to enter with.
#line 149
            XCORE_ASSERT(xFAIL);
            TransitionToFail();
            break;
    }
}

/**
  \brief Enters the main front end: the smart phone is activated as the sub state and the main menu, told
         whether to skip its loading, becomes the branch state of MainGameState.
  \param msg  MESSAGE_EnterMainFE, or a join game message when disconnected (its first field is read as
              mSkipLoading all the same).
*/
// 0x82CAC728
#line 154
void StateGameRootFlow::EnterMainMenu(const Sk8::Net::Ptr<StateMessage> &msg)
{
    const StateMessage_EnterMainFE *enterMainFE = static_cast<const StateMessage_EnterMainFE *>(msg.get());
#line 157
    StateSmartPhone *smartPhone = GetState<StateSmartPhone>();
    XCORE_ASSERT(smartPhone);
    smartPhone->DoActivateSmartPhone();

    StateMainMenu *mainMenu = GetState<StateMainMenu>();
    XCORE_ASSERT(mainMenu);
    mainMenu->DoEnterMainFE(enterMainFE->mSkipLoading);

    TransitionToBranch(&StateGameRootFlow::MainGameState, smartPhone, mainMenu);
}

/**
  \brief State function while the front end or a game runs (sub state smart phone, branch state main menu or
         main game flow): when nothing else is busy (no upload, memory card or loading flow, no front end
         transition, no replay loading) in the main menu or a loaded game, a pending game invite is accepted.
  \param event  The flow event.
*/
// 0x82C54628
#line 170
void StateGameRootFlow::MainGameState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 176
            StatePrintHelper(this).Print("FLOW: StateGameRootFlow:: enter MainGameState\n");
            StatePrintHelper(this).Print("FLOW: StateGameRootFlow:: Substate : %s\n", GetSubState()->GetName());
            StatePrintHelper(this).Print("FLOW: StateGameRootFlow:: Branchstate : %s\n", GetBranchState()->GetName());
            break;
        }

        case Event_Update:
        {
            // A game invite accepted from the guide waits until the game is in a state it can leave.
#line 191
            GameModule *gameModule = QueryModule<GameModule>(SK8App->GetActiveModule());
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            const StateOnlineUpload *upload = GetState<StateOnlineUpload>();
            const StateMainGameFlow *game = GetState<StateMainGameFlow>();
            StateReplay *replay = GetState<StateReplay>();

#line 202
            if (!upload->IsActive() && !GetState<StateMemcard>()->IsActive() && !GetState<StateLoading>()->IsActive() &&
                fe.IsMultiTransitionComplete() && !game->GetIsLoadingReplay() && (!game->GetIsInReplay() || replay->IsInReplay()) &&
                (Net::IsInMainMenu() || (gameModule != NULL && gameModule->IsGameLoaded())))
            {
                Net::CheckPendingGameInvite();
            }
            break;
        }

        case Event_RequestExit:
        {
#line 212
            StatePrintHelper(this).Print("FLOW: MainGameState Event_RequestExit MainGameState\n");
            TransitionToExit();
            break;
        }

        case Event_Exit:
        {
#line 218
            StatePrintHelper(this).Print("FLOW: StateGameRootFlow:: exit MainGameState, and exit MainGame\n");
            break;
        }
    }
}

} // namespace Flow
} // namespace Sk8
