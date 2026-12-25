// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::SkateMissionBackEnd: the S.K.A.T.E. mission back end (tricks, trick types and sequences already
/// been done, the scratch-pad pattern to copy, letters on the leaderboard, party play wins).

#include "be_skatemission.h"

#include "be_missionmanager.h"
#include "netattributes.h"
#include "be/be_players.h"
#include "entity/actor.h"
#include "Localizer/localizer.hpp"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_scoring2.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/scalar.h"
#include "score/trickdatabase.h"
#include "sim/sim.h"

enum
{
    // Localizer label hashes of the letters a player has (labels not in the binary).
    kSkateLocIdLetters0 = 0xA370AF56,
    kSkateLocIdLetters1 = 0xDD9C04B7,
    kSkateLocIdLetters2 = 0x7D5E70CB,
    kSkateLocIdLetters3 = 0x69A045AC,
    kSkateLocIdLetters4 = 0x55E21A8D,
    kSkateLocIdLetters5 = 0x4223EF6E,

    kSkateLocIdNoTime = 0x9323CFB0  ///< Time column of the first row (the same label as the race HUD's no split time).
};

namespace Sk8 {
namespace BE {

#line 24
// 0x838922D8
SkateMissionBackEnd::SkateMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_SKATE)
{
    Init();
    mNumLeaderboardColumns = 4;
    mLeaderboardType = eLeaderboardType_Final;
    mLeaderboardColumns[0] = eLeaderboardColumn_Position;
    mLeaderboardColumns[1] = eLeaderboardColumn_Name;
    mLeaderboardColumns[2] = eLeaderboardColumn_Letters;
    mLeaderboardColumns[3] = eLeaderboardColumn_Time;

    AddEndMissionOption(eSk8BEEndMissionOptions_Continue);
    AddEndMissionOption(eSk8BEEndMissionOptions_Retry);
}

// 0x838923D0
SkateMissionBackEnd::~SkateMissionBackEnd()
{
    Purge();
}

// 0x83892460
void SkateMissionBackEnd::Init()
{
    ResetSkateTrackers();
}

// 0x83892488
void SkateMissionBackEnd::Purge()
{
}

// 0x83892490
int SkateMissionBackEnd::GetNumPlayers()
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));
    return playerBackEnd->GetNumPlayers();
}

// 0x838924C8
const char *SkateMissionBackEnd::GetPlayerName(int index)
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));
    return playerBackEnd->GetPlayerName(index);
}

// 0x83892508
int SkateMissionBackEnd::GetPlayerScore(int index)
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));
    return playerBackEnd->GetPlayerScore(index);
}
/// The index of the player whose turn order is first, or -1.
// 0x83892548
int SkateMissionBackEnd::GetPlayerLeader()
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    int NumPlayers = GetNumPlayers();

    for (int i = 0; i < NumPlayers; i++)
    {

        int order = playerBackEnd->GetPlayerOrder(i);

        if (order == 1)
        {
            return i;
        }
    }

    return -1;
}


// 0x838925D8
void SkateMissionBackEnd::TrickPeformed(const char *pTrickHAL, bool bSwitchStach)
{


}

// 0x838925E8
void SkateMissionBackEnd::GrabDataFromDatabase()
{

}

/// Clears the scratch-pad pattern and the last trick landed (the tracked patterns stay).
// 0x838925F0
void SkateMissionBackEnd::ResetSkateTrackers()
{
    mActivePlayerIndex = 0;

    mScratchPadPattern.SetLength(kMaxTricksPerSequence);
    for (unsigned char i = 0; i < kMaxTricksPerSequence; i++)
    {
        mScratchPadPatternItemStatus[i] = false;
    }

    mbMirrorGesture = false;
    mScratchPadPatternIndex = 0;
    mScratchPadPatternModifiers.SetCompletedAir180Count(-1);
    mScratchPadPatternModifiers.SetSwitchedStance(false);
    mAlreadyBeenDoneIndex = -1;
    mAlreadyBeenDoneNum = 0;
    mLastTrickLandedTrickIndex = 0;
    mLastSpinCount = 0;
}

