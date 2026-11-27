// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::DeathRaceMissionCmdTranslator: Apt command translator of the death race HUD.

#ifndef FE_MISSIONCMDTRANS_DEATHRACEMISSIONCMDTRANSLATOR_H
#define FE_MISSIONCMDTRANS_DEATHRACEMISSIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "DeathRaceMission" object: race setup, lap and race times, gates, penalties, standings.
class DeathRaceMissionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetTitle;
    static AptNativeFunction *psMethod_GetDescription;
    static AptNativeFunction *psMethod_GetInitialSetupRaceData;
    static AptNativeFunction *psMethod_GetRaceData;
    static AptNativeFunction *psMethod_GetLapTime;
    static AptNativeFunction *psMethod_GetRaceTime;
    static AptNativeFunction *psMethod_GetPlayerPosition;
    static AptNativeFunction *psMethod_GetGatesMissedAllowed;
    static AptNativeFunction *psMethod_GetTotalGates;
    static AptNativeFunction *psMethod_GetGatesMissed;
    static AptNativeFunction *psMethod_IsPlayerFinished;
    static AptNativeFunction *psMethod_GetPenaltyTime;
    static AptNativeFunction *psMethod_GetExpiringTime;
    static AptNativeFunction *psMethod_GetIsDNF;
    static AptNativeFunction *psMethod_GetCurrentGate;
    static AptNativeFunction *psMethod_IsDeathRace;

    DeathRaceMissionCmdTranslator()
    : AptBaseCmdTranslator("DeathRaceMission")
    {
    }

    virtual ~DeathRaceMissionCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetInitialSetupRaceData(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRaceData(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLapTime(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRaceTime(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerPosition(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetGatesMissedAllowed(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTotalGates(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetGatesMissed(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsPlayerFinished(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPenaltyTime(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetExpiringTime(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsDNF(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentGate(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsDeathRace(AptValue *pThis, int nParams);

private:
    static void LocalizeTime(char *localizedTimeStr, float time);
};

} // namespace FE
} // namespace Sk8

#endif // FE_MISSIONCMDTRANS_DEATHRACEMISSIONCMDTRANSLATOR_H
