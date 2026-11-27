// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::OnlineLeaderboardCmdTranslator: the "OnlineLeaderboard" Apt command translator.

#ifndef FE_GLOBALCMDTRANS_ONLINELEADERBOARDCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_ONLINELEADERBOARDCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions for the online leaderboard screen: board type and mode, readiness, entries, the local user's
/// entry and position, and the spot the board belongs to.
class OnlineLeaderboardCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetType;
    static AptNativeFunction *psMethod_GetMode;
    static AptNativeFunction *psMethod_GetIsReady;
    static AptNativeFunction *psMethod_GetNumEntries;
    static AptNativeFunction *psMethod_GetEntry;
    static AptNativeFunction *psMethod_GetLocalUserEntry;
    static AptNativeFunction *psMethod_SetDirty;
    static AptNativeFunction *psMethod_SetReady;
    static AptNativeFunction *psMethod_IsLocalUserInList;
    static AptNativeFunction *psMethod_GetIsFirstTimeSinceDataUpdate;
    static AptNativeFunction *psMethod_GetMyScoreStartingIndex;
    static AptNativeFunction *psMethod_GetSpotName;
    static AptNativeFunction *psMethod_GetIsOTSFromCareer;

    OnlineLeaderboardCmdTranslator()
    : AptBaseCmdTranslator("OnlineLeaderboard")
    {
    }

    virtual ~OnlineLeaderboardCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetType(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMode(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsReady(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumEntries(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetEntry(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalUserEntry(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetDirty(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetReady(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsLocalUserInList(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsFirstTimeSinceDataUpdate(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMyScoreStartingIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSpotName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsOTSFromCareer(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_ONLINELEADERBOARDCMDTRANSLATOR_H
