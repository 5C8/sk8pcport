// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::CaCCmdTranslator: Apt command translator of the create-a-skater (CAC) overlay: category labels, stick
/// legends, character details, colour/hair/beard palettes, board physics tuning, brand grid, price tag, sponsorship.

#include "caccmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/cac/bestate_cac.h"
#include "be/bestates/cac/bestate_cacdetails.h"
#include "Localizer/localizer.hpp"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the CAC and CAC details states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *CaCCmdTranslator::psMethod_GetCategoryLabel;
AptNativeFunction *CaCCmdTranslator::psMethod_GetSubcategoryLabel;
AptNativeFunction *CaCCmdTranslator::psMethod_GetSubProgressMenuShown;
AptNativeFunction *CaCCmdTranslator::psMethod_GetProgressMenuShown;
AptNativeFunction *CaCCmdTranslator::psMethod_GetMinSubcategory;
AptNativeFunction *CaCCmdTranslator::psMethod_GetMaxSubcategory;
AptNativeFunction *CaCCmdTranslator::psMethod_GetStickLegendShown;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCurrentCategoryIndex;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCharacterName;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCharacterNickname;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCharacterAge;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCharacterStance;
AptNativeFunction *CaCCmdTranslator::psMethod_IsCharacterStanceRegular;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCharacterStyle;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCharacterGestureSet;
AptNativeFunction *CaCCmdTranslator::psMethod_GetToneValue;
AptNativeFunction *CaCCmdTranslator::psMethod_GetStickLegendLeftXAxis;
AptNativeFunction *CaCCmdTranslator::psMethod_GetStickLegendLeftYAxis;
AptNativeFunction *CaCCmdTranslator::psMethod_GetStickLegendLeftXValue;
AptNativeFunction *CaCCmdTranslator::psMethod_GetStickLegendLeftYValue;
AptNativeFunction *CaCCmdTranslator::psMethod_GetPendingState;
AptNativeFunction *CaCCmdTranslator::psMethod_GetPhysicsTunableIndex;
AptNativeFunction *CaCCmdTranslator::psMethod_GetWheelStiffness;
AptNativeFunction *CaCCmdTranslator::psMethod_GetTruckTightness;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCurrentItemBrandName;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCurrentItemLocalizedCost;
AptNativeFunction *CaCCmdTranslator::psMethod_GetLocalizedCashAvailable;
AptNativeFunction *CaCCmdTranslator::psMethod_GetLocalizedBalanceOnItem;
AptNativeFunction *CaCCmdTranslator::psMethod_PlayerHasSufficientFunds;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCurrentItemLockedStatus;
AptNativeFunction *CaCCmdTranslator::psMethod_IsCurrentItemFree;
AptNativeFunction *CaCCmdTranslator::psMethod_IsColourPaletteVisible;
AptNativeFunction *CaCCmdTranslator::psMethod_GetNumColourPaletteChoices;
AptNativeFunction *CaCCmdTranslator::psMethod_GetColourPaletteIndex;
AptNativeFunction *CaCCmdTranslator::psMethod_GetWheelSponsorshipStatus;
AptNativeFunction *CaCCmdTranslator::psMethod_GetTruckSponsorshipStatus;
AptNativeFunction *CaCCmdTranslator::psMethod_GetShoeSponsorshipStatus;
AptNativeFunction *CaCCmdTranslator::psMethod_GetBoardSponsorshipStatus;
AptNativeFunction *CaCCmdTranslator::psMethod_GetBoardPhysicsTunableMessage;
AptNativeFunction *CaCCmdTranslator::psMethod_GetStickLegendXMin;
AptNativeFunction *CaCCmdTranslator::psMethod_GetStickLegendXMax;
AptNativeFunction *CaCCmdTranslator::psMethod_GetStickLegendYMin;
AptNativeFunction *CaCCmdTranslator::psMethod_GetStickLegendYMax;
AptNativeFunction *CaCCmdTranslator::psMethod_IsSelectionRingShowing;
AptNativeFunction *CaCCmdTranslator::psMethod_GetGridLogosXDiff;
AptNativeFunction *CaCCmdTranslator::psMethod_GetGridLogosYDiff;
AptNativeFunction *CaCCmdTranslator::psMethod_GetLogoClipname;
AptNativeFunction *CaCCmdTranslator::psMethod_GetLargeLogoFilename;
AptNativeFunction *CaCCmdTranslator::psMethod_GetHighlightedBrandIndex;
AptNativeFunction *CaCCmdTranslator::psMethod_IsBrandSelectionVisible;
AptNativeFunction *CaCCmdTranslator::psMethod_IsBrandLogoVisible;
AptNativeFunction *CaCCmdTranslator::psMethod_GetBrandNameSelected;
AptNativeFunction *CaCCmdTranslator::psMethod_GetGridLogosStartX;
AptNativeFunction *CaCCmdTranslator::psMethod_GetGridLogosStartY;
AptNativeFunction *CaCCmdTranslator::psMethod_IsPriceTagShown;
AptNativeFunction *CaCCmdTranslator::psMethod_GetButtonLegendLabel;
AptNativeFunction *CaCCmdTranslator::psMethod_IsHairStylePaletteVisible;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCurrentHairStyleIndex;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCurrentHairStyleDescription;
AptNativeFunction *CaCCmdTranslator::psMethod_GetHairstyleClipname;
AptNativeFunction *CaCCmdTranslator::psMethod_IsBeardStylePaletteVisible;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCurrentBeardStyleIndex;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCurrentBeardStyleDescription;
AptNativeFunction *CaCCmdTranslator::psMethod_GetBeardStyleClipname;
AptNativeFunction *CaCCmdTranslator::psMethod_IsSponsorshipMeterVisible;
AptNativeFunction *CaCCmdTranslator::psMethod_IsBrandSponsor;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCurrentItemsAvailableCount;
AptNativeFunction *CaCCmdTranslator::psMethod_GetCurrentItemsCount;
AptNativeFunction *CaCCmdTranslator::psMethod_GetItemsAvailableString;
static cVarFloatRef kCurrentTone("FE", "kCurrentTone", "Current Tone Value", 0.5, 0.0, 1.0, NULL);
static cVarIntRef kClipXDiff("FE_CAC", "kClipXDiff", "Difference between brand logos in grid X:", 88, 0, 200, NULL);
static cVarIntRef kClipYDiff("FE_CAC", "kClipYDiff", "Difference between brand logos in grid Y:", 88, 0, 200, NULL);
static cVarIntRef kClipXStart("FE_CAC", "kClipXStart", "Upper left x-coord of brand logos in grid:", 8, -200, 200, NULL);
static cVarIntRef kClipYStart("FE_CAC", "kClipYStart", "Upper left y-coord of brand logos in grid:", 1672, 1000, 2000, NULL);

