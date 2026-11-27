// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::CommonBackEnd: the back end's shared game settings and the player character selection.

#ifndef BE_BE_COMMON_H
#define BE_BE_COMMON_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>
#include "EASTL/string.h"
#include "EASTL/vector.h"
#include "recipes/characterschema.h"
#include "util/synclog.h"

namespace Schema {

class CharacterRecipeLoader;

} // namespace Schema

namespace Sk8 {
namespace BE {

/// State every back-end state shares, all of it static: the GameInfo of the game being set up or
/// played (mode, quality, challenge, world, location, recording, replay, network and traffic,
/// pedestrian and security settings), the player character to load (a marquee skater or a
/// character/CAC file) with its recipe loader, the camera set, and the ghost and world streaming
/// switches.
class CommonBackEnd
{
    class StateManagerBackEnd;
public:
    /// What kind of game is played.
    enum GameMode
    {
        GM_NoProfileFreeSkate = 0,
        GM_SinglePlayer = 1,
        GM_PartyPlay = 2,
        GM_ProfileFreeSkate = 3,
        GM_OnlineFreeSkate = 4,
        GM_OnlineChallenge = 5,
        GM_Tutorial = 6,
        GM_TotalModes = 7,
    };

    /// Quality level of the game (GameInfo::gameQuality).
    enum GameQuality
    {
        GQ_High = 0,
        GQ_Med = 1,
        GQ_Low = 2,
    };

    /// Settings of the game being set up or played (424 bytes).
    struct GameInfo
    {
        CommonBackEnd::GameMode gameMode;
        CommonBackEnd::GameQuality gameQuality;
        unsigned __int64 challengeKey;
        Sk8::SyncLog::SyncLevel syncLevel;
        char worldFile[128];
        char locationName[128];
        char recordedGameFile[128];
        bool playbackGame;
        bool isNetworkGame;
        bool isReplayGame;
        bool isOnlineRace;
        bool isReplayEnabled;
        float trafficSetting;
        float pedestrianSetting;
        bool securitySetting;

        // 0x8390F6A0
        GameInfo()
        : gameMode(GM_SinglePlayer),
              gameQuality(GQ_High)
        {
            challengeKey = 0xFFFFFFFFFFFFFFFFull;      // no challenge (invalid attribute collection key)
            syncLevel = SyncLog::SL_None;
            playbackGame = false;
            isNetworkGame = false;
            isReplayGame = false;
            isOnlineRace = false;
            isReplayEnabled = true;
            trafficSetting = 0.5f;
            pedestrianSetting = 0.5f;
            securitySetting = true;
            worldFile[0] = 0;
            locationName[0] = 0;
            recordedGameFile[0] = 0;
        }
    };

    /// The player character selection (388 bytes): character file, CAC file, camera set and
    /// marquee character ID.
    struct CommonData
    {
        char mCharacterFile[128];
        char mCACFile[128];
        char mCameraSet[128];
        Schema::eMarqueeRecipe mCharacterID;
    };

    static const eastl::basic_string<char,eastl::allocator> kDefaultCACMasterRecipe;
protected:
    static const int kMaxCharacterFileNameLength = 128;
    static const int kMaxCameraSetNameLength = 128;
    static CommonBackEnd::CommonData sData;
    static CommonBackEnd::GameInfo sGameInfo;
    static bool sGhostSystemEnabled;
    static bool sWorldStreamingEnabled;
    static bool sWaitingForPlayersToLoad;
    static Schema::CharacterRecipeLoader *mCharacterLoader;
    static bool mLoadAfterUnload;
    static unsigned int sCharacterNameMod;
    static bool sEnterMarqueePreviewMode;
    static eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> sCharacterList;
    static Schema::CharacterSchema::Category sCharacterCategory;

public:
    CommonBackEnd();

    ~CommonBackEnd();

    // 0x82A93F00
    const char *GetCharacterFile()
    {
        return CommonBackEnd::sData.mCharacterFile;
    }

    // 0x838E81C0
    const char *GetCACFile()
    {
        return CommonBackEnd::sData.mCACFile;
    }

    // 0x82BE9038
    void SetWorldFile(const char *fn)
    {
        strcpy(CommonBackEnd::sGameInfo.worldFile, fn);
    }

    // 0x82BE9070
    void SetRecordedGameFile(const char *fn)
    {
        strcpy(CommonBackEnd::sGameInfo.recordedGameFile, fn);
    }

    // 0x82BE90A8
    void SetLocationName(const char *fn)
    {
        strcpy(CommonBackEnd::sGameInfo.locationName, fn);
    }