/// Records a landed trick unless the same trick with the same spin was already done; a new one becomes the
/// active trick pattern. The gesture is mirrored when the air started switch for the player's stance.
// 0x838926D0
bool SkateMissionBackEnd::AddSkateTrick(int trickIndex, int playerID)
{
    bool newTrick = true;

    SkaterManager &skaterManager = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetSkaterManager();
    const Actor *actor = skaterManager.FindByIndex(playerID);

    const Physics::PhysOut *physOut = NULL;
    int airSpin180Count = -1;
    bool airStartedSwitched = false;

    if (actor)
    {
        physOut = actor->GetPhysOut();

        if (physOut)
        {
            XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));

            const Score::AirPeriodData &airPeriodData = GetPhysOutVar(physOut, Scoring2, AirFinishedData);

            airSpin180Count = rw::math::vpu::Abs(airPeriodData.mPlayerSpin180Count);
            airStartedSwitched = airPeriodData.mStartedSwitched;

            const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));
            bool bRegularStance = playerBackEnd->IsPlayerStanceRegular(mActivePlayerIndex);
            mbMirrorGesture = bRegularStance ? !airStartedSwitched : airStartedSwitched;
        }
    }
    SK8_ONLINE(if (Sk8Online::ScriptAirAnswer(playerID, airSpin180Count, airStartedSwitched)) mbMirrorGesture = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS))->IsPlayerStanceRegular(mActivePlayerIndex) ? !airStartedSwitched : airStartedSwitched;)


    for (int i = 0; i < kMaxTracked; i++)
    {
        XCORE_ASSERT(mAlreadyBeenDone[ i ].GetItem( 0 ).GetTrickPatternMatchType() == Sk8::Score::eTrickPatterMatchTypeExactTrick);
        if (mAlreadyBeenDone[i].GetItem(0).MatchesTrick(Score::eTrickTypeNone, trickIndex, false))
        {
            // Same trick: only new with another spin.
            if (mPatternModifiers[i].GetCompletedAir180Count() == airSpin180Count)
            {
                newTrick = false;
                break;
            }
        }
    }

    mLastSpinCount = airSpin180Count;

    if (newTrick)
    {
        if (++mAlreadyBeenDoneIndex == kMaxTracked)
        {
            mAlreadyBeenDoneIndex = 0;
        }

        IncrementAlreadyBeenDoneNum();

        mAlreadyBeenDone[mAlreadyBeenDoneIndex].SetLength(1);
        mAlreadyBeenDone[mAlreadyBeenDoneIndex].SetItem(0, Score::eTrickPatterMatchTypeExactTrick, trickIndex);
        mPatternModifiers[mAlreadyBeenDoneIndex].SetSwitchedStance(airStartedSwitched);
        mPatternModifiers[mAlreadyBeenDoneIndex].SetCompletedAir180Count(airSpin180Count);

        unsigned int patternIndex = 0;
        MissionBackEndManager::ActivateTrickPattern(patternIndex);
        MissionBackEndManager::SetTrickPattern(patternIndex, mAlreadyBeenDone[mAlreadyBeenDoneIndex]);

        return newTrick;
    }
    else
    {
        return newTrick;
    }

}

/// Records a trick type once.
// 0x83892A48
bool SkateMissionBackEnd::AddSkateTrickType(Sk8::Score::ETrickType trickType)
{
    if (mTrickTypesDone[trickType] == 0)
    {
        mTrickTypesDone[trickType] = 1;
        IncrementAlreadyBeenDoneNum();
        return true;
    }
    else
    {
        return false;
    }

}

// 0x83892AB0
bool SkateMissionBackEnd::AddSkateSequence(int sequenceTrickCount, const Sk8::Quicklist<Sk8::Score::Scorable,4> &scorables)
{
    bool newSequence = true;

    int trickCount = sequenceTrickCount;
    if (trickCount > kMaxTricksPerSequence)
    {
        trickCount = kMaxTricksPerSequence;
    }


    for (int i = 0; i < kMaxTracked; i++)
    {
        newSequence = false;


        if (mAlreadyBeenDone[i].GetLength() == 0 || trickCount != mAlreadyBeenDone[i].GetLength())
        {
            newSequence = true;
            continue;
        }
        else
        {

            for (int j = 0; j < trickCount; j++)
            {
                if (!mAlreadyBeenDone[i].GetItem(j).MatchesTrick(scorables.GetByIndex(j)))
                {

                    newSequence = true;
                    break;
                }
            }

            if (!newSequence)
            {
                return newSequence;
            }
        }
    }


    if (newSequence)
    {
        if (++mAlreadyBeenDoneIndex == kMaxTracked)
        {
            mAlreadyBeenDoneIndex = 0;
        }


        Sk8::Score::TrickPattern newTrickPatten;
        newTrickPatten.SetLength(trickCount);

        for (int i = 0; i < trickCount; i++)
        {
            const Sk8::Score::Scorable &scorable = scorables.GetByIndex(i);
            newTrickPatten.SetItem(i, Score::eTrickPatterMatchTypeExactTrick, Score::TrickPatternItemValue(scorable.GetTrickIndex()));
        }


        unsigned int patternIndex = 0;
        MissionBackEndManager::ActivateTrickPattern(patternIndex);
        MissionBackEndManager::SetTrickPattern(patternIndex, newTrickPatten);


        mAlreadyBeenDone[mAlreadyBeenDoneIndex] = newTrickPatten;
        IncrementAlreadyBeenDoneNum();
    }

    return newSequence;
}
/// The localized name of the last trick landed, with its spin in degrees when it had one.
// 0x83892D70
const char *SkateMissionBackEnd::GetCurrentTrickText()
{
    char tempBuff[256];


    const Sk8::Score::TrickDatabase &trickDatabase = SingletonHolder<Sk8::Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Sk8::Score::TrickDatabase> >::Get();

    unsigned int trickHASH = EA::Localizer::LocalizerManager::StringHash(trickDatabase.GetTrickHALName(mLastTrickLandedTrickIndex));


    EA::Localizer::LocalizerManager::GetPackedString(tempBuff, sizeof(tempBuff), trickHASH, true);

    if (mLastSpinCount != 0)
    {
        rw::core::stdc::Sprintf(mScratchBuffer, "%s %d", tempBuff, rw::math::vpu::Abs(mLastSpinCount) * 180);
    }
    else
    {
        rw::core::stdc::Sprintf(mScratchBuffer, "%s", tempBuff);
    }

    return mScratchBuffer;
}

