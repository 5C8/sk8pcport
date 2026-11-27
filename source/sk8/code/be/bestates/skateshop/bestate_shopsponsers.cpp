// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ShopSponsers: the sponsorship browser of the skate shop (board, shoe, truck and wheel
/// sponsors, their promo movies and signing a sponsor).

#include "bestate_shopsponsers.h"

#include "be/be_fe.h"
#include "be/be_stats.h"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgprogressdoboardsponsor.h"
#include "sim/sim.h"

#include <string.h>

namespace Sk8 {

// Board sponsors without a promo movie (OnMenuSelect, GetIsSponsorVideoUnlocked).
const int BackEndState_ShopSponsers::KREALINDEX = 5;
const int BackEndState_ShopSponsers::KENJOIINDEX = 9;

// Name, pro name and info string ids, Apt icon, unlockable name, sponsor name.
BackEndState_ShopSponsers::tSponsorItemInfo BackEndState_ShopSponsers::mBoardIconNames[10] = {
    { "ID_SPONSORSHIPBROWSER_PLANB", "ID_SPONSORSHIPBROWSER_PLANB_PRONAME", "ID_SPONSORSHIPBROWSER_PLANB_INFO", "mcIconBoardPlanB", "board_planb", "planb" },
    { "ID_SPONSORSHIPBROWSER_MYSTERY", "ID_SPONSORSHIPBROWSER_MYSTERY_PRONAME", "ID_SPONSORSHIPBROWSER_MYSTERY_INFO", "mcIconBoardMystery", "board_mystery", "mystery" },
    { "ID_SPONSORSHIPBROWSER_ZERO", "ID_SPONSORSHIPBROWSER_ZERO_PRONAME", "ID_SPONSORSHIPBROWSER_ZERO_INFO", "mcIconBoardZero", "board_zero", "zero" },
    { "ID_SPONSORSHIPBROWSER_BAKER", "ID_SPONSORSHIPBROWSER_BAKER_PRONAME", "ID_SPONSORSHIPBROWSER_BAKER_INFO", "mcIconBoardBaker", "board_baker", "baker" },
    { "ID_SPONSORSHIPBROWSER_FLIP", "ID_SPONSORSHIPBROWSER_FLIP_PRONAME", "ID_SPONSORSHIPBROWSER_FLIP_INFO", "mcIconBoardFlip", "board_flip", "flip" },
    { "ID_SPONSORSHIPBROWSER_REAL", "ID_SPONSORSHIPBROWSER_REAL_PRONAME", "ID_SPONSORSHIPBROWSER_REAL_INFO", "mcIconBoardReal", "board_real", "real" },
    { "ID_SPONSORSHIPBROWSER_ALIEN", "ID_SPONSORSHIPBROWSER_ALIEN_PRONAME", "ID_SPONSORSHIPBROWSER_ALIEN_INFO", "mcIconBoardAlien", "board_alien", "alien" },
    { "ID_SPONSORSHIPBROWSER_ALMOST", "ID_SPONSORSHIPBROWSER_ALMOST_PRONAME", "ID_SPONSORSHIPBROWSER_ALMOST_INFO", "mcIconBoardAlmost", "board_almost", "almost" },
    { "ID_SPONSORSHIPBROWSER_GIRL", "ID_SPONSORSHIPBROWSER_GIRL_PRONAME", "ID_SPONSORSHIPBROWSER_GIRL_INFO", "mcIconBoardGirl", "board_girl", "girl" },
    { "ID_SPONSORSHIPBROWSER_ENJOI", "ID_SPONSORSHIPBROWSER_ENJOI_PRONAME", "ID_SPONSORSHIPBROWSER_ENJOI_INFO", "mcIconBoardEnjoi", "board_enjoi", "enjoi" }
};
BackEndState_ShopSponsers::tSponsorItemInfo BackEndState_ShopSponsers::mShoeIconNames[14] = {
    { "ID_SPONSORSHIPBROWSER_OSIRIS", "ID_SPONSORSHIPBROWSER_OSIRIS_PRONAME", "ID_SPONSORSHIPBROWSER_OSIRIS_INFO", "mcIconShoeOsiris", "shoe", "osiris" },
    { "ID_SPONSORSHIPBROWSER_LAKAI", "ID_SPONSORSHIPBROWSER_LAKAI_PRONAME", "ID_SPONSORSHIPBROWSER_LAKAI_INFO", "mcIconShoelakai", "shoe", "lakai" },
    { "ID_SPONSORSHIPBROWSER_IPATH", "ID_SPONSORSHIPBROWSER_IPATH_PRONAME", "ID_SPONSORSHIPBROWSER_IPATH_INFO", "mcIconShoeIPath", "shoe", "ipath" },
    { "ID_SPONSORSHIPBROWSER_ADIDAS", "ID_SPONSORSHIPBROWSER_ADIDAS_PRONAME", "ID_SPONSORSHIPBROWSER_ADIDAS_INFO", "mcIconShoeAdidas", "shoe", "adidas" },
    { "ID_SPONSORSHIPBROWSER_NIKE", "ID_SPONSORSHIPBROWSER_NIKE_PRONAME", "ID_SPONSORSHIPBROWSER_NIKE_INFO", "mcIconShoeNike", "shoe", "nike" },
    { "ID_SPONSORSHIPBROWSER_FALLEN", "ID_SPONSORSHIPBROWSER_FALLEN_PRONAME", "ID_SPONSORSHIPBROWSER_FALLEN_INFO", "mcIconShoeFallen", "shoe", "fallen" },
    { "ID_SPONSORSHIPBROWSER_EMERICA", "ID_SPONSORSHIPBROWSER_EMERICA_PRONAME", "ID_SPONSORSHIPBROWSER_EMERICA_INFO", "mcIconShoeEmerica", "shoe", "emerica" },
    { "ID_SPONSORSHIPBROWSER_ES", "ID_SPONSORSHIPBROWSER_ES_PRONAME", "ID_SPONSORSHIPBROWSER_ES_INFO", "mcIconShoeEs", "Shoe", "es" },
    { "ID_SPONSORSHIPBROWSER_ETNIES", "ID_SPONSORSHIPBROWSER_ETNIES_PRONAME", "ID_SPONSORSHIPBROWSER_ETNIES_INFO", "mcIconShoeEtnies", "shoe", "etnies" },
    { "ID_SPONSORSHIPBROWSER_GLOBE", "ID_SPONSORSHIPBROWSER_GLOBE_PRONAME", "ID_SPONSORSHIPBROWSER_GLOBE_INFO", "mcIconShoeGlobe", "shoe", "globe" },
    { "ID_SPONSORSHIPBROWSER_CIRCA", "ID_SPONSORSHIPBROWSER_CIRCA_PRONAME", "ID_SPONSORSHIPBROWSER_CIRCA_INFO", "mcIconShoeCirca", "shoe", "circa" },
    { "ID_SPONSORSHIPBROWSER_DC", "ID_SPONSORSHIPBROWSER_DC_PRONAME", "ID_SPONSORSHIPBROWSER_DC_INFO", "mcIconShoeDC", "shoe", "dc" },
    { "ID_SPONSORSHIPBROWSER_SUPRA", "ID_SPONSORSHIPBROWSER_SUPRA_PRONAME", "ID_SPONSORSHIPBROWSER_SUPRA_INFO", "mcIconShoeSupra", "shoe", "supra" },
    { "ID_SPONSORSHIPBROWSER_DVS", "ID_SPONSORSHIPBROWSER_DVS_PRONAME", "ID_SPONSORSHIPBROWSER_DVS_INFO", "mcIconShoeDvs", "shoe", "dvs" }
};
BackEndState_ShopSponsers::tSponsorItemInfo BackEndState_ShopSponsers::mTruckIconNames[6] = {
    { "ID_SPONSORSHIPBROWSER_DESTRUCTO", "ID_SPONSORSHIPBROWSER_DESTRUCTO_PRONAME", "ID_SPONSORSHIPBROWSER_DESTRUCTO_INFO", "mcIconTruckDestructo", "truck", "destructo" },
    { "ID_SPONSORSHIPBROWSER_SILVER", "ID_SPONSORSHIPBROWSER_SILVER_PRONAME", "ID_SPONSORSHIPBROWSER_SILVER_INFO", "mcIconTruckSilver", "truck", "silver" },
    { "ID_SPONSORSHIPBROWSER_THUNDER", "ID_SPONSORSHIPBROWSER_THUNDER_PRONAME", "ID_SPONSORSHIPBROWSER_THUNDER_INFO", "mcIconTruckThunder", "truck", "thunder" },
    { "ID_SPONSORSHIPBROWSER_ROYAL", "ID_SPONSORSHIPBROWSER_ROYAL_PRONAME", "ID_SPONSORSHIPBROWSER_ROYAL_INFO", "mcIconTruckRoyal", "truck", "royal" },
    { "ID_SPONSORSHIPBROWSER_INDEPENDANT", "ID_SPONSORSHIPBROWSER_INDEPENDANT_PRONAME", "ID_SPONSORSHIPBROWSER_INDEPENDANT_INFO", "mcIconTruckIndependent", "truck", "independent" },
    { "ID_SPONSORSHIPBROWSER_VENTURE", "ID_SPONSORSHIPBROWSER_VENTURE_PRONAME", "ID_SPONSORSHIPBROWSER_VENTURE_INFO", "mcIconTruckVenture", "truck", "venture" }
};
BackEndState_ShopSponsers::tSponsorItemInfo BackEndState_ShopSponsers::mWheelIconNames[6] = {
    { "ID_SPONSORSHIPBROWSER_AUTOBAHN", "ID_SPONSORSHIPBROWSER_AUTOBAHN_PRONAME", "ID_SPONSORSHIPBROWSER_AUTOBAHN_INFO", "mcIconWheelAutobahn", "wheel", "autobahn" },
    { "ID_SPONSORSHIPBROWSER_MOMENTUM", "ID_SPONSORSHIPBROWSER_MOMENTUM_PRONAME", "ID_SPONSORSHIPBROWSER_MOMENTUM_INFO", "mcIconWheelMomentum", "wheel", "momentum" },
    { "ID_SPONSORSHIPBROWSER_GOLD", "ID_SPONSORSHIPBROWSER_GOLD_PRONAME", "ID_SPONSORSHIPBROWSER_GOLD_INFO", "mcIconWheelGold", "wheel", "gold" },
    { "ID_SPONSORSHIPBROWSER_SPITFIRE", "ID_SPONSORSHIPBROWSER_SPITFIRE_PRONAME", "ID_SPONSORSHIPBROWSER_SPITFIRE_INFO", "mcIconWheelSpitfire", "wheel", "spitfire" },
    { "ID_SPONSORSHIPBROWSER_HUBBA", "ID_SPONSORSHIPBROWSER_HUBBA_PRONAME", "ID_SPONSORSHIPBROWSER_HUBBA_INFO", "mcIconWheelHubba", "wheel", "hubba" },
    { "ID_SPONSORSHIPBROWSER_FILLMORE", "ID_SPONSORSHIPBROWSER_FILLMORE_PRONAME", "ID_SPONSORSHIPBROWSER_FILLMORE_INFO", "mcIconWheelFillmore", "wheel", "fillmore" }
};







// 0x838C7E40
BackEndState_ShopSponsers::BackEndState_ShopSponsers() : mSponsorTypePending(-1), mSponsorIndexPending(-1), mFrom101(false)
{
}

// 0x838C7EA0
void BackEndState_ShopSponsers::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_SkateShop_SponsorshipBrowser, NULL);
}

