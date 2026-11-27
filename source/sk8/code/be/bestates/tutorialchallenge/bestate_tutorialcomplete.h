// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_TutorialComplete: back end state of the tutorial end screen.

#ifndef BE_BESTATES_TUTORIALCHALLENGE_BESTATE_TUTORIALCOMPLETE_H
#define BE_BESTATES_TUTORIALCHALLENGE_BESTATE_TUTORIALCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of the tutorial end screen (eSk8FEScreenState_TutorialEnd): OnMenuSelect stores the chosen item in
/// mSelectedIndex and pops the state; OnOutroDone then sends cMsgHUDYes or cMsgHUDNo to the challenge system by the win
/// state of the active mission and the chosen item (item 0 after a win, any item but 1 after a loss: cMsgHUDNo and a
/// switch to the free skate state).
class BackEndState_TutorialComplete : public BackEndState
{
    int mSelectedIndex;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    virtual void OnOutroDone();
};

} // namespace Sk8

#endif // BE_BESTATES_TUTORIALCHALLENGE_BESTATE_TUTORIALCOMPLETE_H