enum
{
    kSubcategoryLabelUnknown = 0x881F8EFA    ///< String ID (hash) shown for a subcategory outside eCaCState's range.
};

// 0x837EF3C8
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void CaCCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetCategoryLabel);
    APT_REGISTER_METHOD(GetSubcategoryLabel);
    APT_REGISTER_METHOD(GetCurrentCategoryIndex);
    APT_REGISTER_METHOD(GetProgressMenuShown);
    APT_REGISTER_METHOD(GetSubProgressMenuShown);
    APT_REGISTER_METHOD(GetMaxSubcategory);
    APT_REGISTER_METHOD(GetMinSubcategory);
    APT_REGISTER_METHOD(GetPendingState);
    APT_REGISTER_METHOD(GetButtonLegendLabel);

    // Stick legend
    APT_REGISTER_METHOD(GetStickLegendShown);
    APT_REGISTER_METHOD(GetStickLegendLeftXAxis);
    APT_REGISTER_METHOD(GetStickLegendLeftYAxis);
    APT_REGISTER_METHOD(GetStickLegendLeftXValue);
    APT_REGISTER_METHOD(GetStickLegendLeftYValue);
    APT_REGISTER_METHOD(GetStickLegendXMin);
    APT_REGISTER_METHOD(GetStickLegendXMax);
    APT_REGISTER_METHOD(GetStickLegendYMin);
    APT_REGISTER_METHOD(GetStickLegendYMax);

    // Character details
    APT_REGISTER_METHOD(GetCharacterName);
    APT_REGISTER_METHOD(GetCharacterNickname);
    APT_REGISTER_METHOD(GetCharacterAge);
    APT_REGISTER_METHOD(GetCharacterGestureSet);
    APT_REGISTER_METHOD(GetCharacterStance);
    APT_REGISTER_METHOD(IsCharacterStanceRegular);
    APT_REGISTER_METHOD(GetCharacterStyle);

    // Skin tone and colour palettes
    APT_REGISTER_METHOD(GetToneValue);
    APT_REGISTER_METHOD(IsColourPaletteVisible);
    APT_REGISTER_METHOD(GetNumColourPaletteChoices);
    APT_REGISTER_METHOD(GetColourPaletteIndex);

    // Board physics tuning
    APT_REGISTER_METHOD(GetPhysicsTunableIndex);
    APT_REGISTER_METHOD(GetWheelStiffness);
    APT_REGISTER_METHOD(GetTruckTightness);
    APT_REGISTER_METHOD(GetBoardPhysicsTunableMessage);

    // Price tag
    APT_REGISTER_METHOD(GetCurrentItemBrandName);
    APT_REGISTER_METHOD(GetCurrentItemLocalizedCost);
    APT_REGISTER_METHOD(GetLocalizedCashAvailable);
    APT_REGISTER_METHOD(GetCurrentItemLockedStatus);
    APT_REGISTER_METHOD(IsCurrentItemFree);
    APT_REGISTER_METHOD(IsPriceTagShown);
    APT_REGISTER_METHOD(GetLocalizedBalanceOnItem);
    APT_REGISTER_METHOD(PlayerHasSufficientFunds);

    // Sponsorship
    APT_REGISTER_METHOD(IsSponsorshipMeterVisible);
    APT_REGISTER_METHOD(GetWheelSponsorshipStatus);
    APT_REGISTER_METHOD(GetTruckSponsorshipStatus);
    APT_REGISTER_METHOD(GetShoeSponsorshipStatus);
    APT_REGISTER_METHOD(GetBoardSponsorshipStatus);

    // Selection ring
    APT_REGISTER_METHOD(IsSelectionRingShowing);

    // Brand grid
    APT_REGISTER_METHOD(IsBrandSelectionVisible);
    APT_REGISTER_METHOD(IsBrandLogoVisible);
    APT_REGISTER_METHOD(GetGridLogosXDiff);
    APT_REGISTER_METHOD(GetGridLogosYDiff);
    APT_REGISTER_METHOD(GetLogoClipname);
    APT_REGISTER_METHOD(GetHighlightedBrandIndex);
    APT_REGISTER_METHOD(IsBrandSponsor);
    APT_REGISTER_METHOD(GetBrandNameSelected);
    APT_REGISTER_METHOD(GetGridLogosStartX);
    APT_REGISTER_METHOD(GetGridLogosStartY);
    APT_REGISTER_METHOD(GetItemsAvailableString);
    APT_REGISTER_METHOD(GetCurrentItemsAvailableCount);
    APT_REGISTER_METHOD(GetCurrentItemsCount);
    APT_REGISTER_METHOD(GetLargeLogoFilename);

    // Hair styles
    APT_REGISTER_METHOD(IsHairStylePaletteVisible);
    APT_REGISTER_METHOD(GetCurrentHairStyleIndex);
    APT_REGISTER_METHOD(GetCurrentHairStyleDescription);
    APT_REGISTER_METHOD(GetHairstyleClipname);

    // Beard styles
    APT_REGISTER_METHOD(IsBeardStylePaletteVisible);
    APT_REGISTER_METHOD(GetCurrentBeardStyleIndex);
    APT_REGISTER_METHOD(GetCurrentBeardStyleDescription);
    APT_REGISTER_METHOD(GetBeardStyleClipname);
}

