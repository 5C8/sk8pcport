// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ShopStore: back-end state of the skate shop store.

#ifndef BE_BESTATES_SKATESHOP_BESTATE_SHOPSTORE_H
#define BE_BESTATES_SKATESHOP_BESTATE_SHOPSTORE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "net/netinterfaces.h"

namespace Sk8 {

/// Back-end state of the skate shop store screen: keeps a presence handler; ReceiveInput can send
/// OpenCAC_FlowMessage, the exit confirmation popup (ExitConfirmCallback) teleports the player back to the
/// shop's map location (Flow::Teleport).
class BackEndState_ShopStore : public BackEndState
{
    Net::Ptr<Net::IPresenceHandle> mPresenceHandler;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnIntroDone();

    void StopAnimation();

protected:
    virtual void ExitConfirm();

    static void ExitConfirmCallback(int popupId, int index, void *pObject);
};

} // namespace Sk8

#endif // BE_BESTATES_SKATESHOP_BESTATE_SHOPSTORE_H
