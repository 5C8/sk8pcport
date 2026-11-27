// (c) Electronic Arts. All Rights Reserved.
/// \file
/// StateReplay: plays a saved replay: moves the stream focus to the replay's position, loads the replay file
/// through the memory card flow, swaps the loaded character recipes for the replay's, shows the replay, then
/// swaps the recipes back. The game is paused while recipes load or unload.
#include "StateReplay.h"
#include "assets/gameassetmanager.h"
#include "be/be.h"
#include "be/be_profile.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/beMemoryCard/dev/include/memcardreplay.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/replay/bestate_replay.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/flowman.h"
#include "main/pauseman.h"
#include "main/sk8appman.h"
#include "recipes/characterrecipeloader.h"
namespace Sk8 {
namespace Flow {
#line 21
static StateRegObject sRegStateReplay(STATE_Replay, CreateHelper<StateReplay>);

/// The character recipes of a replay (by recipe id), as StateReplay keeps them.
typedef eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> StateReplayRecipes;

/**
  \brief Makes the replay state, idle.
  \param manager  The flow manager.
*/
// 0x82C75220
#line 31
StateReplay::StateReplay(Manager *manager)
    : State(manager), mStartReplay(false), mError(false), mIsSystemPaused(false), mExit(false), mIsInReplay(false)
{
}

/**
  \brief Takes the messages of a running replay: its end, its file loaded, and the result of the memory card
         replay load.
  \param msg  The message.
  \return     FR_Filtered for MESSAGE_ReplayDataLoaded, MESSAGE_ExitReplay and the replay load's
              MESSAGE_Memcard_Operation_Complete, else FR_NotFiltered.
*/
// 0x82C45E38
#line 38
FilterResult StateReplay::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_ReplayDataLoaded:

            mStartReplay = true;
            return FR_Filtered;


        case MESSAGE_ExitReplay:

            mExit = true;
            return FR_Filtered;


        case MESSAGE_Memcard_Operation_Complete:
        {
            const StateMessage_Memcard_Operation_Complete *complete = static_cast<const StateMessage_Memcard_Operation_Complete *>(msg.get());

            StatePrintHelper(this).Print("-->MESSAGE_Memcard_Operation_Complete type:%d\n", complete->mFlowType);
            if (complete->mFlowType != EA::Memcard::MEMCARD_REPLAY_LOAD)
            {
                return FR_NotFiltered;
            }
            if (complete->mResult != EA::Memcard::MEMCARD_RESULT_SUCCESS)
            {
                mError = true;
            }
            else
            {
                mError = false;
            }
            return FR_Filtered;
        }







        default:

            return FR_NotFiltered;
    }
}

/** \brief Entering the state: no replay started, no error, no exit asked. */
// 0x82C249B8
#line 87
void StateReplay::OnEnterState()
{
    mStartReplay = false;
    mError = false; mExit = false;
}

/** \brief Leaving the state: unpauses the game if the state paused it. */
// 0x82C5BF90
#line 95
void StateReplay::OnLeaveState()
{
    if (mIsSystemPaused)
        GameContinue();
}

/**
  \brief Starts the replay: keeps its MESSAGE_EnterReplay and moves the stream focus to its position first.
  \param msg  The StateMessage_EnterReplay.
*/
// 0x82C940A8
#line 106
void StateReplay::DoStartReplay(const Sk8::Net::Ptr<StateMessage> &msg)
{
    mStateMessage = msg;
    TransitionTo(&StateReplay::TeleportState);
}

/**
  \brief Loads the replay's character recipes, after saving and unloading the ones loaded now.
  \param recipes  The replay's recipes.
*/
// 0x82C87FA0
#line 115
void StateReplay::DoLoadReplayRecipes(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes)
{
    XCORE_ASSERT(mLoadRecipes.empty());
    mLoadRecipes = recipes;

    TransitionTo(&StateReplay::SaveAndUnloadRecipesState);
}

/** \brief Ends the replay: pauses the game, unloads the replay's recipes and reloads the saved ones. */
// 0x82C75500
#line 125
void StateReplay::DoRestoreRecipes()
{
    PauseGame();
    TransitionTo(&StateReplay::UnloadRecipesState);
}

