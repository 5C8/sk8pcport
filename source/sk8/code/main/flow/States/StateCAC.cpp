// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateCAC: the create-a-skater flow state: loads the CaC parts database, runs the details and edit
/// screens, saves through the memory card flow and unloads again.

#include "statecac.h"

#include "stateloading.h"
#include "be/beMemoryCard/dev/include/imemcardfile.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/cac/bestate_cac.h"
#include "be/bestates/cac/bestate_cacdetails.h"
#include "be/cac/cacpartdb.h"
#include "fe/cac/cacmanager.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/States/memcard/statememcard.hpp"
#include "main/flow/flowman.h"
#include "main/hdcacheman.h"
#include "main/loadingman.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "main/sk8appman.h"
#include "presentation/presentation.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization.
#line 21
static StateRegObject sRegStateCAC(STATE_CAC, CreateHelper<StateCAC>);

/**
  \brief Makes the create-a-skater state with every CaC category editable.
  \param manager  The flow manager.
*/
// 0x82C356E0
#line 26
StateCAC::StateCAC(Manager *manager) : State(manager)
{
    AllowAllCategories();
}

/**
  \brief Create-a-skater is entered through DoCAC only, never by a message.
  \param msg  The message.
  \return     False.
*/
// 0x82C20C28
#line 33
bool StateCAC::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/**
  \brief Handles the memory card messages of the save: a memory card flow request takes the character's
         snapshot first (TakeSnapshot then starts the flow), and the end of a save (manual or automatic)
         leaves the edit screen and unloads create-a-skater.
  \param msg  The message.
  \return     FR_Filtered for those messages, else FR_NotFiltered.
*/
// 0x82C89A90
#line 40
FilterResult StateCAC::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_Memcard_Start_Flow:
        {
            const StateMessage_Memcard_Start_Flow *startFlow = static_cast<const StateMessage_Memcard_Start_Flow *>(msg.get());
            mMemcardEntryState = startFlow->mEntryState;
            mMemcardFile = startFlow->mMemcardFile;
            TransitionTo(&StateCAC::TakeSnapshot);
            return FR_Filtered;
        }

        case MESSAGE_Memcard_Operation_Complete:
        {
            const StateMessage_Memcard_Operation_Complete *complete = static_cast<const StateMessage_Memcard_Operation_Complete *>(msg.get());
            // The character was saved: close the edit screen and unload create-a-skater.
            if (complete->mFlowType == EA::Memcard::MEMCARD_SAVE || complete->mFlowType == EA::Memcard::MEMCARD_AUTO_SAVE)
            {
                TheBackEndStateManager::Instance().PopState();

                StateLoading *state = GetState<StateLoading>();
                XCORE_ASSERT(state);
                state->DoLoading(StateLoading::eLoadingType_CACUnload);

                xcore::ConsolePrintFunction("MESSAGE_Memcard_Operation_Complete TransitionToSubState WaitForUnload\n");
                TransitionToSubState(&StateCAC::WaitForUnload, state);
                return FR_Filtered;
            }
            break;
        }
    }

#line 75
    return FR_NotFiltered;
}

/** \brief Create-a-skater is never entered by a message (AcceptImpl takes none): fails. */
// 0x82C52D78
#line 81
void StateCAC::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(xFAIL);
    TransitionToFail();
}

/** \brief Entering create-a-skater: the presentation is reset, the game pauses, the hard disk cache install
    pauses and the front end renders its background. */
// 0x82C42670
#line 89
void StateCAC::OnEnterState()
{
#line 92
    Presentation::Get()->GetDataSys().ResetSystem();

    // Keep the simulation and the background install out of the way while editing.
#line 95
    ThePauseMan::Get().Push(kPAUSE_STATE_CAC_FLOW);

    // The hard disk cache install stays paused until OnLeaveState.
#line 98
    SK8App->GetHDCacheMan().PauseInstall(HDCacheMan::kInstallPause_CreateACharacter, true);

    // The CaC screens draw over the front end background.
#line 101
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.EnableRenderBackground(true);
}

/** \brief Leaving create-a-skater: undoes OnEnterState in reverse order. */
// 0x82C42758
#line 107
void StateCAC::OnLeaveState()
{
#line 110
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.EnableRenderBackground(false);

    // Resume the hard disk cache install.
#line 114
    SK8App->GetHDCacheMan().PauseInstall(HDCacheMan::kInstallPause_CreateACharacter, false);

    // Unpause the game.
#line 117
    ThePauseMan::Get().Pull(kPAUSE_STATE_CAC_FLOW);

    // Reset the presentation again for the world the player returns to.
#line 120
    Presentation::Get()->GetDataSys().ResetSystem();
}

/**
  \brief Enters create-a-skater with a command given as an integer (from script or the front end).
  \param command  An FE::eCACFlowCommands value.
*/
// 0x82C97678
#line 123
void StateCAC::DoCAC(int command)
{
    XCORE_ASSERT_MSG(command >= 0 && command < FE::eCACFlowCommands_MAX, "Out of range command into StateCAC - given %d, range is 0..%d\n", command, FE::eCACFlowCommands_MAX);
    DoCAC(static_cast<FE::eCACFlowCommands>(command));
}

