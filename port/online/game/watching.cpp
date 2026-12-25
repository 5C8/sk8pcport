// port/online/game/watching.cpp - what a console shows of the player a challenge watches (docs/online/README.md,
// "Netcode": the watched player).
//
// A challenge's camera switch (Online.SwitchCamera: S.K.A.T.E. and Spot Battle watch the player whose turn it is, a race
// the racers still on the course) moves the skater manager's local index to the player watched. The original's consoles
// simulated every skater, so all that follows the local skater followed that player: the trick HUD (PhysOutModule_Hud
// feeds the tricks back end from GetLocal()'s physics output), the screen's look (VDWriter's fun meter, bail and out of
// bounds) and the sound (puppets.cpp, AddRemoteAudio). Here that player's skater is a puppet without physics output, so
// its console sends what those read with its frames, every tick, as the Skate 2 PC port's frames carry its trick HUD:
//
// - The trick HUD record is state, not events: the latest trick begun or converted to by its scoring key (the trick
//   database's key names the same trick whatever order each console's data lists them in; 0 is the scoring's own "no
//   trick", shown as the air it is), the values PhysOutModule_Hud::Update hands the tricks back end each tick, and a
//   wrapping count of each event it acts on. A lost tick only delays what the next one shows; no event is lost or shown
//   twice. A console follows every player's records as its playout shows their ticks (watched or not: watching starts
//   from that player's state then), and while it watches the player it feeds them to the tricks back end a tick of the
//   player at a time, as PhysOutModule_Hud::Update feeds the local skater's (the statistics that also feeds record
//   nothing online: StatsBackEnd::IsRecordingAllowed is single player's).
// - The visual director record: the fun meter and speed VDWriter made of the player's skater, its bail record and its
//   out of bounds amount, which replace the watcher's own in its visual director frames while it watches the player.

#include "online_hooks.h"
#include "watching.h"

#include "be/be.h"
#include "be/be_game.h"
#include "be/be_tricks.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/online/challengeonlinemanager.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "fe/fe.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/physdata.h"
#include "presentation/visualdirector/vddata.h"
#include "score/trickdatabase.h"
#include "sim/sim.h"
#include "sk8pc/log.h"

#include <math.h>
#include <string.h>

