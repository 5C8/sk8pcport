// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::StatisticCmdTranslator: the "Stats" Apt command translator.

#ifndef FE_GLOBALCMDTRANS_STATISTICCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_STATISTICCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions for the log book and stats screens: career statistics, milestones, personal bests,
/// past missions, magazine coverage and injury counts.
class StatisticCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetStatCount;
    static AptNativeFunction *psMethod_GetStatTitle;
    static AptNativeFunction *psMethod_GetStatValueText;
    static AptNativeFunction *psMethod_GetMilestoneCount;
    static AptNativeFunction *psMethod_GetMilestoneTitle;
    static AptNativeFunction *psMethod_GetMilestoneValueText;
    static AptNativeFunction *psMethod_IsMilestoneAchieved;
    static AptNativeFunction *psMethod_GetNewPersonalBests;
    static AptNativeFunction *psMethod_GetPersonalBestCount;
    static AptNativeFunction *psMethod_GetPersonalBestTitle;
    static AptNativeFunction *psMethod_GetPersonalBestValueText;
    static AptNativeFunction *psMethod_GetPastMissionCount;
    static AptNativeFunction *psMethod_GetPastMissionHeader;
    static AptNativeFunction *psMethod_GetPastMissionTitle;
    static AptNativeFunction *psMethod_GetPastMissionStatus;
    static AptNativeFunction *psMethod_GetPastMissionScore;
    static AptNativeFunction *psMethod_GetPastMissionPath;
    static AptNativeFunction *psMethod_IsCoverageUnlocked;
    static AptNativeFunction *psMethod_GetCoverageState;
    static AptNativeFunction *psMethod_GetInjuryCount;
    static AptNativeFunction *psMethod_SetSelectedPastEventIndex;
    static AptNativeFunction *psMethod_GetJackedPenalty;

    StatisticCmdTranslator()
    : AptBaseCmdTranslator("Stats")
    {
    }

    virtual ~StatisticCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetStatCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStatTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStatValueText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMilestoneCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMilestoneTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMilestoneValueText(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsMilestoneAchieved(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNewPersonalBests(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPersonalBestCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPersonalBestTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPersonalBestValueText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPastMissionCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPastMissionHeader(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPastMissionTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPastMissionStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPastMissionScore(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPastMissionPath(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsCoverageUnlocked(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCoverageState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetInjuryCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetSelectedPastEventIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetJackedPenalty(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_STATISTICCMDTRANSLATOR_H
