// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ShopSponsers: back-end state of the skate shop's sponsorship browser.

#ifndef BE_BESTATES_SKATESHOP_BESTATE_SHOPSPONSERS_H
#define BE_BESTATES_SKATESHOP_BESTATE_SHOPSPONSERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the sponsorship browser (eSk8FEScreenState_SkateShop_SponsorshipBrowser): lists the
/// board, shoe, truck and wheel sponsors from the static tSponsorItemInfo tables with their locked/new/
/// unlocked state, and accepting one asks for confirmation before the sponsorship is taken.
class BackEndState_ShopSponsers : public BackEndState
{
public:
    /// Unlock state of one sponsor.
    enum eShopSponsersState
    {
        eSHOPSPONSERS_LOCKED = 0,
        eSHOPSPONSERS_NEW = 1,
        eSHOPSPONSERS_UNLOCKED = 2,
        eSHOPSPONSERS_UNDEFINED = 3,
    };

    /// One sponsor of the browser (24 bytes): its localisation string ids, Apt icon name, unlockable
    /// name and sponsor name.
    struct tSponsorItemInfo
    {
        const char *mName;
        const char *mProName;
        const char *mInfoName;
        const char *mIconName;
        const char *mUnlockName;
        const char *mSponsorName;
    };

    static const int KREALINDEX;
    static const int KENJOIINDEX;
private:
    int mSponsorTypePending;
    int mSponsorIndexPending;
    bool mFrom101;
    static BackEndState_ShopSponsers::tSponsorItemInfo mBoardIconNames[];
    static BackEndState_ShopSponsers::tSponsorItemInfo mShoeIconNames[];
    static BackEndState_ShopSponsers::tSponsorItemInfo mTruckIconNames[];
    static BackEndState_ShopSponsers::tSponsorItemInfo mWheelIconNames[];

public:
    BackEndState_ShopSponsers();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnGainFocus();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    void OnMenuSelect(int sponserMovieRowID, int sponserMovieColID);

    int GetBoardCount() const;

    const char *GetBoardName(int index) const
    {
        return BackEndState_ShopSponsers::mBoardIconNames[index].mName;
    }

    const char *GetBoardProName(int index) const
    {
        return BackEndState_ShopSponsers::mBoardIconNames[index].mProName;
    }

    const char *GetBoardInfoName(int index) const
    {
        return BackEndState_ShopSponsers::mBoardIconNames[index].mInfoName;
    }

    const char *GetBoardIconName(int index) const
    {
        return BackEndState_ShopSponsers::mBoardIconNames[index].mIconName;
    }

    int GetShoeCount() const;

    const char *GetShoeName(int index) const
    {
        return BackEndState_ShopSponsers::mShoeIconNames[index].mName;
    }

    const char *GetShoeProName(int index) const
    {
        return BackEndState_ShopSponsers::mShoeIconNames[index].mProName;
    }

    const char *GetShoeInfoName(int index) const
    {
        return BackEndState_ShopSponsers::mShoeIconNames[index].mInfoName;
    }

    const char *GetShoeIconName(int index) const
    {
        return BackEndState_ShopSponsers::mShoeIconNames[index].mIconName;
    }

    int GetTruckCount() const;

    const char *GetTruckName(int index) const
    {
        return BackEndState_ShopSponsers::mTruckIconNames[index].mName;
    }

    const char *GetTruckProName(int index) const
    {
        return BackEndState_ShopSponsers::mTruckIconNames[index].mProName;
    }

    const char *GetTruckInfoName(int index) const
    {
        return BackEndState_ShopSponsers::mTruckIconNames[index].mInfoName;
    }

    const char *GetTruckIconName(int index) const
    {
        return BackEndState_ShopSponsers::mTruckIconNames[index].mIconName;
    }

    int GetWheelCount() const;

    const char *GetWheelName(int index) const
    {
        return BackEndState_ShopSponsers::mWheelIconNames[index].mName;
    }

    const char *GetWheelProName(int index) const
    {
        return BackEndState_ShopSponsers::mWheelIconNames[index].mProName;
    }

    const char *GetWheelInfoName(int index) const
    {
        return BackEndState_ShopSponsers::mWheelIconNames[index].mInfoName;
    }

    const char *GetWheelIconName(int index) const
    {
        return BackEndState_ShopSponsers::mWheelIconNames[index].mIconName;
    }

    const char *GetSponsorStateText(int sponsorType, int sponsorIndex);

    BackEndState_ShopSponsers::eShopSponsersState GetSponserState(int row, int index);

    void SetPendingSponsorship(int sponsorType, int sponsorIndex);

    void AcceptSponsorship();

    static void SponsorConfirmationPopupCallback(int popupId, int index, void *pObject);

    void CheatUnlock(int type, int index);

    void SetFrom101(bool from101)
    {
        mFrom101 = from101;
    }

    bool GetIsSponsorVideoUnlocked(int sponsortype, int index);
};

} // namespace Sk8

#endif // BE_BESTATES_SKATESHOP_BESTATE_SHOPSPONSERS_H
