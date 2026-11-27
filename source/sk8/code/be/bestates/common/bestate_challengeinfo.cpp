// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ChallengeInfo: back end state of the challenge info screen.

#include "bestate_challengeinfo.h"

#include "be/bestates/bestate_manager.h"
#include "challenge/sk8challengesystem.h"
#include "generated/eventsys/messages/cmsghudcomplete.h"

namespace Sk8 {

// 0x8389FA38
void BackEndState_ChallengeInfo::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_ChallengeInfo, NULL);
}

// 0x8389FA78
void BackEndState_ChallengeInfo::OnLeave()
{
    CloseScreen(false);
}

// 0x8389FAB8
/**
  \brief Accept tells the challenge system the info screen is done (cMsgHUDComplete) and pops the state.
  \param ScreenId    Screen that received the input (unused).
  \param keycode     The Apt input (FE::eAptInput).
  \param controller  Controller port (unused).
  \return            false: the input is never consumed.
*/
bool BackEndState_ChallengeInfo::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptNext)
    {
        cMsgHUDComplete msg;
        SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get()
            .GetChallengeSys().GetBroadcaster().SendMsg(msg);

        StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Get();
        be.PopState();
    }

    return false;
}

} // namespace Sk8