/**
  \brief Enters create-a-skater: the first CaC of a profile starts at the details screen, the skate shop and
         backpack entries go straight to loading the parts database.
  \param command  The entry point; the exit commands are no entry points and fail.
*/
// 0x82C96490
#line 131
void StateCAC::DoCAC(FE::eCACFlowCommands command)
{
    // Find the CaC manager and the CaC back-end screen this flow drives.
    mCACManager = &SingletonHolder<FE::CaCManager, DynamicMemorySingletonTypeTraits<FE::CaCManager> >::Instance();
    mCACScreenManager = static_cast<BackEndState_CaC *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_CaC));

#line 137
    AllowAllCategories();

    // The game's character is unloaded while CaC loads its own.
#line 140
    static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->UnloadCharacter();

    // Remembered for EditCharacter (the screen to open first) and GetFromFlow.
#line 144
    mStartCommand = command;
    switch (command)
    {
        case FE::eCACFlowCommands_InitialCAC:
            TransitionTo(&StateCAC::CACDetails);
            break;

        case FE::eCACFlowCommands_FromSkateshop:
        case FE::eCACFlowCommands_FromBackpackAccessories:
        case FE::eCACFlowCommands_FromBackpackOutfit:
        case FE::eCACFlowCommands_FromBackpackSkateboard:
#line 157
            TransitionTo(&StateCAC::InitCACDatabase);
            break;
        default:
            XCORE_ASSERT_MSG(false, "This should never be encountered - DoCAC only handles /entry points/ into CAC - not flow changes. Command given was %d\n", command);
            break;
    }
}

/**
  \brief State function of the details screen (name, stance, style, gestures) of a new character: once the
         player accepts, the screen closes and the parts database loads.
  \param event  The flow event.
*/
// 0x82C63590
#line 167
void StateCAC::CACDetails(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 173
            StatePrintHelper(this).Print("FLOW: StateCAC:: enter CACDetails\n");
            TheBackEndStateManager::Get().PushState(FE::eSk8HUDState_CaCDetails);
            break;
        }

        case Event_Update:
        {
            // Wait for the player to accept the details; then close the details screen.
#line 183
            BackEndState_CaCDetails *details = static_cast<BackEndState_CaCDetails *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_CaCDetails));
            if (details->UserAccepted())
            {
                TheBackEndStateManager::Instance().PopState();
                TransitionTo(&StateCAC::InitCACDatabase);
            }
            break;
        }

        case Event_RequestExit:
#line 193
            HandleRequestExit();
            break;

        case Event_Exit:
        {
#line 198
            StatePrintHelper(this).Print("FLOW: StateCAC:: exit CACDetails\n");
            break;
        }
    }
}

/**
  \brief State function that loads the CaC parts database and manager through the loading state (a sub
         state), then waits for it in WaitForLoad.
  \param event  The flow event.
*/
// 0x82C95978
#line 204
void StateCAC::InitCACDatabase(EventType event)
{
    switch (event)
    {
        case Event_Update:
        {
            // The load starts on the first update; the enter message is printed then too.
#line 218
            StatePrintHelper(this).Print("FLOW: StateCAC:: enter InitCACDatabase\n");

            StateLoading *state = GetState<StateLoading>();
            XCORE_ASSERT(state);
            state->DoLoading(StateLoading::eLoadingType_CACLoad);

            xcore::ConsolePrintFunction("InitCACDatabase Event_Update TransitionToSubState WaitForUnload\n");
            TransitionToSubState(&StateCAC::WaitForLoad, state);
            break;
        }

        case Event_RequestExit:
#line 231
            TransitionToExit();
            break;

        case Event_Exit:
        {
#line 236
            StatePrintHelper(this).Print("FLOW: StateCAC:: exit InitCACDatabase\n");
            break;
        }
    }
}

/**
  \brief State function that waits for the loading sub state to finish the CaC load, then edits.
  \param event  The flow event.
*/
// 0x82C8D2E8
#line 242
void StateCAC::WaitForLoad(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 248
            StatePrintHelper(this).Print("FLOW: StateCAC:: enter WaitForLoad\n");
            break;
        }

        case Event_SubstateExit:
#line 253
            TransitionTo(&StateCAC::EditCharacter);
            break;

        case Event_RequestExit:
#line 263
            HandleRequestExit();
            break;

        case Event_Exit:
        {
#line 268
            StatePrintHelper(this).Print("FLOW: StateCAC:: exit WaitForLoad\n");
            break;
        }
    }
}

