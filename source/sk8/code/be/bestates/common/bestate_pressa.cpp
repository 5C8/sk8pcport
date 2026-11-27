// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_PressA: the "press A" prompt of party play.

#include "bestate_pressa.h"

#include "be/be_players.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_basemission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "generated/eventsys/messages/cmsghudcomplete.h"

namespace Sk8 {

#line 6
// 0x838A73C0
BackEndState_PressA::BackEndState_PressA()
{
}

// 0x838A7400
void BackEndState_PressA::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_PartyPlayPressA, NULL);
}
// 0x838A7440
void BackEndState_PressA::OnLeave()
{
    CloseScreen(false);
}
// 0x838A7480
bool BackEndState_PressA::ReceiveInput(int ScreenId, int keycode, int controller)
{
    int index = BE::MissionBackEndManager::GetActiveMission()->GetActivePlayerIndex();
    // Only the active player's controller can confirm.
    BE::PlayersBackEnd *playerBackEnd = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));

    if (playerBackEnd->GetPlayerControllerIndex(index) == controller && keycode == FE::eAptInput_AptNext)
    {
        cMsgHUDComplete msg;
        SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
    }

    return false;
}

} // namespace Sk8
