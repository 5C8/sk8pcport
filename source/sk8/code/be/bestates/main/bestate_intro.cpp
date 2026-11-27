// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Intro: the main menu intro; when it is done the main menu follows.

#include "bestate_intro.h"

#include "be/bestates/bestate_manager.h"

namespace Sk8 {

// 0x838B1628
void BackEndState_Intro::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_MainMenuIntro, NULL);
}

// 0x838B1668
void BackEndState_Intro::OnLeave()
{
    CloseScreen(false);
}

/// Goes on to the main menu.
// 0x838B16A8
void BackEndState_Intro::OnIntroDone()
{
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    be.SetState(FE::eSk8HUDState_MainMenu, -1);
}

} // namespace Sk8
