// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_SignUpPoster: back end state of the sign up poster.

#ifndef BE_BESTATES_COMMON_BESTATE_SIGNUPPOSTER_H
#define BE_BESTATES_COMMON_BESTATE_SIGNUPPOSTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"
#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of the sign up poster (eSk8FEScreenState_SignUp_Poster): OnEnter resets the tutorial mission if it is the
/// active one and opens the poster; OnMenuSelect stores the sign up option of the active mission and pops the state.
class BackEndState_SignUpPoster : public BackEndState
{
    BE::eSk8BESignUpMissionOptions mSignUpSelection;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    virtual void OnOutroDone();
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_SIGNUPPOSTER_H
