// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BE::PlayersBackEnd: the players of the game (type, peer, names, rank, scores, settings).
#include "be_players.h"
#include "be_game.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_partyplay.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "Localizer/localizer.hpp"
#include "net/NetUtil.h"
namespace Sk8 {
namespace BE {
// 0x8385EFA8
PlayersBackEnd::PlayersBackEnd() : IBackEndModule(BE_MODULE_PLAYERS)
{
    ResetPlayers();
}

// 0x8385F010
PlayersBackEnd::~PlayersBackEnd()
{
}

// 0x8385F048
void PlayersBackEnd::SetPlayerRank(int index, int rank)
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    XCORE_ASSERT(rank >= 1 && rank <= Sk8::PLAYER_COUNT);
    mPlayers[index].mRank = rank;
    mPlayerRankMap[rank - 1] = index;
}


// 0x8385F110
int PlayersBackEnd::GetPlayerRank(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mPlayers[index].mRank;
}

// 0x8385F180
void PlayersBackEnd::SetPlayerOrder(int index, int order)
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    XCORE_ASSERT(order >= 1 && order <= Sk8::PLAYER_COUNT);
    mPlayers[index].mOrder = order;
}


// 0x8385F230
int PlayersBackEnd::GetPlayerOrder(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    return mPlayers[index].mOrder;
}

// 0x8385F2A0
int PlayersBackEnd::GetPlayerIndexByRank(int rank) const
{
    XCORE_ASSERT(rank >= 1 && rank <= Sk8::PLAYER_COUNT);
    return mPlayerRankMap[rank - 1];
}

// 0x8385F310
const char *PlayersBackEnd::GetPlayerName(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    return mPlayers[index].mName;
}


// 0x8385F380
const char *PlayersBackEnd::GetPlayerLongName(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    return mPlayers[index].mLongName;
}