/**
  \brief State function: moves the stream focus to the replay's position and waits until the world there is
         streamed in, then loads the replay (LoadReplayData).
  \param event  The flow event.
*/
// 0x82C89EB8
#line 133
void StateReplay::TeleportState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Enter TeleportState..\n");
            const StateMessage_EnterReplay *enterReplay = static_cast<const StateMessage_EnterReplay *>(mStateMessage.get());
            rw::math::vpu::Vector3 pos(enterReplay->mPosX, enterReplay->mPosY, enterReplay->mPosZ);
            StatePrintHelper(this).Print("==> New Replay position: %f, %f, %f,\n", static_cast<float>(pos.GetX()), static_cast<float>(pos.GetY()), static_cast<float>(pos.GetZ()));
            SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().MoveStreamFocus(pos);
        }
            break;


        case Event_Update:

            if (SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().IsStreamFocusLoaded())
            {
                TransitionTo(&StateReplay::LoadReplayData);
            }

            break;




        case Event_Exit:

            StatePrintHelper(this).Print("Exit TeleportState..\n");

            break;
    }
}

/**
  \brief State function: starts the memory card load of the replay file selected in the sidekick's media list,
         then waits for the replay data (MESSAGE_ReplayDataLoaded) and loads its recipes; a failed load exits.
  \param event  The flow event.
*/
// 0x82C88038
#line 170
void StateReplay::LoadReplayData(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {

            StatePrintHelper(this).Print("Enter LoadReplayData..\n");
            StatePrintHelper(this).Print(".. Load replay data\n");
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *sidekick = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            EA::Memcard::MemcardReplay *replayFile = static_cast<EA::Memcard::MemcardReplay *>(EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveReplay());

            BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
            const int mediaIndex = sidekick->GetMediaSelectedIndex();

            XCORE_PRINT("FE", "MEDIA INDEX SELECTED WAS:%d", mediaIndex);

            replayFile->SetFilename(profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Replays, profileBackEnd->MapScrollerIndexToSlot(BE::ProfileBackEnd::eBrowserMode_Replays, mediaIndex)));

            replayFile->SetLoadData(true);
            replayFile->SetDontLoad(false);
            StateMessage_Memcard_Start_Flow *startFlow = new (kMemCategory_BE, "FlowMessage", 0) StateMessage_Memcard_Start_Flow;
            startFlow->mEntryState = EA::Memcard::MEMCARD_REPLAY_LOAD;
            startFlow->mMemcardFile = replayFile;
            Sk8::SK8App->GetFlowMan().SendMessage(Sk8::Net::Ptr<StateMessage>(startFlow));
        }
            break;




        case Event_Update:

            if (mError)
            {
                TransitionToExit();
            }
            else if (mStartReplay)
            {
                // The replay file is loaded: load its recipes.
                DoLoadReplayRecipes(static_cast<const StateMessage_EnterReplay *>(mStateMessage.get())->mRecipesToLoad);
            }
            break;





        case Event_Exit:

            StatePrintHelper(this).Print("Exit LoadReplayData..\n");
            break;
    }

}

/**
  \brief State function: saves the character recipes loaded now (mRestoreRecipes) and unloads them, then loads the
         replay's (LoadRecipesState).
  \param event  The flow event.
*/
// 0x82C81FE0
#line 229
void StateReplay::SaveAndUnloadRecipesState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Enter SaveAndUnloadRecipesState..\n");
            XCORE_ASSERT(mRestoreRecipes.empty());
            Schema::CharacterRecipeLoader::GetLoadedRecipes(mRestoreRecipes);


            Unload(mRestoreRecipes);
            break;





        case Event_Update:

            if (IsUnloaded(mRestoreRecipes))
            {






                TransitionTo(&StateReplay::LoadRecipesState);
            }


            break;





        case Event_Exit:

            StatePrintHelper(this).Print("Exit SaveAndUnloadRecipesState..\n");

            break;
    }
}

/**
  \brief State function: loads the replay's character recipes, then shows the replay (ReplayState).
  \param event  The flow event.
*/
// 0x82C7A8B8
#line 277
void StateReplay::LoadRecipesState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Enter LoadRecipesState..\n");
            Load(mLoadRecipes);
            break;





        case Event_Update:

            if (IsLoaded(mLoadRecipes))
            {

                TransitionTo(&StateReplay::ReplayState);
            }

            break;




        case Event_Exit:

            StatePrintHelper(this).Print("Exit LoadRecipesState..\n");

            break;
    }
}

/**
  \brief State function: unpauses the game and opens the replay screen (saved replay bar) until the replay ends
         (MESSAGE_ExitReplay or an exit request), then restores the recipes (DoRestoreRecipes).
  \param event  The flow event.
*/
// 0x82C75550
#line 315
void StateReplay::ReplayState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Enter ReplayState..\n");
            GameContinue();

            BackEndState_Replay *replay = static_cast<BackEndState_Replay *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay));
            replay->SetReplayBar(BackEndState_Replay::eReplayType_MYMEDIA_MYSAVEDREPLAY);
            sBEStateInfo beInfo;
            beInfo.mbKeepPrevious = true;   // the game stays loaded under the replay screen
            TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_Replay, beInfo);

            mIsInReplay = true;
        }
            break;




        case Event_Update:

            if (mExit)
            {
                mExit = false;
                DoRestoreRecipes();
            }
            break;

        case Event_RequestExit:

            DoRestoreRecipes();
            break;

        case Event_Exit:

            mIsInReplay = false;
            StatePrintHelper(this).Print("Exit ReplayState..\n");
            break;
    }

}

