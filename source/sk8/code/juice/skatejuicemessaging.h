// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::JuiceMessaging::SkateJuiceMessaging: game side of the Juice test-automation requests.

#ifndef JUICE_SKATEJUICEMESSAGING_H
#define JUICE_SKATEJUICEMESSAGING_H

#if defined _MSC_VER
    #pragma once
#endif

#include <limits.h>
#include "juicethreadbroadcaster.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"
#include "eathread/eathread_rwmutex.h"

class cMsgJuiceReply;   // generated/eventsys/messages/cmsgjuicereply.h (it includes this header)

namespace Juice {
namespace Scripting {
class JuiceGameScripting;
} // namespace Scripting

namespace JuiceMessaging {

/// Fixed-size (255 characters) string carried by the Juice messages between the threads.
class JuiceString
{
    char mStringData[255];

public:
    JuiceString(const char *pString);

    JuiceString(const JuiceString &pJuiceString);

    JuiceString();

    ~JuiceString();

    const char *GetString() const;
};

/// Requests Juice can make of the game (queries answered through a reply message, and commands).
enum eJuiceMessageType
{
    kNO_EXPECTED_MESSAGE = 0,
    kSET_SIM_FPS_EVENTS = 1,
    kSET_PRES_FPS_EVENTS = 2,
    kGET_CAMERA_POSITION = 3,
    kSET_CAMERA_POSITION = 4,
    kENABLE_FREE_CAMERA = 5,
    kDISABLE_FREE_CAMERA = 6,
    kSET_CAMERA_ON_SKATER = 7,
    kSET_CAMERA_ON_PED = 8,
    kGET_HIP_POSITION = 9,
    kGET_SCREEN_NAME = 10,
    kPROFILE_SIM_THREAD = 11,
    kPROFILE_PRES_THREAD = 12,
    kGET_PLAYER_ID = 13,
    kGET_PLAYER_LOCATION = 14,
    kSET_PLAYER_LOCATION = 15,
    kGET_LOCATION_NAME = 16,
    kGET_WORLD_NAME = 17,
    kGET_GAME_MODE = 18,
    kGET_PLAYER_TYPE = 19,
    kGET_CHARACTER_MODEL = 20,
    kGET_PHYSICS_STATE = 21,
    kGET_SKATER_SPEED = 22,
    kGET_CHALLENGE_NAME = 23,
    kGET_SKATEBOARD_DIRECTION = 24,
    kGET_HEAD_LOOK = 25,
    kIS_RIDING_SWITCH = 26,
    kSET_SPAWN_NPC = 27,
    kGET_PED_LOCATION = 28,
    kSET_CULL_PED = 29,
    kPAUSE_GAMEPLAY = 30,
    kUNPAUSE_GAMEPLAY = 31,
    kLOAD_AI_PATH = 32,
    kUNLOAD_AI_PATH = 33,
    kSET_FOLLOW_AI_PATH = 34,
    kSET_UNFOLLOW_AI_PATH = 35,
    kSET_INSTANT_WIN = 36,
    kLOAD_PRO_SKATER = 37,
    kFREE_PRO_SKATER = 38,
    kGET_TRICK_NAME = 39,
    kIS_IN_BACKEND = 40,
    kGET_CURSOR_POSITION = 41,
    kGET_MENU_NAME = 42,
    kSET_CHALLENGE_SCORE = 43,
    kGET_CHALLENGE_SCORE = 44,
    kGET_SFX_VOLUME = 45,
    kGET_DIALOGUE_VOLUME = 46,
    kGET_MUSIC_VOLUME = 47,
    kGET_SCREEN_BRIGHTNESS = 48,
    kGET_HUD = 49,
    kGET_SUBTITLES = 50,
    kGET_MINI_MAP = 51,
    kGET_AUTO_SAVE = 52,
    kGET_UNITS = 53,
    kGET_SILENTSIGNIN = 54,
    kSET_PROFILE_CASH = 55,
    kSET_TRICK_BONUS = 56,
    kSET_TRICK_PERFORM = 57,
    kSET_TRICK_HEIGHT = 58,
    kGET_SKATER_NAME = 59,
    kIS_FREE_SKATING = 60,
    kIS_POPUP_DISPLAYING = 61,
    kENABLE_TRICK_BONUS = 62,
    kDISABLE_TRICK_BONUS = 63,
    kENABLE_T_POSE = 64,
    kDISABLE_T_POSE = 65,
    kENABLE_HUD_POPUP = 66,
    kDISABLE_HUD_POPUP = 67,
    kSET_LANGUAGE_ID = 68,
    kGET_LANGUAGE_ID = 69,
    kGET_DISTRICT_NAME = 70,
    kIS_MESSENGER_OPEN = 71,
    kIS_USER_ONLINE = 72,
    kGET_AUDIO_MODE = 73,
    kGET_NUM_MESSAGES = 74,
    kGET_RUMBLE = 75,
    kGET_ONLINE_GAMETYPE = 76,
    kGET_NUM_SLOTPART = 77,
    kSET_ASSET_TO_LOAD = 78,
    kGET_ASSET_INFO = 79,
    kGET_MORPH_ZONE = 80,
    kSET_MODEL_ID = 81,
    kSET_MATERIAL_ID = 82,
    kGET_SLOT_PARTID = 83,
    kGET_SLOT_FROM_PARTID = 84,
    kSET_USE_PROGRESSION = 85,
    kSET_DEBUG_CAMERA_INFO = 86,
    kSET_RENDER_DEBUG_INFO = 87,
    kGET_SELECTED_PARTID = 88,
    kGET_SELECTED_CACMENU = 89,
    kGET_SELECTED_CACSUBMENU = 90,
    kSET_UNLOCK_ALL = 91,
    kGET_SELECTED_BRAND = 92,
    kENABLE_INGAME_INSTANT_WIN = 93,
    kDISABLE_INGAME_INSTANT_WIN = 94,
    kOPEN_POPUP = 95,
    kGET_FS_SKATERNAME = 96,
    kGET_FS_LOCATIONNAME = 97,
    kGET_FS_PEDSETTING = 98,
    kGET_FS_TRAFFICSETTING = 99,
    kGET_FS_SECURITYSETTING = 100,
    kGET_FS_UNLOCKSECURITYSETTING = 101,
    kGET_PP_NUMSKATER = 102,
    kGET_PP_SKATERNAME = 103,
    kGET_PP_GAMENAME = 104,
    kGET_PP_LOCATIONNAME = 105,
    kENABLE_CACASSETINFO = 106,
    kENABLE_DEBUG_DRAWING = 107,
    kADD_DEBUG_LINE = 108,
    kCLEAR_DEBUG_LINES = 109,
    kADD_DEBUG_TEXT = 110,
    kCLEAR_DEBUG_TEXTS = 111,
    kSHOW_SOME_RAILS = 112,
    kGET_NUM_RAILS = 113,
    kGET_RAIL_FROM_INDEX = 114,
    kGET_NUM_RAILS_LOCAL = 115,
    kGET_SURFACE_NORMAL = 116,
    kGET_SURFACE_NORMAL_LOCAL = 117,
    kGET_SURFACE_DETECTION = 118,
    kGET_SURFACE_DETECTION_LOCAL = 119,
    kGET_NUM_ENTITIES = 120,
    kGET_ENTITY_FROM_INDEX = 121,
    kGET_NUM_HOLES = 122,
    kGET_GEOMETRYHOLE_FROM_INDEX = 123,
};

/// Runs the Juice requests: sends each one to the simulation, presentation or front-end thread (Send*Message,
/// numbered by mMsgId) and waits for the cMsgJuiceReply carrying the string, integer, float or matrix
/// result; the Get*/Set*/Is* members are the per-request handlers on the game threads.
class SkateJuiceMessaging
{
    static const unsigned int MAX_RETURN_WAIT_DURATION = 5000;
    char mReturnString[255];
    int mReturnInteger;
    float mReturnFloat;
    rw::math::vpu::Matrix44Affine mReplyMsgMatrix;
    eJuiceMessageType mExpectedMessageType;
    static const unsigned int UINT_MAX_LESS_ONE = UINT_MAX - 1;
    unsigned int mMsgId;
    Hermes::SmartHandle mJuiceReplyHandle;
    Sk8::JuiceThreadBroadcaster mBroadcaster;
    EA::Thread::RWMutex mDynamicMutex;
    bool mMessageReplyReceived;