// 0x8385F3F0
/// Names a player: online humans by gamer tag, party play humans by skater and "player n", the
/// local human by profile, AI skaters by character (or "AI Player n").
void PlayersBackEnd::UpdatePlayerName(int index)
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);

    if (mPlayers[index].mPlayerType == PT_Human)
    {
        if (gameBackEnd->GetIsNetworkGame())
        {
            if (mPlayers[index].mPeerID != -1)
            {
                rw::core::stdc::Snprintf(mPlayers[index].mName, sizeof(mPlayers[index].mName), "%s", Net::GetPeerName(mPlayers[index].mPeerID));
                rw::core::stdc::Snprintf(mPlayers[index].mLongName, sizeof(mPlayers[index].mLongName), "%s", Net::GetPeerName(mPlayers[index].mPeerID));
            }
            else
            {
                // The format has no conversion: the peer name argument is ignored.
                rw::core::stdc::Snprintf(mPlayers[index].mName, sizeof(mPlayers[index].mName), "Unknown Human", Net::GetPeerName(mPlayers[index].mPeerID));
                rw::core::stdc::Snprintf(mPlayers[index].mLongName, sizeof(mPlayers[index].mLongName), "Unknown Human", Net::GetPeerName(mPlayers[index].mPeerID));
            }

            // A store of the peer id onto itself, as in the binary.
            mPlayers[index].mPeerID = mPlayers[index].mPeerID;
        }
        else if (gameBackEnd->GetGameMode() == CommonBackEnd::GM_PartyPlay)
        {
            // Party play: the short name is the skater's, the long one "player n" with it.
            char characterName[20];
            char hashBuf[16];
            char nameBuf[32];
            const BackEndState_PartyPlay *be_pp = (const BackEndState_PartyPlay *)SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_PartyPlay);
            unsigned int locId = EA::Localizer::LocalizerManager::StringHash(be_pp->GetSkaterNameFromPlayerIndex(index));
            EA::Localizer::LocalizerManager::FormatString(characterName, locId);
            rw::core::stdc::Snprintf(hashBuf, sizeof(hashBuf), "ID_MP_PLAYER%d", index + 1);
            locId = EA::Localizer::LocalizerManager::StringHash(hashBuf);

            // The formatted strings start with a marker character, skipped here.
            EA::Localizer::LocalizerManager::FormatString(nameBuf, locId, characterName + 1);
            rw::core::stdc::Snprintf(mPlayers[index].mName, sizeof(mPlayers[index].mName), "%s", characterName + 1);
            rw::core::stdc::Snprintf(mPlayers[index].mLongName, sizeof(mPlayers[index].mLongName), "%s", nameBuf + 1);
        }
        else
        {
            ProfileBackEnd *profileBackEnd = (ProfileBackEnd *)BackEndManager::GetInterface(BE_MODULE_PROFILE);
            rw::core::stdc::Snprintf(mPlayers[index].mName, sizeof(mPlayers[index].mName), "%s", profileBackEnd->GetProfileName());
            rw::core::stdc::Snprintf(mPlayers[index].mLongName, sizeof(mPlayers[index].mLongName), "%s", profileBackEnd->GetProfileName());
            mPlayers[index].mPeerID = -1;
        }
    }
    else if (IsAnAiPlayerType(mPlayers[index].mPlayerType))
    {
        Challenge::ChallengeAIManager &aiManager = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetAIManager();
        if (aiManager.CheckGenericPlayerName(index))
        {
            // Both into the short name, as in the binary.
            rw::core::stdc::Snprintf(mPlayers[index].mName, sizeof(mPlayers[index].mName), "AI Player %d", index);
            rw::core::stdc::Snprintf(mPlayers[index].mName, sizeof(mPlayers[index].mName), "AI Player %d", index);
        }
        else
        {
            // The localized character names are formats (skipping their marker character).
            char title[32];
            unsigned int hash = EA::Localizer::LocalizerManager::StringHash(aiManager.GetCharacterShortHAL(index));
            EA::Localizer::LocalizerManager::FormatString(title, hash);
            rw::core::stdc::Snprintf(mPlayers[index].mName, sizeof(mPlayers[index].mName), title + 1, index);
            hash = EA::Localizer::LocalizerManager::StringHash(aiManager.GetCharacterLongHAL(index));
            EA::Localizer::LocalizerManager::FormatString(title, hash);
            rw::core::stdc::Snprintf(mPlayers[index].mLongName, sizeof(mPlayers[index].mLongName), title + 1, index);
        }

        mPlayers[index].mPeerID = mPlayers[index].mPeerID;

        // Blank lines keep the assert below on the line the binary passes (223); the original
        // source had more lines here.


































































        XCORE_ASSERT_MSG(mPlayers[index].mPeerID != -1, "AI skater must have valid peer id for rendering the correct model\n");
    }
    else
    {
        rw::core::stdc::Snprintf(mPlayers[index].mName, sizeof(mPlayers[index].mName), "PT_NONE", Net::GetPeerName(mPlayers[index].mPeerID));
        rw::core::stdc::Snprintf(mPlayers[index].mLongName, sizeof(mPlayers[index].mLongName), "PT_NONE", Net::GetPeerName(mPlayers[index].mPeerID));
        mPlayers[index].mPeerID = mPlayers[index].mPeerID;
    }
}







// 0x8385FA00
/**
  \brief Puts a player into an empty slot, names it and ranks it last.
  \param index       Player slot (an online one).
  \param playertype  Human or AI type.
  \param peerId      Network peer of the player, -1 for none.
*/
void PlayersBackEnd::CreatePlayer(int index, PlayerType playertype, __int64 peerId)
{
    XCORE_ASSERT(index>=0 && index<Net::MAX_GAME_PLAYERS);
    XCORE_ASSERT(mPlayers[index].mPlayerType == PT_None);
    XCORE_ASSERT(playertype!= PT_None);

    mPlayers[index].mPlayerType = playertype;
    mPlayers[index].mPeerID = peerId;
    UpdatePlayerName(index);
    SetPlayerRank(index, mTotalNumberOfPlayers + 1);

    if (playertype == PT_Human)
    {
        mTotalNumberOfHumans++;




        XCORE_ASSERT(mTotalNumberOfHumans<=Net::MAX_GAME_PLAYERS);
    }

    mTotalNumberOfPlayers++;
    XCORE_ASSERT(mTotalNumberOfPlayers <= Net::MAX_GAME_PLAYERS);
}