namespace Sk8Online {

namespace {

namespace VD = Sk8::VisualDirector;

// The records' first words, with their versions: another is not read.
const unsigned int kHudMark = 0x534B4801;
const unsigned int kVisualsMark = 0x534B5601;

enum HudWord
{
    kHudWordMark,
    kHudWordTrickHigh,
    kHudWordTrickLow,
    kHudWordCounts,
    kHudWordMoreCounts,
    kHudWordFlags,
    kHudWordSpins,
    kHudWordFlips,
    kHudWordMultiplier,
    kHudWordSequenceScore,
    kHudWordMomentumScore,
    kHudWordLineScore,
    kHudWordLineSeconds,
    kHudWordLinePoints,
    kHudWordAirDistance,
    kHudWordAirHeight,
    kHudWordAirStep,
    kHudWordManualLength,
    kHudWordGrindLength,
    kHudWordPowerslideLength,
    kHudWordFinishedScore,
    kHudWordFinishedCounts,
    kHudWordTrickScore,
    kHudWordHeightGain,
    kHudWordBrokenBones,
    kHudWordCount
};
static_assert(kHudWordCount == kHudWords, "the trick HUD record's words");

// The events PhysOutModule_Hud::Update acts on, each counted (wrapping) in a byte of the record.
enum HudEvent
{
    kEventTrick,                // a trick begun, or converted to
    kEventSequenceBegun,
    kEventSequenceCompleted,
    kEventLanded,               // a trick ended
    kEventInterrupted,          // a wipeout interrupted the trick
    kEventWipedOut,
    kEventReactivated,          // scoring reactivated (a respawn)
    kEventAirFinished,
    kEventCount
};
const unsigned int kStartEvents = (1u << kEventTrick) | (1u << kEventSequenceBegun);
const unsigned int kEndEvents = ((1u << kEventCount) - 1) & ~kStartEvents;

enum HudFlag
{
    kFlagConverted = 1,         // the latest trick event was a conversion
    kFlagInAir = 2,
    kFlagSwitch = 4,
    kFlagFakie = 8,
    kFlagJustLanded = 16,       // the latest finished air landed,
    kFlagSketchy = 32,          // sketchy
    kFlagWipeoutOver = 64,
    kFlagOnGround = 128,
    kFlagsAll = 255
};

enum VisualWord
{
    kVisualWordMark,
    kVisualWordFunMeter,
    kVisualWordHighSpeed,
    kVisualWordFlags,
    kVisualWordTimeInWipeout,
    kVisualWordBailValue,
    kVisualWordHeadImpactForce,
    kVisualWordTimeInRecovery,
    kVisualWordHeadImpactTime,
    kVisualWordOutOfBounds,
    kVisualWordCount
};
static_assert(kVisualWordCount == kVisualWords, "the visual director record's words");

enum VisualFlag
{
    kVisualBail = 1,
    kVisualInRecovery = 2,
    kVisualOutOfBounds = 4,
    kVisualFlagsAll = 7
};

// Bounds no real skater reaches. The sender holds its values to them, so only a malformed record falls outside, and
// is dropped as a lost tick is.
const int kMostSpins = 64;
const int kMostFlips = 16;
const int kMostPoints = 100000000;
const int kMostBones = 64;
const float kMostMultiplier = 16.0f;
const float kMostSeconds = 3600.0f;
const float kMostDistance = 100000.0f;
const float kMostFun = 4.0f;

// A trick index for a key this console's trick database does not hold.
const int kUnknownTrick = -2;

// What the trick HUD shows of a skater at one of its ticks.
struct HudRecord
{
    unsigned __int64 trick;
    unsigned char counts[kEventCount];
    unsigned int flags;
    int spins;
    int flips;
    float multiplier;
    int sequenceScore;
    int momentumScore;
    int lineScore;
    float lineSeconds;
    int linePoints;
    float airDistance;
    float airHeight;
    float airStep;
    float manualLength;
    float grindLength;
    float powerslideLength;
    // The latest completed sequence, the latest trick ended and the latest finished air.
    unsigned int finishedScore;
    unsigned int finishedTricks;
    unsigned int finishedTaps;
    int trickScore;
    float heightGain;
    int brokenBones;
};

// What the visual director made of a skater at one of its ticks.
struct Visuals
{
    float funMeter;
    float highSpeed;
    unsigned int flags;
    float timeInWipeout;
    float bailValue;
    float headImpactForce;
    float timeInRecovery;
    float headImpactTime;
    float outOfBounds;
};

// A tick of a remote player's records as its playout showed it, with the events since the tick before.
struct HudStep
{
    HudRecord record;
    unsigned int events;
    bool afterGap;      // ticks between the two records were not shown: their events' order is unknown
};

// The most steps kept between two simulation ticks.
const int kMostSteps = 8;

// What this console follows of a remote player's records.
struct Follower
{
    bool hasLast;
    unsigned int lastTick;
    HudRecord last;
    int stepCount;
    HudStep steps[kMostSteps];
    bool hasVisuals;
    Visuals visuals;
};

struct WatchState
{
    bool hasLocalHud;
    HudRecord localHud;
    bool hasLocalVisuals;
    Visuals localVisuals;
    Follower remotes[Sk8::PLAYER_GHOST];
    // The player whose records feed the trick HUD (-1: this console's skater), PhysOutModule_Hud's mbActiveSpin for it,
    // and the player whose visual director record shows.
    int hudFollowed;
    bool activeSpin;
    int screenFollowed;
    bool loggedUnknownTrick;
};

WatchState NewWatchState()
{
    WatchState state;
    memset(&state, 0, sizeof(state));
    state.hudFollowed = -1;
    state.screenFollowed = -1;
    return state;
}

WatchState gWatch = NewWatchState();

typedef SingletonHolder<Sk8::Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Sk8::Score::TrickDatabase> > TheTrickDatabase;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;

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

// value within +-limit; 0 for a value that is not a number.
float Held(float value, float limit)
{
    if (!(value == value))
        return 0.0f;
    return value < -limit ? -limit : value > limit ? limit : value;
}

int Held(int value, int limit)
{
    return value < -limit ? -limit : value > limit ? limit : value;
}

bool Within(float value, float limit)
{
    return value == value && fabsf(value) <= limit;
}

bool Within(unsigned int word, int limit)
{
    const int value = static_cast<int>(word);
    return value >= -limit && value <= limit;
}

// SK8_ONLINE_TRACE_FRAMES=1: the trick HUD's events sent and fed.
bool Tracing()
{
    static int tracing = -1;
    if (tracing < 0)
    {
        char value[8] = { 0 };
        tracing = GetEnvironmentVariableA("SK8_ONLINE_TRACE_FRAMES", value, sizeof(value)) != 0 && value[0] == '1' ? 1 : 0;
    }
    return tracing != 0;
}

Sk8::BE::TricksBackEnd *TricksBackEnd()
{
    return static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS));
}

// A trick's scoring key from this console's trick index (0: no trick).
unsigned __int64 TrickKey(int trickIndex)
{
    const Sk8::Score::TrickDatabase &database = TheTrickDatabase::Get();
    if (trickIndex < 0 || static_cast<unsigned int>(trickIndex) >= database.GetNumTricksInAttribulator())
        return 0;
    return database.FindKeyFromTrickIndex(static_cast<unsigned int>(trickIndex));
}

// This console's trick index of a scoring key: -1 for the scoring's no-trick, kUnknownTrick for a key it does not hold.
int TrickIndex(unsigned __int64 key)
{
    if (key == 0)
        return -1;
    const Sk8::Score::TrickDatabase &database = TheTrickDatabase::Get();
    const unsigned int index = database.FindTrickIndexFromKey(key);
    return index < database.GetNumTricksInAttribulator() ? static_cast<int>(index) : kUnknownTrick;
}