// 0x837F01F0
/**
  \brief The localized label of a CAC category.
  \param pThis    Unused.
  \param nParams  One: the category (eCaCCategory, parameter 0).
  \return         The label as a string; empty for an invalid category.
*/
AptValue *CaCCmdTranslator::sMethod_GetCategoryLabel(AptValue *pThis, int nParams)
{
    int categoryID = GetIntParam(0);
    char localizedString[64];
    localizedString[0] = '\0';

    if (categoryID > eCaCCategory_None && categoryID < eCaCCategory_MAX)
    {
        Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
        unsigned int categoryNameID = cac->GetCategoryLabelLocalID(static_cast<eCaCCategory>(categoryID));
        EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", categoryNameID);
    }

    return AptValueFactory::CreateString(localizedString);
}

// 0x837F0280
/**
  \brief The localized label of a CAC subcategory (a CAC state).
  \param pThis    Unused.
  \param nParams  One: the subcategory (eCaCState, parameter 0).
  \return         The label as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetSubcategoryLabel(AptValue *pThis, int nParams)
{
    int subCategoryID = GetIntParam(0);
    char localizedString[64];

    if (subCategoryID > eCaCState_None && subCategoryID < eCaCState_MAX)
    {
        Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
        unsigned int subCategoryNameID = cac->GetSubcategoryLabelLocalID(static_cast<eCaCState>(subCategoryID));
        EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", subCategoryNameID);
    }
    else
    {
        EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", kSubcategoryLabelUnknown);
    }

    return AptValueFactory::CreateString(localizedString);
}

// 0x837F0320
/**
  \brief Whether the subcategory progress menu is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_GetSubProgressMenuShown(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->ShowSubprogressMenu());
}

// 0x837F0360
/**
  \brief Whether the category progress menu is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_GetProgressMenuShown(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->ShowProgressMenu());
}

// 0x837F03A0
/**
  \brief The first subcategory of the range the menu shows.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The subcategory (eCaCState) as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetMinSubcategory(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eCaCState min, max;
    cac->GetSubcategoryRangeToShow(min, max);
    return AptValueFactory::CreateInteger(min);
}

// 0x837F03F0
/**
  \brief The last subcategory of the range the menu shows.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The subcategory (eCaCState) as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetMaxSubcategory(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eCaCState min, max;
    cac->GetSubcategoryRangeToShow(min, max);
    return AptValueFactory::CreateInteger(max);
}

// 0x837F0440
/**
  \brief Whether the analog stick legend is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_GetStickLegendShown(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->ShowStickLegend());
}

// 0x837F0480
/**
  \brief The category the player is moving to.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The category (eCaCCategory) as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetCurrentCategoryIndex(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateInteger(cac->GetPendingCategory());
}

// 0x837F04C0
/**
  \brief The created skater's name.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetCharacterName(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaCDetails *cacdetail = static_cast<Sk8::BackEndState_CaCDetails *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaCDetails));
    char localizedString[32];

    EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:s}", cacdetail->GetCharacterName().c_str());

    return AptValueFactory::CreateString(localizedString);
}

// 0x837F0528
/**
  \brief The created skater's nickname: never implemented, returns a debug placeholder.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The placeholder text as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetCharacterNickname(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateString("#D(Not Implemented)");
}

// 0x837F0558
/**
  \brief The created skater's age: never implemented, returns a debug placeholder.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The placeholder text as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetCharacterAge(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateString("#D(Not Implemented)");
}

// 0x837F0588
/**
  \brief The created skater's stance name.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetCharacterStance(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaCDetails *cacdetail = static_cast<Sk8::BackEndState_CaCDetails *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaCDetails));
    eastl::string stanceName;
    cacdetail->GetCharacterStance(stanceName);
    return AptValueFactory::CreateString(stanceName.c_str());
}

// 0x837F0600
/**
  \brief Whether the created skater rides regular (not goofy).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_IsCharacterStanceRegular(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaCDetails *cacdetail = static_cast<Sk8::BackEndState_CaCDetails *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaCDetails));
    return AptValueFactory::CreateBoolean(cacdetail->IsStanceRegular());
}

// 0x837F0640
/**
  \brief The created skater's style name.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetCharacterStyle(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaCDetails *cacdetail = static_cast<Sk8::BackEndState_CaCDetails *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaCDetails));
    eastl::string styleName;
    cacdetail->GetCharacterStyle(styleName);
    return AptValueFactory::CreateString(styleName.c_str());
}

// 0x837F06B8
/**
  \brief The created skater's gesture set name.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetCharacterGestureSet(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaCDetails *cacdetail = static_cast<Sk8::BackEndState_CaCDetails *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaCDetails));
    eastl::string gestureName;
    cacdetail->GetCharacterGestureSet(gestureName);
    return AptValueFactory::CreateString(gestureName.c_str());
}

// 0x837F0730
/**
  \brief The skin tone value (console variable FE / kCurrentTone).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The tone as a float.
*/
AptValue *CaCCmdTranslator::sMethod_GetToneValue(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateFloat(kCurrentTone);
}

