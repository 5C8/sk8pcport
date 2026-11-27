// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_JackedOverlay: back end state of the overlay shown when the skater is jacked.

#ifndef BE_BESTATES_COMMON_BESTATE_JACKEDOVERLAY_H
#define BE_BESTATES_COMMON_BESTATE_JACKEDOVERLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of the "jacked" overlay (eSk8FEScreenState_JackedOverlay): OnEnter takes 50 cash from the profile and
/// opens the overlay, accepting (input keycode 2) pops the state; SetJackedType says who jacked the skater.
class BackEndState_JackedOverlay : public BackEndState
{
public:
    /// Who jacked the skater: a granny, a jock or a security guard.
    enum eJackedType
    {
        eJackedType_Granny = 0,
        eJackedType_Jock = 1,
        eJackedType_SecurityGuard = 2,
        eJackedType_Total = 3,
        eJackedType_Unknown = 4,
    };

private:
    BackEndState_JackedOverlay::eJackedType mJackedType;

public:
    BackEndState_JackedOverlay();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnUpdate(unsigned int dT);

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    void SetJackedType(BackEndState_JackedOverlay::eJackedType type);
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_JACKEDOVERLAY_H