// The local skater's tick: PhysOutModule_Hud::Update's inputs, from its physics output.
void RecordHud(const Sk8::Physics::PhysOut *physOut)
{
    HudRecord &r = gWatch.localHud;
    const Sk8::Physics::PhysOut_Scoring2 *scoring2 = physOut->GetScoring2();
    unsigned int events = 0;
    unsigned int flags = r.flags & (kFlagConverted | kFlagJustLanded | kFlagSketchy);

    // A trick begun, else one converted to (as PhysOutModule_Hud::Update takes them).
    const Sk8::Quicklist<Sk8::Score::Scorable, 4> *tricks = &scoring2->GetTricksBegun();
    bool converted = false;
    if (tricks->GetNumEntries() == 0)
    {
        tricks = &scoring2->GetTricksConvertedTo();
        converted = true;
    }
    if (tricks->GetNumEntries() > 0)
    {
        r.trick = TrickKey(tricks->GetByIndex(0).GetTrickIndex());
        flags = converted ? flags | kFlagConverted : flags & ~kFlagConverted;
        events |= 1u << kEventTrick;
    }
    if (scoring2->GetSequenceBegun())
        events |= 1u << kEventSequenceBegun;
    if (scoring2->GetSequenceCompleted())
    {
        events |= 1u << kEventSequenceCompleted;
        r.finishedScore = static_cast<unsigned int>(Held(static_cast<int>(scoring2->GetFinishedSequenceScore()), kMostPoints));
        r.finishedTricks = scoring2->GetFinishedSequenceTrickCount() < 0xffff ? scoring2->GetFinishedSequenceTrickCount() : 0xffff;
        r.finishedTaps = scoring2->GetFinishedSequenceTappedTrickCount() < r.finishedTricks ? scoring2->GetFinishedSequenceTappedTrickCount() : r.finishedTricks;
    }
    if (scoring2->GetTricksEnded().GetNumEntries() > 0)
    {
        events |= 1u << kEventLanded;
        r.trickScore = Held(scoring2->GetTrickScore(), kMostPoints);
    }
    if (scoring2->GetWipeoutInterruptedTrick())
        events |= 1u << kEventInterrupted;
    if (scoring2->GetJustWipedOut())
        events |= 1u << kEventWipedOut;
    if (scoring2->GetJustReactivatedScoring())
        events |= 1u << kEventReactivated;
    if (scoring2->GetAirFinished())
    {
        events |= 1u << kEventAirFinished;
        const Sk8::Score::AirPeriodData &air = scoring2->GetAirFinishedData();
        flags = air.mJustLanded ? flags | kFlagJustLanded : flags & ~kFlagJustLanded;
        flags = air.mLandingWasSketchy ? flags | kFlagSketchy : flags & ~kFlagSketchy;
        r.heightGain = Held(air.mTotalHeightGain, kMostDistance);
    }
    for (int event = 0; event < kEventCount; ++event)
    {
        if ((events & (1u << event)) != 0)
            ++r.counts[event];
    }

    if (scoring2->GetIsInState_Air())
        flags |= kFlagInAir;
    if (GetPhysOutVar(physOut, Animation, IsRidingSwitch))
        flags |= kFlagSwitch;
    if (GetPhysOutVar(physOut, Animation, IsRidingFakie))
        flags |= kFlagFakie;
    if (GetPhysOutVar(physOut, Skeleton, IsWipeoutOver))
        flags |= kFlagWipeoutOver;
    if (GetPhysOutVar(physOut, Filtered, FilteredPhysicsState) == Sk8::Physics::FILTERED_PHYSICS_STATE_GROUND)
        flags |= kFlagOnGround;
    r.flags = flags;
    r.spins = Held(scoring2->GetAirPlayerSpin180Count(), kMostSpins);
    r.flips = Held(scoring2->GetAirPlayerNumFlips(), kMostFlips);
    r.multiplier = Held(scoring2->GetMomentumMeterMultiplier(), kMostMultiplier);
    r.sequenceScore = Held(scoring2->GetPreMultipliedHUDSequenceScore(), kMostPoints);
    r.momentumScore = Held(scoring2->GetMomentumMeterPoints(), kMostPoints);
    r.lineScore = Held(scoring2->GetLineScore(), kMostPoints);
    r.lineSeconds = Held(scoring2->GetLineTimerSeconds(), kMostSeconds);
    r.linePoints = Held(scoring2->GetLineTimerPoints(), kMostPoints);
    r.airDistance = Held(scoring2->GetAirHorizontalDistance(), kMostDistance);
    r.airHeight = Held(scoring2->GetAirHeightToPeak(), kMostDistance);
    r.airStep = Held(scoring2->GetAirTotalHeightGain(), kMostDistance);
    r.manualLength = Held(scoring2->GetManualLength(), kMostDistance);
    r.grindLength = Held(scoring2->GetCurrentGrindLength(), kMostDistance);
    r.powerslideLength = Held(scoring2->GetPowerslideLength(), kMostDistance);
    r.brokenBones = Held(GetPhysOutVar(physOut, Collision, SkeletonCollisionInfo).GetNumBrokenBones(), kMostBones);
    gWatch.hasLocalHud = true;
    if (Tracing() && events != 0)
        sk8pc::Logf("[online] trace hud out: events %02x trick %d spins %d multiplier %.1f sequence %d line %d\n", events,
                    tricks->GetNumEntries() > 0 ? tricks->GetByIndex(0).GetTrickIndex() : -1, r.spins, r.multiplier, r.sequenceScore, r.lineScore);
}

