// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_ShopCoffeeTable: back end state of the skate shop coffee table.

#ifndef BE_BESTATES_SKATESHOP_BESTATE_SHOPCOFFEETABLE_H
#define BE_BESTATES_SKATESHOP_BESTATE_SHOPCOFFEETABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of the coffee table screen of the skate shop (Street or Punk shop, picked by
/// FEBackEnd::GetSkateShopType in OnEnter, which asserts for any other shop): mMode (0 or 1, switched by input keycodes
/// 12 and 13) is the screen state that Refresh sets; accepting (keycode 2) pushes the sponsors state in mode 1 and, in
/// mode 0, the magazines state when the player has coverage in the shop's magazine; keycode 3 pops the state.
class BackEndState_ShopCoffeeTable : public BackEndState
{
    int mMode;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnLoaded();

private:
    virtual void Refresh();
};

} // namespace Sk8

#endif // BE_BESTATES_SKATESHOP_BESTATE_SHOPCOFFEETABLE_H
