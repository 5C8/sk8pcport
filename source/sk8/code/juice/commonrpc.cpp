// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "Cmn" Juice script commands (CommonScripting): asset coverage and Juice events, and the requests that
/// SkateJuiceMessaging carries to the game threads (camera, player, front end, profile, challenges, Create-a-Skater,
/// free skate and party play settings, rails, surfaces, entities, debug drawing); also the Debug_Teleport console
/// variables.

#include "commonrpc.h"

#include "skatejuicemessaging.h"
#include "fe/localize/languagemanager.h"
#include "juicecore/juicecore.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"

typedef SingletonHolder<Juice::JuiceMessaging::SkateJuiceMessaging, DynamicMemorySingletonTypeTraits<Juice::JuiceMessaging::SkateJuiceMessaging> > SkateJuiceMessagingSingleton;

// Debug_Teleport: a position and a command that sends the local skater there.
static cVarFloatRef kTeleportX("Debug_Teleport", "kTeleportX", "X", 0.0f, -10000.0f, 10000.0f, NULL);
static cVarFloatRef kTeleportY("Debug_Teleport", "kTeleportY", "Y", 0.0f, -10000.0f, 10000.0f, NULL);
static cVarFloatRef kTeleportZ("Debug_Teleport", "kTeleportZ", "Z", 0.0f, -10000.0f, 10000.0f, NULL);
static cVarCallbackRef __TeleportSkater("Debug_Teleport", "TeleportSkater", "Teleport Skater", TeleportSkater, NULL);

