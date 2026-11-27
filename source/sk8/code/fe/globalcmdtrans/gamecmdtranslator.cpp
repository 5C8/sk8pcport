// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::GameCmdTranslator: the "Game" Apt command translator: screen and menu events passed on to the front-end
/// manager and the active back-end state, the game mode, subtitles, the ESRB title and the session marker checks.

#include "gamecmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_fe.h"
#include "be/be_game.h"
#include "be/bestates/bestate.h"
#include "be/bestates/bestate_manager.h"
#include "fe/apt/aptintegration.h"
#include "fe/fe.h"
#include "fe/localize/languagemanager.h"
#include "interfaces/isessionmarker.h"
#include "juice/juiceskatefemanager.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "main/sk8appman.h"

#include <string.h>

namespace Sk8 {

// Sk8::ThePauseMan (the pause manager singleton the Resume assert names) is declared in
// main/pauseman.h.


namespace FE {

/// The front-end manager singleton (screen events, subtitles, stalled background).
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The back-end state manager singleton (owner of the active state, which handles the menu events).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;
/// The Apt integration singleton (screen completion).
typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;
/// The Juice skate front-end manager singleton (shows the hilighted menu item).
typedef SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> > TheJuiceSkateFEManager;

/// Localizer labels (string hashes) of the ESRB rating description and title.
#define GAMECMD_ESRB_DESC_LABEL 0x28D18EFB
#define GAMECMD_ESRB_TITLE_LABEL 0xDA775A1B

AptNativeFunction *GameCmdTranslator::psMethod_Launch;
AptNativeFunction *GameCmdTranslator::psMethod_Resume;
AptNativeFunction *GameCmdTranslator::psMethod_LoadScreenReady;
AptNativeFunction *GameCmdTranslator::psMethod_SetGameMode;
AptNativeFunction *GameCmdTranslator::psMethod_GetGameMode;
AptNativeFunction *GameCmdTranslator::psMethod_GetLoadScreen;
AptNativeFunction *GameCmdTranslator::psMethod_PauseAudio;
AptNativeFunction *GameCmdTranslator::psMethod_ResumeAudio;
AptNativeFunction *GameCmdTranslator::psMethod_PlaySound;
AptNativeFunction *GameCmdTranslator::psMethod_ReleaseJumboTron;
AptNativeFunction *GameCmdTranslator::psMethod_OnScreenLoaded;
AptNativeFunction *GameCmdTranslator::psMethod_OnScreenIntroComplete;
AptNativeFunction *GameCmdTranslator::psMethod_OnScreenOutroComplete;
AptNativeFunction *GameCmdTranslator::psMethod_OnScreenReady;
AptNativeFunction *GameCmdTranslator::psMethod_OnScreenUnloaded;
AptNativeFunction *GameCmdTranslator::psMethod_OnMenuSelect;
AptNativeFunction *GameCmdTranslator::psMethod_OnMenuHilight;
AptNativeFunction *GameCmdTranslator::psMethod_OnMenuGetItemEnabled;
AptNativeFunction *GameCmdTranslator::psMethod_OnMenuGetItemCheckBoxEnabled;
AptNativeFunction *GameCmdTranslator::psMethod_OnMenuGetItemCheckBoxState;
AptNativeFunction *GameCmdTranslator::psMethod_OnMenuRefresh;
AptNativeFunction *GameCmdTranslator::psMethod_IsAdidasSkateShop;
AptNativeFunction *GameCmdTranslator::psMethod_GetMovieSubtitleString;
AptNativeFunction *GameCmdTranslator::psMethod_ResetTransitionSystem;
AptNativeFunction *GameCmdTranslator::psMethod_GetDemoTimeRemainingString;
AptNativeFunction *GameCmdTranslator::psMethod_GetDemoTimeRemaining;
AptNativeFunction *GameCmdTranslator::psMethod_CanShowStalledBackground;
AptNativeFunction *GameCmdTranslator::psMethod_GetESRBTitle;
AptNativeFunction *GameCmdTranslator::psMethod_CanUseSessionMarker;
AptNativeFunction *GameCmdTranslator::psMethod_CanPlaceSessionMarker;

// 0x837BFB70
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void GameCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(Launch);
    APT_REGISTER_METHOD(Resume);