// 0x8385FBB0
void PlayersBackEnd::RemovePlayer(int index)
{
    XCORE_ASSERT(index < Net::MAX_GAME_PLAYERS);
    XCORE_ASSERT(mPlayers[ index ].mPlayerType != Sk8::BE::PT_None);

    int oldRank = GetPlayerRank(index);
    for (int i = oldRank; i < mTotalNumberOfPlayers; i++)
    {
        int index = GetPlayerIndexByRank(i + 1);
        SetPlayerRank(index, i);
    }

    if (GetPlayerType(index) == PT_Human)
    {
        mTotalNumberOfHumans--;
    }


    XCORE_ASSERT(mTotalNumberOfHumans >= 0);

    ResetPlayer(index);

    mTotalNumberOfPlayers--;

    XCORE_ASSERT(mTotalNumberOfPlayers >= 0);
}

// 0x8385FD40
void PlayersBackEnd::SetPlayerSplitTime(int index, float time)
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    XCORE_ASSERT(mPlayers[ index ].mPlayerType != Sk8::BE::PT_None);
    mPlayers[index].mSplitTime = time;
}

// 0x8385FDF8
float PlayersBackEnd::GetPlayerSplitTime(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    XCORE_ASSERT(mPlayers[ index ].mPlayerType != Sk8::BE::PT_None);
    return mPlayers[index].mSplitTime;
}

// 0x8385FEA8
void PlayersBackEnd::SetPlayerScore(int index, int score)
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    if ((MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_MegaRamp) &&
        (MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_StreetSkating))
    {
        // Mega ramp and street skating challenges score empty slots too.
        XCORE_ASSERT(mPlayers[ index ].mPlayerType != Sk8::BE::PT_None);
    }
    mPlayers[index].mScore = score;
}

// 0x8385FF78
int PlayersBackEnd::GetPlayerScore(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    if ((MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_MegaRamp) &&
        (MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_StreetSkating))
    {
        // Mega ramp and street skating challenges score empty slots too.
        XCORE_ASSERT(mPlayers[ index ].mPlayerType != Sk8::BE::PT_None);
    }
    return mPlayers[index].mScore;
}

// 0x83860040
void PlayersBackEnd::SetPlayerPoints(int index, int points)
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    if ((MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_MegaRamp) &&
        (MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_StreetSkating))
    {
        // Mega ramp and street skating challenges score empty slots too.

        XCORE_ASSERT(mPlayers[ index ].mPlayerType != Sk8::BE::PT_None);
    }
    mPlayers[index].mPoints = points;
}


// 0x83860110
void PlayersBackEnd::SetPlayerProgressionPoints(__int64 peerID, int points)
{
    int index = GetPlayerIndexByPeerID(peerID);
    if (index < 0)
        return;



    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    mPlayers[index].mProgressionPoints = points;
}


// 0x838601A8
int PlayersBackEnd::GetPlayerProgressionPoints(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    return mPlayers[index].mProgressionPoints;
}

// 0x83860218
int PlayersBackEnd::GetPlayerPoints(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    if ((MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_MegaRamp) &&
        (MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_StreetSkating))
    {
        // Mega ramp and street skating challenges score empty slots too.
        XCORE_ASSERT(mPlayers[ index ].mPlayerType != Sk8::BE::PT_None);
    }
    return mPlayers[index].mPoints;
}

// 0x838602E0
void PlayersBackEnd::SetPlayerIsFinished(int index, bool finished)
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    XCORE_ASSERT(mPlayers[ index ].mPlayerType != Sk8::BE::PT_None);
    mPlayers[index].mFinished = finished;
}

// 0x83860398
bool PlayersBackEnd::GetPlayerIsFinished(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    XCORE_ASSERT(mPlayers[ index ].mPlayerType != Sk8::BE::PT_None);
    return mPlayers[index].mFinished;
}

// 0x83860448
void PlayersBackEnd::SetPlayerIsDisconnected(int index, bool disconnected)
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    mPlayers[index].mIsDisconnected = disconnected;
}


// 0x838604C0
bool PlayersBackEnd::GetPlayerIsDisconnected(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Sk8::PLAYER_COUNT);
    return mPlayers[index].mIsDisconnected;
}