void EncodeHud(const HudRecord &r, unsigned int *words)
{
    words[kHudWordMark] = kHudMark;
    words[kHudWordTrickHigh] = static_cast<unsigned int>(r.trick >> 32);
    words[kHudWordTrickLow] = static_cast<unsigned int>(r.trick);
    words[kHudWordCounts] = (r.counts[0] << 24) | (r.counts[1] << 16) | (r.counts[2] << 8) | r.counts[3];
    words[kHudWordMoreCounts] = (r.counts[4] << 24) | (r.counts[5] << 16) | (r.counts[6] << 8) | r.counts[7];
    words[kHudWordFlags] = r.flags;
    words[kHudWordSpins] = static_cast<unsigned int>(r.spins);
    words[kHudWordFlips] = static_cast<unsigned int>(r.flips);
    words[kHudWordMultiplier] = Bits(r.multiplier);
    words[kHudWordSequenceScore] = static_cast<unsigned int>(r.sequenceScore);
    words[kHudWordMomentumScore] = static_cast<unsigned int>(r.momentumScore);
    words[kHudWordLineScore] = static_cast<unsigned int>(r.lineScore);
    words[kHudWordLineSeconds] = Bits(r.lineSeconds);
    words[kHudWordLinePoints] = static_cast<unsigned int>(r.linePoints);
    words[kHudWordAirDistance] = Bits(r.airDistance);
    words[kHudWordAirHeight] = Bits(r.airHeight);
    words[kHudWordAirStep] = Bits(r.airStep);
    words[kHudWordManualLength] = Bits(r.manualLength);
    words[kHudWordGrindLength] = Bits(r.grindLength);
    words[kHudWordPowerslideLength] = Bits(r.powerslideLength);
    words[kHudWordFinishedScore] = r.finishedScore;
    words[kHudWordFinishedCounts] = (r.finishedTricks << 16) | r.finishedTaps;
    words[kHudWordTrickScore] = static_cast<unsigned int>(r.trickScore);
    words[kHudWordHeightGain] = Bits(r.heightGain);
    words[kHudWordBrokenBones] = static_cast<unsigned int>(r.brokenBones);
}

// A received trick HUD record; false for a malformed one.
bool DecodeHud(const unsigned int *words, HudRecord &r)
{
    if (words[kHudWordMark] != kHudMark)
        return false;
    r.trick = (static_cast<unsigned __int64>(words[kHudWordTrickHigh]) << 32) | words[kHudWordTrickLow];
    for (int i = 0; i < 4; ++i)
    {
        r.counts[i] = static_cast<unsigned char>(words[kHudWordCounts] >> (24 - 8 * i));
        r.counts[4 + i] = static_cast<unsigned char>(words[kHudWordMoreCounts] >> (24 - 8 * i));
    }
    r.flags = words[kHudWordFlags];
    r.spins = static_cast<int>(words[kHudWordSpins]);
    r.flips = static_cast<int>(words[kHudWordFlips]);
    r.multiplier = Float(words[kHudWordMultiplier]);
    r.sequenceScore = static_cast<int>(words[kHudWordSequenceScore]);
    r.momentumScore = static_cast<int>(words[kHudWordMomentumScore]);
    r.lineScore = static_cast<int>(words[kHudWordLineScore]);
    r.lineSeconds = Float(words[kHudWordLineSeconds]);
    r.linePoints = static_cast<int>(words[kHudWordLinePoints]);
    r.airDistance = Float(words[kHudWordAirDistance]);
    r.airHeight = Float(words[kHudWordAirHeight]);
    r.airStep = Float(words[kHudWordAirStep]);
    r.manualLength = Float(words[kHudWordManualLength]);
    r.grindLength = Float(words[kHudWordGrindLength]);
    r.powerslideLength = Float(words[kHudWordPowerslideLength]);
    r.finishedScore = words[kHudWordFinishedScore];
    r.finishedTricks = words[kHudWordFinishedCounts] >> 16;
    r.finishedTaps = words[kHudWordFinishedCounts] & 0xffff;
    r.trickScore = static_cast<int>(words[kHudWordTrickScore]);
    r.heightGain = Float(words[kHudWordHeightGain]);
    r.brokenBones = static_cast<int>(words[kHudWordBrokenBones]);
    return (r.flags & ~static_cast<unsigned int>(kFlagsAll)) == 0 && Within(words[kHudWordSpins], kMostSpins) && Within(words[kHudWordFlips], kMostFlips)
           && Within(r.multiplier, kMostMultiplier) && r.multiplier >= 0.0f && Within(words[kHudWordSequenceScore], kMostPoints)
           && Within(words[kHudWordMomentumScore], kMostPoints) && Within(words[kHudWordLineScore], kMostPoints) && Within(r.lineSeconds, kMostSeconds)
           && Within(words[kHudWordLinePoints], kMostPoints) && Within(r.airDistance, kMostDistance) && Within(r.airHeight, kMostDistance)
           && Within(r.airStep, kMostDistance) && Within(r.manualLength, kMostDistance) && Within(r.grindLength, kMostDistance)
           && Within(r.powerslideLength, kMostDistance) && r.finishedScore <= static_cast<unsigned int>(kMostPoints) && r.finishedTaps <= r.finishedTricks
           && Within(words[kHudWordTrickScore], kMostPoints) && Within(r.heightGain, kMostDistance) && r.brokenBones >= 0 && r.brokenBones <= kMostBones;
}