    // The script commands that send requests themselves (JuiceGameScripting::EnableFPSEvents calls
    // SendSimMessage and SendPresMessage; the binary has no public wrapper for them).
    friend class Juice::Scripting::JuiceGameScripting;

public:
    SkateJuiceMessaging();

    ~SkateJuiceMessaging();

    // 0x82A93DF8
    Sk8::JuiceThreadBroadcaster &GetBroadcaster() const
    {
        // A const member handing out the broadcaster for sending (the symbol has a non-const reference).
        return const_cast<Sk8::JuiceThreadBroadcaster &>(mBroadcaster);
    }

    const char *GetStringMessage(eJuiceMessageType messageType, const rw::math::vpu::Matrix44Affine &matrix);

    const int GetIntegerMessage(eJuiceMessageType messageType, const rw::math::vpu::Matrix44Affine &matrix);

    const float GetFloatMessage(eJuiceMessageType messageType, const rw::math::vpu::Matrix44Affine &matrix);

    void GetPlayerID(unsigned int msgId);

    void GetLocalPlayerLocation(unsigned int msgId);

    void SetLocalPlayerLocation(float posX, float posY, float posZ);

    void GetLocationName(unsigned int msgId);

    void GetWorldName(unsigned int msgId);

    void GetGameMode(unsigned int msgId);