// 0x837F0768
/**
  \brief The stick legend's label for one direction of the left stick's X axis.
  \param pThis    Unused.
  \param nParams  One: the direction (parameter 0).
  \return         The label as a string, or undefined.
*/
AptValue *CaCCmdTranslator::sMethod_GetStickLegendLeftXAxis(AptValue *pThis, int nParams)
{
    int direction = GetIntParam(0);
    return CACCmdTrans_GetLabelForStickAxis(eCaCMorphAxis_LeftX, direction);
}

// 0x837F07A8
/**
  \brief The stick legend's label for one direction of the left stick's Y axis.
  \param pThis    Unused.
  \param nParams  One: the direction (parameter 0).
  \return         The label as a string, or undefined.
*/
AptValue *CaCCmdTranslator::sMethod_GetStickLegendLeftYAxis(AptValue *pThis, int nParams)
{
    int direction = GetIntParam(0);
    return CACCmdTrans_GetLabelForStickAxis(eCaCMorphAxis_LeftY, direction);
}

// 0x837F07E8
/**
  \brief The current value of the morph target on the left stick's X axis.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The value as a float.
*/
AptValue *CaCCmdTranslator::sMethod_GetStickLegendLeftXValue(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateFloat(cac->GetMorphTargetValue(eCaCMorphAxis_LeftX));
}

