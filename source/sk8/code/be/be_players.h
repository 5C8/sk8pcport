// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::PlayersBackEnd: the back end's table of the players in a game (humans and AI).

#ifndef BE_BE_PLAYERS_H
#define BE_BE_PLAYERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be.h"
#include "be_online.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xvector.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xless.h"
#include "assman/assetid.h"
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "scaffold/util/StringPool.h"
#include "pegasus/raindata.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/containers/xstring.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"
#include "be/cac/be_cac.h"
#line 16

/// Default physics settings of a player (PlayersData::mPhysicsSettings).
const float kTruckTightnessDefault = 0.3f;
const float kWheelStiffnessDefault = 0.7f;

namespace Sk8 {
namespace BE {

/// One player slot of PlayersBackEnd: who plays it (type, controller, peer), the profile it
/// plays with (name, stance, style, gestures, hat, physics settings) and its standing in the
/// current challenge (rank, split time, score, points, order, finished).
struct PlayersData
{
    int mPlayerIndex;
    int mControllerIndex;
    PlayerType mPlayerType;
    int mRank;
    char mName[32];
    char mLongName[32];
    float mSplitTime;
    int mScore;
    int mPoints;
    int mOrder;
    bool mFinished;
    bool mIsDisconnected;
    int mProgressionPoints;
    bool mManualsAreConnectors;
    bool mResetSequence;
    bool mResetScoring;
    bool mIsRegularStance;
    eCACCharacterStyle mCharacterStyle;
    eCACCharacterGestures mCharacterGestures;
    __int64 mPeerID;
    float mPhysicsSettings[2];
    Schema::eHatType mHatType;

    // 0x838E6078
    PlayersData()
    {
        Reset();
    }

    // 0x838E60A8
    /// Empties the slot (mPlayerIndex and mLongName are left as they are).
    void Reset()
    {
        mControllerIndex = 0;
        mPlayerType = PT_None;
        mRank = 0;
        mSplitTime = 0.0f;
        mScore = 0;
        mPoints = 0;
        mProgressionPoints = 0;
        mOrder = 0;
        mFinished = false;
        mIsDisconnected = false;
        mName[0] = '\0';
        mPeerID = -1;
        mManualsAreConnectors = true;
        mResetSequence = false;
        mResetScoring = false;
        mHatType = Schema::eHatType_None;
        mIsRegularStance = false;
        mCharacterStyle = eCACCharacterStyle_Normal;
        mCharacterGestures = eCACCharacterGestures_Cool;
        mPhysicsSettings[ePhysicsSetting_TruckTightness] = kTruckTightnessDefault;
        mPhysicsSettings[ePhysicsSetting_WheelStiffness] = kWheelStiffnessDefault;
    }
};

/// Back-end module (BE_MODULE_PLAYERS) holding the PLAYER_COUNT player slots: creates and
/// removes players, keeps their ranks and challenge results, and maps online peer IDs to
/// player indices.
class PlayersBackEnd : public IBackEndModule
{
    PlayersData mPlayers[7];
    int mPlayerRankMap[7];
    Schema::eMarqueeRecipe mPlayerRecipe[7];
    int mTotalNumberOfPlayers;
    int mTotalNumberOfHumans;

public:
    PlayersBackEnd();

    virtual ~PlayersBackEnd();

    // 0x838E61C8
    virtual void Init()
    {
    }

    // 0x838E61D0
    virtual void Purge()
    {
    }

    void ResetPlayers();

    void PreparePlayersForChallenge();

    void CreatePlayer(int index, PlayerType playertype, __int64 peerId);

    void RemovePlayer(int index);

    int GetNumPlayers() const;

    int GetNumHumanPlayers() const;

    void ConvertAiPlayerType(int index, PlayerType newPlayerType);

    PlayerType GetPlayerType(int index) const;

    __int64 GetPlayerPeerID(int index) const;

    const char *GetPlayerName(int index) const;

    const char *GetPlayerLongName(int index) const;

    const PlayersData *GetPlayerData(int index) const;

    void SetPlayerControllerIndex(int index, int controllerindex);

    int GetPlayerControllerIndex(int index);

    void SetPlayerCharacter(int index, Schema::eMarqueeRecipe recipe);

    Schema::eMarqueeRecipe GetPlayerCharacter(int index);

    void SetPlayerRank(int index, int rank);

    int GetPlayerRank(int index) const;

    int GetPlayerIndexByRank(int rank) const;

    void SetPlayerSplitTime(int index, float time);

    float GetPlayerSplitTime(int index) const;

    void SetPlayerScore(int index, int score);

    int GetPlayerScore(int index) const;

    void SetPlayerPoints(int index, int points);

    int GetPlayerPoints(int index) const;

    void SetPlayerProgressionPoints(__int64 peerID, int points);

    int GetPlayerProgressionPoints(int index) const;

    void SetPlayerOrder(int index, int order);

    int GetPlayerOrder(int index) const;

    void SetPlayerIsFinished(int index, bool finished);

    bool GetPlayerIsFinished(int index) const;

    void SetPlayerIsDisconnected(int index, bool disconnected);

    bool GetPlayerIsDisconnected(int index) const;

    xcore::tRGBA GetPlayerColour(__int64 userId) const;

    xcore::tRGBA GetPlayerColour(int index) const;

    void SetManualsAreConnectors(int index, bool manualsAreConnectors);

    bool GetManualsAreConnectors(int index);

    void SetResetSequence(int index, bool resetSequence);

    bool GetResetSequence(int index);

    bool PopResetSequence(int index);

    void SetResetScoring(int index, bool resetScoring);

    bool GetResetScoring(int index);

    bool PopResetScoring(int index);

    int GetPlayerIndexByPeerID(__int64 peerID) const;

    int GetActivePlayerIndexByPeerID(__int64 peerID) const;

    void UpdatePlayerName(int index);

    void UpdatePlayerPeerID(int index, __int64 peerId);

    float GetPhysicsSetting(int index, ePhysicsSettings physicsSetting) const;

    void SetPhysicsSetting(int index, ePhysicsSettings physicsSetting, float value);

    Schema::eHatType GetHatType(int index) const;

    void SetHatType(int index, Schema::eHatType hattype);

    bool IsPlayerStanceRegular(int index) const;

    void SetPlayerStance(int index, bool isRegular);

    eCACCharacterStyle GetPlayerStyle(int index) const;

    void SetPlayerStyle(int index, eCACCharacterStyle style);

    eCACCharacterGestures GetPlayerGestures(int index) const;

    void SetPlayerGestures(int index, eCACCharacterGestures gestures);

private:
    void ResetPlayer(int index);
};

// 0x827EE708
/// \return  Whether playerType is one of the AI player types (ambient, challenge, test).
inline bool IsAnAiPlayerType(PlayerType playerType)
{
    return playerType >= PT_AI_Ambient && playerType <= PT_AI_Test;
}

} // namespace BE
} // namespace Sk8

#endif // BE_BE_PLAYERS_H
