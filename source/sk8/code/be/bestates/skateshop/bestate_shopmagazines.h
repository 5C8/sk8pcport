// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ShopMagazines: back end state of the skate shop magazine screen.

#ifndef BE_BESTATES_SKATESHOP_BESTATE_SHOPMAGAZINES_H
#define BE_BESTATES_SKATESHOP_BESTATE_SHOPMAGAZINES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_unlockables.h"
#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of the skate shop magazine screen (68 bytes): OnEnter opens the SkateShop_Magazine front end
/// screen, mMagazinesStatus holds the state of each magazine and GetMag(Small)CoverWidthHeight give the cover size
/// for a coverage type.
class BackEndState_ShopMagazines : public BackEndState
{
public:
    /// Whether a magazine is locked, new or unlocked.
    enum eShopMagsState
    {
        eSHOPMAGS_LOCKED = 0,
        eSHOPMAGS_NEW = 1,
        eSHOPMAGS_UNLOCKED = 2,
        eSHOPMAGS_UNDEFINED = 3,
    };

private:
    eastl::vector<enum BackEndState_ShopMagazines::eShopMagsState,eastl::allocator> mMagazinesStatus;

public:
    BackEndState_ShopMagazines();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnOutroDone();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    void OnMenuSelect(int sponserMovieRowID, int sponserMovieColID);

    BackEndState_ShopMagazines::eShopMagsState GetMagState(int index);

    void GetMagCoverWidthHeight(BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES type, float &width, float &height);

    void GetSmallMagCoverWidthHeight(BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES type, float &width, float &height);
};

} // namespace Sk8

#endif // BE_BESTATES_SKATESHOP_BESTATE_SHOPMAGAZINES_H
