// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_EndChallengeOptions: back end state of the options shown when a challenge ends.

#ifndef BE_BESTATES_COMMON_BESTATE_ENDCHALLENGEOPTIONS_H
#define BE_BESTATES_COMMON_BESTATE_ENDCHALLENGEOPTIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {
namespace BE {

class BaseMissionBackEnd;

} // namespace BE

/// Back end state of the options at the end of a challenge (eSk8FEScreenState_EndChallengeOptions): remembers the active
/// mission, applies the chosen option (OnMenuSelect) and, through the confirmation popup (OnPopupSelect, result 1), sends
/// cMsgHUDRetry to the challenge system.
class BackEndState_EndChallengeOptions : public BackEndState
{
    BE::BaseMissionBackEnd *mCurrentActiveMission;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int screenid, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    static void OnPopupSelect(int popupId, int result, void *pObject);
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_ENDCHALLENGEOPTIONS_H
