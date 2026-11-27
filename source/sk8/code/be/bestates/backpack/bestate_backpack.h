// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_Backpack: back end state of the backpack overlay.

#ifndef BE_BESTATES_BACKPACK_BESTATE_BACKPACK_H
#define BE_BESTATES_BACKPACK_BESTATE_BACKPACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_common.h"
#include "be/bestates/bestate.h"
#include "command/commanddata.h"
#include "net/netinterfaces.h"

namespace Sk8 {

/// Back end state of the backpack overlay screen: OnEnter reads the game mode, opens the overlay (eSk8FEScreenState_BackpackOverlay)
/// and sets the network presence to "in backpack"; OnLoaded picks the screen state from the game mode; input keycode 3 pops
/// the state.
class BackEndState_Backpack : public BackEndState
{
    eBackPackMode mBackPackMode;
    Net::Ptr<Net::IPresenceHandle> mPresenceHandler;
    BE::CommonBackEnd::GameMode mGameMode;

public:
    BackEndState_Backpack();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnLoaded();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    virtual void OnMenuHilight(int menuId, int index, const char *pItemText);
};

} // namespace Sk8

#endif // BE_BESTATES_BACKPACK_BESTATE_BACKPACK_H
