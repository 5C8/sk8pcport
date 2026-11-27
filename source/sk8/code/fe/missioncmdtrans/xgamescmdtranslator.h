// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::XGamesCmdTranslator: Apt command translator of the X Games competition HUD.

#ifndef FE_MISSIONCMDTRANS_XGAMESCMDTRANSLATOR_H
#define FE_MISSIONCMDTRANS_XGAMESCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "XGames" object: players, rounds, forfeit time, standings and leaderboard rows.
class XGamesCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetStandingsSlotTitle;
    static AptNativeFunction *psMethod_GetStandingsSlotValue;
    static AptNativeFunction *psMethod_GetStandingsRow;
    static AptNativeFunction *psMethod_GetNumPlayers;
    static AptNativeFunction *psMethod_GetCurrentRound;
    static AptNativeFunction *psMethod_GetPlayerName;
    static AptNativeFunction *psMethod_GetCurrentPlayerPosition;
    static AptNativeFunction *psMethod_GetForfeitTimeLeft;
    static AptNativeFunction *psMethod_GetLeaderboardSelectedOption;

    XGamesCmdTranslator()
    : AptBaseCmdTranslator("XGames")
    {
    }

    virtual ~XGamesCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetStandingsSlotTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStandingsSlotValue(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStandingsRow(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumPlayers(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentRound(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentPlayerPosition(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetForfeitTimeLeft(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLeaderboardSelectedOption(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_MISSIONCMDTRANS_XGAMESCMDTRANSLATOR_H