void EncodeVisuals(const Visuals &v, unsigned int *words)
{
    words[kVisualWordMark] = kVisualsMark;
    words[kVisualWordFunMeter] = Bits(v.funMeter);
    words[kVisualWordHighSpeed] = Bits(v.highSpeed);
    words[kVisualWordFlags] = v.flags;
    words[kVisualWordTimeInWipeout] = Bits(v.timeInWipeout);
    words[kVisualWordBailValue] = Bits(v.bailValue);
    words[kVisualWordHeadImpactForce] = Bits(v.headImpactForce);
    words[kVisualWordTimeInRecovery] = Bits(v.timeInRecovery);
    words[kVisualWordHeadImpactTime] = Bits(v.headImpactTime);
    words[kVisualWordOutOfBounds] = Bits(v.outOfBounds);
}

// A received visual director record; false for a malformed one.
bool DecodeVisuals(const unsigned int *words, Visuals &v)
{
    if (words[kVisualWordMark] != kVisualsMark)
        return false;
    v.funMeter = Float(words[kVisualWordFunMeter]);
    v.highSpeed = Float(words[kVisualWordHighSpeed]);
    v.flags = words[kVisualWordFlags];
    v.timeInWipeout = Float(words[kVisualWordTimeInWipeout]);
    v.bailValue = Float(words[kVisualWordBailValue]);
    v.headImpactForce = Float(words[kVisualWordHeadImpactForce]);
    v.timeInRecovery = Float(words[kVisualWordTimeInRecovery]);
    v.headImpactTime = Float(words[kVisualWordHeadImpactTime]);
    v.outOfBounds = Float(words[kVisualWordOutOfBounds]);
    return (v.flags & ~static_cast<unsigned int>(kVisualFlagsAll)) == 0 && Within(v.funMeter, kMostFun) && Within(v.highSpeed, kMostDistance)
           && Within(v.timeInWipeout, kMostSeconds) && Within(v.bailValue, kMostDistance) && Within(v.headImpactForce, kMostDistance)
           && Within(v.timeInRecovery, kMostSeconds) && Within(v.headImpactTime, kMostDistance) && Within(v.outOfBounds, kMostDistance);
}

unsigned int EventsBetween(const HudRecord &before, const HudRecord &after)
{
    unsigned int events = 0;
    for (int event = 0; event < kEventCount; ++event)
    {
        if (before.counts[event] != after.counts[event])
            events |= 1u << event;
    }
    return events;
}

void PushStep(Follower &follower, const HudRecord &record, unsigned int events, bool afterGap)
{
    if (follower.stepCount == kMostSteps)
    {
        // Not read for a while (no simulation tick took the steps): the two oldest become one.
        follower.steps[1].events |= follower.steps[0].events;
        follower.steps[1].afterGap = true;
        memmove(&follower.steps[0], &follower.steps[1], (kMostSteps - 1) * sizeof(HudStep));
        --follower.stepCount;
    }
    HudStep &step = follower.steps[follower.stepCount++];
    step.record = record;
    step.events = events;
    step.afterGap = afterGap;
}