    void GetPlayerType(unsigned int msgId);

    void GetCharacterModel(unsigned int msgId);

    void GetPhysicsState(unsigned int msgId);

    void GetSkaterSpeed(unsigned int msgId);

    void GetChallengeName(unsigned int msgId);

    void PauseGameplay(unsigned int msgId);

    void GetTrickName(unsigned int msgId);

    void UnPauseGameplay(unsigned int msgId);

    void IsRidingSwitch(unsigned int msgId);

    void GetSkateboardNoseDirection(unsigned int msgId);

    void GetHeadDirection(unsigned int msgId);

    const int GetSpawnNPC(char *npcName);

    void SetSpawnNPC(unsigned int msgId, JuiceString npcName);

    const char *GetPedestrianLocation(int pedId);

    void SetPedestrianLocation(unsigned int msgId, int pedId);

    const int GetPedestrianCull(int pedId);

    void SetPedestrianCull(unsigned int msgId, int pedId);

    void LoadAIPath(int pathID);

    void UnloadAIPath(unsigned int msgId);

    void SetAiPathFollow(unsigned int msgId, JuiceString pathName);

    void SetAiPathUnFollow(unsigned int msgId);

    void InstantWin(unsigned int msgId);

    void GetChallengeScore(unsigned int msgId);

    void SetChallengeScore(unsigned int msgId, int score);

    void SetChallengeScoreData(int score);

    void SetLoadProSkaterData(int assetID);

    void LoadProSkaterData(unsigned int msgId, int assetID);

    void SetFreeProSkaterData(int assetID);

    void FreeProSkaterData(unsigned int msgId, int assetID);

    void SetUseProgressionData(int enabled);

    void SetUseProgression(unsigned int msgId, int enabled);

    void SetRenderDebugInfoData(int enabled);

    void SetRenderDebugInfo(unsigned int msgId, int enabled);

    void EnableChallengeCheat(unsigned int msgId);

    void DisableChallengeCheat(unsigned int msgId);

    void ShowSomeRails(unsigned int msgId, float radius);

    int ReturnNumRailsLocal(eJuiceMessageType messageType, float radius);

    void GetNumRailsLocal(unsigned int msgId, float radius);

    const char *ReturnRailFromIndex(eJuiceMessageType messageType, int index);

    void GetRailFromIndex(unsigned int msgId, int index);

    void GetNumRails(unsigned int msgId, rw::math::vpu::Vector3 coord, float radius);

    int ReturnNumRails(eJuiceMessageType messageType, rw::math::vpu::Vector3 coord, float radius);