// 0x838C7EE0
void BackEndState_ShopSponsers::OnLeave()
{
    CloseScreen(false);
    mFrom101 = false;
}
/// Previous leaves the browser; the input is never consumed.
// 0x838C7F28
bool BackEndState_ShopSponsers::ReceiveInput(int ScreenId, int keycode, int controller)
{
    switch (keycode)
    {
    case FE::eAptInput_AptPrevious:
        {
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PopState();
        }
        break;
    }



    return false;
}

// 0x838C7F80
BackEndState_ShopSponsers::eShopSponsersState BackEndState_ShopSponsers::GetSponserState(int row, int index)
{
    eShopSponsersState state = eSHOPSPONSERS_LOCKED;
    BE::UnlockablesBackEnd *unlockBackEnd = (BE::UnlockablesBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES);
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    switch (row)
    {
    case BE::ProfileBackEnd::eSponsorType_Board:

        if (GetBoardCount() > index)
        {
            bool unlocked = unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, BE::UnlockablesBackEnd::GetStringHash("Board"));
            unlocked = unlocked && unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_BOARDACCESSORIES, BE::UnlockablesBackEnd::GetStringHash(mBoardIconNames[index].mUnlockName));
            const char *sponsor = profileBackEnd->GetSponsor(BE::ProfileBackEnd::eSponsorType_Board);

            XCORE_PRINT("FE", "Board index = %d, unloackName = %s, pickedName = %s\n", index, mBoardIconNames[index].mSponsorName, sponsor);

            if (unlocked)
            {
                // No board sponsor picked yet.
                if (sponsor[0] == '\0')
                {
                    state = eSHOPSPONSERS_NEW;
                }
                else
                {
                    state = eSHOPSPONSERS_UNLOCKED;
                }
            }
        }

        break;

    case BE::ProfileBackEnd::eSponsorType_Shoe:

        if (GetShoeCount() > index)
        {
            bool unlocked = unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, BE::UnlockablesBackEnd::GetStringHash("shoe"));
            const char *sponsor = profileBackEnd->GetSponsor(BE::ProfileBackEnd::eSponsorType_Shoe);
            if (unlocked)
            {

                if (sponsor[0] == '\0')
                    state = eSHOPSPONSERS_NEW;
                else
                    state = eSHOPSPONSERS_UNLOCKED;
            }
        }
        break;

    case BE::ProfileBackEnd::eSponsorType_Truck:

        if (GetTruckCount() > index)
        {
            bool unlocked = unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, BE::UnlockablesBackEnd::GetStringHash("truck"));
            const char *sponsor = profileBackEnd->GetSponsor(BE::ProfileBackEnd::eSponsorType_Truck);
            if (unlocked)
            {

                if (sponsor[0] == '\0')
                    state = eSHOPSPONSERS_NEW;
                else
                    state = eSHOPSPONSERS_UNLOCKED;
            }
        }
        break;

    case BE::ProfileBackEnd::eSponsorType_Wheel:

        if (GetWheelCount() > index)
        {
            bool unlocked = unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, BE::UnlockablesBackEnd::GetStringHash("wheel"));
            const char *sponsor = profileBackEnd->GetSponsor(BE::ProfileBackEnd::eSponsorType_Wheel);
            if (unlocked)
            {

                if (sponsor[0] == '\0')
                    state = eSHOPSPONSERS_NEW;
                else
                    state = eSHOPSPONSERS_UNLOCKED;
            }
        }
        break;
    }




    return state;
}