/**
  \brief State function of the CaC edit screen: it opens on the category the entry point asked for; accepting
         without a save unloads create-a-skater, backing out returns to the details screen.
  \param event  The flow event.
*/
// 0x82C89C50
#line 280
void StateCAC::EditCharacter(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 286
            StatePrintHelper(this).Print("FLOW: StateCAC:: enter EditCharacter\n");
            // The backpack entries open the CaC screen on their category, the others on the category menu.
            sBEStateInfo stateInfo;
            stateInfo.mSubState = FE::eCaCState_MenuCategory;
#line 290
            switch (mStartCommand)
            {
                case FE::eCACFlowCommands_FromBackpackAccessories:
                    stateInfo.mSubState = FE::eCaCState_AccessoryDetailed_Glass;
                    break;
                case FE::eCACFlowCommands_FromBackpackOutfit:
                    stateInfo.mSubState = FE::eCaCState_OutfitDetailed_Hat;
                    break;
                case FE::eCACFlowCommands_FromBackpackSkateboard:
                    stateInfo.mSubState = FE::eCaCState_BoardDetailed_Deck;
                    break;
            }

#line 304
            TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_CaC, stateInfo);
            break;
        }

        case Event_Update:
        {
            // The CaC screen says when the player is done.
#line 313
            if (mCACScreenManager->IsCompleteWithoutSaving())
            {
                TheBackEndStateManager::Instance().PopState();

                StateLoading *state = GetState<StateLoading>();
                XCORE_ASSERT(state);
                state->DoLoading(StateLoading::eLoadingType_CACUnload);

                xcore::ConsolePrintFunction("EditCharacter Event_Update TransitionToSubState WaitForUnload\n");
                TransitionToSubState(&StateCAC::WaitForUnload, state);
            }
            else if (mCACScreenManager->IsBackingOut())
            {
                // Back to the details screen.
                TheBackEndStateManager::Instance().PopState();
                TransitionTo(&StateCAC::CACDetails);
            }
            break;
        }

        case Event_RequestExit:
#line 334
            HandleRequestExit();
            break;

        case Event_Exit:
        {
#line 339
            StatePrintHelper(this).Print("FLOW: StateCAC:: exit EditCharacter\n");
            break;
        }
    }
}

/**
  \brief State function that takes the character's snapshot (its picture for the save), then runs the memory
         card flow MESSAGE_Memcard_Start_Flow asked for as a sub state.
  \param event  The flow event.
*/
// 0x82C6C1E0
#line 345
void StateCAC::TakeSnapshot(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 351
            StatePrintHelper(this).Print("FLOW: StateCAC:: enter TakeSnapshot\n");

            mCACManager->TakeSnapshot();
            break;
        }

        case Event_Update:
        {
            // The snapshot renders over a few frames.
#line 362
            if (!mCACManager->IsSnapshotProcessing())
            {
                // Start the memory card flow with the saved request.
                StateMemcard *state = GetState<StateMemcard>();
                XCORE_ASSERT(state);
                state->DoMemcardFlow(mMemcardEntryState, mMemcardFile);

                TransitionToSubState(&StateCAC::MemcardFlow, state);
            }
            break;
        }

        case Event_RequestExit:
#line 376
            HandleRequestExit();
            break;

        case Event_Exit:
        {
#line 381
            StatePrintHelper(this).Print("FLOW: StateCAC:: exit TakeSnapshot\n");
            break;
        }
    }
}

/**
  \brief State function that idles while the memory card sub state saves; the save's end comes back as a
         MESSAGE_Memcard_Operation_Complete (FilterImpl).
  \param event  The flow event.
*/
// 0x82C636E0
#line 390
void StateCAC::MemcardFlow(EventType event)
{
    switch (event)
    {
        case Event_Update:
#line 404
            EA::Thread::ThreadSleep(1);
            break;

        case Event_RequestExit:
#line 410
            HandleRequestExit();
            break;
    }
}

/**
  \brief State function that waits for the loading sub state to finish the CaC unload, then exits.
  \param event  The flow event.
*/
// 0x82C42840
#line 421
void StateCAC::WaitForUnload(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 427
            StatePrintHelper(this).Print("FLOW: StateCAC:: enter WaitForUnload\n");
            break;
        }

        case Event_SubstateExit:
        case Event_RequestExit:
#line 432
            TransitionToExit();
            break;

        case Event_Exit:
        {
#line 447
            StatePrintHelper(this).Print("FLOW: StateCAC:: exit WaitForUnload\n");
            break;
        }
    }
}

/** \brief Makes every CaC category editable. */
// 0x82C20C38
#line 455
void StateCAC::AllowAllCategories()
{
    // Every entry point may edit everything.
    for (int i = 0; i < xLENGTHOF(mCACCategoriesAllowed); ++i)
        mCACCategoriesAllowed[i] = true;
}

/** \brief Leaves create-a-skater on a request to exit: unloads the parts database and shuts the CaC manager
    down when they are loaded, then exits the flow state. */
// 0x82C52DE8
#line 462
void StateCAC::HandleRequestExit()
{
    BE::CACPartDB &partDB = SingletonHolder<BE::CACPartDB, DynamicMemorySingletonTypeTraits<BE::CACPartDB> >::Instance();
    if (partDB.IsLoaded())
    {
        partDB.UnloadDatabase();
    }

    FE::CaCManager &cacManager = SingletonHolder<FE::CaCManager, DynamicMemorySingletonTypeTraits<FE::CaCManager> >::Instance();
    if (cacManager.IsLoaded())
    {
        cacManager.Shutdown();
    }

    TransitionToExit();
}

} // namespace Flow
} // namespace Sk8
