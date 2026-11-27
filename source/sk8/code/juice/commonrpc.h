// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::Scripting::CommonScripting: the "Cmn" script commands of the game.

#ifndef JUICE_COMMONRPC_H
#define JUICE_COMMONRPC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scripting/juicescripting.h"
#include "juicescripting.h"
#include "singletons/thepausemanager.h"

namespace Juice {
namespace Scripting {

/// The script commands of the "Cmn" namespace (GetNamespaceName) that the Juice scripting interface offers: AutoRegister
/// registers each one with ICommands::SendMethod under its name and a help text of its arguments (for example
/// "string assetCategory, string assetName; Result (adds single count of coverage)"). They read or change the state of the
/// game (asset coverage, AI controllers, pop ups, the camera, the profile, Create-a-Skater parts, rails, entities, debug
/// drawing and so on) and return an int, a float or a string; the three buffers keep strings for some of them. All the
/// command functions are protected.
class CommonScripting : public ICommands
{
    char mPerformTrick[64];
    char mNPCName[64];
    char mPartSlot[64];

public:
    CommonScripting();

    virtual ~CommonScripting();

protected:
    virtual void AutoRegister() const;

    virtual const char *GetNamespaceName() const;

    const int AddAssetCoverage(VarArgs &args);

    const int AddAssetCoverageSet(VarArgs &args);

    const int TriggerJuiceEvent(VarArgs &args);

    const int IsInBackEnd(VarArgs &args);

    const int SetAutosave(VarArgs &args);

    const int UseAIController(VarArgs &args);

    const int UnlockAll(VarArgs &args);

    const int PosePlayer(VarArgs &);

    const int EnableAIController(VarArgs &args);

    const int IsFreeSkating(VarArgs &args);

    const int IsRidingSwitch(VarArgs &args);

    const int IsPopUpOpen(VarArgs &args);

    const int SpawnNPC(VarArgs &args);

    const int LoadAIPath(VarArgs &args);

    const int UnloadAIPath(VarArgs &args);

    const int IsMessengerOpen(VarArgs &args);

    const int IsUserOnline(VarArgs &args);

    const int SetInstantWin(VarArgs &args);

    const int LoadProSkaterModel(VarArgs &args);

    const int FreeProSkaterModel(VarArgs &args);

    const int IsGameInviteReceived(VarArgs &args);

    const int EnableInGameInstantWin(VarArgs &args);

    const int DisableInGameInstantWin(VarArgs &args);

    const int OpenPopup(VarArgs &args);

    const int EnableAssetDebugInfo(VarArgs &args);

    const int SetProfileCash(VarArgs &args);

    const int SetMissionResult(VarArgs &args);

    const int SetEnableTrickBonus(VarArgs &);

    const int SetTrickBonusAmount(VarArgs &args);

    const int SetPerformTrick(VarArgs &args);

    const int SetTrickHeight(VarArgs &args);

    const int SetCameraOnSkater(VarArgs &args);

    const int SetCameraOnPed(VarArgs &args);

    const int SetCaCModelID(VarArgs &args);

    const int SetCaCMaterialID(VarArgs &args);

    const int SetUseNewProgression(VarArgs &args);

    const int SetCameraDrawDebug(VarArgs &args);

    const int SetRenderDebugInfo(VarArgs &args);

    const float GetSkaterSpeed(VarArgs &args);

    const float GetSFXVolume(VarArgs &args);

    const float GetDialogueVolume(VarArgs &args);

    const float GetMusicVolume(VarArgs &args);

    const float GetScreenBrightness(VarArgs &args);

    const float GetCaCMorphZoneValue(VarArgs &args);

    const int GetNumLanguages(VarArgs &formal);

    const int GetHud(VarArgs &args);

    const int GetSubtitles(VarArgs &args);

    const int GetMiniMap(VarArgs &args);

    const int GetAutoSave(VarArgs &args);

    const int GetUnits(VarArgs &args);

    const int GetSilentSignIn(VarArgs &args);

    const int GetCursorPos(VarArgs &formal);

    const int GetPlayerID(VarArgs &args);

    const int GetPedestrianCull(VarArgs &args);

    const int GetAudioMode(VarArgs &args);

    const int GetRumble(VarArgs &args);

    const int GetSlotFromPartID(VarArgs &args);

    const char *GetMenuName(VarArgs &formal);

    const char *GetPhysicsState(VarArgs &args);

