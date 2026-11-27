// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ShopLounge: back-end state of the skate shop lounge.

#ifndef BE_BESTATES_SKATESHOP_BESTATE_SHOPLOUNGE_H
#define BE_BESTATES_SKATESHOP_BESTATE_SHOPLOUNGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "net/netinterfaces.h"

namespace Sk8 {

/// Back-end state of the skate shop lounge screen: keeps a presence handler for the character shown and plays an
/// animation; the exit confirmation popup (ExitConfirmCallback) teleports the player back to the shop's map
/// location (Flow::Teleport).
class BackEndState_ShopLounge : public BackEndState
{
    int mCharacterIndex;
    Net::Ptr<Net::IPresenceHandle> mPresenceHandler;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnIntroDone();

    void StopAnimation(bool bIgnore);

protected:
    virtual void ExitConfirm();

    static void ExitConfirmCallback(int popupId, int index, void *pObject);

private:
    void PlayAnimation();
};

} // namespace Sk8

#endif // BE_BESTATES_SKATESHOP_BESTATE_SHOPLOUNGE_H
