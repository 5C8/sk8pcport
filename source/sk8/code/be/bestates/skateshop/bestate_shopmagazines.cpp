// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ShopMagazines: the magazine screen of the skate shop (magazine covers).

#include "bestate_shopmagazines.h"

#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"

namespace Sk8 {

#line 8
// 0x838C8C60
BackEndState_ShopMagazines::BackEndState_ShopMagazines()
{
    // One state per magazine.
    mMagazinesStatus.push_back(eSHOPMAGS_LOCKED);
    mMagazinesStatus.push_back(eSHOPMAGS_NEW);
    mMagazinesStatus.push_back(eSHOPMAGS_UNLOCKED);
}


// 0x838C8D08
void BackEndState_ShopMagazines::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_SkateShop_Magazine, NULL);
}

// 0x838C8D48
void BackEndState_ShopMagazines::OnLeave()
{
    CloseScreen(false);
}
// 0x838C8D88
void BackEndState_ShopMagazines::OnOutroDone()
{
    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();
}
/// Previous leaves the magazines; the input is never consumed.
// 0x838C8DC0
bool BackEndState_ShopMagazines::ReceiveInput(int ScreenId, int keycode, int controller)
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
/// The state of magazine index, eSHOPMAGS_UNDEFINED when there is no such magazine.
// 0x838C8E18
BackEndState_ShopMagazines::eShopMagsState BackEndState_ShopMagazines::GetMagState(int index)
{
    if (index >= 0 && index < (int)mMagazinesStatus.size())
    {

        return mMagazinesStatus[index];
    }
    else
        return eSHOPMAGS_UNDEFINED;
}

// 0x838C8E80
void BackEndState_ShopMagazines::OnMenuSelect(int sponserMovieRowID, int sponserMovieColID)
{
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

    sBEStateInfo beInfo;

    if (sponserMovieRowID == 0)
    {
        switch (sponserMovieColID)
        {
        case 0:
            beInfo.mSubState = FE::eMovie_Viral_Cole;
            break;
        case 1:
            beInfo.mSubState = FE::eMovie_Viral_Hsu;
            break;
        case 2:
            beInfo.mSubState = FE::eMovie_Viral_PJ;
            break;
        default:
            beInfo.mSubState = FE::eMovie_Viral_Dill;
            break;
        }
    }
    else if (sponserMovieRowID == 1)
    {
        switch (sponserMovieColID)
        {
        case 0:
            beInfo.mSubState = FE::eMovie_Viral_Cole;
            break;
        case 1:
            beInfo.mSubState = FE::eMovie_Viral_Hsu;
            break;
        case 2:
            beInfo.mSubState = FE::eMovie_Viral_PJ;
            break;
        default:
            beInfo.mSubState = FE::eMovie_Viral_Dill;
            break;
        }
    }
    else if (sponserMovieRowID == 2)
    {
        switch (sponserMovieColID)
        {
        case 0:
            beInfo.mSubState = FE::eMovie_Viral_Cole;
            break;
        case 1:
            beInfo.mSubState = FE::eMovie_Viral_Hsu;
            break;
        case 2:
            beInfo.mSubState = FE::eMovie_Viral_PJ;
            break;
        default:
            beInfo.mSubState = FE::eMovie_Viral_Dill;
            break;
        }
    }
    else if (sponserMovieRowID == 3)
    {
        switch (sponserMovieColID)
        {
        case 0:
            beInfo.mSubState = FE::eMovie_Viral_Cole;
            break;
        case 1:
            beInfo.mSubState = FE::eMovie_Viral_Hsu;
            break;
        case 2:
            beInfo.mSubState = FE::eMovie_Viral_PJ;
            break;
        default:
            beInfo.mSubState = FE::eMovie_Viral_Dill;
            break;
        }
    }
















    be.PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
}
// 0x838C90A0
void BackEndState_ShopMagazines::GetMagCoverWidthHeight(BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES type, float &width, float &height)
{
    switch (type)
    {
    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_PHOTOGRAFFITI:

        width = 155.0f;
        height = 211.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_SOMETHINGELSE:

        width = 292.0f;
        height = 160.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_TRASH:

        width = 292.0f;
        height = 160.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_FRINGE:

        width = 292.0f;
        height = 318.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_RUDESKATE:

        width = 292.0f;
        height = 318.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_CONTENTS:

        width = 456.0f;
        height = 374.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_MAINMAG:

        width = 292.0f;
        height = 318.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_PHOTOGRAFFITI:

        width = 155.0f;
        height = 211.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_SOMETHINGELSE:

        width = 292.0f;
        height = 160.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_TRASH:

        width = 292.0f;
        height = 160.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_FRINGE:

        width = 292.0f;
        height = 318.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_RUDESKATE:

        width = 292.0f;
        height = 318.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_CONTENTS:

        width = 456.0f;
        height = 374.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_MAINMAG:

        width = 292.0f;
        height = 318.0f;
        break;

    default:
        XCORE_ASSERT(xFAIL);
        break;
    }
}
// 0x838C93B8
void BackEndState_ShopMagazines::GetSmallMagCoverWidthHeight(BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES type, float &width, float &height)
{
    switch (type)
    {
    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_PHOTOGRAFFITI:

        width = 150.0f;
        height = 205.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_SOMETHINGELSE:

        width = 289.0f;
        height = 158.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_TRASH:

        width = 289.0f;
        height = 158.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_FRINGE:

        width = 289.0f;
        height = 317.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_RUDESKATE:

        width = 289.0f;
        height = 317.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_CONTENTS:

        width = 456.0f;
        height = 374.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_THRASHER_MAINMAG:

        width = 289.0f;
        height = 317.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_PHOTOGRAFFITI:

        width = 150.0f;
        height = 205.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_SOMETHINGELSE:

        width = 289.0f;
        height = 158.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_TRASH:

        width = 289.0f;
        height = 158.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_FRINGE:

        width = 289.0f;
        height = 317.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_RUDESKATE:

        width = 289.0f;
        height = 317.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_CONTENTS:

        width = 456.0f;
        height = 374.0f;
        break;

    case BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_MAINMAG:

        width = 289.0f;
        height = 317.0f;
        break;

    default:
        XCORE_ASSERT(xFAIL);
        break;
    }
    // The table holds twice the drawn size.
    height *= 0.5;
    width *= 0.5;
}

} // namespace Sk8
