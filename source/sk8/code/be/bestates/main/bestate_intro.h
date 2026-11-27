// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_Intro: back end state of the main menu intro.

#ifndef BE_BESTATES_MAIN_BESTATE_INTRO_H
#define BE_BESTATES_MAIN_BESTATE_INTRO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of the main menu intro (eSk8FEScreenState_MainMenuIntro): OnEnter opens the screen, OnLeave closes it and
/// OnIntroDone sets the HUD state to the main menu.
class BackEndState_Intro : public BackEndState
{
public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnIntroDone();
};

} // namespace Sk8

#endif // BE_BESTATES_MAIN_BESTATE_INTRO_H