namespace Juice {
namespace Scripting {

/// Registers the commands with the Juice server.
// 0x82AC05B8
CommonScripting::CommonScripting()
{
    AutoRegister();
}

// 0x82A94728
CommonScripting::~CommonScripting()
{
}

/// Registers each command under its name, with the help text the server shows for it.
// 0x82ABDC48
void CommonScripting::AutoRegister() const
{
    Register(this, &CommonScripting::AddAssetCoverage, "AddAssetCoverage", "string assetCategory, string assetName; Result (adds single count of coverage)");
    Register(this, &CommonScripting::AddAssetCoverageSet, "AddAssetCoverageSet", "string assetCategory, string assetName, int hits; Result (adds or sets a coverage with a specified count ie. 0 to start)");
    Register(this, &CommonScripting::TriggerJuiceEvent, "TriggerJuiceEvent", "string categoryString,string eventString,string outcomeString,int intValue,float floatResult,string stringResult,string imageName,string coordinates; Result (saves an event to JUICE DB, coordinates 2 semicolon seperating 3 xyz values)");
    Register(this, &CommonScripting::GetCursorPos, "GetCursorPos", "void; Result(Return an int of the currently selected menu item)");
    Register(this, &CommonScripting::IsInBackEnd, "IsInBackEnd", "void; Result(1 for in back-end, 0 for not in back-end)");
    Register(this, &CommonScripting::GetScore, "GetScore", "void; Result(Gets the score of the current challenge)");
    Register(this, &CommonScripting::SetScore, "SetScore", "void; Result(Sets the score of the current challenge)");
    Register(this, &CommonScripting::UnlockAll, "UnlockAll", "void; Result(Unlocks all unlockables in the game)");
    Register(this, &CommonScripting::SetAutosave, "SetAutosave", "void; Result(Enables/Disable autosave)");
    Register(this, &CommonScripting::SetCameraPosition, "SetCameraPosition", "float posX, float posY, float posZ, float dirX, float dirY, float dirZ; Result(Sets the free camera location to given location)");
    Register(this, &CommonScripting::UseAIController, "UseAIController", "int languageID; Result(Sets local skater to be controlled by AI)");
    Register(this, &CommonScripting::SetLanguage, "SetLanguage", "int languageID; Result(Sets language - Refer to LanguageManager for list of languages)");
    Register(this, &CommonScripting::GetLanguage, "GetLanguage", "void; Result(Returns a string of the current language)");
    Register(this, &CommonScripting::GetNumLanguages, "GetNumLanguages", "void; Result(Returns the number of available languages)");
    Register(this, &CommonScripting::GetLocationName, "GetLocationName", "void; Result(Returns a string containing the location name used from debug menu)");
    Register(this, &CommonScripting::GetWorldName, "GetWorldName", "void; Result(Returns a string containing the world file name used from debug menu)");
    Register(this, &CommonScripting::GetGameMode, "GetGameMode", "void; Result(Returns a string containing the game mode the local skater is in)");
    Register(this, &CommonScripting::GetPlayerType, "GetPlayerType", "void; Result(Returns a string containing the type of the skater - HUMAN or AI)");
    Register(this, &CommonScripting::GetCharacterModel, "GetCharacterModel", "int cashAmount; Result(Sets the user's profile cash amount)");
    Register(this, &CommonScripting::SetProfileCash, "SetProfileCash", "void; Result(Sets the end result of the challenge)");
    Register(this, &CommonScripting::SetMissionResult, "SetMissionResult", "void; Result(Sets the end result of the challenge)");
    Register(this, &CommonScripting::GetChallengeName, "GetChallengeName", "void; Result(Returns string of the main challenge name)");
    Register(this, &CommonScripting::SetTrickBonusAmount, "SetTrickBonusAmount", "int bonusAmount; Result(Sets the amount of bonus points to add to a trick - Use EnableTrickBonus RPC to activate trick bonus)");
    Register(this, &CommonScripting::GetPlayerName, "GetPlayerName", "void; Result(Returns string of the local skater's name)");
    Register(this, &CommonScripting::EnableAIController, "EnableAIController", "int enabled; Result(Enables local skater to be controlled by in-game AI)");
    Register(this, &CommonScripting::SetPerformTrick, "SetPerformTrick", "string trickName; Result(Sets the trick to be performed - Refer to ANIM_BOARDTRICKS in actiongraphinputlistener for list of tricks)");
    Register(this, &CommonScripting::SetTrickHeight, "SetTrickHeight", "float height; Result(Set trick height to be used for SetPerformTrick RPC, Max - 1.0f)");
    Register(this, &CommonScripting::GetPhysicsState, "GetPhysicsState", "void; Result(Returns a string of the current physics state)");
    Register(this, &CommonScripting::GetSkaterSpeed, "GetSkaterSpeed", "void; Result(Returns float value of local skater's speed)");
    Register(this, &CommonScripting::GetSFXVolume, "GetSFXVolume", "void; Result(Returns float value of the SFX volume)");
    Register(this, &CommonScripting::GetDialogueVolume, "GetDialogueVolume", "void; Result(Returns float value of the dialogue volume)");
    Register(this, &CommonScripting::GetMusicVolume, "GetMusicVolume", "void; Result(Returns float value of the music volume)");
    Register(this, &CommonScripting::GetScreenBrightness, "GetScreenBrightness", "void; Result(Returns float value of the screen brightness)");
    Register(this, &CommonScripting::GetHud, "GetHud", "void; Result(Returns if hud is on or off, 0 for Off, 1 for On)");
    Register(this, &CommonScripting::GetSubtitles, "GetSubtitles", "void; Result(Returns if subtitles is on or off, 0 for Off, 1 for On)");
    Register(this, &CommonScripting::GetMiniMap, "GetMiniMap", "void; Result(Returns if mini-map is on or off, 0 for Off, 1 for On)");
    Register(this, &CommonScripting::GetAutoSave, "GetAutoSave", "void; Result(Returns if auto-save is on or off, 0 for Off, 1 for On)");
    Register(this, &CommonScripting::GetUnits, "GetUnits", "void; Result(Returns the current units displayed, 0 for Feet, 1 for Meters)");
    Register(this, &CommonScripting::GetSilentSignIn, "GetSilentSignIn", "void; Result(Returns if silent sign-in is on or off, 0 for Off, 1 for On)");
    Register(this, &CommonScripting::GetMenuName, "GetMenuName", "void; Result(Returns a string of the selected menu item)");
    Register(this, &CommonScripting::IsFreeSkating, "IsFreeSkating", "void; Result(0 for not free skater, 1 for free skating, -1 for failure)");
    Register(this, &CommonScripting::GetScreenName, "GetScreenName", "void; Result(Returns a string with the current screen name)");
    Register(this, &CommonScripting::EnableFreeCamera, "EnableFreeCamera", "void; Result(0 for success, -1 for failure)");
    Register(this, &CommonScripting::DisableFreeCamera, "DisableFreeCamera", "void; Result(0 for success, -1 for failure)");
    Register(this, &CommonScripting::GetCameraPosition, "GetCameraPosition", "void; Result(Returns a string containing the camera's Position - Vector3, Direction - Vector3 and FOV - Float)");
    Register(this, &CommonScripting::PauseGameplay, "PauseGameplay", "void; Result(0 for success, -1 for failure)");
    Register(this, &CommonScripting::UnPauseGameplay, "UnPauseGameplay", "void; Result(0 for success, -1 for failure)");
    Register(this, &CommonScripting::GetTrickName, "GetTrickName", "void; Result(Returns a string containing the last trick performed, NULL if no trick has performed)");
    Register(this, &CommonScripting::GetPlayerID, "GetPlayerID", "void; Result(Returns the local skater's ID)");
    Register(this, &CommonScripting::GetLocalPlayerLocation, "GetLocalPlayerLocation", "void; Result(Returns a string containing the X, Y, Z location of the local skater)");
    Register(this, &CommonScripting::SetLocalPlayerLocation, "SetLocalPlayerLocation", "float x, float y, float z; Result(Sets local skater location to the given X, Y, Z loation)");
    Register(this, &CommonScripting::EnableTrickBonus, "EnableTrickBonus", "void; Result(Adds bonus points to each trick.  Value set by calling SetTrickBonusAmount RPC)");
    Register(this, &CommonScripting::DisableTrickBonus, "DisableTrickBonus", "void; Result(0 for success, -1 for failure)");
    Register(this, &CommonScripting::EnableTPose, "EnableTPose", "void; Result(0 for success, -1 for failure)");
    Register(this, &CommonScripting::DisableTPose, "DisableTPose", "void; Result(0 for success, -1 for failure)");
    Register(this, &CommonScripting::SetCameraOnSkater, "SetCameraOnSkater", "void; Result(Sets the camera to look at local skater's location)");
    Register(this, &CommonScripting::EnableHUDPopUp, "EnableHUDPopUp", "void; Result(0 for success, -1 for failure)");
    Register(this, &CommonScripting::DisableHUDPopUp, "DisableHUDPopUp", "void; Result(0 for success, -1 for failure)");
    Register(this, &CommonScripting::GetHipPosition, "GetHipPosition", "void; Result(Returns a string containing the local skater's hip position Vector)");
    Register(this, &CommonScripting::IsRidingSwitch, "IsRidingSwitch", "void; Result(1 for riding switch, 0 for not riding switch)");
    Register(this, &CommonScripting::GetSkateboardNoseDirection, "GetSkateboardNoseDirection", "void; Result(Returns a string containing the local skateboard nose Vector)");
    Register(this, &CommonScripting::IsPopUpOpen, "IsPopUpOpen", "void; Result(1 for pop-up open, 0 for no pop-up, -1 for failure)");
    Register(this, &CommonScripting::GetHeadLook, "GetHeadLook", "void; Result(Returns a string containing the local skater's head look Vector)");
    Register(this, &CommonScripting::SpawnNPC, "SpawnNPC", "string entityName; Result(Spawns an NPC entity - Refer to livingworld_entities_hash.h for list of entities to spawn)");
    Register(this, &CommonScripting::GetPedestrianLocation, "GetPedestrianLocation", "int pedID; Result(Returns a string containing X, Y, Z position of pedestrian)");
    Register(this, &CommonScripting::SetCameraOnPed, "SetCameraOnPed", "float x, float y, float z; Result(Sets the camera to look at pedestrian location)");
    Register(this, &CommonScripting::GetPedestrianCull, "GetPedestrianCull", "int pedestrianID; Result(Sets the pedestrian to be culled out by culling system)");
    Register(this, &CommonScripting::GetDistrictName, "GetDistrictName", "void; Result (Returns string with current district name)");
    Register(this, &CommonScripting::LoadAIPath, "LoadAIPath", "int pathID; Result (Loads a test AI path for the skater to navigate)");
    Register(this, &CommonScripting::UnloadAIPath, "UnloadAIPath", "void; Result (Unloads all test AI path)");
    Register(this, &CommonScripting::IsMessengerOpen, "IsMessengerOpen", "void; Result (Returns 1 for open, 0 for closed, -1 for failure)");
    Register(this, &CommonScripting::IsUserOnline, "IsUserOnline", "void; Result (Return 1 for online, 0 for offline, -1 for failure)");
    Register(this, &CommonScripting::SetInstantWin, "SetInstantWin", "void; Result (Wins the main challenge)");
    Register(this, &CommonScripting::LoadProSkaterModel, "LoadProSkaterModel", "int assetID; Result (Changes the local skater to a different model, refer to recipedefs.h for enum to pass in)");
    Register(this, &CommonScripting::FreeProSkaterModel, "FreeProSkaterModel", "int assetID; Result (Unloads unused skater models to free up memory, refer to recipedefs.h for enum to pass in)");
    Register(this, &CommonScripting::GetAudioMode, "GetAudioMode", "void; Result (Return 0 for full dynamic, 1 for midnight)");
    Register(this, &CommonScripting::IsGameInviteReceived, "IsGameInviteReceived", "void; Result (===PS3 ONLY RPC=== Return 0 for no invites, 1 for invites)");
    Register(this, &CommonScripting::GetRumble, "GetRumble", "void; Result (Return 0 for no off, 1 for on)");
    Register(this, &CommonScripting::GetOnlineGameType, "GetOnlineGameType", "void; Result (Returns a string containing the online gametype)");
    Register(this, &CommonScripting::GetNumCaCParts, "GetNumCaCParts", "int partSlot; Result (Refer to Script_Globals for PartSlot, Stores assetIDs for that slot in JuiceCaCAssetIDs and returns the count)");
    Register(this, &CommonScripting::LoadCaCAsset, "LoadCaCAsset", "int partSlot; Result (Loads CaC asset from assetID)");
    Register(this, &CommonScripting::GetCaCAssetInfo, "GetCaCAssetInfo", "void; Result (Returns a string with the asset name)");
    Register(this, &CommonScripting::GetCaCMorphZoneValue, "GetCaCMorphZoneValue", "int zone; Result (Returns the morph zone value.  Refer to Script_Global for zone enums)");
    Register(this, &CommonScripting::SetCaCModelID, "SetCaCModelID", "string modelID; Result (Sets the model ID for CACPartID)");
    Register(this, &CommonScripting::SetCaCMaterialID, "SetCaCMaterialID", "string materialID; Result (Sets the material ID for CACPartID)");
    Register(this, &CommonScripting::GetCaCPartID, "GetCaCPartID", "int partSlot, int index; Result (Returns the CACPartID from JuiceCACAssetIDs array)");
    Register(this, &CommonScripting::GetSlotFromPartID, "GetSlotFromPartID", "void; Result (Returns the partSlot from the loaded Model and Material ID)");
    Register(this, &CommonScripting::SetUseNewProgression, "SetUseNewProgression", "int enabled; Result (Enables/Disables progression)");
    Register(this, &CommonScripting::SetCameraDrawDebug, "SetCameraDrawDebug", "int enabled; Result (Enables/Disables debug camera info)");
    Register(this, &CommonScripting::SetRenderDebugInfo, "SetRenderDebugInfo", "int enabled; Result (Enables/Disables rendering debug info)");
    Register(this, &CommonScripting::GetCaCSelectedPartID, "GetCaCSelectedPartID", "void; Result (Returns part ID of the selected CAC asset)");
    Register(this, &CommonScripting::GetCaCSelectedMenu, "GetCaCSelectedMenu", "void; Result (Returns index of selected CAC menu)");
    Register(this, &CommonScripting::GetCaCSelectedSubMenu, "GetCaCSelectedSubMenu", "void; Result (Returns index of selected CAC sub menu)");
    Register(this, &CommonScripting::GetCurrentSelectedBrand, "GetCurrentSelectedBrand", "void; Result (Returns the selected brand)");
    Register(this, &CommonScripting::EnableInGameInstantWin, "EnableInGameInstantWin", "void; Result (Enables in-game instant win)");
    Register(this, &CommonScripting::DisableInGameInstantWin, "DisableInGameInstantWin", "void; Result (Disable in-game instant win)");
    Register(this, &CommonScripting::OpenPopup, "OpenPopup", "int popup; Result (Opens the passed in popup enum)");
    Register(this, &CommonScripting::GetFreeSkateSkaterName, "GetFreeSkateSkaterName", "void; Result (Returns the freeskate skater name)");
    Register(this, &CommonScripting::GetFreeSkateLocationName, "GetFreeSkateLocationName", "void; Result (Returns the freeskate location name)");
    Register(this, &CommonScripting::GetFreeSkatePedestrianSetting, "GetFreeSkatePedestrianSetting", "void; Result (Returns the freeskate pedestrian setting)");
    Register(this, &CommonScripting::GetFreeSkateTrafficSetting, "GetFreeSkateTrafficSetting", "void; Result (Returns the freeskate traffic setting)");
    Register(this, &CommonScripting::GetFreeSkateSecuritySetting, "GetFreeSkateSecuritySetting", "void; Result (Returns the freeskate security setting)");
    Register(this, &CommonScripting::UnlockFreeSkateSecuritySetting, "UnlockFreeSkateSecuritySetting", "void; Result (Unlocks the freeskate security setting)");
    Register(this, &CommonScripting::GetPartyPlayPlayerCount, "GetPartyPlayPlayerCount", "void; Result (Returns number of skaters for Party Play)");
    Register(this, &CommonScripting::GetPartyPlaySkaterName, "GetPartyPlaySkaterName", "void; Result (Returns the party play skater name)");
    Register(this, &CommonScripting::GetPartyPlayGameName, "GetPartyPlayGameName", "void; Result (Returns the party play game name)");
    Register(this, &CommonScripting::GetPartyPlayLocationName, "GetPartyPlayLocationName", "void; Result (Returns the party play location name)");
    Register(this, &CommonScripting::EnableAssetDebugInfo, "EnableAssetDebugInfo", "void; Result (Enable rendering of CAC Asset Info)");
    Register(this, &CommonScripting::EnableDebugDrawing, "EnableDebugDrawing", "int enable; Result (1 for enable, 0 disable)");
    Register(this, &CommonScripting::AddDebugLine, "AddDebugLine", "float head_x, float head_y, float head_z, float tail_x, float tail_y, float tail_z, int fill; Result (fill color is a value from 0-7 - kRed, kBlue, kYellow, kPurple, kGreen, kOrange, kBlack, kWhite, kGray)");
    Register(this, &CommonScripting::ClearDebugLines, "ClearDebugLines", "void; Result (Clears the debug lines)");
    Register(this, &CommonScripting::AddDebugText, "AddDebugText", "int x, int y, string text, int fill; Result (fill color is a value from 0-7 - kRed, kBlue, kYellow, kPurple, kGreen, kOrange, kBlack, kWhite, kGray.  Text max is 128)");
    Register(this, &CommonScripting::ClearDebugTexts, "ClearDebugTexts", "void; Result (Clears the debug texts)");
    Register(this, &CommonScripting::ShowSomeRails, "ShowSomeRails", "float radius;; Result (Shows the rails around you at a given radius)");
    Register(this, &CommonScripting::GetNumRailsLocal, "GetNumRailsLocal", "float radius; intResult ()");
    Register(this, &CommonScripting::GetNumRails, "GetNumRails", "float x, float y, float z, float radius; Result (Get the rails around a coordinate)");
    Register(this, &CommonScripting::GetRailFromIndex, "GetRailFromIndex", "int index; 6 float semicolon seperated string, empty, or ERROR Result (Return rails stored after GetNumRails call - max 10 rails)");
    Register(this, &CommonScripting::GetSurfaceNormal, "GetSurfaceNormal", "float start_x, float start_y, float start_z, float end_x, float end_y, float end_z; 6 float semicolon seperated string, empty, or ERROR Result (return 6 floats as string, coordinate x,y,z and normal)");
    Register(this, &CommonScripting::GetSurfaceNormalLocal, "GetSurfaceNormalLocal", "float x, float y, float z; 6 float semicolon seperated string, empty, or ERROR Result (return normal coordinate and vector detected from actor position to coordinate)");
    Register(this, &CommonScripting::GetSurfaceDetection, "GetSurfaceDetection", "float start_x, float start_y, float start_z, float end_x, float end_y, float end_z; 1 true or 0 false Result (between 2 coordinates)");
    Register(this, &CommonScripting::GetSurfaceDetectionLocal, "GetSurfaceDetectionLocal", "float x, float y, float z;  1 true or 0 false Result (between actor and coordinate)");
    Register(this, &CommonScripting::GetNumEntities, "GetNumEntities", "float x, float y, float z, float radius, int entityType; Result (around a coordinate, entityType - 0 pedestrian, 1 vehicle, 2 prop)");
    Register(this, &CommonScripting::GetEntityFromIndex, "GetEntityFromIndex", "int index; Result (return entity from GetNumEntity - max 30 entities)");
    Register(this, &CommonScripting::GetNumHoles, "GetNumHoles", "float x, float y, float z, float radius, float increment, float length; Result (return number of holes discovered around given radius using length of line probe)");
    Register(this, &CommonScripting::GetGeometryHoleFromIndex, "GetGeometryHoleFromIndex", "int index; Result (return the xyz coordinates of the hole found)");
}

/// The namespace of these commands on the Juice server.
// 0x82A94740
const char *CommonScripting::GetNamespaceName() const
{
    return "Cmn";
}

/**
  \brief Counts one hit of an asset in the Juice asset coverage.
  \param args  The asset category and the asset name.
  \return      0.
*/
// 0x82A94750
const int CommonScripting::AddAssetCoverage(VarArgs &args)
{
    char assetCategory[128];
    char assetName[128];
    args.GetString(assetCategory, sizeof(assetCategory));
    args.GetString(assetName, sizeof(assetName));
    JuiceHook::Instance()->AssetHit(assetCategory, assetName, "", 1);
    return 0;
}

/**
  \brief Adds hits to an asset in the Juice asset coverage (0 hits defines the asset).
  \param args  The asset category, the asset name and the number of hits.
  \return      0.
*/
// 0x82A947E0
const int CommonScripting::AddAssetCoverageSet(VarArgs &args)
{
    int hits = 0;
    char assetCategory[128];
    char assetName[128];
    args.GetString(assetCategory, sizeof(assetCategory));
    args.GetString(assetName, sizeof(assetName));
    args.GetInt(hits);
    JuiceHook::Instance()->AssetHit(assetCategory, assetName, "", hits);
    return 0;
}

/**
  \brief Saves an event to the Juice database.
  \param args  The category, event and outcome strings, an int and a float result, a string result, an image name
               and the coordinates (three values separated by semicolons).
  \return      0.
*/
// 0x82A94890
const int CommonScripting::TriggerJuiceEvent(VarArgs &args)
{
    char categoryString[128] = "";
    char eventString[128] = "";
    char outcomeString[128] = "";
    int intValue = -1;
    float floatResult = -1.0f;
    char stringResult[128] = "";
    char imageName[128] = "";
    char coordinates[128] = "";
    args.GetString(categoryString, sizeof(categoryString));
    args.GetString(eventString, sizeof(eventString));
    args.GetString(outcomeString, sizeof(outcomeString));
    args.GetInt(intValue);
    args.GetFloat(floatResult);
    args.GetString(stringResult, sizeof(stringResult));
    args.GetString(imageName, sizeof(imageName));
    args.GetString(coordinates, sizeof(coordinates));
    JuiceHook::Instance()->GameEvent(categoryString, eventString, outcomeString, intValue, floatResult, stringResult, imageName, coordinates);
    return 0;
}

/// The name of the current front-end screen.
// 0x82AB96B8
const char *CommonScripting::GetScreenName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_SCREEN_NAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The index of the selected menu item.
// 0x82AB9760
const int CommonScripting::GetCursorPos(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_CURSOR_POSITION, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The name of the selected menu item.
// 0x82AB9808
const char *CommonScripting::GetMenuName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_MENU_NAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Not implemented: reads the autosave flag and returns -1.
// 0x82A94A70
const int CommonScripting::SetAutosave(VarArgs &args)
{
    int autosave = 0;
    args.GetInt(autosave);
    return -1;
}

/// Switches to the free camera; 0 for success, -1 for failure.
// 0x82AB98B0
const int CommonScripting::EnableFreeCamera(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kENABLE_FREE_CAMERA, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Switches the free camera off; 0 for success, -1 for failure.
// 0x82AB9958
const int CommonScripting::DisableFreeCamera(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kDISABLE_FREE_CAMERA, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The camera's position, direction and field of view as a string.
// 0x82AB9A00
const char *CommonScripting::GetCameraPosition(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_CAMERA_POSITION, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Moves the free camera.
  \param args  The position (x, y, z) and the view direction (x, y, z).
  \return      0.
*/
// 0x82AB5760
const int CommonScripting::SetCameraPosition(VarArgs &args)
{
    float posX = 0.0f;
    args.GetFloat(posX);
    float posY = 0.0f;
    args.GetFloat(posY);
    float posZ = 0.0f;
    args.GetFloat(posZ);
    float dirX = 0.0f;
    args.GetFloat(dirX);
    float dirY = 0.0f;
    args.GetFloat(dirY);
    float dirZ = 0.0f;
    args.GetFloat(dirZ);

    rw::math::vpu::Vector3 direction(dirX, dirY, dirZ);
    rw::math::vpu::Vector3 position(posX, posY, posZ);

    // The camera frame: looking along the direction, with the world Y axis as up.
    rw::math::vpu::Matrix44Affine cameraMatrix;
    cameraMatrix.zAxis = rw::math::vpu::Normalize(direction);
    cameraMatrix.wAxis = position;
    cameraMatrix.xAxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(rw::math::vpu::GetVector3_YAxis(), cameraMatrix.zAxis));
    cameraMatrix.yAxis = rw::math::vpu::Cross(cameraMatrix.zAxis, cameraMatrix.xAxis);

    SkateJuiceMessagingSingleton::Get().SetCameraPosition(cameraMatrix);
    return 0;
}

/// Pauses the game; 0 for success, -1 for failure.
// 0x82AB9AA8
const int CommonScripting::PauseGameplay(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kPAUSE_GAMEPLAY, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Resumes the game; 0 for success, -1 for failure.
// 0x82AB9B50
const int CommonScripting::UnPauseGameplay(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kUNPAUSE_GAMEPLAY, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Not implemented: reads the flag (AI control of the local skater) and returns -1.
// 0x82A94AB8
const int CommonScripting::UseAIController(VarArgs &args)
{
    int enable = 0;
    args.GetInt(enable);
    return -1;
}

/**
  \brief Switches the game's text language.
  \param args  The language (Sk8::FE::LanguageManager::eLanguages).
  \return      0, or -1 for a value that is no language.
*/
// 0x82AB59E8
const int CommonScripting::SetLanguage(VarArgs &args)
{
    int languageID = 0;
    args.GetInt(languageID);
    if (languageID < Sk8::FE::LanguageManager::eLANGUAGE_ENGLISH || languageID > Sk8::FE::LanguageManager::eLANGUAGE_SPANISH)
        return -1;

    SkateJuiceMessagingSingleton::Get().SetLanguageID(languageID);
    return 0;
}

/// The current language as a string.
// 0x82AB9BF8
const char *CommonScripting::GetLanguage(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_LANGUAGE_ID, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Not implemented: returns -1.
// 0x82A94B00
const int CommonScripting::GetNumLanguages(VarArgs &)
{
    return -1;
}

/// The last trick performed.
// 0x82AB9CA0
const char *CommonScripting::GetTrickName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_TRICK_NAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The name of the location chosen in the debug menu.
// 0x82AB9D48
const char *CommonScripting::GetLocationName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_LOCATION_NAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The world file chosen in the debug menu.
// 0x82AB9DF0
const char *CommonScripting::GetWorldName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_WORLD_NAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The game mode the local skater is in.
// 0x82AB9E98
const char *CommonScripting::GetGameMode(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_GAME_MODE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The local skater's id.
// 0x82AB9F40
const int CommonScripting::GetPlayerID(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_PLAYER_ID, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Whether the local skater is HUMAN or AI.
// 0x82AB9FE8
const char *CommonScripting::GetPlayerType(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_PLAYER_TYPE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The local skater's character model.
// 0x82ABA090
const char *CommonScripting::GetCharacterModel(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_CHARACTER_MODEL, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The local skater's position (x, y, z) as a string.
// 0x82ABA138
const char *CommonScripting::GetLocalPlayerLocation(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_PLAYER_LOCATION, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Moves the local skater.
  \param args  The position (x, y, z).
  \return      0.
*/
// 0x82ABA1E0
const int CommonScripting::SetLocalPlayerLocation(VarArgs &args)
{
    float xPos = 0.0f;
    args.GetFloat(xPos);
    float yPos = 0.0f;
    args.GetFloat(yPos);
    float zPos = 0.0f;
    args.GetFloat(zPos);
    return SetPlayerPositionHelper(xPos, yPos, zPos);
}

} // namespace Scripting
} // namespace Juice

/**
  \brief Debug_Teleport/TeleportSkater: sends the local skater to the position of the console variables.
  \param ptr  Unused.
*/
// 0x82ABA278
void TeleportSkater(void *ptr)
{
    Juice::Scripting::SetPlayerPositionHelper(kTeleportX, kTeleportY, kTeleportZ);
}

namespace Juice {
namespace Scripting {

/**
  \brief Moves the local skater (SkateJuiceMessaging::SetLocalPlayerLocation).
  \param posX,posY,posZ  The position.
  \return                0.
*/
// 0x82AB5AA8
int SetPlayerPositionHelper(float posX, float posY, float posZ)
{
    SkateJuiceMessagingSingleton::Get().SetLocalPlayerLocation(posX, posY, posZ);
    return 0;
}

/// 1 when the front end runs, 0 in the game.
// 0x82ABA2C0
const int CommonScripting::IsInBackEnd(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kIS_IN_BACKEND, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Unlocks everything that can be unlocked.
// 0x82ABA368
const int CommonScripting::UnlockAll(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kSET_UNLOCK_ALL, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Sets the cash of the user's profile.
  \param args  The amount.
  \return      0.
*/
// 0x82AB5B58
const int CommonScripting::SetProfileCash(VarArgs &args)
{
    int cashAmount = 0;
    args.GetInt(cashAmount);
    SkateJuiceMessagingSingleton::Get().SetProfileCash(cashAmount);
    return 0;
}

/// Not implemented: reads the player index and returns -1.
// 0x82A94B10
const int CommonScripting::SetMissionResult(VarArgs &args)
{
    int playerIndex = 0;
    args.GetInt(playerIndex);
    return -1;
}

/// The name of the main challenge.
// 0x82ABA410
const char *CommonScripting::GetChallengeName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_CHALLENGE_NAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Sets the score of the current challenge.
  \param args  The score.
  \return      The simulation thread's reply.
*/
// 0x82ABA4B8
const int CommonScripting::SetScore(VarArgs &args)
{
    int score = 0;
    args.GetInt(score);
    SkateJuiceMessagingSingleton::Get().SetChallengeScoreData(score);
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kSET_CHALLENGE_SCORE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The score of the current challenge.
// 0x82ABA5F8
const int CommonScripting::GetScore(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_CHALLENGE_SCORE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Adds the bonus set by SetTrickBonusAmount to each trick.
// 0x82ABA6A0
const int CommonScripting::EnableTrickBonus(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kENABLE_TRICK_BONUS, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Stops the trick bonus; 0 for success, -1 for failure.
// 0x82ABA748
const int CommonScripting::DisableTrickBonus(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kDISABLE_TRICK_BONUS, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Sets the bonus points EnableTrickBonus adds to each trick.
  \param args  The bonus.
  \return      0.
*/
// 0x82AB5C30
const int CommonScripting::SetTrickBonusAmount(VarArgs &args)
{
    int bonusAmount = 0;
    args.GetInt(bonusAmount);
    SkateJuiceMessagingSingleton::Get().SetTrickBonus(bonusAmount);
    return 0;
}

/// Puts the local skater in the T pose; 0 for success, -1 for failure.
// 0x82ABA7F0
const int CommonScripting::EnableTPose(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kENABLE_T_POSE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Ends the T pose; 0 for success, -1 for failure.
// 0x82ABA898
const int CommonScripting::DisableTPose(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kDISABLE_T_POSE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The local skater's name.
// 0x82ABA940
const char *CommonScripting::GetPlayerName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_SKATER_NAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Not implemented: returns -1.
// 0x82A94B58
const int CommonScripting::EnableAIController(VarArgs &)
{
    return -1;
}

/**
  \brief Sets the trick the local skater performs next.
  \param args  The trick's name (ANIM_BOARDTRICKS in actiongraphinputlistener); kept in mPerformTrick.
  \return      0.
*/
// 0x82AB5D08
const int CommonScripting::SetPerformTrick(VarArgs &args)
{
    args.GetString(mPerformTrick, sizeof(mPerformTrick));
    SkateJuiceMessagingSingleton::Get().SetTrickToPerform(mPerformTrick);
    return 0;
}

/**
  \brief Sets the height of the trick SetPerformTrick sets.
  \param args  The height (up to 1; a negative height becomes 0).
  \return      0.
*/
// 0x82AB5DE8
const int CommonScripting::SetTrickHeight(VarArgs &args)
{
    float height = -1.0f;
    args.GetFloat(height);
    if (height < 0.0f)
        height = 0.0f;

    SkateJuiceMessagingSingleton::Get().SetTrickHeight(height);
    return 0;
}

/// The physics state of the local skater.
// 0x82ABA9E8
const char *CommonScripting::GetPhysicsState(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_PHYSICS_STATE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The local skater's speed.
// 0x82ABAA90
const float CommonScripting::GetSkaterSpeed(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetFloatMessage(JuiceMessaging::kGET_SKATER_SPEED, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The sound effects volume.
// 0x82ABAB38
const float CommonScripting::GetSFXVolume(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetFloatMessage(JuiceMessaging::kGET_SFX_VOLUME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The dialogue volume.
// 0x82ABABE0
const float CommonScripting::GetDialogueVolume(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetFloatMessage(JuiceMessaging::kGET_DIALOGUE_VOLUME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The music volume.
// 0x82ABAC88
const float CommonScripting::GetMusicVolume(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetFloatMessage(JuiceMessaging::kGET_MUSIC_VOLUME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The screen brightness.
// 0x82ABAD30
const float CommonScripting::GetScreenBrightness(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetFloatMessage(JuiceMessaging::kGET_SCREEN_BRIGHTNESS, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The HUD option: 0 off, 1 on.
// 0x82ABADD8
const int CommonScripting::GetHud(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_HUD, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The subtitles option: 0 off, 1 on.
// 0x82ABAE80
const int CommonScripting::GetSubtitles(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_SUBTITLES, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The mini-map option: 0 off, 1 on.
// 0x82ABAF28
const int CommonScripting::GetMiniMap(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_MINI_MAP, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The autosave option: 0 off, 1 on.
// 0x82ABAFD0
const int CommonScripting::GetAutoSave(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_AUTO_SAVE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The units option: 0 feet, 1 meters.
// 0x82ABB078
const int CommonScripting::GetUnits(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_UNITS, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The silent sign-in option: 0 off, 1 on.
// 0x82ABB120
const int CommonScripting::GetSilentSignIn(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_SILENTSIGNIN, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// 1 in free skate, 0 otherwise, -1 for failure.
// 0x82ABB1C8
const int CommonScripting::IsFreeSkating(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kIS_FREE_SKATING, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Points the camera at the local skater.
  \param args  The camera offset.
  \return      0.
*/
// 0x82AB5EA0
const int CommonScripting::SetCameraOnSkater(VarArgs &args)
{
    float offset = 0.0f;
    args.GetFloat(offset);
    SkateJuiceMessagingSingleton::Get().SetCameraOnSkater(offset);
    return 0;
}

/// Shows the HUD pop-ups; 0 for success, -1 for failure.
// 0x82ABB270
const int CommonScripting::EnableHUDPopUp(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kENABLE_HUD_POPUP, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Hides the HUD pop-ups; 0 for success, -1 for failure.
// 0x82ABB318
const int CommonScripting::DisableHUDPopUp(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kDISABLE_HUD_POPUP, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The local skater's hip position as a string.
// 0x82ABB3C0
const char *CommonScripting::GetHipPosition(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_HIP_POSITION, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// 1 when the local skater rides switch, 0 otherwise.
// 0x82ABB468
const int CommonScripting::IsRidingSwitch(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kIS_RIDING_SWITCH, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The direction of the local skateboard's nose as a string.
// 0x82ABB510
const char *CommonScripting::GetSkateboardNoseDirection(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_SKATEBOARD_DIRECTION, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// 1 while a pop-up is open, 0 otherwise, -1 for failure.
// 0x82ABB5B8
const int CommonScripting::IsPopUpOpen(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kIS_POPUP_DISPLAYING, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The local skater's head look direction as a string.
// 0x82ABB660
const char *CommonScripting::GetHeadLook(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_HEAD_LOOK, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Spawns a living world entity.
  \param args  The entity's name (livingworld_entities_hash.h); kept in mNPCName.
  \return      What SkateJuiceMessaging::GetSpawnNPC returns.
*/
// 0x82AB5F38
const int CommonScripting::SpawnNPC(VarArgs &args)
{
    args.GetString(mNPCName, sizeof(mNPCName));
    return SkateJuiceMessagingSingleton::Get().GetSpawnNPC(mNPCName);
}

/**
  \brief A pedestrian's position.
  \param args  The pedestrian's id.
  \return      The position (x, y, z) as a string.
*/
// 0x82AB5FD8
const char *CommonScripting::GetPedestrianLocation(VarArgs &args)
{
    int pedId = 0;
    args.GetInt(pedId);
    return SkateJuiceMessagingSingleton::Get().GetPedestrianLocation(pedId);
}

/**
  \brief Points the camera at a pedestrian's position.
  \param args  The position (x, y, z).
  \return      What SkateJuiceMessaging::SetCameraOnPedData returns.
*/
// 0x82AB6068
const int CommonScripting::SetCameraOnPed(VarArgs &args)
{
    float posX = 0.0f;
    args.GetFloat(posX);
    float posY = 0.0f;
    args.GetFloat(posY);
    float posZ = 0.0f;
    args.GetFloat(posZ);
    return SkateJuiceMessagingSingleton::Get().SetCameraOnPedData(rw::math::vpu::Vector3(posX, posY, posZ));
}

/**
  \brief Has the culling system cull a pedestrian.
  \param args  The pedestrian's id.
  \return      What SkateJuiceMessaging::GetPedestrianCull returns.
*/
// 0x82AB6178
const int CommonScripting::GetPedestrianCull(VarArgs &args)
{
    int pedId = 0;
    args.GetInt(pedId);
    return SkateJuiceMessagingSingleton::Get().GetPedestrianCull(pedId);
}

/**
  \brief Loads a test AI path for the local skater.
  \param args  The path's id.
  \return      0.
*/
// 0x82AB6208
const int CommonScripting::LoadAIPath(VarArgs &args)
{
    int pathID = 0;
    args.GetInt(pathID);
    SkateJuiceMessagingSingleton::Get().LoadAIPath(pathID);
    return 0;
}

/// Unloads the test AI paths.
// 0x82ABB708
const int CommonScripting::UnloadAIPath(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kUNLOAD_AI_PATH, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// 1 while the messenger is open, 0 when closed, -1 for failure.
// 0x82ABB7B0
const int CommonScripting::IsMessengerOpen(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kIS_MESSENGER_OPEN, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// 1 when the user is online, 0 offline, -1 for failure.
// 0x82ABB858
const int CommonScripting::IsUserOnline(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kIS_USER_ONLINE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Wins the main challenge.
// 0x82ABB900
const int CommonScripting::SetInstantWin(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kSET_INSTANT_WIN, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Gives the local skater another model.
  \param args  The asset id (recipedefs.h).
  \return      The simulation thread's reply.
*/
// 0x82ABB9A8
const int CommonScripting::LoadProSkaterModel(VarArgs &args)
{
    int assetId = 0;
    args.GetInt(assetId);
    SkateJuiceMessagingSingleton::Get().SetLoadProSkaterData(assetId);
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kLOAD_PRO_SKATER, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Unloads an unused skater model.
  \param args  The asset id (recipedefs.h).
  \return      The simulation thread's reply.
*/
// 0x82ABBAE8
const int CommonScripting::FreeProSkaterModel(VarArgs &args)
{
    int assetId = 0;
    args.GetInt(assetId);
    SkateJuiceMessagingSingleton::Get().SetFreeProSkaterData(assetId);
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kFREE_PRO_SKATER, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The audio mode: 0 full dynamic range, 1 midnight.
// 0x82ABBC28
const int CommonScripting::GetAudioMode(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_AUDIO_MODE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Whether a game invite arrived (a PS3 command): asks for the number of messages.
// 0x82ABBCD0
const int CommonScripting::IsGameInviteReceived(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_NUM_MESSAGES, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The rumble option: 0 off, 1 on.
// 0x82ABBD78
const int CommonScripting::GetRumble(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_RUMBLE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The online game type.
// 0x82ABBE20
const char *CommonScripting::GetOnlineGameType(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_ONLINE_GAMETYPE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Stores the Create-a-Skater asset ids of a part slot.
  \param args  The part slot (Script_Globals).
  \return      The number of assets in the slot.
*/
// 0x82ABBEC8
const int CommonScripting::GetNumCaCParts(VarArgs &args)
{
    int partSlot = 0;
    args.GetInt(partSlot);
    SkateJuiceMessagingSingleton::Get().SetCaCSlotPart(partSlot);
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_NUM_SLOTPART, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief One of the asset ids GetNumCaCParts stored.
  \param args  The part slot and the index.
  \return      The Create-a-Skater part id.
*/
// 0x82ABC008
const char *CommonScripting::GetCaCPartID(VarArgs &args)
{
    int partSlot = 0;
    args.GetInt(partSlot);
    int index = 0;
    args.GetInt(index);
    SkateJuiceMessagingSingleton::Get().SetCaCAssetIDIndex(partSlot, index);
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_SLOT_PARTID, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The name of the loaded Create-a-Skater asset.
// 0x82ABC118
const char *CommonScripting::GetCaCAssetInfo(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_ASSET_INFO, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Loads a Create-a-Skater asset.
  \param args  The part slot.
  \return      The front end's reply.
*/
// 0x82ABC1C0
const int CommonScripting::LoadCaCAsset(VarArgs &args)
{
    int partSlot = 0;
    args.GetInt(partSlot);
    SkateJuiceMessagingSingleton::Get().SetCaCAssetToLoad(partSlot);
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kSET_ASSET_TO_LOAD, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief A Create-a-Skater morph zone's value.
  \param args  The zone (Script_Global).
  \return      The value.
*/
// 0x82ABC300
const float CommonScripting::GetCaCMorphZoneValue(VarArgs &args)
{
    int zone = 0;
    args.GetInt(zone);
    SkateJuiceMessagingSingleton::Get().SetCaCMorphZone(zone);
    return SkateJuiceMessagingSingleton::Get().GetFloatMessage(JuiceMessaging::kGET_MORPH_ZONE, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Sets the model id of the Create-a-Skater part id.
  \param args  The model id.
  \return      1.
*/
// 0x82AB62E0
const int CommonScripting::SetCaCModelID(VarArgs &args)
{
    char modelID[24] = "";
    args.GetString(modelID, sizeof(modelID));
    SkateJuiceMessagingSingleton::Get().SetModelID(modelID);
    return 1;
}

/**
  \brief Sets the material id of the Create-a-Skater part id.
  \param args  The material id.
  \return      1.
*/
// 0x82AB63D0
const int CommonScripting::SetCaCMaterialID(VarArgs &args)
{
    char materialID[24] = "";
    args.GetString(materialID, sizeof(materialID));
    SkateJuiceMessagingSingleton::Get().SetMaterialID(materialID);
    return 1;
}

/// The part slot of the loaded model and material id.
// 0x82ABC440
const int CommonScripting::GetSlotFromPartID(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_SLOT_FROM_PARTID, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Switches the progression on or off.
  \param args  1 on, 0 off.
  \return      The simulation thread's reply.
*/
// 0x82ABC4E8
const int CommonScripting::SetUseNewProgression(VarArgs &args)
{
    int enabled = 0;
    args.GetInt(enabled);
    SkateJuiceMessagingSingleton::Get().SetUseProgressionData(enabled);
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kSET_USE_PROGRESSION, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Switches the camera's debug information on or off.
  \param args  1 on, 0 off.
  \return      The presentation thread's reply.
*/
// 0x82ABC628
const int CommonScripting::SetCameraDrawDebug(VarArgs &args)
{
    int enabled = 0;
    args.GetInt(enabled);
    SkateJuiceMessagingSingleton::Get().SetDebugCameraInfoData(enabled);
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kSET_DEBUG_CAMERA_INFO, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Switches the rendering debug information on or off.
  \param args  1 on, 0 off.
  \return      The simulation thread's reply.
*/
// 0x82ABC768
const int CommonScripting::SetRenderDebugInfo(VarArgs &args)
{
    int enabled = 0;
    args.GetInt(enabled);
    SkateJuiceMessagingSingleton::Get().SetRenderDebugInfoData(enabled);
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kSET_RENDER_DEBUG_INFO, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The part id of the selected Create-a-Skater asset.
// 0x82ABC8A8
const char *CommonScripting::GetCaCSelectedPartID(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_SELECTED_PARTID, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The index of the selected Create-a-Skater menu.
// 0x82ABC950
const int CommonScripting::GetCaCSelectedMenu(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_SELECTED_CACMENU, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The index of the selected Create-a-Skater sub menu.
// 0x82ABC9F8
const int CommonScripting::GetCaCSelectedSubMenu(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_SELECTED_CACSUBMENU, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The selected brand.
// 0x82ABCAA0
const char *CommonScripting::GetCurrentSelectedBrand(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_SELECTED_BRAND, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Switches the in-game instant win on.
// 0x82ABCB48
const int CommonScripting::EnableInGameInstantWin(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kENABLE_INGAME_INSTANT_WIN, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Switches the in-game instant win off.
// 0x82ABCBF0
const int CommonScripting::DisableInGameInstantWin(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kDISABLE_INGAME_INSTANT_WIN, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Opens a pop-up.
  \param args  The pop-up.
  \return      The front end's reply.
*/
// 0x82ABCC98
const int CommonScripting::OpenPopup(VarArgs &args)
{
    int popup = 0;
    args.GetInt(popup);
    SkateJuiceMessagingSingleton::Get().GetPopupIndex(popup);
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kOPEN_POPUP, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The free skate skater name.
// 0x82ABCDD8
const char *CommonScripting::GetFreeSkateSkaterName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_FS_SKATERNAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The free skate location name.
// 0x82ABCE80
const char *CommonScripting::GetFreeSkateLocationName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_FS_LOCATIONNAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The free skate pedestrian setting.
// 0x82ABCF28
const float CommonScripting::GetFreeSkatePedestrianSetting(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetFloatMessage(JuiceMessaging::kGET_FS_PEDSETTING, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The free skate traffic setting.
// 0x82ABCFD0
const float CommonScripting::GetFreeSkateTrafficSetting(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetFloatMessage(JuiceMessaging::kGET_FS_TRAFFICSETTING, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The free skate security setting.
// 0x82ABD078
const int CommonScripting::GetFreeSkateSecuritySetting(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_FS_SECURITYSETTING, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Unlocks the free skate security setting.
// 0x82ABD120
const int CommonScripting::UnlockFreeSkateSecuritySetting(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_FS_UNLOCKSECURITYSETTING, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The number of skaters in party play.
// 0x82ABD1C8
const int CommonScripting::GetPartyPlayPlayerCount(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kGET_PP_NUMSKATER, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The party play skater name.
// 0x82ABD270
const char *CommonScripting::GetPartyPlaySkaterName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_PP_SKATERNAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The party play game name.
// 0x82ABD318
const char *CommonScripting::GetPartyPlayGameName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_PP_GAMENAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// The party play location name.
// 0x82ABD3C0
const char *CommonScripting::GetPartyPlayLocationName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_PP_LOCATIONNAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/// Switches on the rendering of the Create-a-Skater asset information.
// 0x82ABD468
const int CommonScripting::EnableAssetDebugInfo(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetIntegerMessage(JuiceMessaging::kENABLE_CACASSETINFO, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Switches the drawing of the debug lines and texts on or off.
  \param args  1 on (the default), 0 off.
  \return      0.
*/
// 0x82AB64C0
const int CommonScripting::EnableDebugDrawing(VarArgs &args)
{
    int enable = 1;
    args.GetInt(enable);
    SkateJuiceMessagingSingleton::Get().SetEnableDebugDrawing(JuiceMessaging::kENABLE_DEBUG_DRAWING, enable);
    return 0;
}

/**
  \brief Adds a debug line.
  \param args  The head (x, y, z), the tail (x, y, z) and the colour (0-7: kRed, kBlue, kYellow, kPurple, kGreen,
               kOrange, kBlack, kWhite, kGray).
  \return      0.
*/
// 0x82AB6598
const int CommonScripting::AddDebugLine(VarArgs &args)
{
    float head_x = -1.0f;
    args.GetFloat(head_x);
    float head_y = -1.0f;
    args.GetFloat(head_y);
    float head_z = -1.0f;
    args.GetFloat(head_z);
    float tail_x = -1.0f;
    args.GetFloat(tail_x);
    float tail_y = -1.0f;
    args.GetFloat(tail_y);
    float tail_z = -1.0f;
    args.GetFloat(tail_z);
    int fill = 0;
    args.GetInt(fill);
    rw::math::vpu::Vector3 headPos(head_x, head_y, head_z);
    rw::math::vpu::Vector3 tailPos(tail_x, tail_y, tail_z);
    SkateJuiceMessagingSingleton::Get().AddDebugLine(JuiceMessaging::kADD_DEBUG_LINE, headPos, tailPos, fill);
    return 0;
}

/// Removes the debug lines.
// 0x82AB6748
const int CommonScripting::ClearDebugLines(VarArgs &)
{
    SkateJuiceMessagingSingleton::Get().ClearDebugLines(JuiceMessaging::kCLEAR_DEBUG_LINES);
    return 0;
}

/**
  \brief Adds a debug text.
  \param args  The screen position (x, y), the text (up to 127 characters) and the colour (as AddDebugLine).
  \return      0.
*/
// 0x82AB67F0
const int CommonScripting::AddDebugText(VarArgs &args)
{
    int x = 0;
    args.GetInt(x);
    int y = 0;
    args.GetInt(y);
    char text[128];
    args.GetString(text, sizeof(text));
    int fill = 0;
    args.GetInt(fill);
    SkateJuiceMessagingSingleton::Get().AddDebugText(JuiceMessaging::kADD_DEBUG_TEXT, x, y, text, fill);
    return 0;
}

/// Removes the debug texts.
// 0x82AB68E0
const int CommonScripting::ClearDebugTexts(VarArgs &)
{
    SkateJuiceMessagingSingleton::Get().ClearDebugTexts(JuiceMessaging::kCLEAR_DEBUG_TEXTS);
    return 0;
}

/**
  \brief Shows the rails around the local skater.
  \param args  The radius (a negative radius becomes 0).
  \return      0.
*/
// 0x82AB6988
const int CommonScripting::ShowSomeRails(VarArgs &args)
{
    float radius = -1.0f;
    args.GetFloat(radius);
    if (radius < 0.0f)
        radius = 0.0f;

    // The message type goes in as the message id.
    SkateJuiceMessagingSingleton::Get().ShowSomeRails(JuiceMessaging::kSHOW_SOME_RAILS, radius);
    return 0;
}

/**
  \brief Counts the rails around the local skater.
  \param args  The radius (a negative radius becomes 0).
  \return      The number of rails.
*/
// 0x82AB6A48
const int CommonScripting::GetNumRailsLocal(VarArgs &args)
{
    float radius = -1.0f;
    args.GetFloat(radius);
    if (radius < 0.0f)
        radius = 0.0f;

    return SkateJuiceMessagingSingleton::Get().ReturnNumRailsLocal(JuiceMessaging::kGET_NUM_RAILS_LOCAL, radius);
}

/**
  \brief Counts the rails around a position and keeps them for GetRailFromIndex.
  \param args  The position (x, y, z) and the radius (a negative radius becomes 0).
  \return      The number of rails.
*/
// 0x82AB6B00
const int CommonScripting::GetNumRails(VarArgs &args)
{
    float x = -1.0f;
    args.GetFloat(x);
    float y = -1.0f;
    args.GetFloat(y);
    float z = -1.0f;
    args.GetFloat(z);
    rw::math::vpu::Vector3 coord(x, y, z);
    float radius = -1.0f;
    args.GetFloat(radius);
    if (radius < 0.0f)
        radius = 0.0f;

    return SkateJuiceMessagingSingleton::Get().ReturnNumRails(JuiceMessaging::kGET_NUM_RAILS, coord, radius);
}

/**
  \brief One of the rails GetNumRails found (up to 10).
  \param args  The index.
  \return      Six floats separated by semicolons, an empty string for a negative index, or ERROR.
*/
// 0x82AB6C48
const char *CommonScripting::GetRailFromIndex(VarArgs &args)
{
    int index = 0;
    args.GetInt(index);
    if (index < 0)
        return "";

    return SkateJuiceMessagingSingleton::Get().ReturnRailFromIndex(JuiceMessaging::kGET_RAIL_FROM_INDEX, index);
}

/**
  \brief The surface between the local skater and a position.
  \param args  The position (x, y, z).
  \return      The point and the normal (six floats separated by semicolons), an empty string, or ERROR.
*/
// 0x82AB6D10
const char *CommonScripting::GetSurfaceNormalLocal(VarArgs &args)
{
    float x = -1.0f;
    args.GetFloat(x);
    float y = -1.0f;
    args.GetFloat(y);
    float z = -1.0f;
    args.GetFloat(z);
    return SkateJuiceMessagingSingleton::Get().ReturnSurfaceNormalLocal(JuiceMessaging::kGET_SURFACE_NORMAL_LOCAL, rw::math::vpu::Vector3(x, y, z));
}

/**
  \brief The surface between two positions.
  \param args  The start (x, y, z) and the end (x, y, z).
  \return      The point and the normal (six floats separated by semicolons), an empty string, or ERROR.
*/
// 0x82AB6E20
const char *CommonScripting::GetSurfaceNormal(VarArgs &args)
{
    float start_x = -1.0f;
    args.GetFloat(start_x);
    float start_y = -1.0f;
    args.GetFloat(start_y);
    float start_z = -1.0f;
    args.GetFloat(start_z);
    float end_x = -1.0f;
    args.GetFloat(end_x);
    float end_y = -1.0f;
    args.GetFloat(end_y);
    float end_z = -1.0f;
    args.GetFloat(end_z);
    rw::math::vpu::Vector3 start(start_x, start_y, start_z);
    rw::math::vpu::Vector3 end(end_x, end_y, end_z);
    return SkateJuiceMessagingSingleton::Get().ReturnSurfaceNormal(JuiceMessaging::kGET_SURFACE_NORMAL, start, end);
}

/**
  \brief Whether there is a surface between the local skater and a position.
  \param args  The position (x, y, z) and a height (default 1).
  \return      1 or 0.
*/
// 0x82AB6FB0
const int CommonScripting::GetSurfaceDetectionLocal(VarArgs &args)
{
    float x = -1.0f;
    args.GetFloat(x);
    float y = -1.0f;
    args.GetFloat(y);
    float z = -1.0f;
    args.GetFloat(z);
    float height = 1.0f;
    args.GetFloat(height);
    return SkateJuiceMessagingSingleton::Get().ReturnSurfaceDetectionLocal(JuiceMessaging::kGET_SURFACE_DETECTION_LOCAL, rw::math::vpu::Vector3(x, y, z), height);
}

/**
  \brief Whether there is a surface between two positions.
  \param args  The start (x, y, z) and the end (x, y, z).
  \return      1 or 0.
*/
// 0x82AB70E8
const int CommonScripting::GetSurfaceDetection(VarArgs &args)
{
    float start_x = -1.0f;
    args.GetFloat(start_x);
    float start_y = -1.0f;
    args.GetFloat(start_y);
    float start_z = -1.0f;
    args.GetFloat(start_z);
    float end_x = -1.0f;
    args.GetFloat(end_x);
    float end_y = -1.0f;
    args.GetFloat(end_y);
    float end_z = -1.0f;
    args.GetFloat(end_z);
    rw::math::vpu::Vector3 start(start_x, start_y, start_z);
    rw::math::vpu::Vector3 end(end_x, end_y, end_z);
    return SkateJuiceMessagingSingleton::Get().ReturnSurfaceDetection(JuiceMessaging::kGET_SURFACE_DETECTION, start, end);
}

/**
  \brief Counts the entities around a position and keeps them for GetEntityFromIndex.
  \param args  The position (x, y, z), the radius and the entity type (0 pedestrian, 1 vehicle, 2 prop); negative
               values become 0.
  \return      The number of entities.
*/
// 0x82AB7278
const int CommonScripting::GetNumEntities(VarArgs &args)
{
    float x = -1.0f;
    args.GetFloat(x);
    float y = -1.0f;
    args.GetFloat(y);
    float z = -1.0f;
    args.GetFloat(z);
    rw::math::vpu::Vector3 coord(x, y, z);
    float radius = -1.0f;
    args.GetFloat(radius);
    if (radius < 0.0f)
        radius = 0.0f;

    int entityType = -1;
    args.GetInt(entityType);
    if (entityType < 0)
        entityType = 0;

    return SkateJuiceMessagingSingleton::Get().ReturnNumEntities(JuiceMessaging::kGET_NUM_ENTITIES, coord, radius, entityType);
}

/**
  \brief One of the entities GetNumEntities found (up to 30).
  \param args  The index.
  \return      The entity, or an empty string for a negative index.
*/
// 0x82AB7400
const char *CommonScripting::GetEntityFromIndex(VarArgs &args)
{
    int index = 0;
    args.GetInt(index);
    if (index < 0)
        return "";

    return SkateJuiceMessagingSingleton::Get().ReturnEntityFromIndex(JuiceMessaging::kGET_ENTITY_FROM_INDEX, index);
}

/// The name of the current district.
// 0x82ABD510
const char *CommonScripting::GetDistrictName(VarArgs &)
{
    return SkateJuiceMessagingSingleton::Get().GetStringMessage(JuiceMessaging::kGET_DISTRICT_NAME, rw::math::vpu::GetMatrix44Affine_Zero());
}

/**
  \brief Probes for holes in the geometry around a position and keeps them for GetGeometryHoleFromIndex.
  \param args  The position (x, y, z), the radius, the increment between the probes (default 0.1; a value that is
               not positive becomes 0.1) and the length of the probe lines (default 1000).
  \return      The number of holes.
*/
// 0x82AB74C8
const int CommonScripting::GetNumHoles(VarArgs &args)
{
    float x = 0.0f;
    args.GetFloat(x);
    float y = 0.0f;
    args.GetFloat(y);
    float z = 0.0f;
    args.GetFloat(z);
    float radius = 0.0f;
    args.GetFloat(radius);
    float increment = 0.1f;
    args.GetFloat(increment);
    if (increment <= 0.0f)
        increment = 0.1f;

    float length = 1000.0f;
    args.GetFloat(length);
    return SkateJuiceMessagingSingleton::Get().ReturnNumHoles(JuiceMessaging::kGET_NUM_HOLES, rw::math::vpu::Vector3(x, y, z), radius, increment, length);
}

/**
  \brief One of the holes GetNumHoles found.
  \param args  The index.
  \return      The hole's position, or an empty string for a negative index.
*/
// 0x82AB7658
const char *CommonScripting::GetGeometryHoleFromIndex(VarArgs &args)
{
    int index = 0;
    args.GetInt(index);
    if (index < 0)
        return "";

    // As shipped: through ReturnEntityFromIndex, not ReturnGeometryHoleFromIndex.
    return SkateJuiceMessagingSingleton::Get().ReturnEntityFromIndex(JuiceMessaging::kGET_GEOMETRYHOLE_FROM_INDEX, index);
}

} // namespace Scripting
} // namespace Juice