// One tick of PhysOutModule_Hud::Update's feed of the tricks back end (physics/output/modules/hud.cpp), from a remote
// player's record: its values, and those of its events `events` holds. The statistics are left out: they record
// nothing in an online game.
void Feed(int playerIndex, const HudRecord &r, unsigned int events)
{
    Sk8::BE::TricksBackEnd *tricksBackEnd = TricksBackEnd();
    if (tricksBackEnd == NULL)
        return;

    int trickIndex = -1;
    bool newTrick = false;
    if ((events & (1u << kEventTrick)) != 0)
    {
        trickIndex = TrickIndex(r.trick);
        newTrick = trickIndex != kUnknownTrick;
        if (!newTrick && !gWatch.loggedUnknownTrick)
        {
            sk8pc::Logf("[online] player %d did a trick this console's trick database does not hold (key %016llx): not shown\n", playerIndex, r.trick);
            gWatch.loggedUnknownTrick = true;
        }
    }
    if (newTrick)
    {
        if ((r.flags & kFlagConverted) == 0)
        {
            tricksBackEnd->SetSequenceSketchy(false);
            tricksBackEnd->SetConvertedTrick(false);
            gWatch.activeSpin = true;
        }
        else
            tricksBackEnd->SetConvertedTrick(true);
    }

    const bool sequenceBegun = (events & (1u << kEventSequenceBegun)) != 0;
    const bool sequenceCompleted = (events & (1u << kEventSequenceCompleted)) != 0;
    const bool airFinished = (events & (1u << kEventAirFinished)) != 0;
    const bool trickEnded = (events & (1u << kEventLanded)) != 0;
    const bool reactivated = (events & (1u << kEventReactivated)) != 0;
    const bool isInAir = (r.flags & kFlagInAir) != 0;
    const Sk8::BE::eTrickStance stance = (r.flags & kFlagSwitch) != 0 ? Sk8::BE::eTrickStance_Switch : Sk8::BE::eTrickStance_Regular;
    if (sequenceBegun)
    {
        gWatch.activeSpin = false;
        tricksBackEnd->NewSequenceStarted();
    }
    if (sequenceCompleted)
        tricksBackEnd->NewSequenceJustEnded();

    tricksBackEnd->SetLineTimeLeft(r.lineSeconds);
    tricksBackEnd->SetLineTimePoints(r.linePoints);
    tricksBackEnd->SetSequenceScoreMultiplier(r.multiplier);
    tricksBackEnd->SetSequenceScore(static_cast<unsigned int>(r.sequenceScore), false);
    tricksBackEnd->SetMomentumScore(r.momentumScore);
    tricksBackEnd->SetLineScore(static_cast<unsigned int>(r.lineScore));
    tricksBackEnd->SetAirDistance(r.airDistance);
    tricksBackEnd->SetAirHeight(r.airHeight);
    tricksBackEnd->SetAirStepHeight(r.airStep);
    tricksBackEnd->EnableAerialTrick(isInAir);
    tricksBackEnd->SetTrickStarted(newTrick);
    tricksBackEnd->SetManualLength(r.manualLength);
    tricksBackEnd->SetGrindDistance(r.grindLength);
    tricksBackEnd->SetPowerSlideLength(r.powerslideLength);
    tricksBackEnd->SetCurrentStance(stance);
    tricksBackEnd->SetIsFakie((r.flags & kFlagFakie) != 0);

    if (isInAir)
        tricksBackEnd->EnableAir(true);
    if (airFinished)
    {
        if ((r.flags & kFlagJustLanded) != 0)
            tricksBackEnd->SetSequenceSketchy((r.flags & kFlagSketchy) != 0);
        tricksBackEnd->EnableAir(false);
        if (r.heightGain < 0.0f)
            tricksBackEnd->SetDrop(-r.heightGain);
        tricksBackEnd->AirFinished();
    }

    if ((events & (1u << kEventInterrupted)) != 0)
    {
        tricksBackEnd->SetTrickLanded(Sk8::BE::eTrickCompletionStatus_Wipeout);
    }
    else
    {
        if (newTrick)
        {
            tricksBackEnd->SetCurrentTrick(trickIndex);
            if (sequenceBegun)
                tricksBackEnd->SetNewCurrentSequenceID();
        }
        if (isInAir)
        {
            // The first half turn of a spin with no trick shows as a trick of its own.
            if (!gWatch.activeSpin && r.spins != 0)
            {
                gWatch.activeSpin = true;
                tricksBackEnd->SetCurrentTrick(-1);
            }
            tricksBackEnd->SetBoardRollCount(0);
            tricksBackEnd->SetSkater180Count(r.spins);
            tricksBackEnd->SetSkaterFlipCount(r.flips);
        }
        if (trickEnded)
        {
            tricksBackEnd->SetTrickLanded(Sk8::BE::eTrickCompletionStatus_Success);
            tricksBackEnd->IncrementScore(static_cast<unsigned int>(r.trickScore));
        }
        if (sequenceCompleted)
        {
            tricksBackEnd->SetSequenceScore(r.finishedScore, true);
            tricksBackEnd->NewSequenceEnded();
            gWatch.activeSpin = false;
            tricksBackEnd->SetTricksInSequence(static_cast<unsigned short>(r.finishedTricks - r.finishedTaps));
        }
    }

    if (reactivated)
    {
        tricksBackEnd->SetCurrentStance(stance);
        tricksBackEnd->SetIsFakie((r.flags & kFlagFakie) != 0);
    }
    if ((events & (1u << kEventWipedOut)) != 0)
        tricksBackEnd->SetWipedOut(true);
    if ((r.flags & kFlagWipeoutOver) != 0 && !tricksBackEnd->GetIsWipeoutOver())
    {
        tricksBackEnd->SetIsWipeoutOver(true);
        tricksBackEnd->SetNumBonesBroken(r.brokenBones);
        const bool showMedicalBill = Sk8::BE::MissionBackEndManager::IsMissionInactive() &&
                                     static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME))->GetGameInfo().gameMode == Sk8::BE::CommonBackEnd::GM_SinglePlayer;
        tricksBackEnd->SetShouldShowMedicalBill(showMedicalBill);
    }
    if (tricksBackEnd->GetIsWipeoutOver())
    {
        tricksBackEnd->UpdateMedicalBill();
        tricksBackEnd->UpdateJackedOverlay();
        if ((r.flags & kFlagOnGround) != 0)
            tricksBackEnd->SetIsWipeoutOver(false);
    }
    if (reactivated)
        tricksBackEnd->SetReadyToScore(true);

    if (Tracing() && events != 0)
        sk8pc::Logf("[online] trace hud in: player %d events %02x trick %d spins %d multiplier %.1f sequence %d line %d\n", playerIndex, events, newTrick ? trickIndex : -1,
                    r.spins, r.multiplier, r.sequenceScore, r.lineScore);
}

// The watched player's ticks shown since the last simulation tick, each fed as that player's PhysOutModule_Hud::Update
// would; with none, its newest values (the HUD's once-a-tick pace).
void FeedFollowed(int playerIndex, const Follower &follower)
{
    if (follower.stepCount == 0)
    {
        if (follower.hasLast)
            Feed(playerIndex, follower.last, 0);
        return;
    }
    for (int s = 0; s < follower.stepCount; ++s)
    {
        const HudStep &step = follower.steps[s];
        if (step.afterGap && (step.events & kEndEvents) != 0 && (step.events & kStartEvents) != 0)
        {
            // Ticks between the two records were not shown: the ends go first, as a skater ends a trick before its next.
            Feed(playerIndex, step.record, step.events & kEndEvents);
            Feed(playerIndex, step.record, step.events & kStartEvents);
        }
        else
            Feed(playerIndex, step.record, step.events);
    }
}

