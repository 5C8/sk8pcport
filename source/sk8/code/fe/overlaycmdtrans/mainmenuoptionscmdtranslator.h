// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::MainMenuOptionsCmdTranslator: Apt command translator of the main menu options screen.

#ifndef FE_OVERLAYCMDTRANS_MAINMENUOPTIONSCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_MAINMENUOPTIONSCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FEMainMenuOptions" object: option texts, toggles, audio and brightness, tips.
class MainMenuOptionsCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetNumOptions;
    static AptNativeFunction *psMethod_GetOptionText;
    static AptNativeFunction *psMethod_GetAudioSetting;
    static AptNativeFunction *psMethod_GetBrightnessSetting;
    static AptNativeFunction *psMethod_GetIsOnlineGame;
    static AptNativeFunction *psMethod_GetTip;
    static AptNativeFunction *psMethod_IsToggleOptionSelected;
private:
    static char mTipsHALID[64];

public:
    MainMenuOptionsCmdTranslator()
    : AptBaseCmdTranslator("FEMainMenuOptions")
    {
    }

    virtual ~MainMenuOptionsCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetNumOptions(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOptionText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetAudioSetting(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBrightnessSetting(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsOnlineGame(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTip(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsToggleOptionSelected(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_MAINMENUOPTIONSCMDTRANSLATOR_H
