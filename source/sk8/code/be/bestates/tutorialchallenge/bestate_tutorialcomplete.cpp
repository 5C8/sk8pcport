// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_TutorialComplete: the screen shown at the end of a tutorial.

#include "bestate_tutorialcomplete.h"

#include "be/bestates/bestate_manager.h"
#include "be/missions/be_basemission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "generated/eventsys/messages/cmsghudno.h"
#include "generated/eventsys/messages/cmsghudyes.h"

namespace Sk8 {

#line 8
// 0x838C08F0
void BackEndState_TutorialComplete::OnEnter()
{
    mSelectedIndex = -1;
    OpenScreen(FE::eSk8FEScreenState_TutorialEnd, NULL);
}

// 0x838C0940
void BackEndState_TutorialComplete::OnLeave()
{
    CloseScreen(false);
}

// 0x838C0980
void BackEndState_TutorialComplete::OnOutroDone()
{
    if (BE::MissionBackEndManager::GetActiveMission()->GetWinState())
    {
        // Won: item 0 leaves to free skate, any other item answers yes.
        if (mSelectedIndex == 0)
        {
            cMsgHUDNo msg;
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, -1);
        }

        else
        {
            cMsgHUDYes msg;
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        }
    }



    else if (mSelectedIndex == 1)
    {
        cMsgHUDYes msg;
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
    }

    else
    {
        // Lost: item 1 answered yes (retry), any other item leaves to free skate.
        cMsgHUDNo msg;
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, -1);
    }
}
// 0x838C0AB8
void BackEndState_TutorialComplete::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    mSelectedIndex = index;

    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
}

} // namespace Sk8