// 0x83892E28
bool SkateMissionBackEnd::IsTrickMirrored()
{
    return mbMirrorGesture;
}


/// Records a sequence of trick types, as AddSkateSequence does for exact tricks.
// 0x83892E38
bool SkateMissionBackEnd::AddSkateSequenceType(int sequenceTrickCount, const Sk8::Quicklist<Sk8::Score::Scorable,4> &scorables)
{
    bool newSequenceType = true;

    int trickCount = sequenceTrickCount;
    if (trickCount > kMaxTricksPerSequence)
    {
        trickCount = kMaxTricksPerSequence;
    }


    for (int i = 0; i < kMaxTracked; i++)
    {
        newSequenceType = false;


        if (mAlreadyBeenDone[i].GetLength() == 0 || trickCount != mAlreadyBeenDone[i].GetLength())
        {
            newSequenceType = true;
            continue;
        }
        else
        {

            for (int j = 0; j < trickCount; j++)
            {
                if (!mAlreadyBeenDone[i].GetItem(j).MatchesTrick(scorables.GetByIndex(j)))
                {

                    newSequenceType = true;
                    break;
                }
            }

            if (!newSequenceType)
            {
                return newSequenceType;
            }
        }
    }


    if (newSequenceType)
    {
        if (++mAlreadyBeenDoneIndex == kMaxTracked)
        {
            mAlreadyBeenDoneIndex = 0;
        }


        Sk8::Score::TrickPattern newTrickPatten;
        newTrickPatten.SetLength(trickCount);

        for (int i = 0; i < trickCount; i++)
        {
            const Sk8::Score::Scorable &scorable = scorables.GetByIndex(i);
            newTrickPatten.SetItem(i, Score::eTrickPatterMatchTypeTrickType, Score::TrickPatternItemValue(scorable.GetTrickType()));
        }


        unsigned int patternIndex = 0;
        MissionBackEndManager::ActivateTrickPattern(patternIndex);
        MissionBackEndManager::SetTrickPattern(patternIndex, newTrickPatten);


        mAlreadyBeenDone[mAlreadyBeenDoneIndex] = newTrickPatten;
        IncrementAlreadyBeenDoneNum();
    }

    return newSequenceType;
}
// 0x838930F8
void SkateMissionBackEnd::SetScratchPadPatternItem(unsigned char index, unsigned char trickIndex)
{
    XCORE_ASSERT(index < kMaxTricksPerSequence);
    mLastTrickLandedTrickIndex = trickIndex;
    mScratchPadPattern.SetItem(index, Score::eTrickPatterMatchTypeExactTrick, Score::TrickPatternItemValue(trickIndex));
}
// 0x83893180
bool SkateMissionBackEnd::GetScratchPadPatternItemStatus(unsigned char index)
{
    XCORE_ASSERT(index < kMaxTricksPerSequence);
    return mScratchPadPatternItemStatus[index];
}
// 0x838931E0
bool SkateMissionBackEnd::CompareScratchPadPatternItem(unsigned char index, unsigned char trickIndex, int spin180Count, bool startedSwitch)
{
    XCORE_ASSERT(index < kMaxTricksPerSequence);
    mLastTrickLandedTrickIndex = trickIndex;
    mLastSpinCount = spin180Count;
    mLastSwitched = startedSwitch;

    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));
    bool bRegularStance = playerBackEnd->IsPlayerStanceRegular(mActivePlayerIndex);
    mbMirrorGesture = bRegularStance ? !mLastSwitched : mLastSwitched;



    if (mScratchPadPattern.GetItem(index).GetTrickIndex() == trickIndex && mScratchPadPatternModifiers.GetCompletedAir180Count() == spin180Count)
    {

        mScratchPadPatternItemStatus[index] = true;
        return true;
    }
    else
    {

        mScratchPadPatternItemStatus[index] = false;
        return false;
    }

}
// 0x83893330
int SkateMissionBackEnd::GetScratchPadPatternItemTrickIndex(unsigned char index)
{
    XCORE_ASSERT(index < kMaxTricksPerSequence);
    return mScratchPadPattern.GetItem(index).GetTrickIndex();
}
// 0x83893398
void SkateMissionBackEnd::PrepareForExactTrick()
{
    for (int i = 0; i < kMaxTracked; i++)
    {
        mAlreadyBeenDone[i].SetLength(kMaxTricksPerSequence);
        for (int j = 0; j < kMaxTricksPerSequence; j++)
        {
            mAlreadyBeenDone[i].SetItem(j, Score::eTrickPatterMatchTypeExactTrick, -1);
            mPatternModifiers[i].SetCompletedAir180Count(-1);
            mPatternModifiers[i].SetSwitchedStance(false);
        }
    }

    mLastSwitched = false;
}
/// Resets the tracked patterns to full-length trick-type patterns of no type (-1).
// 0x838934A0
void SkateMissionBackEnd::PrepareForTrickType()
{
    for (int i = 0; i < kMaxTracked; i++)
    {
        mAlreadyBeenDone[i].SetLength(kMaxTricksPerSequence);
        for (int j = 0; j < kMaxTricksPerSequence; j++)
        {
            mAlreadyBeenDone[i].SetItem(j, Score::eTrickPatterMatchTypeTrickType, -1);
        }
    }
}
// 0x83893568
void SkateMissionBackEnd::IncrementAlreadyBeenDoneNum()
{
    mAlreadyBeenDoneNum++;
    if (mAlreadyBeenDoneNum > kMaxTracked)
    {
        mAlreadyBeenDoneNum = kMaxTracked;
    }
}
/// The localized name of a trick of an already-done sequence, with the sequence's spin in degrees.
// 0x838935A8
const char *SkateMissionBackEnd::GetABDTrickText(int sequence, int index)
{
    Sk8::Score::TrickPattern tpat = GetTrickSequencesDone(sequence);
    int trickIndex = tpat.GetItem(index).GetTrickIndex();
    const Sk8::Score::TrickDatabase &trickDatabase = SingletonHolder<Sk8::Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Sk8::Score::TrickDatabase> >::Get();

    unsigned int trickHASH = EA::Localizer::LocalizerManager::StringHash(trickDatabase.GetTrickHALName(trickIndex));


    char tempBuff[256];
    EA::Localizer::LocalizerManager::GetPackedString(tempBuff, sizeof(tempBuff), trickHASH, true);

    int spinCount = mPatternModifiers[sequence].GetCompletedAir180Count();

    if (spinCount != 0)
    {
        rw::core::stdc::Sprintf(mScratchBuffer, "%s %d", tempBuff, rw::math::vpu::Abs(spinCount) * 180);
    }
    else
    {
        rw::core::stdc::Sprintf(mScratchBuffer, "%s", tempBuff);
    }


    return mScratchBuffer;
}
// 0x838936A8
int SkateMissionBackEnd::GetABDTrick(int ABDIndex)
{
    XCORE_ASSERT(ABDIndex>=0 && ABDIndex<GetAlreadyBeenDoneNum());
    int trickIndex = mAlreadyBeenDone[ABDIndex].GetItem(0).GetTrickIndex();
    return trickIndex;
}

