// port/online/include/online_hooks.h - what the game's online hooks call (SK8_ONLINE(...) lines, docs/online/README.md).
// Included by the generated sk8online_config.h, which every game library force-includes.
#ifndef SK8ONLINE_HOOKS_H
#define SK8ONLINE_HOOKS_H

#if defined(__cplusplus)

struct lua_State;

namespace DataSystem {

class DataProvider;

} // namespace DataSystem

namespace Sk8 {

class Actor;
class INetwork;
class SkaterManager;

namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Camera {

class CameraFrame;

} // namespace Camera

namespace FE {

class OnlineEventLog;

} // namespace FE

} // namespace Sk8

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Hermes {

class Message;

} // namespace Hermes

namespace Sk8Online {

// Online play is compiled in and not switched off for this run (SK8_ONLINE=0).
bool Enabled();

// The network of an online game (SimController::Reset): each console simulates its own skater and sends its replay
// data (in place of Net::OnlineNetwork's lockstep).
Sk8::INetwork *CreateGameNetwork(int syncLevel);

// The replay frames (game/puppets.cpp), from SkaterPresentation::DoSubmit, which adds the remote players' skaters after
// the simulation's. Once a submit, before its skaters, with the pose layout (InitOffsets' bone counts): this console's
// tick, and the remote skaters that show at it.
void BeginSkaterSubmit(const Sk8::SkaterManager &skaters, int bonesQ4, int bonesQ3, int bonesT);
// How many remote skaters follow the simulation's skaterCount ones (PLAYER_COUNT in all at most).
unsigned int RemoteSkaterCount(unsigned int skaterCount);
// A simulated skater's SkaterPresentation::Data: the local skater's is kept to send.
void SubmitSkaterData(const void *skaterData);
// After the simulation's skaters' data: the remote skaters' (their pose offsets go on from poseOffset).
void SubmitRemoteData(DataSystem::DataProvider *provider, unsigned int skaterCount, unsigned int &submittedCount, int &poseOffset);
// The local skater's pose as WriteSkater compressed it (its rotation and translation work buffers).
void CaptureLocalPose(int playerID, const void *rotations, const void *translations);
// After the simulation's skaters' poses: the remote skaters', as WriteSkater lays them out.
void SubmitRemotePoses(DataSystem::DataProvider *provider);
// After the skaters: the local skater's frame goes out.
void EndSkaterSubmit();
// The menus' own texts for the online pages (SkateAptString): the text in place of a string id, or NULL. The phone's Online
// page lists Online Name for Community and Lobby Browser for News (EA's shared media and news, which the PC has no service
// for).
const char *MenuText(const char *id, unsigned int colour);
// The online name (game/name.cpp). EditName (the Online page's item picked): opens the game's keyboard on the name; true
// when it did.
bool EditName();
// The sign-in's name (StateOnlineSignIn::ConnectToPlasma): a player signs in with a name of its own choice.
// AskSignInName, before it connects: true when the player has none yet: the keyboard asks (a silent sign-in declines), and
// SignInName says how that goes. SignInNameRefused: the connection failed over the name, and the sign-in asks again.
enum SignInNameState
{
    kSignInName_None,       // no question: the sign-in goes on
    kSignInName_Asking,     // the keyboard is open
    kSignInName_Given,      // a name was typed
    kSignInName_Declined    // no name: no sign-in
};
bool AskSignInName(bool silent);
int SignInName();
bool SignInNameRefused();
// The lobby phone's Start the Event (StateSmartPhone): the host of a room may start its challenge alone (the original
// asked for more players).
bool HostStartsAlone();
// The host's Challenge Options and End Challenge (game/options.cpp). The pause menu's online rows, after its own
// (PcSettings::kPage_PauseOnline): CHALLENGE OPTIONS, the host's in lobby skate of a challenge's room (greyed for a
// challenge without options), END CHALLENGE, the host's while a Spot Battle plays. PauseRowSelect (A): true when the row
// opens the CHALLENGE OPTIONS page (End Challenge asks in a popup of its own).
int PauseRowCount();
const char *PauseRowText(int row);
bool PauseRowEnabled(int row);
bool PauseRowSelect(int row);
// The CHALLENGE OPTIONS page (PcSettings::kPage_ChallengeOptions): the room's challenge's options as "#<LABEL>: <VALUE>"
// rows ("INFINITE ROUNDS: ON / OFF" for a Spot Battle); Left, Right or A (dir -1, +1, 0) turns one.
int ChallengeOptionCount();
const char *ChallengeOptionText(int row);
void ChallengeOptionChange(int row, int dir);
// The phone's online page (StateSmartPhone::OnlineGame). PhoneStartEvent: the host's Start the Event of a Spot Battle,
// whose popup has Infinite Rounds (true when it opened it). PhoneEndChallenge: A on the page while the host's Spot Battle
// plays (it lists no items then) asks to end it (true when it did). PhoneTipText (MenuText): the page's tip then.
bool PhoneStartEvent();
bool PhoneEndChallenge();
const char *PhoneTipText(const char *id);
// OwnTheSpotMissionBackEnd::GetRaceHUDLapField: the HUD's round of a Spot Battle under Infinite Rounds ("Round 4": it
// has no last round to show), NULL otherwise (the game's own round of rounds).
const char *EndlessRoundText(int round);
// The lobby chat (game/chat.cpp): T opens a prompt, Enter sends its line through the server, and every member's online
// event log shows it. The log's overlay (EventLogCmdTranslator) shows the open prompt as the log's newest line:
// ChatLogCount, the lines it shows (count: the log's own); ChatLogEntry, the line at index (the log's, or the prompt)
// and its eEventLogState.
int ChatLogCount(int count);
void ChatLogEntry(const Sk8::FE::OnlineEventLog &log, int index, const char *&text, int &state);

// The challenge scripts' natives that ask about a player's skater (script/module): a remote player has none in this
// console's simulation, so they answer from its frames. RemoteSkaterShown: its skater shows (Entity.DoesSkaterExist);
// RemoteSkaterSpeed: its board speed, false for a player without a skater shown (Skate.GetPlayerSpeed).
bool RemoteSkaterShown(int playerIndex);
bool RemoteSkaterSpeed(int playerIndex, float *speed);

// AudioPresentation::DoSubmit, its skaters' records filled (PLAYER_COUNT room): the local skater's record is kept for
// its frames, and the remote skaters' records follow, from their frames; the player a challenge watches is the local
// skater (its record sounds as the local one's, the microphones follow it). The new count.
unsigned int AddRemoteAudio(void *skaterData, unsigned int count);
// AudioPresentation::DoSubmit, before its global data: where the local skater's hips are (x, y, z), for the sound
// regions the world painter has there; while a challenge watches another player, that player's (unchanged otherwise).
void WatchedAudioHips(float *hips);
// PhysOutModule_Hud::Update (game/watching.cpp): this console's skater's trick HUD record for its frames; while a
// challenge watches another player (the local skater is not in this simulation), that player's records feed the tricks
// back end as the module feeds the local skater's physics output. updateMask: the module's Sk8::SimulationFlags.
void HudUpdate(int updateMask);
// VDWriter::WriteData, its frame's records prepared (VD_ReplayHeader, VD_BailInfo, VD_OutOfBoundsInfo): this console's
// skater's visual director record for its frames; while a challenge watches another player, that player's fun meter,
// speed, bail and out of bounds replace them (the records placed again).
void SubmitVisuals(void *header, void *bail, void *outOfBounds);
// CameraPresentation::DoSubmit, its active cameras' frames filled: the game camera goes out with the local skater's
// frames; while the camera follows another player (a challenge's Online.SwitchCamera, as the original's consoles
// watched the player whose turn it is), that player's camera, from its frames, replaces them.
void SubmitCameraFrames(Sk8::Camera::CameraFrame *frames, unsigned int count);
// CameraManager::GameCameraControllerUpdateFinished: the camera counts as ready while it shows another player's camera
// (SubmitCameraFrames), as when the game camera has no skater to follow yet: else the presentation would record
// nothing, and the screen would hold the frame from before the switch.
bool CameraFollowsRemote();
// CameraManager::OnLocalSkaterChanged and OnSkaterCreated: the skater the game camera follows. A challenge's camera
// switch to another player names a skater this console does not simulate: the game camera stays on this console's own
// skater meanwhile, as the Skate 2 port's does (its switch only picks the camera shown), so its frames always carry
// the console's own camera, and a turn player's camera is there the moment the other consoles switch to it.
const Sk8::Actor *CameraSkater(const Sk8::Actor *actor);

// Online challenges (game/turns.cpp): one console runs the challenge's graph (the turn player's in S.K.A.T.E. and Spot
// Battle, the first player's where everyone plays at once) and streams what it delivered and what the natives below
// answered; the other consoles replay that.
// Simulation::PostUpdate, around the challenge queue's flush.
void BeforeScriptDispatch();
void AfterScriptDispatch();
// cLuaPostOffice::RouteMessage, for each activity subscribed to the message: whether it gets it.
bool RouteScriptMessage(ChallengeRuntime::cActivity &activity, const Hermes::Message &message);
// cMessageHandler::ExecuteScriptedHandler: an activity's handler starts (true) or ended (false).
void ScriptHandlerRuns(const ChallengeRuntime::cActivity *activity, bool starts);
// cActivity::EnterState: the activity's new state.
void ScriptStateEntered(const ChallengeRuntime::cActivity &activity, const char *stateName);
// cActivity::ChangeStateFromScript: a handler asked for a state (stringhash32 of its name). cActivity::EnterState, first:
// whether the state may be entered (false: a watcher's game would leave the stream's states on a timer of its own).
void ScriptChangeStateAsked(const ChallengeRuntime::cActivity *activity, unsigned int stateNameHash);
bool ScriptStateAllowed(const ChallengeRuntime::cActivity &activity, const char *stateName);
// cLuaPostOffice::RouteMessage: an activity's handlers of a message ran.
void ScriptMessageHandled();
// cLuaStateManager::ActivityMetaTable__index, the attribute's value pushed (lua's top): a Spot Battle's self.NumRounds
// under Infinite Rounds (no last round), as the console that runs the game read it, on every console.
void ScriptAttribute(const ChallengeRuntime::cActivity *activity, const char *field, lua_State *lua);
// cChallengeTimerManager's Add*Timer: the new timer's ID (id, or the graph's own number for its timers).
int ScriptTimerId(int id);
// cChallengeTimerManager::Update: ScriptTimersUpdate once a tick, then each timer goes ScriptTimerSteps(id) ticks: 1, or
// on a turn-based game's watcher the turn player's ticks its skater showed here since the last update (the round's timers
// run on that player's clock on every console). AddCountdownTimer, AddHUDCountdownTimer and ResetCountdownTimer: a
// countdown's run starts (its ticks); RemoveCountdownTimer: the graph removed one.
void ScriptTimersUpdate();
int ScriptTimerSteps(int timerId);
void ScriptTimerStarts(int timerId, int ticks);
void ScriptTimerRemoved(int timerId);
// Skate.UpdateCurrentPlayerIndex, Skate.ResetSkateTrackers (0): the S.K.A.T.E. mission's active player;
// HUD.SetActivePlayerIndex: a Spot Battle turn's player.
void ScriptActivePlayer(int playerIndex);
// The natives whose answers differ between consoles: each passes its answer (computed here) through ScriptAnswer, which
// records it on the console that runs the graph and replaces it with that console's elsewhere. playerIndex: the player
// asked about (-1 none).
enum ScriptNative
{
    kScriptSkaterExists = 1,
    kScriptPlayerDisconnected,
    kScriptOnlineSkaters,
    kScriptCountupTime,
    kScriptCountdownTime,
    kScriptInAirWithValidLaunchTrick,
    kScriptCompletedAir180Count,
    kScriptCompletedAirStartSwitched,
    kScriptMatchedPattern,
    kScriptRegularStance,
    kScriptPlayerSpeed,
    kScriptSequence,
    kScriptGameTick,
    kScriptRandom,
    kScriptReplayFrame,
    kScriptInAir,
    kScriptInAirOrGrinding,
    kScriptInSequence,
    kScriptDoingTrick,
    kScriptDoingTrickType,
    kScriptAirGrab,
    kScriptTrickPattern,
    kScriptAssetLoaded,
    kScriptNumRounds
};
void ScriptAnswer(int native, int playerIndex, int &value);
void ScriptAnswer(int native, int playerIndex, bool &value);
void ScriptAnswer(int native, int playerIndex, float &value);
// Skate.MatchedPattern.
void ScriptAnswerPattern(int playerIndex, int challengeType, bool &matched);
// ChallengeTimer.GetCountupTime and GetCountdownTime (kScriptCountupTime, kScriptCountdownTime): a timer's time; during
// another player's event, that player's own copy's then.
void ScriptAnswerTimer(int native, int timerId, float &time);
// Trick.IsDoingTrickType.
void ScriptAnswerTrickType(int playerIndex, int trickType, bool &doing);
// SkateMissionBackEnd::AddSkateTrick (Trick.SetPatternLastTrick): the leader's air (its 180 spins, started switched),
// which it reads from that player's skater. True when the stream answered (the mirror gesture follows).
bool ScriptAirAnswer(int playerIndex, int &spin180Count, bool &startedSwitched);
// Trick.SetPatternLastSequence (byType false) and SetPatternLastSequenceType: true when the stream took the native (the
// sequence the skater completed recorded or replayed, handed to the S.K.A.T.E. mission; its answer in newSequence).
bool ScriptPatternSequence(int playerIndex, const Sk8::Physics::PhysOut *physOut, bool byType, bool &newSequence);

} // namespace Sk8Online

#endif

#endif // SK8ONLINE_HOOKS_H
