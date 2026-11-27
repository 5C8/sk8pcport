// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::JamMissionCmdTranslator: Apt command translator of the jam mission HUD.

#ifndef FE_MISSIONCMDTRANS_JAMMISSIONCMDTRANSLATOR_H
#define FE_MISSIONCMDTRANS_JAMMISSIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "JamMission" object: rounds, time left and forfeit time.
class JamMissionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetCurrentRound;
    static AptNativeFunction *psMethod_GetMaxRounds;
    static AptNativeFunction *psMethod_GetTimeLeft;
    static AptNativeFunction *psMethod_GetForfeitTimeLeft;
    static AptNativeFunction *psMethod_GetTimeLeftInMinutes;

    JamMissionCmdTranslator()
    : AptBaseCmdTranslator("JamMission")
    {
    }

    virtual ~JamMissionCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetCurrentRound(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMaxRounds(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTimeLeft(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetForfeitTimeLeft(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTimeLeftInMinutes(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_MISSIONCMDTRANS_JAMMISSIONCMDTRANSLATOR_H
