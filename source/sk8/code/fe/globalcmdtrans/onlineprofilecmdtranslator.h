// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::OnlineProfileCmdTranslator: the "onlineprofile" Apt command translator.

#ifndef FE_GLOBALCMDTRANS_ONLINEPROFILECMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_ONLINEPROFILECMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {

class BackEndState_Profile;

namespace FE {

/// Native functions for the online profile screen (BackEndState_Profile): ranked points, games played and wins, best
/// event, progression and ranks per mode, profile type and media headers, formatted for display.
class OnlineProfileCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_IsDataInitialized;
    static AptNativeFunction *psMethod_GetName;
    static AptNativeFunction *psMethod_GetRankedRacePoints;
    static AptNativeFunction *psMethod_GetRankedTrickPoints;
    static AptNativeFunction *psMethod_GetRankedTotalPoints;
    static AptNativeFunction *psMethod_GetRankedTrickPlayed;
    static AptNativeFunction *psMethod_GetRankedTotalPlayed;
    static AptNativeFunction *psMethod_GetRankedRacePlayed;
    static AptNativeFunction *psMethod_GetRankedTrickWins;
    static AptNativeFunction *psMethod_GetRankedRaceWins;
    static AptNativeFunction *psMethod_GetBestEvent;
    static AptNativeFunction *psMethod_IsProgressionInitialized;
    static AptNativeFunction *psMethod_GetRaceProgression;
    static AptNativeFunction *psMethod_GetTrickProgression;
    static AptNativeFunction *psMethod_GetOverallRank;
    static AptNativeFunction *psMethod_GetTrickRank;
    static AptNativeFunction *psMethod_GetSkateRank;
    static AptNativeFunction *psMethod_GetOwnTheSpotRank;
    static AptNativeFunction *psMethod_GetJamRank;
    static AptNativeFunction *psMethod_GetBestTrickRank;
    static AptNativeFunction *psMethod_GetRaceRank;
    static AptNativeFunction *psMethod_GetDeathRaceRank;
    static AptNativeFunction *psMethod_GetP2PRank;
    static AptNativeFunction *psMethod_GetProfileType;
    static AptNativeFunction *psMethod_GetMediaHeader;
    static AptNativeFunction *psMethod_GetPhotoHeader;
    static AptNativeFunction *psMethod_GetVideoHeader;
    static AptNativeFunction *psMethod_GetIsFromGuide;

    OnlineProfileCmdTranslator()
    : AptBaseCmdTranslator("onlineprofile")
    {
    }

    virtual ~OnlineProfileCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_IsDataInitialized(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRankedRacePoints(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRankedTrickPoints(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRankedTotalPoints(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRankedTrickPlayed(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRankedTotalPlayed(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRankedRacePlayed(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRankedTrickWins(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRankedRaceWins(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBestEvent(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsProgressionInitialized(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRaceProgression(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTrickProgression(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOverallRank(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTrickRank(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSkateRank(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOwnTheSpotRank(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetJamRank(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBestTrickRank(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRaceRank(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetDeathRaceRank(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetP2PRank(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetProfileType(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMediaHeader(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPhotoHeader(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetVideoHeader(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsFromGuide(AptValue *pThis, int nParams);

private:
    static Sk8::BackEndState_Profile *GetBEStateProfile();

    static void FormatRankingOutput(char *buf, int val);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_ONLINEPROFILECMDTRANSLATOR_H