    void SetCharacterFile(const char *fn);

    // 0x838E5E00
    void SetCACFile(const char *fn)
    {
        strncpy(CommonBackEnd::sData.mCACFile, fn, kMaxCharacterFileNameLength - 1);
        CommonBackEnd::sData.mCACFile[kMaxCharacterFileNameLength - 1] = 0;
    }

    void SetCharacter(Schema::eMarqueeRecipe characterID);

    Schema::eMarqueeRecipe GetCharacter() const;

    // 0x82BE90E0
    void SetCameraSet(const char *fn)
    {
        strcpy(CommonBackEnd::sData.mCameraSet, fn);
    }

    void SetGameInfo(const CommonBackEnd::GameInfo &);

    // 0x82BE9118
    void SetGameMode(const CommonBackEnd::GameMode mode)
    {
        CommonBackEnd::sGameInfo.gameMode = mode;
    }

    // 0x82C1AAD8
    void SetGameQuality(const CommonBackEnd::GameQuality quality)
    {
        CommonBackEnd::sGameInfo.gameQuality = quality;
    }

    // 0x82BE9128
    void SetChallengeKey(const unsigned __int64 &key)
    {
        CommonBackEnd::sGameInfo.challengeKey = key;
    }

    // 0x82BE9148
    void SetGhostSystemEnabled(bool enabled)
    {
        CommonBackEnd::sGhostSystemEnabled = enabled;
    }

    // 0x82C1AAF0
    void SetWorldStreamingEnabled(bool enabled)
    {
        CommonBackEnd::sWorldStreamingEnabled = enabled;
    }

    // 0x82C1AB00
    void SetIsNetworkGame(bool networkGame)
    {
        CommonBackEnd::sGameInfo.isNetworkGame = networkGame;
    }

    // 0x82C1AB18
    void SetIsReplayGame(bool replayGame)
    {
        CommonBackEnd::sGameInfo.isReplayGame = replayGame;
    }

    // 0x82C1AB30
    void SetIsOnlineRace(bool onlineRace)
    {
        CommonBackEnd::sGameInfo.isOnlineRace = onlineRace;
    }

    // 0x82C1AB48
    void SetIsReplayEnabled(bool replayEnabled)
    {
        CommonBackEnd::sGameInfo.isReplayEnabled = replayEnabled;
    }

    // 0x82BE9158
    void SetPlayRecordedGame(bool playbackGame)
    {
        CommonBackEnd::sGameInfo.playbackGame = playbackGame;
    }

    // 0x838EE2D0
    void SetTrafficSetting(float setting)
    {
        CommonBackEnd::sGameInfo.trafficSetting = setting;
    }

    // 0x838EE2F0
    void SetPedestrianSetting(float setting)
    {
        CommonBackEnd::sGameInfo.pedestrianSetting = setting;
    }

    // 0x838EE310
    void SetSecuritySetting(bool setting)
    {
        CommonBackEnd::sGameInfo.securitySetting = setting;
    }

    // 0x82AC8938
    float GetDefaultTrafficSetting()
    {
        return 0.5f;
    }

    // 0x82AC8948
    float GetDefaultPedestrianSetting()
    {
        return 0.5f;
    }

    // 0x82AC8958
    float GetTrafficSetting()
    {
        return CommonBackEnd::sGameInfo.trafficSetting;
    }

    // 0x82AC8970
    float GetPedestrianSetting()
    {
        return CommonBackEnd::sGameInfo.pedestrianSetting;
    }

    // 0x829B1AD0
    bool GetSecuritySetting()
    {
        return CommonBackEnd::sGameInfo.securitySetting;
    }

    void SetInitialLocation();

    bool IsCharacterLoaded() const;

    bool IsCharacterLoading() const;

    void LoadCharacter();

    void ReplaceSkater(Schema::CharacterRecipeLoader *);

    void UnloadCharacter();

    void ApplyAttributes(int PlayerID);

    // 0x82BE9170
    void SetEnterMarqueePreviewMode(bool enabled)
    {
        CommonBackEnd::sEnterMarqueePreviewMode = enabled;
    }

    void SetMarqueeList(eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> &);

    // 0x82BE9180
    void SetCharacterCategory(Schema::CharacterSchema::Category characterCategory)
    {
        CommonBackEnd::sCharacterCategory = characterCategory;
    }

protected:
    void FixupCharacterFileName();

    static void DoLoad();

    static void CharacterUnloadNotification();
};

} // namespace BE
} // namespace Sk8

#endif // BE_BE_COMMON_H