// 0x837F0830
/**
  \brief The current value of the morph target on the left stick's Y axis.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The value as a float.
*/
AptValue *CaCCmdTranslator::sMethod_GetStickLegendLeftYValue(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateFloat(cac->GetMorphTargetValue(eCaCMorphAxis_LeftY));
}

// 0x837F0878
/**
  \brief The CAC state (subcategory) being moved to.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The state (eCaCState) as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetPendingState(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateInteger(cac->GetPendingState());
}

// 0x837F08B8
/**
  \brief The board physics setting being tuned.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The setting (ePhysicsSettings) as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetPhysicsTunableIndex(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateInteger(cac->GetCurrentPhysicsTunable());
}

// 0x837F08F8
/**
  \brief The wheel stiffness setting.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The setting as a float.
*/
AptValue *CaCCmdTranslator::sMethod_GetWheelStiffness(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateFloat(cac->GetCurrentPhysicsSetting(Sk8::BE::ePhysicsSetting_WheelStiffness));
}

// 0x837F0940
/**
  \brief The truck tightness setting.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The setting as a float.
*/
AptValue *CaCCmdTranslator::sMethod_GetTruckTightness(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateFloat(cac->GetCurrentPhysicsSetting(Sk8::BE::ePhysicsSetting_TruckTightness));
}

// 0x837F0988
/**
  \brief The brand of the item under the selection ring.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The brand name as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetCurrentItemBrandName(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eastl::string brand;
    cac->GetCurrentRingItemBrand(brand);
    return AptValueFactory::CreateString(brand.c_str());
}

// 0x837F0A00
/**
  \brief The price tag's localized item price.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The price as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetCurrentItemLocalizedCost(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eastl::string cost;
    cac->GetPriceTagItemPrice(cost);
    return AptValueFactory::CreateString(cost.c_str());
}

// 0x837F0A78
/**
  \brief The price tag's localized cash on hand.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The amount as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetLocalizedCashAvailable(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eastl::string cashonhand;
    cac->GetPriceTagCashOnHand(cashonhand);
    return AptValueFactory::CreateString(cashonhand.c_str());
}

// 0x837F0AF0
/**
  \brief The price tag's localized balance after buying the item.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The amount as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetLocalizedBalanceOnItem(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eastl::string balance("");
    cac->GetPriceTagBalance(balance);

    return AptValueFactory::CreateString(balance.c_str());
}

// 0x837F0B70
/**
  \brief Whether the player can afford the item.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_PlayerHasSufficientFunds(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->HasSufficientFunds());
}

// 0x837F0BB0
/**
  \brief Whether the item under the selection ring is locked.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_GetCurrentItemLockedStatus(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->GetCurrentRingItemLockedStatus());
}

// 0x837F0BF0
/**
  \brief Whether the item under the selection ring costs nothing.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_IsCurrentItemFree(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->IsCurrentItemFree());
}

// 0x837F0C30
/**
  \brief Whether a colour palette is shown.
  \param pThis    Unused.
  \param nParams  One: the palette (eCACColourPaletteItem, parameter 0).
  \return         A boolean; false for an invalid palette.
*/
#line 374
AptValue *CaCCmdTranslator::sMethod_IsColourPaletteVisible(AptValue *pThis, int nParams)
{
    bool visible = false;
    int paletteid = GetIntParam(0);
    XCORE_ASSERT_MSG(paletteid >= 0 && paletteid < eCACColourPaletteItem_MAX, "Flash requested colour palette visibility for non-existant or unhandled palette id %d.\n", paletteid);

    if (paletteid >= 0 && paletteid < eCACColourPaletteItem_MAX)
    {
        Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
        visible = cac->IsPaletteVisible(static_cast<eCACColourPaletteItem>(paletteid));
    }
    return AptValueFactory::CreateBoolean(visible);
}