// 0x838C82A0
void BackEndState_ShopSponsers::OnMenuSelect(int sponserMovieRowID, int sponserMovieColID)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    FE::FEMoviePlayer::eMovieState moviePlayerState = fe.GetMoviePlayer().GetMovieState();

    BackEndState *movieplayer = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_MoviePlayerNoTransition);
    if (movieplayer->GetScreenState() != FE::eScreenState_None)
    {
        return;
    }

    else if (moviePlayerState == FE::FEMoviePlayer::eMovieState_None || moviePlayerState == FE::FEMoviePlayer::eMovieState_Done)
    {


        StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

        sBEStateInfo beInfo;
        if (sponserMovieRowID == BE::ProfileBackEnd::eSponsorType_Board)
        {
            switch (sponserMovieColID)
            {
            case 0:
                beInfo.mSubState = FE::eMovie_Sponsor_Board_PlanB;
                break;
            case 1:

                beInfo.mSubState = FE::eMovie_Sponsor_Board_Mystery;
                break;
            case 2:

                beInfo.mSubState = FE::eMovie_Sponsor_Board_Zero;
                break;
            case 3:

                beInfo.mSubState = FE::eMovie_Sponsor_Board_Baker;
                break;
            case 4:

                beInfo.mSubState = FE::eMovie_Sponsor_Board_Flip;
                break;
            case 6:

                beInfo.mSubState = FE::eMovie_Sponsor_Board_Alien;
                break;
            case 7:

                beInfo.mSubState = FE::eMovie_Sponsor_Board_Almost;
                break;
            case 8:

                beInfo.mSubState = FE::eMovie_Sponsor_Board_Girl;
                break;
            }
        }






        beInfo.mbKeepPrevious = true;
        be.PushState(FE::eSk8HUDState_MoviePlayerNoTransition, beInfo);
    }
}