    void GetSurfaceNormalLocal(unsigned int msgId, rw::math::vpu::Vector3 coord);

    const char *ReturnSurfaceNormalLocal(eJuiceMessageType messageType, rw::math::vpu::Vector3 coord);

    void GetSurfaceNormal(unsigned int msgId, rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 coord);

    const char *ReturnSurfaceNormal(eJuiceMessageType messageType, rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 coord);

    void GetSurfaceDetection(unsigned int msgId, rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 coord);

    const int ReturnSurfaceDetection(eJuiceMessageType messageType, rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 coord);

    void GetSurfaceDetectionLocal(unsigned int msgId, rw::math::vpu::Vector3 coord, float height);

    const int ReturnSurfaceDetectionLocal(eJuiceMessageType messageType, rw::math::vpu::Vector3 coord, float height);

    void GetNumEntities(unsigned int msgId, rw::math::vpu::Vector3 coord, float radius, int entityType);

    const int ReturnNumEntities(eJuiceMessageType messageType, rw::math::vpu::Vector3 coord, float radius, int entityType);

    void GetEntityFromIndex(unsigned int msgId, int index);

    const char *ReturnEntityFromIndex(eJuiceMessageType messageType, int index);

    void GetNumHoles(unsigned int msgId, rw::math::vpu::Vector3 coord, float radius, float increment, float length);

    const int ReturnNumHoles(eJuiceMessageType messageType, rw::math::vpu::Vector3 coord, float radius, float increment, float length);

    void GetGeometryHoleFromIndex(unsigned int msgId, int index);

    const char *ReturnGeometryHoleFromIndex(eJuiceMessageType messageType, int index);

    void SetEnableDebugDrawing(eJuiceMessageType messageType, int enable);

    void AddDebugLine(eJuiceMessageType messageType, rw::math::vpu::Vector3 headPos, rw::math::vpu::Vector3 tailPos, int fill);

    void ClearDebugLines(eJuiceMessageType messageType);

    void AddDebugText(eJuiceMessageType messageType, int x, int y, char *text, int fill);

    void ClearDebugTexts(eJuiceMessageType messageType);

    void GetCameraPosition(unsigned int msgId);

    void SetCameraPosition(rw::math::vpu::Matrix44Affine matrixValue);

    void EnableFreeCamera(unsigned int msgId);

    void DisableFreeCamera(unsigned int msgId);

    void SetCameraOnSkater(float offset);

    void GetHipPosition(unsigned int msgId);

    const int SetCameraOnPedData(rw::math::vpu::Vector3 pedPos);

    void SetCameraOnPed(unsigned int msgId, rw::math::vpu::Vector3 pedPos);

    void SetDebugCameraInfoData(int enabled);

    void SetDebugCameraInfo(unsigned int msgId, int enabled);

    void GetScreenName(unsigned int msgId);

    void IsInBackend(unsigned int msgId);

    void GetCursorPostion(unsigned int msgId);

    void GetSelectedMenuName(unsigned int msgId);

    void GetSFXVolume(unsigned int msgId);

    void GetDialougeVolume(unsigned int msgId);

    void GetMusicVolume(unsigned int msgId);

    void GetScreenBrightness(unsigned int msgId);

    void GetHudOption(unsigned int msgId);

    void GetSubtitleOption(unsigned int msgId);

    void GetMiniMapOption(unsigned int msgId);

    void GetAutoSaveOption(unsigned int msgId);

    void GetUnitsOption(unsigned int msgId);

    void GetSilentSignIn(unsigned int msgId);

    void SetProfileCash(int cashAmount);

    void SetTrickBonus(int bonusAmount);

    void SetTrickToPerform(char *trickName);

    void SetTrickHeight(float height);

    void GetSkaterName(unsigned int msgId);

    void IsFreeSkating(unsigned int msgId);

    void IsPopUpDisplaying(unsigned int msgId);

    void EnableTrickBonus(unsigned int msgId);

    void DisableTrickBonus(unsigned int msgId);

    void EnableTPose(unsigned int msgId);

    void DisableTPose(unsigned int msgId);

    void EnableHUDPopUp(unsigned int msgId);

    void DisableHUDPopUp(unsigned int msgId);