/**
  \brief State function: pauses the game and unloads the replay's character recipes, deletes their loaders, then
         reloads the saved ones (RestoreRecipesState).
  \param event  The flow event.
*/
// 0x82C6D680
#line 362
void StateReplay::UnloadRecipesState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Enter UnloadRecipesState..\n");
            PauseGame();
            StatePrintHelper(this).Print("Unload Recipes..\n");
            Unload(mLoadRecipes);
            break;





        case Event_Update:

            if (IsUnloaded(mLoadRecipes))
            {

                Cleanup(mLoadRecipes);








                TransitionTo(&StateReplay::RestoreRecipesState);
            }


            break;





        case Event_Exit:

            StatePrintHelper(this).Print("Exit UnloadRecipesState..\n");

            break;
    }
}

/**
  \brief State function: reloads the character recipes saved before the replay, then unpauses the game and exits.
  \param event  The flow event.
*/
// 0x82C68BA0
#line 412
void StateReplay::RestoreRecipesState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            Load(mRestoreRecipes);
            break;





        case Event_Update:

            if (IsLoaded(mRestoreRecipes))
            {

                mRestoreRecipes.clear();
                GameContinue();
                TransitionToExit();
            }

            break;
    }









}

/**
  \brief Starts loading and registering each recipe.
  \param recipes  The recipes (by recipe id).
*/
// 0x82C45F50
#line 450
void StateReplay::Load(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes)
{
    StateReplayRecipes::const_iterator it = recipes.begin();
    for (; it != recipes.end(); ++it)
    {
        it->second->LoadAndRegister(it->first);
    }
}

/**
  \brief Starts unloading each recipe.
  \param recipes  The recipes (by recipe id).
*/
// 0x82C45FC8
#line 461
void StateReplay::Unload(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes)
{
    StateReplayRecipes::const_iterator it = recipes.begin();
    for (; it != recipes.end(); ++it)
    {
        it->second->Unload(NULL);
    }
}

/**
  \brief Whether every recipe is loaded.
  \param recipes  The recipes (by recipe id).
  \return         True when all are loaded (or there are none).
*/
// 0x82C46040
#line 472
bool StateReplay::IsLoaded(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes)
{

    bool loaded = true;
    for (StateReplayRecipes::const_iterator it = recipes.begin(); it != recipes.end(); ++it)
    {
        if (!it->second->IsLoaded())
        {
            loaded = false;
            break;
        }
    }
    return loaded;
}

/**
  \brief Whether every recipe is unloaded.
  \param recipes  The recipes (by recipe id).
  \return         True when all are unloaded (or there are none).
*/
// 0x82C460C8
#line 489
bool StateReplay::IsUnloaded(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes)
{

    bool unloaded = true;
    for (StateReplayRecipes::const_iterator it = recipes.begin(); it != recipes.end(); ++it)
    {
        if (!it->second->IsUnloaded())
        {
            unloaded = false;
            break;
        }
    }
    return unloaded;
}

/**
  \brief Deletes the (unloaded) recipe loaders and empties the map.
  \param recipes  The recipes (by recipe id).
*/
// 0x82C68C40
#line 506
void StateReplay::Cleanup(eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes)
{

    for (StateReplayRecipes::iterator it = recipes.begin(); it != recipes.end(); ++it)
    {
        XCORE_ASSERT(it->second->IsUnloaded());
        delete it->second; it->second = NULL;
    }
    recipes.clear();
}

/** \brief Pauses the game for the recipe swap (kPAUSE_STATE_REPLAYLOAD). */
// 0x82C46150
#line 517
void StateReplay::PauseGame()
{
    StatePrintHelper(this).Print(".. PauseGame\n");
    SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> >::Get().Push(kPAUSE_STATE_REPLAYLOAD);
    mIsSystemPaused = true;
}

/** \brief Unpauses the game after the recipe swap. */
// 0x82C461F8
#line 524
void StateReplay::GameContinue()
{
    StatePrintHelper(this).Print(".. GameContinue\n");
    SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> >::Get().Pull(kPAUSE_STATE_REPLAYLOAD);
    mIsSystemPaused = false;
}

} // namespace Flow
} // namespace Sk8