// 0x838C8410
int BackEndState_ShopSponsers::GetBoardCount() const
{
    return sizeof(mBoardIconNames) / sizeof(mBoardIconNames[0]);
}

// 0x838C8420
int BackEndState_ShopSponsers::GetShoeCount() const
{
    return sizeof(mShoeIconNames) / sizeof(mShoeIconNames[0]);
}

// 0x838C8430
int BackEndState_ShopSponsers::GetTruckCount() const
{
    return sizeof(mTruckIconNames) / sizeof(mTruckIconNames[0]);
}

// 0x838C8440
int BackEndState_ShopSponsers::GetWheelCount() const
{
    return sizeof(mWheelIconNames) / sizeof(mWheelIconNames[0]);
}
/// Remembers the sponsor the confirmation popup asks about.
// 0x838C8450
void BackEndState_ShopSponsers::SetPendingSponsorship(int sponsorType, int sponsorIndex)
{
    mSponsorTypePending = sponsorType;
    mSponsorIndexPending = sponsorIndex;
}

/// Sponsor confirmation answer: on yes (index 1) the pending sponsorship is taken.
// 0x838C8478
void BackEndState_ShopSponsers::SponsorConfirmationPopupCallback(int popupId, int index, void *pObject)
{
    if (index == 1)
    {
        BackEndState_ShopSponsers *shopbestate = (BackEndState_ShopSponsers *)SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_SkateShopSponsers);
        shopbestate->AcceptSponsorship();
    }
}
/// Signs the pending sponsor: tells the progression, stores the sponsor in the profile, counts the
/// sponsorship stat once all four sponsor types are picked, and leaves the browser.
// 0x838C84C8
void BackEndState_ShopSponsers::AcceptSponsorship()
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    switch (mSponsorTypePending)
    {
    case BE::ProfileBackEnd::eSponsorType_Board:
        {

            cMsgProgressDoBoardSponsor msg(BE::ProfileBackEnd::eSponsorType_Board);
            TheSimulation::Get().GetBroadcaster().SendMsg(msg);
            profileBackEnd->SetSponsor(BE::ProfileBackEnd::eSponsorType_Board, mBoardIconNames[mSponsorIndexPending].mSponsorName);
            break;
        }
    case BE::ProfileBackEnd::eSponsorType_Shoe:
        {
            cMsgProgressDoBoardSponsor msg(BE::ProfileBackEnd::eSponsorType_Shoe);
            TheSimulation::Get().GetBroadcaster().SendMsg(msg);
            profileBackEnd->SetSponsor(BE::ProfileBackEnd::eSponsorType_Shoe, mShoeIconNames[mSponsorIndexPending].mSponsorName);
            break;
        }
    case BE::ProfileBackEnd::eSponsorType_Wheel:
        {
            cMsgProgressDoBoardSponsor msg(BE::ProfileBackEnd::eSponsorType_Wheel);
            TheSimulation::Get().GetBroadcaster().SendMsg(msg);
            profileBackEnd->SetSponsor(BE::ProfileBackEnd::eSponsorType_Wheel, mWheelIconNames[mSponsorIndexPending].mSponsorName);
            break;
        }
    case BE::ProfileBackEnd::eSponsorType_Truck:
        {
            cMsgProgressDoBoardSponsor msg(BE::ProfileBackEnd::eSponsorType_Truck);
            TheSimulation::Get().GetBroadcaster().SendMsg(msg);
            profileBackEnd->SetSponsor(BE::ProfileBackEnd::eSponsorType_Truck, mTruckIconNames[mSponsorIndexPending].mSponsorName);
            break;
        }
    }







    if (profileBackEnd->IsSponsorPicked(BE::ProfileBackEnd::eSponsorType_Board) && profileBackEnd->IsSponsorPicked(BE::ProfileBackEnd::eSponsorType_Shoe) && profileBackEnd->IsSponsorPicked(BE::ProfileBackEnd::eSponsorType_Truck) && profileBackEnd->IsSponsorPicked(BE::ProfileBackEnd::eSponsorType_Wheel))
    {

        BE::StatsBackEnd *statsBackEnd = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
        statsBackEnd->UpdateStats(BE::StatsBackEnd::eStatistic_UnlockSponsorship, 1.0f, false);
    }


    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    be.PopState();
}
// 0x838C8738
const char *BackEndState_ShopSponsers::GetSponsorStateText(int sponsorType, int sponsorIndex)
{
    eShopSponsersState state = GetSponserState(sponsorType, sponsorIndex);

    switch (state)
    {
    case eSHOPSPONSERS_LOCKED:
        return "ID_SPONSOR_LOCKED";

    case eSHOPSPONSERS_NEW:
        return "ID_SPONSOR_AVAILABLE";

    case eSHOPSPONSERS_UNLOCKED:
        {
            BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
            tSponsorItemInfo *pBrands = NULL;

            if (sponsorType == BE::ProfileBackEnd::eSponsorType_Board) pBrands = mBoardIconNames;
            else if (sponsorType == BE::ProfileBackEnd::eSponsorType_Shoe) pBrands = mShoeIconNames;
            else if (sponsorType == BE::ProfileBackEnd::eSponsorType_Truck) pBrands = mTruckIconNames;
            else if (sponsorType == BE::ProfileBackEnd::eSponsorType_Wheel) pBrands = mWheelIconNames;

            XCORE_PRINT("FE", "SponsorName in profile = %s, current sponsorName = %s\n", profileBackEnd->GetSponsor((BE::ProfileBackEnd::eSponsorType)sponsorType), pBrands[sponsorIndex].mSponsorName);

            if (pBrands != NULL)
            {

                if (strcmp(profileBackEnd->GetSponsor((BE::ProfileBackEnd::eSponsorType)sponsorType), pBrands[sponsorIndex].mSponsorName) == 0)
                    return "ID_SPONSOR_SIGNED";
                else
                    return "ID_SPONSOR_UNAVAILABLE";
            }

            // An unknown sponsor type.
            return "#MISSING";
        }
    }

    return "#MISSING";
}
/// Whether the promo movie of a board sponsor can be played (boards only; Real and Enjoi have none).
// 0x838C8900
bool BackEndState_ShopSponsers::GetIsSponsorVideoUnlocked(int sponsortype, int index)
{
    if (sponsortype != BE::ProfileBackEnd::eSponsorType_Board || index == KREALINDEX || index == KENJOIINDEX)
        return false;

    eShopSponsersState state = GetSponserState(BE::ProfileBackEnd::eSponsorType_Board, index);
    if (state == eSHOPSPONSERS_NEW || state == eSHOPSPONSERS_UNLOCKED)
    {
        return true;
    }
    return false;
}
// 0x838C8990
void BackEndState_ShopSponsers::OnGainFocus()
{
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    if (mFrom101)
    {
        be.ChangeFEMusicState(FE::eFEMusicState_InGame);
    }
    else
    {

        BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);

        switch (feBackEnd->GetSkateShopType())
        {
        case BE::eFESkateShopTypes_Street:
            be.ChangeFEMusicState(FE::eFEMusicState_SkateShopHero);
            break;

        case BE::eFESkateShopTypes_Punk:
            be.ChangeFEMusicState(FE::eFEMusicState_SkateShopAntiHero);
            break;

        case BE::eFESkateShopTypes_Adidas:

            be.ChangeFEMusicState(FE::eFEMusicState_SkateShopAdidas);
            break;

        default:


            be.ChangeFEMusicState(FE::eFEMusicState_InGame);
            break;
        }
    }
}

