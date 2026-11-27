// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::AptVariableIntegration: the Apt extern variable, command and load callbacks, and the ActionScript calls table.

#include "aptvariableintegration.h"

#include "aptintegration.h"
#include "aptvaluefactory.h"
#include "AptValue/AptValue.h"
#include "fe/fe_thumbnail.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "util/hashname.h"
#include "xcore/impl/assert.h"

#include <string.h>

// The #line directives put each assert on the line the binary passes as __LINE__ (the table below came before
// the first function in the original file, in a form that took fewer lines).

namespace Sk8 {
namespace FE {

// kAptMaxNumExternalVariable and kAptMaxExternalVariableValueLength come from fe/apt/aptconstants.h (through
// aptintegration.h).

typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;

/// The ActionScript function each eASCall names (indexed by eASCall).
const char *AptVariableIntegration::gActionScriptCalls[eASCall_Count] = {
    "_level0._root.dumpCurrentScreen",
    "_level0._root.gblMCOPComplete",
    "_level0._root.gblMCOPCancel",
    "_level0._root.gblMCOPCardChange",
    "_level0._root.gblMCOpenDialog",
    "_level0._root.gblMCOpenDialogDebounce",
    "_level0._root.gblMCCloseDialog",
    "_level0._root.gblMCStopProcessingInput",
    "_level0._root.gblMCAutosaveWarningDialog",
    "_level0._root.gblMCShowIcon",
    "_level0._root.gblMCHideIcon",
    "_level0._root.gblMovieComplete",
    "_level0._root.gblLanguageChange",
    "_level0._root.gblOpenPauseMenu",
    "_level0._root.gblOpenReplayMenu",
    "_level0._root.gblShutdown",
    "_global.HUDHooks.UpdatePersonalBests",
    "_global.HUDHooks.RefreshTrickDisplay",
    "_global.HUDHooks.CloseTrickDisplay",
    "_global.HUDHooks.ResetTrickDisplay",
    "_global.HUDHooks.UpdateStance",
    "_global.HUDHooks.ActivateTrickScoring",
    "_global.HUDHooks.SetTrickDisplayMode",
    "_global.ScreenManager_OpenScreen",
    "_global.ScreenTransitionManager_TransitionToScreen",
    "_global.ScreenTransitionManager_MultiTransitionToScreen",
    "_global.ScreenManager_RefreshSubtitle",
    "_global.ScreenManager_RefreshTopSubtitle",
    "_global.ScreenManager_CloseScreen",
    "_global.ScreenManager_DestroyScreen",
    "_global.ScreenManager_RegisterTemplate",
    "_global.ScreenManager_SetScreenState",
    "_global.ScreenManager_UpdateInput",
    "_global.ScreenManager_ShowScreen",
    "_global.ScreenManager_EnableBackground",
    "_global.ScreenManager_StoreAndHideBackground",
    "_global.ScreenManager_RestoreBackground",
    "_global.ScreenManager_SetPopupData",
    "_global.ScreenManager_SetVirtualKeyboardData",
    "_global.ScreenManager_SwapDepths",
    "_global.ScreenManager_ShowStall",
    "_global.MessengerHooks.Update",
    "_global.MessengerHooks.CloseMenu",
    "_global.MessengerHooks.Close",
    "_global.GlobalSidekick.OpenProfile",
    "_global.GlobalSidekick.CloseProfile",
    "_global.GlobalSidekick.SwitchProfileScreen",
    "_global.OnlinePlayersHooks.Update",
    "_global.GlobalSidekick.UpdateSidekickMessengerBar",
    "_global.GlobalSidekick.SwitchSubScreen",
    "_global.GlobalSidekick.PlayOutro",
    "_global.GlobalSidekick.HighlightLeftOption",
    "_global.GlobalSidekick.HighlightRightOption",
    "_global.GlobalSidekick.ShowOnlineLoadingIcon",
    "_global.OnlineNews.LoadingIconOpen",
    "_global.GlobalSidekick.RemoveOnlineLoadingIcon",
    "_global.OnlineEventHooks.Update",
    "_global.OnlineTimerHooks.Update",
    "_global.Chyron_Display",
    "_global.Chyron_PlayOutro",
    "_global.Chyron_SetVisible",
    "_level0._root.SetPlatform",
    "_level0._root.GetPlatform",
    "_level0._root.SetScreenSize",
    "_level0._root.SetScreenEdgeOffset",
    "_level0._root.RegisterAptInputEnum",
    "_level0._root.RegisterChallengeEnum",
    "_global.HUDHooks.ReadyToProceede",
    "_global.HUDHooks.UpdateOnlineStatus",
    "_global.HUDHooks.ShowCentralMessage",
    "_global.MessageDetailsHooks.DataReady",
    "_global.OnlineNews.HighlightMenu",
    "_global.OnlineNews.HighlightNews",
    "_global.OnlineCommunity.ResetMenu",
    "_global.GlobalMusicPlayer.RefreshPlaylist",
    "_global.GlobalMusicPlayer.SavePlaylist",
    "_level0._root.UpdatePS3Button",
    "_level0._root.UpdateDEMOMode",
    "_level0._root.UpdatePALMode",
    "_global.GlobalSidekick.PhotoSlotSelectionMode",
    "_global.GlobalReplay.RenderToWebDone",
    "_global.GlobalReplay.CloseRTWSlotSelector",
    "_global.GlobalReplay.ReplayPhotoUploadSelected",
    "_global.GlobalSidekick.TransitionFromSlotsToPhotos",
    "_global.GlobalSidekick.OpenBrowseCommunitySubscreen",
    "_global.GlobalSidekick.OpenBrowseCommunityMedia",
    "_global.GlobalSidekick.OpenSharedMediaSelection",
    "_global.GlobalSidekick.CloseSubscreens",
    "_global.GlobalSidekick.UpdateTimerText",
    "_global.HUDHooks.OnlineRaceHUD.Disable",
    "_global.GlobalSidekickVideo.StartLoad",
    "_global.GlobalSidekickVideo.VideoReady",
    "_global.GlobalSidekickVideo.SetPlayStop",
    "_global.PS3InviteChyron_Display",
    "PS3InviteChyron_PlayOutro",
    "_global.CellCalls.Started",
    "_global.CellCalls.Ended",
    "_global.GlobalSidekick.SetSidekickCategoryBarText"
};

tExtVariables *AptVariableIntegration::mpExternVars;
int AptVariableIntegration::mNumExtern;

#line 36
// 0x837BC468
AptVariableIntegration::AptVariableIntegration()
{
    mNumExtern = 0;
    Initialize();
}

// 0x837BC4B8
AptVariableIntegration::~AptVariableIntegration()
{
    delete[] mpExternVars;
    mNumExtern = 0;
}

/**
  \brief Allocates the extern variable table (kAptMaxNumExternalVariable empty slots).
*/
// 0x837BC510
void AptVariableIntegration::Initialize()
{
#line 51
    XCORE_ASSERT(this->mNumExtern == 0);
    mpExternVars = new (kMemCategory_FE, "AptExternalVariable", EA::Allocator::MEM_PERM) tExtVariables[kAptMaxNumExternalVariable];
    for (int i = 0; i < kAptMaxNumExternalVariable; ++i)
    {
        mpExternVars[i].hashKey = 0xFFFFFFFF; // free slot
        strcpy(mpExternVars[i].szValue, "");
    }
}

/**
  \brief Installs the extern variable, command and load callbacks in Apt's user functions.
  \param pUserFunctions  Apt's user function table.
*/
// 0x837BC600
void AptVariableIntegration::ApplyVariableCallbacks(AptUserFunctions *pUserFunctions)
{
    pUserFunctions->pfnCommand = AptVariableIntegration::Command;
    pUserFunctions->pfnSetExternVariable = AptVariableIntegration::SetExternVariable;
    pUserFunctions->pfnGetExternVariable = AptVariableIntegration::GetExternVariable;
    pUserFunctions->pfnLoadVariables = AptVariableIntegration::LoadVariables;
    pUserFunctions->pfnLoadVariablesNULL = AptVariableIntegration::LoadVariablesNULL;
    pUserFunctions->pfnSendVariables = AptVariableIntegration::SendVariables;
}

/**
  \brief Apt's sendVariables callback: only prints the request (the game sends nothing).
  \param szUrl           Destination URL.
  \param szTarget        Target movie clip.
  \param szMethod        HTTP method.
  \param szProp          Variables to send.
  \param bIsSendAndLoad  Non-zero for sendAndLoad (unused).
*/
// 0x837BC670
void AptVariableIntegration::SendVariables(const char *szUrl, const char *szTarget, const char *szMethod, const char *szProp, int bIsSendAndLoad)
{
    gAptFuncs.pfnDebugPrint("sendVariables : '%s' at target '%s ----%s ----%s '\n", szProp, szTarget, szMethod, szUrl);
}

/**
  \brief Apt's loadVariables callback without a command: not supported (asserts), gives an empty string.
  \return  A new empty string value.
*/
// 0x837BC6D0
AptValue *AptVariableIntegration::LoadVariablesNULL()
{
#line 82
    XCORE_ASSERT_MSG(false, "LoadVariableNULL call. This should be going through an AptExtObj");
    return AptValueFactory::CreateString("");
}

/**
  \brief Apt's loadVariables callback: not supported (asserts), gives an empty string.
  \param szCommand  The load command.
  \return           A new empty string value.
*/
// 0x837BC728
AptValue *AptVariableIntegration::LoadVariables(const char *szCommand)
{
#line 88
    XCORE_ASSERT_MSG(false, "LoadVariable call with %s. This should be going through an AptExtObj", szCommand);
    return AptValueFactory::CreateString("");
}

/**
  \brief Adds an extern variable ActionScript can read (GetExternVariable) and the game can set (SetExternal).
  \param szVariable  The variable's name (stored as its hash).
  \param szValue     Its initial value (shorter than kAptMaxExternalVariableValueLength).
*/
// 0x837BC788
void AptVariableIntegration::RegisterExternVariable(const char *szVariable, const char *szValue)
{
#line 94
    XCORE_ASSERT(mNumExtern < ( kAptMaxNumExternalVariable - 1 ));
    XCORE_ASSERT(strlen( szValue ) < kAptMaxExternalVariableValueLength);

    unsigned int hashKey = GetHashValue32(szVariable);

    // A variable is found by its name's hash alone, so a second entry with the same hash could never be reached.
    for (int i = 0; i < mNumExtern; ++i)
    {
#line 104
        XCORE_ASSERT_MSG(mpExternVars[i].hashKey != hashKey, "This extern has already been registered");
    }

    mpExternVars[mNumExtern].hashKey = hashKey;
    strcpy(mpExternVars[mNumExtern].szValue, szValue);
    ++mNumExtern;
}

/**
  \brief Apt's fscommand callback: treated as setting the extern variable szCommand to szParams.
  \param szCommand  The command (variable name).
  \param szParams   Its parameters (new value).
*/
// 0x837BC908
void AptVariableIntegration::Command(const char *szCommand, const char *szParams)
{
    AptVariableIntegration::SetExternVariable(szCommand, szParams);
}

/**
  \brief Apt's callback for ActionScript setting an extern variable: prints it, then sets the value.
  \param szVar    The variable's name.
  \param szValue  The new value.
*/
// 0x837BC938
void AptVariableIntegration::SetExternVariable(const char *szVar, const char *szValue)
{
    gAptFuncs.pfnDebugPrint("%s?%s=%s", szVar, szVar, szValue);
    AptVariableIntegration::SetExternal(szVar, szValue);
}

/**
  \brief Sets a registered extern variable's value.
  \param szVar    The variable's name.
  \param szValue  The new value.
  \return         Whether the variable is registered.
*/
// 0x837BC990
bool AptVariableIntegration::SetExternal(const char *szVar, const char *szValue)
{
    unsigned int hashKey = GetHashValue32(szVar);
    for (int i = 0; i < mNumExtern; ++i)
    {
        if (mpExternVars[i].hashKey == hashKey)
        {
            strcpy(mpExternVars[i].szValue, szValue);
            return true;
        }
    }

    return false;
}

/**
  \brief Apt's callback for ActionScript reading an extern variable.
  \param szVar  The variable's name.
  \return       A new string value with the variable's value, "pickle" when it is not registered.
*/
// 0x837BCA48
AptValue *AptVariableIntegration::GetExternVariable(const char *szVar)
{
    unsigned int hashKey = GetHashValue32(szVar);
    const char *szReturn = "pickle";
    for (int i = 0; i < mNumExtern; ++i)
    {
        if (mpExternVars[i].hashKey == hashKey)
        {
            szReturn = mpExternVars[i].szValue;
            break;
        }
    }

    return AptValueFactory::CreateString(szReturn);
}

/**
  \brief Has the front end refresh its online players list.
*/
// 0x837BCB08
void AptVariableIntegration::UpdateOnlinePlayersList()
{
    AptIntegration &aptInt = TheAptIntegration::Get();
    aptInt.CallFunction(eASCall_UpdateOnlinePlayers, true, NULL, NULL, 0);
}

/**
  \brief Has the front end refresh its online event log.
*/
// 0x837BCB50
void AptVariableIntegration::UpdateOnlineEventLog()
{
    AptIntegration &aptInt = TheAptIntegration::Get();
    aptInt.CallFunction(eASCall_UpdateOnlineEventLog, true, NULL, NULL, 0);
}

/**
  \brief Shows an online timer in the front end.
  \param descriptionText  What the timer counts.
  \param timerText        The time left, as text.
*/
// 0x837BCB98
void AptVariableIntegration::UpdateOnlineTimer(const char *descriptionText, const char *timerText)
{
    AptIntegration &aptInt = TheAptIntegration::Get();
    aptInt.CallFunction(eASCall_UpdateOnlineTimer, true, NULL, NULL, 2, descriptionText, timerText);
}

/**
  \brief Shows a message in the middle of the HUD.
  \param msg  The message text.
*/
// 0x837BCBF0
void AptVariableIntegration::ShowCentralMessage(const char *msg)
{
    AptIntegration &aptInt = TheAptIntegration::Get();
    aptInt.CallFunction(eASCall_ShowCentralMessage, true, NULL, NULL, 1, msg);
}

/**
  \brief Gives the ActionScript function an eASCall names.
  \param cmdIndex  The call.
  \return          Its ActionScript path.
*/
// 0x837BCC40
const char *AptVariableIntegration::GetActionScriptCall(const eASCall cmdIndex)
{
    return gActionScriptCalls[cmdIndex];
}

} // namespace FE
} // namespace Sk8
