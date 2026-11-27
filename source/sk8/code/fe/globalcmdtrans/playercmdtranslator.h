// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::PlayerCmdTranslator: the "Player" Apt command translator.

#ifndef FE_GLOBALCMDTRANS_PLAYERCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_PLAYERCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions for the players of the current game (from the players back end): their number, short and long
/// names, scores and controller indices.
class PlayerCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetNumPlayers;
    static AptNativeFunction *psMethod_GetPlayerName;
    static AptNativeFunction *psMethod_GetPlayerLongName;
    static AptNativeFunction *psMethod_GetPlayerScore;
    static AptNativeFunction *psMethod_GetPlayerControllerIndex;

    PlayerCmdTranslator()
    : AptBaseCmdTranslator("Player")
    {
    }

    virtual ~PlayerCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetNumPlayers(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerLongName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerScore(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayerControllerIndex(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_PLAYERCMDTRANSLATOR_H
