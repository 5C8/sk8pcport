// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::MapCmdTranslator: Apt command translator of the city map overlay.

#ifndef FE_OVERLAYCMDTRANS_MAPCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_MAPCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "Map" object: cursor, districts, icons, markers, challenge and spot popups, teleport.
class MapCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_SetViewDistrict;
    static AptNativeFunction *psMethod_GetViewDistrict;
    static AptNativeFunction *psMethod_SetCursorPosition;
    static AptNativeFunction *psMethod_GetCursorPositionX;
    static AptNativeFunction *psMethod_GetCursorPositionY;
    static AptNativeFunction *psMethod_SetMarker;
    static AptNativeFunction *psMethod_RemoveMarker;
    static AptNativeFunction *psMethod_GetMarkerPosition;
    static AptNativeFunction *psMethod_SetScreenState;
    static AptNativeFunction *psMethod_GetProgressionDetails;
    static AptNativeFunction *psMethod_GetLocationUnlocked;
    static AptNativeFunction *psMethod_GetUnlockableLocationDistrict;
    static AptNativeFunction *psMethod_GetLegendIcons;
    static AptNativeFunction *psMethod_GetChallengeIcons;
    static AptNativeFunction *psMethod_SetIconHilighted;
    static AptNativeFunction *psMethod_GetIconHilighted;
    static AptNativeFunction *psMethod_GetPopupFile;
    static AptNativeFunction *psMethod_DoChallengeDialog;
    static AptNativeFunction *psMethod_DoTrainStationDialog;
    static AptNativeFunction *psMethod_GetSkaterLocationOnMainMap;
    static AptNativeFunction *psMethod_GetChallengePopupDetail;
    static AptNativeFunction *psMethod_GetSpotPopupDetail;
    static AptNativeFunction *psMethod_GetMiniMapDistrict;
    static AptNativeFunction *psMethod_GetHUDFilmState;
    static AptNativeFunction *psMethod_GetIconName;
    static AptNativeFunction *psMethod_GetCoverageState;
    static AptNativeFunction *psMethod_GetAnalogueInputX;
    static AptNativeFunction *psMethod_GetAnalogueInputY;
    static AptNativeFunction *psMethod_GetYAHOrientationInDegree;
private:
    static eastl::basic_string<char,eastl::allocator> mTeleportLocation;

public:
    MapCmdTranslator()
    : AptBaseCmdTranslator("Map")
    {
    }

    virtual ~MapCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_SetViewDistrict(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetViewDistrict(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetCursorPosition(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCursorPositionX(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCursorPositionY(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetMarker(AptValue *pThis, int nParams);

    static AptValue *sMethod_RemoveMarker(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMarkerPosition(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetScreenState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetProgressionDetails(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocationUnlocked(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetUnlockableLocationDistrict(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLegendIcons(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetChallengeIcons(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetIconHilighted(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIconHilighted(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPopupFile(AptValue *pThis, int nParams);

    static AptValue *sMethod_DoChallengeDialog(AptValue *pThis, int nParams);

    static AptValue *sMethod_DoTrainStationDialog(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSkaterLocationOnMainMap(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetChallengePopupDetail(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSpotPopupDetail(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMiniMapDistrict(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetHUDFilmState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIconName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCoverageState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetAnalogueInputX(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetAnalogueInputY(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetYAHOrientationInDegree(AptValue *pThis, int nParams);

    static void PopupCallback(int popupid, int index, void *pObject);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_MAPCMDTRANSLATOR_H