    APT_REGISTER_METHOD(SetGameMode);
    APT_REGISTER_METHOD(GetGameMode);

    APT_REGISTER_METHOD(PauseAudio);
    APT_REGISTER_METHOD(ResumeAudio);
    APT_REGISTER_METHOD(PlaySound);

    APT_REGISTER_METHOD(GetLoadScreen);
    APT_REGISTER_METHOD(LoadScreenReady);
    APT_REGISTER_METHOD(ReleaseJumboTron);

    APT_REGISTER_METHOD(OnScreenLoaded);
    APT_REGISTER_METHOD(OnScreenReady);
    APT_REGISTER_METHOD(OnScreenUnloaded);

    APT_REGISTER_METHOD(OnScreenIntroComplete);
    APT_REGISTER_METHOD(OnScreenOutroComplete);

    APT_REGISTER_METHOD(OnMenuSelect);
    APT_REGISTER_METHOD(OnMenuHilight);

    APT_REGISTER_METHOD(OnMenuGetItemEnabled);
    APT_REGISTER_METHOD(OnMenuGetItemCheckBoxEnabled);
    APT_REGISTER_METHOD(OnMenuGetItemCheckBoxState);

    APT_REGISTER_METHOD(OnMenuRefresh);

    APT_REGISTER_METHOD(IsAdidasSkateShop);

    APT_REGISTER_METHOD(GetMovieSubtitleString);

    APT_REGISTER_METHOD(ResetTransitionSystem);

    APT_REGISTER_METHOD(GetDemoTimeRemaining);
    APT_REGISTER_METHOD(GetDemoTimeRemainingString);

    APT_REGISTER_METHOD(GetESRBTitle);

    APT_REGISTER_METHOD(CanShowStalledBackground);