// Places a visual style's record in the visual director frame as VDWriter does (each record after the one before,
// aligned): its data location, while it has one (positive), and the frame's length so far.
void Place(short &location, int &length, unsigned int size, unsigned int alignment, int count)
{
    if (location <= 0)
        return;
    const int padding = length % static_cast<int>(alignment) > 0 ? static_cast<int>(alignment) - length % static_cast<int>(alignment) : 0;
    location = static_cast<short>(length + padding);
    length += padding + static_cast<int>(size) * count;
}

// The data locations of a visual director frame whose records changed, in VDWriter::WriteData's order.
void PlaceRecords(VD::VD_ReplayHeader &header)
{
    int length = sizeof(VD::VD_ReplayHeader);
    short *styles = header.mNonPBDataLocation;
    Place(styles[VD::kVS_Bail], length, sizeof(VD::VD_BailInfo), __alignof(VD::VD_BailInfo), 1);
    Place(styles[VD::kVS_OutOfBounds], length, sizeof(VD::VD_OutOfBoundsInfo), __alignof(VD::VD_OutOfBoundsInfo), 1);
    Place(styles[VD::kVS_RaceGates], length, sizeof(VD::VD_RaceGatesInfo), __alignof(VD::VD_RaceGatesInfo), 1);
    Place(styles[VD::kVS_SpotGates], length, sizeof(VD::VD_SpotGatesInfo), __alignof(VD::VD_SpotGatesInfo), 1);
    Place(styles[VD::kVS_ChallengeBoundaries], length, sizeof(VD::VD_BoxInfo), __alignof(VD::VD_BoxInfo), header.mNumChallengeBoundaries);
    Place(styles[VD::kVS_FollowMeTargets], length, sizeof(VD::VD_BoxInfo), __alignof(VD::VD_BoxInfo), header.mNumFollowMeTargets);
    Place(styles[VD::kVS_SignUps], length, sizeof(VD::VDWriter_Signup), __alignof(VD::VDWriter_Signup), header.mNumSignups);
    Place(styles[VD::kVS_Obstacles], length, sizeof(VD::VDWriter_TransformInfo), __alignof(VD::VDWriter_TransformInfo), header.mNumObstacles);
    Place(styles[VD::kVS_Challenge], length, sizeof(VD::VD_ChallengeInfo), __alignof(VD::VD_ChallengeInfo), 1);
    for (int pb = VD::kVS_First_PB; pb < VD::kVS_Num_PB; ++pb)
        Place(header.mPBDataLocation[pb], length, sizeof(VD::VD_PersonalBestInfo), __alignof(VD::VD_PersonalBestInfo), 1);
}

} // namespace

unsigned int LocalHud(unsigned int *words)
{
    if (!gWatch.hasLocalHud)
        return 0;
    EncodeHud(gWatch.localHud, words);
    return kHudWords;
}

unsigned int LocalVisuals(unsigned int *words)
{
    if (!gWatch.hasLocalVisuals)
        return 0;
    EncodeVisuals(gWatch.localVisuals, words);
    return kVisualWords;
}

void TakeRemoteRecords(int playerIndex, const unsigned int *words, unsigned int count, unsigned int tick, bool shown)
{
    if (playerIndex < 0 || playerIndex >= Sk8::PLAYER_GHOST)
        return;
    Follower &follower = gWatch.remotes[playerIndex];
    if (!shown)
    {
        // A skater that shows again starts from its state then.
        follower.hasLast = false;
        follower.stepCount = 0;
        follower.hasVisuals = false;
        return;
    }
    bool visuals = false;
    for (unsigned int at = 0; at < count;)
    {
        if (words[at] == kHudMark && count - at >= kHudWords)
        {
            HudRecord record;
            if (DecodeHud(words + at, record))
            {
                if (!follower.hasLast)
                    sk8pc::Logf("[online] skater %d's trick HUD records in\n", playerIndex);
                const unsigned int events = follower.hasLast ? EventsBetween(follower.last, record) : 0;
                PushStep(follower, record, events, follower.hasLast && tick - follower.lastTick > 1);
                follower.last = record;
                follower.lastTick = tick;
                follower.hasLast = true;
            }
            at += kHudWords;
        }
        else if (words[at] == kVisualsMark && count - at >= kVisualWords)
        {
            visuals = DecodeVisuals(words + at, follower.visuals);
            at += kVisualWords;
        }
        else
            break;
    }
    follower.hasVisuals = visuals;
}

void ForgetRecords()
{
    gWatch = NewWatchState();
}