// 0x83893738
int SkateMissionBackEnd::GetNumTricksInABD(int sequence)
{
    return GetTrickSequencesDone(sequence).GetLength();
}

// 0x83893780
int SkateMissionBackEnd::GetABDTrickSpinCount(int ABDIndex)
{
    XCORE_ASSERT(ABDIndex>=0 && ABDIndex<GetAlreadyBeenDoneNum());
    int spinCount = mPatternModifiers[ABDIndex].GetCompletedAir180Count();
    return spinCount;
}
// 0x83893808
const char *SkateMissionBackEnd::GetLeaderboardCellText(int row, int column)
{
    if (mLeaderboardColumns[column] == eLeaderboardColumn_Letters)
    {
        const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

        int letters = playerBackEnd->GetPlayerScore(playerBackEnd->GetPlayerIndexByRank(row + 1));
        switch (letters)
        {
            case 5:
            {
                unsigned int loc_id = kSkateLocIdLetters5;
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id);
            }
            break;
            case 4:
            {
                unsigned int loc_id = kSkateLocIdLetters4;
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id);
            }
            break;
            case 3:
            {
                unsigned int loc_id = kSkateLocIdLetters3;
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id);
            }
            break;
            case 2:
            {
                unsigned int loc_id = kSkateLocIdLetters2;
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id);
            }
            break;
            case 1:
            {
                unsigned int loc_id = kSkateLocIdLetters1;
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id);
            }
            break;
            case 0:
            {
                unsigned int loc_id = kSkateLocIdLetters0;
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id);
            }
            break;
            default:
                XCORE_ASSERT(false);
                break;
        }


        return &mScratchBuffer[1];
    }
    else if (mLeaderboardColumns[column] == eLeaderboardColumn_Time)
    {

        if (row == 0)
        {
            unsigned int loc_id = kSkateLocIdNoTime;
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id);
            return &mScratchBuffer[1];
        }
        else
        {
            return BaseMissionBackEnd::GetLeaderboardCellText(row, column);
        }
    }
    else
    {
        return BaseMissionBackEnd::GetLeaderboardCellText(row, column);
    }
}
// 0x83893A28
void SkateMissionBackEnd::OnLeaderboardRefresh()
{
    if (MissionBackEndManager::IsPartyPlayMission())
    {
        SetLeaderboardType(eLeaderboardType_PartyPlayFinal);


        PlayersBackEnd *playerBackEnd = static_cast<PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));
        int index = playerBackEnd->GetPlayerIndexByRank(1);

        playerBackEnd->SetPlayerPoints(index, playerBackEnd->GetPlayerPoints(index) + 1);

        for (int i = 0; i < playerBackEnd->GetNumPlayers(); i++)
        {
            for (int j = 0; j < playerBackEnd->GetNumPlayers(); j++)
            {
                if (i == j)
                    continue;

                // Fewer points but a better rank: swap the two ranks.
                if (playerBackEnd->GetPlayerPoints(i) < playerBackEnd->GetPlayerPoints(j) && playerBackEnd->GetPlayerRank(i) < playerBackEnd->GetPlayerRank(j))
                {
                    int temp = playerBackEnd->GetPlayerRank(i);
                    playerBackEnd->SetPlayerRank(i, playerBackEnd->GetPlayerRank(j));
                    playerBackEnd->SetPlayerRank(j, temp);
                }
            }


            playerBackEnd->SetPlayerScore(i, 0);
        }
    }
}
// 0x83893BC0
void SkateMissionBackEnd::SetLeaderboardType(eLeaderboardType leaderboardType)
{
    mLeaderboardType = leaderboardType;

    if (mLeaderboardType == eLeaderboardType_PartyPlayFinal)
    {
        mNumLeaderboardColumns = 3;
        mLeaderboardColumns[0] = eLeaderboardColumn_Position;
        mLeaderboardColumns[1] = eLeaderboardColumn_Name;
        mLeaderboardColumns[2] = eLeaderboardColumn_Wins;
    }
    else if (mLeaderboardType == eLeaderboardType_Final)
    {
        mNumLeaderboardColumns = 3;
        mLeaderboardColumns[0] = eLeaderboardColumn_Position;
        mLeaderboardColumns[1] = eLeaderboardColumn_Name;
        mLeaderboardColumns[2] = eLeaderboardColumn_Letters;
    }
    else if (mLeaderboardType == eLeaderboardType_Online)
    {
        mNumLeaderboardColumns = 3;
        mLeaderboardColumns[0] = eLeaderboardColumn_Position;
        mLeaderboardColumns[1] = eLeaderboardColumn_Name;
        mLeaderboardColumns[2] = eLeaderboardColumn_Letters;

        if (MissionBackEndManager::IsOnlineMission() && Net::GetAttributeValueBool(Net::Attribute_IsRanked))
        {
            mLeaderboardColumns[mNumLeaderboardColumns++] = eLeaderboardColumn_ProgressionPoints;
        }
    }
}
/// Party play flips the round board to the wins board on a button press.
// 0x83893D10
bool SkateMissionBackEnd::GetLeaderboardDoRefreshOnButtonPress()
{
    if (MissionBackEndManager::IsPartyPlayMission() && mLeaderboardType != eLeaderboardType_PartyPlayFinal)
    {
        return true;
    }
    return false;
}

} // namespace BE
} // namespace Sk8
