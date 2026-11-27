// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::LeaderBoardCmdTranslator: Apt command translator of the leaderboard overlay.

#ifndef FE_OVERLAYCMDTRANS_LEADERBOARDCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_LEADERBOARDCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FELeaderboard" object: titles, rows, columns, refresh, timers, gamer cards.
class LeaderBoardCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetNumberOfPlayers;
    static AptNativeFunction *psMethod_GetLeaderBoardTitle;
    static AptNativeFunction *psMethod_GetLeaderBoardTitleDetails;
    static AptNativeFunction *psMethod_GetRowHeader;
    static AptNativeFunction *psMethod_GetOptionsEnum;
    static AptNativeFunction *psMethod_GetRowData;
    static AptNativeFunction *psMethod_GetBottomState;
    static AptNativeFunction *psMethod_GetMessage;
    static AptNativeFunction *psMethod_GetNumColumns;
    static AptNativeFunction *psMethod_FormatPositionName;
    static AptNativeFunction *psMethod_ShowGamerCard;
    static AptNativeFunction *psMethod_ShowPlayerReview;
    static AptNativeFunction *psMethod_GetVoipStatus;
    static AptNativeFunction *psMethod_GetTimerText;
    static AptNativeFunction *psMethod_LeaveEvent;
    static AptNativeFunction *psMethod_GetPlayerIndex;
    static AptNativeFunction *psMethod_CheckForRefresh;
    static AptNativeFunction *psMethod_GetIsDoRefresh;

    LeaderBoardCmdTranslator()
    : AptBaseCmdTranslator("FELeaderboard")
    {
    }

    virtual ~LeaderBoardCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetNumberOfPlayers(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLeaderBoardTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLeaderBoardTitleDetails(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRowHeader(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOptionsEnum(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRowData(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBottomState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMessage(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumColumns(AptValue *pThis, int nParams);

    static AptValue *sMethod_FormatPositionName(AptValue *pThis, int nParams);

    static AptValue *sMethod_ShowGamerCard(AptValue *pThis, int nParams);

    static AptValue *sMethod_ShowPlayerReview(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetVoipStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTimerText(AptValue *pThis, int nParams);

    static AptValue *sMethod_LeaveEvent(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_CheckForRefresh(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsDoRefresh(AptValue *pThis, int nParams);

    static void LocalizeTime(char *localizedTimeStr, float time);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_LEADERBOARDCMDTRANSLATOR_H
