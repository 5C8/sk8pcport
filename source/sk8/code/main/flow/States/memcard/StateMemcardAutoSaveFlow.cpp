// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardAutoSaveFlow: saves the active profile automatically (or waits for a manual save).

#include "statememcardautosaveflow.hpp"

#include "be/be.h"
#include "be/be_profile.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"

// The saving message stays up at least this long (seconds in the state) before the flow ends.
static const float MIN_TIME_TO_SHOW_MESSAGE = 2.0f;

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization:
// Manager creates it through CreateHelper<StateMemcardAutoSaveFlow> for
// STATE_Memcard_AutoSaveFlow (the factory asserts that the type is still
// free).
#line 28
static StateRegObject sRegStateMemcardAutoSaveFlow(STATE_Memcard_AutoSaveFlow, CreateHelper<StateMemcardAutoSaveFlow>);

/** \brief Makes the auto save flow state, with no flow state and no popup open. */
// 0x82C221A0
StateMemcardAutoSaveFlow::StateMemcardAutoSaveFlow(Manager *manager) : State(manager)
{
    mAutosaveEntryFound = false; mPopup = -1; mDoingManualSave = false; // DefaultData's values, one PDB line
    ResetFlowState();
}

/** \brief Starts the auto save: saves the active profile when autosave is on (first asking to enable it if needed). */
// 0x82C64B70
#line 39
void StateMemcardAutoSaveFlow::DoAutoSaveFlow()
{
    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);

    StartFlow();

    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    if (profileBackEnd->GetAutoSave())
    {
        // Autosave is on in the profile: it may still have to be enabled on the
        // memory card first.

        if (EA::Memcard::MemcardManager::Get()->NeedToEnableAutosave())
        {
            // The player is told that the game autosaves; whatever the answer,
            // MemcardMessageAutoSaveDisableCallback switches autosave off and
            // fails the flow.
            FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_AutoSave_XBOX360, this, MemcardMessageAutoSaveDisableCallback);


        }
        else
        {
            // Save now, with the saving message up; MemcardCallback ends the flow.
            FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            mPopup = fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_Saving);

            SetFlowState(FLOW_SAVING_PROFILE);
            EA::Memcard::MemcardManager::Get()->Autosave(true);
        }

    }
    else
    {
        ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
    }

    TransitionTo(&StateMemcardAutoSaveFlow::AutoSaveFlow);
}

/** \brief Accepts no message. */
// 0x82C22330
#line 80
bool StateMemcardAutoSaveFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C22340
#line 87
FilterResult StateMemcardAutoSaveFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Enters the state with an accepted message (none is: AcceptImpl accepts nothing). */
// 0x82C64CE8
#line 94
void StateMemcardAutoSaveFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));

    // A manual save only waits for the save to finish.




    if (mDoingManualSave)
    {
        TransitionTo(&StateMemcardAutoSaveFlow::DoingManualSave);
    }
    else
    {
        TransitionTo(&StateMemcardAutoSaveFlow::AutoSaveFlow);
    }


    FilterImpl(msg);
}

/** \brief State function of the auto save: once the flow is to exit (and the saving message was up long
    enough), closes the messages and ends the flow. */