// 0x838C8A58
void BackEndState_ShopSponsers::CheatUnlock(int type, int index)
{


    BE::UnlockablesBackEnd *unlockBackEnd = (BE::UnlockablesBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES);

    if (type == BE::ProfileBackEnd::eSponsorType_Board)
    {
        XCORE_PRINT("FE", "Board to be unlocked is index = %d, sponsor name = %s\n", index, mBoardIconNames[index].mUnlockName);
        unlockBackEnd->Unlock(BE::UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, BE::UnlockablesBackEnd::GetStringHash("Board"));
        if (!unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_BOARDACCESSORIES, BE::UnlockablesBackEnd::GetStringHash(mBoardIconNames[index].mUnlockName)))
        {
            unlockBackEnd->Unlock(BE::UnlockablesBackEnd::eUNLOCK_BOARDACCESSORIES, BE::UnlockablesBackEnd::GetStringHash(mBoardIconNames[index].mUnlockName));
        }
    }
    else if (type == BE::ProfileBackEnd::eSponsorType_Shoe)
    {
        if (!unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, BE::UnlockablesBackEnd::GetStringHash("shoe")))
        {
            unlockBackEnd->Unlock(BE::UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, BE::UnlockablesBackEnd::GetStringHash("shoe"));
        }
    }
    else if (type == BE::ProfileBackEnd::eSponsorType_Truck)
    {
        if (!unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, BE::UnlockablesBackEnd::GetStringHash("truck")))
        {
            unlockBackEnd->Unlock(BE::UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, BE::UnlockablesBackEnd::GetStringHash("truck"));
        }
    }
    else if (type == BE::ProfileBackEnd::eSponsorType_Wheel)
    {
        if (!unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, BE::UnlockablesBackEnd::GetStringHash("wheel")))
        {
            unlockBackEnd->Unlock(BE::UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, BE::UnlockablesBackEnd::GetStringHash("wheel"));
        }
    }
}

} // namespace Sk8
