// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Teleporter: the teleporter (elevator, X Games, Plan B, taxi) confirm popup.

#include "bestate_teleporter.h"

#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "generated/attribsys/classes/challenges.h"
#include "generated/eventsys/messages/cmsghudyes.h"

#include <stdio.h>
#include <string.h>

enum
{
    kTeleporterTextLength = 128   ///< Size of the title and description buffers.
};

namespace Sk8 {

char BackEndState_Teleporter::mTextHolder[128];

#line 10
// 0x838A7528
void BackEndState_Teleporter::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_Teleporter, NULL);
}

// 0x838A7568
void BackEndState_Teleporter::OnUpdate(unsigned int dT)
{
}


// 0x838A7578
void BackEndState_Teleporter::OnLoaded()
{
}

// 0x838A7580
void BackEndState_Teleporter::OnLeave()
{
    // Input stays locked until the screen's outro has played (OnOutroDone).
    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().LockInput();

    CloseScreen(false);
}

// 0x838A75C8
void BackEndState_Teleporter::OnOutroDone()
{

    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().UnlockInput();
}

// 0x838A75F0
bool BackEndState_Teleporter::ReceiveInput(int ScreenId, int keycode, int controller)
{
    // Back cancels the teleport.
    if (keycode == FE::eAptInput_AptPrevious)
    {
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
    }

    // Every input is consumed.
    return true;
}

// 0x838A7638
void BackEndState_Teleporter::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    if (index == 0) // Yes: teleport.
    {
        cMsgHUDYes msg;
        SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
    }

    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
}

// 0x838A76B0
void BackEndState_Teleporter::SetTeleporterType(FE::eSk8HUDTeleporterType type)
{
    mTeleporterType = type;
}

// 0x838A76C8
void BackEndState_Teleporter::SetActiveTeleporterInfo(unsigned __int64 key)
{
    Attrib::Gen::challenges activity(BE::MissionBackEndManager::GetActiveMissionKey(), 0);
    // The key is not used: the teleporter's type and HAL ids come from the active mission's
    // challenge attributes.
    mTeleporterType = activity.TeleportType();

    // Title strings (localisation HAL ids).
    _snprintf(mActionOverlayTitle, kTeleporterTextLength, activity.TeleportOverlayHALID());
    if (mActionOverlayTitle == NULL || strcmp(mActionOverlayTitle, "") == 0)
        _snprintf(mActionOverlayTitle, kTeleporterTextLength, "##UNKNOWN TELEPORTER TYPE");

    // Popup title.
    _snprintf(mPopupTitle, kTeleporterTextLength, activity.TeleportConfirmHALID());
    if (mPopupTitle == NULL || strcmp(mPopupTitle, "") == 0)
        _snprintf(mPopupTitle, kTeleporterTextLength, "##UNKNOWN TELEPORTER TYPE");

    // Popup description: per type; the matrix elevators have their own texts.
    switch (mTeleporterType)
    {
    case FE::eSk8HUDTeleporterType_ElevatorUp:
        {
            bool matrixElevator = false;
            const char *teleporterName;
            if (activity.Name(teleporterName))
            {
                if (teleporterName != NULL && rw::core::stdc::StringCompare(teleporterName, "matrix_upelevator") == 0)
                {
                    matrixElevator = true;
                }
            }
            if (matrixElevator)
            {
                _snprintf(mPopupDescription, kTeleporterTextLength, "ID_TELEPORTER_MATRIX_UP_CONFIRM_DESCRIPTION");
            }
            else
            {
                _snprintf(mPopupDescription, kTeleporterTextLength, "ID_TELEPORTER_ELEVATOR_UP_CONFIRM_DESC");
            }
        }
        break;

    case FE::eSk8HUDTeleporterType_ElevatorDown:
        {
            bool matrixElevator = false;
            const char *teleporterName;
            if (activity.Name(teleporterName))
            {
                if (teleporterName != NULL && rw::core::stdc::StringCompare(teleporterName, "matrix_downelevator") == 0)
                {
                    matrixElevator = true;
                }
            }
            if (matrixElevator)
            {
                _snprintf(mPopupDescription, kTeleporterTextLength, "ID_TELEPORTER_MATRIX_DOWN_CONFIRM_DESCRIPTION");
            }
            else
            {
                _snprintf(mPopupDescription, kTeleporterTextLength, "ID_TELEPORTER_ELEVATOR_DOWN_CONFIRM_DESC");
            }
        }

        break;
    case FE::eSk8HUDTeleporterType_XGamesEntry:
        _snprintf(mPopupDescription, kTeleporterTextLength, "ID_TELEPORTER_XGAMES_ENTRY_CONFIRM_DESC");
        break;
    case FE::eSk8HUDTeleporterType_XGamesExit:
        _snprintf(mPopupDescription, kTeleporterTextLength, "ID_TELEPORTER_XGAMES_EXIT_CONFIRM_DESC");
        break;
    case FE::eSk8HUDTeleporterType_PlanBEntry:
        _snprintf(mPopupDescription, kTeleporterTextLength, "ID_TELEPORTER_PLANB_ENTRY_CONFIRM_DESC");
        break;
    case FE::eSk8HUDTeleporterType_PlanBExit:
        _snprintf(mPopupDescription, kTeleporterTextLength, "ID_TELEPORTER_PLANB_EXIT_CONFIRM_DESC");
        break;
    case FE::eSk8HUDTeleporterType_DannyWayTaxi:
        _snprintf(mPopupDescription, kTeleporterTextLength, "ID_TELEPORTER_DWAYTAXI_CONFIRM_DESC");
        break;
    default:
        _snprintf(mPopupDescription, kTeleporterTextLength, "#UNKNOWN TELEPORTER TYPE");
        break;
    }
}


// 0x838A79E8
const char *BackEndState_Teleporter::GetActionOverlayTitle()
{
    return mActionOverlayTitle;
}

// 0x838A79F8
const char *BackEndState_Teleporter::GetTitle()
{
    return mPopupTitle;
}

// 0x838A7A08
const char *BackEndState_Teleporter::GetDescription()
{
    return mPopupDescription;
}

} // namespace Sk8
