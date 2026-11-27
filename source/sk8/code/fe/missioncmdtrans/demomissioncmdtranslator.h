// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::DemoMissionCmdTranslator: Apt command translator of the demo mission HUD.

#ifndef FE_MISSIONCMDTRANS_DEMOMISSIONCMDTRANSLATOR_H
#define FE_MISSIONCMDTRANS_DEMOMISSIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "DemoMission" object: crowd intensity and its goal, time left and forfeit time.
class DemoMissionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetCrowdIntensity;
    static AptNativeFunction *psMethod_GetCrowdIntensityGoal;
    static AptNativeFunction *psMethod_GetTimeLeft;
    static AptNativeFunction *psMethod_GetForfeitTimeLeft;
    static AptNativeFunction *psMethod_GetTimeLeftInMinutes;

    DemoMissionCmdTranslator()
    : AptBaseCmdTranslator("DemoMission")
    {
    }

    virtual ~DemoMissionCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetCrowdIntensity(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCrowdIntensityGoal(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTimeLeft(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetForfeitTimeLeft(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTimeLeftInMinutes(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_MISSIONCMDTRANS_DEMOMISSIONCMDTRANSLATOR_H
