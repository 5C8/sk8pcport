// port/online/game/turns.cpp - online challenges run by one console and replayed by the others (docs/online/README.md,
// "Online challenges").
//
// The original's consoles each ran every skater (lockstep), so each ran the challenge's state graph on the same messages
// in the same ticks: every console's graph took every player's tricks. Here each console simulates its own skater only.
// The online challenges' graphs (S.K.A.T.E., Spot Battle, Best Trick, Jam, Death Race, Spot Race; one graph a mode)
// read which player is local only to place and film skaters and for their texts and HUD (Online.GetLocalPlayerID and
// vars.LocalPlayer*): their states, timers and variables follow their messages alone, every player's state kept by
// player. So one console runs the graph (the sequencer) and the others replay what it did:
//
// - In a turn-based game (S.K.A.T.E., Spot Battle) the console of the player whose turn it is, which holds that player's
//   skater: the one the S.K.A.T.E. mission has active (Skate.UpdateCurrentPlayerIndex: the leader setting a trick, then
//   each follower copying it), and in a Spot Battle the one each turn's setup names (HUD.SetActivePlayerIndex,
//   challenge_setup).
// - Where every player plays at once (Best Trick, Jam, the races) the first player's console, all game long. Each
//   player's events carry what the natives answer about that player then on its own console (its tick, its copies of
//   the graph's timers, its skater's trick state), so a race time or a trick's spot check is the player's own. The
//   sequencer holds its own expiries of the graph's timers until every other competitor's copy of the timer has run
//   out where that player's skater shows here, however slow that player's clock: every competitor paces the round, and
//   what a player did before its own clock ran out counts, what it did after does not. Each console's HUD shows its own
//   clock (the Skate 2 PC port's display_lead).
//
// No console assumes another runs at its speed (a game that cannot keep 60 ticks a second runs slower), and nothing here
// waits on wall-clock time: another player's pieces wait for its skater to show their ticks here (its playout follows
// its own pace and, when its frames stop, stands at its newest one); a held expiry stops waiting only for a player who
// left, or whose copy is overdue by the timer's run in that player's own ticks (ReleaseTimers). In a turn-based game a
// watcher's copies of the graph's timers, the HUD's countdown among them, follow the turn player's clock as its skater
// shows here (ScriptTimersUpdate), as the Skate 2 PC port's round runs on the turn player's ticks: a slower turn
// player's turn and countdown are slower on every console.
//
// - The running console (the sequencer) delivers its own messages to the graph, and the other players' skater events
//   (tricks, airs, sequences, wipeouts, trigger volumes), which their consoles send it, once their skaters show them
//   here. Each tick it sends what it delivered, and what the natives whose answers differ between consoles answered
//   meanwhile (the skaters' physics, presence and timers), as a group.
// - The others (watchers) deliver none of their own messages to the graph: they replay the groups, one a tick, once
//   the sequencer's skater shows that tick here, the natives answering as the sequencer's did. Their own skater's
//   events go to the sequencer; their own timer, HUD and NIS messages wait, and the sequencer's copies replace them.
// - The turn passes inside a group (the graph makes another player active). The console that replays that group runs
//   the graph from its next tick, first delivering its own events and messages the old sequencer did not.
//
// A tick's challenge queue flush runs every state change its messages ask for (cEventChangeState is on the same queue),
// so a group is complete in itself. The graph's own timers are numbered by the graph (ScriptTimerId): a timer has the
// same ID on every console. A group carries the graph's state when it began: a watcher replays it only in that state.

#include "online_hooks.h"
#include "turns.h"

#include "hub/hub_internal.h"
#include "sk1net.h"

#include "be/be.h"
#include "be/be_players.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_skatemission.h"
#include "challenge/challengesystem.h"
#include "challenge/lua/luabindutil.h"
#include "challenge/lua/luamessagedeliveryinfo.h"
#include "challenge/lua/luapostoffice.h"
#include "challenge/lua/luastatemanager.h"
#include "challenge/online/challengeonlinemanager.h"
#include "challenge/sk8challengesystem.h"
#include "challenge/stategraph/activity.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgaircompleted.h"
#include "generated/eventsys/messages/cmsgboundarytriggered.h"
#include "generated/eventsys/messages/cmsgchallengeassetloadcomplete.h"
#include "generated/eventsys/messages/cmsgfinalresultsready.h"
#include "generated/eventsys/messages/cmsghudcomplete.h"
#include "generated/eventsys/messages/cmsghudcontinue.h"
#include "generated/eventsys/messages/cmsghudloaded.h"
#include "generated/eventsys/messages/cmsghudretry.h"
#include "generated/eventsys/messages/cmsgloadingcomplete.h"
#include "generated/eventsys/messages/cmsgnischallengenotify.h"
#include "generated/eventsys/messages/cmsgniscomplete.h"
#include "generated/eventsys/messages/cmsgplayerdisconnected.h"
#include "generated/eventsys/messages/cmsgpostchallengedisplayexit.h"
#include "generated/eventsys/messages/cmsgsequencecomplete.h"
#include "generated/eventsys/messages/cmsgskatercreated.h"
#include "generated/eventsys/messages/cmsgtimerexpired.h"
#include "generated/eventsys/messages/cmsgtrickcomplete.h"
#include "generated/eventsys/messages/cmsgtriggerentercollision.h"
#include "generated/eventsys/messages/cmsgtriggerexitcollision.h"
#include "generated/eventsys/messages/cmsgwipeout.h"
#include "generated/eventsys/messages/cmsgabandonchallenge.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_scoring2.h"
#include "score/score2/types/scorable.h"
#include "score/scoringinterface.h"
#include "score/trickpattern.h"
#include "scaffold/util/stringhash.h"
#include "sim/sim.h"
#include "sk8pc/log.h"

#include "lua.h"
extern "C" {
#include "lauxlib.h"
}

#include <cstddef>
#include <deque>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <utility>
#include <vector>

// The messages' Lua tables (generated/eventsys/messages/messagedefs.cpp).
void cMsgTimerExpired_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgTriggerEnterCollision_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgTriggerExitCollision_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgWipeout_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgTrickComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgSequenceComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgAirCompleted_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgHUDComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgHUDLoaded_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgNISChallengeNotify_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgPlayerDisconnected_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgFinalResultsReady_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgPostChallengeDisplayExit_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgNISComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgBoundaryTriggered_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgHUDContinue_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgHUDRetry_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgLoadingComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgChallengeAssetLoadComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);
void cMsgSkaterCreated_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);

