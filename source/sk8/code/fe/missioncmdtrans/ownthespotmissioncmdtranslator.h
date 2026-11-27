// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::OwnTheSpotMissionCmdTranslator: Apt command translator of the own-the-spot mission HUD.

#ifndef FE_MISSIONCMDTRANS_OWNTHESPOTMISSIONCMDTRANSLATOR_H
#define FE_MISSIONCMDTRANS_OWNTHESPOTMISSIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "OwnTheSpotMission" object: active player, round, score to beat, failure text.
class OwnTheSpotMissionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetActivePlayerIndex;
    static AptNativeFunction *psMethod_GetActivePlayerName;
    static AptNativeFunction *psMethod_GetScoreToBeat;
    static AptNativeFunction *psMethod_GetFailedText;
    static AptNativeFunction *psMethod_GetCurrentRound;

    OwnTheSpotMissionCmdTranslator()
    : AptBaseCmdTranslator("OwnTheSpotMission")
    {
    }

    virtual ~OwnTheSpotMissionCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetActivePlayerIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetActivePlayerName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetScoreToBeat(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFailedText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentRound(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_MISSIONCMDTRANS_OWNTHESPOTMISSIONCMDTRANSLATOR_H