// 0x83860530
xcore::tRGBA PlayersBackEnd::GetPlayerColour(int index) const
{
    XCORE_ASSERT(mPlayers[ index ].mPlayerType != Sk8::BE::PT_None);

    // (159, 6, 6), (127, 145, 71), (93, 128, 160), (200, 192, 72), (249, 249, 243), (202, 90, 9) / 255.
    static const xcore::tRGBA onlineColours[Net::MAX_GAME_PLAYERS] =
    {
        xcore::tRGBA(0.62352943f, 0.023529412f, 0.023529412f, 1.0f),
        xcore::tRGBA(0.49803922f, 0.5686275f, 0.2784314f, 1.0f),
        xcore::tRGBA(0.3647059f, 0.5019608f, 0.627451f, 1.0f),
        xcore::tRGBA(0.78431374f, 0.7529412f, 0.28235295f, 1.0f),
        xcore::tRGBA(0.9764706f, 0.9764706f, 0.9529412f, 1.0f),
        xcore::tRGBA(0.7921569f, 0.3529412f, 0.03529412f, 1.0f),
    };

    if ((index >= 0) && (index < Net::MAX_GAME_PLAYERS))
    {
        return onlineColours[index];
    }
    return xcore::tRGBA::kWhite;
}

// 0x83860798
xcore::tRGBA PlayersBackEnd::GetPlayerColour(__int64 userId) const
{
    int index = GetPlayerIndexByPeerID(userId);
    if (index != -1)
    {
        return GetPlayerColour(index);
    }
    return xcore::tRGBA::kWhite;
}

// 0x83860808
void PlayersBackEnd::ResetPlayer(int index)
{
    XCORE_ASSERT((index>=0) && (index<Sk8::PLAYER_COUNT));
    mPlayers[index].Reset();
}

// 0x83860878
void PlayersBackEnd::PreparePlayersForChallenge()
{
    for (int i = 0; i < Net::MAX_GAME_PLAYERS; i++)
    {
        mPlayers[i].mRank = i + 1;
        mPlayerRankMap[i] = i;
    }
}

// 0x838608E0
const PlayersData *PlayersBackEnd::GetPlayerData(int index) const
{
    XCORE_ASSERT(( index >= 0 ) && ( index < Sk8::PLAYER_COUNT ));
    return &mPlayers[index];
}

// 0x83860950
int PlayersBackEnd::GetNumHumanPlayers() const
{
    return mTotalNumberOfHumans;
}

// 0x83860960
int PlayersBackEnd::GetNumPlayers() const
{
    return mTotalNumberOfPlayers;
}

// 0x83860970
PlayerType PlayersBackEnd::GetPlayerType(int index) const
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    return mPlayers[index].mPlayerType;
}

// 0x838609E0
void PlayersBackEnd::ConvertAiPlayerType(int index, PlayerType newPlayerType)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);

    XCORE_ASSERT(IsAnAiPlayerType( mPlayers[index].mPlayerType ));
    XCORE_ASSERT(IsAnAiPlayerType( newPlayerType ));
    mPlayers[index].mPlayerType = newPlayerType;
}


// 0x83860AD0
__int64 PlayersBackEnd::GetPlayerPeerID(int index) const
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    return mPlayers[index].mPeerID;
}

// 0x83860B40
void PlayersBackEnd::SetManualsAreConnectors(int index, bool manualsAreConnectors)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    mPlayers[index].mManualsAreConnectors = manualsAreConnectors;
}

// 0x83860BB8
bool PlayersBackEnd::GetManualsAreConnectors(int index)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    return mPlayers[index].mManualsAreConnectors;
}

// 0x83860C28
void PlayersBackEnd::SetResetSequence(int index, bool resetSequence)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    mPlayers[index].mResetSequence = resetSequence;
}

// 0x83860CA0
bool PlayersBackEnd::GetResetSequence(int index)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    return mPlayers[index].mResetSequence;
}

// 0x83860D10
bool PlayersBackEnd::PopResetSequence(int index)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    bool returnValue = mPlayers[index].mResetSequence;
    mPlayers[index].mResetSequence = false;
    return returnValue;
}



// 0x83860DA8
void PlayersBackEnd::SetResetScoring(int index, bool resetScoring)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    mPlayers[index].mResetScoring = resetScoring;
}

// 0x83860E20
bool PlayersBackEnd::GetResetScoring(int index)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    return mPlayers[index].mResetScoring;
}