    const char *GetTrickName(VarArgs &args);

    const char *GetScreenName(VarArgs &formal);

    const char *GetPlayerName(VarArgs &args);

    const char *GetLocationName(VarArgs &args);

    const char *GetWorldName(VarArgs &args);

    const char *GetGameMode(VarArgs &args);

    const char *GetPlayerType(VarArgs &args);

    const char *GetCharacterModel(VarArgs &args);

    const char *GetChallengeName(VarArgs &args);

    const char *GetHipPosition(VarArgs &args);

    const char *GetSkateboardNoseDirection(VarArgs &args);

    const char *GetHeadLook(VarArgs &args);

    const char *GetPedestrianLocation(VarArgs &args);

    const char *GetDistrictName(VarArgs &args);

    const char *GetOnlineGameType(VarArgs &args);

    const char *GetCurrentSelectedBrand(VarArgs &args);

    const char *GetFreeSkateSkaterName(VarArgs &args);

    const char *GetFreeSkateLocationName(VarArgs &args);

    const float GetFreeSkatePedestrianSetting(VarArgs &args);

    const float GetFreeSkateTrafficSetting(VarArgs &args);

    const int GetFreeSkateSecuritySetting(VarArgs &args);

    const int UnlockFreeSkateSecuritySetting(VarArgs &args);

    const int GetPartyPlayPlayerCount(VarArgs &args);

    const char *GetPartyPlaySkaterName(VarArgs &args);

    const char *GetPartyPlayGameName(VarArgs &args);

    const char *GetPartyPlayLocationName(VarArgs &args);

    const int SetCameraPosition(VarArgs &args);

    const char *GetCameraPosition(VarArgs &args);

    const int SetScore(VarArgs &args);

    const int GetScore(VarArgs &args);

    const int EnableTPose(VarArgs &args);

    const int DisableTPose(VarArgs &args);

    const int EnableFreeCamera(VarArgs &args);

    const int DisableFreeCamera(VarArgs &args);

    const int EnableTrickBonus(VarArgs &args);

    const int DisableTrickBonus(VarArgs &args);

    const int EnableHUDPopUp(VarArgs &args);

    const int DisableHUDPopUp(VarArgs &args);

    const int PauseGameplay(VarArgs &args);

    const int UnPauseGameplay(VarArgs &args);

    const char *GetLocalPlayerLocation(VarArgs &args);

    const int SetLocalPlayerLocation(VarArgs &args);

    const int SetLanguage(VarArgs &args);

    const char *GetLanguage(VarArgs &args);

    const int GetNumCaCParts(VarArgs &args);

    const char *GetCaCPartID(VarArgs &args);

    const char *GetCaCAssetInfo(VarArgs &args);

    const int LoadCaCAsset(VarArgs &args);

    const char *GetCaCSelectedPartID(VarArgs &args);

    const int GetCaCSelectedMenu(VarArgs &args);

    const int GetCaCSelectedSubMenu(VarArgs &args);

    const int ShowSomeRails(VarArgs &args);

    const int GetNumRailsLocal(VarArgs &args);

    const int GetNumRails(VarArgs &args);

    const char *GetRailFromIndex(VarArgs &args);

    const char *GetSurfaceNormalLocal(VarArgs &args);

    const char *GetSurfaceNormal(VarArgs &args);

    const int GetSurfaceDetectionLocal(VarArgs &args);

    const int GetSurfaceDetection(VarArgs &args);

    const int GetNumEntities(VarArgs &args);

    const char *GetEntityFromIndex(VarArgs &args);

    const int EnableDebugDrawing(VarArgs &args);

    const int AddDebugLine(VarArgs &args);

    const int ClearDebugLines(VarArgs &args);

    const int AddDebugText(VarArgs &args);

    const int ClearDebugTexts(VarArgs &args);

    const int GetNumHoles(VarArgs &args);

    const char *GetGeometryHoleFromIndex(VarArgs &args);
};

} // namespace Scripting
} // namespace Juice

// Callback of the console variable Debug_Teleport/TeleportSkater.
void TeleportSkater(void *ptr);

namespace Juice {
namespace Scripting {

// Sends the local player to the position (SkateJuiceMessaging::SetLocalPlayerLocation); returns 0.
int SetPlayerPositionHelper(float posX, float posY, float posZ);

} // namespace Scripting
} // namespace Juice

#endif // JUICE_COMMONRPC_H
