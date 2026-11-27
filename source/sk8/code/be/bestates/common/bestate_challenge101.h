// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_Challenge101: back end state of the notifications of the tutorial challenge.

#ifndef BE_BESTATES_COMMON_BESTATE_CHALLENGE101_H
#define BE_BESTATES_COMMON_BESTATE_CHALLENGE101_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "command/commanddata.h"

namespace Sk8 {

/// Back end state of the progression notifications (eChallenge101: new personal best, trick, spot or challenge, film menu,
/// security guards, game complete): OnEnter plays the matching camera man speech, OnIntroDone (new challenge, film menu) shows
/// the mini map and sets the tricks back end ready to score, OnOutroDone sends cMsgProgressActionDone when the action was
/// done and shows the mini map.
class BackEndState_Challenge101 : public BackEndState
{
    eChallenge101 mChallenge101State;
    bool mActionDone;
    bool mMiniMapShown;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnIntroDone();

    virtual void OnOutroDone();

    virtual void OnLoaded();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_CHALLENGE101_H
