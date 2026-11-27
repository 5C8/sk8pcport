// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::GameDebugMenu: the debug pause menu of the game.

#include "gamedebugmenu.h"

#include "generated/eventsys/messages/cmsgsetmanualcamstate.h"
#include "generated/eventsys/messages/cmsgsetshoteditorstate.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "net/net.h"
#include "net/NetUtil.h"
#include "physics/output/modules/mayainput.h"
#include "physics/output/physicsoutput.h"
#include "physics/physicsworld.h"
#include "presentation/presentation.h"

/// Choices of the "Manual Cam" item (values are ManualCamState).
static const tCFMEnumTag kManualCamTags[3] = { { "Off", 0 }, { "On (Game Unpaused)", 1 }, { "Teleport (Game Paused)", 2 } };

namespace Sk8 {

typedef SingletonHolder<PauseMan, DynamicMemorySingletonTypeTraits<PauseMan> > PauseManSingleton;
typedef SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> > TheNetwork;

enum
{
    kSendToServer = -2  ///< Network::SendMessage destination of the game requests (the game host).
};

/**
  \brief Builds the menu: every item is constructed here; the commands that only make sense in an
         online game ("Start Challenge Now", "Reset Simulation") are added by onGainFocus.
*/
#line 46
// 0x82C08C98
GameDebugMenu::GameDebugMenu()
    : mTitleItem("Debug Pause Menu"),
      mSpaceItem(40),
      mConsoleVarItem(&mConsoleVarMenu, "Config Variables"),
      mGraphMenuItem(&mGraphMenu, "Debug Graph"),
      mFEDebugItem(&mFEDebugMenu, "FE Debug Menu"),
      mManualCamItem(kDMC_ManualCam, &mManualCamMode, "Manual Cam", 3, kManualCamTags),
      mManualCamMode(MCS_Off),
      mShotCamItem(kDMC_ShotEditor, "Shot Editor", 0),
      mExitItem(kDMC_Exit, "Exit Game", 0),
      mMayaInputItem(kDMC_MayaInput, "Maya Play Data      ", 0),
      mChallengeItem(&mChallengeMenu, "Challenge"),
      mAIPathMainItem(&mAIPathMainMenu, "AI Paths"),
      mLivingWorldAnimViewerItem(&mLivingWorldAnimViewerMenu, "LivingWorld Anim Viewer"),
      mTriggerVolumeMenuItem(&mTriggerVolumeMenu, "Trigger Volumes"),
      mTeleportLocationMenuItem(&mTeleportLocationMenu, "Teleport to Location"),
      mQuickStartItem(kDMC_QuickStart, "Start Challenge Now", 0),
      mResetSimulationItem(kDMC_ResetSimulation, "Reset Simulation", 0)
{
    mShotCamItem.setStateText("Enter");
    mMayaInputItem.setStateText("Begin Recording");

    // Menu order; the items onGainFocus adds go in before "Exit Game".

    addItem(&mTitleItem, -1);  // -1: append
    addItem(&mSpaceItem, -1);
    addItem(&mConsoleVarItem, -1);
    addItem(&mGraphMenuItem, -1);
    addItem(&mFEDebugItem, -1);
    addItem(&mChallengeItem, -1);
    addItem(&mAIPathMainItem, -1);
    addItem(&mLivingWorldAnimViewerItem, -1);
    addItem(&mTriggerVolumeMenuItem, -1);
    addItem(&mTeleportLocationMenuItem, -1);
    addItem(&mManualCamItem, -1);
    addItem(&mShotCamItem, -1);
    addItem(&mMayaInputItem, -1);
    addItem(&mExitItem, -1);
}

#line 101
// 0x82C00A78
GameDebugMenu::~GameDebugMenu()
{
}

/**
  \brief Runs a command item of the menu.
  \param item  The command item chosen (its ID is an eDebugMenuCommands).
  \param arg   Unused.
  \return      What the menu system does next: leave the menu, pop it, or nothing.
*/
#line 105
// 0x82C168A0
tMIR GameDebugMenu::onCommand(cMenuItem *item, int arg)
{
    // The simulation-side module that records the Maya play data.
    Physics::PhysOutModule_MayaInput *mayaInput = TheSimulation::Get().GetPhysicsWorld().GetPhysicsOutput().GetPhysOutModule_MayaInput();

    switch (item->getID())
    {
        case kDMC_ManualCam:
        {
            Presentation *presentation = Presentation::Get();
            XCORE_ASSERT(presentation);

            // Switch the presentation's manual camera to the mode the "Manual Cam" item now shows.
            const ManualCamState currentState = presentation->GetManualCamState();
            const int newMode = mManualCamMode;
            if (currentState == newMode)
            {
                break;
            }

            if (currentState == MCS_Teleport)
            {
                // Teleport mode keeps the game paused while the camera moves: leaving it
                // unpauses.

                PauseManSingleton::Get().Pull(kPAUSE_STATE_MANUALCAM);
            }

            if (newMode == MCS_Teleport)
            {
                // Entering teleport mode pauses the game.

                PauseManSingleton::Get().Push(kPAUSE_STATE_MANUALCAM);
            }

            cMsgSetManualCamState msg(newMode);
            presentation->GetBroadcaster().SendMsg(msg);
            return MIR_ExitMenu;
        }

        case kDMC_Exit:
            SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_EnterDebugFE);
            return MIR_PopMenu;

        case kDMC_MayaInput:
            // Start or stop recording the Maya play data; the item's state names what choosing it
            // does next.
            if (mayaInput->IsRecording())
            {
                mayaInput->StopRecording();
                mMayaInputItem.setStateText("Begin Recording");
            }
            else
            {
                mayaInput->BeginRecording();
                mMayaInputItem.setStateText("Stop Recording");
            }

            return MIR_ExitMenu;

        // Toggle the shot editor; the game stays paused while it is open.
#line 183
        case kDMC_ShotEditor:
        {
            Presentation *presentation = Presentation::Get();
            XCORE_ASSERT(presentation);

            const bool inShotEditor = presentation->IsInShotEditor();

            if (inShotEditor)
                PauseManSingleton::Get().Pull(kPAUSE_STATE_SHOTEDIT);
            else
                PauseManSingleton::Get().Push(kPAUSE_STATE_SHOTEDIT);

            cMsgSetShotEditorState msg(!inShotEditor);
            presentation->GetBroadcaster().SendMsg(msg);
            mShotCamItem.setStateText(inShotEditor ? "Enter" : "Exit");

            return MIR_ExitMenu;
        }

        case kDMC_QuickStart:
        {
            // Ask the game host to start the challenge.
            Net::AutoPtr<Net::Message_GameRequest> msg;
            msg->mRequest = Net::Request_StartGame;
            msg->mValue = 1;
            TheNetwork::Get().SendMessage(msg, kSendToServer, false);
        }
            return MIR_ExitMenu;

        case kDMC_ResetSimulation:
        {
            Net::AutoPtr<Net::Message_GameRequest> msg;
            msg->mRequest = Net::Request_DebugReset;
            msg->mValue = 1;
            TheNetwork::Get().SendMessage(msg, kSendToServer, false);
        }
            return MIR_ExitMenu;

#line 274
        default:
            XCORE_ASSERT(0);
            break;
    }
    return MIR_Null;
}

/**
  \brief Rebuilds the sub menus that list game content and, in an online game, adds the online
         commands ("Start Challenge Now" for the host only) before "Exit Game".
  \param parent  The menu system.
*/
#line 281
// 0x82BF4298
void GameDebugMenu::onGainFocus(cMenuSys *parent)
{
    mChallengeMenu.RebuildChallengeMenu();

    mGraphMenu.Setup();

    mAIPathMainMenu.Setup();

#line 293
    Presentation *presentation = Presentation::Get();
    XCORE_ASSERT(presentation);
    mManualCamMode = presentation->GetManualCamState();

    if (Net::IsInOnlineGame() && Net::IsHost())
    {
        addItem(&mQuickStartItem, NumItems - 2);
    }

    if (Net::IsInOnlineGame())
    {
        addItem(&mResetSimulationItem, NumItems - 1);
    }

    cMenu::onGainFocus(parent);
}

#line 315
/// \brief Takes the online commands out again.
// 0x82BECEA8
void GameDebugMenu::onLoseFocus()
{
    cMenu::onLoseFocus();

    remItem(&mQuickStartItem);
    remItem(&mResetSimulationItem);
}

} // namespace Sk8