// 0x837F0CF0
/**
  \brief The number of colours in a palette.
  \param pThis    Unused.
  \param nParams  One: the palette (eCACColourPaletteItem, parameter 0).
  \return         The count as an integer; 0 for an invalid palette.
*/
#line 390
AptValue *CaCCmdTranslator::sMethod_GetNumColourPaletteChoices(AptValue *pThis, int nParams)
{
    int num = 0;
    int paletteid = GetIntParam(0);
    XCORE_ASSERT_MSG(paletteid >= 0 && paletteid < eCACColourPaletteItem_MAX, "Flash requested colour palette choices for non-existant or unhandled palette id %d.\n", paletteid);

    if (paletteid >= 0 && paletteid < eCACColourPaletteItem_MAX)
    {
        Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
        num = cac->GetNumberPaletteItems(static_cast<eCACColourPaletteItem>(paletteid));
    }
    return AptValueFactory::CreateInteger(num);
}

// 0x837F0DB0
/**
  \brief The colour selected in a palette.
  \param pThis    Unused.
  \param nParams  One: the palette (eCACColourPaletteItem, parameter 0).
  \return         The colour index as an integer; -1 for an invalid palette.
*/
#line 406
AptValue *CaCCmdTranslator::sMethod_GetColourPaletteIndex(AptValue *pThis, int nParams)
{
    int colourInd = -1;
    int paletteid = GetIntParam(0);
    XCORE_ASSERT_MSG(paletteid >= 0 && paletteid < eCACColourPaletteItem_MAX, "Flash requested colour palette choices for non-existant or unhandled palette id %d.\n", paletteid);
    if (paletteid >= 0 && paletteid < eCACColourPaletteItem_MAX)
    {
        Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
        colourInd = cac->GetCurrentColourIndex(static_cast<eCACColourPaletteItem>(paletteid));
    }
    return AptValueFactory::CreateInteger(colourInd);
}

// 0x837F0E70
/**
  \brief Builds the stick legend label for one direction of a morph axis.
  \param axis       The stick axis.
  \param direction  The direction along the axis.
  \return           The label as a string, or undefined when the current morph target has none.
*/
AptValue *CACCmdTrans_GetLabelForStickAxis(eCaCMorphAxis axis, int direction)
{
    AptValue *retval = NULL;
    char buf[256];

    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    if (cac->GetCurrentMorphTargetLabel(buf, sizeof(buf), axis, direction))
    {
        retval = AptValueFactory::CreateString(buf);
    }
    else
    {
        retval = AptValueFactory::CreateUndefined();
    }

    return retval;
}

// 0x837F0EE8
/**
  \brief The player's wheel sponsorship status.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The status as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetWheelSponsorshipStatus(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));

    return AptValueFactory::CreateInteger(cac->GetSponsorshipStatus(Sk8::BE::ProfileBackEnd::eSponsorType_Wheel));
}

// 0x837F0F30
/**
  \brief The player's truck sponsorship status.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The status as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetTruckSponsorshipStatus(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateInteger(cac->GetSponsorshipStatus(Sk8::BE::ProfileBackEnd::eSponsorType_Truck));
}

// 0x837F0F78
/**
  \brief The player's shoe sponsorship status.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The status as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetShoeSponsorshipStatus(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateInteger(cac->GetSponsorshipStatus(Sk8::BE::ProfileBackEnd::eSponsorType_Shoe));
}

// 0x837F0FC0
/**
  \brief The player's board sponsorship status.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The status as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetBoardSponsorshipStatus(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateInteger(cac->GetSponsorshipStatus(Sk8::BE::ProfileBackEnd::eSponsorType_Board));
}

// 0x837F1008
/**
  \brief The localized help message of the board physics setting being tuned.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The message as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetBoardPhysicsTunableMessage(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    char localizedString[128];
    EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", cac->GetCurrentBoardTuningMessage());
    return AptValueFactory::CreateString(localizedString);
}

// 0x837F1060
/**
  \brief The X minimum of the current morph target's range.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The value as a float.
*/
AptValue *CaCCmdTranslator::sMethod_GetStickLegendXMin(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    float val;
    cac->GetCurrentMorphRange(&val, NULL, NULL, NULL);
    return AptValueFactory::CreateFloat(val);
}

// 0x837F10B8
/**
  \brief The X maximum of the current morph target's range.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The value as a float.
*/
AptValue *CaCCmdTranslator::sMethod_GetStickLegendXMax(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    float val;
    cac->GetCurrentMorphRange(NULL, &val, NULL, NULL);
    return AptValueFactory::CreateFloat(val);
}

