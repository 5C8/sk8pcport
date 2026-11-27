// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::BestTrickMissionCmdTranslator: Apt command translator of the best trick mission HUD.

#ifndef FE_MISSIONCMDTRANS_BESTTRICKMISSIONCMDTRANSLATOR_H
#define FE_MISSIONCMDTRANS_BESTTRICKMISSIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Apt command translator "BestTrickMission": gives the best trick mission's screens the current and
/// maximum round and the time left (also as minutes, and before a forfeit).
class BestTrickMissionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetCurrentRound;
    static AptNativeFunction *psMethod_GetMaxRounds;
    static AptNativeFunction *psMethod_GetTimeLeft;
    static AptNativeFunction *psMethod_GetForfeitTimeLeft;
    static AptNativeFunction *psMethod_GetTimeLeftInMinutes;

    BestTrickMissionCmdTranslator()
    : AptBaseCmdTranslator("BestTrickMission")
    {
    }

    virtual ~BestTrickMissionCmdTranslator()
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

#endif // FE_MISSIONCMDTRANS_BESTTRICKMISSIONCMDTRANSLATOR_H
