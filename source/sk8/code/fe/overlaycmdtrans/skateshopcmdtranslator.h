// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::SkateShopCmdTranslator: Apt command translator of the skate shop and sponsor screens.

#ifndef FE_OVERLAYCMDTRANS_SKATESHOPCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_SKATESHOPCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "SkateShop" object: boards, shoes, trucks, wheels, magazines and sponsors.
class SkateShopCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_ExitCoffeeTable;
    static AptNativeFunction *psMethod_OnMenuSelect;
    static AptNativeFunction *psMethod_EnterSponsersState;
    static AptNativeFunction *psMethod_EnterMagazinesState;
    static AptNativeFunction *psMethod_GetMagazineState;
    static AptNativeFunction *psMethod_GetSponserState;
    static AptNativeFunction *psMethod_GetSponsorBonusValue;
    static AptNativeFunction *psMethod_GetAppendString;
    static AptNativeFunction *psMethod_GetAppendStringNonHash;
    static AptNativeFunction *psMethod_GetPrimarySponsorMessage;
    static AptNativeFunction *psMethod_GetSecondarySponsorMessage;
    static AptNativeFunction *psMethod_GetSponsorStateText;
    static AptNativeFunction *psMethod_GetProfileName;
    static AptNativeFunction *psMethod_GetSkateShopType;
    static AptNativeFunction *psMethod_OpenSponsorConfirmationPopup;
    static AptNativeFunction *psMethod_GetCoverageState;
    static AptNativeFunction *psMethod_GetBoardCount;
    static AptNativeFunction *psMethod_GetBoardName;
    static AptNativeFunction *psMethod_GetBoardProName;
    static AptNativeFunction *psMethod_GetBoardInfoName;
    static AptNativeFunction *psMethod_GetBoardIconName;
    static AptNativeFunction *psMethod_GetShoeCount;
    static AptNativeFunction *psMethod_GetShoeName;
    static AptNativeFunction *psMethod_GetShoeProName;
    static AptNativeFunction *psMethod_GetShoeInfoName;
    static AptNativeFunction *psMethod_GetShoeIconName;
    static AptNativeFunction *psMethod_GetTruckCount;
    static AptNativeFunction *psMethod_GetTruckName;
    static AptNativeFunction *psMethod_GetTruckProName;
    static AptNativeFunction *psMethod_GetTruckInfoName;
    static AptNativeFunction *psMethod_GetTruckIconName;
    static AptNativeFunction *psMethod_GetWheelCount;
    static AptNativeFunction *psMethod_GetWheelName;
    static AptNativeFunction *psMethod_GetWheelProName;
    static AptNativeFunction *psMethod_GetWheelInfoName;
    static AptNativeFunction *psMethod_GetWheelIconName;
    static AptNativeFunction *psMethod_IsMagUnlocked;
    static AptNativeFunction *psMethod_LoadMagazineThumbnail;
    static AptNativeFunction *psMethod_GetIsSponsorVideoUnlocked;

    SkateShopCmdTranslator()
    : AptBaseCmdTranslator("SkateShop")
    {
    }

    virtual ~SkateShopCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_ExitCoffeeTable(AptValue *pThis, int nParams);

    static AptValue *sMethod_OnMenuSelect(AptValue *pThis, int nParams);

    static AptValue *sMethod_EnterSponsersState(AptValue *pThis, int nParams);

    static AptValue *sMethod_EnterMagazinesState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMagazineState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSponserState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSponsorBonusValue(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetAppendString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetAppendStringNonHash(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPrimarySponsorMessage(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSecondarySponsorMessage(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSponsorStateText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetProfileName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSkateShopType(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenSponsorConfirmationPopup(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCoverageState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBoardCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBoardName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBoardProName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBoardInfoName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBoardIconName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetShoeCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetShoeName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetShoeProName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetShoeInfoName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetShoeIconName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTruckCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTruckName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTruckProName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTruckInfoName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTruckIconName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetWheelCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetWheelName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetWheelProName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetWheelInfoName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetWheelIconName(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsMagUnlocked(AptValue *pThis, int nParams);

    static AptValue *sMethod_LoadMagazineThumbnail(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsSponsorVideoUnlocked(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_SKATESHOPCMDTRANSLATOR_H
