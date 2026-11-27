// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::SkateMissionCmdTranslator: Apt command translator of the S.K.A.T.E. mission HUD.

#ifndef FE_MISSIONCMDTRANS_SKATEMISSIONCMDTRANSLATOR_H
#define FE_MISSIONCMDTRANS_SKATEMISSIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "SkateMission" object: players, scores, leader, and the tricks of each ABD list.
class SkateMissionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetTitle;
    static AptNativeFunction *psMethod_GetNumPlayers;
    static AptNativeFunction *psMethod_GetPlayerName;
    static AptNativeFunction *psMethod_GetPlayerScore;
    static AptNativeFunction *psMethod_GetPlayerLeader;
    static AptNativeFunction *psMethod_GetActivePlayerIndex;
    static AptNativeFunction *psMethod_GetTrickDisplayIndex;
    static AptNativeFunction *psMethod_GetTrickLanded;
    static AptNativeFunction *psMethod_IsTrickMirrored;
    static AptNativeFunction *psMethod_DidTrickSucceed;
    static AptNativeFunction *psMethod_GetNumABDs;
    static AptNativeFunction *psMethod_GetABDTrick;
    static AptNativeFunction *psMethod_GetNumTricksInABD;
    static AptNativeFunction *psMethod_GetABDIndex;

    SkateMissionCmdTranslator()
    : AptBaseCmdTranslator("SkateMission")
    {
    }

    virtual ~SkateMissionCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumPlayers(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerScore(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerLeader(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetActivePlayerIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTrickDisplayIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTrickLanded(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsTrickMirrored(AptValue *pThis, int nParams);

    static AptValue *sMethod_DidTrickSucceed(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumABDs(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetABDTrick(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumTricksInABD(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetABDIndex(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_MISSIONCMDTRANS_SKATEMISSIONCMDTRANSLATOR_H
