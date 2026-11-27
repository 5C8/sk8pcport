// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::GameCmdTranslator: the "Game" Apt command translator (front-end screen, menu, game mode and load screen callbacks).

#ifndef FE_GLOBALCMDTRANS_GAMECMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_GAMECMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end calls for screen and menu events, the game mode, load screens,
/// demo time, session markers and audio pause/resume.
class GameCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_Launch;
    static AptNativeFunction *psMethod_Resume;
    static AptNativeFunction *psMethod_LoadScreenReady;
    static AptNativeFunction *psMethod_LoadScreenStarted;
    static AptNativeFunction *psMethod_PauseAudio;
    static AptNativeFunction *psMethod_ResumeAudio;
    static AptNativeFunction *psMethod_SetGameMode;
    static AptNativeFunction *psMethod_GetGameMode;
    static AptNativeFunction *psMethod_PlaySound;
    static AptNativeFunction *psMethod_ReleaseJumboTron;
    static AptNativeFunction *psMethod_GetLoadScreen;
    static AptNativeFunction *psMethod_OnScreenLoaded;
    static AptNativeFunction *psMethod_OnScreenReady;
    static AptNativeFunction *psMethod_OnScreenUnloaded;
    static AptNativeFunction *psMethod_OnScreenIntroComplete;
    static AptNativeFunction *psMethod_OnScreenOutroComplete;
    static AptNativeFunction *psMethod_OnMenuSelect;
    static AptNativeFunction *psMethod_OnMenuHilight;
    static AptNativeFunction *psMethod_OnMenuGetItemEnabled;
    static AptNativeFunction *psMethod_OnMenuGetItemCheckBoxEnabled;
    static AptNativeFunction *psMethod_OnMenuGetItemCheckBoxState;
    static AptNativeFunction *psMethod_OnMenuRefresh;
    static AptNativeFunction *psMethod_IsAdidasSkateShop;
    static AptNativeFunction *psMethod_GetMovieSubtitleString;
    static AptNativeFunction *psMethod_ResetTransitionSystem;
    static AptNativeFunction *psMethod_GetDemoTimeRemaining;
    static AptNativeFunction *psMethod_GetDemoTimeRemainingString;
    static AptNativeFunction *psMethod_GetESRBTitle;
    static AptNativeFunction *psMethod_CanShowStalledBackground;
    static AptNativeFunction *psMethod_CanUseSessionMarker;
    static AptNativeFunction *psMethod_CanPlaceSessionMarker;

    GameCmdTranslator()
    : AptBaseCmdTranslator("Game")
    {
    }

    virtual ~GameCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_Launch(AptValue *pThis, int nParams);

    static AptValue *sMethod_Resume(AptValue *pThis, int nParams);

    static AptValue *sMethod_LoadScreenReady(AptValue *pThis, int nParams);

    static AptValue *sMethod_LoadScreenStarted(AptValue *, int);

    static AptValue *sMethod_PauseAudio(AptValue *pThis, int nParams);

    static AptValue *sMethod_ResumeAudio(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetGameMode(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetGameMode(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlaySound(AptValue *pThis, int nParams);

    static AptValue *sMethod_ReleaseJumboTron(AptValue *nParams, int a2);

    static AptValue *sMethod_GetLoadScreen(AptValue *pThis, int nParams);

    static AptValue *sMethod_OnScreenLoaded(AptValue *pThis, int nParams);

    static AptValue *sMethod_OnScreenReady(AptValue *pThis, int nParams);

    static AptValue *sMethod_OnScreenUnloaded(AptValue *pThis, int nParams);

    static AptValue *sMethod_OnScreenIntroComplete(AptValue *pThis, int nParams);

    static AptValue *sMethod_OnScreenOutroComplete(AptValue *pThis, int nParams);

    static AptValue *sMethod_OnMenuSelect(AptValue *pThis, int nParams);

    static AptValue *sMethod_OnMenuHilight(AptValue *pThis, int nParams);

    static AptValue *sMethod_OnMenuGetItemEnabled(AptValue *pThis, int nParams);

    static AptValue *sMethod_OnMenuGetItemCheckBoxEnabled(AptValue *pThis, int nParams);

    static AptValue *sMethod_OnMenuGetItemCheckBoxState(AptValue *pThis, int nParams);

    static AptValue *sMethod_OnMenuRefresh(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsAdidasSkateShop(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMovieSubtitleString(AptValue *pThis, int nParams);

    static AptValue *sMethod_ResetTransitionSystem(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetDemoTimeRemaining(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetDemoTimeRemainingString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetESRBTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_CanShowStalledBackground(AptValue *pThis, int nParams);

    static AptValue *sMethod_CanUseSessionMarker(AptValue *pThis, int nParams);

    static AptValue *sMethod_CanPlaceSessionMarker(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_GAMECMDTRANSLATOR_H
