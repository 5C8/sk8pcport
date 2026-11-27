// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::BackpackCmdTranslator: Apt command translator of the backpack menu overlay.

#ifndef FE_OVERLAYCMDTRANS_BACKPACKCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_BACKPACKCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FEBackpack" object: open the map, logbook, CaC, Sidekick and trick tutorial screens.
class BackpackCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GotoPrevious;
    static AptNativeFunction *psMethod_OpenMap;
    static AptNativeFunction *psMethod_OpenLogbook;
    static AptNativeFunction *psMethod_OpenBible;
    static AptNativeFunction *psMethod_PullPauseState;
    static AptNativeFunction *psMethod_OpenSidekickCalls;
    static AptNativeFunction *psMethod_OpenSidekickMusic;
    static AptNativeFunction *psMethod_OpenSidekickOnline;
    static AptNativeFunction *psMethod_OpenSidekickMedia;
    static AptNativeFunction *psMethod_OpenTrickTutorial;
    static AptNativeFunction *psMethod_OpenCACBoards;
    static AptNativeFunction *psMethod_OpenCACClothes;
    static AptNativeFunction *psMethod_OpenCACAccessories;
    static AptNativeFunction *psMethod_GetIsXboxAndNoProfileSignedIn;
    static AptNativeFunction *psMethod_GetIsInFilmChallenge;
    static AptNativeFunction *psMethod_GetIsInNoSkateZone;

    BackpackCmdTranslator()
    : AptBaseCmdTranslator("FEBackpack")
    {
    }

    virtual ~BackpackCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GotoPrevious(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenMap(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenLogbook(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenBible(AptValue *pThis, int nParams);

    static AptValue *sMethod_PullPauseState(AptValue *, int);

    static AptValue *sMethod_OpenSidekickCalls(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenSidekickMusic(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenSidekickOnline(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenSidekickMedia(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenTrickTutorial(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenCACBoards(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenCACClothes(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenCACAccessories(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsXboxAndNoProfileSignedIn(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsInFilmChallenge(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsInNoSkateZone(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_BACKPACKCMDTRANSLATOR_H
