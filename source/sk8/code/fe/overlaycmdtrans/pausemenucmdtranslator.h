// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::PauseMenuCmdTranslator: Apt command translator of the pause menu.

#ifndef FE_OVERLAYCMDTRANS_PAUSEMENUCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_PAUSEMENUCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FEPauseMenu" object: pause options, cheats, audio and brightness settings, tips.
class PauseMenuCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GotoHowToPlayScreen;
    static AptNativeFunction *psMethod_GetNumPauseOptions;
    static AptNativeFunction *psMethod_GetPauseOptionText;
    static AptNativeFunction *psMethod_GetNumCheatItems;
    static AptNativeFunction *psMethod_GetCheatDescText;
    static AptNativeFunction *psMethod_GetCheatDescTitleText;
    static AptNativeFunction *psMethod_GetCheatItemText;
    static AptNativeFunction *psMethod_GetCheatUnlockText;
    static AptNativeFunction *psMethod_GetAudioSetting;
    static AptNativeFunction *psMethod_GetBrightnessSetting;
    static AptNativeFunction *psMethod_GetVolumeMode;
    static AptNativeFunction *psMethod_GetIsOnlineGame;
    static AptNativeFunction *psMethod_GetTip;
    static AptNativeFunction *psMethod_IsToggleOptionSelected;
private:
    static char mTipsHALID[64];

public:
    PauseMenuCmdTranslator()
    : AptBaseCmdTranslator("FEPauseMenu")
    {
    }

    virtual ~PauseMenuCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GotoHowToPlayScreen(AptValue *, int);

    static AptValue *sMethod_GetNumPauseOptions(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPauseOptionText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumCheatItems(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCheatDescText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCheatDescTitleText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCheatItemText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCheatUnlockText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetAudioSetting(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBrightnessSetting(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetVolumeMode(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsOnlineGame(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTip(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsToggleOptionSelected(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_PAUSEMENUCMDTRANSLATOR_H