// 0x837F1110
/**
  \brief The Y minimum of the current morph target's range.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The value as a float.
*/
AptValue *CaCCmdTranslator::sMethod_GetStickLegendYMin(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    float val;
    cac->GetCurrentMorphRange(NULL, NULL, &val, NULL);
    return AptValueFactory::CreateFloat(val);
}

// 0x837F1168
/**
  \brief The Y maximum of the current morph target's range.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The value as a float.
*/
AptValue *CaCCmdTranslator::sMethod_GetStickLegendYMax(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    float val;
    cac->GetCurrentMorphRange(NULL, NULL, NULL, &val);
    return AptValueFactory::CreateFloat(val);
}

// 0x837F11C0
/**
  \brief Whether the item selection ring is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_IsSelectionRingShowing(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->IsSelectionRingShowing());
}

// 0x837F1200
/**
  \brief The horizontal spacing of the brand logo grid (console variable FE_CAC / kClipXDiff).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The spacing as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetGridLogosXDiff(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(kClipXDiff);
}

// 0x837F1238
/**
  \brief The vertical spacing of the brand logo grid (console variable FE_CAC / kClipYDiff).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The spacing as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetGridLogosYDiff(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(kClipYDiff);
}

// 0x837F1270
/**
  \brief The movie clip of the brand logo at a grid position.
  \param pThis    Unused.
  \param nParams  One: the grid position (parameter 0).
  \return         The clip name as a string, or undefined for an empty position.
*/
AptValue *CaCCmdTranslator::sMethod_GetLogoClipname(AptValue *pThis, int nParams)
{
    int logoPosition = GetIntParam(0);
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eastl::string clipName("");
    if (cac->GetBrandClipForPosition(clipName, logoPosition))
    {
        return AptValueFactory::CreateString(clipName.c_str());
    }
    return AptValueFactory::CreateUndefined();
}

// 0x837F1328
/**
  \brief The file of the large (256 pixel) sponsor logo of the brand at a grid position.
  \param pThis    Unused.
  \param nParams  One: the grid position (parameter 0).
  \return         The file name as a string, or undefined for an empty position.
*/
AptValue *CaCCmdTranslator::sMethod_GetLargeLogoFilename(AptValue *pThis, int nParams)
{
    int logoPosition = GetIntParam(0);
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eastl::string clipName("");
    if (cac->GetBrandClipForPosition(clipName, logoPosition))
    {
        clipName.make_lower();
        eastl::string temp;
        temp = "source/images/sponsorlogo256/";
        temp.append(clipName);
        temp.append(".swf");
        return AptValueFactory::CreateString(temp.c_str());
    }
    return AptValueFactory::CreateUndefined();
}

// 0x837F1438
/**
  \brief The brand highlighted in the brand grid.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The brand index as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetHighlightedBrandIndex(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateInteger(cac->GetCurrentBrandSelected());
}

// 0x837F1478
/**
  \brief Whether the brand grid is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_IsBrandSelectionVisible(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->IsBrandSelectionVisible());
}

// 0x837F14B8
/**
  \brief Whether the brand logo is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_IsBrandLogoVisible(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->IsBrandLogoVisibile());
}

// 0x837F14F8
/**
  \brief The localized name of the brand selected in the grid.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetBrandNameSelected(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    char localizedString[128];
    EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", cac->GetCurrentBrandNameHALIDSelected());
    return AptValueFactory::CreateString(localizedString);
}

// 0x837F1550
/**
  \brief The x coordinate of the brand logo grid's upper left corner (console variable FE_CAC / kClipXStart).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The coordinate as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetGridLogosStartX(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(kClipXStart);
}

// 0x837F1588
/**
  \brief The y coordinate of the brand logo grid's upper left corner (console variable FE_CAC / kClipYStart).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The coordinate as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetGridLogosStartY(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(kClipYStart);
}

// 0x837F15C0
/**
  \brief Whether the price tag is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_IsPriceTagShown(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->IsPriceTagShown());
}

// 0x837F1600
/**
  \brief The localized button legend label of an Apt input code.
  \param pThis    Unused.
  \param nParams  One: the Apt input code (parameter 0).
  \return         The label as a string; empty when the button has none.
*/
AptValue *CaCCmdTranslator::sMethod_GetButtonLegendLabel(AptValue *pThis, int nParams)
{
    int inputCode = GetIntParam(0);
    char localizedString[64];
    localizedString[0] = '\0';

    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    unsigned int buttonLabelID = cac->GetButtonLabelHALID(inputCode);
    if (buttonLabelID != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", buttonLabelID);
        return AptValueFactory::CreateString(localizedString);
    }

    return AptValueFactory::CreateString("");
}

