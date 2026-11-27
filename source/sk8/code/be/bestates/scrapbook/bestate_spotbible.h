// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_SpotBible: back end state of the spot bible.

#ifndef BE_BESTATES_SCRAPBOOK_BESTATE_SPOTBIBLE_H
#define BE_BESTATES_SCRAPBOOK_BESTATE_SPOTBIBLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of the spot bible (eSk8FEScreenState_Spotbible_Front): OnEnter initialises the spot bible back end
/// and opens the screen, OnLoaded sets screen state 0; input keycode 3 plays FE_SOUND_SPOTBIBLE_BACK, pops the state
/// and sets mActionDone, keycode 10 switches to eSk8HUDState_MapScreenMain; OnOutroDone sends cMsgProgressActionDone(2)
/// when mActionDone is set.
class BackEndState_SpotBible : public BackEndState
{
    bool mActionDone;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnOutroDone();

    virtual void OnLoaded();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);
};

} // namespace Sk8

#endif // BE_BESTATES_SCRAPBOOK_BESTATE_SPOTBIBLE_H
