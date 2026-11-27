// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_TOS: back-end state of the online terms of service screen.

#ifndef BE_BESTATES_ONLINE_BESTATE_TOS_H
#define BE_BESTATES_ONLINE_BESTATE_TOS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {
namespace FE {

class TOSManager;

} // namespace FE

/// Back-end state that shows the online terms of service (through an FE::TOSManager) and, when
/// needed, the sign-in prompt popup.
class BackEndState_TOS : public BackEndState
{
    FE::TOSManager *mTOSman;

public:
    BackEndState_TOS();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual void OnEnter();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    bool GetTOSClosed();

    void SetTOSClosed();

    FE::TOSManager *GetTOSMan()
    {
        return mTOSman;
    }

    void Open(const char *headerString, const char *tos);

    void ShowSignInPromptPopup();

private:
    static void SignInPromptCallback(int popupId, int buttonIndex, void *pObject);
};

} // namespace Sk8

#endif // BE_BESTATES_ONLINE_BESTATE_TOS_H