// 0x837F1690
/**
  \brief Whether the hair style palette is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_IsHairStylePaletteVisible(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->IsHairStylePaletteVisible());
}

// 0x837F16D0
/**
  \brief The hair style selected in the palette.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The style index as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetCurrentHairStyleIndex(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateInteger(cac->GetHairStyleIndexSelected());
}

// 0x837F1710
/**
  \brief The localized description of the selected hair style.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The description as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetCurrentHairStyleDescription(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eastl::string hairdesc("");
    cac->GetLocalizedHairStyleDescription(hairdesc);
    return AptValueFactory::CreateString(hairdesc.c_str());
}

// 0x837F1790
/**
  \brief The movie clip of a hair style in the palette.
  \param pThis    Unused.
  \param nParams  One: the style index (parameter 0).
  \return         The clip name as a string, or undefined when the index has none.
*/
AptValue *CaCCmdTranslator::sMethod_GetHairstyleClipname(AptValue *pThis, int nParams)
{
    int ind = GetIntParam(0);
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eastl::string clipname("");
    cac->GetHairStyleClipAtIndex(clipname, ind);
    if (!clipname.empty())
    {
        return AptValueFactory::CreateString(clipname.c_str());
    }
    return AptValueFactory::CreateUndefined();
}

// 0x837F1850
/**
  \brief Whether the beard style palette is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_IsBeardStylePaletteVisible(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->IsBeardStylePaletteVisible());
}

// 0x837F1890
/**
  \brief The beard style selected in the palette.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The style index as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetCurrentBeardStyleIndex(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateInteger(cac->GetBeardStyleIndexSelected());
}

// 0x837F18D0
/**
  \brief The localized description of the selected beard style.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The description as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetCurrentBeardStyleDescription(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eastl::string hairdesc("");
    cac->GetLocalizedBeardStyleDescription(hairdesc);
    return AptValueFactory::CreateString(hairdesc.c_str());
}

// 0x837F1950
/**
  \brief The movie clip of a beard style in the palette.
  \param pThis    Unused.
  \param nParams  One: the style index (parameter 0).
  \return         The clip name as a string, or undefined when the index has none.
*/
AptValue *CaCCmdTranslator::sMethod_GetBeardStyleClipname(AptValue *pThis, int nParams)
{
    int ind = GetIntParam(0);
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eastl::string clipname("");
    cac->GetBeardStyleClipAtIndex(clipname, ind);
    if (!clipname.empty())
    {
        return AptValueFactory::CreateString(clipname.c_str());
    }
    return AptValueFactory::CreateUndefined();
}

// 0x837F1A10
/**
  \brief Whether the sponsorship meter is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_IsSponsorshipMeterVisible(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->IsSponsorMeterVisible());
}

// 0x837F1A50
/**
  \brief Whether the brand at a grid position sponsors the player.
  \param pThis    Unused.
  \param nParams  One: the grid position (parameter 0).
  \return         A boolean.
*/
AptValue *CaCCmdTranslator::sMethod_IsBrandSponsor(AptValue *pThis, int nParams)
{
    int logoPosition = GetIntParam(0);
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateBoolean(cac->IsBrandAtPositionSponsor(logoPosition));
}

// 0x837F1AA0
/**
  \brief The number of items of the selected brand the player may use.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetCurrentItemsAvailableCount(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateInteger(cac->GetCurrentBrandedItemsAvailable());
}

// 0x837F1AE0
/**
  \brief The number of items of the selected brand.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *CaCCmdTranslator::sMethod_GetCurrentItemsCount(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    return AptValueFactory::CreateInteger(cac->GetCurrentBrandedItemsTotal());
}

// 0x837F1B20
/**
  \brief The localized "items available" text of the brand at a grid position.
  \param pThis    Unused.
  \param nParams  One: the grid position (parameter 0).
  \return         The text as a string.
*/
AptValue *CaCCmdTranslator::sMethod_GetItemsAvailableString(AptValue *pThis, int nParams)
{
    int logoPosition = GetIntParam(0);
    Sk8::BackEndState_CaC *cac = static_cast<Sk8::BackEndState_CaC *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_CaC));
    eastl::string itemsAvail;
    cac->GetLocalizedItemsAvailableText(itemsAvail, logoPosition);
    return AptValueFactory::CreateString(itemsAvail.c_str());
}

} // namespace FE
} // namespace Sk8