void HudUpdate(int updateMask)
{
    if (!ReplayFramesOn())
        return;
    const Sk8::SkaterManager &skaters = Sk8::TheSimulation::Get().GetSkaterManager();
    const int own = Sk8::Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();
    // This console's own skater, for its frames: where the module updates it.
    const Sk8::Actor *ownSkater = own >= 0 && own < Sk8::PLAYER_GHOST ? skaters.FindByIndex(own) : NULL;
    if (ownSkater != NULL && (ownSkater->GetFlags() & updateMask) != 0)
        RecordHud(ownSkater->GetPhysOut());
    if ((updateMask & Sk8::FLAG_Simulation) == 0)
        return;

    // The skater the HUD follows: the local one, which a challenge's camera switch makes the player it watches.
    const int local = skaters.GetLocalIndex();
    const int followed = skaters.GetLocal() == NULL && local >= 0 && local < Sk8::PLAYER_GHOST && local != own ? local : -1;
    if (followed != gWatch.hudFollowed)
    {
        if (followed >= 0)
            sk8pc::Logf("[online] the trick HUD follows player %d's skater\n", followed);
        else
            sk8pc::Logf("[online] the trick HUD follows this console's skater again\n");
        gWatch.hudFollowed = followed;
        gWatch.activeSpin = false;
        // The trick display starts over for the skater it follows now, as at a respawn.
        if (Sk8::BE::TricksBackEnd *tricksBackEnd = TricksBackEnd())
            tricksBackEnd->Reset();
        TheFrontEndManager::Get().GetTrickDisplayManager().Reset();
    }
    for (int i = 0; i < Sk8::PLAYER_GHOST; ++i)
    {
        Follower &follower = gWatch.remotes[i];
        if (i == followed)
            FeedFollowed(i, follower);
        follower.stepCount = 0;
    }
}

void SubmitVisuals(void *header, void *bail, void *outOfBounds)
{
    if (!ReplayFramesOn())
        return;
    VD::VD_ReplayHeader &frame = *static_cast<VD::VD_ReplayHeader *>(header);
    VD::VD_BailInfo &bailInfo = *static_cast<VD::VD_BailInfo *>(bail);
    VD::VD_OutOfBoundsInfo &outOfBoundsInfo = *static_cast<VD::VD_OutOfBoundsInfo *>(outOfBounds);

    // What the visual director made of this console's own skater (the local one; while it watches another player its
    // own, CameraSkater), for its frames.
    // The fun meter and the speed move a little every tick: they go in steps finer than the look shows, which the frames'
    // coding sends only when they change.
    Visuals &own = gWatch.localVisuals;
    memset(&own, 0, sizeof(own));
    own.funMeter = floorf(Held(frame.mFunMeter._value, kMostFun) * 1024.0f + 0.5f) / 1024.0f;
    own.highSpeed = floorf(Held(frame.mHighSpeed._value, kMostDistance) * 64.0f + 0.5f) / 64.0f;
    if (frame.mNonPBDataLocation[VD::kVS_Bail] > 0)
    {
        own.flags |= kVisualBail | (bailInfo.mIsInRecoveryState ? kVisualInRecovery : 0);
        own.timeInWipeout = Held(bailInfo.mTimeInWipeout, kMostSeconds);
        own.bailValue = Held(bailInfo.mNormalizedBailValue, kMostDistance);
        own.headImpactForce = Held(bailInfo.mHeadImpactForce, kMostDistance);
        own.timeInRecovery = Held(bailInfo.mTimeInWipeoutRecoveryState, kMostSeconds);
        own.headImpactTime = Held(bailInfo.mNormalizedHeadImpactTime, kMostDistance);
    }
    if (frame.mNonPBDataLocation[VD::kVS_OutOfBounds] > 0)
    {
        own.flags |= kVisualOutOfBounds;
        own.outOfBounds = Held(outOfBoundsInfo.mNormalizedAmountOutOfBoundsValue, kMostDistance);
    }
    gWatch.hasLocalVisuals = true;

    const int watched = WatchedPlayer();
    const bool shows = watched >= 0 && gWatch.remotes[watched].hasVisuals;
    if ((shows ? watched : -1) != gWatch.screenFollowed)
    {
        if (shows)
            sk8pc::Logf("[online] the screen's look follows player %d's skater\n", watched);
        else
            sk8pc::Logf("[online] the screen's look follows this console's skater again\n");
        gWatch.screenFollowed = shows ? watched : -1;
    }
    if (!shows)
        return;

    // The watched player's: its fun meter and speed, its bail, its out of bounds (or the watcher's own replay of the
    // graph's boundary effect, the further).
    const Visuals &shown = gWatch.remotes[watched].visuals;
    frame.mFunMeter._value = shown.funMeter;
    frame.mHighSpeed._value = shown.highSpeed;
    frame.mNonPBDataLocation[VD::kVS_Bail] = (shown.flags & kVisualBail) != 0 ? 1 : -1;
    if ((shown.flags & kVisualBail) != 0)
    {
        bailInfo.mTimeInWipeout = shown.timeInWipeout;
        bailInfo.mNormalizedBailValue = shown.bailValue;
        bailInfo.mHeadImpactForce = shown.headImpactForce;
        bailInfo.mTimeInWipeoutRecoveryState = shown.timeInRecovery;
        bailInfo.mNormalizedHeadImpactTime = shown.headImpactTime;
        bailInfo.mIsInRecoveryState = (shown.flags & kVisualInRecovery) != 0 ? 1 : 0;
    }
    if ((shown.flags & kVisualOutOfBounds) != 0)
    {
        if (frame.mNonPBDataLocation[VD::kVS_OutOfBounds] <= 0 || outOfBoundsInfo.mNormalizedAmountOutOfBoundsValue < shown.outOfBounds)
            outOfBoundsInfo.mNormalizedAmountOutOfBoundsValue = shown.outOfBounds;
        frame.mNonPBDataLocation[VD::kVS_OutOfBounds] = 1;
    }
    PlaceRecords(frame);
}

} // namespace Sk8Online
