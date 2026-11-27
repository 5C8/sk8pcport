// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Game back-end module: the current game's settings (from CommonBackEnd), session marker and state.

#ifndef BE_BE_GAME_H
#define BE_BE_GAME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be.h"
#include "be_common.h"
#include "recipes/characterschema.h"
#include "rw/math/vpu/detail/matrix44_type_inline.h"

namespace Sk8 {
namespace BE {

/// Back-end module of the running game (BE_MODULE_GAME): reads the game settings CommonBackEnd
/// keeps (world, location, mode, replay and network flags), holds the dropped session marker
/// and the game state (in game, NIS or movie playing, loading).
class GameBackEnd : public CommonBackEnd, public IBackEndModule
{
public:
    /// What the game is doing.
    enum eGameState
    {
        eGameState_In_Game = 0,
        eGameState_NIS_Playing = 1,
        eGameState_Movie_Playing = 2,
        eGameState_Loading = 3,
    };

private:
    bool mSessionMarkerDropped;
    rw::math::vpu::Matrix44 mSessionMarker;
    GameBackEnd::eGameState mGameState;

public:
    // 0x838E4940
    GameBackEnd() : IBackEndModule(BE_MODULE_GAME)
    {
        // Assigned in the body: the binary stores both after mSessionMarker is constructed.
        mGameState = eGameState_Loading;
        mSessionMarkerDropped = false;
    }

    // 0x838E4A08
    virtual ~GameBackEnd()
    {
    }

    // 0x838E49B0
    virtual void Init()
    {
    }

    // 0x838E49B8
    virtual void Purge()
    {
    }

    // 0x82A93F10
    const char *GetWorldFile()
    {
        return CommonBackEnd::sGameInfo.worldFile;
    }

    // 0x82BE94C8
    const char *GetRecordedGameFile()
    {
        return CommonBackEnd::sGameInfo.recordedGameFile;
    }

    // 0x82A93F28
    const char *GetLocationName()
    {
        return CommonBackEnd::sGameInfo.locationName;
    }

    // 0x82963EE8
    const char *GetCameraSet()
    {
        return CommonBackEnd::sData.mCameraSet;
    }

    // 0x827EE7B8
    CommonBackEnd::GameMode GetGameMode()
    {
        return CommonBackEnd::sGameInfo.gameMode;
    }

    // 0x82FC21D0
    CommonBackEnd::GameQuality GetGameQuality()
    {
        return CommonBackEnd::sGameInfo.gameQuality;
    }

    // 0x829B1AE8
    CommonBackEnd::GameInfo &GetGameInfo()
    {
        return CommonBackEnd::sGameInfo;
    }

    // 0x82A5F128
    unsigned __int64 GetChallengeKey()
    {
        return CommonBackEnd::sGameInfo.challengeKey;
    }

    // 0x8283E988
    bool GetGhostSystemEnabled()
    {
        return CommonBackEnd::sGhostSystemEnabled;
    }

    // 0x829B1AF8
    bool GetWorldStreamingEnabled()
    {
        return CommonBackEnd::sWorldStreamingEnabled;
    }

    // 0x8283E998
    bool GetIsNetworkGame() const
    {
        return CommonBackEnd::sGameInfo.isNetworkGame;
    }

    // 0x829B1B08
    bool GetIsReplayGame() const
    {
        return CommonBackEnd::sGameInfo.isReplayGame;
    }

    // 0x82964000
    bool GetIsReplayEnabled() const
    {
        return CommonBackEnd::sGameInfo.isReplayEnabled;
    }

    // 0x82A3BF18
    bool GetPlayRecordedGame() const
    {
        return CommonBackEnd::sGameInfo.playbackGame;
    }

    // 0x82BE94E0
    bool GetEnterMarqueePreviewMode()
    {
        return CommonBackEnd::sEnterMarqueePreviewMode;
    }

    // 0x82DF0098
    Schema::CharacterSchema::Category GetCharacterCategory()
    {
        return CommonBackEnd::sCharacterCategory;
    }

    eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> *GetMarqueeList();

    // 0x83836310
    void SetSessionMarkerState(bool isDropped)
    {
        mSessionMarkerDropped = isDropped;
    }

    // 0x83836328
    bool GetSessionMarkerState()
    {
        return mSessionMarkerDropped;
    }

    bool IsSafeForSessionMarker();

    void SetSessionMarker(rw::math::vpu::Matrix44);

    rw::math::vpu::Matrix44 GetSessionMarker();

    // 0x82C1CF18
    void SetGameState(GameBackEnd::eGameState state)
    {
        mGameState = state;
    }

    // 0x83836D90
    GameBackEnd::eGameState GetGameState() const
    {
        return mGameState;
    }
};

} // namespace BE
} // namespace Sk8

#endif // BE_BE_GAME_H
