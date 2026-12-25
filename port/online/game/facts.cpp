// port/online/game/facts.cpp - a player's challenge state as its replay frames carry it (docs/online/README.md,
// "Challenges").
//
// The original's consoles each simulated every skater, so each console's challenge status (cChallengeStatus, one
// SkaterInfo a player) followed every player from that player's own skater. Here each console simulates its own
// skater only: it sends its player's SkaterInfo with its frames, and the others take it into that player's slot. The
// scoreboards, rankings and the challenges' "has everyone finished" checks then read the same values everywhere.
//
// A running time (the lap time, the race time before the finish) does not travel: it changes every tick, and only its
// value at the finish matters to the others.

#include "online_hooks.h"
#include "facts.h"
#include "turns.h"

#include "be/be.h"
#include "be/be_players.h"
#include "challenge/challengestatus.h"
#include "challenge/sk8challengesystem.h"
#include "net/NetUtil.h"
#include "sim/sim.h"
#include "sk8pc/log.h"

#include <string.h>

namespace Sk8Online {

namespace {

// The words' layout, and its version: another layout is ignored.
const unsigned int kFactsMark = 0x534B4602;
enum Word
{
    kWordMark,
    kWordFlags,
    kWordScore,
    kWordLaps,
    kWordNextWayPoint,
    kWordWayPointsMissed,
    kWordPenaltyTime,
    kWordLastLapTime,
    kWordLapStartTime,
    kWordSplitTime,
    kWordFinishTime,
    kWordPlayerScore,
    kWordPlayerPoints,
    kWordPlayerSplitTime,
    kWordCount
};
enum Flag
{
    kFlagDNF = 1,
    kFlagDQF = 2,
    kFlagFinished = 4,
    kFlagPlayerFinished = 8
};

static_assert(kWordCount <= kMostFactWords, "the facts fit their words");

// SK8_ONLINE_TRACE_FRAMES=1: each remote player's score as it changes.
bool TraceFacts()
{
    static int tracing = -1;
    if (tracing < 0)
    {
        char value[8] = { 0 };
        tracing = GetEnvironmentVariableA("SK8_ONLINE_TRACE_FRAMES", value, sizeof(value)) != 0 && value[0] == '1' ? 1 : 0;
    }
    return tracing != 0;
}

Sk8::BE::PlayersBackEnd *Players()
{
    return static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
}

Sk8::Challenge::cChallengeStatus *RunningStatus()
{
    Sk8::Challenge::cChallengeStatus &status = Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
    return status.GetChallengeActivity() != NULL ? &status : NULL;
}

unsigned int Bits(float value)
{
    unsigned int word;
    memcpy(&word, &value, sizeof(word));
    return word;
}

float Float(unsigned int word)
{
    float value;
    memcpy(&value, &word, sizeof(value));
    return value;
}

} // namespace

unsigned int LocalFacts(int playerIndex, unsigned int *words)
{
    Sk8::Challenge::cChallengeStatus *status = RunningStatus();
    if (status == NULL || playerIndex < 0 || playerIndex >= Sk8::Net::MAX_GAME_PLAYERS)
        return 0;
    const Sk8::Challenge::SkaterInfo &skater = status->GetSkaterInfo(playerIndex);
    if (!skater.GetIsValid())
        return 0;
    const bool out = skater.GetIsFinished() || skater.GetIsDNF() || skater.GetIsDQF();
    words[kWordMark] = kFactsMark;
    words[kWordFlags] = (skater.GetIsDNF() ? kFlagDNF : 0) | (skater.GetIsDQF() ? kFlagDQF : 0) | (skater.GetIsFinished() ? kFlagFinished : 0);
    words[kWordScore] = static_cast<unsigned int>(skater.GetScore());
    words[kWordLaps] = static_cast<unsigned int>(skater.GetLapsCompleted());
    words[kWordNextWayPoint] = static_cast<unsigned int>(skater.GetNextWayPoint());
    words[kWordWayPointsMissed] = static_cast<unsigned int>(skater.GetWayPointMissed());
    words[kWordPenaltyTime] = Bits(skater.GetPenaltyTime());
    words[kWordLastLapTime] = Bits(skater.GetLastLapTime());
    words[kWordLapStartTime] = Bits(skater.GetLapStartTime());
    words[kWordSplitTime] = Bits(skater.GetSplitTime());
    words[kWordFinishTime] = out ? Bits(skater.GetRawChallengeTime()) : 0;
    // What the challenge scripts keep in the players back end (Skate.SetPlayerStatus and the like), which the
    // scoreboards and results read.
    const Sk8::BE::PlayersBackEnd *players = Players();
    words[kWordPlayerScore] = static_cast<unsigned int>(players->GetPlayerScore(playerIndex));
    words[kWordPlayerPoints] = static_cast<unsigned int>(players->GetPlayerPoints(playerIndex));
    words[kWordPlayerSplitTime] = Bits(players->GetPlayerSplitTime(playerIndex));
    if (players->GetPlayerIsFinished(playerIndex))
        words[kWordFlags] |= kFlagPlayerFinished;
    return kWordCount;
}

unsigned int FactWords(const unsigned int *words, unsigned int count)
{
    return count >= kWordCount && words[kWordMark] == kFactsMark ? kWordCount : 0;
}

void ApplyFacts(int playerIndex, const unsigned int *words, unsigned int count)
{
    // A turn-based challenge's graph takes every player's messages here (turns.cpp): it keeps their states itself.
    if (TurnsRunning())
        return;
    Sk8::Challenge::cChallengeStatus *status = RunningStatus();
    const int refused = status == NULL ? 1 : count != kWordCount || words[kWordMark] != kFactsMark ? 2
                        : playerIndex < 0 || playerIndex >= Sk8::Net::MAX_GAME_PLAYERS ? 3 : !status->GetSkaterInfo(playerIndex).GetIsValid() ? 4 : 0;
    static int lastRefused = 0;
    if (refused != lastRefused)
    {
        // 1 no challenge running (frames of the challenge's last ticks after it ends here: not logged), 2 another
        // layout, 3 no such player, 4 not a skater of this challenge.
        if (refused > 1)
            sk8pc::Logf("[online] player %d's challenge state refused (%d)\n", playerIndex, refused);
        lastRefused = refused;
    }
    if (refused != 0)
        return;
    Sk8::Challenge::SkaterInfo &skater = status->GetSkaterInfo(playerIndex);
    bool changed = false;
    const int score = static_cast<int>(words[kWordScore]);
    if (skater.GetScore() != score)
    {
        skater.SetScore(score);
        changed = true;
        if (TraceFacts())
            sk8pc::Logf("[online] trace facts: player %d scores %d\n", playerIndex, score);
    }
    const bool dnf = (words[kWordFlags] & kFlagDNF) != 0;
    const bool dqf = (words[kWordFlags] & kFlagDQF) != 0;
    const bool finished = (words[kWordFlags] & kFlagFinished) != 0;
    if (skater.GetIsDNF() != dnf || skater.GetIsDQF() != dqf || skater.GetIsFinished() != finished)
    {
        skater.SetIsDNF(dnf);
        skater.SetIsDQF(dqf);
        skater.SetIsFinished(finished);
        changed = true;
    }
    const int laps = static_cast<int>(words[kWordLaps]);
    const int next = static_cast<int>(words[kWordNextWayPoint]);
    const int missed = static_cast<int>(words[kWordWayPointsMissed]);
    if (skater.GetLapsCompleted() != laps || skater.GetNextWayPoint() != next || skater.GetWayPointMissed() != missed)
    {
        skater.SetLapsCompleted(laps);
        skater.SetNextWayPoint(next);
        skater.SetWayPointMissed(missed);
        changed = true;
    }
    skater.SetPenaltyTime(Float(words[kWordPenaltyTime]));
    skater.SetLastLapTime(Float(words[kWordLastLapTime]));
    skater.SetLapStartTime(Float(words[kWordLapStartTime]));
    skater.SetSplitTime(Float(words[kWordSplitTime]));
    if (words[kWordFinishTime] != 0)
        skater.SetRawChallengeTime(Float(words[kWordFinishTime]));
    Sk8::BE::PlayersBackEnd *players = Players();
    if (players->GetPlayerType(playerIndex) != Sk8::BE::PT_None)
    {
        const int playerScore = static_cast<int>(words[kWordPlayerScore]);
        if (players->GetPlayerScore(playerIndex) != playerScore)
        {
            players->SetPlayerScore(playerIndex, playerScore);
            changed = true;
            if (TraceFacts())
                sk8pc::Logf("[online] trace facts: player %d has %d\n", playerIndex, playerScore);
        }
        players->SetPlayerPoints(playerIndex, static_cast<int>(words[kWordPlayerPoints]));
        players->SetPlayerSplitTime(playerIndex, Float(words[kWordPlayerSplitTime]));
        players->SetPlayerIsFinished(playerIndex, (words[kWordFlags] & kFlagPlayerFinished) != 0);
    }
    if (changed)
        status->SetRankingDF(true);
}

} // namespace Sk8Online