// 0x82C56108
#line 116
void StateMemcardAutoSaveFlow::AutoSaveFlow(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering memcard saveflow...\n");
            break;


#line 133
        case Event_Update:
            if (ShouldExitFlow() && GetSecondsInState() >= MIN_TIME_TO_SHOW_MESSAGE)
            {
                // Drop the profile's header,
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile()->ClearHeader();

                FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                if (mPopup >= 0)
                {
                    // take the saving message down,
                    fe->DestroyScreen(mPopup);
                    mPopup = -1;
                }

                // close a memory card message still open, end the state and report the result.
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
            break;

#line 154
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

/** \brief State function of a manual save: ends the flow once the save is over. */
// 0x82C441A8
#line 170
void StateMemcardAutoSaveFlow::DoingManualSave(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering memcard saveflow...\n");
#line 183
            break;


        case Event_Update:
            if (ShouldExitFlow())
            {
                TransitionToExit();
                EndFlow();
            }
            break;

#line 194
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

/**
  \brief Memory card callback of the auto save: steps the flow on (save, enable autosave) and ends it.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardAutoSaveFlow that registered the callback.
*/
// 0x82C562A8
#line 209
void StateMemcardAutoSaveFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardAutoSaveFlow *flow = static_cast<StateMemcardAutoSaveFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Set_Autosave_Done:
            // Autosave was being enabled after the save.
            if (flow->GetFlowState() == FLOW_ENABLE_AUTOSAVE)
            {
                // Done when it is on; else the saving message makes way for the
                // autosave disable message, whose callback ends the flow.


                if (EA::Memcard::MemcardManager::Get()->IsAutosaveEnabledInLibrary())
                {
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                }
                else
                {
                    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                    if (flow->mPopup >= 0)
                    {
                        fe->DestroyScreen(flow->mPopup);
                        flow->mPopup = -1;
                    }

                    flow->mPopup = fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_AutoSaveDisable, object, MemcardMessageAutoSaveDisableCallback);
                    flow->SetFlowState(FLOW_PROMPT_DISABLE_AUTOSAVE);
                }
            }
            break;

        case EA::Memcard::eMemcardCallback_On_Failed:
        {
            // Any failure ends the flow (after closing the saving message).

            FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            if (flow->mPopup >= 0)
            {
                fe->ClosePopup(flow->mPopup);
                flow->mPopup = -1;
            }

            flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            break;
        }

        case EA::Memcard::eMemcardCallback_On_Save_Done:
            // The profile is saved: close the saving message, then enable autosave
            // on the memory card if it still has to be.
            if (flow->GetFlowState() == FLOW_SAVING_PROFILE)
            {
                FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                if (flow->mPopup >= 0)
                {
                    fe->ClosePopup(flow->mPopup);
                    flow->mPopup = -1;
                }

                if (EA::Memcard::MemcardManager::Get()->NeedToEnableAutosave())
                {
                    flow->SetFlowState(FLOW_ENABLE_AUTOSAVE);
                    EA::Memcard::MemcardManager::Get()->SetAutosave(RealmcIface::AUTOSAVE_ENABLE);
                }
                else
                {
                    flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
                }
            }
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

        default:
#line 289
            XCORE_ASSERT(false);
            break;
    }
}

/** \brief Popup callback of the autosave prompt (pObject: the flow): yes switches autosave on and saves;
    no shows the autosave disable message. */
// 0x82C56570
#line 296
void StateMemcardAutoSaveFlow::MemcardMessageSavePromptCallback(int popupId, int index, void *pObject)
{
    StateMemcardAutoSaveFlow *flow = static_cast<StateMemcardAutoSaveFlow *>(pObject);
    if (index == 1)
    {
        // Yes: let the memory card library show its messages again, switch
        // autosave on in the profile and save.
        EA::Memcard::MemcardManager::Get()->ShowMessages(true);



        static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->SetAutoSave(true);


        flow->SetFlowState(FLOW_SAVING_PROFILE);
        EA::Memcard::MemcardManager::Get()->Autosave(true);
    }
    else
    {
        // No: its callback switches autosave off and fails the flow.
        flow->SetFlowState(FLOW_PROMPT_DISABLE_AUTOSAVE);
        FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        flow->mPopup = fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_AutoSaveDisable, pObject, MemcardMessageAutoSaveDisableCallback);
    }
}

/** \brief Popup callback of the autosave messages (pObject: the flow): switches autosave off in the
    profile and fails the flow. */
// 0x82C22350
#line 323
void StateMemcardAutoSaveFlow::MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject)
{
    // Whatever the choice: the profile no longer autosaves and the flow ends
    // with MEMCARD_RESULT_FAIL.

    static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->SetAutoSave(false);
    static_cast<StateMemcardAutoSaveFlow *>(pObject)->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
}

} // namespace Flow
} // namespace Sk8
