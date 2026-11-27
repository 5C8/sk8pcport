// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_SpotBible: back end state of the spot bible screen.

#include "bestate_spotbible.h"

#include "be/bestates/bestate_manager.h"
#include "be/map/be_spotbible.h"
#include "challenge/progressionmanager.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "generated/eventsys/messages/cmsgprogressactiondone.h"
#include "sim/sim.h"

namespace Sk8 {

#line 17

/// Initialises the spot bible back end and opens its front screen.
// 0x838D1798
void BackEndState_SpotBible::OnEnter()
{
    mActionDone = true;
    BE::SpotBibleBackend *pSbbe = (BE::SpotBibleBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_SPOTBIBLE);
    pSbbe->MyInit();
    OpenScreen(FE::eSk8FEScreenState_Spotbible_Front, NULL);
}

// 0x838D17F8
void BackEndState_SpotBible::OnLeave()
{
    CloseScreen(false);
}
/// Tells the progression the spot bible screen was seen (only when the state was left normally).
// 0x838D1838
void BackEndState_SpotBible::OnOutroDone()
{
    if (mActionDone)
    {
        cMsgProgressActionDone msgActionDone(cProgressionManager::eActionType_Screen);
        TheSimulation::Get().GetBroadcaster().SendMsg(msgActionDone);
    }
}

// 0x838D18A0
void BackEndState_SpotBible::OnLoaded()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.SetScreenState(mScreenId, 0);
}

// 0x838D18E0
bool BackEndState_SpotBible::ReceiveInput(int ScreenId, int keycode, int controller)
{
    StateManagerBackEnd &beState = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    // B goes back; the left trigger switches to the map screen. The input is never consumed.
    switch (keycode)
    {
    case FE::eAptInput_AptPrevious:
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_SPOTBIBLE_BACK);
            beState.PopState();
            mActionDone = true;
        }
        break;

    // Fetches the state manager again instead of using beState.
    case FE::eAptInput_AptLShift2:
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetState(FE::eSk8HUDState_MapScreenMain, -1);
        break;
    }












    return false;
}

} // namespace Sk8