    APT_REGISTER_METHOD(CanUseSessionMarker);
    APT_REGISTER_METHOD(CanPlaceSessionMarker);
}

// 0x837C01A8
/**
  \brief Launches the game from the front end; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *GameCmdTranslator::sMethod_Launch(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C01D0
/**
  \brief Resumes the game from the Apt pause menu; only checks that Apt paused it in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 113
AptValue *GameCmdTranslator::sMethod_Resume(AptValue *pThis, int nParams)
{

    XCORE_ASSERT(Sk8::ThePauseMan::Get().IsActive( Sk8::kPAUSE_FLAG_APT ));

    return AptValueFactory::CreateUndefined();
}

// 0x837C0230
/**
  \brief Tells the Apt integration that the load screen is ready.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is true when it is ready.
  \return         Undefined.
*/
AptValue *GameCmdTranslator::sMethod_LoadScreenReady(AptValue *pThis, int nParams)
{
    bool ready = GetBoolParam(0);

    if (ready)
    {
        TheAptIntegration::Get().SetScreenComplete(eScreenComplete_LoadReady);
    }

    return AptValueFactory::CreateUndefined();
}

// 0x837C0280
/**
  \brief Sets the game back end's game mode.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the BE::CommonBackEnd::GameMode.
  \return         Undefined.
*/
AptValue *GameCmdTranslator::sMethod_SetGameMode(AptValue *pThis, int nParams)
{
    BE::CommonBackEnd::GameMode gameMode = static_cast<BE::CommonBackEnd::GameMode>(GetIntParam(0));

    BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    gameBackEnd->SetGameMode(gameMode);

    return AptValueFactory::CreateUndefined();
}

// 0x837C02D0
/**
  \brief The game back end's game mode.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The BE::CommonBackEnd::GameMode as an integer.
*/
AptValue *GameCmdTranslator::sMethod_GetGameMode(AptValue *pThis, int nParams)
{
    BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    return AptValueFactory::CreateInteger(gameBackEnd->GetGameMode());
}

// 0x837C0310
/**
  \brief The load screen to show; a placeholder in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A placeholder string.
*/
AptValue *GameCmdTranslator::sMethod_GetLoadScreen(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateString("Random load screen name here...");
}

// 0x837C0340
/**
  \brief Pauses the game audio; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *GameCmdTranslator::sMethod_PauseAudio(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C0368
/**
  \brief Resumes the game audio; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *GameCmdTranslator::sMethod_ResumeAudio(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C0390
/**
  \brief Plays a sound; compiled out in this build (the Audio translator plays the sounds).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *GameCmdTranslator::sMethod_PlaySound(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C03B8
/**
  \brief Releases the jumbotron; not implemented (asserts).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 210
AptValue *GameCmdTranslator::sMethod_ReleaseJumboTron(AptValue *pThis, int nParams)
{

    XCORE_ASSERT_MSG(false, "No Jumbotron control in Skate yet");
    return AptValueFactory::CreateUndefined();
}

// 0x837C0410
/**
  \brief Tells the front-end manager that a screen has loaded.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the screen id.
  \return         Undefined.
*/
AptValue *GameCmdTranslator::sMethod_OnScreenLoaded(AptValue *pThis, int nParams)
{
    int screenId = GetIntParam(0);

    FrontEndManager &fe = TheFrontEndManager::Instance();
    fe.OnScreenLoaded(screenId);

    return AptValueFactory::CreateUndefined();
}

// 0x837C0458
/**
  \brief Tells the front-end manager that a screen's intro animation has finished.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the screen id.
  \return         Undefined.
*/
AptValue *GameCmdTranslator::sMethod_OnScreenIntroComplete(AptValue *pThis, int nParams)
{
    int screenId = GetIntParam(0);

    FrontEndManager &fe = TheFrontEndManager::Instance();
    fe.OnScreenIntroComplete(screenId, false);

    return AptValueFactory::CreateUndefined();
}

// 0x837C04A8
/**
  \brief Tells the front-end manager that a screen's outro animation has finished.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the screen id.
  \return         Undefined.
*/
AptValue *GameCmdTranslator::sMethod_OnScreenOutroComplete(AptValue *pThis, int nParams)
{
    int screenId = GetIntParam(0);

    FrontEndManager &fe = TheFrontEndManager::Instance();
    fe.OnScreenOutroComplete(screenId, false);

    return AptValueFactory::CreateUndefined();
}

// 0x837C04F8
/**
  \brief Screen-ready event; nothing to do in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *GameCmdTranslator::sMethod_OnScreenReady(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C0520
/**
  \brief Screen-unloaded event; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *GameCmdTranslator::sMethod_OnScreenUnloaded(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C0548
/**
  \brief Passes a menu selection to the active back-end state, blocking its input first.
  \param pThis    Unused.
  \param nParams  Unused; params 0-2 are the menu id, the item index and the item name.
  \return         Undefined.
*/
#line 274
AptValue *GameCmdTranslator::sMethod_OnMenuSelect(AptValue *pThis, int nParams)
{
    int menuId = GetIntParam(0);
    int index = GetIntParam(1);
    eastl::basic_string<char, eastl::allocator> pString(GetStringParam(2));

    // Menu events go to whichever back-end state is active.

    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();

    BackEndState *pState = be.GetActiveState();

    XCORE_ASSERT(pState);

    pState->AllowInput(false);
    pState->OnMenuSelect(menuId, index, pString.c_str());

    return AptValueFactory::CreateUndefined();
}

// 0x837C0620
/**
  \brief Passes a menu hilight to Juice (index and name) and to the active back-end state.
  \param pThis    Unused.
  \param nParams  Unused; params 0-2 are the menu id, the item index and the item name.
  \return         Undefined.
*/
#line 296
AptValue *GameCmdTranslator::sMethod_OnMenuHilight(AptValue *pThis, int nParams)
{
    int menuId = GetIntParam(0);
    int index = GetIntParam(1);
    eastl::basic_string<char, eastl::allocator> pString(GetStringParam(2));

    // Menu events go to whichever back-end state is active.

    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();

    BackEndState *pState = be.GetActiveState();

    XCORE_ASSERT(pState);

    TheJuiceSkateFEManager::Get().SetMenuIndex(index);
    TheJuiceSkateFEManager::Get().SetMenuName(pString.c_str());

#if !defined(EA_PLATFORM_XENON)
    if (Sk8PcFeInputTrace())
        XCORE_PRINT("Default", "[fe input] OnMenuHilight: menu %d index %d '%s'\n", menuId, index, pString.c_str());
#endif
    pState->OnMenuHilight(menuId, index, pString.c_str());

    return AptValueFactory::CreateUndefined();
}

// 0x837C0728
/**
  \brief Asks the active back-end state whether a menu item is enabled.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the menu id, param 1 the item index.
  \return         The active state's answer as a boolean, false when no state is active.
*/
AptValue *GameCmdTranslator::sMethod_OnMenuGetItemEnabled(AptValue *pThis, int nParams)
{
    int menuId = GetIntParam(0);
    int index = GetIntParam(1);

    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();

    BackEndState *pState = be.GetActiveState();
    if (pState != NULL)
    {
        return AptValueFactory::CreateBoolean(pState->OnMenuGetItemEnabled(menuId, index));
    }
    else
    {
        return AptValueFactory::CreateBoolean(false);
    }
}

// 0x837C07B8
/**
  \brief Asks the active back-end state whether a menu item's check box is enabled.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the menu id, param 1 the item index.
  \return         The active state's answer as a boolean, false when no state is active.
*/
AptValue *GameCmdTranslator::sMethod_OnMenuGetItemCheckBoxEnabled(AptValue *pThis, int nParams)
{
    int menuId = GetIntParam(0);
    int index = GetIntParam(1);

    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();

    BackEndState *pState = be.GetActiveState();
    if (pState != NULL)
    {
        return AptValueFactory::CreateBoolean(pState->OnMenuGetItemCheckBoxEnabled(menuId, index));
    }
    else
    {
        return AptValueFactory::CreateBoolean(false);
    }
}

// 0x837C0848
/**
  \brief Asks the active back-end state whether a menu item's check box is checked.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the menu id, param 1 the item index.
  \return         The active state's answer as a boolean, false when no state is active.
*/
AptValue *GameCmdTranslator::sMethod_OnMenuGetItemCheckBoxState(AptValue *pThis, int nParams)
{
    int menuId = GetIntParam(0);
    int index = GetIntParam(1);

    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();

    BackEndState *pState = be.GetActiveState();
    if (pState != NULL)
    {
        return AptValueFactory::CreateBoolean(pState->OnMenuGetItemCheckBoxState(menuId, index));
    }
    else
    {
        return AptValueFactory::CreateBoolean(false);
    }
}

// 0x837C08D8
/**
  \brief Asks the active back-end state whether a menu must be refreshed.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the menu id.
  \return         The active state's answer as a boolean, false when no state is active.
*/
AptValue *GameCmdTranslator::sMethod_OnMenuRefresh(AptValue *pThis, int nParams)
{
    int menuId = GetIntParam(0);

    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();

    BackEndState *pState = be.GetActiveState();
    if (pState != NULL)
    {
        return AptValueFactory::CreateBoolean(pState->OnMenuRefresh(menuId));
    }
    else
    {
        return AptValueFactory::CreateBoolean(false);
    }
}

// 0x837C0958
/**
  \brief Whether the open skate shop is the adidas shop.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *GameCmdTranslator::sMethod_IsAdidasSkateShop(AptValue *pThis, int nParams)
{
    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);

    if (feBackEnd->GetSkateShopType() == BE::eFESkateShopTypes_Adidas)
    {
        return AptValueFactory::CreateBoolean(true);
    }

    return AptValueFactory::CreateBoolean(false);
}

// 0x837C09B0
/**
  \brief The subtitle line of the playing movie.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string, "#" (empty for Flash) when there is none.
*/
AptValue *GameCmdTranslator::sMethod_GetMovieSubtitleString(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Instance();
    const char *text = fe.GetSubtitleText();

    char buffer[1024];
    buffer[0] = '#';
    buffer[1] = '\0';

    if (text != NULL)
    {
        // The binary tests text against NULL a second time here.
        if (text != NULL && strlen(text) != 0)
        {
            rw::core::stdc::Sprintf(buffer, "%s", text);
        }
    }

    return AptValueFactory::CreateString(buffer);
}

// 0x837C0A40
/**
  \brief Resets the screen transition system; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *GameCmdTranslator::sMethod_ResetTransitionSystem(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C0A68
/**
  \brief The demo's remaining time as text; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         "#" (empty for Flash).
*/
AptValue *GameCmdTranslator::sMethod_GetDemoTimeRemainingString(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateString("#");
}

// 0x837C0A98
/**
  \brief The demo's remaining time; the demo timer is compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Always 0, as an integer.
*/
AptValue *GameCmdTranslator::sMethod_GetDemoTimeRemaining(AptValue *pThis, int nParams)
{
    float timeRemaining = 0.0f;

    return AptValueFactory::CreateInteger((int)timeRemaining);
}

// 0x837C0AE8
/**
  \brief Whether the front end may show the stalled-loading background.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *GameCmdTranslator::sMethod_CanShowStalledBackground(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Instance();
    return AptValueFactory::CreateBoolean(fe.CanShowStalledBackground());
}

// 0x837C0B20
/**
  \brief The ESRB rating text of the legal screen.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The description alone in PAL regions, else "<title> <description>", as a string.
*/
AptValue *GameCmdTranslator::sMethod_GetESRBTitle(AptValue *pThis, int nParams)
{
    char esrbdesc[128];

    EA::Localizer::LocalizerManager::FormatString(esrbdesc, GAMECMD_ESRB_DESC_LABEL);

    if (LanguageManager::IsPALRegion())
    {
        return AptValueFactory::CreateString(esrbdesc);
    }
    else
    {
        char esrbtitle[128];
        char FinalBuff[512];
        EA::Localizer::LocalizerManager::FormatString(esrbtitle, GAMECMD_ESRB_TITLE_LABEL);
        // Binary quirks, kept: the description is appended from its second character, and only 256 of
        // FinalBuff's 512 characters are used.
        rw::core::stdc::Snprintf(FinalBuff, 256, "%s %s", esrbtitle, esrbdesc + 1);
        return AptValueFactory::CreateString(FinalBuff);
    }
}

// 0x837C0BB0
/**
  \brief Whether the player may go to the session marker now.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean, false outside the game module.
*/
AptValue *GameCmdTranslator::sMethod_CanUseSessionMarker(AptValue *pThis, int nParams)
{
    GameModule *game = QueryModule<GameModule>(SK8App->GetActiveModule());
    if (game != NULL)
    {
        const ISessionMarker *pSessionMarker = game->GetSessionMarker();
        if (pSessionMarker != NULL && pSessionMarker->IsUseAllowed())
        {
            return AptValueFactory::CreateBoolean(true);
        }
    }

    return AptValueFactory::CreateBoolean(false);
}

// 0x837C0C48
/**
  \brief Whether the player may place the session marker now.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean, false outside the game module.
*/
AptValue *GameCmdTranslator::sMethod_CanPlaceSessionMarker(AptValue *pThis, int nParams)
{
    GameModule *game = QueryModule<GameModule>(SK8App->GetActiveModule());
    if (game != NULL)
    {
        const ISessionMarker *pSessionMarker = game->GetSessionMarker();
        if (pSessionMarker != NULL && pSessionMarker->IsSetAllowed())
        {
            return AptValueFactory::CreateBoolean(true);
        }
    }

    return AptValueFactory::CreateBoolean(false);
}

} // namespace FE
} // namespace Sk8
