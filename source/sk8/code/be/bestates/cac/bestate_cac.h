// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_CaC: back-end state of Create-a-Character (the skater editor).

#ifndef BE_BESTATES_CAC_BESTATE_CAC_H
#define BE_BESTATES_CAC_BESTATE_CAC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"
#include "be/be_profile.h"
#include "be/bestates/bestate.h"
#include "be/cac/cacmorphparams.h"
#include "command/commanddata.h"
#include "fe/fe_thumbnail.h"
#include "net/netinterfaces.h"

namespace Sk8 {
namespace FE {

class CaCManager;

} // namespace FE

namespace BE {

class CACPricetag;

} // namespace BE

class CACBeardSelectorInfo;
class CACBrandSelectorInfo;
class CACHairSelectorInfo;

/// Back-end state of Create-a-Character: the category and subcategory menus, the item ring (by
/// brand), colour palettes, hair and beard styles, face/body morphs, board tuning, the price tag and
/// sponsor meter, and saving the skater on exit.
class BackEndState_CaC : public BackEndState
{
public:
    /// How the skater is saved on exit.
    enum eCACSavingStatus
    {
        eCACSavingStatus_None = 0,
        eCACSavingStatus_NoMemcardSave = 1,
        eCACSavingStatus_ConfirmNoMemcardSave = 2,
        eCACSavingStatus_MemcardSave = 3,
    };

    /// Whether the state takes input.
    enum eInputStatus
    {
        eInputStatus_AllowInput = 0,
        eInputStatus_DoNotAllowInput = 1,
    };

    /// State of the item selection ring.
    enum eCACRingStatus
    {
        eCACRingStatus_Loading = 0,
        eCACRingStatus_Showing = 1,
        eCACRingStatus_Hiding = 2,
    };

    /// Button legend of one CaC screen: the HAL string id of each button's label.
    struct tButtonLegend
    {
        FE::eCaCState screen;
        unsigned int start;
        unsigned int back;
        unsigned int next;
        unsigned int previous;
        unsigned int option;
        unsigned int misc;
        unsigned int lstick;
        unsigned int rstick;
    };

private:
    static const int mNumPaletteItems[3];
    static const FE::eCaCState mPaletteVisibleStates[3];
    // In-class initializers: the binary has COMDAT copies (0x820BC6DC, 0x820BC6E0), no definition.
    static const int kBrandGridColumns = 4;
    static const int kNumBrandSortedStates = 4;
    static const BackEndState_CaC::tButtonLegend mButtonLegend[];
    float mPhysicsTunables[2];
    FE::eCaCState mStateMemory[7];
    float mMorphValues[11];
    int mCurrentPhysicsTunable;
    FE::eCACColourPaletteItem mSelectingColour;
    int mCurrentColourChoice;
    BE::CACMorphParams mMorphSettings;
    eUserAcceptStatus mUserAcceptStatus;
    BackEndState_CaC::eInputStatus mInputStatus;
    Net::Ptr<Net::IPresenceHandle> mPresenceHandler;
    FE::CaCManager *mCACManager;
    BackEndState_CaC::eCACRingStatus mRingStatus;
    bool mPartPreview;
    bool mMorphingEnabled;
    BE::CACPricetag *mPriceTag;
    unsigned int mRingBrand;
    CACHairSelectorInfo *mHairSelector;
    CACBeardSelectorInfo *mBeardSelector;
    CACBrandSelectorInfo *mBrandSelector;
    BackEndState_CaC::eCACSavingStatus mSavingStatus;

public:
    BackEndState_CaC();

    virtual ~BackEndState_CaC();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnLoaded();

    virtual void OnUpdate(unsigned int dT);

    virtual void SetState(int state);

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    float GetCurrentPhysicsSetting(BE::ePhysicsSettings physicsSlot) const;

    // 0x838363A8
    BE::ePhysicsSettings GetCurrentPhysicsTunable()
    {
        return static_cast<BE::ePhysicsSettings>(mCurrentPhysicsTunable);
    }

    FE::eCaCState GetPendingState();

    FE::eCaCCategory GetPendingCategory();

    float GetCurrentPlayerCash();

    void SetPendingState(FE::eCaCState state);

    unsigned int GetCategoryLabelLocalID(FE::eCaCCategory cat);

    unsigned int GetSubcategoryLabelLocalID(FE::eCaCState subcat);

    bool ShowProgressMenu() const;

    bool ShowSubprogressMenu() const;

    void GetSubcategoryRangeToShow(FE::eCaCState &min, FE::eCaCState &max);

    bool ShowStickLegend();

    bool IsCommitable();

    // 0x82C20BD8
    bool IsCompleteWithoutSaving() const
    {
        return mUserAcceptStatus == eUserAcceptStatus_AcceptChangesWithoutSave;
    }

    // 0x82C20BF8
    bool IsBackingOut() const
    {
        return mUserAcceptStatus == eUserAcceptStatus_BackOutOfCAC;
    }

    unsigned int GetCurrentBoardTuningMessage();

    void EnableInput();

    void DisableInput();

    bool IsSponsorMeterVisible() const;

    int GetSponsorshipStatus(BE::ProfileBackEnd::eSponsorType sponsorType) const;

    bool IsPaletteVisible(FE::eCACColourPaletteItem paletteID) const;