// 0x83860E90
bool PlayersBackEnd::PopResetScoring(int index)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    bool returnValue = mPlayers[index].mResetScoring;
    mPlayers[index].mResetScoring = false;
    return returnValue;
}



// 0x83860F28
void PlayersBackEnd::SetPlayerControllerIndex(int index, int controllerindex)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    mPlayers[index].mControllerIndex = controllerindex;
}

// 0x83860FA0
int PlayersBackEnd::GetPlayerControllerIndex(int index)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    return mPlayers[index].mControllerIndex;
}

// 0x83861010
void PlayersBackEnd::SetPlayerCharacter(int index, Schema::eMarqueeRecipe recipe)
{
    // CommonBackEnd::DoLoad passes -1 when no slot holds the local player.
    if (index == -1)
        return;
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    mPlayerRecipe[index] = recipe;
}

// 0x83861098
Schema::eMarqueeRecipe PlayersBackEnd::GetPlayerCharacter(int index)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    return mPlayerRecipe[index];
}

// 0x83861108
void PlayersBackEnd::ResetPlayers()
{
    mTotalNumberOfPlayers = 0;
    mTotalNumberOfHumans = 0;
    for (int i = 0; i < Sk8::PLAYER_COUNT; i++)
    {
        ResetPlayer(i);
        mPlayerRankMap[i] = 0;
    }
}


// 0x83861190
int PlayersBackEnd::GetPlayerIndexByPeerID(__int64 peerID) const
{
    if (peerID == -1)
    {
        return -1;
    }
    for (int i = 0; i < Net::MAX_GAME_PLAYERS; i++)
    {
        if (GetPlayerPeerID(i) == peerID)
        {
            return i;
        }
    }
    return -1;
}

// 0x83861218
int PlayersBackEnd::GetActivePlayerIndexByPeerID(__int64 peerID) const
{
    for (int i = 0; i < Sk8::PLAYER_COUNT; i++)
    {
        if ((GetPlayerType(i) != PT_None) && (GetPlayerPeerID(i) == peerID))
        {
            return i;
        }
    }

    return -1;
}


// 0x838612A0
void PlayersBackEnd::UpdatePlayerPeerID(int index, __int64 peerId)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    mPlayers[index].mPeerID = peerId;
}

// 0x83861318
float PlayersBackEnd::GetPhysicsSetting(int index, ePhysicsSettings physicsSetting) const
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    XCORE_ASSERT(physicsSetting < ePhysicsSetting_MAX);
    return mPlayers[index].mPhysicsSettings[physicsSetting];
}

// 0x838613C0
void PlayersBackEnd::SetPhysicsSetting(int index, ePhysicsSettings physicsSetting, float value)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    XCORE_ASSERT(physicsSetting < ePhysicsSetting_MAX);
    mPlayers[index].mPhysicsSettings[physicsSetting] = value;
}

// 0x83861470
Schema::eHatType PlayersBackEnd::GetHatType(int index) const
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    return mPlayers[index].mHatType;
}

// 0x838614E0
void PlayersBackEnd::SetHatType(int index, Schema::eHatType hattype)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    mPlayers[index].mHatType = hattype;
}

// 0x83861558
bool PlayersBackEnd::IsPlayerStanceRegular(int index) const
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    return mPlayers[index].mIsRegularStance;
}

// 0x838615C8
void PlayersBackEnd::SetPlayerStance(int index, bool isRegular)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    mPlayers[index].mIsRegularStance = isRegular;
}

// 0x83861640
eCACCharacterStyle PlayersBackEnd::GetPlayerStyle(int index) const
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    return mPlayers[index].mCharacterStyle;
}

// 0x838616B0
void PlayersBackEnd::SetPlayerStyle(int index, eCACCharacterStyle style)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    mPlayers[index].mCharacterStyle = style;
}

// 0x83861728
eCACCharacterGestures PlayersBackEnd::GetPlayerGestures(int index) const
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    return mPlayers[index].mCharacterGestures;
}

// 0x83861798
void PlayersBackEnd::SetPlayerGestures(int index, eCACCharacterGestures gestures)
{
    XCORE_ASSERT(index>=0 && index<Sk8::PLAYER_COUNT);
    mPlayers[index].mCharacterGestures = gestures;
}

} // namespace BE
} // namespace Sk8
