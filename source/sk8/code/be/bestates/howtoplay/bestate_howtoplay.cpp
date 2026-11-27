// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_HowToPlay: the How to Play menu; a selection opens its subscreen.

#include "bestate_howtoplay.h"

#include "bestate_howtoplay_subscreen.h"
#include "be/bestates/bestate_manager.h"

namespace Sk8 {

#line 9
// 0x838D4120
void BackEndState_HowToPlay::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_HowToPlayMenu, NULL);
}

// 0x838D4160
void BackEndState_HowToPlay::OnLeave()
{
    CloseScreen(true);
}

// 0x838D41A0
bool BackEndState_HowToPlay::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptPrevious)
    {
        XCORE_PRINT("FE", "How to Play pop");
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
    }

    return false;
}
/// Opens the subscreen of the selected How to Play entry.
// 0x838D4218
void BackEndState_HowToPlay::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    XCORE_PRINT("FE", "How to play select %d", index);
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

    BackEndState_HowToPlaySubscreen *beSubscreen = (BackEndState_HowToPlaySubscreen *)be.GetBackEndState(FE::eSk8HUDState_HowToPlaySubscreen);
    beSubscreen->SetSubscreenIndex(index);
    be.PushState(FE::eSk8HUDState_HowToPlaySubscreen);
}

} // namespace Sk8
