// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::CaCCmdTranslator: Apt command translator of Create-a-Character (skater, gear and board customisation).

#ifndef FE_OVERLAYCMDTRANS_CACCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_CACCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "CaC" object: categories, items, brands, styles, morph axes, prices and balance.
class CaCCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetCategoryLabel;
    static AptNativeFunction *psMethod_GetSubcategoryLabel;
    static AptNativeFunction *psMethod_GetCurrentCategoryIndex;
    static AptNativeFunction *psMethod_GetProgressMenuShown;
    static AptNativeFunction *psMethod_GetSubProgressMenuShown;
    static AptNativeFunction *psMethod_GetMaxSubcategory;
    static AptNativeFunction *psMethod_GetMinSubcategory;
    static AptNativeFunction *psMethod_GetPendingState;
    static AptNativeFunction *psMethod_GetButtonLegendLabel;
    static AptNativeFunction *psMethod_GetStickLegendShown;
    static AptNativeFunction *psMethod_GetStickLegendLeftXAxis;
    static AptNativeFunction *psMethod_GetStickLegendLeftYAxis;
    static AptNativeFunction *psMethod_GetStickLegendLeftXValue;
    static AptNativeFunction *psMethod_GetStickLegendLeftYValue;
    static AptNativeFunction *psMethod_GetStickLegendXMin;
    static AptNativeFunction *psMethod_GetStickLegendXMax;
    static AptNativeFunction *psMethod_GetStickLegendYMin;
    static AptNativeFunction *psMethod_GetStickLegendYMax;
    static AptNativeFunction *psMethod_GetCharacterName;
    static AptNativeFunction *psMethod_GetCharacterNickname;
    static AptNativeFunction *psMethod_GetCharacterAge;
    static AptNativeFunction *psMethod_GetCharacterGestureSet;
    static AptNativeFunction *psMethod_GetCharacterStance;
    static AptNativeFunction *psMethod_IsCharacterStanceRegular;
    static AptNativeFunction *psMethod_GetCharacterStyle;
    static AptNativeFunction *psMethod_GetToneValue;
    static AptNativeFunction *psMethod_IsColourPaletteVisible;
    static AptNativeFunction *psMethod_GetNumColourPaletteChoices;
    static AptNativeFunction *psMethod_GetColourPaletteIndex;
    static AptNativeFunction *psMethod_GetPhysicsTunableIndex;
    static AptNativeFunction *psMethod_GetWheelStiffness;
    static AptNativeFunction *psMethod_GetTruckTightness;
    static AptNativeFunction *psMethod_GetBoardPhysicsTunableMessage;
    static AptNativeFunction *psMethod_GetCurrentItemBrandName;
    static AptNativeFunction *psMethod_GetCurrentItemLocalizedCost;
    static AptNativeFunction *psMethod_GetLocalizedCashAvailable;
    static AptNativeFunction *psMethod_GetLocalizedBalanceOnItem;
    static AptNativeFunction *psMethod_GetCurrentItemLockedStatus;
    static AptNativeFunction *psMethod_IsCurrentItemFree;
    static AptNativeFunction *psMethod_IsPriceTagShown;
    static AptNativeFunction *psMethod_PlayerHasSufficientFunds;
    static AptNativeFunction *psMethod_IsSponsorshipMeterVisible;
    static AptNativeFunction *psMethod_GetWheelSponsorshipStatus;
    static AptNativeFunction *psMethod_GetTruckSponsorshipStatus;
    static AptNativeFunction *psMethod_GetShoeSponsorshipStatus;
    static AptNativeFunction *psMethod_GetBoardSponsorshipStatus;
    static AptNativeFunction *psMethod_IsSelectionRingShowing;
    static AptNativeFunction *psMethod_IsBrandSponsor;
    static AptNativeFunction *psMethod_IsBrandSelectionVisible;
    static AptNativeFunction *psMethod_IsBrandLogoVisible;
    static AptNativeFunction *psMethod_GetGridLogosXDiff;
    static AptNativeFunction *psMethod_GetGridLogosYDiff;
    static AptNativeFunction *psMethod_GetLogoClipname;
    static AptNativeFunction *psMethod_GetHighlightedBrandIndex;
    static AptNativeFunction *psMethod_GetBrandNameSelected;
    static AptNativeFunction *psMethod_GetGridLogosStartX;
    static AptNativeFunction *psMethod_GetGridLogosStartY;
    static AptNativeFunction *psMethod_GetItemsAvailableString;
    static AptNativeFunction *psMethod_GetCurrentItemsAvailableCount;
    static AptNativeFunction *psMethod_GetCurrentItemsCount;
    static AptNativeFunction *psMethod_GetLargeLogoFilename;
    static AptNativeFunction *psMethod_IsHairStylePaletteVisible;
    static AptNativeFunction *psMethod_GetCurrentHairStyleIndex;
    static AptNativeFunction *psMethod_GetCurrentHairStyleDescription;
    static AptNativeFunction *psMethod_GetHairstyleClipname;
    static AptNativeFunction *psMethod_IsBeardStylePaletteVisible;
    static AptNativeFunction *psMethod_GetCurrentBeardStyleIndex;
    static AptNativeFunction *psMethod_GetCurrentBeardStyleDescription;
    static AptNativeFunction *psMethod_GetBeardStyleClipname;

    CaCCmdTranslator()
    : AptBaseCmdTranslator("CaC")
    {
    }

    virtual ~CaCCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetCategoryLabel(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSubcategoryLabel(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentCategoryIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetProgressMenuShown(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSubProgressMenuShown(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMaxSubcategory(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMinSubcategory(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPendingState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetButtonLegendLabel(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStickLegendShown(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStickLegendLeftXAxis(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStickLegendLeftYAxis(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStickLegendLeftXValue(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStickLegendLeftYValue(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStickLegendXMin(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStickLegendXMax(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStickLegendYMin(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStickLegendYMax(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCharacterName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCharacterNickname(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCharacterAge(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCharacterGestureSet(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCharacterStance(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsCharacterStanceRegular(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCharacterStyle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetToneValue(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsColourPaletteVisible(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumColourPaletteChoices(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetColourPaletteIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPhysicsTunableIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetWheelStiffness(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTruckTightness(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBoardPhysicsTunableMessage(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentItemBrandName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentItemLocalizedCost(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalizedCashAvailable(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalizedBalanceOnItem(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentItemLockedStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsCurrentItemFree(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsPriceTagShown(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayerHasSufficientFunds(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsSponsorshipMeterVisible(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetWheelSponsorshipStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTruckSponsorshipStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetShoeSponsorshipStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBoardSponsorshipStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsSelectionRingShowing(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsBrandSponsor(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsBrandSelectionVisible(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsBrandLogoVisible(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetGridLogosXDiff(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetGridLogosYDiff(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLogoClipname(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetHighlightedBrandIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBrandNameSelected(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetGridLogosStartX(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetGridLogosStartY(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetItemsAvailableString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentItemsAvailableCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentItemsCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLargeLogoFilename(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsHairStylePaletteVisible(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentHairStyleIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentHairStyleDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetHairstyleClipname(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsBeardStylePaletteVisible(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentBeardStyleIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentBeardStyleDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBeardStyleClipname(AptValue *pThis, int nParams);
};

AptValue *CACCmdTrans_GetLabelForStickAxis(eCaCMorphAxis axis, int direction);

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_CACCMDTRANSLATOR_H
