// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::PartyPlayCmdTranslator: the "FEPartyPlay" Apt command translator (party play setup and turn screens).

#ifndef FE_FECMDTRANS_PARTYPLAYCMDTRANSLATOR_H
#define FE_FECMDTRANS_PARTYPLAYCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end calls to show the party play players, their skaters and
/// controllers, and the chosen game and location.
class PartyPlayCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetCurrentPlayerString;
    static AptNativeFunction *psMethod_GetPlayerIndex;
    static AptNativeFunction *psMethod_GetPlayerCount;
    static AptNativeFunction *psMethod_GetSkaterIndex;
    static AptNativeFunction *psMethod_GetSkaterName;
    static AptNativeFunction *psMethod_GetPortraitFile;
    static AptNativeFunction *psMethod_GetGameFile;
    static AptNativeFunction *psMethod_GetGameName;
    static AptNativeFunction *psMethod_GetGameDescription;
    static AptNativeFunction *psMethod_GetLocationName;
    static AptNativeFunction *psMethod_GetLocationFile;
    static AptNativeFunction *psMethod_GetControllerIndex;
    static AptNativeFunction *psMethod_GetControllerStatus;
    static AptNativeFunction *psMethod_GetPlayerStatus;
    static AptNativeFunction *psMethod_GetPartyPlaySelection;

    PartyPlayCmdTranslator()
    : AptBaseCmdTranslator("FEPartyPlay")
    {
    }

    virtual ~PartyPlayCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetCurrentPlayerString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSkaterIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSkaterName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPortraitFile(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetGameFile(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetGameName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetGameDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocationName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocationFile(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetControllerIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetControllerStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPartyPlaySelection(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_FECMDTRANS_PARTYPLAYCMDTRANSLATOR_H
