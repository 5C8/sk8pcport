// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ShopClerk: back-end state of the skate shop clerk.

#ifndef BE_BESTATES_SKATESHOP_BESTATE_SHOPCLERK_H
#define BE_BESTATES_SKATESHOP_BESTATE_SHOPCLERK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"
#include "be/bestates/bestate.h"
#include "net/netinterfaces.h"

namespace Sk8 {

/// Back-end state of the skate shop clerk screen: sets the online presence while open (mPresenceHandler),
/// tells the player about pending sponsorships and confirms leaving the shop.
class BackEndState_ShopClerk : public BackEndState
{
    Net::Ptr<Net::IPresenceHandle> mPresenceHandler;

public:
    // 0x838EBA78
    BackEndState_ShopClerk()
    {
    }

    // 0x838EBB10
    virtual ~BackEndState_ShopClerk()
    {
    }

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnIntroDone();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    void StopAnimation();

protected:
    void ResetPresenceHandler();

    virtual void ExitConfirm();

    static void ExitConfirmCallback(int popupId, int index, void *pObject);

    static void ReturnFromUserNotification_SponsorAvailable(int popupid, int index, void *pObject);

private:
    void CheckForSponsorshipPending(BE::eFESkateShopTypes skateshop);

    bool IsSponsorshipPending(BE::eFESkateShopTypes skateshop) const;
};

} // namespace Sk8

#endif // BE_BESTATES_SKATESHOP_BESTATE_SHOPCLERK_H