    void SetLanguageID(int languageID);

    void GetLanguage(unsigned int msgId);

    void GetDistrictName(unsigned int msgId);

    void IsMessengerOpen(unsigned int msgId);

    void IsUserOnline(unsigned int msgId);

    void GetAudioMode(unsigned int msgId);

    void GetNumMessages(unsigned int msgId);

    void GetRumble(unsigned int msgId);

    void GetOnlineGameType(unsigned int msgId);

    void SetCaCSlotPart(int partSlot);

    void GetNumCaCPartsForSlot(unsigned int msgId, int partSlot);

    void SetCaCAssetToLoad(int partSlot);

    void LoadCaCAsset(unsigned int msgId, int partSlot);

    void GetCaCAssetInfo(unsigned int msgId);

    void SetCaCMorphZone(int zone);

    void GetCaCMorphZoneValue(unsigned int msgId, int zone);

    void SetModelID(char *modelID);

    void SetMaterialID(char *materialID);

    void SetCaCAssetIDIndex(int partSlot, int index);

    void GetCaCAssetID(unsigned int msgId, int partSlot, int index);

    void GetSlotFromAssetID(unsigned int msgId);

    void GetSelectedPartID(unsigned int msgId);

    void GetSelectedCACMenu(unsigned int msgId);

    void GetSelectedCACSubMenu(unsigned int msgId);

    void EnableUnlockAll(unsigned int msgId);

    void GetSelectedBrand(unsigned int msgId);

    void GetPopupIndex(int index);

    void OpenPopup(unsigned int msgId, int index);

    void SetFreeSkateSkaterName(unsigned int msgId);

    void SetFreeSkateLocationName(unsigned int msgId);

    void SetFreeSkatePedestrianSetting(unsigned int msgId);

    void SetFreeSkateTrafficSetting(unsigned int msgId);

    void SetFreeSkateSecuritySetting(unsigned int msgId);

    void UnlockFreeSkateSecuritySetting(unsigned int msgId);

    void SetPartyPlayPlayerCount(unsigned int msgId);

    void SetPartyPlaySkaterName(unsigned int msgId);

    void SetPartyPlayGameName(unsigned int msgId);

    void SetPartyPlayLocationName(unsigned int msgId);

    void EnableCaCAssetInfo(unsigned int msgId);

    void SetEnableFpsEvents(unsigned int msgID, eJuiceMessageType messageType, int enable, JuiceString description);

    int JuiceSetAiPathFollow(const char *pathName);

    void JuiceSetAiPathUnFollow();

protected:
    const eJuiceMessageType GetExpectedMsgType();

    const unsigned int GetExpectedMsgId();

    void SetExpectedMsgType(eJuiceMessageType messageType);

    void SetExpectedMsgId(unsigned int msgId);

    void SetIsMsgReplyReceived(bool isReplyReceived);

    void SetStringReturnValue(const char *pString);

    void SetIntegerReturnValue(const int intValue);

    void SetFloatReturnValue(const float floatValue);

    void SetMatrixReturnValue(const rw::math::vpu::Matrix44Affine matrix);

private:
    void ReceiveJuiceReplyMsg(const cMsgJuiceReply &msg);

    bool IsReturnMessageSet(eJuiceMessageType messageType);

    void SendSimMessage(eJuiceMessageType messageType, const rw::math::vpu::Matrix44Affine &matrix, const char *stringValue, const int intValue);

    void SendPresMessage(eJuiceMessageType messageType, const rw::math::vpu::Matrix44Affine &matrix, const char *stringValue, const int intValue);

    void SendFEMessage(eJuiceMessageType messageType, const rw::math::vpu::Matrix44Affine &matrix, const char *stringValue, const int intValue);

    bool IsActorValid();

    void GetNumRailsHelper(unsigned int msgId, rw::math::vpu::Vector3 coord, float radius, eJuiceMessageType messageType);

    void SurfaceDetectionHelper(unsigned int msgId, rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 coord, eJuiceMessageType messageType, bool returnLocation);
};

} // namespace JuiceMessaging
} // namespace Juice

#endif // JUICE_SKATEJUICEMESSAGING_H
