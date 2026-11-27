// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::ProgressionCmdTranslator: the "Progression" Apt command translator (career progression screens).

#ifndef FE_GLOBALCMDTRANS_PROGRESSIONCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_PROGRESSIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash career screens call for spots and their scores, challenge and
/// mission cash, hero/anti-hero progression and coverage, sponsorships and unlocks.
class ProgressionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetSpotCount;
    static AptNativeFunction *psMethod_GetSpotTitle;
    static AptNativeFunction *psMethod_GetSpotDescription;
    static AptNativeFunction *psMethod_GetSpotStatus;
    static AptNativeFunction *psMethod_GetSpotScore;
    static AptNativeFunction *psMethod_SetWayPoint;
    static AptNativeFunction *psMethod_OpenOnlineLeaderBoard;
    static AptNativeFunction *psMethod_GetInitialSpotIndex;
    static AptNativeFunction *psMethod_GetActiveMissionCash;
    static AptNativeFunction *psMethod_GetActiveMissionWheelCash;
    static AptNativeFunction *psMethod_GetActiveMissionTruckCash;
    static AptNativeFunction *psMethod_GetActiveMissionBoardCash;
    static AptNativeFunction *psMethod_GetActiveMissionShoeCash;
    static AptNativeFunction *psMethod_GetHeroProgressionPercentage;
    static AptNativeFunction *psMethod_GetAntiHeroProgressionPercentage;
    static AptNativeFunction *psMethod_IsCompletedChallengeHero;
    static AptNativeFunction *psMethod_IsCompletedChallengeAntiHero;
    static AptNativeFunction *psMethod_IsActiveChallengeCoverageMoment;
    static AptNativeFunction *psMethod_IsActiveChallengeCompleted;
    static AptNativeFunction *psMethod_GetAllNewChallenges;
    static AptNativeFunction *psMethod_GetAllNewUnlockables;
    static AptNativeFunction *psMethod_GetHeroCoverageIndex;
    static AptNativeFunction *psMethod_GetAntiHeroCoverageIndex;
    static AptNativeFunction *psMethod_GetHeroCoverageCount;
    static AptNativeFunction *psMethod_GetAntiHeroCoverageCount;
    static AptNativeFunction *psMethod_GetWheelSponsorshipStatus;
    static AptNativeFunction *psMethod_GetTruckSponsorshipStatus;
    static AptNativeFunction *psMethod_GetShoeSponsorshipStatus;
    static AptNativeFunction *psMethod_GetBoardSponsorshipStatus;
    static AptNativeFunction *psMethod_GetUnlockPageNum;
    static AptNativeFunction *psMethod_GetUnlockState;
    static AptNativeFunction *psMethod_IsThrasherPathOpen;
    static AptNativeFunction *psMethod_IsHeroPathCompleted;
    static AptNativeFunction *psMethod_IsAntiHeroPathCompleted;
    static AptNativeFunction *psMethod_GetNumHeroCoveragesReceived;
    static AptNativeFunction *psMethod_GetNumAntiHeroCoveragesReceived;

    static AptValue *sMethod_GetSpotCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSpotTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSpotDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSpotStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSpotScore(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetWayPoint(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenOnlineLeaderBoard(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetInitialSpotIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetActiveMissionCash(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetActiveMissionWheelCash(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetActiveMissionTruckCash(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetActiveMissionBoardCash(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetActiveMissionShoeCash(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetHeroProgressionPercentage(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetAntiHeroProgressionPercentage(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsCompletedChallengeHero(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsCompletedChallengeAntiHero(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsActiveChallengeCoverageMoment(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsActiveChallengeCompleted(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetAllNewChallenges(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetAllNewUnlockables(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetHeroCoverageIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetAntiHeroCoverageIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetHeroCoverageCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetAntiHeroCoverageCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetWheelSponsorshipStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTruckSponsorshipStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetShoeSponsorshipStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBoardSponsorshipStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetUnlockPageNum(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetUnlockState(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsThrasherPathOpen(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsHeroPathCompleted(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsAntiHeroPathCompleted(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumHeroCoveragesReceived(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumAntiHeroCoveragesReceived(AptValue *pThis, int nParams);

    ProgressionCmdTranslator()
    : AptBaseCmdTranslator("Progression")
    {
    }

    virtual ~ProgressionCmdTranslator()
    {
    }

    virtual void Initialize();
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_PROGRESSIONCMDTRANSLATOR_H