namespace Sk8Online {

namespace {

// The graph's timers' IDs: past every ID the timer manager's own count reaches, and below 2^24, which the scripts'
// numbers (floats) hold exactly. A timer's ID is the place a handler made it (the group it was made in, the function and
// the line of the call, how many timers that place made in the group), hashed: every console that runs or replays the
// group gives a timer the same ID, and a timer only one console makes (a branch on the local player: a racer's own gate
// and spectate timers) has its own place, so it moves no other timer's ID.
const int kTimerBase = 0x00800000;
// The stream's pieces.
const unsigned char kPieceGroup = 1;
const unsigned char kPieceEvent = 2;
const unsigned char kPieceTimer = 3;        // a competitor's own copy of a graph timer ran out (simultaneous games)
const unsigned char kNoPlayer = 0xFF;
const int kPlayers = Sk8::Net::MAX_GAME_PLAYERS;
// A group whose state the watcher's graph has not reached this long (ms) after it arrived is logged.
const unsigned long long kStuckMs = 10000;
const unsigned int kMostTricks = 4;
// The graph's timers an event's snapshot carries, newest first.
const unsigned int kMostTimers = 8;
// A held timer expiry waits for every other competitor's own expiry of the timer, however slow its clock: past the
// timer's run and this many more of that competitor's ticks without it (its copy never made, or gone), it waits no more.
const unsigned int kHoldMarginTicks = 300;
// The graph timers' runs kept (ScriptTimerStarts), newest last.
const size_t kMostDurations = 64;
// A watcher's copies of the graph's timers catch up with the turn player's clock by at most this many ticks a tick.
const int kMostTimerSteps = 4;
// The timer expiries kept of each other player.
const size_t kMostNotices = 128;
// The states a group carries that its console's graph entered in its tick.
const size_t kMostPathStates = 16;

// The messages the graph takes.
enum Kind
{
    kTimerExpired,
    kTriggerEnter,
    kTriggerExit,
    kWipeout,
    kTrickComplete,
    kSequenceComplete,
    kAirCompleted,
    kHUDComplete,
    kHUDLoaded,
    kNISNotify,
    kPlayerDisconnected,
    kFinalResultsReady,
    kPostChallengeDisplayExit,
    kNISComplete,
    kBoundaryTriggered,
    kHUDContinue,
    kHUDRetry,
    kLoadingComplete,
    kChallengeAssetLoadComplete,
    kSkaterCreated,
    kHostEnd,                   // PC: the host's End Challenge, where the console that runs the game ended the battle
    kAbandon,
    kOther
};

const char *const kKindNames[] = { "timer", "trigger enter", "trigger exit", "wipeout", "trick", "sequence", "air", "HUD complete", "HUD loaded",
                                   "NIS notify", "player disconnected", "final results", "post-challenge exit", "NIS complete",
                                   "boundary", "HUD continue", "HUD retry", "loading complete", "assets loaded", "skater created",
                                   "host's end", "abandon", "other" };

// PC: a Spot Battle under Infinite Rounds reads this for its rounds (self.NumRounds): no last round comes.
const float kEndlessRounds = 1.0e9f;

// PC: the host's End Challenge in the graph (EndSpotBattle), the shipped script's own ends: the turn's or the
// countdown's timers go (no expiry of theirs queued this tick ends a turn after it) and the battle changes to
// post_skate, where a Spot Battle's last turn or round goes (its results, then challenge_teardown). Before the first
// turn (the setup, the flyby, the first countdown: ChallengeManager.ChallengeStart has not run) the end waits, and the
// function says so with 0; a battle ending already gets -1. A timer's variable keeps -1 (no timer's ID) rather than nil:
// a disconnect's handler later in the tick resets the countdown by it.
const char kEndSource[] =
    "function pc_end_spot_battle(self, state, vars)\n"
    "    if state == \"challenge_setup\" then\n"
    "        if vars.ActiveSkaterIdx == 1 and vars.CurrentRound == 1 then\n"
    "            return 0\n"
    "        end\n"
    "        if vars.CDTimerID ~= nil then\n"
    "            ChallengeTimer.RemoveCountdownTimer(vars.CDTimerID)\n"
    "            vars.CDTimerID = -1\n"
    "        end\n"
    "    elseif state == \"entered_trick_boundary\" then\n"
    "        if vars.TurnTimerID ~= nil then\n"
    "            ChallengeTimer.RemoveCountdownTimer(vars.TurnTimerID)\n"
    "            vars.TurnTimerID = -1\n"
    "        end\n"
    "        if vars.OOBTimer ~= nil then\n"
    "            ChallengeTimer.RemoveCountdownTimer(vars.OOBTimer)\n"
    "            vars.OOBTimer = -1\n"
    "        end\n"
    "        if vars.WipeToolTimer ~= nil then\n"
    "            ChallengeTimer.RemoveCountdownTimer(vars.WipeToolTimer)\n"
    "            vars.WipeToolTimer = -1\n"
    "        end\n"
    "        if vars.DCToolTimer ~= nil then\n"
    "            ChallengeTimer.RemoveCountdownTimer(vars.DCToolTimer)\n"
    "            vars.DCToolTimer = -1\n"
    "        end\n"
    "    elseif state == \"post_skate\" or state == \"challenge_teardown\" or state == \"complete\" then\n"
    "        return -1\n"
    "    else\n"
    "        return 0\n"
    "    end\n"
    "    ChangeState(\"post_skate\")\n"
    "    return 1\n"
    "end\n";

// A message as the stream carries it: its fields by kind.
struct Message
{
    unsigned char kind;
    unsigned char player;       // a skater event's player, else kNoPlayer
    unsigned int number;        // a skater event's number among its player's
    int ints[8];
    unsigned long long volumes[2];
};

// The sequence a skater completed (Trick.SetPatternLastSequence), its tricks by index.
struct Sequence
{
    bool completed;
    int stored;
    unsigned int count;
    unsigned int tricks[kMostTricks];
};

// A graph timer a console holds: its ID and its time (seconds: a countup's run, a countdown's left).
struct TimerValue
{
    int id;
    bool countup;
    float time;
};

// What the physics, tick and timer natives answer about a skater at one of its events: its own console's values then.
struct Snapshot
{
    bool valid;                     // the skater's physics were there
    int air180;
    bool startedSwitched;
    bool validLaunch;
    bool regular;
    bool matched[Sk8::Challenge::eSkateChallengeType_Count];
    Sequence sequence;
    int gameTick;                   // Time.GetVisualGameTick
    bool inAir;                     // Trick.IsSkaterInAir
    bool inAirOrGrinding;           // Trick.IsSkaterInAirOrGrinding
    bool inSequence;                // Trick.IsInSequence
    bool doingTrick;                // Trick.IsDoingTrick
    unsigned int trickTypes;        // Trick.IsDoingTrickType: a bit an ETrickType
    bool airGrab;                   // Trick.GetCompletedAirGrabOccured
    bool trickPattern;              // Trick.MatchedPattern
    unsigned int timerCount;        // ChallengeTimer.GetCountupTime and GetCountdownTime
    TimerValue timers[kMostTimers];
};

struct Answer
{
    unsigned char native;
    unsigned int bits;
};

struct Group
{
    unsigned char sender;
    unsigned int number;
    unsigned int tick;
    unsigned int state;
    unsigned long long arrived;
    std::vector<Message> messages;
    std::vector<Answer> answers;
    std::vector<int> timersMade;                // the graph's timers the sequencer made in it
    std::vector<unsigned int> path;             // the states its graph entered in it, in order (stringhash32 of their names)
    bool localEnd;                              // it carried a challenge's end, which each console delivers itself
};

struct Event
{
    unsigned int tick;
    unsigned long long arrived;
    Message message;
    Snapshot snapshot;
};

// A sequencer's own expiry of a graph timer, held for the other competitors' (simultaneous games).
struct Held
{
    Message message;
    unsigned int tick;              // this console's
    unsigned int ticks;             // the stream's updates here when it was held
    unsigned int gameTick;          // this console's simulation tick then
    unsigned int duration;          // the timer's run, in ticks (0: not known)
    double from[kPlayers];          // each other competitor's moment shown then (-1: not shown)
    bool overdue[kPlayers];         // the competitor's copy is taken as run out without its expiry (logged)
};

// Another competitor's expiry of its copy of a graph timer, at its tick.
struct Notice
{
    int timer;
    unsigned int tick;
    unsigned long long arrived;
};

struct Turns
{
    ChallengeRuntime::cActivity *activity;      // the graph run under the stream, NULL when none
    Sk8::Challenge::eChallengeTypes type;       // its type
    bool simultaneous;                          // every player plays at once: the first player's console runs it
    unsigned long long key;
    unsigned int state;                         // its state's name hash
    int localPlayer;
    int activePlayer;                           // the S.K.A.T.E. mission's
    bool sequencer;
    bool dispatching;
    int handlers;                               // the graph's handlers running
    bool replaying;
    unsigned int replayNumber;                  // the group it replays (its number, for the log)
    std::vector<unsigned int> replayPath;       // the states that group's console's graph entered in it
    size_t pathTaken;                           // how many of them this console's graph entered replaying it
    unsigned int pathStrays;                    // the states it entered that the group's console's graph did not
    bool replayLocalEnd;                        // the group carried a challenge's end
    // A watcher: a timer only it made (localTimers) ran out and its handlers run; the states they asked for
    // (stringhash32), which its game does not enter (ScriptStateAllowed).
    bool ownTimerHandler;
    std::vector<unsigned int> ownTimerStates;
    std::deque<Answer> answers;                 // a watcher's, from the group it replays
    unsigned int mismatches;
    Group recording;                            // a sequencer's, this tick
    unsigned int groupsSent;
    unsigned int groupsReplayed;
    std::deque<Group> groups;                   // received, not replayed
    unsigned int stuckLogged;
    unsigned int eventsMade;
    std::deque<Event> ownEvents;                // a watcher's own skater events, sent, not yet delivered
    std::deque<Event> events[kPlayers];         // the other players' skater events, received
    unsigned int delivered[kPlayers];           // each player's newest event the graph took
    std::deque<Message> waiting;                // a watcher's own other messages, not delivered
    std::vector<Message> credits;               // delivered from the stream before the own copy came
    std::vector<int> replayedTimers;            // timers the stream expired before this console's copy did
    Snapshot snapshots[kPlayers];               // each other player's skater at its newest event delivered
    const Snapshot *eventSnapshot;              // the event being delivered, its player's
    int eventPlayer;
    int timers;
    unsigned int ticks;
    unsigned int groupNumber;                   // the newest group's number, sent or replayed (they go on across turns)
    unsigned int timerContext;                  // the group whose timers are made now, 0 for none
    std::vector<std::pair<unsigned long long, unsigned int> > siteCounts;   // timers each place made in it
    std::deque<int> created;                    // the graph's timers this console made, newest last
    std::vector<int> madeThisTick;              // a watcher's timers made replaying this tick's group
    std::vector<int> replayedMade;              // the timers the sequencer made in that group
    std::vector<int> localTimers;               // a watcher's timers only it made (a branch on its own player)
    std::deque<Held> held;                      // a sequencer's held timer expiries (simultaneous games)
    std::deque<Event> ownHeld;                  // its own skater's events after a held expiry
    std::vector<Notice> notices[kPlayers];      // the other competitors' timer expiries
    std::vector<std::pair<int, unsigned int> > durations;   // the graph timers' runs, in ticks
    // A watcher of a turn-based game: its copies of the graph's timers follow the turn player's clock as its skater
    // shows here (ScriptTimersUpdate), as the round does.
    int pacer;                                  // the player whose clock they follow (-1: none yet)
    bool paced;                                 // pacedTick is that player's tick the copies stand at
    unsigned int pacedTick;
    int timerSteps;                             // the ticks they go this update
    unsigned int pacedUpdates;                  // for the log: updates paced, and the ticks they went
    unsigned int pacedSteps;
    // PC: the host's Challenge Options and End Challenge (a Spot Battle's).
    bool infiniteRounds;                        // the battle has no last round (the room's option as it started)
    bool ended;                                 // the host's end is in the stream (run here, or replayed)
    char stateName[48];                         // the graph's state (state, its hash)
};

Turns gTurns;
// PC: the host's End Challenge came (SK1NET_EVENT_CHALLENGE_ENDED) and is not in the stream yet: the console that runs
// the game puts it there. The next reset forgets it (it was the last challenge's).
bool gEndAsked = false;
// A message this file routes itself (a replayed one, another player's event, a late one) is the graph's alone.
bool gRouting = false;
// The stream's pieces that came before this console's graph ran (the challenge's first groups).
std::deque<std::vector<unsigned char> > gEarly;

bool Contains(const std::vector<int> &values, int value)
{
    for (size_t i = 0; i < values.size(); ++i)
    {
        if (values[i] == value)
            return true;
    }
    return false;
}

// Removes a value: whether it was there.
bool Take(std::vector<int> &values, int value)
{
    for (std::vector<int>::iterator it = values.begin(); it != values.end(); ++it)
    {
        if (*it == value)
        {
            values.erase(it);
            return true;
        }
    }
    return false;
}

// TEST ONLY: SK8_ONLINE_TEST_SKIP_TRANSITION=<n> leaves out, once, the timer expiry of the n-th replayed group in which
// the game there changed state on a timer: this console's game misses the change, as a branch that went another way here
// would.
bool TestSkipTransition()
{
    static int left = -1;
    if (left < 0)
    {
        const char *value = getenv("SK8_ONLINE_TEST_SKIP_TRANSITION");
        left = value != NULL ? atoi(value) : 0;
        if (left < 0)
            left = 0;
    }
    if (left == 0)
        return false;
    return --left == 0;
}

// TEST ONLY: SK8_ONLINE_TEST_OTHER_NUMBER=<n> numbers the n-th timer this console makes replaying a group otherwise than
// the group's console did, as a timer whose number went apart here would be.
bool TestOtherNumber()
{
    static int left = -1;
    if (left < 0)
    {
        const char *value = getenv("SK8_ONLINE_TEST_OTHER_NUMBER");
        left = value != NULL ? atoi(value) : 0;
        if (left < 0)
            left = 0;
    }
    if (left == 0)
        return false;
    return --left == 0;
}

unsigned int Hash(const char *name)
{
    unsigned int hash = 2166136261u;
    for (; name != NULL && *name; ++name)
        hash = (hash ^ static_cast<unsigned char>(*name)) * 16777619u;
    return hash;
}

Sk8::BE::PlayersBackEnd *Players()
{
    return static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
}

bool Present(int player)
{
    if (player < 0 || player >= kPlayers)
        return false;
    const Sk8::BE::PlayersBackEnd *players = Players();
    return players->GetPlayerType(player) != Sk8::BE::PT_None && players->GetPlayerPeerID(player) > 0 && !players->GetPlayerIsDisconnected(player);
}

int PlayerOfUser(unsigned long long userId)
{
    const Sk8::BE::PlayersBackEnd *players = Players();
    for (int player = 0; player < kPlayers; ++player)
    {
        if (players->GetPlayerType(player) != Sk8::BE::PT_None && static_cast<unsigned long long>(players->GetPlayerPeerID(player)) == userId)
            return player;
    }
    return -1;
}

// The console that runs the graph: the active player's, or the first player's while that one is gone.
int Driver()
{
    if (Present(gTurns.activePlayer))
        return gTurns.activePlayer;
    for (int player = 0; player < kPlayers; ++player)
    {
        if (Present(player))
            return player;
    }
    return gTurns.localPlayer;
}

Sk1NetClient *Client()
{
    Hub *hub = TheHub();
    return hub != NULL ? hub->Client() : NULL;
}

unsigned int LocalTick()
{
    Sk1NetClient *client = Client();
    return client != NULL ? sk1net_local_tick(client) : 0;
}

// The online challenges (every online challenge of a mode runs the mode's one graph), and those that take turns.
bool Streamed(Sk8::Challenge::eChallengeTypes type)
{
    switch (type)
    {
        case Sk8::Challenge::eChallengeTypes_SKATE:
        case Sk8::Challenge::eChallengeTypes_SKATE_Multi:
        case Sk8::Challenge::eChallengeTypes_OwnTheSpot:
        case Sk8::Challenge::eChallengeTypes_BestTrick:
        case Sk8::Challenge::eChallengeTypes_Jam:
        case Sk8::Challenge::eChallengeTypes_DeathRace:
        case Sk8::Challenge::eChallengeTypes_SpotRace:
            return true;
        default:
            return false;
    }
}

bool TakesTurns(Sk8::Challenge::eChallengeTypes type)
{
    return type == Sk8::Challenge::eChallengeTypes_SKATE || type == Sk8::Challenge::eChallengeTypes_SKATE_Multi
           || type == Sk8::Challenge::eChallengeTypes_OwnTheSpot;
}

// The graph to run under the stream: the running main challenge of an online game.
ChallengeRuntime::cActivity *Candidate()
{
    Hub *hub = TheHub();
    if (!Enabled() || hub == NULL || hub->Game() == NULL || !Sk8::TheSimulation::Get().IsNetworkGame())
        return NULL;
    ChallengeRuntime::cActivity *main = Sk8::TheSimulation::Get().GetChallengeSys().GetActivityManager().GetMainChallenge();
    if (main == NULL || !main->IsRunning())
        return NULL;
    return Streamed(main->ChallengeType()) ? main : NULL;
}

// The log lines' name of the game under the stream (its type is kept: the graph may be gone when the game ends).
const char *Label()
{
    switch (gTurns.type)
    {
        case Sk8::Challenge::eChallengeTypes_SKATE:
        case Sk8::Challenge::eChallengeTypes_SKATE_Multi: return "S.K.A.T.E.";
        case Sk8::Challenge::eChallengeTypes_OwnTheSpot: return "Spot Battle";
        case Sk8::Challenge::eChallengeTypes_BestTrick: return "Best Trick";
        case Sk8::Challenge::eChallengeTypes_Jam: return "Jam";
        case Sk8::Challenge::eChallengeTypes_DeathRace: return "Death Race";
        case Sk8::Challenge::eChallengeTypes_SpotRace: return "Spot Race";
        default: return "online challenge";
    }
}

// ---- Messages ------------------------------------------------------------------------------------------------------

bool IsSkaterEvent(unsigned char kind)
{
    return kind == kTriggerEnter || kind == kTriggerExit || kind == kWipeout || kind == kTrickComplete || kind == kSequenceComplete || kind == kAirCompleted
           || kind == kBoundaryTriggered || kind == kSkaterCreated;
}

// Messages every console delivers itself, as the original did, and never replays:
// - the challenge's end: the server's final results and the end of their display come only once every player's graph has
//   finished the challenge's run, so every graph takes them in the same state; a console whose game pauses after them
//   (the next challenge's load) could not wait for the sequencer's;
// - its own loads (the challenge's, its assets'): a graph waiting for them (a race's wait_for_assetload, whose
//   ChallengeAsset.IsChallengeAssetLoadComplete each console answers itself when the graph starts) goes on when this
//   console has them, and catches up with the sequencer's groups then (they wait for the state they began in).
bool DeliveredLocally(unsigned char kind)
{
    return kind == kFinalResultsReady || kind == kPostChallengeDisplayExit || kind == kLoadingComplete || kind == kChallengeAssetLoadComplete;
}

// A message carrying 64-bit values.
bool HasVolumes(unsigned char kind)
{
    return kind == kTriggerEnter || kind == kTriggerExit || kind == kChallengeAssetLoadComplete;
}

Message Decode(const Hermes::Message &message)
{
    Message m;
    memset(&m, 0, sizeof(m));
    m.player = kNoPlayer;
    const unsigned int kind = message.GetKind().Value;
    if (kind == cMsgTimerExpired::_GetKind().Value)
    {
        m.kind = kTimerExpired;
        m.ints[0] = static_cast<const cMsgTimerExpired &>(message).GetTimerID();
    }
    else if (kind == cMsgTriggerEnterCollision::_GetKind().Value || kind == cMsgTriggerExitCollision::_GetKind().Value)
    {
        const bool enter = kind == cMsgTriggerEnterCollision::_GetKind().Value;
        m.kind = enter ? kTriggerEnter : kTriggerExit;
        if (enter)
        {
            const cMsgTriggerEnterCollision &trigger = static_cast<const cMsgTriggerEnterCollision &>(message);
            m.volumes[0] = trigger.GetVolumeID();
            m.volumes[1] = trigger.GetPathedVolumeID();
            m.ints[0] = trigger.GetPlayerID();
        }
        else
        {
            const cMsgTriggerExitCollision &trigger = static_cast<const cMsgTriggerExitCollision &>(message);
            m.volumes[0] = trigger.GetVolumeID();
            m.volumes[1] = trigger.GetPathedVolumeID();
            m.ints[0] = trigger.GetPlayerID();
        }
    }
    else if (kind == cMsgWipeout::_GetKind().Value)
    {
        m.kind = kWipeout;
        m.ints[0] = static_cast<const cMsgWipeout &>(message).GetPlayerID();
    }
    else if (kind == cMsgTrickComplete::_GetKind().Value)
    {
        const cMsgTrickComplete &trick = static_cast<const cMsgTrickComplete &>(message);
        m.kind = kTrickComplete;
        m.ints[0] = trick.GetPlayerID();
        m.ints[1] = trick.GetTrickIndex();
        m.ints[2] = trick.GetTrickType();
        m.ints[3] = trick.GetTrickScore();
        m.ints[4] = trick.GetTrickReversed();
        m.ints[5] = trick.GetTrickEntry();
        // (Its trick name is not in the scripts' table: it does not travel.)
    }
    else if (kind == cMsgSequenceComplete::_GetKind().Value)
    {
        const cMsgSequenceComplete &sequence = static_cast<const cMsgSequenceComplete &>(message);
        m.kind = kSequenceComplete;
        m.ints[0] = sequence.GetPlayerID();
        m.ints[1] = sequence.GetSequenceScore();
        m.ints[2] = sequence.GetStartVisualGameTick();
        m.ints[3] = sequence.GetStartTick();
        m.ints[4] = sequence.GetTotalTrickCount();
        m.ints[5] = sequence.GetStoredTrickCount();
        m.ints[6] = sequence.GetWipedout() ? 1 : 0;
        m.ints[7] = sequence.GetStartSimGameTick();
    }
    else if (kind == cMsgAirCompleted::_GetKind().Value)
    {
        const cMsgAirCompleted &air = static_cast<const cMsgAirCompleted &>(message);
        m.kind = kAirCompleted;
        m.ints[0] = air.GetPlayerID();
        m.ints[1] = air.GetWipedout();
        m.ints[2] = air.GetFirstScorableId();
    }
    else if (kind == cMsgHUDComplete::_GetKind().Value)
        m.kind = kHUDComplete;
    else if (kind == cMsgHUDLoaded::_GetKind().Value)
        m.kind = kHUDLoaded;
    else if (kind == cMsgNISChallengeNotify::_GetKind().Value)
    {
        m.kind = kNISNotify;
        m.ints[0] = static_cast<const cMsgNISChallengeNotify &>(message).GetNotificationID();
    }
    else if (kind == cMsgPlayerDisconnected::_GetKind().Value)
    {
        m.kind = kPlayerDisconnected;
        m.ints[0] = static_cast<const cMsgPlayerDisconnected &>(message).GetPlayerIndex();
    }
    else if (kind == cMsgFinalResultsReady::_GetKind().Value)
        m.kind = kFinalResultsReady;
    else if (kind == cMsgPostChallengeDisplayExit::_GetKind().Value)
        m.kind = kPostChallengeDisplayExit;
    else if (kind == cMsgNISComplete::_GetKind().Value)
        m.kind = kNISComplete;
    else if (kind == cMsgBoundaryTriggered::_GetKind().Value)
    {
        const cMsgBoundaryTriggered &boundary = static_cast<const cMsgBoundaryTriggered &>(message);
        m.kind = kBoundaryTriggered;
        m.ints[0] = boundary.GetPlayerID();
        m.ints[1] = boundary.GetBoundaryID();
        m.ints[2] = boundary.GetInBoundary() ? 1 : 0;
    }
    else if (kind == cMsgHUDContinue::_GetKind().Value)
        m.kind = kHUDContinue;
    else if (kind == cMsgHUDRetry::_GetKind().Value)
        m.kind = kHUDRetry;
    else if (kind == cMsgLoadingComplete::_GetKind().Value)
        m.kind = kLoadingComplete;
    else if (kind == cMsgChallengeAssetLoadComplete::_GetKind().Value)
    {
        m.kind = kChallengeAssetLoadComplete;
        m.volumes[0] = static_cast<const cMsgChallengeAssetLoadComplete &>(message).GetActivityKey();
    }
    else if (kind == cMsgSkaterCreated::_GetKind().Value)
    {
        m.kind = kSkaterCreated;
        m.ints[0] = static_cast<const cMsgSkaterCreated &>(message).GetPlayerID();
    }
    else if (kind == cMsgAbandonChallenge::_GetKind().Value)
        m.kind = kAbandon;
    else
    {
        m.kind = kOther;
        m.ints[0] = static_cast<int>(kind);
    }
    return m;
}

template <typename Msg>
void RouteTo(Msg &msg, void (*buildTable)(lua_State *, const Hermes::Message &))
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(msg, buildTable, ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    gRouting = true;
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
    gRouting = false;
}

// Delivers a message to the graph (RouteScriptMessage lets a routed message reach it alone).
void Route(const Message &m)
{
    switch (m.kind)
    {
        case kTimerExpired: { cMsgTimerExpired msg(m.ints[0]); RouteTo(msg, cMsgTimerExpired_BuildMessageTable); break; }
        case kTriggerEnter: { cMsgTriggerEnterCollision msg(m.volumes[0], m.volumes[1], m.ints[0]); RouteTo(msg, cMsgTriggerEnterCollision_BuildMessageTable); break; }
        case kTriggerExit: { cMsgTriggerExitCollision msg(m.volumes[0], m.volumes[1], m.ints[0]); RouteTo(msg, cMsgTriggerExitCollision_BuildMessageTable); break; }
        case kWipeout: { cMsgWipeout msg(m.ints[0]); RouteTo(msg, cMsgWipeout_BuildMessageTable); break; }
        case kTrickComplete:
        {
            cMsgTrickComplete msg(Util::FastString<36>(), m.ints[1], m.ints[2], m.ints[0], m.ints[3], m.ints[4], m.ints[5]);
            RouteTo(msg, cMsgTrickComplete_BuildMessageTable);
            break;
        }
        case kSequenceComplete:
        {
            cMsgSequenceComplete msg(m.ints[0], m.ints[1], m.ints[2], m.ints[3], m.ints[4], m.ints[5], m.ints[6] != 0, m.ints[7]);
            RouteTo(msg, cMsgSequenceComplete_BuildMessageTable);
            break;
        }
        case kAirCompleted: { cMsgAirCompleted msg(m.ints[0], m.ints[1], m.ints[2]); RouteTo(msg, cMsgAirCompleted_BuildMessageTable); break; }
        case kHUDComplete: { cMsgHUDComplete msg; RouteTo(msg, cMsgHUDComplete_BuildMessageTable); break; }
        case kHUDLoaded: { cMsgHUDLoaded msg; RouteTo(msg, cMsgHUDLoaded_BuildMessageTable); break; }
        case kNISNotify: { cMsgNISChallengeNotify msg(m.ints[0]); RouteTo(msg, cMsgNISChallengeNotify_BuildMessageTable); break; }
        case kPlayerDisconnected: { cMsgPlayerDisconnected msg(m.ints[0]); RouteTo(msg, cMsgPlayerDisconnected_BuildMessageTable); break; }
        case kFinalResultsReady: { cMsgFinalResultsReady msg; RouteTo(msg, cMsgFinalResultsReady_BuildMessageTable); break; }
        case kPostChallengeDisplayExit: { cMsgPostChallengeDisplayExit msg; RouteTo(msg, cMsgPostChallengeDisplayExit_BuildMessageTable); break; }
        case kNISComplete: { cMsgNISComplete msg; RouteTo(msg, cMsgNISComplete_BuildMessageTable); break; }
        case kBoundaryTriggered: { cMsgBoundaryTriggered msg(m.ints[1], m.ints[0], m.ints[2] != 0); RouteTo(msg, cMsgBoundaryTriggered_BuildMessageTable); break; }
        case kHUDContinue: { cMsgHUDContinue msg; RouteTo(msg, cMsgHUDContinue_BuildMessageTable); break; }
        case kHUDRetry: { cMsgHUDRetry msg; RouteTo(msg, cMsgHUDRetry_BuildMessageTable); break; }
        case kLoadingComplete: { cMsgLoadingComplete msg; RouteTo(msg, cMsgLoadingComplete_BuildMessageTable); break; }
        case kChallengeAssetLoadComplete:
        {
            cMsgChallengeAssetLoadComplete msg(m.volumes[0]);
            RouteTo(msg, cMsgChallengeAssetLoadComplete_BuildMessageTable);
            break;
        }
        case kSkaterCreated: { cMsgSkaterCreated msg(m.ints[0]); RouteTo(msg, cMsgSkaterCreated_BuildMessageTable); break; }
        default: break;
    }
}

// Two messages are the same one from two consoles (a timer by its ID, the others by kind and value).
bool SameMessage(const Message &a, const Message &b)
{
    return a.kind == b.kind && a.ints[0] == b.ints[0];
}

// ---- The skater's physics ------------------------------------------------------------------------------------------

const Sk8::Actor *Skater(int player)
{
    return Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(player);
}

Sequence SequenceOf(const Sk8::Physics::PhysOut *physOut)
{
    Sequence sequence;
    memset(&sequence, 0, sizeof(sequence));
    if (physOut == NULL || !Sk8::Score::WasSequenceCompleted(physOut))
        return sequence;
    sequence.completed = true;
    sequence.stored = static_cast<int>(GetPhysOutVar(physOut, Scoring2, FinishedSequenceStoredTrickCount));
    const Sk8::Quicklist<Sk8::Score::Scorable, 4> &scorables = GetPhysOutVar(physOut, Scoring2, FinishedSequenceScorables);
    sequence.count = static_cast<unsigned int>(scorables.GetNumEntries());
    if (sequence.count > kMostTricks)
        sequence.count = kMostTricks;
    for (unsigned int i = 0; i < sequence.count; ++i)
        sequence.tricks[i] = static_cast<unsigned int>(scorables.GetByIndex(static_cast<int>(i)).GetTrickIndex());
    return sequence;
}

// Skate.MatchedPattern's answer for a skater's physics.
bool MatchedPattern(const Sk8::Physics::PhysOut *physOut, int challengeType)
{
    const Sk8::Score::AirPeriodData &airData = physOut->GetScoring2()->GetAirFinishedData();
    const int spin180Count = airData.mPlayerSpin180Count >= 0 ? airData.mPlayerSpin180Count : -airData.mPlayerSpin180Count;
    bool matched = false;
    switch (challengeType)
    {
        case Sk8::Challenge::eSkateChallengeType_Trick:
        case Sk8::Challenge::eSkateChallengeType_TrickType:
            matched = Sk8::Score::HasPatternMatched(physOut, 0);
            if (matched)
            {
                Sk8::BE::SkateMissionBackEnd *mission = Sk8::BE::MissionBackEndManager::GetSkateMission();
                if (mission->GetPatternModifiers()[mission->GetAlreadyBeenDoneIndex()].GetCompletedAir180Count() != spin180Count)
                    matched = false;
            }
            break;
        case Sk8::Challenge::eSkateChallengeType_TrickSequence:
        case Sk8::Challenge::eSkateChallengeType_TrickTypeSequence:
            matched = Sk8::Score::HasPatternMatched(physOut, 0);
            break;
        default:
            break;
    }
    return matched;
}

// The graph's timers this console holds (its copies of them), newest first.
void TimersOf(Snapshot &snapshot)
{
    auto &timers = Sk8::TheSimulation::Get().GetChallengeSys().GetTimerManager();
    for (std::deque<int>::reverse_iterator it = gTurns.created.rbegin(); it != gTurns.created.rend() && snapshot.timerCount < kMostTimers; ++it)
    {
        TimerValue value;
        value.id = *it;
        value.countup = true;
        value.time = timers.GetCountupTime(value.id);
        if (value.time < 0.0f)
        {
            value.countup = false;
            value.time = timers.GetCountdownTime(value.id);
        }
        if (value.time >= 0.0f)
            snapshot.timers[snapshot.timerCount++] = value;
    }
}

// What the physics, tick and timer natives answer about the local skater now (at one of its events).
Snapshot SnapshotOf(int player)
{
    Snapshot snapshot;
    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.gameTick = static_cast<int>(Sk8::TheSimulation::Get().GetGameTick());
    TimersOf(snapshot);
    const Sk8::Actor *skater = Skater(player);
    const Sk8::Physics::PhysOut *physOut = skater != NULL ? skater->GetPhysOut() : NULL;
    if (physOut == NULL)
        return snapshot;
    snapshot.valid = true;
    snapshot.inAir = physOut->GetAir()->GetIsSkateboardAirborne();
    snapshot.inAirOrGrinding = snapshot.inAir || Sk8::Score::IsSkaterGrinding(physOut);
    snapshot.inSequence = Sk8::Score::IsInACurrentSequence(physOut);
    snapshot.doingTrick = Sk8::Score::IsInACurrentTrick(physOut);
    for (int type = Sk8::Score::eTrickTypeAir; type < Sk8::Score::eTrickTypeMax; ++type)
    {
        if (Sk8::Score::IsDoingATrickOfType(physOut, static_cast<Sk8::Score::ETrickType>(type)))
            snapshot.trickTypes |= 1u << type;
    }
    snapshot.airGrab = GetPhysOutVar(physOut, Scoring2, AirFinished) && physOut->GetScoring2()->GetAirFinishedData().mGrabOccured;
    snapshot.trickPattern = Sk8::Score::HasPatternMatched(physOut, 0);
    const Sk8::Score::AirPeriodData &airData = physOut->GetScoring2()->GetAirFinishedData();
    snapshot.air180 = airData.mPlayerSpin180Count >= 0 ? airData.mPlayerSpin180Count : -airData.mPlayerSpin180Count;
    snapshot.startedSwitched = airData.mStartedSwitched;
    if (physOut->GetScoring2()->GetIsInState_Air())
    {
        const Sk8::Score::EScorableID launch = physOut->GetScoring2()->GetAirFirstScorableID();
        if (Sk8::Score::IsValidScorableID(launch))
        {
            const Sk8::Score::ETrickType type = Sk8::Score::GetTrickType(launch);
            snapshot.validLaunch = type == Sk8::Score::eTrickTypeAir || type == Sk8::Score::eTrickTypeFlip;
        }
    }
    snapshot.regular = skater->GetNaturalStance() == Sk8::Skater::REGULAR;
    for (int type = 0; type < Sk8::Challenge::eSkateChallengeType_Count; ++type)
        snapshot.matched[type] = MatchedPattern(physOut, type);
    snapshot.sequence = SequenceOf(physOut);
    return snapshot;
}

// The snapshot a physics native about a player answers from on the sequencer: the event being delivered, else the
// player's newest event delivered (another player's); NULL for the local skater's own physics.
const Snapshot *SnapshotFor(int player)
{
    if (gTurns.eventSnapshot != NULL && gTurns.eventPlayer == player)
        return gTurns.eventSnapshot;
    if (player != gTurns.localPlayer && player >= 0 && player < kPlayers && gTurns.snapshots[player].valid)
        return &gTurns.snapshots[player];
    return NULL;
}

// ---- The stream's pieces -------------------------------------------------------------------------------------------

class Writer
{
public:
    std::vector<unsigned char> bytes;
    void U8(unsigned int value) { bytes.push_back(static_cast<unsigned char>(value)); }
    void U32(unsigned int value)
    {
        for (int i = 0; i < 4; ++i)
            bytes.push_back(static_cast<unsigned char>(value >> (8 * i)));
    }
    void U64(unsigned long long value)
    {
        U32(static_cast<unsigned int>(value));
        U32(static_cast<unsigned int>(value >> 32));
    }
};

class Reader
{
public:
    Reader(const unsigned char *data, unsigned int size) : mData(data), mSize(size), mAt(0), mBad(false) {}
    bool Bad() const { return mBad; }
    bool Done() const { return mAt == mSize; }
    unsigned int U8()
    {
        if (mAt + 1 > mSize)
            return Fail();
        return mData[mAt++];
    }
    unsigned int U32()
    {
        if (mAt + 4 > mSize)
            return Fail();
        unsigned int value = 0;
        for (int i = 0; i < 4; ++i)
            value |= static_cast<unsigned int>(mData[mAt++]) << (8 * i);
        return value;
    }
    unsigned long long U64()
    {
        const unsigned long long low = U32();
        return low | (static_cast<unsigned long long>(U32()) << 32);
    }
private:
    unsigned int Fail()
    {
        mBad = true;
        mAt = mSize;
        return 0;
    }
    const unsigned char *mData;
    unsigned int mSize;
    unsigned int mAt;
    bool mBad;
};

void WriteMessage(Writer &w, const Message &m)
{
    w.U8(m.kind);
    w.U8(m.player);
    w.U32(m.number);
    for (int i = 0; i < 8; ++i)
        w.U32(static_cast<unsigned int>(m.ints[i]));
    if (HasVolumes(m.kind))
    {
        w.U64(m.volumes[0]);
        w.U64(m.volumes[1]);
    }
}

bool ReadMessage(Reader &r, Message &m)
{
    memset(&m, 0, sizeof(m));
    m.kind = static_cast<unsigned char>(r.U8());
    m.player = static_cast<unsigned char>(r.U8());
    m.number = r.U32();
    for (int i = 0; i < 8; ++i)
        m.ints[i] = static_cast<int>(r.U32());
    if (HasVolumes(m.kind))
    {
        m.volumes[0] = r.U64();
        m.volumes[1] = r.U64();
    }
    return !r.Bad() && m.kind < kAbandon && (m.player == kNoPlayer || m.player < kPlayers);
}

void WriteSequence(Writer &w, const Sequence &sequence)
{
    w.U8(sequence.completed ? 1 : 0);
    w.U32(static_cast<unsigned int>(sequence.stored));
    w.U8(sequence.count);
    for (unsigned int i = 0; i < sequence.count; ++i)
        w.U32(sequence.tricks[i]);
}

bool ReadSequence(Reader &r, Sequence &sequence)
{
    memset(&sequence, 0, sizeof(sequence));
    sequence.completed = r.U8() != 0;
    sequence.stored = static_cast<int>(r.U32());
    sequence.count = r.U8();
    if (sequence.count > kMostTricks)
        return false;
    for (unsigned int i = 0; i < sequence.count; ++i)
        sequence.tricks[i] = r.U32();
    return !r.Bad();
}

void Send(const Writer &w)
{
    Sk1NetClient *client = Client();
    if (client == NULL)
        return;
    if (w.bytes.size() > 4096)
    {
        sk8pc::Logf("[online] %s: a piece of %u bytes is too large to send\n", Label(), static_cast<unsigned int>(w.bytes.size()));
        return;
    }
    sk1net_script(client, w.bytes.data(), static_cast<unsigned int>(w.bytes.size()));
}

void SendGroup(const Group &group)
{
    Writer w;
    w.U8(kPieceGroup);
    w.U64(gTurns.key);
    w.U32(group.number);
    w.U32(group.tick);
    w.U32(group.state);
    w.U8(static_cast<unsigned int>(group.messages.size()));
    for (size_t i = 0; i < group.messages.size(); ++i)
        WriteMessage(w, group.messages[i]);
    w.U32(static_cast<unsigned int>(group.answers.size()));
    for (size_t i = 0; i < group.answers.size(); ++i)
    {
        w.U8(group.answers[i].native);
        w.U32(group.answers[i].bits);
    }
    const size_t timers = group.timersMade.size() < 255 ? group.timersMade.size() : 255;
    w.U8(static_cast<unsigned int>(timers));
    for (size_t i = 0; i < timers; ++i)
        w.U32(static_cast<unsigned int>(group.timersMade[i]));
    w.U8(static_cast<unsigned int>(group.path.size()));
    for (size_t i = 0; i < group.path.size(); ++i)
        w.U32(group.path[i]);
    Send(w);
}

void SendEvent(const Event &event)
{
    Writer w;
    w.U8(kPieceEvent);
    w.U64(gTurns.key);
    w.U32(event.tick);
    WriteMessage(w, event.message);
    const Snapshot &s = event.snapshot;
    w.U8((s.valid ? 1 : 0) | (s.startedSwitched ? 2 : 0) | (s.validLaunch ? 4 : 0) | (s.regular ? 8 : 0));
    w.U32(static_cast<unsigned int>(s.air180));
    unsigned int matched = 0;
    for (int type = 0; type < Sk8::Challenge::eSkateChallengeType_Count; ++type)
        matched |= s.matched[type] ? 1u << type : 0u;
    w.U8(matched);
    WriteSequence(w, s.sequence);
    w.U32(static_cast<unsigned int>(s.gameTick));
    w.U8((s.inAir ? 1 : 0) | (s.inAirOrGrinding ? 2 : 0) | (s.inSequence ? 4 : 0) | (s.doingTrick ? 8 : 0) | (s.airGrab ? 16 : 0)
         | (s.trickPattern ? 32 : 0));
    w.U32(s.trickTypes);
    w.U8(s.timerCount);
    for (unsigned int i = 0; i < s.timerCount; ++i)
    {
        unsigned int bits;
        memcpy(&bits, &s.timers[i].time, sizeof(bits));
        w.U32(static_cast<unsigned int>(s.timers[i].id));
        w.U8(s.timers[i].countup ? 1 : 0);
        w.U32(bits);
    }
    Send(w);
}

// A watcher's own copy of a graph timer ran out (simultaneous games): the sequencer holds its own until then.
void SendNotice(int timer, unsigned int tick)
{
    Writer w;
    w.U8(kPieceTimer);
    w.U64(gTurns.key);
    w.U32(tick);
    w.U32(static_cast<unsigned int>(timer));
    Send(w);
}

// ---- Delivery ------------------------------------------------------------------------------------------------------

void Record(const Message &m)
{
    gTurns.recording.messages.push_back(m);
}

// A skater event delivered to the graph (from this console's skater or another's): the newest of its player's.
void TakeEvent(const Message &m)
{
    if (m.player >= kPlayers)
        return;
    if (m.number > gTurns.delivered[m.player])
        gTurns.delivered[m.player] = m.number;
    if (m.player == gTurns.localPlayer)
    {
        while (!gTurns.ownEvents.empty() && gTurns.ownEvents.front().message.number <= m.number)
            gTurns.ownEvents.pop_front();
    }
    else
    {
        std::deque<Event> &events = gTurns.events[m.player];
        while (!events.empty() && events.front().message.number <= m.number)
            events.pop_front();
    }
}

// A watcher's own copy of a message the stream delivered: dropped when it came, else credited against the copy to come.
void TakeOwnCopy(const Message &m)
{
    for (std::deque<Message>::iterator it = gTurns.waiting.begin(); it != gTurns.waiting.end(); ++it)
    {
        if (SameMessage(*it, m))
        {
            gTurns.waiting.erase(it);
            return;
        }
    }
    if (m.kind == kTimerExpired)
    {
        // The local timer has not run out: it never will.
        gTurns.replayedTimers.push_back(m.ints[0]);
        Sk8::TheSimulation::Get().GetChallengeSys().GetTimerManager().RemoveCountdownTimer(m.ints[0]);
        return;
    }
    gTurns.credits.push_back(m);
}

// Whether this console's own copy of a message was delivered from the stream already (it is then dropped).
bool Credited(const Message &m)
{
    if (m.kind == kTimerExpired)
    {
        for (std::vector<int>::iterator it = gTurns.replayedTimers.begin(); it != gTurns.replayedTimers.end(); ++it)
        {
            if (*it == m.ints[0])
            {
                gTurns.replayedTimers.erase(it);
                return true;
            }
        }
        return false;
    }
    for (std::vector<Message>::iterator it = gTurns.credits.begin(); it != gTurns.credits.end(); ++it)
    {
        if (SameMessage(*it, m))
        {
            gTurns.credits.erase(it);
            return true;
        }
    }
    return false;
}

// Whether an event or group a player sent shows here yet: its skater's moment reached its tick, or the skater does not
// show. That player's own clock decides, never this console's: a slower player's events come at its pace. A player
// whose frames stopped (a load) is shown up to its newest frame, which its pieces stamped meanwhile carry; one whose
// frames stay away stops showing.
bool Due(int player, unsigned int tick)
{
    double moment = 0.0;
    if (!RemoteSkaterMoment(player, &moment))
        return true;
    return moment >= static_cast<double>(tick);
}

// A sequencer delivers an event, its snapshot answering for its player.
void DeliverEvent(const Event &event)
{
    const Message &m = event.message;
    if (m.player != gTurns.localPlayer)
        gTurns.snapshots[m.player] = event.snapshot;
    gTurns.eventSnapshot = &event.snapshot;
    gTurns.eventPlayer = m.player;
    Record(m);
    TakeEvent(m);
    Route(m);
    gTurns.eventSnapshot = NULL;
    gTurns.eventPlayer = -1;
}

// A skater event of this console's, its snapshot taken now.
Event MakeEvent(const Message &m)
{
    Event event;
    event.tick = LocalTick();
    event.arrived = GetTickCount64();
    event.message = m;
    event.snapshot = SnapshotOf(gTurns.localPlayer);
    return event;
}

// Another competitor's expiry of a graph timer, NULL before it came.
const Notice *NoticeOf(int player, int timer)
{
    const std::vector<Notice> &notices = gTurns.notices[player];
    for (size_t i = 0; i < notices.size(); ++i)
    {
        if (notices[i].timer == timer)
            return &notices[i];
    }
    return NULL;
}

// While the sequencer holds a timer expiry, another competitor's events after its own expiry of that timer wait for it
// (they come after the timer, as they did on that player's clock): the newest tick of that player's the graph may take
// now, or -1 for any.
long long HeldLimit(int player)
{
    if (gTurns.held.empty())
        return -1;
    const Notice *notice = NoticeOf(player, gTurns.held.front().message.ints[0]);
    return notice != NULL ? static_cast<long long>(notice->tick) : -1;
}

// A graph timer's run in ticks (ScriptTimerStarts), 0 when not known.
unsigned int Duration(int timer)
{
    for (size_t i = gTurns.durations.size(); i-- > 0;)
    {
        if (gTurns.durations[i].first == timer)
            return gTurns.durations[i].second;
    }
    return 0;
}

// The graph restarted or removed one of its timers: an expiry of the old run held here is not delivered (the original's
// consoles ran the restart before the run's end), and the competitors' expiries of that run are forgotten.
void DropHeld(int timer, const char *why)
{
    for (std::deque<Held>::iterator it = gTurns.held.begin(); it != gTurns.held.end();)
    {
        if (it->message.ints[0] == timer)
        {
            sk8pc::Logf("[online] %s: timer %d %s while its expiry waited for the other players': not delivered\n", Label(), timer, why);
            it = gTurns.held.erase(it);
        }
        else
            ++it;
    }
    for (int player = 0; player < kPlayers; ++player)
    {
        std::vector<Notice> &notices = gTurns.notices[player];
        for (std::vector<Notice>::iterator it = notices.begin(); it != notices.end();)
            it = it->timer == timer ? notices.erase(it) : it + 1;
    }
}

// The other players' skater events that show here, in order.
void DeliverEvents()
{
    for (int player = 0; player < kPlayers; ++player)
    {
        if (player == gTurns.localPlayer)
            continue;
        std::deque<Event> &events = gTurns.events[player];
        while (!events.empty())
        {
            if (events.front().message.number <= gTurns.delivered[player])
            {
                events.pop_front();
                continue;
            }
            if (!Due(player, events.front().tick))
                break;
            const long long limit = HeldLimit(player);
            if (limit >= 0 && static_cast<long long>(events.front().tick) > limit)
                break;
            const Event event = events.front();
            events.pop_front();
            DeliverEvent(event);
        }
    }
}

// Whether a held expiry waits no more for a competitor that sent none of the timer: its own clock (its moment shown
// here; this console's simulation ticks while it does not show, never its updates, which run at the frame rate) went
// past the timer's run and kHoldMarginTicks since the hold, so its copy was never made or went without running out.
// Never wall-clock time: a slower player is waited for.
bool Overdue(Held &held, int player)
{
    if (held.overdue[player])
        return true;
    double moment = 0.0;
    const unsigned int gameTick = static_cast<unsigned int>(Sk8::TheSimulation::Get().GetGameTick());
    if (gameTick < held.gameTick)
        held.gameTick = gameTick;   // the simulation's ticks started again (a challenge's start)
    double went = static_cast<double>(gameTick - held.gameTick);
    if (RemoteSkaterMoment(player, &moment))
    {
        if (held.from[player] < 0.0)
            held.from[player] = moment;
        went = moment - held.from[player];
    }
    const unsigned int run = held.duration != 0 ? held.duration : kHoldMarginTicks;
    if (went <= static_cast<double>(run + kHoldMarginTicks))
        return false;
    held.overdue[player] = true;
    sk8pc::Logf("[online] %s: player %d's copy of timer %d did not run out within %.0f of its ticks: not waited for\n", Label(), player,
                held.message.ints[0], went);
    return true;
}

// A sequencer of a simultaneous game delivers its held timer expiries in order, each once every other competitor's own
// copy of the timer has run out where that player's skater shows here, however slow that player's clock (as the Skate 2
// PC port's rounds wait on every competitor's ticks; one that left, or is overdue, is not waited for), the competitors'
// events from before their own expiries first and its own skater's events from before the next held expiry after it.
void ReleaseTimers()
{
    while (!gTurns.held.empty())
    {
        Held &front = gTurns.held.front();
        const int timer = front.message.ints[0];
        bool ready = true;
        unsigned int neverMade = 0;
        for (int player = 0; player < kPlayers && ready; ++player)
        {
            if (player == gTurns.localPlayer || !Present(player))
                continue;
            const Notice *notice = NoticeOf(player, timer);
            if (notice != NULL && notice->tick == 0)
                ++neverMade;
            ready = notice != NULL ? Due(player, notice->tick) : Overdue(front, player);
        }
        if (!ready)
            return;
        const Held released = front;
        gTurns.held.pop_front();
        sk8pc::Logf("[online] %s: timer %d ran out %u updates ago here; the other players' clocks got there now%s\n", Label(), timer,
                    gTurns.ticks - released.ticks, neverMade != 0 ? " (a player never made it: no clock of that player's was waited for)" : "");
        for (int player = 0; player < kPlayers; ++player)
        {
            std::vector<Notice> &notices = gTurns.notices[player];
            for (std::vector<Notice>::iterator it = notices.begin(); it != notices.end();)
                it = it->timer == timer ? notices.erase(it) : it + 1;
        }
        // The others' events up to their expiries of it were delivered first (BeforeScriptDispatch); then the expiry, its
        // own events from before the next held expiry and the others' up to their expiries of that one.
        Record(released.message);
        Route(released.message);
        while (!gTurns.ownHeld.empty() && (gTurns.held.empty() || gTurns.ownHeld.front().tick < gTurns.held.front().tick))
        {
            const Event event = gTurns.ownHeld.front();
            gTurns.ownHeld.pop_front();
            DeliverEvent(event);
        }
        DeliverEvents();
    }
    // Nothing held (the last expiry released, or dropped: DropHeld): the own skater's events that waited go in.
    while (!gTurns.ownHeld.empty())
    {
        const Event event = gTurns.ownHeld.front();
        gTurns.ownHeld.pop_front();
        DeliverEvent(event);
    }
}

// A new sequencer: its own events and messages the old sequencer did not deliver.
void DeliverLate()
{
    std::deque<Event> own;
    own.swap(gTurns.ownEvents);
    for (size_t i = 0; i < own.size(); ++i)
    {
        if (own[i].message.number > gTurns.delivered[gTurns.localPlayer])
            DeliverEvent(own[i]);
    }
    std::deque<Message> waiting;
    waiting.swap(gTurns.waiting);
    for (size_t i = 0; i < waiting.size(); ++i)
    {
        Record(waiting[i]);
        Route(waiting[i]);
    }
    if (!own.empty() || !waiting.empty())
        sk8pc::Logf("[online] %s: this console runs the game, with %u own events and %u messages the last one did not deliver\n", Label(),
                    static_cast<unsigned int>(own.size()), static_cast<unsigned int>(waiting.size()));
}

// PC: the host's End Challenge in the graph, as a handler of its runs (kEndSource's pc_end_spot_battle with the
// activity, its state and its variables, ChangeState the activity's, as cActivity::BuildActivityTables sets them up): 1
// when the battle ended, 0 when the end waits for the first turn, -1 when there is nothing to end.
int RunEnd()
{
    ChallengeRuntime::cActivity *activity = gTurns.activity;
    lua_State *lua = ChallengeRuntime::cChallengeSystem::GetLuaStateManager().GetLuaState();
    if (activity == NULL || lua == NULL)
        return -1;
    const int top = lua_gettop(lua);
    // Defined each time: the challenge system resets the Lua heap now and then.
    if (luaL_loadbuffer(lua, kEndSource, sizeof(kEndSource) - 1, "pc_end_spot_battle") != 0 || lua_pcall(lua, 0, 0, 0) != 0)
    {
        sk8pc::Logf("[online] %s: the end does not load: %s\n", Label(), lua_isstring(lua, -1) ? lua_tostring(lua, -1) : "(no message)");
        lua_settop(lua, top);
        return -1;
    }
    lua_pushstring(lua, "pc_end_spot_battle");
    lua_gettable(lua, LUA_GLOBALSINDEX);
    *static_cast<ChallengeRuntime::cActivity **>(lua_newuserdata(lua, sizeof(ChallengeRuntime::cActivity *))) = activity;
    ChallengeRuntime::LuaBindUtil::AttachMetatable(lua, "cActivity");
    lua_pushstring(lua, gTurns.stateName);
    activity->PushActivityVars(lua);
    lua_pushstring(lua, "ChangeState");
    lua_pushlightuserdata(lua, activity);
    lua_pushcclosure(lua, ChallengeRuntime::cActivity::ChangeStateFromScript, 1);
    lua_settable(lua, LUA_GLOBALSINDEX);
    ScriptHandlerRuns(activity, true);
    const int status = lua_pcall(lua, 3, 1, 0);
    ScriptHandlerRuns(activity, false);
    int result = -1;
    if (status != 0)
        sk8pc::Logf("[online] %s: the end failed: %s\n", Label(), lua_isstring(lua, -1) ? lua_tostring(lua, -1) : "(no message)");
    else if (lua_isnumber(lua, -1))
        result = static_cast<int>(lua_tonumber(lua, -1));
    lua_settop(lua, top);
    return result;
}

// PC: the console that runs a Spot Battle puts the host's end in its group (where every console then runs it) at the
// first tick its graph can take it.
void EndIfAsked()
{
    if (!gEndAsked || gTurns.ended || gTurns.type != Sk8::Challenge::eChallengeTypes_OwnTheSpot)
        return;
    Message m;
    memset(&m, 0, sizeof(m));
    m.kind = kHostEnd;
    m.player = kNoPlayer;
    const size_t at = gTurns.recording.messages.size();
    Record(m);
    const int ended = RunEnd();
    if (ended == 0)
    {
        // Before the first turn: the end waits (the group takes no end this tick).
        gTurns.recording.messages.erase(gTurns.recording.messages.begin() + static_cast<std::ptrdiff_t>(at));
        return;
    }
    gEndAsked = false;
    gTurns.ended = true;
    if (ended < 0)
    {
        gTurns.recording.messages.erase(gTurns.recording.messages.begin() + static_cast<std::ptrdiff_t>(at));
        sk8pc::Logf("[online] %s: the host's end came as the battle ended (%s)\n", Label(), gTurns.stateName);
        return;
    }
    sk8pc::Logf("[online] %s: the host ended the battle here (in %s); every console ends it in this group\n", Label(), gTurns.stateName);
}

// A watcher replays the next group once its sender's skater shows its tick, in the state it began in.
void ReplayGroup()
{
    // The challenge's end is every console's own (DeliveredLocally): the sequencer's copies are left out, and a group of
    // nothing else is dropped.
    while (!gTurns.groups.empty())
    {
        Group &front = gTurns.groups.front();
        std::vector<Message> &messages = front.messages;
        for (std::vector<Message>::iterator it = messages.begin(); it != messages.end();)
        {
            if (DeliveredLocally(it->kind))
            {
                front.localEnd = true;
                it = messages.erase(it);
            }
            else
                ++it;
        }
        if (!messages.empty())
            break;
        gTurns.groups.pop_front();
        ++gTurns.groupsReplayed;
    }
    if (gTurns.groups.empty())
        return;
    Group &group = gTurns.groups.front();
    if (group.state != gTurns.state)
    {
        if (GetTickCount64() - group.arrived > kStuckMs && gTurns.stuckLogged != group.number)
        {
            sk8pc::Logf("[online] %s: group %u waits for a state this console's game is not in\n", Label(), group.number);
            gTurns.stuckLogged = group.number;
        }
        return;
    }
    if (Present(group.sender) && !Due(group.sender, group.tick))
        return;
    const Group replayed = group;
    gTurns.groups.pop_front();
    // The group's timers are numbered as the sequencer numbered them.
    gTurns.timerContext = replayed.number;
    gTurns.siteCounts.clear();
    if (replayed.number > gTurns.groupNumber)
        gTurns.groupNumber = replayed.number;
    gTurns.replayedMade = replayed.timersMade;
    gTurns.madeThisTick.clear();
    gTurns.answers.assign(replayed.answers.begin(), replayed.answers.end());
    gTurns.replaying = true;
    gTurns.replayNumber = replayed.number;
    gTurns.replayPath = replayed.path;
    gTurns.pathTaken = 0;
    gTurns.pathStrays = 0;
    gTurns.replayLocalEnd = replayed.localEnd;
    gTurns.mismatches = 0;
    ++gTurns.groupsReplayed;
    for (size_t i = 0; i < replayed.messages.size(); ++i)
    {
        const Message &m = replayed.messages[i];
        if (m.kind == kTimerExpired && !replayed.path.empty() && TestSkipTransition())
        {
            sk8pc::Logf("[online] %s: TEST: timer %d of group %u not replayed here\n", Label(), m.ints[0], replayed.number);
            continue;
        }
        if (m.kind == kHostEnd)
        {
            // The host's end, where the console that ran the game ended the battle (the group's state is this one's).
            const int ended = RunEnd();
            gTurns.ended = true;
            gEndAsked = false;
            sk8pc::Logf("[online] %s: the host's end replayed in %s (%d)\n", Label(), gTurns.stateName, ended);
            continue;
        }
        if (IsSkaterEvent(m.kind) && m.player != kNoPlayer)
            TakeEvent(m);
        else
            TakeOwnCopy(m);
        Route(m);
    }
}

// A watcher's graph entered fewer of the states the group's console's graph entered in that group (a branch that went
// another way here: two games that differ in their state wait on each other for good, each watching the other). It
// enters the rest, in order, while the dispatch still runs: their handlers take the group's answers and number their
// timers as that console did, and the state changes they ask for run now. A group whose states this console's graph
// went past otherwise (pathStrays) or that carried a challenge's end (each console's own) is left as it is.
void TakeRestOfPath()
{
    ChallengeRuntime::cActivity *activity = gTurns.activity;
    if (activity == NULL || gTurns.pathStrays != 0 || gTurns.replayLocalEnd || gTurns.pathTaken >= gTurns.replayPath.size())
        return;
    sk8pc::Logf("[online] %s: replaying group %u this console's game entered %u of the %u states the game there entered (here in %s): "
                "it enters the rest\n", Label(), gTurns.replayNumber, static_cast<unsigned int>(gTurns.pathTaken),
                static_cast<unsigned int>(gTurns.replayPath.size()), gTurns.stateName);
    while (gTurns.pathTaken < gTurns.replayPath.size() && gTurns.pathStrays == 0)
    {
        ChallengeRuntime::cState *state = activity->GetStateByName(gTurns.replayPath[gTurns.pathTaken]);
        if (state == NULL)
        {
            sk8pc::Logf("[online] %s: group %u names a state this game does not have\n", Label(), gTurns.replayNumber);
            return;
        }
        const size_t taken = gTurns.pathTaken;
        activity->EnterState(state);
        Sk8::TheSimulation::Get().GetChallengeSys().GetBroadcaster().Dispatch(false);
        if (gTurns.pathTaken == taken)
        {
            sk8pc::Logf("[online] %s: group %u: the state did not take here\n", Label(), gTurns.replayNumber);
            return;
        }
    }
    sk8pc::Logf("[online] %s: group %u: this console's game is in %s, as there\n", Label(), gTurns.replayNumber, gTurns.stateName);
}

void Forget()
{
    gTurns.activity = NULL;
    gTurns.groups.clear();
    gTurns.answers.clear();
    gTurns.ownEvents.clear();
    for (int player = 0; player < kPlayers; ++player)
        gTurns.events[player].clear();
    gTurns.waiting.clear();
    gTurns.credits.clear();
    gTurns.replayedTimers.clear();
    gTurns.recording.messages.clear();
    gTurns.recording.answers.clear();
    gTurns.recording.timersMade.clear();
    gTurns.recording.path.clear();
    gTurns.dispatching = false;
    gTurns.replaying = false;
    gTurns.replayPath.clear();
    gTurns.pathTaken = 0;
    gTurns.pathStrays = 0;
    gTurns.replayLocalEnd = false;
    gTurns.ownTimerHandler = false;
    gTurns.ownTimerStates.clear();
    gTurns.handlers = 0;
    gTurns.eventSnapshot = NULL;
    gTurns.held.clear();
    gTurns.ownHeld.clear();
    for (int player = 0; player < kPlayers; ++player)
        gTurns.notices[player].clear();
    gTurns.durations.clear();
    gTurns.pacer = -1;
    gTurns.paced = false;
    gTurns.pacedTick = 0;
    gTurns.timerSteps = 1;
    gTurns.pacedUpdates = 0;
    gTurns.pacedSteps = 0;
}

void Begin(ChallengeRuntime::cActivity *activity)
{
    Forget();
    gTurns.activity = activity;
    gTurns.type = activity->ChallengeType();
    gTurns.simultaneous = !TakesTurns(gTurns.type);
    gTurns.key = activity->GetBase().GetCollection();
    gTurns.state = 0;
    gTurns.localPlayer = Sk8::Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();
    gTurns.activePlayer = 0;
    gTurns.sequencer = Driver() == gTurns.localPlayer;
    gTurns.groupsSent = 0;
    gTurns.groupsReplayed = 0;
    gTurns.replayNumber = 0;
    gTurns.groupNumber = 0;
    gTurns.timerContext = 0;
    gTurns.siteCounts.clear();
    gTurns.created.clear();
    gTurns.madeThisTick.clear();
    gTurns.replayedMade.clear();
    gTurns.localTimers.clear();
    gTurns.stuckLogged = 0;
    gTurns.eventsMade = 0;
    gTurns.eventPlayer = -1;
    gTurns.timers = 0;
    gTurns.ticks = 0;
    for (int player = 0; player < kPlayers; ++player)
    {
        gTurns.delivered[player] = 0;
        memset(&gTurns.snapshots[player], 0, sizeof(gTurns.snapshots[player]));
    }
    // PC: the room's Infinite Rounds as the battle starts (it changes in lobby skate alone; every console runs the
    // turn's console's answer of self.NumRounds anyway, ScriptAttribute). An end the host asked for (gEndAsked) stays:
    // it may come before this console's graph runs.
    Hub *hub = TheHub();
    gTurns.infiniteRounds = gTurns.type == Sk8::Challenge::eChallengeTypes_OwnTheSpot && hub != NULL && hub->InfiniteRounds();
    gTurns.ended = false;
    gTurns.stateName[0] = '\0';
    if (gTurns.infiniteRounds)
        sk8pc::Logf("[online] %s: infinite rounds: no last round, the host ends the battle\n", Label());
    if (gTurns.simultaneous)
        sk8pc::Logf("[online] %s: every player plays at once; player %d's console runs the game, this console is player %d\n", Label(),
                    Driver(), gTurns.localPlayer);
    else
        sk8pc::Logf("[online] %s: the game runs on the turn player's console; this console is player %d and %s\n", Label(),
                    gTurns.localPlayer, gTurns.sequencer ? "runs it first" : "replays the first turns");
    // The pieces of this challenge that came first.
    std::deque<std::vector<unsigned char> > early;
    early.swap(gEarly);
    for (size_t i = 0; i < early.size(); ++i)
    {
        const unsigned char *data = early[i].data();
        unsigned long long sender;
        memcpy(&sender, data, sizeof(sender));
        ScriptReceived(sender, data + 8, static_cast<unsigned int>(early[i].size() - 8));
    }
    // Pieces of another challenge (an earlier one's last) are not this one's.
    gEarly.clear();
}

// The graph to run under the stream changed: none, or a new one.
void Follow()
{
    ChallengeRuntime::cActivity *candidate = Candidate();
    if (candidate == gTurns.activity)
        return;
    if (gTurns.activity != NULL)
        sk8pc::Logf("[online] %s: the game ended here (%u groups sent, %u replayed)\n", Label(), gTurns.groupsSent, gTurns.groupsReplayed);
    if (candidate == NULL)
    {
        Forget();
        return;
    }
    Begin(candidate);
}

// Who runs the graph now, at a tick's start.
void Decide()
{
    const bool lead = Driver() == gTurns.localPlayer;
    if (lead == gTurns.sequencer)
        return;
    if (!lead && !gTurns.held.empty())
        return;
    if (lead && !gTurns.groups.empty())
    {
        // The last sequencer's groups come first (it left with some not yet replayed).
        if (Present(gTurns.groups.front().sender))
        {
            sk8pc::Logf("[online] %s: this console's turn came with %u groups of player %d left: dropped\n", Label(),
                        static_cast<unsigned int>(gTurns.groups.size()), gTurns.groups.front().sender);
            gTurns.groups.clear();
        }
        else
            return;
    }
    gTurns.sequencer = lead;
    sk8pc::Logf("[online] %s: player %d's turn: this console %s the game\n", Label(), gTurns.activePlayer, lead ? "runs" : "replays");
    if (lead)
        DeliverLate();
}

} // namespace

// ---- Hooks ---------------------------------------------------------------------------------------------------------

bool TurnsRunning()
{
    return gTurns.activity != NULL;
}

bool LocalPlays()
{
    return gTurns.activity != NULL && (gTurns.simultaneous || gTurns.activePlayer == gTurns.localPlayer);
}

bool LocalWatched()
{
    return gTurns.activity != NULL && !gTurns.simultaneous && gTurns.activePlayer == gTurns.localPlayer;
}

void TurnsReset()
{
    if (gTurns.activity != NULL)
        sk8pc::Logf("[online] %s: the game was left\n", Label());
    Forget();
    gEarly.clear();
    gEndAsked = false;
}

void HostEndedChallenge()
{
    if (gTurns.activity != NULL && gTurns.ended)
        return;
    gEndAsked = true;
    if (gTurns.activity != NULL)
        sk8pc::Logf("[online] %s: the host ends the battle (%s)\n", Label(), gTurns.sequencer ? "this console puts the end in its next group" : "the console that runs the game puts it in its group");
    else
        sk8pc::Logf("[online] the host ends the battle: before this console's graph runs\n");
}

void TurnsChallengeReset()
{
    gEndAsked = false;
}

bool SpotBattleInPlay()
{
    if (gTurns.activity == NULL || gTurns.type != Sk8::Challenge::eChallengeTypes_OwnTheSpot || gTurns.ended || gEndAsked)
        return false;
    return strcmp(gTurns.stateName, "post_skate") != 0 && strcmp(gTurns.stateName, "challenge_teardown") != 0
           && strcmp(gTurns.stateName, "complete") != 0;
}

const char *EndlessRoundText(int round)
{
    if (gTurns.activity == NULL || gTurns.type != Sk8::Challenge::eChallengeTypes_OwnTheSpot || !gTurns.infiniteRounds)
        return NULL;
    static char text[32];
    _snprintf_s(text, sizeof(text), _TRUNCATE, "Round %d", round);
    return text;
}

void ScriptAttribute(const ChallengeRuntime::cActivity *activity, const char *field, lua_State *lua)
{
    // PC: a Spot Battle's rounds (self.NumRounds, read where a round ends: challenge_setup's stateenter and the turn's
    // timerexpired). Under Infinite Rounds no last round comes. The console that runs the game answers for every console.
    if (activity == NULL || activity != gTurns.activity || gTurns.type != Sk8::Challenge::eChallengeTypes_OwnTheSpot || field == NULL
        || strcmp(field, "NumRounds") != 0 || lua == NULL || !lua_isnumber(lua, -1))
        return;
    float rounds = static_cast<float>(lua_tonumber(lua, -1));
    if (gTurns.infiniteRounds)
        rounds = kEndlessRounds;
    ScriptAnswer(kScriptNumRounds, -1, rounds);
    lua_pop(lua, 1);
    lua_pushnumber(lua, static_cast<lua_Number>(rounds));
}

void BeforeScriptDispatch()
{
    Follow();
    if (gTurns.activity == NULL)
        return;
    ++gTurns.ticks;
    gTurns.dispatching = true;
    gTurns.recording.messages.clear();
    gTurns.recording.answers.clear();
    gTurns.recording.timersMade.clear();
    gTurns.recording.path.clear();
    gTurns.recording.state = gTurns.state;
    // The sequencer's timers this tick are those of the group it sends at its end; a watcher's, of the group it replays.
    gTurns.timerContext = gTurns.groupNumber + 1;
    gTurns.siteCounts.clear();
    Decide();
    if (!gTurns.sequencer)
        gTurns.timerContext = 0;
    if (gTurns.sequencer)
    {
        DeliverEvents();
        ReleaseTimers();
        EndIfAsked();
    }
    else
        ReplayGroup();
}

void AfterScriptDispatch()
{
    if (gTurns.activity == NULL || !gTurns.dispatching)
        return;
    if (!gTurns.sequencer && gTurns.replaying)
        TakeRestOfPath();
    gTurns.dispatching = false;
    if (gTurns.sequencer)
    {
        if (!gTurns.recording.messages.empty())
        {
            gTurns.recording.number = ++gTurns.groupNumber;
            ++gTurns.groupsSent;
            gTurns.recording.tick = LocalTick();
            SendGroup(gTurns.recording);
        }
        else if (!gTurns.recording.answers.empty() && gTurns.ticks > 1)
            // (On the graph's first tick every console runs its own start, answering for itself.)
            sk8pc::Logf("[online] %s: %u answers with no message to send\n", Label(), static_cast<unsigned int>(gTurns.recording.answers.size()));
    }
    else if (gTurns.replaying)
    {
        // The timers only this console made (a branch on its own player) run out here; those it did not make, the
        // sequencer need not wait for.
        for (size_t i = 0; i < gTurns.madeThisTick.size(); ++i)
        {
            if (!Contains(gTurns.replayedMade, gTurns.madeThisTick[i]) && gTurns.localTimers.size() < 64)
            {
                gTurns.localTimers.push_back(gTurns.madeThisTick[i]);
                sk8pc::Logf("[online] %s: timer %d made replaying group %u (in %s) is this console's own: the group made %u timers\n", Label(),
                            gTurns.madeThisTick[i], gTurns.replayNumber, gTurns.stateName, static_cast<unsigned int>(gTurns.replayedMade.size()));
            }
        }
        for (size_t i = 0; gTurns.simultaneous && i < gTurns.replayedMade.size(); ++i)
        {
            if (!Contains(gTurns.madeThisTick, gTurns.replayedMade[i]))
            {
                SendNotice(gTurns.replayedMade[i], 0);
                sk8pc::Logf("[online] %s: timer %d of group %u was not made here (%u made replaying it): its expiry waits for no copy of this console's\n",
                            Label(), gTurns.replayedMade[i], gTurns.replayNumber, static_cast<unsigned int>(gTurns.madeThisTick.size()));
            }
        }
        gTurns.madeThisTick.clear();
        gTurns.replayedMade.clear();
        if (!gTurns.answers.empty() || gTurns.mismatches != 0)
            sk8pc::Logf("[online] %s: group %u replayed with %u answers left and %u mismatched\n", Label(), gTurns.replayNumber,
                        static_cast<unsigned int>(gTurns.answers.size()), gTurns.mismatches);
        gTurns.answers.clear();
        gTurns.replaying = false;
        gTurns.replayPath.clear();
    }
    gTurns.recording.messages.clear();
    gTurns.recording.answers.clear();
    gTurns.recording.timersMade.clear();
    gTurns.recording.path.clear();
}

bool RouteScriptMessage(ChallengeRuntime::cActivity &activity, const Hermes::Message &message)
{
    const bool routed = gRouting;
    gTurns.ownTimerHandler = false;
    if (gTurns.activity == NULL)
        return !routed;
    if (&activity != gTurns.activity)
        return !routed;
    if (routed || !gTurns.dispatching)
        return true;
    Message m = Decode(message);
    // The local player's own leave, and what the stream does not carry, stay this console's.
    if (m.kind == kAbandon || m.kind == kOther)
    {
        if (m.kind == kOther)
            sk8pc::Logf("[online] %s: message %08X is not in the stream\n", Label(), static_cast<unsigned int>(m.ints[0]));
        return true;
    }
    const bool skaterEvent = IsSkaterEvent(m.kind) && m.ints[0] == gTurns.localPlayer;
    if (skaterEvent)
    {
        m.player = static_cast<unsigned char>(gTurns.localPlayer);
        m.number = ++gTurns.eventsMade;
    }
    // A graph timer's expiry where every player plays at once: the sequencer's waits for the others' (ReleaseTimers).
    const bool heldTimer = m.kind == kTimerExpired && gTurns.simultaneous && m.ints[0] > kTimerBase;
    if (DeliveredLocally(m.kind))
    {
        if (gTurns.sequencer)
            Record(m);
        return true;
    }
    if (gTurns.sequencer)
    {
        if (skaterEvent)
        {
            if (!gTurns.held.empty())
            {
                // After a held expiry: it comes after that expiry.
                gTurns.ownHeld.push_back(MakeEvent(m));
                return false;
            }
            Record(m);
            TakeEvent(m);
            return true;
        }
        if (Credited(m))
            return false;
        if (m.kind == kTimerExpired && gTurns.simultaneous)
            sk8pc::Logf("[online] %s: timer %d ran out here (tick %u)%s\n", Label(), m.ints[0], LocalTick(),
                        heldTimer ? ": held for the other players' clocks" : "");
        if (heldTimer)
        {
            Held held;
            held.message = m;
            held.tick = LocalTick();
            held.ticks = gTurns.ticks;
            held.gameTick = static_cast<unsigned int>(Sk8::TheSimulation::Get().GetGameTick());
            held.duration = Duration(m.ints[0]);
            for (int player = 0; player < kPlayers; ++player)
            {
                double moment = 0.0;
                held.from[player] = player != gTurns.localPlayer && RemoteSkaterMoment(player, &moment) ? moment : -1.0;
                held.overdue[player] = false;
            }
            gTurns.held.push_back(held);
            return false;
        }
        Record(m);
        return true;
    }
    if (skaterEvent)
    {
        const Event event = MakeEvent(m);
        gTurns.ownEvents.push_back(event);
        SendEvent(event);
        return false;
    }
    // A timer only this console made: its own.
    if (m.kind == kTimerExpired && Take(gTurns.localTimers, m.ints[0]))
    {
        sk8pc::Logf("[online] %s: timer %d, this console's own, ran out here (in %s)\n", Label(), m.ints[0], gTurns.stateName);
        // Where every player plays at once its run out is told all the same: the console that runs the game does not wait
        // past its own copy, should it have one (a number that went apart here).
        if (heldTimer)
            SendNotice(m.ints[0], LocalTick());
        gTurns.ownTimerHandler = true;
        return true;
    }
    if (Credited(m))
        return false;
    if (heldTimer)
        SendNotice(m.ints[0], LocalTick());
    gTurns.waiting.push_back(m);
    return false;
}

void ScriptHandlerRuns(const ChallengeRuntime::cActivity *activity, bool starts)
{
    if (gTurns.activity == NULL || activity != gTurns.activity)
        return;
    gTurns.handlers += starts ? 1 : -1;
    if (gTurns.handlers < 0)
        gTurns.handlers = 0;
}

void ScriptMessageHandled()
{
    gTurns.ownTimerHandler = false;
}

void ScriptChangeStateAsked(const ChallengeRuntime::cActivity *activity, unsigned int stateNameHash)
{
    if (activity != gTurns.activity || activity == NULL || gTurns.sequencer || !gTurns.ownTimerHandler || gTurns.ownTimerStates.size() >= 16)
        return;
    gTurns.ownTimerStates.push_back(stateNameHash);
}

bool ScriptStateAllowed(const ChallengeRuntime::cActivity &activity, const char *stateName)
{
    // The graph's states follow the console that runs it (a lockstep game's state changes on every console alike): a
    // timer this console alone made (a branch on its own player, or one whose number went apart from that console's)
    // changes no state here. The stream's groups take the game there; one this console's game does not follow, it is
    // taken to (TakeRestOfPath).
    if (&activity != gTurns.activity || gTurns.sequencer || gTurns.ownTimerStates.empty() || stateName == NULL)
        return true;
    const unsigned int named = stringhash32(stateName);
    for (std::vector<unsigned int>::iterator it = gTurns.ownTimerStates.begin(); it != gTurns.ownTimerStates.end(); ++it)
    {
        if (*it != named)
            continue;
        gTurns.ownTimerStates.erase(it);
        if (gTurns.replaying && gTurns.pathTaken < gTurns.replayPath.size() && gTurns.replayPath[gTurns.pathTaken] == named)
            return true;   // the group it replays enters it too
        sk8pc::Logf("[online] %s: a timer of this console's own asked for %s (in %s): not entered, the game there decides its states\n",
                    Label(), stateName, gTurns.stateName);
        return false;
    }
    return true;
}

void ScriptStateEntered(const ChallengeRuntime::cActivity &activity, const char *stateName)
{
    if (&activity != gTurns.activity)
        return;
    gTurns.state = Hash(stateName);
    const size_t length = stateName != NULL ? strlen(stateName) : 0;
    const size_t kept = length < sizeof(gTurns.stateName) - 1 ? length : sizeof(gTurns.stateName) - 1;
    if (kept != 0)
        memcpy(gTurns.stateName, stateName, kept);
    gTurns.stateName[kept] = '\0';
    // The states a group's tick entered (the sequencer's), and on a watcher replaying it, whether its graph follows them.
    const unsigned int named = stringhash32(stateName != NULL ? stateName : "");
    if (gTurns.sequencer && gTurns.dispatching)
    {
        if (gTurns.recording.path.size() < kMostPathStates)
            gTurns.recording.path.push_back(named);
    }
    else if (gTurns.replaying)
    {
        if (gTurns.pathTaken < gTurns.replayPath.size() && gTurns.replayPath[gTurns.pathTaken] == named)
            ++gTurns.pathTaken;
        else if (gTurns.pathStrays++ == 0)
            sk8pc::Logf("[online] %s: replaying group %u this console's game entered %s, which the game there did not (%u of its %u states "
                        "entered)\n", Label(), gTurns.replayNumber, gTurns.stateName, static_cast<unsigned int>(gTurns.pathTaken),
                        static_cast<unsigned int>(gTurns.replayPath.size()));
    }
}

int ScriptTimerId(int id)
{
    if (gTurns.activity == NULL || gTurns.handlers == 0)
        return id;
    // The place: the script function calling the native (its chunk's name, its lines) and the line of the call.
    unsigned int site[4] = { 0, 0, 0, 0 };
    lua_State *lua = ChallengeRuntime::cChallengeSystem::GetLuaStateManager().GetLuaState();
    lua_Debug ar;
    memset(&ar, 0, sizeof(ar));
    if (lua != NULL && lua_getstack(lua, 1, &ar) != 0 && lua_getinfo(lua, "Sl", &ar) != 0)
    {
        site[0] = Hash(ar.source);
        site[1] = static_cast<unsigned int>(ar.linedefined);
        site[2] = static_cast<unsigned int>(ar.lastlinedefined);
        site[3] = static_cast<unsigned int>(ar.currentline);
    }
    const unsigned long long place = (static_cast<unsigned long long>(site[0]) << 32) ^ (static_cast<unsigned long long>(site[1]) << 24)
                                     ^ (static_cast<unsigned long long>(site[2]) << 12) ^ site[3];
    unsigned int made = 0;
    for (size_t i = 0; i < gTurns.siteCounts.size() && made == 0; ++i)
    {
        if (gTurns.siteCounts[i].first == place)
            made = ++gTurns.siteCounts[i].second;
    }
    if (made == 0)
    {
        gTurns.siteCounts.push_back(std::make_pair(place, 1u));
        made = 1;
    }
    const unsigned int words[6] = { gTurns.timerContext, site[0], site[1], site[2], site[3], made };
    unsigned int hash = 2166136261u;
    for (int i = 0; i < 6; ++i)
    {
        for (int b = 0; b < 4; ++b)
            hash = (hash ^ ((words[i] >> (8 * b)) & 0xFFu)) * 16777619u;
    }
    int timer = kTimerBase + 1 + static_cast<int>(hash % static_cast<unsigned int>(kTimerBase - 1));
    ++gTurns.timers;
    gTurns.created.push_back(timer);
    if (gTurns.created.size() > 64)
        gTurns.created.pop_front();
    // Every console logs the graph's timers it makes with what numbers them (two consoles' logs side by side show where a
    // timer's number went apart).
    const char *where;
    if (gTurns.sequencer && gTurns.dispatching)
    {
        gTurns.recording.timersMade.push_back(timer);
        where = "in this console's group";
    }
    else if (gTurns.timerContext != 0)
    {
        if (!gTurns.sequencer && gTurns.replaying && TestOtherNumber())
        {
            timer = timer >= 2 * kTimerBase - 1 ? kTimerBase + 1 : timer + 1;
            gTurns.created.back() = timer;
            sk8pc::Logf("[online] %s: TEST: timer numbered %d here\n", Label(), timer);
        }
        gTurns.madeThisTick.push_back(timer);
        where = gTurns.sequencer ? "between dispatches, in no group" : gTurns.dispatching ? "replaying" : "between dispatches";
    }
    else
    {
        if (gTurns.localTimers.size() < 64)
            gTurns.localTimers.push_back(timer);   // made outside any group: this console's alone
        where = "outside any group: this console's own";
    }
    sk8pc::Logf("[online] %s: timer %d made %s (context %u, line %u of %u-%u of %08X, %u. there, in %s)\n", Label(), timer, where,
                gTurns.timerContext, site[3], site[1], site[2], site[0], made, gTurns.stateName);
    return timer;
}

void ScriptActivePlayer(int playerIndex)
{
    if (gTurns.activity == NULL || gTurns.handlers == 0 || playerIndex == gTurns.activePlayer)
        return;
    gTurns.activePlayer = playerIndex;
}

void ScriptTimersUpdate()
{
    // A watcher of a turn-based game: the turn player's console runs the round on its own clock, so the copies here of
    // the graph's timers (the HUD's countdown among them) go as far as that player's skater's moment shown here went
    // since the last update, as the Skate 2 PC port's round runs on the pacing player's ticks: a slower turn player's
    // countdown is slower on every console. While this console runs the game, or the turn player's skater does not show
    // here, they go on this console's own clock.
    const bool paced = gTurns.paced;
    gTurns.timerSteps = 1;
    gTurns.paced = false;
    if (gTurns.activity == NULL || gTurns.sequencer || gTurns.simultaneous)
        return;
    const int pacer = Driver();
    double moment = 0.0;
    if (pacer == gTurns.localPlayer || !RemoteSkaterMoment(pacer, &moment) || moment < 0.0)
        return;
    const unsigned int shown = static_cast<unsigned int>(moment);
    gTurns.paced = true;
    if (!paced || pacer != gTurns.pacer)
    {
        if (pacer != gTurns.pacer)
            sk8pc::Logf("[online] %s: the game's timers here follow player %d's clock\n", Label(), pacer);
        gTurns.pacer = pacer;
        gTurns.pacedTick = shown;
        return;
    }
    const int ahead = static_cast<int>(shown - gTurns.pacedTick);
    gTurns.timerSteps = ahead < 0 ? 0 : (ahead > kMostTimerSteps ? kMostTimerSteps : ahead);
    gTurns.pacedTick += static_cast<unsigned int>(gTurns.timerSteps);
    gTurns.pacedSteps += static_cast<unsigned int>(gTurns.timerSteps);
    if (++gTurns.pacedUpdates == 600)
    {
        sk8pc::Logf("[online] %s: the game's timers here went %u ticks in 600 updates, on player %d's clock\n", Label(), gTurns.pacedSteps, pacer);
        gTurns.pacedUpdates = 0;
        gTurns.pacedSteps = 0;
    }
}

int ScriptTimerSteps(int timerId)
{
    // The graph's timers alone: not this console's own (a branch on its own player, the boundary's).
    if (gTurns.activity == NULL || timerId <= kTimerBase || Contains(gTurns.localTimers, timerId))
        return 1;
    return gTurns.timerSteps;
}

void ScriptTimerStarts(int timerId, int ticks)
{
    if (gTurns.activity == NULL || timerId <= kTimerBase)
        return;
    // A run that starts again: an expiry of the old run held here is no longer the graph's.
    DropHeld(timerId, "restarted");
    const unsigned int run = ticks > 0 ? static_cast<unsigned int>(ticks) : 0u;
    for (size_t i = 0; i < gTurns.durations.size(); ++i)
    {
        if (gTurns.durations[i].first == timerId)
        {
            gTurns.durations[i].second = run;
            return;
        }
    }
    gTurns.durations.push_back(std::make_pair(timerId, run));
    if (gTurns.durations.size() > kMostDurations)
        gTurns.durations.erase(gTurns.durations.begin());
}

void ScriptTimerRemoved(int timerId)
{
    if (gTurns.activity == NULL || timerId <= kTimerBase)
        return;
    DropHeld(timerId, "removed");
}

namespace {

// A native's answer: the sequencer records it, a replaying watcher takes the sequencer's.
bool Answered(int native, unsigned int &bits)
{
    if (gTurns.activity == NULL || gTurns.handlers == 0 || !gTurns.dispatching)
        return false;
    if (gTurns.sequencer)
    {
        Answer answer;
        answer.native = static_cast<unsigned char>(native);
        answer.bits = bits;
        gTurns.recording.answers.push_back(answer);
        return false;
    }
    if (!gTurns.replaying)
        return false;
    if (gTurns.answers.empty() || gTurns.answers.front().native != native)
    {
        if (gTurns.mismatches++ == 0)
            sk8pc::Logf("[online] %s: native %d asked, %s next in group %u (in %s)\n", Label(), native,
                        gTurns.answers.empty() ? "no answer" : "another answer", gTurns.replayNumber, gTurns.stateName);
        return false;
    }
    bits = gTurns.answers.front().bits;
    gTurns.answers.pop_front();
    return true;
}

// A physics native on the sequencer: the snapshot's value for another player's skater (or for an event of its own
// delivered late).
int FromSnapshot(int native, int player, int value)
{
    if (!gTurns.sequencer || gTurns.handlers == 0)
        return value;
    // The tick of the event being delivered, whoever's it is (the player's own clock).
    if (native == kScriptGameTick)
        return gTurns.eventSnapshot != NULL ? gTurns.eventSnapshot->gameTick : value;
    const Snapshot *snapshot = SnapshotFor(player);
    if (snapshot == NULL)
        return value;
    switch (native)
    {
        case kScriptCompletedAir180Count: return snapshot->air180;
        case kScriptCompletedAirStartSwitched: return snapshot->startedSwitched ? 1 : 0;
        case kScriptInAirWithValidLaunchTrick: return snapshot->validLaunch ? 1 : 0;
        case kScriptRegularStance: return snapshot->regular ? 1 : 0;
        case kScriptInAir: return snapshot->inAir ? 1 : 0;
        case kScriptInAirOrGrinding: return snapshot->inAirOrGrinding ? 1 : 0;
        case kScriptInSequence: return snapshot->inSequence ? 1 : 0;
        case kScriptDoingTrick: return snapshot->doingTrick ? 1 : 0;
        case kScriptAirGrab: return snapshot->airGrab ? 1 : 0;
        case kScriptTrickPattern: return snapshot->trickPattern ? 1 : 0;
        default: return value;
    }
}

} // namespace

void ScriptAnswer(int native, int playerIndex, int &value)
{
    value = FromSnapshot(native, playerIndex, value);
    unsigned int bits = static_cast<unsigned int>(value);
    if (Answered(native, bits))
        value = static_cast<int>(bits);
}

void ScriptAnswer(int native, int playerIndex, bool &value)
{
    int as = FromSnapshot(native, playerIndex, value ? 1 : 0);
    unsigned int bits = static_cast<unsigned int>(as);
    if (Answered(native, bits))
        as = static_cast<int>(bits);
    value = as != 0;
}

void ScriptAnswer(int native, int playerIndex, float &value)
{
    (void)playerIndex;
    unsigned int bits;
    memcpy(&bits, &value, sizeof(bits));
    if (Answered(native, bits))
        memcpy(&value, &bits, sizeof(value));
}

void ScriptAnswerPattern(int playerIndex, int challengeType, bool &matched)
{
    if (gTurns.sequencer && gTurns.handlers != 0 && challengeType >= 0 && challengeType < Sk8::Challenge::eSkateChallengeType_Count)
    {
        const Snapshot *snapshot = SnapshotFor(playerIndex);
        if (snapshot != NULL)
            matched = snapshot->matched[challengeType];
    }
    unsigned int bits = matched ? 1u : 0u;
    if (Answered(kScriptMatchedPattern, bits))
        matched = bits != 0;
}

void ScriptAnswerTimer(int native, int timerId, float &time)
{
    // The time of the event's player's own copy of the timer at its event.
    if (gTurns.sequencer && gTurns.handlers != 0 && gTurns.eventSnapshot != NULL)
    {
        const Snapshot &snapshot = *gTurns.eventSnapshot;
        for (unsigned int i = 0; i < snapshot.timerCount; ++i)
        {
            if (snapshot.timers[i].id == timerId && snapshot.timers[i].countup == (native == kScriptCountupTime))
            {
                time = snapshot.timers[i].time;
                break;
            }
        }
    }
    unsigned int bits;
    memcpy(&bits, &time, sizeof(bits));
    if (Answered(native, bits))
        memcpy(&time, &bits, sizeof(time));
}

void ScriptAnswerTrickType(int playerIndex, int trickType, bool &doing)
{
    if (gTurns.sequencer && gTurns.handlers != 0 && trickType >= 0 && trickType < 32)
    {
        const Snapshot *snapshot = SnapshotFor(playerIndex);
        if (snapshot != NULL)
            doing = (snapshot->trickTypes & (1u << trickType)) != 0;
    }
    unsigned int bits = doing ? 1u : 0u;
    if (Answered(kScriptDoingTrickType, bits))
        doing = bits != 0;
}

bool ScriptAirAnswer(int playerIndex, int &spin180Count, bool &startedSwitched)
{
    if (gTurns.activity == NULL || gTurns.handlers == 0 || !gTurns.dispatching || (!gTurns.sequencer && !gTurns.replaying))
        return false;
    if (gTurns.sequencer)
    {
        const Snapshot *snapshot = SnapshotFor(playerIndex);
        if (snapshot != NULL)
        {
            spin180Count = snapshot->air180;
            startedSwitched = snapshot->startedSwitched;
        }
    }
    unsigned int spin = static_cast<unsigned int>(spin180Count);
    unsigned int switched = startedSwitched ? 1u : 0u;
    const bool spinAnswered = Answered(kScriptCompletedAir180Count, spin);
    const bool switchedAnswered = Answered(kScriptCompletedAirStartSwitched, switched);
    if (spinAnswered && switchedAnswered)
    {
        spin180Count = static_cast<int>(spin);
        startedSwitched = switched != 0;
    }
    return gTurns.sequencer || (spinAnswered && switchedAnswered);
}

bool ScriptPatternSequence(int playerIndex, const Sk8::Physics::PhysOut *physOut, bool byType, bool &newSequence)
{
    if (gTurns.activity == NULL || gTurns.handlers == 0 || !gTurns.dispatching || (!gTurns.sequencer && !gTurns.replaying))
        return false;
    Sequence sequence;
    if (gTurns.sequencer)
    {
        const Snapshot *snapshot = SnapshotFor(playerIndex);
        sequence = snapshot != NULL ? snapshot->sequence : SequenceOf(physOut);
        // Its length, then its bytes, an answer each.
        Writer w;
        WriteSequence(w, sequence);
        unsigned int length = static_cast<unsigned int>(w.bytes.size());
        Answered(kScriptSequence, length);
        for (size_t i = 0; i < w.bytes.size(); ++i)
        {
            unsigned int bits = w.bytes[i];
            Answered(kScriptSequence, bits);
        }
    }
    else
    {
        // The sequencer's sequence: its length, then its bytes.
        std::vector<unsigned char> bytes;
        unsigned int length = 0;
        bool read = Answered(kScriptSequence, length);
        for (unsigned int i = 0; read && i < length && i < 64; ++i)
        {
            unsigned int bits = 0;
            read = Answered(kScriptSequence, bits);
            bytes.push_back(static_cast<unsigned char>(bits));
        }
        Reader r(bytes.data(), static_cast<unsigned int>(bytes.size()));
        if (!read || bytes.empty() || !ReadSequence(r, sequence) || !r.Done())
        {
            if (gTurns.mismatches++ == 0)
                sk8pc::Logf("[online] %s: no sequence answer in group %u\n", Label(), gTurns.replayNumber);
            return false;
        }
    }
    newSequence = false;
    if (sequence.completed)
    {
        Sk8::Quicklist<Sk8::Score::Scorable, 4> scorables;
        for (unsigned int i = 0; i < sequence.count; ++i)
        {
            Sk8::Score::Scorable scorable;
            scorable.InitFromTrickIndex(sequence.tricks[i]);
            scorables.Add(scorable);
        }
        Sk8::BE::SkateMissionBackEnd *mission = Sk8::BE::MissionBackEndManager::GetSkateMission();
        newSequence = byType ? mission->AddSkateSequenceType(sequence.stored, scorables) : mission->AddSkateSequence(sequence.stored, scorables);
    }
    return true;
}

void ScriptReceived(unsigned long long userId, const unsigned char *data, unsigned int size)
{
    if (size < 9)
        return;
    Reader r(data, size);
    const unsigned int piece = r.U8();
    const unsigned long long key = r.U64();
    if (gTurns.activity == NULL || key != gTurns.key)
    {
        // A piece of a challenge this console's graph has not started yet (its first groups): kept until it does.
        if (gEarly.size() < 256)
        {
            std::vector<unsigned char> copy(8 + size);
            memcpy(copy.data(), &userId, 8);
            memcpy(copy.data() + 8, data, size);
            gEarly.push_back(copy);
        }
        return;
    }
    const int sender = PlayerOfUser(userId);
    if (sender < 0 || sender == gTurns.localPlayer)
        return;
    if (piece == kPieceGroup)
    {
        Group group;
        group.sender = static_cast<unsigned char>(sender);
        group.number = r.U32();
        group.tick = r.U32();
        group.state = r.U32();
        group.arrived = GetTickCount64();
        const unsigned int messages = r.U8();
        for (unsigned int i = 0; i < messages && !r.Bad(); ++i)
        {
            Message m;
            if (!ReadMessage(r, m))
                break;
            group.messages.push_back(m);
        }
        const unsigned int answers = r.U32();
        for (unsigned int i = 0; i < answers && !r.Bad() && i < 4096; ++i)
        {
            Answer answer;
            answer.native = static_cast<unsigned char>(r.U8());
            answer.bits = r.U32();
            group.answers.push_back(answer);
        }
        const unsigned int timers = r.U8();
        for (unsigned int i = 0; i < timers && !r.Bad(); ++i)
            group.timersMade.push_back(static_cast<int>(r.U32()));
        const unsigned int states = r.U8();
        for (unsigned int i = 0; i < states && i < kMostPathStates && !r.Bad(); ++i)
            group.path.push_back(r.U32());
        group.localEnd = false;
        if (r.Bad() || group.messages.size() != messages || group.path.size() != states)
        {
            sk8pc::Logf("[online] %s: a group of player %d did not read\n", Label(), sender);
            return;
        }
        if (gTurns.sequencer)
        {
            sk8pc::Logf("[online] %s: player %d sent group %u while this console runs the game: dropped\n", Label(), sender, group.number);
            return;
        }
        gTurns.groups.push_back(group);
    }
    else if (piece == kPieceEvent)
    {
        Event event;
        event.tick = r.U32();
        event.arrived = GetTickCount64();
        if (!ReadMessage(r, event.message) || event.message.player != sender || !IsSkaterEvent(event.message.kind))
        {
            sk8pc::Logf("[online] %s: an event of player %d did not read\n", Label(), sender);
            return;
        }
        Snapshot &s = event.snapshot;
        memset(&s, 0, sizeof(s));
        const unsigned int flags = r.U8();
        s.valid = (flags & 1) != 0;
        s.startedSwitched = (flags & 2) != 0;
        s.validLaunch = (flags & 4) != 0;
        s.regular = (flags & 8) != 0;
        s.air180 = static_cast<int>(r.U32());
        const unsigned int matched = r.U8();
        for (int type = 0; type < Sk8::Challenge::eSkateChallengeType_Count; ++type)
            s.matched[type] = (matched & (1u << type)) != 0;
        bool read = ReadSequence(r, s.sequence);
        s.gameTick = static_cast<int>(r.U32());
        const unsigned int more = r.U8();
        s.inAir = (more & 1) != 0;
        s.inAirOrGrinding = (more & 2) != 0;
        s.inSequence = (more & 4) != 0;
        s.doingTrick = (more & 8) != 0;
        s.airGrab = (more & 16) != 0;
        s.trickPattern = (more & 32) != 0;
        s.trickTypes = r.U32();
        s.timerCount = r.U8();
        read = read && s.timerCount <= kMostTimers;
        for (unsigned int i = 0; read && i < s.timerCount; ++i)
        {
            s.timers[i].id = static_cast<int>(r.U32());
            s.timers[i].countup = r.U8() != 0;
            const unsigned int bits = r.U32();
            memcpy(&s.timers[i].time, &bits, sizeof(bits));
        }
        if (!read || r.Bad())
        {
            sk8pc::Logf("[online] %s: an event of player %d did not read\n", Label(), sender);
            return;
        }
        if (event.message.number > gTurns.delivered[sender])
            gTurns.events[sender].push_back(event);
    }
    else if (piece == kPieceTimer)
    {
        Notice notice;
        notice.tick = r.U32();
        notice.timer = static_cast<int>(r.U32());
        notice.arrived = GetTickCount64();
        if (r.Bad())
        {
            sk8pc::Logf("[online] %s: a timer of player %d did not read\n", Label(), sender);
            return;
        }
        if (!gTurns.sequencer || !gTurns.simultaneous)
            return;
        sk8pc::Logf("[online] %s: player %d's copy of timer %d %s (its tick %u)\n", Label(), sender, notice.timer,
                    notice.tick != 0 ? "ran out" : "was never made", notice.tick);
        std::vector<Notice> &notices = gTurns.notices[sender];
        if (notices.size() >= kMostNotices)
            notices.erase(notices.begin());
        notices.push_back(notice);
    }
}

} // namespace Sk8Online
