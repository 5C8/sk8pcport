// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BackEndState_CaC: back-end state of Create-a-Character (menus, item ring, palettes, morphs, board tuning, saving).
#include "bestate_cac.h"

#include "cacbeardselectorinfo.h"
#include "cacbrandselectorinfo.h"
#include "cachairselectorinfo.h"
#include "be/be_fe.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/cac/cacpricetag.h"
#include "fe/cac/cacmanager.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "generated/eventsys/messages/cmsgsetmanualcamstate.h"
#include "generated/eventsys/messages/cmsgsetrendermode.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "net/NetUtil.h"
#include "presentation/presentation.h"
#include "rw/math/vpu/detail/xbox2/scalar_operation_platform_inline.h"

#include <math.h>

static const float kPhysicsClampMinimum = 0.0f;
static const float kPhysicsClampMaximum = 1.0f;
namespace Sk8 {
using namespace FE;

static cVarFloatRef kPhysicsTuneStepValue("FE_CAC", "kPhysicsTuneStepValue", "Physics tuning step value", 0.1f, 0.01f, 0.5, NULL);
static cVarFloatRef kRotatationsPerSec("FE_CAC", "kRotatationsPerSec", "Character Rotatations Per Second Rate", 1.0, 0.02f, 2.0, NULL);

/// Hair and beard colours the hair attributes can hold (the facial hair palette has as many).
enum { kCaCHairColourCount = 4 };
/// Columns of the skin colour palette (two rows).
enum { kCaCSkinPaletteColumns = 4 };
/// Button index of "yes" in the CaC commit popups.
enum { kCaCPopupButton_Yes = 1 };
/// Frames per second the stick deltas are scaled by (OnUpdate runs once per 60 Hz frame).
#define CAC_FRAMES_PER_SECOND 60.0f
/// Stick deflection below which a morph axis is left alone.
#define CAC_MORPH_STICK_DEADZONE 0.01f

const int BackEndState_CaC::mNumPaletteItems[3] = { 4, 4, 8 };
const FE::eCaCState BackEndState_CaC::mPaletteVisibleStates[3] = { FE::eCaCState_HeadDetailed_FaceHair, FE::eCaCState_HeadDetailed_HeadHair, FE::eCaCState_BodyDetailed_Colour };
const BackEndState_CaC::tButtonLegend BackEndState_CaC::mButtonLegend[22] = {
    { FE::eCaCState_None, 0, 0, 0, 0, 0, 0, 0, 0 },
    { FE::eCaCState_MenuCategory, 0x94f9de03u, 0, 0xbf1fd813u, 0x3f5ff384u, 0, 0, 0, 0xb2653f40u },
    { FE::eCaCState_MenuSubcategory, 0x94f9de03u, 0, 0xbf1fd813u, 0x3f5ff384u, 0, 0, 0, 0xb2653f40u },
    { FE::eCaCState_BodyDetailed_Shape, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0, 0, 0 },
    { FE::eCaCState_BodyDetailed_Colour, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0, 0, 0 },
    { FE::eCaCState_HeadDetailed_Shape, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0, 0, 0 },
    { FE::eCaCState_HeadDetailed_EyesBrows, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0, 0, 0 },
    { FE::eCaCState_HeadDetailed_CheekNose, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0, 0, 0 },
    { FE::eCaCState_HeadDetailed_LipsChin, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0, 0, 0 },
    { FE::eCaCState_HeadDetailed_HeadHair, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0x6e6cd22bu, 0, 0 },
    { FE::eCaCState_HeadDetailed_FaceHair, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0x6e6cd22bu, 0, 0 },
    { FE::eCaCState_OutfitDetailed_Bottom, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0x6e6cd22bu, 0, 0 },
    { FE::eCaCState_OutfitDetailed_TopOutside, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0xba8bc637u, 0x6e6cd22bu, 0, 0 },
    { FE::eCaCState_OutfitDetailed_Hat, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0xba8bc637u, 0x6e6cd22bu, 0, 0 },
    { FE::eCaCState_OutfitDetailed_Shoes, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0x6e6cd22bu, 0, 0 },
    { FE::eCaCState_AccessoryDetailed_Belt, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0xba8bc637u, 0x6e6cd22bu, 0, 0 },
    { FE::eCaCState_AccessoryDetailed_Glass, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0xba8bc637u, 0x6e6cd22bu, 0, 0 },
    { FE::eCaCState_AccessoryDetailed_Wrist, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0xba8bc637u, 0x6e6cd22bu, 0, 0 },
    { FE::eCaCState_BoardDetailed_Deck, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0x6e6cd22bu, 0, 0 },
    { FE::eCaCState_BoardDetailed_Truck, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0x6e6cd22bu, 0, 0 },
    { FE::eCaCState_BoardDetailed_Wheel, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0x6e6cd22bu, 0, 0 },
    { FE::eCaCState_BoardDetailed_Tune, 0, 0, 0xbf1fd813u, 0x9985fc79u, 0, 0, 0, 0 }
};








// 0x838A9EA8
BackEndState_CaC::BackEndState_CaC()
    : mCurrentPhysicsTunable(0),
      mSelectingColour(eCACColourPaletteItem_MAX),
      mCurrentColourChoice(0),
      mMorphSettings(),
      mUserAcceptStatus(eUserAcceptStatus_None),
      mInputStatus(eInputStatus_AllowInput),
      mPresenceHandler(NULL),
      mCACManager(NULL),
      mRingStatus(eCACRingStatus_Hiding),
      mPartPreview(false),
      mMorphingEnabled(false),
      mPriceTag(NULL),
      mRingBrand(0),
      mHairSelector(NULL),
      mBeardSelector(NULL),
      mBrandSelector(NULL),
      mSavingStatus(eCACSavingStatus_None)
{
    mPriceTag = new (kMemCategory_CAC, "BEState_CAC::PriceTagInfo", EA::Allocator::MEM_PERM) BE::CACPricetag();
    mHairSelector = new (kMemCategory_CAC, "BEState_CAC::HairInfo", EA::Allocator::MEM_PERM) CACHairSelectorInfo();
    mBeardSelector = new (kMemCategory_CAC, "BEState_CAC::BeardInfo", EA::Allocator::MEM_PERM) CACBeardSelectorInfo();
    mBrandSelector = new (kMemCategory_CAC, "BEState_CAC::BrandInfo", EA::Allocator::MEM_PERM) CACBrandSelectorInfo();

    mMorphSettings.Init();
    ResetMemory();
}
// 0x838AA118
BackEndState_CaC::~BackEndState_CaC()
{
    if (mPriceTag != NULL)
    {
        delete mPriceTag; mPriceTag = NULL;
    }
    if (mHairSelector != NULL)
    {
        delete mHairSelector; mHairSelector = NULL;
    }
    if (mBeardSelector != NULL)
    {
        delete mBeardSelector; mBeardSelector = NULL;
    }
    if (mBrandSelector != NULL)
    {
        delete mBrandSelector; mBrandSelector = NULL;
    }
}
// 0x838AA2C8
void BackEndState_CaC::ResetMemory()
{
    mSavingStatus = eCACSavingStatus_None;
    mPriceTag->Default();
    mHairSelector->Default();
    mBeardSelector->Default();
    mBrandSelector->Default();

    mRingBrand = 0;

    for (int i = 0; i < eCaCCategory_MAX; ++i)
    {
        mStateMemory[i] = eCaCState_None;
    }

    BE::CACBackEnd *cacbe = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);

    for (int physSlot = BE::ePhysicsSetting_TruckTightness; physSlot < BE::ePhysicsSetting_MAX; ++physSlot)
    {
        mPhysicsTunables[physSlot] = cacbe->GetPhysics(static_cast<BE::ePhysicsSettings>(physSlot), BE::PLAYER1);
    }
    mCurrentPhysicsTunable = BE::ePhysicsSetting_TruckTightness;
    mSelectingColour = eCACColourPaletteItem_MAX;
    mUserAcceptStatus = eUserAcceptStatus_None;
    mMorphSettings.RefreshData();

    for (int morph = BE::MZONE_NONE; morph < BE::TOTAL_MORPH_ZONES; ++morph)
    {
        mMorphValues[morph] = cacbe->GetMorphZone(static_cast<BE::MORPH_ZONES>(morph), BE::PLAYER1);
    }
    mRingStatus = eCACRingStatus_Hiding;
    mPartPreview = false;
    mMorphingEnabled = false;
    EnableInput();
}