    int GetNumberPaletteItems(FE::eCACColourPaletteItem paletteID) const;

    int GetCurrentColourIndex(FE::eCACColourPaletteItem paletteID) const;

    bool IsHairStylePaletteVisible() const;

    int GetHairStyleIndexSelected() const;

    void GetLocalizedHairStyleDescription(eastl::basic_string<char,eastl::allocator> &desc) const;

    void GetHairStyleClipAtIndex(eastl::basic_string<char,eastl::allocator> &clipnm, int ind) const;

    bool IsBeardStylePaletteVisible() const;

    int GetBeardStyleIndexSelected() const;

    void GetLocalizedBeardStyleDescription(eastl::basic_string<char,eastl::allocator> &desc) const;

    void GetBeardStyleClipAtIndex(eastl::basic_string<char,eastl::allocator> &clipnm, int ind) const;

    bool IsSelectionRingShowing() const;

    bool IsBrandSelectionVisible() const;

    bool IsBrandLogoVisibile() const;

    unsigned int GetCurrentBrandNameHALIDSelected() const;

    bool GetBrandClipForPosition(eastl::basic_string<char,eastl::allocator> &clipName, int position) const;

    int GetCurrentBrandSelected() const;

    bool IsBrandAtPositionSponsor(int pos) const;

    int GetCurrentBrandedItemsAvailable() const;

    int GetCurrentBrandedItemsTotal() const;

    void GetLocalizedItemsAvailableText(eastl::basic_string<char,eastl::allocator> &avail, int position) const;

    bool IsPriceTagShown() const;

    void GetPriceTagBalance(eastl::basic_string<char,eastl::allocator> &balstr) const;

    void GetPriceTagItemPrice(eastl::basic_string<char,eastl::allocator> &pricestr) const;

    void GetPriceTagCashOnHand(eastl::basic_string<char,eastl::allocator> &cashstr) const;

    void GetCurrentRingItemBrand(eastl::basic_string<char,eastl::allocator> &brand) const;

    bool GetCurrentRingItemLockedStatus() const;

    bool HasSufficientFunds() const;

    bool IsCurrentItemFree() const;

    char *GetCurrentMorphTargetLabel(char *buffer, int buflen, FE::eCaCMorphAxis axis, int direction) const;

    void GetCurrentMorphRange(float *xmin, float *xmax, float *ymin, float *ymax) const;

    float GetMorphTargetValue(FE::eCaCMorphAxis axis) const;

    float GetMorphTargetValue(BE::MORPH_ZONES zone) const;

    bool RemoveItemAvailable() const;

    unsigned int GetButtonLabelHALID(int aptInputCode) const;

    void SetAcceptStatus(eUserAcceptStatus acceptStatus);

    void HandleSaveAndExit(BackEndState_CaC::eCACSavingStatus saveStatus);

    void CommitChanges();

private:
    static void CommitConfirmationCallback(int popupid, int index, void *pObject);

    static void NoCommitConfirmationCallback(int popupid, int index, void *pObject);

    static void ReturnFromUserNotification_NoItemsAvailable(int popupid, int index, void *pObject);

    static void ReturnFromUserNotification_BeltsUnsupported(int popupid, int index, void *pObject);

    void InitScreenElementsForState(FE::eCaCState state);

    bool HandleCategoryMenuInput(int keycode, int controller);

    bool HandleSubcategoryMenuInput(int keycode, int controller);

    bool HandleBoardTuningInput(int keycode, int controller);

    bool HandleBodyColourInput(int keycode, int controller);

    bool HandleMorphInput(int keycode, int controller);

    bool HandleRingInput(int keycode, int controller);

    bool HandleBrandSortedRingInput(int keycode, int controller);

    void HandleBrandSelection(int keycode, int controller);

    void HandleBrandSelectedRingItem(int keycode, int controller);

    bool HandleBeardItemInput(int keycode, int controller);

    void HandleBeardStyleSelection(int keycode);

    void HandleBeardColourSelection(int keycode);

    bool HandleHairItemInput(int keycode, int controller);

    void HandleHairStyleSelection(int keycode);

    void HandleHairColourSelection(int keycode);

    void HandleNoItems();

    void HandleBeltNotSupported();

    FE::eCACColourPaletteItem GetColourPaletteItem(FE::eCaCState state);

    void SetPaletteIndex(FE::eCACColourPaletteItem paletteID, int colourIndex);

    int GetPaletteIndex(FE::eCACColourPaletteItem paletteID);

    void SetScreenState(int givenState);

    void ResetMemory();

    void ShowRing(unsigned int brandHALid);

    void HideRing();

    void RingNext();

    void RingPrevious();

    void RotateCharacter(float rotateby);

    void UpdateMorph(FE::eCaCMorphAxis axis, FE::eCaCState curstate, float step);

    void HandleAcceptBack(FE::eCaCState pendingState, FE::eCaCState actualState, FE::eFESoundMessage playSound, FE::eCaCEvent screenEvent, FE::eCaCAnimation animToPlay);

    void SetCurrentIdleAnimation(FE::eCaCState state);

    bool MorphingEnabled(FE::eCaCState state) const;

    bool PreviewItemAvailable(FE::eCaCState curstate) const;
};

} // namespace Sk8

#endif // BE_BESTATES_CAC_BESTATE_CAC_H
