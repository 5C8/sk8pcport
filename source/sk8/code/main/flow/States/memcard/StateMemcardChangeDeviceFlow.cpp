// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardChangeDeviceFlow: lets the player pick another storage device, then reloads the thumbnails.

#include "statememcardchangedeviceflow.hpp"

#include "statememcardloadflow.hpp"
#include "be/be.h"
#include "be/be_profile.h"
#include "fe/fe.h"
#include "fe/systemhud.hpp"
#include "main/flow/FlowFactory.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization:
// Manager creates it through CreateHelper<StateMemcardChangeDeviceFlow> for
// STATE_Memcard_ChangeDevice (the factory asserts that the type is still
// free).
#line 26
static StateRegObject sRegStateMemcardChangeDeviceFlow(STATE_Memcard_ChangeDevice, CreateHelper<StateMemcardChangeDeviceFlow>);

/** \brief Makes the change device flow state: no device selected, no popup, reporting a save. */
// 0x82C24B80
#line 30
StateMemcardChangeDeviceFlow::StateMemcardChangeDeviceFlow(Manager *manager) : State(manager)
{
    mDeviceSelected = false; mMemcardState = EA::Memcard::MEMCARD_SAVE; mPopupId = -1;
    ResetFlowState();
}

/** \brief Starts the flow: with a signed-in player, shows the device selector, then waits for the choice. */
// 0x82C820F0
#line 37
void StateMemcardChangeDeviceFlow::DoChangeDeviceFlow()
{
    StartFlow();
    if (XenonSystemHudMonitor::IsCurrentUserSignedIn(false))
    {
        // The media files listed so far belong to the old device: forget them, then let the
        // player's device selector come up (MemcardCallback hears when the device is set).
        static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->ClearMediaFiles();
#line 48
        EA::Memcard::MemcardManager::Get()->SetUserIndex(XenonSystemHudMonitor::GetUserIndex());
        EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);
        EA::Memcard::MemcardManager::Get()->SetForceShowHUD();
    }

    TransitionTo(&StateMemcardChangeDeviceFlow::WaitingForDeviceSelector);
}

/** \brief Accepts no message. */
// 0x82C24CE8
#line 57
bool StateMemcardChangeDeviceFlow::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/** \brief Handles no message. */
// 0x82C24CF8
#line 64
FilterResult StateMemcardChangeDeviceFlow::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief Entering with a message is not supported: AcceptImpl accepts none. */
// 0x82C24D08
#line 71
void StateMemcardChangeDeviceFlow::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(Accept(msg));
}

/** \brief Shows the changing device message while the state runs. */
// 0x82C5C0A0
#line 76
void StateMemcardChangeDeviceFlow::OnEnterState()
{
    mPopupId = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().OpenPopup(FE::eSk8FEPopup_MemoryCard_ChangingDevice);
}

/** \brief Closes the changing device message. */
// 0x82C5C0E8
#line 82
void StateMemcardChangeDeviceFlow::OnLeaveState()
{
    if (mPopupId != -1)
    {
        FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        fe->ClosePopup(mPopupId);
        mPopupId = -1;
    }
#line 90
}

/** \brief State function waiting for the device selector: once a device is set, reloads the thumbnails
    of the active profile in a StateMemcardLoadFlow substate (ThumbnailRefresh). */
// 0x82C7A9B0
#line 94
void StateMemcardChangeDeviceFlow::WaitingForDeviceSelector(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 100
            StatePrintHelper(this).Print("Entering WaitingForDeviceSelector saveflow...\n");
            break;

#line 111
        case Event_Update:
            if (ShouldExitFlow())
            {
                // Not signed in, or a callback failed the flow.
#line 115
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
            else if (mDeviceSelected)
            {
                // The device is set (MemcardCallback): read the thumbnails from it.
#line 121
                mDeviceSelected = false;
                StateMemcardLoadFlow *loadFlow = GetState<StateMemcardLoadFlow>();
                XCORE_ASSERT(loadFlow);

                loadFlow->DoThumbnailRefreshLoadFlow(EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile());
                TransitionToSubState(&StateMemcardChangeDeviceFlow::ThumbnailRefresh, loadFlow);
            }
            break;

#line 132
        case Event_SubstateExit:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

/** \brief State function of the thumbnail reload: when the load flow substate is done, takes the
    memory card callback back and ends the flow with success. */
// 0x82C46490
#line 148
void StateMemcardChangeDeviceFlow::ThumbnailRefresh(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 154
            StatePrintHelper(this).Print("Entering ThumbnailRefresh state...\n");
            break;

#line 160
        case Event_SubstateExit:
            // The load flow registered its own callback: register this flow's again.
            EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->RegisterCallback(MemcardCallback, this);
            ExitFlow(EA::Memcard::MEMCARD_RESULT_SUCCESS);
            break;

#line 167
        case Event_Update:
            if (ShouldExitFlow())
            {
#line 171
                EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->CloseCurrentMessagePopup();
                TransitionToExit();
                EndFlow();
            }
            break;

#line 180
        case Event_RequestExit:
            TransitionToExit();
            break;

#line 186
        case Event_Exit:
            StatePrintHelper(this).Print("Exiting ThumbnailRefresh flow...\n");
            break;
    }
}

/** \brief The memory card manager has set the device the player chose (see MemcardCallback). */
// 0x82C24D70
#line 194
void StateMemcardChangeDeviceFlow::OnSetActiveDeviceDone()
{
    mDeviceSelected = true;
}

/**
  \brief Memory card callback of the change device flow: the device is set, or the flow failed.
  \param type    What the memory card manager reports.
  \param object  The StateMemcardChangeDeviceFlow that registered the callback.
*/
// 0x82C24D80
#line 201
void StateMemcardChangeDeviceFlow::MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object)
{
    XCORE_ASSERT(object);
    StateMemcardChangeDeviceFlow *flow = static_cast<StateMemcardChangeDeviceFlow *>(object);
    switch (type)
    {
        case EA::Memcard::eMemcardCallback_On_Set_Active_Card_Done:
            // WaitingForDeviceSelector goes on with the thumbnails.
            flow->OnSetActiveDeviceDone();
            break;

#line 213
        case EA::Memcard::eMemcardCallback_On_Failed:
            flow->ExitFlow(EA::Memcard::MEMCARD_RESULT_FAIL);
            break;

        case EA::Memcard::eMemcardCallback_On_ShowMessage:
        case EA::Memcard::eMemcardCallback_On_ShowMessage_Response:
            // Messages are shown by the front end.
            break;

        default:
#line 230
            XCORE_ASSERT(false);
            break;
    }
}

} // namespace Flow
} // namespace Sk8