/// Opens the CaC screen in full-screen FE render mode, starts on the body shape subcategory and sets
/// the network presence.
// 0x838AA468
void BackEndState_CaC::OnEnter()
{
    // Let the data system submit again (CaC changes the skater's data).

    if (Presentation::Get() != NULL)
    {
        Presentation::Get()->GetDataSys().AllowSubmissions();
    }

    mCACManager = &SingletonHolder<CaCManager, DynamicMemorySingletonTypeTraits<CaCManager> >::Get();
    ResetMemory();

    cMsgSetRenderMode msgRenderMode(Render::eRenderModeFullScreenFE);
    msgRenderMode.SetRenderMode(Render::eRenderModeFullScreenFE);
    Presentation::Get()->GetBroadcaster().SendMsg(msgRenderMode);


    OpenScreen(eSk8FEScreenState_CaCBase, NULL);

    SetPendingState(eCaCState_BodyDetailed_Shape);

    mPresenceHandler = Net::PushPresence("bestate_cac");
    if (mPresenceHandler)
    {
        mPresenceHandler->SetPresence(Net::NP_CAC);
    }


}
// 0x838AA5A8
void BackEndState_CaC::OnLeave()
{
    FrontEndManager &fe = SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> >::Get();
    fe.EnableRenderBackground(true);

    cMsgSetRenderMode msgRenderMode(Render::eRenderMode3DScene);
    msgRenderMode.SetRenderMode(Render::eRenderMode3DScene);
    Presentation::Get()->GetBroadcaster().SendMsg(msgRenderMode);

    CloseScreen(false);

    mPresenceHandler = NULL;
}
// 0x838AA658
void BackEndState_CaC::OnLoaded()
{
    mCACManager->SetCaCScreenID(mScreenId);
    mCACManager->SendState();

    FrontEndManager &fe = SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> >::Get();
    fe.EnableRenderBackground(false);

}
// 0x838AA6B0
void BackEndState_CaC::OnUpdate(unsigned int dT)
{
    switch (mRingStatus)
    {
    case eCACRingStatus_Loading:
        // Show the item ring once its parts have loaded.
        if (mCACManager->IsRingLoaded(mRingBrand))
        {
            mRingStatus = eCACRingStatus_Showing;
            BE::_CACPartID partid = mCACManager->GetCurrentRingItem();
            mPriceTag->Set(partid, BE::PLAYER1);
            EnableInput();
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
    }





    if (mInputStatus == eInputStatus_AllowInput)
    {
        // The skater rotates with the right stick; the left stick drives the morph axes.
        int port = SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> >::Get().GetControllerManager().GetActivePlayerPort();

        if (port < 0)
        {
            port = 0;
        }

        Input::InputSK8 *pInput = SK8App->GetSimInput(port);

        float mRStickX = pInput->getManualRStickXValue();
        float mLStickX = pInput->getManualLStickXValue();
        float mLStickY = pInput->getManualLStickYValue();

        // kRotatationsPerSec turns per second at full deflection, scaled to one frame.
        RotateCharacter(mRStickX * (2.0f * kRotatationsPerSec / CAC_FRAMES_PER_SECOND));


        if (mMorphingEnabled)
        {
            eCaCState curstate = mCACManager->GetCurrentState();
            if (fabs(mLStickX) >= CAC_MORPH_STICK_DEADZONE)
            {
                UpdateMorph(eCaCMorphAxis_LeftX, curstate, mLStickX / CAC_FRAMES_PER_SECOND);
            }
            if (fabs(mLStickY) >= CAC_MORPH_STICK_DEADZONE)
            {
                UpdateMorph(eCaCMorphAxis_LeftY, curstate, mLStickY / CAC_FRAMES_PER_SECOND);
            }
        }
    }

    if (mSavingStatus != eCACSavingStatus_None)
    {
        if (mCACManager->IsActiveCharacterReadyForSave())
        {
            FrontEndManager &fe = SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> >::Get();
            switch (mSavingStatus)
            {
            case eCACSavingStatus_NoMemcardSave:
                // The first CaC (new profile) has nothing to back out to: leave without asking.
                if (mCACManager->GetSkateshop() == BE::eCACSkateShopTypes_InitialCAC)
                {
                    SetAcceptStatus(eUserAcceptStatus_BackOutOfCAC);
                }
                else
                {
                    fe.OpenPopup(eSk8FEPopup_CACCommitChangesNoSave, this, NoCommitConfirmationCallback);
                }

                break;
            case eCACSavingStatus_ConfirmNoMemcardSave:
                fe.OpenPopup(eSk8FEPopup_CACCommitChangesNoSave, this, NoCommitConfirmationCallback);
                break;
            case eCACSavingStatus_MemcardSave:
                fe.OpenPopup(eSk8FEPopup_CACCommitChanges, this, CommitConfirmationCallback);
                break;
            default:
                XCORE_ASSERT_MSG(false, "Unkown saving state in BESTATE_CAC %d.", mSavingStatus);
                EnableInput();
            }

            mSavingStatus = eCACSavingStatus_None;
        }
    }
}
// 0x838AA9E0
void BackEndState_CaC::SetState(int state)
{
    // Enters a CaC state (the menus go to the body shape subcategory with the category menu up) and
    // picks the FE music for where CaC was opened from.
    XCORE_ASSERT(static_cast<int>(eCaCState_None) < state);
    XCORE_ASSERT(static_cast<int>(eCaCState_MAX) > state);




    int menu = eCaCState_MenuSubcategory;
    if (state <= eCaCState_MenuSubcategory)
    {
        state = eCaCState_BodyDetailed_Shape;
        menu = eCaCState_MenuCategory;
    }
    SetPendingState(static_cast<eCaCState>(state));
    mStateMemory[GetPendingCategory()] = GetPendingState();
    SetScreenState(menu);


    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    if (profileBackEnd->IsNewProfile())

        TheBackEndStateManager::Instance().ChangeFEMusicState(eFEMusicState_CAC);

    else if (menu > eCaCState_MenuCategory)
    {
        // Opened on a subcategory: from the backpack.
        TheBackEndStateManager::Instance().ChangeFEMusicState(eFEMusicState_Backpack);

    }
    else
    {
        BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
        switch (feBackEnd->GetSkateShopType())
        {
        case BE::eFESkateShopTypes_Street:

            TheBackEndStateManager::Instance().ChangeFEMusicState(eFEMusicState_SkateShopHero);
            break;
        case BE::eFESkateShopTypes_Punk:


            TheBackEndStateManager::Instance().ChangeFEMusicState(eFEMusicState_SkateShopAntiHero);
            break;
        case BE::eFESkateShopTypes_Adidas:


            TheBackEndStateManager::Instance().ChangeFEMusicState(eFEMusicState_SkateShopAdidas);
            break;
        }
    }




}

/// Shows a CaC state on the screen and sets up its elements.
// 0x838AAB80
void BackEndState_CaC::SetScreenState(int givenState)
{


    XCORE_ASSERT(static_cast<int>(eCaCState_None) < givenState);
    XCORE_ASSERT(static_cast<int>(eCaCState_MAX) > givenState);

    eCaCState state = static_cast<eCaCState>(givenState);

    if (state > eCaCState_None && state < eCaCState_MAX)
    {
        mCACManager->SetCurrentState(state);
        mCACManager->SendState();
        InitScreenElementsForState(state);
    }
}
// 0x838AAC40
void BackEndState_CaC::InitScreenElementsForState(eCaCState state)
{
    switch (state)
    {
    case eCaCState_MenuCategory:
    case eCaCState_MenuSubcategory:
        break;
    case eCaCState_BodyDetailed_Shape:
    case eCaCState_HeadDetailed_Shape:
    case eCaCState_HeadDetailed_EyesBrows:
    case eCaCState_HeadDetailed_CheekNose:
    case eCaCState_HeadDetailed_LipsChin:
        mMorphingEnabled = MorphingEnabled(state);
        if (mMorphingEnabled)
        {
            mMorphSettings.RefreshData();
        }
        break;
    case eCaCState_BoardDetailed_Tune:
        break;

    case eCaCState_AccessoryDetailed_Belt:
        // A belt needs pants with belt loops.



        if (mCACManager->IsPlayerWearingPantsThatSupportBelt())
        {
            if (mCACManager->GetAvailableItemsCount(state, mCACManager->GetSkateshop()) > 0)
            {
                ShowRing(0);
            }
            else
            {
                HandleNoItems();
            }
        }
        else
        {
            HandleBeltNotSupported();
        }

        break;

    case eCaCState_OutfitDetailed_Bottom:
    case eCaCState_AccessoryDetailed_Glass:
    case eCaCState_AccessoryDetailed_Wrist:
        if (mCACManager->GetAvailableItemsCount(state, mCACManager->GetSkateshop()) > 0)
        {
            ShowRing(0);
        }
        else
        {
            HandleNoItems();
        }

        break;

    case eCaCState_OutfitDetailed_Hat:
    case eCaCState_OutfitDetailed_TopOutside:
    case eCaCState_OutfitDetailed_Shoes:
    case eCaCState_BoardDetailed_Deck:
    case eCaCState_BoardDetailed_Truck:
    case eCaCState_BoardDetailed_Wheel:
        // Branded parts: pick a brand first.

        mBrandSelector->Init(mCACManager->GetPartSlotForState(state), mCACManager->GetSkateshop(), mCACManager->GetActivePlayer());
        if (mBrandSelector->Count() != 0)
        {
            mBrandSelector->SetStatus(CACBrandSelectorInfo::eStatus_Active);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        else
        {
            HandleNoItems();
        }
        break;
    case eCaCState_HeadDetailed_FaceHair:
        if (!mBeardSelector->IsValid())
        {
            BE::eCACBeard beardStyle;
            int beardColour;

            mCACManager->GetCurrentBeardAttributes(beardStyle, beardColour);
            mBeardSelector->SetStyle(beardStyle);
            if (beardStyle == BE::eCACBeard_None) // no beard: take the head hair's colour
            {
                BE::eCACHeadHair unused;
                mCACManager->GetCurrentHairAttributes(unused, beardColour);

                if (beardColour < 0 || beardColour >= kCaCHairColourCount)
                {
                    beardColour = 0;
                }
            }
            mBeardSelector->SetColour(beardColour);
            mBeardSelector->SetStatus(CACBeardSelectorInfo::eState_SelectingStyle);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        break;
    case eCaCState_HeadDetailed_HeadHair:
        if (!mHairSelector->IsValid())
        {
            BE::eCACHeadHair hairStyle;
            int hairColour;

            mCACManager->GetCurrentHairAttributes(hairStyle, hairColour);
            mHairSelector->SetStyle(hairStyle);
            if (hairStyle == BE::eCACHeadHair_Bald)
            {
                hairColour = 0;
            }
            mHairSelector->SetColour(hairColour);
            mHairSelector->SetStatus(CACHairSelectorInfo::eState_SelectingStyle);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        break;
    case eCaCState_BodyDetailed_Colour:
        if (mSelectingColour == eCACColourPaletteItem_MAX)
        {
            mSelectingColour = eCACColourPaletteItem_SkinColour;
            mCurrentColourChoice = GetPaletteIndex(mSelectingColour);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        break;
    }


    SetCurrentIdleAnimation(state);
}
/// True for the states whose screen edits morph targets (body shape and the four head shapes).
// 0x838AAFF0
bool BackEndState_CaC::MorphingEnabled(eCaCState state) const
{
    switch (state)
    {
    case eCaCState_BodyDetailed_Shape:
    case eCaCState_HeadDetailed_Shape:
    case eCaCState_HeadDetailed_EyesBrows:
    case eCaCState_HeadDetailed_CheekNose:
    case eCaCState_HeadDetailed_LipsChin:
        return true;
    default:
        break;
    }

    return false;
}
// 0x838AB038
void BackEndState_CaC::SetCurrentIdleAnimation(eCaCState state)
{
    switch (state)
    {
    case eCaCState_HeadDetailed_Shape:
    case eCaCState_HeadDetailed_EyesBrows:
    case eCaCState_HeadDetailed_CheekNose:
    case eCaCState_HeadDetailed_LipsChin:
    case eCaCState_HeadDetailed_HeadHair:
    case eCaCState_HeadDetailed_FaceHair:
    case eCaCState_OutfitDetailed_Hat:
    case eCaCState_AccessoryDetailed_Glass:
        mCACManager->SetCharacterIdleAnimation(eCaCAnimation_HeadIdle, true);
        break;
    default:
        mCACManager->SetCharacterIdleAnimation(eCaCAnimation_Idle, false);
    }
}
// 0x838AB0B8
void BackEndState_CaC::HandleAcceptBack(eCaCState pendingState, eCaCState actualState, eFESoundMessage playSound, eCaCEvent screenEvent, eCaCAnimation animToPlay)
{
    if (pendingState != eCaCState_None)
    {
        SetPendingState(pendingState);
    }
    if (actualState != eCaCState_None)
    {
        SetScreenState(actualState);
    }
    if (playSound != FE_SOUND_UNSPECIFIED)
    {
        GlobalFEPlaySound(playSound);
    }
    if (screenEvent != eCaCEvent_None)
    {
        mCACManager->SendEvent(screenEvent);
    }
    if (animToPlay != eCaCAnimation_None)
    {
        mCACManager->PlayCharacterAnimation(animToPlay);
    }
}
// 0x838AB168
bool BackEndState_CaC::HandleCategoryMenuInput(int keycode, int controller)
{
    switch (keycode)
    {
    case eAptInput_AptStart:
        HandleSaveAndExit(eCACSavingStatus_MemcardSave);
        break;
    case eAptInput_AptNext:
        HandleAcceptBack(mStateMemory[GetPendingCategory()], eCaCState_MenuSubcategory, FE_SOUND_CAC_MENU_SELECT, eCaCEvent_None, eCaCAnimation_None);
        break;
    case eAptInput_AptPrevious:

        DisableInput();
        GlobalFEPlaySound(FE_SOUND_CAC_CANCEL_ALL);
        HandleSaveAndExit(eCACSavingStatus_NoMemcardSave);

        break;
    case eAptInput_AptUp:
        mCACManager->DecrementPendingCategory();
        if (GetPendingCategory() == eCaCCategory_Menu)
        {
            mCACManager->IncrementPendingCategory();
        }
        else
        {
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
        }
        if (mStateMemory[GetPendingCategory()] != eCaCState_None)
        {
            SetPendingState(mStateMemory[GetPendingCategory()]);
        }
        else
        {
            mStateMemory[GetPendingCategory()] = GetPendingState();
        }
        break;
    case eAptInput_AptDown: {
        eCaCCategory before = GetPendingCategory();
        mCACManager->IncrementPendingCategory();
        if (before != GetPendingCategory())
        {
            GlobalFEPlaySound(FE_SOUND_CAC_NEXT_MENU_ITEM);
        }
        if (mStateMemory[GetPendingCategory()] != eCaCState_None)
        {
            SetPendingState(mStateMemory[GetPendingCategory()]);
        }
        else
        {
            mStateMemory[GetPendingCategory()] = GetPendingState();
        }
    }
    }
    return true;
}
// 0x838AB3B0
bool BackEndState_CaC::HandleSubcategoryMenuInput(int keycode, int controller)
{
    switch (keycode)
    {
    case eAptInput_AptStart:
        HandleSaveAndExit(eCACSavingStatus_MemcardSave);
        break;
    case eAptInput_AptNext:
        HandleAcceptBack(eCaCState_None, GetPendingState(), FE_SOUND_CAC_MENU_SELECT, eCaCEvent_None, eCaCAnimation_None);
        break;
    case eAptInput_AptPrevious:
        SetScreenState(eCaCState_MenuCategory);
        GlobalFEPlaySound(FE_SOUND_CAC_BACK);
        break;
    case eAptInput_AptUp:
        {
            eCaCCategory curcategory = GetPendingCategory();
            mCACManager->DecrementPendingState();
            if (curcategory != GetPendingCategory())
            {
                mCACManager->IncrementPendingState();
            }
            else
            {
                GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
            }
            mStateMemory[GetPendingCategory()] = GetPendingState();
        }
        break;
    case eAptInput_AptDown:
        {
            eCaCCategory curcategory = GetPendingCategory();
            mCACManager->IncrementPendingState();
            if (curcategory != GetPendingCategory())
            {
                mCACManager->DecrementPendingState();
            }
            else
            {
                GlobalFEPlaySound(FE_SOUND_CAC_NEXT_MENU_ITEM);
            }
            mStateMemory[GetPendingCategory()] = GetPendingState();
        }
    }

    return true;
}
// 0x838AB578
bool BackEndState_CaC::HandleBoardTuningInput(int keycode, int controller)
{
    BE::CACBackEnd *cacbe = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);
    // Up/down pick the setting, left/right step it (clamped), accept stores, back reloads.
    switch (keycode)
    {
    case eAptInput_AptUp:
        --mCurrentPhysicsTunable;
        if (mCurrentPhysicsTunable < BE::ePhysicsSetting_TruckTightness)
        {
            mCurrentPhysicsTunable = BE::ePhysicsSetting_MAX - 1;
        }
        GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
        break;
    case eAptInput_AptDown:
        ++mCurrentPhysicsTunable;
        mCurrentPhysicsTunable = mCurrentPhysicsTunable % BE::ePhysicsSetting_MAX;
        GlobalFEPlaySound(FE_SOUND_CAC_NEXT_MENU_ITEM);
        break;
    case eAptInput_AptLeft:
        mPhysicsTunables[mCurrentPhysicsTunable] -= kPhysicsTuneStepValue;
        if (mPhysicsTunables[mCurrentPhysicsTunable] < kPhysicsClampMinimum)
        {
            mPhysicsTunables[mCurrentPhysicsTunable] = kPhysicsClampMinimum;
        }
        else
        {
            if (mCurrentPhysicsTunable == BE::ePhysicsSetting_TruckTightness)
            {
                GlobalFEPlaySound(FE_SOUND_CAC_LOOSEN_TRUCKS);
            }
            else
            {
                GlobalFEPlaySound(FE_SOUND_CAC_SOFTEN_WHEELS);
            }
        }
        break;
    case eAptInput_AptRight:
        mPhysicsTunables[mCurrentPhysicsTunable] += kPhysicsTuneStepValue;
        if (mPhysicsTunables[mCurrentPhysicsTunable] > kPhysicsClampMaximum)
        {
            mPhysicsTunables[mCurrentPhysicsTunable] = kPhysicsClampMaximum;
        }
        else
        {
            if (mCurrentPhysicsTunable == BE::ePhysicsSetting_TruckTightness)
            {
                GlobalFEPlaySound(FE_SOUND_CAC_TIGHTEN_TRUCKS);
            }
            else
            {
                GlobalFEPlaySound(FE_SOUND_CAC_HARDEN_WHEELS);
            }
        }
        break;
    case eAptInput_AptNext:
        {
            BE::CACBackEnd *cacbe = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);
            for (int physSlot = BE::ePhysicsSetting_TruckTightness; physSlot < BE::ePhysicsSetting_MAX; ++physSlot)
            {
                cacbe->SetPhysics(static_cast<BE::ePhysicsSettings>(physSlot), GetCurrentPhysicsSetting(static_cast<BE::ePhysicsSettings>(physSlot)), BE::PLAYER1);
            }
            HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_ACCEPT_TUNING, eCaCEvent_None, eCaCAnimation_BoardPositive);
        }
        break;
    case eAptInput_AptPrevious:

        for (int physSlot = BE::ePhysicsSetting_TruckTightness; physSlot < BE::ePhysicsSetting_MAX; ++physSlot)
        {
            mPhysicsTunables[physSlot] = cacbe->GetPhysics(static_cast<BE::ePhysicsSettings>(physSlot), BE::PLAYER1);
        }
        HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_CANCEL_TUNING, eCaCEvent_None, eCaCAnimation_None);
    }

    return true;
}
/// Skin colour palette (two rows of kCaCSkinPaletteColumns): accept installs the colour, back leaves.
/// Returns whether the caller should still send its own refresh events.
// 0x838AB8F8
bool BackEndState_CaC::HandleBodyColourInput(int keycode, int controller)
{
    bool sendEvents = true;

    switch (keycode)
    {
    case eAptInput_AptNext:
        mSelectingColour = eCACColourPaletteItem_MAX;
        mCACManager->ChangeSkinItemsColour(mCurrentColourChoice, true);
        HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_MENU_SELECT, eCaCEvent_None, eCaCAnimation_ShirtPositive);
        break;
    case eAptInput_AptPrevious:
        mSelectingColour = eCACColourPaletteItem_MAX;
        HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_BACK, eCaCEvent_None, eCaCAnimation_None);
        break;
    case eAptInput_AptRight:
        sendEvents = false;
        ++mCurrentColourChoice;
        if (mCurrentColourChoice >= mNumPaletteItems[mSelectingColour] || mCurrentColourChoice == kCaCSkinPaletteColumns)
        {
            --mCurrentColourChoice;
        }
        else
        {
            mCACManager->SendEvent(eCaCEvent_NextColour);
            GlobalFEPlaySound(FE_SOUND_CAC_NEXT_MENU_ITEM);
        }
        break;
    case eAptInput_AptLeft:
        sendEvents = false;
        --mCurrentColourChoice;
        if (mCurrentColourChoice < 0 || mCurrentColourChoice == kCaCSkinPaletteColumns - 1)
        {
            ++mCurrentColourChoice;
        }
        else
        {
            mCACManager->SendEvent(eCaCEvent_PreviousColour);
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
        }
        break;
    case eAptInput_AptUp:
        sendEvents = false;
        if (mCurrentColourChoice >= kCaCSkinPaletteColumns)
        {
            mCurrentColourChoice -= kCaCSkinPaletteColumns;
            mCACManager->SendEvent(eCaCEvent_PreviousColour);
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
        }
        break;
    case eAptInput_AptDown:
        sendEvents = false;
        if (mCurrentColourChoice <= kCaCSkinPaletteColumns - 1)
        {
            mCurrentColourChoice += kCaCSkinPaletteColumns;
            mCACManager->SendEvent(eCaCEvent_NextColour);
            GlobalFEPlaySound(FE_SOUND_CAC_NEXT_MENU_ITEM);
        }
    }


    return sendEvents;
}
// 0x838ABB98
bool BackEndState_CaC::HandleMorphInput(int keycode, int controller)
{
    bool sendevents = false;
    eCaCState curstate = mCACManager->GetCurrentState();
    BE::MORPH_ZONES zone = BE::TOTAL_MORPH_ZONES;

    switch (keycode)
    {
    case eAptInput_AptNext:
        {   // accept: store every morph value in the player's skater
            BE::CACBackEnd *cacbe = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);
            for (int morph = BE::MZONE_NONE; morph < BE::TOTAL_MORPH_ZONES; ++morph)
            {
                cacbe->SetMorphZone(static_cast<BE::MORPH_ZONES>(morph), GetMorphTargetValue(static_cast<BE::MORPH_ZONES>(morph)), BE::PLAYER1);
            }
            HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_MENU_SELECT, eCaCEvent_None, mCACManager->GetCurrentState() == eCaCState_BodyDetailed_Shape ? eCaCAnimation_ShirtPositive : eCaCAnimation_HatGlassesPositive);
            sendevents = true;
        }
        break;
    case eAptInput_AptPrevious:
        {   // back: restore both axes' zones from the saved skater
            zone = mMorphSettings.GetMorphZoneForTarget(curstate, eCaCMorphAxis_LeftX);
            BE::CACBackEnd *cacbe = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);
            mMorphValues[zone] = cacbe->GetMorphZone(zone, BE::PLAYER1);
            mCACManager->UpdateMorphValue(zone, mMorphValues[zone]);
            zone = mMorphSettings.GetMorphZoneForTarget(curstate, eCaCMorphAxis_LeftY);
            mMorphValues[zone] = cacbe->GetMorphZone(zone, BE::PLAYER1);
            mCACManager->UpdateMorphValue(zone, mMorphValues[zone]);
            HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_BACK, eCaCEvent_None, eCaCAnimation_None);
            sendevents = true;
        }
    }


    return sendevents;
}
// 0x838ABD90
bool BackEndState_CaC::HandleRingInput(int keycode, int controller)
{
    switch (keycode)
    {
    case eAptInput_AptNext:
        // Accept buys (or re-selects an owned) item; one the player cannot afford is refused.
        if (mCACManager->AcceptCurrentRingSelection())
        {
            mPartPreview = false;
            eCaCAnimation animToPlay = eCaCAnimation_None;
            switch (mCACManager->GetCurrentState())
            {
            case eCaCState_OutfitDetailed_Bottom:
            case eCaCState_AccessoryDetailed_Belt:
                animToPlay = eCaCAnimation_PantsPositive;
                break;
            case eCaCState_AccessoryDetailed_Glass:
                animToPlay = eCaCAnimation_HatGlassesPositive;
            }



            eFESoundMessage soundToPlay = FE_SOUND_CAC_PURCHASE_ITEM;
            if (mPriceTag->Owned())
            {
                soundToPlay = FE_SOUND_CAC_MENU_SELECT;
            }
            HideRing();
            HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, soundToPlay, eCaCEvent_None, animToPlay);
        }
        else
        {
            if (!mPriceTag->Affordable())
            {
                mCACManager->SendEvent(eCaCEvent_AcceptSelection);
            }
            GlobalFEPlaySound(FE_SOUND_CAC_ERROR);
        }

        break;
    case eAptInput_AptPrevious:
        // Back: undo a preview and close the ring.
        if (mPartPreview)
        {
            mCACManager->RevertToInstalledItem(BE::MAX_PARTSLOT);
            mPartPreview = false;
        }
        HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_BACK, eCaCEvent_None, eCaCAnimation_None);
        HideRing();
        break;
    case eAptInput_AptMisc:
        mCACManager->PreviewCurrentRingSelection();
        mPartPreview = true;
        break;
    case eAptInput_AptDown:
        RingNext();
        break;
    case eAptInput_AptUp:
        RingPrevious();
    }




    return false;
}
// 0x838ABFA8
bool BackEndState_CaC::HandleBrandSortedRingInput(int keycode, int controller)
{
    if (keycode == eAptInput_AptMisc)
    {
        if (mBrandSelector->IsVisible())
        {
            mCACManager->PreviewCurrentRingSelection();
            mPartPreview = true;
        }
    }
    else
    {
        switch (mBrandSelector->GetStatus()) // the brand grid first, then the chosen brand's ring
        {
        case CACBrandSelectorInfo::eStatus_Active:
            HandleBrandSelection(keycode, controller);
            break;
        case CACBrandSelectorInfo::eStatus_Visible:

            if (mRingStatus == eCACRingStatus_Showing)
            {
                HandleBrandSelectedRingItem(keycode, controller);
            }
        }
    }



    return false;
}
// 0x838AC078
void BackEndState_CaC::HandleBrandSelection(int keycode, int controller)
{
    switch (keycode)
    {
    case eAptInput_AptNext:
        // Open the ring of the selected brand's items.
        GlobalFEPlaySound(FE_SOUND_CAC_MENU_SELECT);
        mBrandSelector->SetStatus(CACBrandSelectorInfo::eStatus_Visible);

        ShowRing(mBrandSelector->GetCurrentBrandHAL());
        break;
    case eAptInput_AptPrevious:

        GlobalFEPlaySound(FE_SOUND_CAC_BACK);
        SetScreenState(eCaCState_MenuSubcategory);
        mBrandSelector->SetStatus(CACBrandSelectorInfo::eStatus_Inactive);
        mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        break;
    case eAptInput_AptUp:
        if (mBrandSelector->DecRow())
        {
            mCACManager->SendEvent(eCaCEvent_CursorUp);
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
        }
        break;
    case eAptInput_AptDown:
        if (mBrandSelector->IncRow())
        {
            mCACManager->SendEvent(eCaCEvent_CursorDown);
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM); // the "previous" sound for down too (binary)
        }
        break;
    case eAptInput_AptRight:
        if (mBrandSelector->IncCol())
        {
            mCACManager->SendEvent(eCaCEvent_CursorRight);
            GlobalFEPlaySound(FE_SOUND_CAC_NEXT_MENU_ITEM);
        }
        break;
    case eAptInput_AptLeft:
        if (mBrandSelector->DecCol())
        {
            mCACManager->SendEvent(eCaCEvent_CursorLeft);
            GlobalFEPlaySound(FE_SOUND_CAC_NEXT_MENU_ITEM);
        }
    }

}
// 0x838AC250
void BackEndState_CaC::HandleBrandSelectedRingItem(int keycode, int controller)
{
    switch (keycode)
    {
    case eAptInput_AptNext:
        if (mCACManager->AcceptCurrentRingSelection())
        {
            mBrandSelector->SetStatus(CACBrandSelectorInfo::eStatus_Inactive);
            mPartPreview = false;
            eCaCAnimation animToPlay = eCaCAnimation_None;
            switch (mCACManager->GetCurrentState())
            {
            case eCaCState_OutfitDetailed_Shoes:
                animToPlay = eCaCAnimation_ShoesPositive;
                break;
            case eCaCState_OutfitDetailed_Hat:
                animToPlay = eCaCAnimation_HatGlassesPositive;
                break;
            case eCaCState_OutfitDetailed_TopOutside:
                animToPlay = eCaCAnimation_ShirtPositive;
                break;
            case eCaCState_BoardDetailed_Deck:
            case eCaCState_BoardDetailed_Truck:
            case eCaCState_BoardDetailed_Wheel:
                animToPlay = eCaCAnimation_BoardPositive;
            }




            eFESoundMessage soundToPlay = FE_SOUND_CAC_PURCHASE_ITEM;
            if (mPriceTag->Owned())
            {
                soundToPlay = FE_SOUND_CAC_MENU_SELECT;
            }

            mBrandSelector->SetStatus(CACBrandSelectorInfo::eStatus_Inactive);
            HideRing();
            HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, soundToPlay, eCaCEvent_None, animToPlay);
        }
        else
        {   // refused: flag it when the player cannot afford the item
            if (!mPriceTag->Affordable())
            {
                mCACManager->SendEvent(eCaCEvent_AcceptSelection);
            }
            GlobalFEPlaySound(FE_SOUND_CAC_ERROR);
        }
        break;
    case eAptInput_AptPrevious:
        GlobalFEPlaySound(FE_SOUND_CAC_BACK); // back to the brand grid
        mBrandSelector->SetStatus(CACBrandSelectorInfo::eStatus_Active);
        HideRing();
        if (mPartPreview)
        {
            mCACManager->RevertToInstalledItem(BE::MAX_PARTSLOT);
            mPartPreview = false;
        }
        break;
    case eAptInput_AptDown:
        RingNext();
        break;
    case eAptInput_AptUp:
        RingPrevious();
    }

}
// 0x838AC4B0
void BackEndState_CaC::ShowRing(unsigned int brandHALid)
{
    DisableInput(); // until OnUpdate sees the ring loaded

    eCaCState curstate = mCACManager->GetCurrentState();
    BE::PARTSLOT slot = mCACManager->GetPartSlotForState(curstate);

    mRingBrand = brandHALid;
    mCACManager->ShowRing(slot, mRingBrand);

    mRingStatus = eCACRingStatus_Loading;
    mCACManager->SendEvent(eCaCEvent_RefreshScreen);
}
// 0x838AC540
void BackEndState_CaC::HideRing()
{
    mRingStatus = eCACRingStatus_Hiding;
    mPriceTag->Default();
    mCACManager->HideRing();
    mCACManager->SendEvent(eCaCEvent_RefreshScreen);
}
// 0x838AC598
void BackEndState_CaC::RingNext()
{
    GlobalFEPlaySound(FE_SOUND_CAC_SCROLL_RING_FORWARD);
    BE::_CACPartID nextID;
    mCACManager->RingNext(nextID);
    mPriceTag->Set(nextID, BE::PLAYER1);
    mCACManager->SendEvent(eCaCEvent_RefreshScreen);
    mCACManager->SendEvent(eCaCEvent_RotateRingForward);
}
// 0x838AC610
void BackEndState_CaC::RingPrevious()
{
    GlobalFEPlaySound(FE_SOUND_CAC_SCROLL_RING_BACK);
    BE::_CACPartID nextID;
    mCACManager->RingPrevious(nextID);
    mPriceTag->Set(nextID, BE::PLAYER1);
    mCACManager->SendEvent(eCaCEvent_RefreshScreen);
    mCACManager->SendEvent(eCaCEvent_RotateRingBack);
}
// 0x838AC688
bool BackEndState_CaC::HandleBeardItemInput(int keycode, int controller)
{
    if (keycode == eAptInput_AptMisc) // preview the selected style
    {
        mCACManager->ChangeCharacterBeard(mBeardSelector->GetStyle(), mBeardSelector->GetColour(), false);
        mPartPreview = true;
    }
    else
    {
        switch (mBeardSelector->GetStatus())
        {
        case CACBeardSelectorInfo::eState_SelectingStyle:
            HandleBeardStyleSelection(keycode);
            break;
        case CACBeardSelectorInfo::eState_SelectingColour:
            HandleBeardColourSelection(keycode);
            break;
        default:
            XCORE_ASSERT_MSG(false, "Should NEVER EVER be in here without a valid state. Means the beard selector was likely never cleared from previous use.");
        }
    }

    return false;
}
// 0x838AC780
void BackEndState_CaC::HandleBeardStyleSelection(int keycode)
{
    switch (keycode)
    {
    case eAptInput_AptNext:
        if (mBeardSelector->GetStyle() != BE::eCACBeard_None) // a style goes on to its colour
        {
            mCACManager->ChangeCharacterBeard(mBeardSelector->GetStyle(), mBeardSelector->GetColour(), false);
            mPartPreview = true;


            mBeardSelector->SetStatus(CACBeardSelectorInfo::eState_SelectingColour);
            GlobalFEPlaySound(FE_SOUND_CAC_MENU_SELECT);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        else
        {
            mCACManager->ChangeCharacterBeard(mBeardSelector->GetStyle(), mBeardSelector->GetColour(), true);
            mPartPreview = false;
            mBeardSelector->Default();
            HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_MENU_SELECT, eCaCEvent_RefreshScreen, eCaCAnimation_HatGlassesPositive);
        }
        break;
    case eAptInput_AptPrevious:
        if (mPartPreview)
        {
            mCACManager->RevertToInstalledItem(BE::ROSTRAL);
            mPartPreview = false;
        }
        mBeardSelector->Default();
        HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_BACK, eCaCEvent_RefreshScreen, eCaCAnimation_None);
        break;
    case eAptInput_AptLeft: // the beard grid moves all play the "previous" sound (binary)
        if (mBeardSelector->DecColumn())
        {
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        break;
    case eAptInput_AptRight:
        if (mBeardSelector->IncColumn())
        {
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        break;
    case eAptInput_AptUp:
        if (mBeardSelector->DecRow())
        {
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        break;
    case eAptInput_AptDown:
        if (mBeardSelector->IncRow())
        {
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
    }

}
// 0x838ACA30
void BackEndState_CaC::HandleBeardColourSelection(int keycode)
{
    switch (keycode)
    {
    case eAptInput_AptNext:
        mPartPreview = false;
        mCACManager->ChangeCharacterBeard(mBeardSelector->GetStyle(), mBeardSelector->GetColour(), true);

        mBeardSelector->Default();
        HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_MENU_SELECT, eCaCEvent_RefreshScreen, eCaCAnimation_HatGlassesPositive);
        break;
    case eAptInput_AptPrevious:
        mBeardSelector->SetStatus(CACBeardSelectorInfo::eState_SelectingStyle);

        mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        GlobalFEPlaySound(FE_SOUND_CAC_BACK);
        break;
    case eAptInput_AptLeft:
        if (mBeardSelector->DecColour())
        {
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        break;
    case eAptInput_AptRight:
        if (mBeardSelector->IncColour())
        {
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
    }

}


// 0x838ACBD0
bool BackEndState_CaC::HandleHairItemInput(int keycode, int controller)
{
    if (keycode == eAptInput_AptMisc) // preview the selected style
    {
        mCACManager->ChangeCharacterHair(mHairSelector->GetStyle(), mHairSelector->GetColour(), false);
        mPartPreview = true;
    }
    else
    {
        switch (mHairSelector->GetStatus())
        {
        case CACHairSelectorInfo::eState_SelectingStyle:
            HandleHairStyleSelection(keycode);
            break;
        case CACHairSelectorInfo::eState_SelectingColour:
            HandleHairColourSelection(keycode);
            break;
        default:
            XCORE_ASSERT_MSG(false, "Should NEVER EVER be in here without a valid state. Means the hair selector was likely never cleared from previous use.");
        }
    }

    return false;
}

// 0x838ACCC8
void BackEndState_CaC::HandleHairStyleSelection(int keycode)
{
    switch (keycode)
    {
    case eAptInput_AptNext:
        if (mHairSelector->GetStyle() != BE::eCACHeadHair_Bald) // a style goes on to its colour
        {
            mCACManager->ChangeCharacterHair(mHairSelector->GetStyle(), mHairSelector->GetColour(), false);
            mPartPreview = true;


            mHairSelector->SetStatus(CACHairSelectorInfo::eState_SelectingColour);
            GlobalFEPlaySound(FE_SOUND_CAC_MENU_SELECT);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        else
        {
            mCACManager->ChangeCharacterHair(mHairSelector->GetStyle(), mHairSelector->GetColour(), true);
            mPartPreview = false;
            mHairSelector->Default();
            HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_MENU_SELECT, eCaCEvent_RefreshScreen, eCaCAnimation_HatGlassesPositive);
        }
        break;
    case eAptInput_AptPrevious:
        if (mPartPreview)
        {
            mCACManager->RevertToInstalledItem(BE::HAIR);
            mPartPreview = false;
        }
        mHairSelector->Default();
        HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_BACK, eCaCEvent_RefreshScreen, eCaCAnimation_None);
        break;
    case eAptInput_AptUp:
        if (mHairSelector->DecRow())
        {
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        break;
    case eAptInput_AptDown:
        if (mHairSelector->IncRow())
        {
            GlobalFEPlaySound(FE_SOUND_CAC_NEXT_MENU_ITEM);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        break;
    case eAptInput_AptLeft:
        if (mHairSelector->DecColumn())
        {
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
        break;
    case eAptInput_AptRight:
        if (mHairSelector->IncColumn())
        {
            GlobalFEPlaySound(FE_SOUND_CAC_NEXT_MENU_ITEM);
            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
        }
    }

}

// 0x838ACF78
void BackEndState_CaC::HandleHairColourSelection(int keycode)
{
    switch (keycode)
    {
    case eAptInput_AptNext:

        mPartPreview = false;
        mCACManager->ChangeCharacterHair(mHairSelector->GetStyle(), mHairSelector->GetColour(), true);


        mHairSelector->Default();
        HandleAcceptBack(eCaCState_None, eCaCState_MenuSubcategory, FE_SOUND_CAC_MENU_SELECT, eCaCEvent_RefreshScreen, eCaCAnimation_HatGlassesPositive);

        break;
    case eAptInput_AptPrevious:
        {   // back to the styles, wearing the installed colour again
            BE::eCACHeadHair unused;
            int hairColour = 0;
            mCACManager->GetCurrentHairAttributes(unused, hairColour);
            if (hairColour < 0 || hairColour > kCaCHairColourCount) // binary bug, kept: lets 4 through (beard: >=)
            {
                hairColour = 0;
            }
            mHairSelector->SetColour(hairColour);
            mCACManager->ChangeCharacterHair(mHairSelector->GetStyle(), mHairSelector->GetColour(), false);

            mHairSelector->SetStatus(CACHairSelectorInfo::eState_SelectingStyle);

            mCACManager->SendEvent(eCaCEvent_RefreshScreen);
            GlobalFEPlaySound(FE_SOUND_CAC_BACK);
        }
        break;
    case eAptInput_AptRight:
        if (mHairSelector->IncColour())
        {
            mCACManager->SendEvent(eCaCEvent_NextColour);
            GlobalFEPlaySound(FE_SOUND_CAC_NEXT_MENU_ITEM);
        }
        break;
    case eAptInput_AptLeft:
        if (mHairSelector->DecColour())
        {
            GlobalFEPlaySound(FE_SOUND_CAC_PREV_MENU_ITEM);
            mCACManager->SendEvent(eCaCEvent_PreviousColour);
        }
    }

}
/**
  \brief Input for the CaC screen: LShift1 toggles the manual camera (which then takes all other
         input), option removes the current item, the right stick is left to OnUpdate, the rest goes
         to the current state's handler; unless it handled them itself, the key goes on to the movie.
*/
// 0x838AD198
bool BackEndState_CaC::ReceiveInput(int ScreenId, int keycode, int controller)
{
    bool sendEvents = true;




    Presentation *presentation = Presentation::Get();
    XCORE_ASSERT(presentation);

    ManualCamState state = presentation->GetManualCamState();

    if (state == MCS_On && keycode != eAptInput_AptLShift1)
    {
        return true;
    }

    if (keycode == eAptInput_AptLShift1)
    {

        if (state == MCS_On)
        {


            ManualCamState newState = MCS_Off;

            cMsgSetManualCamState msg(newState);
            presentation->GetBroadcaster().SendMsg(msg);

        }

        else if (state == MCS_Off)
        {


            ManualCamState newState = MCS_On;

            cMsgSetManualCamState msg(newState);
            presentation->GetBroadcaster().SendMsg(msg);
        }
    }




    if (mInputStatus == eInputStatus_AllowInput)
    {

        if (keycode == eAptInput_AptOption)
        {
            if (RemoveItemAvailable())
            {
                eCaCState pendingState = mCACManager->GetPendingState();
                BE::PARTSLOT removeSlot = mCACManager->GetPartSlotForState(pendingState);
                mCACManager->RemoveItemFromCharacter(removeSlot);
            }
        }
        else if (keycode == eAptInput_AptRStickRight || keycode == eAptInput_AptRStickLeft)
        {
            // The right stick rotates the skater (OnUpdate).

        }
        else
        {
            eCaCState curstate = mCACManager->GetCurrentState();
            switch (curstate)
            {
            case eCaCState_MenuCategory:
                sendEvents = HandleCategoryMenuInput(keycode, controller);
                break;
            case eCaCState_MenuSubcategory:
                sendEvents = HandleSubcategoryMenuInput(keycode, controller);
                break;
            case eCaCState_BodyDetailed_Shape:
            case eCaCState_HeadDetailed_Shape:
            case eCaCState_HeadDetailed_EyesBrows:
            case eCaCState_HeadDetailed_CheekNose:
            case eCaCState_HeadDetailed_LipsChin:
                sendEvents = HandleMorphInput(keycode, controller);
                break;
            case eCaCState_BoardDetailed_Tune:
                sendEvents = HandleBoardTuningInput(keycode, controller);
                break;
            case eCaCState_OutfitDetailed_Bottom:
            case eCaCState_AccessoryDetailed_Glass:
            case eCaCState_AccessoryDetailed_Wrist:
            case eCaCState_AccessoryDetailed_Belt:
                sendEvents = HandleRingInput(keycode, controller);
                break;
            case eCaCState_OutfitDetailed_Hat:
            case eCaCState_OutfitDetailed_TopOutside:
            case eCaCState_OutfitDetailed_Shoes:
            case eCaCState_BoardDetailed_Deck:
            case eCaCState_BoardDetailed_Truck:
            case eCaCState_BoardDetailed_Wheel:
                sendEvents = HandleBrandSortedRingInput(keycode, controller);
                break;
            case eCaCState_HeadDetailed_FaceHair:
                sendEvents = HandleBeardItemInput(keycode, controller);
                break;
            case eCaCState_HeadDetailed_HeadHair:
                sendEvents = HandleHairItemInput(keycode, controller);
                break;
            case eCaCState_BodyDetailed_Colour:
                sendEvents = HandleBodyColourInput(keycode, controller);
                break;
            default:
                switch (keycode)
                {
                case eAptInput_AptNext:
                    GlobalFEPlaySound(FE_SOUND_CAC_PURCHASE_ITEM);
                    SetScreenState(eCaCState_MenuSubcategory);
                    break;
                case eAptInput_AptPrevious:
                    GlobalFEPlaySound(FE_SOUND_CAC_BACK);
                    SetScreenState(eCaCState_MenuSubcategory);
                }
            }
        }




        if (sendEvents)
        {
            mCACManager->SendEvent(keycode);
        }
    }
    return true;
}
// 0x838AD528
void BackEndState_CaC::HandleSaveAndExit(BackEndState_CaC::eCACSavingStatus saveStatus)
{
    SetScreenState(eCaCState_MenuCategory);
    DisableInput();
    mCACManager->SendEvent(eCaCEvent_RefreshScreen);
    mSavingStatus = saveStatus;
    mCACManager->SetCharacterIdleAnimation(eCaCAnimation_HeadIdle, true);
}
// 0x838AD590
bool BackEndState_CaC::IsCommitable()
{
    return mCACManager->isCommitable();
}
// 0x838AD5C0
char *BackEndState_CaC::GetCurrentMorphTargetLabel(char *buffer, int buflen, eCaCMorphAxis axis, int direction) const
{
    if (mMorphSettings.GetMorphTargetLabel(buffer, buflen, mCACManager->GetCurrentState(), axis, direction))
    {
        return buffer;
    }
    return NULL;
}
// 0x838AD650
eCaCState BackEndState_CaC::GetPendingState()
{
    return mCACManager->GetPendingState();
}
// 0x838AD680
void BackEndState_CaC::SetPendingState(eCaCState state)
{
    mCACManager->SetPendingState(state);
}
// 0x838AD6B8
eCaCCategory BackEndState_CaC::GetPendingCategory()
{
    return mCACManager->GetPendingCategory();
}
// 0x838AD6E8
void BackEndState_CaC::SetAcceptStatus(eUserAcceptStatus acceptStatus)
{
    mUserAcceptStatus = acceptStatus;
}
// 0x838AD700
void BackEndState_CaC::NoCommitConfirmationCallback(int popupid, int index, void *pObject)
{
    BackEndState_CaC *bestatecac = (BackEndState_CaC *)pObject;

    if (index == kCaCPopupButton_Yes)
    {
        bestatecac->CommitChanges(); // keep the changes without a memory card save

        // Leaving the first CaC finishes creating the new profile.

        FE::CaCManager &cacManager = SingletonHolder<CaCManager, DynamicMemorySingletonTypeTraits<CaCManager> >::Instance();
        if (cacManager.GetSkateshop() == BE::eCACSkateShopTypes_InitialCAC)
        {
            BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
            profileBackEnd->ClearNewProfileFlag();
        }

        bestatecac->SetAcceptStatus(eUserAcceptStatus_AcceptChangesWithoutSave);
    }
    else
    {
        bestatecac->EnableInput();
    }
}
// 0x838AD788
void BackEndState_CaC::CommitChanges()
{
    BE::CACBackEnd *cacbe = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);
    cacbe->Checkout(BE::PLAYER1);

    FE::CaCManager &cacManager = SingletonHolder<CaCManager, DynamicMemorySingletonTypeTraits<CaCManager> >::Instance();
    cacManager.CommitChanges(true);
}
// 0x838AD7D0
void BackEndState_CaC::CommitConfirmationCallback(int popupid, int index, void *pObject)
{
    BackEndState_CaC *bestatecac = (BackEndState_CaC *)pObject;

    if (index == kCaCPopupButton_Yes)
    {
        bestatecac->CommitChanges();

        // Save to the memory card: the memcard flow runs a save (an autosave when it is on).
        BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
        profileBackEnd->ClearNewProfileFlag();


        Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", EA::Allocator::MEM_PERM) Flow::StateMessage_Memcard_Start_Flow();
        msg->mEntryState = EA::Memcard::MEMCARD_SAVE;
        if (profileBackEnd->GetAutoSave())
        {
            msg->mEntryState = EA::Memcard::MEMCARD_AUTO_SAVE;
        }
        msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
        SK8App->GetFlowMan().SendMessage(Net::Ptr<Flow::StateMessage>(msg));
    }
    else
    {
        bestatecac->HandleSaveAndExit(eCACSavingStatus_ConfirmNoMemcardSave);
    }
}
// 0x838AD918
float BackEndState_CaC::GetCurrentPhysicsSetting(BE::ePhysicsSettings physicsSlot) const
{
    // The tunable as a 0..1 fraction of the clamp range.


    return rw::math::vpu::Abs(mPhysicsTunables[physicsSlot] - kPhysicsClampMinimum) / rw::math::vpu::Abs(kPhysicsClampMaximum - kPhysicsClampMinimum);
}
// 0x838AD9A8
float BackEndState_CaC::GetCurrentPlayerCash()
{
    BE::ProfileBackEnd *probe = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    return (float)probe->GetTotalCash();
}
// 0x838AD9F0
unsigned int BackEndState_CaC::GetCategoryLabelLocalID(eCaCCategory cat)
{
    return mCACManager->GetCategoryLabelLocalID(cat);
}
// 0x838ADA28
unsigned int BackEndState_CaC::GetSubcategoryLabelLocalID(eCaCState subcat)
{
    return mCACManager->GetSubcategoryLabelLocalID(subcat);
}
// 0x838ADA60
bool BackEndState_CaC::ShowSubprogressMenu() const
{
    // The subcategory progress bar shows below the category menu while no brand grid is up.


    if (mCACManager->GetCurrentState() >= eCaCState_MenuSubcategory)
    {
        return mBrandSelector->IsInactive();
    }
    return false;
}
// 0x838ADAA8
bool BackEndState_CaC::ShowProgressMenu() const
{


    return mBrandSelector->IsInactive();
}
// 0x838ADAD8
void BackEndState_CaC::GetSubcategoryRangeToShow(eCaCState &min, eCaCState &max)
{
    eCaCCategory pendCat = mCACManager->GetPendingCategory();
    mCACManager->GetSubcategoryRange(min, max, pendCat);
}
// 0x838ADB28
bool BackEndState_CaC::ShowStickLegend()
{
    return mMorphSettings.IsMorphTargetActive(mCACManager->GetCurrentState());
}
// 0x838ADB68
bool BackEndState_CaC::IsPaletteVisible(eCACColourPaletteItem paletteID) const
{
    bool isShowing = false;

    switch (paletteID)
    {
    case eCACColourPaletteItem_FacialHair:
        isShowing = mBeardSelector != NULL && mBeardSelector->GetStatus() == CACBeardSelectorInfo::eState_SelectingColour;
        break;
    case eCACColourPaletteItem_HeadHair:
        isShowing = mHairSelector != NULL && mHairSelector->GetStatus() == CACHairSelectorInfo::eState_SelectingColour;
        break;
    case eCACColourPaletteItem_SkinColour:
        isShowing = mSelectingColour != eCACColourPaletteItem_MAX && mPaletteVisibleStates[paletteID] == mCACManager->GetCurrentState();
    }




    return isShowing;
}
// 0x838ADCC8
int BackEndState_CaC::GetNumberPaletteItems(eCACColourPaletteItem paletteID) const
{
    return mNumPaletteItems[paletteID];
}
// 0x838ADCE8
int BackEndState_CaC::GetCurrentColourIndex(eCACColourPaletteItem paletteID) const
{
    int index = -1;

    switch (paletteID)
    {
    case eCACColourPaletteItem_FacialHair:
        index = mBeardSelector->GetColour();
        break;
    case eCACColourPaletteItem_HeadHair:
        index = mHairSelector->GetColour();
        break;
    case eCACColourPaletteItem_SkinColour:
        index = mCurrentColourChoice;
        break;
    default:
        XCORE_ASSERT_MSG(false, "Requested colour palette index for non-existant or unhandled colour palette id %d\n", paletteID);
    }
    return index;
}
// 0x838ADDB8
int BackEndState_CaC::GetPaletteIndex(eCACColourPaletteItem paletteID)
{
    BE::CACBackEnd *cacbe = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);
    int index = -1;

    switch (paletteID)
    {
    case eCACColourPaletteItem_FacialHair:
        index = cacbe->GetCharacterFacialHairColourIndex(BE::PLAYER1);
        break;
    case eCACColourPaletteItem_HeadHair:
        index = cacbe->GetCharacterHairColourIndex(BE::PLAYER1);
        break;
    case eCACColourPaletteItem_SkinColour:
        index = cacbe->GetCharacterSkinColourIndex(BE::PLAYER1);
        break;
    default:
        XCORE_ASSERT_MSG(false, "Requested colour palette index for non-existant or unhandled colour palette id %d\n", paletteID);
    }

    return index;
}
// 0x838ADE90
void BackEndState_CaC::SetPaletteIndex(eCACColourPaletteItem paletteID, int colourIndex)
{
    BE::CACBackEnd *cacbe = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);
    switch (paletteID)
    {
    case eCACColourPaletteItem_FacialHair:
        cacbe->SetCharacterFacialHairColourIndex(colourIndex, BE::PLAYER1);
        break;
    case eCACColourPaletteItem_HeadHair:
        cacbe->SetCharacterHairColourIndex(colourIndex, BE::PLAYER1);
        break;
    case eCACColourPaletteItem_SkinColour:
        cacbe->SetCharacterSkinColourIndex(colourIndex, BE::PLAYER1);
        break;
    default:
        XCORE_ASSERT_MSG(false, "Setting colour palette index for non-existant or unhandled colour palette id %d\n", paletteID);
    }
}
// 0x838ADF60
eCACColourPaletteItem BackEndState_CaC::GetColourPaletteItem(eCaCState state)
{
    eCACColourPaletteItem item = eCACColourPaletteItem_MAX;
    for (int i = 0; i < eCACColourPaletteItem_MAX && item == eCACColourPaletteItem_MAX; ++i)
    {
        if (state == mPaletteVisibleStates[i])
        {
            item = static_cast<eCACColourPaletteItem>(i);
        }
    }
    XCORE_ASSERT_MSG(item != eCACColourPaletteItem_MAX, "Colour palette item requested for state (%d) that doesn't have colour editing\n", state);
    return item;
}

/// HAL string ids of the board tuning texts (default; each setting's high or low half).
enum { kCaCTuneHAL_Default = 0x881F8EFAu, kCaCTuneHAL_TrucksHigh = 0x4790C4AFu, kCaCTuneHAL_TrucksLow = 0x7CF89FD1u,
       kCaCTuneHAL_WheelsHigh = 0xE8C375FAu, kCaCTuneHAL_WheelsLow = 0x3093B1F7u };

/// HAL string id of the text describing the selected board tuning setting.
// 0x838AE028
unsigned int BackEndState_CaC::GetCurrentBoardTuningMessage()
{
    unsigned int halid = kCaCTuneHAL_Default;
    float physDiffHalf = (kPhysicsClampMaximum - kPhysicsClampMinimum) / 2.0f;


    switch (mCACManager->GetCurrentState())
    {
    case eCaCState_BoardDetailed_Tune:

        switch (mCurrentPhysicsTunable)
        {
        case BE::ePhysicsSetting_TruckTightness:
            if (mPhysicsTunables[mCurrentPhysicsTunable] > physDiffHalf)
            {
                halid = kCaCTuneHAL_TrucksHigh;
            }
            else
            {
                halid = kCaCTuneHAL_TrucksLow;
            }
            break;
        case BE::ePhysicsSetting_WheelStiffness:

            if (mPhysicsTunables[mCurrentPhysicsTunable] > physDiffHalf)
            {
                halid = kCaCTuneHAL_WheelsHigh;
            }
            else
            {
                halid = kCaCTuneHAL_WheelsLow;
            }
        }




        break;
    default:
        XCORE_ASSERT_MSG(false, "Why are you requesting a board-tuning descriptive text string when NOT in a board-tuning screen (cac state %d)??\n", mCACManager->GetCurrentState());
    }
    return halid;
}
// 0x838AE1A0
float BackEndState_CaC::GetMorphTargetValue(eCaCMorphAxis axis) const
{
    BE::MORPH_ZONES zone = mMorphSettings.GetMorphZoneForTarget(mCACManager->GetCurrentState(), axis);
    if (zone != BE::MZONE_NONE)
    {
        return mMorphValues[zone];
    }
    XCORE_ASSERT_MSG(zone != BE::MZONE_NONE, "FE ERROR: Requesting morph target value in non-morphing CAC state. Current state is %d.", mCACManager->GetCurrentState());
    return 0.0f;
}

// 0x838AE268
#line 1847
float BackEndState_CaC::GetMorphTargetValue(BE::MORPH_ZONES zone) const
{
    XCORE_ASSERT(zone != BE::TOTAL_MORPH_ZONES);
    return mMorphValues[zone];
}
// 0x838AE2C8
void BackEndState_CaC::EnableInput()
{
    mInputStatus = eInputStatus_AllowInput;
}
// 0x838AE2E0
void BackEndState_CaC::DisableInput()
{
    mInputStatus = eInputStatus_DoNotAllowInput;
}

// 0x838AE2F8
void BackEndState_CaC::GetCurrentMorphRange(float *xmin, float *xmax, float *ymin, float *ymax) const
{
    eCaCState curstate = mCACManager->GetCurrentState();

    if (xmin != NULL)
    {
        mMorphSettings.GetMorphTargetMin(*xmin, curstate, eCaCMorphAxis_LeftX);
    }
    if (xmax != NULL)
    {
        mMorphSettings.GetMorphTargetMax(*xmax, curstate, eCaCMorphAxis_LeftX);
    }
    if (ymin != NULL)
    {
        mMorphSettings.GetMorphTargetMin(*ymin, curstate, eCaCMorphAxis_LeftY);
    }
    if (ymax != NULL)
    {
        mMorphSettings.GetMorphTargetMax(*ymax, curstate, eCaCMorphAxis_LeftY);
    }
}

/// HAL string ids of the price tag texts (balance when unaffordable; price locked/owned/free) and of
/// the "%d of %d items available" text.
enum
{
    kCaCPriceHAL_Unaffordable = 0xE9151E86u,
    kCaCPriceHAL_Locked = 0x024E5971u,
    kCaCPriceHAL_Owned = 0xF9E5085Eu,
    kCaCPriceHAL_Free = 0x306A6101u,
    kCaCItemsAvailableHAL = 0x1C00FC3Fu
};
















// 0x838AE3C8
bool BackEndState_CaC::IsBrandSelectionVisible() const
{
    return mBrandSelector->IsActive();
}
// 0x838AE3F8
bool BackEndState_CaC::IsBrandLogoVisibile() const
{
    return mBrandSelector->IsVisible();
}

// 0x838AE428
int BackEndState_CaC::GetCurrentBrandedItemsAvailable() const
{
    return mBrandSelector->GetCurrentAvailableCount();
}

// 0x838AE458
int BackEndState_CaC::GetCurrentBrandedItemsTotal() const
{
    return mBrandSelector->GetCurrentItemsCount();
}


// 0x838AE488
bool BackEndState_CaC::GetBrandClipForPosition(eastl::basic_string<char, eastl::allocator> &clipName, int position) const
{
    const char *flashClip = NULL;
    flashClip = mBrandSelector->GetBrandClipName(position);
    if (flashClip != NULL)
    {
        clipName = flashClip;
        return true;
    }

    return false;
}

// 0x838AE4F0
bool BackEndState_CaC::IsBrandAtPositionSponsor(int pos) const
{
    return mBrandSelector->IsSponsored(pos);
}
// 0x838AE528
int BackEndState_CaC::GetCurrentBrandSelected() const
{
    return mBrandSelector->GetCurrentIndex();
}
// 0x838AE558
unsigned int BackEndState_CaC::GetCurrentBrandNameHALIDSelected() const
{
    return mBrandSelector->GetCurrentBrandHAL();
}

// 0x838AE588
bool BackEndState_CaC::IsSelectionRingShowing() const
{
    return mRingStatus == eCACRingStatus_Showing;
}

// 0x838AE5A8
bool BackEndState_CaC::IsPriceTagShown() const
{
    XCORE_ASSERT_MSG(mPriceTag != NULL, "Request for IsPriceTagShown occurs and mPriceTag is NULL!");
    if (mPriceTag != NULL)
    {
        return mPriceTag->IsValid();
    }
    return false;
}

// 0x838AE628
bool BackEndState_CaC::RemoveItemAvailable() const
{
    switch (mCACManager->GetCurrentState())
    {
    case eCaCState_OutfitDetailed_Hat:
    case eCaCState_OutfitDetailed_TopOutside:
    case eCaCState_AccessoryDetailed_Glass:
    case eCaCState_AccessoryDetailed_Wrist:
    case eCaCState_AccessoryDetailed_Belt:
        return true;
    default:
        break;
    }

    return false;
}
/// HAL string id of a button's label in the current state's legend (0: no label).
// 0x838AE6B8
unsigned int BackEndState_CaC::GetButtonLabelHALID(int aptInputCode) const
{
    eCaCState curstate = mCACManager->GetCurrentState();
    unsigned int labelHALID = 0;

    // Find the current state's legend.
    const tButtonLegend *curlegend = NULL;
    int count = sizeof(mButtonLegend) / sizeof(mButtonLegend[0]);
    for (int i = 0; i < count && curlegend == NULL; ++i)
    {
        if (mButtonLegend[i].screen == curstate)
        {
            curlegend = &mButtonLegend[i];
        }
    }

    if (curlegend != NULL)
    {
        if (curstate < eCaCState_MAX)
        {
            switch (aptInputCode)
            {
            case eAptInput_AptStart:
                labelHALID = curlegend->start;
                break;
            case eAptInput_AptSelect:
                labelHALID = curlegend->back;
                break;
            case eAptInput_AptNext:
                labelHALID = curlegend->next;
                break;
            case eAptInput_AptPrevious:
                labelHALID = curlegend->previous;
                break;
            case eAptInput_AptOption:
                labelHALID = curlegend->option;
                break;
            case eAptInput_AptMisc:
                labelHALID = 0;
                if (PreviewItemAvailable(curstate))
                {
                    labelHALID = curlegend->misc;
                }
                break;
            case eAptInput_AptLStickUp:
            case eAptInput_AptLStickDown:
            case eAptInput_AptLStickLeft:
            case eAptInput_AptLStickRight:
                labelHALID = curlegend->lstick;
                break;
            case eAptInput_AptRStickUp:
            case eAptInput_AptRStickDown:
            case eAptInput_AptRStickLeft:
            case eAptInput_AptRStickRight:
                labelHALID = curlegend->rstick;
            }
        }
    }




    return labelHALID;
}









/// The price tag's balance line: the cash before buying a locked item, after buying an affordable
/// one, else the "not enough cash" text.
// 0x838AE8D0
void BackEndState_CaC::GetPriceTagBalance(eastl::basic_string<char, eastl::allocator> &balstr) const
{
    balstr.clear();
    XCORE_ASSERT_MSG(mPriceTag != NULL, "Request for price tag balance occurred when price tag information struct is NULL.");
    if (mPriceTag->IsValid())
    {
        char localizedString[128];
        if (mPriceTag->Locked())
        {
            EA::Localizer::LocalizerManager::FormatCurrency(localizedString, mPriceTag->FloatBalanceBeforePurchase(), true);
        }
        else if (mPriceTag->Affordable())
        {
            EA::Localizer::LocalizerManager::FormatCurrency(localizedString, mPriceTag->FloatBalanceAfterPurchase(), true);
        }
        else
        {
            EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", kCaCPriceHAL_Unaffordable);
        }
        balstr = localizedString;
    }
}

// 0x838AE9E0
bool BackEndState_CaC::HasSufficientFunds() const
{
    XCORE_ASSERT_MSG(mPriceTag != NULL, "Request for price tag balance occurred when price tag information struct is NULL.");
    if (mPriceTag != NULL && mPriceTag->IsValid())
    {
        return mPriceTag->Affordable();
    }
    return false;
}










/// The price tag's price line: "locked", "owned", the cost, or "free".
// 0x838AEA78
void BackEndState_CaC::GetPriceTagItemPrice(eastl::basic_string<char, eastl::allocator> &pricestr) const
{
    pricestr.clear();
    XCORE_ASSERT_MSG(mPriceTag != NULL, "Request for price tag cost occurred when price tag information struct is NULL.");
    if (mPriceTag != NULL && mPriceTag->IsValid())
    {
        char localizedString[128];
        if (mPriceTag->Locked())
        {
            EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", kCaCPriceHAL_Locked);
        }
        else if (mPriceTag->Owned())
        {
            EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", kCaCPriceHAL_Owned);
        }
        else
        {
            if (mPriceTag->Cost() > 0.0f)
            {
                EA::Localizer::LocalizerManager::FormatCurrency(localizedString, (float)mPriceTag->Cost(), true);
            }
            else
            {
                EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", kCaCPriceHAL_Free);
            }
        }
        pricestr = localizedString;
    }
}



/// True when the current ring item costs nothing: owned, or free and not locked.
// 0x838AEBF8
bool BackEndState_CaC::IsCurrentItemFree() const
{
    XCORE_ASSERT_MSG(mPriceTag != NULL, "Request for price tag item free occurred when price tag information struct is NULL.");
    if (mPriceTag != NULL)
    {







        return mPriceTag->Owned() || (mPriceTag->Cost() <= 0.0f && !mPriceTag->Locked());
    }
    return false;
}

// 0x838AECF0
void BackEndState_CaC::GetPriceTagCashOnHand(eastl::basic_string<char, eastl::allocator> &cashstr) const
{
    cashstr.clear();
    XCORE_ASSERT_MSG(mPriceTag != NULL, "Request for price tag cash on hand occurred when price tag information struct is NULL.");
    if (mPriceTag != NULL)
    {
        char localizedString[32];
        EA::Localizer::LocalizerManager::FormatCurrency(localizedString, (float)mPriceTag->BalanceBeforePurchase(), true);
        cashstr = localizedString;
    }
}

// 0x838AEDA0
bool BackEndState_CaC::GetCurrentRingItemLockedStatus() const
{
    XCORE_ASSERT_MSG(mPriceTag != NULL, "Request for price tag cash on hand occurred when price tag information struct is NULL.");
    if (mPriceTag != NULL && mPriceTag->IsValid())
    {
        return mPriceTag->Locked();
    }
    return false;
}

// 0x838AEE38
void BackEndState_CaC::GetCurrentRingItemBrand(eastl::basic_string<char, eastl::allocator> &brand) const
{
    brand.clear();
    XCORE_ASSERT_MSG(mPriceTag != NULL, "Request for price tag cash on hand occurred when price tag information struct is NULL.");
    if (mPriceTag != NULL && mPriceTag->IsValid())
    {
        char localizedString[128];
        EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", mPriceTag->Manufacturer());
        brand = localizedString;
    }
}
// 0x838AEEF8
bool BackEndState_CaC::IsHairStylePaletteVisible() const
{
    return mHairSelector->IsValid() && mHairSelector->GetStatus() == CACHairSelectorInfo::eState_SelectingStyle;
}
// 0x838AEF60
int BackEndState_CaC::GetHairStyleIndexSelected() const
{
    return mHairSelector->GetScreenIndex();
}
// 0x838AEF90
void BackEndState_CaC::GetLocalizedHairStyleDescription(eastl::basic_string<char, eastl::allocator> &desc) const
{
    desc.clear();
    if (mHairSelector->IsValid())
    {
        char localizedString[128];
        EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", mHairSelector->GetStyleHALDesc(mHairSelector->GetStyle()));
        desc = localizedString;
    }
}
// 0x838AF010
void BackEndState_CaC::GetHairStyleClipAtIndex(eastl::basic_string<char, eastl::allocator> &clipnm, int ind) const
{
    mHairSelector->GetFlashClipAtScreenIndex(clipnm, ind);
}
// 0x838AF050
void BackEndState_CaC::RotateCharacter(float rotateby)
{
    if (mCACManager->GetCurrentCategory() == eCaCCategory_Menu)
    {
        mCACManager->RotateCharacterByRadians(rotateby);
    }
}
// 0x838AF098
void BackEndState_CaC::UpdateMorph(eCaCMorphAxis axis, eCaCState curstate, float step)
{
    if (mMorphingEnabled)
    {
        BE::MORPH_ZONES zone = mMorphSettings.GetMorphZoneForTarget(curstate, axis);
        // Step the axis' zone within its range; tell the screen only when it moved past a tolerance.
        float step_multiplier = 1.0f;
        float max = 0.0f, min = 0.0f;
        mMorphSettings.GetMorphTargetMax(max, curstate, axis);
        mMorphSettings.GetMorphTargetMin(min, curstate, axis);

        mMorphSettings.GetMorphTargetStep(step_multiplier, curstate, axis);

        float newval = mMorphValues[zone] + step * step_multiplier;
        if (newval > max)
        {
            newval = max;
        }
        else if (newval < min)
        {
            newval = min;
        }

        float tolerance = 0.001f;

        if (fabs(newval - mMorphValues[zone]) >= tolerance)
        {
            mMorphValues[zone] = newval;

            mCACManager->UpdateMorphValue(zone, mMorphValues[zone]);
            mCACManager->SendEvent(eCaCEvent_BlendLeftYPos);
        }
    }
}
// 0x838AF248
bool BackEndState_CaC::IsBeardStylePaletteVisible() const
{






    return mBeardSelector != NULL && mBeardSelector->IsValid() && mBeardSelector->GetStatus() == CACBeardSelectorInfo::eState_SelectingStyle;
}
// 0x838AF2C0
int BackEndState_CaC::GetBeardStyleIndexSelected() const
{
    if (mBeardSelector != NULL && mBeardSelector->IsValid())
    {
        return mBeardSelector->GetScreenIndex();
    }
    return -1;
}
// 0x838AF320
void BackEndState_CaC::GetLocalizedBeardStyleDescription(eastl::basic_string<char, eastl::allocator> &desc) const
{
    desc.clear();
    if (mBeardSelector != NULL && mBeardSelector->IsValid())
    {
        char localizedString[128];
        EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", mBeardSelector->GetStyleHALDesc(mBeardSelector->GetStyle()));
        desc = localizedString;
    }
}
// 0x838AF3B0
void BackEndState_CaC::GetBeardStyleClipAtIndex(eastl::basic_string<char, eastl::allocator> &clipnm, int ind) const
{
    clipnm.clear();
    if (mBeardSelector != NULL)
    {
        mBeardSelector->GetFlashClipAtScreenIndex(clipnm, ind);
    }
}


// 0x838AF408
int BackEndState_CaC::GetSponsorshipStatus(BE::ProfileBackEnd::eSponsorType sponsorType) const
{
    return mCACManager->GetSponsorshipStatus(sponsorType);
}
/// Whether the misc button can preview: branded parts only once the brand's ring is up.
// 0x838AF440
bool BackEndState_CaC::PreviewItemAvailable(eCaCState curstate) const
{
    switch (curstate)
    {
    case eCaCState_OutfitDetailed_Hat:
    case eCaCState_OutfitDetailed_TopOutside:
    case eCaCState_OutfitDetailed_Shoes:
    case eCaCState_BoardDetailed_Deck:
    case eCaCState_BoardDetailed_Truck:
    case eCaCState_BoardDetailed_Wheel:





        return mBrandSelector->GetStatus() == CACBrandSelectorInfo::eStatus_Visible;
    default:
        break;
    }

    return true;
}
// 0x838AF4F0
bool BackEndState_CaC::IsSponsorMeterVisible() const
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    if (!profileBackEnd->IsNewProfile())
    {
        eCaCState state = mCACManager->GetCurrentState();


        bool showSponsorMeter = state == eCaCState_MenuCategory || state == eCaCState_MenuSubcategory || (state > eCaCState_HeadDetailed_FaceHair && state < eCaCState_BoardDetailed_Tune);
        return showSponsorMeter;
    }
    return false;
}

// 0x838AF5A0
void BackEndState_CaC::GetLocalizedItemsAvailableText(eastl::basic_string<char, eastl::allocator> &avail, int position) const
{
    int totalItems = mBrandSelector->GetItemsCount(position);
    int availItems = mBrandSelector->GetAvailableCount(position);
    char localizedString[512];
    EA::Localizer::LocalizerManager::FormatString(localizedString, kCaCItemsAvailableHAL, availItems, totalItems);
    avail = localizedString;
}
/// No items for this subcategory: back to the subcategory menu with a notification.
// 0x838AF618
void BackEndState_CaC::HandleNoItems()
{
    SetScreenState(eCaCState_MenuSubcategory);
    DisableInput();
    FrontEndManager &fe = SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> >::Get();
    fe.OpenPopup(eSk8FEPopup_CACNoItemsAvailable, this, ReturnFromUserNotification_NoItemsAvailable);
}
// 0x838AF678
void BackEndState_CaC::ReturnFromUserNotification_NoItemsAvailable(int popupid, int index, void *pObject)
{
    BackEndState_CaC *bestatecac = (BackEndState_CaC *)pObject;
    bestatecac->EnableInput();
}
// 0x838AF6B0
void BackEndState_CaC::HandleBeltNotSupported()
{
    SetScreenState(eCaCState_MenuSubcategory);
    DisableInput();
    FrontEndManager &fe = SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> >::Get();
    fe.OpenPopup(eSk8FEPopup_CACBeltNotSupported, this, ReturnFromUserNotification_BeltsUnsupported);
}
// 0x838AF710
void BackEndState_CaC::ReturnFromUserNotification_BeltsUnsupported(int popupid, int index, void *pObject)
{
    BackEndState_CaC *bestatecac = (BackEndState_CaC *)pObject;
    bestatecac->EnableInput();
}

} // namespace Sk8
