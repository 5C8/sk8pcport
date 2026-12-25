# Online play

Online play for the PC port: the game's own online front end (the Sidekick's Online pages, the
online flow states, `Sk8::Net`) on a server of the port's own, with a netcode that sends each
skater's replay data instead of the original's pad-input lockstep.

The netcode, the transport and the server's lobby, relay and matchmaking machinery come from the
Skate 2 PC port's online code (`skate2-net`). The rules the server plays by are Skate 1's: the
server takes the place of EA's reset server ("RB"), the dedicated host every Skate 1 online game
ran on.

## Pieces

| Piece | Where | Language |
| --- | --- | --- |
| Plasma service hub of the PC: the connection, users, game browser, game manager and transactions the game's online code calls | `port/online/hub` | C++ |
| Replay-frame network of an online game (`INetwork`) and the remote skaters | `port/online/game` | C++ |
| Transport, encryption, replay-frame codec, protocol, client, server | `port/online/rust/sk1net` | Rust |
| C interface of the client for the C++ side | `port/online/rust/sk1net-ffi` | Rust |
| The dedicated server | `port/online/rust/sk1-server` | Rust |

### Why the seam is the Plasma service hub

The game's online code is complete in the decompilation and runs on the PC as it is. It reaches
the online service in two ways:

- through `Sk8::Net::Network` (input events in, output events out, transactions, messages), and
- directly through the Plasma SDK's public interfaces: `Fesl::HubSingle::Instance()` (a
  `Fesl::ServiceHub`), `Fesl::HubSingle::ConnInstance()` (a `Fesl::Connection`), and the objects
  they hand out (`GameBrowser`, `GameManager`, `GameManagerGame`, `GameManagerPlayer`,
  `PlasmaUserManager`, `PlasmaUser`, the services and their `Transactor`s). The flow states and
  `NetUtil.h` call them about ninety times (connection status checks, the game's players, the
  game host, the local user).

Every one of those is a pure virtual interface. The PC hub implements them over the port's own
client, and `Fesl::HubSingle` hands out the PC hub's objects instead of the SDK's. The game code,
`Sk8::Net` and the front end stay as decompiled; the SDK's FESL, Theater, ProtoSSL and DirtySock
game transport are not used.

## What the game expects of the service

Read from the decompiled flow (`StateOnlineSignIn`, `StateOnlinePlayNow`, `StateOnlineGame`,
`StateOnlineRecipe`, `StateSmartPhone`, `BackEndState_Sidekick`, `Sk8::Net`).

### Signing in

`IE_Connect` → `Connection::Connect`; the connection reports `OnConnectionReady` (status
`CONNECTION_READY`), `NetworkImpl::OnConnectionReady` registers its listeners on the game browser,
game manager, communicator and association manager and asks for the lobby list, and
`OE_Connected` follows. The sign-in state then loads the recent skaters (association manager) and
checks the skate celebrity achievement (achievement manager); both may fail without stopping it.

The menus allow online only for a Live-enabled, signed-in-to-Live user
(`XenonSystemHudMonitor::IsCurrentUserSignedIn(true)`, `IsCurrentUserLiveEnabled`), so the PC's
user reports that while online is on.

### Finding a game

`StateOnlinePlayNow` builds Plasma Play Now options (`Sk8::Net::PlayNowManager`):

- filters: `GameVersion` (`<version>#<world>`), then for a custom match `ChallengeType`,
  `IsRanked`, `IsPrivate`; for a quick match `IsPrivate` false and `IsRanked`;
- string preferences: the ping site (`LocationPreference`: the game browser's ping sites; with
  none the shipped code indexes site -1, so the browser always has one) and the challenge key
  (`ChallengeKeyPreference`: a fit table that takes only the requested key, or any key);
- an integer preference: the skill the challenge type ranks by;
- the search kind: `PNT_FindExistingGame`, then `PNT_FindServer` (a free reset server for a pool of
  players), then `PNT_CreateGame` (a game of this player alone). A private game goes straight to
  `PNT_CreateGame`.

`OnPlayNowJoinGame(lobby, game)` → `StateMessage_JoinGame` → `IE_JoinGame` →
`GameManager::JoinGame` → `OnGameJoined(game)` → `OE_GameJoined`. Up to six skaters a game
(`MAX_GAME_PLAYERS`), four in S.K.A.T.E. (`StateOnlinePlayNow::BuildFilters`).

### The game

Every message for the reset server goes to destination -2 (`kSendToGameHost`); a message for
every other player is a `Message_Broadcast` to the host, which hands it on as a
`Message_Broadcasted` from the original sender (`OutboundMessageQueue::QueueMessage`,
`InboundMessageQueue::Flush`).

| From the client | When |
| --- | --- |
| `GameLoadDone` | its world is loaded (`WaitForStreamer`) |
| `GameLoadRequest(n)` | it has loaded the recipes of load sequence `n` (`SendLoadRequest`) |
| `GameRecipeRequest(peer)` | it needs a player's recipe (`StateOnlineRecipe`) |
| `GameRequest` | `StartGame` (the host, from the Sidekick), `OpenPrivateGameToPublic`, `EditReplay`, `KickPlayer`, `Heartbeat` |
| `GameRequestChange(type, key)` | the host changes the challenge (`MESSAGE_ChangeChallenge`) |
| `GameResetAttributes` | the host picked the next challenge (`SelectNextChallenge`) |
| `GameComplete` | its challenge ended (`WaitingForGameToFinish`) |
| `GameResults` | its results (`ReportLocalPlayerResults`) |

| From the server | Does |
| --- | --- |
| `GameTimersData` | open, lock, max game, hurry and results display times |
| `GameAttributes` | the twelve game attributes and the room lock time |
| `GameLoadRequest(n)` | a new load sequence (a player joined: load their recipe, answer `n`) |
| `GameRecipeHead`, `GameRecipeData` | a player's recipe, in 1 KB chunks |
| `GameReset` | the six slots' players and the reset type: lobby skate or the challenge |
| `GameChange` | a change of challenge or location, announced, then committed (`mChange`) |
| `GameAllPlayersComplete` | every participant completed; or, once one has, 60 seconds later without the others (PC, the Skate 2 port's rule: every console's game ends the challenge within moments of the others, so one that has not by then is stuck, and the game takes this as its challenge's end, `StateOnlineGame::ChallengeSkate`); or 30 seconds after the host's End Challenge (PC, below) |
| `GameFinalResults` | every participant's results and progression points |
| `GameExitPostChallenge` | the results display is over |
| `GameRequest(KickPlayer)` | the player is out |

The recipe itself is uploaded as a Plasma blob (`Transaction_DeleteContentBlob`,
`Transaction_PostThumbnailBlob`, `Transaction_PostContentBlob`); the reset server serves it to the
other players.

## Netcode

The original simulates every skater on every console from the players' pad commands
(`Net::OnlineNetwork`, `Message_GameSync`). The port does not: each console simulates its own
skater, and sends that skater's replay data every tick. A remote skater is a puppet: its received
`SkaterPresentation::Data` and pose go into the data frame the presentation restores, under the
remote player's peer id, so it is drawn with that player's recipe exactly as a replay draws it.

- **No remote skater in the simulation.** A player's skater spawns from that player's own commands
  (`PlayerUI::ResetPlayer` → `Command_PlayerSpawn`), and `GameNetwork` runs only this console's
  commands, so the simulation holds the local skater alone: no hidden body to collide with.
- **Capture and injection** (`game/puppets.cpp`, hooks in `SkaterPresentation::DoSubmit`): the
  local skater's `Data` and the pose `WriteSkater` compressed go to the client; the remote players'
  skaters are added after the simulation's (count, `Data` entries, poses, as `DoSubmit` lays them
  out), with their peer id, player index and pose offsets of this frame. The presentation blends,
  draws (name tags included) and records them like any skater, so this console's replays hold them.
- **A frame**: the `Data` as 48 words, of which the root (words 32 to 38), board speed and the
  flag, opacity and wipe-out words travel; and the pose as float bones (scale, rotation,
  translation): bone 0 the hips and bone 1 the board transform (`localHipsT`, `localSkateboardT`),
  then `WriteSkater`'s 4-short rotations, 3-short rotations (hands, face) and translations decoded.
  133 bones with the shipped skeletons. The receiver compresses them back the way `WriteSkater` does.
- **Runs and the codec** are the Skate 2 port's (`sk1net::frames`), and so is when a run ends
  (`sk1net_submit_frame`'s flags): every 3rd tick in lobby skate, before and between turns and while watching;
  every 2nd while the skater plays a challenge round (its turn in S.K.A.T.E. and Spot Battle, the whole round in
  the challenges everyone plays at once: `LocalPlays`); and at a teleport and the tick after it (the frame's
  `wasteleported` bit). A run's last tick carries the pose sample (pose, audio floats, camera), and while the
  other players watch the skater (its turn in a game of turns, which every console films: `LocalWatched`) every
  tick does, the later ones with the run's first audio floats. Quantized and predicted against acknowledged
  frames, range coded.
- **The playout** is the Skate 2 port's remote skater playout, ported line for line
  (`sk1net::remote`): an arrival line gives the sender's pace and the late arrivals the delay; the
  moment shown moves at the sender's pace, never past the newest frame; the root is slerped and the
  pose blended between the samples around it; no blend crosses a teleport; a skater whose frames
  stop for 3 seconds is no longer shown. The client keeps the skaters and stamps arrivals with this
  console's tick (`sk1net_tick`, once a submit).
- **Sound**: `AudioPresentation::DoSubmit` records each skater's sound inputs (`SkaterData`: positions,
  velocities, wheels, contacts, landings, grinds, surfaces). The local record travels in the frame:
  its 72 floats (positions relative to the frame's root) with the pose samples, its 37 other words
  every tick. A remote skater's record is added after the simulation's, its positions moved to the
  root shown; the audio plays it as it plays any skater near the camera (`CSTATEMGR_Player`). A tick
  the playout shows twice drops its one-off events (wheel landings, banked points). The player a challenge watches
  (below) is the local skater: its record sounds as the local one's does, the microphones follow it
  (`MicrophoneMan::UpdateCameras`) and the world painter's sound regions are taken at its hips.
- **Challenge state** (`game/facts.cpp`): each frame carries its player's `SkaterInfo` (score, laps,
  way points, penalties, last lap, split, finished / DNF / DQF, the finish time), and the other
  consoles take it into that player's slot of their challenge status. Every online challenge runs under the
  challenge stream (below), whose graph keeps every player's status alike on every console, so the facts are not
  applied while one runs.
- **The camera** travels with the pose samples (position, rotation, field of view; `sk1net::frames` had
  it from the Skate 2 port) and is blended like the pose (a jump of over 4 m between samples is a cut). When
  a challenge points the camera at another player (`Online.SwitchCamera`, `ChallengeManager.SwitchCamera`: S.K.A.T.E.
  and Spot Battle film the player whose turn it is, a race the racers still on the course once the player's own run
  is over), `CameraPresentation::DoSubmit` shows that player's camera from its frames: the watcher sees the
  attempt as its player does. The own player is the online game's slot of this console's peer
  (`ChallengeOnlineManager::GetLocalPlayerIndex`), not the skater manager's local index, which the switch moves.
  The switch moves the skater manager's local index, which the game camera follows, to a skater this console does
  not simulate. As in the Skate 2 port, whose switch only picks the camera shown, the game camera stays on this
  console's own skater (`Sk8Online::CameraSkater`, from `CameraManager::OnLocalSkaterChanged`): every console's
  frames carry its own camera all the while, so the turn player's is there the moment another console switches to
  it, and a console coming back to its own skater finds its camera ready. The camera also counts as ready while it
  shows the watched player's (`Sk8Online::CameraFollowsRemote`); while it is not ready the presentation records
  nothing (`CameraManager::GameCameraControllerUpdateFinished`) and the screen holds its last frame. A tick of that
  player's frames without a camera keeps the last one; a jump of over 4 m is a cut.
- **The watched player.** The original's camera switch made the player watched the local skater on every console, so
  all that follows the local skater followed that player: the trick HUD (`PhysOutModule_Hud::Update` feeds the tricks
  back end from `GetLocal()`'s physics output: trick names, sequence score, multiplier, line), the screen's look (the
  visual director's fun meter, which colours the screen, and its bail and out of bounds styles, `VDWriter::WriteData`)
  and the sound. Here that player's skater has no physics output, so every frame carries, after the challenge state,
  two records of what its console shows (`game/watching.cpp`), as the Skate 2 port's frames carry its trick HUD:
  - the trick HUD record, state rather than events: the latest trick begun or converted to by its scoring key (the
    trick database's key names the same trick whatever order each console's data lists them in; 0 is the scoring's own
    no-trick, shown as the air it is), the values the module hands the tricks back end each tick, and a wrapping count
    of each event it acts on (a trick begun, a sequence begun or completed, a trick ended, an interrupting wipeout, a
    wipeout, scoring reactivated, an air finished). A lost tick only delays what the next one shows; no event is lost or
    shown twice;
  - the visual director record: the fun meter and speed its visual director made of the skater, its bail and its out
    of bounds amount.

  A console follows every player's records as its playout shows their ticks, watched or not, so watching starts from
  the player's state then. While it watches a player, that player's records feed its tricks back end a tick of the
  player at a time, as the module feeds the local skater's physics output (the statistics it also feeds record nothing
  online: `StatsBackEnd::IsRecordingAllowed` is single player's), and replace its own fun meter, speed, bail and out of
  bounds in its visual director frames (the records placed again; its own skater stands in for the watched one where
  the visual director places the challenge's indicators). The trick display starts over when the skater it follows
  changes, as at a respawn.
- **Pace.** While this console is in an online game (the hub has joined one: `Hub::Idle` sets
  `sk8pc::SetOnlinePace`), the main loop's 60 Hz fires at 61.5 Hz (`sk8pc::kOnlinePacePeriod`, the timer thread
  in `pcmain.cpp`): the game runs 1.025 times as fast, every tick still 1/60 s of simulation. That is the Skate 2
  port's Online Speed, the pace Skate 2's original lockstep usually kept (its `UpdateInputRate` held the timer at
  61-62 Hz); Skate 1's original lockstep moved its timer as well (`Sk8::Net::SpeedControl`: up to 10 % faster or
  15 % slower by its command queues), which the PC netcode does not use. Other timer rates (slow motion,
  `SK8_TEST_TIMER_HZ`) keep theirs. Nothing assumes the consoles run at one rate (see "Online challenges"), so a
  console at another pace (an older build, a PC that cannot keep up) stays in step. Offline play keeps 60 Hz.

## Online challenges (the challenge stream)

The original's consoles ran a challenge's state graph in lockstep: every console's graph took every player's tricks,
in the same ticks. Each console here holds its own skater only, so the graph runs on one console, the sequencer, and
the others replay what it did (`game/turns.cpp`). Every online challenge of a mode runs the mode's one graph
(`SK8_ONLINE_TEST_GRAPHS`, below, lists them: 9 S.K.A.T.E., 26 Spot Battle, 6 Best Trick, 14 Jam, 8 Spot Race and
8 Death Race challenges), and each graph keeps every player's state by player and reads which player is local only
for its texts, HUD and camera and to place its own skater (`Online.GetLocalPlayerID`, `vars.LocalPlayer*`): the same
messages make the same game on every console.

- **Who runs it.** In a turn-based game the console of the player whose turn it is: in S.K.A.T.E. the player the
  mission has active (`Skate.UpdateCurrentPlayerIndex`: the leader setting a trick, then each follower copying it), in
  a Spot Battle the player each turn's setup names (`HUD.SetActivePlayerIndex`, `challenge_setup`). The turn passes
  inside a group; the console that replays it runs the graph from its next tick, first delivering its own events and
  messages the old sequencer had not. Where every player plays at once (Best Trick, Jam, Spot Race, Death Race) the
  first player's console runs it all game. A player who leaves: the first player left runs it.
- **The sequencer** delivers its own messages and the other players' skater events (trick, air, sequence, wipeout,
  trigger volumes, boundary, skater created), which their consoles send it, once those skaters show the event's tick
  here. It sends, a tick at a time, what it delivered and what the natives whose answers differ between consoles
  answered meanwhile, as a group.
- **The watchers** deliver none of their own messages to the graph. They replay each tick's group once the
  sequencer's skater shows that tick, in the state it began in, the natives answering what the sequencer's did. Their
  own skater's events go to the sequencer; their own timer, HUD, NIS and load messages wait, and the sequencer's
  copies replace them.
- **No console assumes another runs at its speed** (a game that cannot keep 60 ticks a second runs slower; the Skate 2
  port's rule), and nothing waits on wall-clock time. A player's pieces wait for its skater to show their ticks here:
  the playout follows that player's own pace, and when its frames stop (a load) it runs on to the newest one and
  stands there, which the pieces stamped meanwhile carry; a player whose frames stay away no longer shows, and its
  pieces wait for nothing.
- **The turn player paces the round** (turn-based games, as in the Skate 2 port): its console runs each tick as it
  makes it, and a watcher's copies of the graph's timers, the HUD's countdown among them, go as far each update as
  that player's skater's moment shown here went (`ScriptTimersUpdate`; at most 4 ticks an update when catching up).
  A slower turn player's turn and its countdown are slower on every console, and the countdown on every screen ends
  with the turn. While this console runs the game, or the turn player's skater does not show here, they go on its own
  clock.
- **The natives answered**: the skaters' physics (`Skate.MatchedPattern`, `Trick.MatchedPattern`,
  `Trick.GetCompletedAir180Count`, `Trick.DidCompletedAirStartSwitched`, `Trick.IsInAirWithValidLaunchTrick`,
  `Trick.IsSkaterInAir`, `Trick.IsSkaterInAirOrGrinding`, `Trick.IsInSequence`, `Trick.IsDoingTrick`,
  `Trick.IsDoingTrickType`, `Trick.GetCompletedAirGrabOccured`, `AI.GetIfSkaterIsRegularStance`, the sequence
  `Trick.SetPatternLastSequence*` hands the mission, the leader's air `SkateMissionBackEnd::AddSkateTrick` reads);
  presence (`Entity.DoesSkaterExist`, `Online.IsPlayerDisconnected`, `Online.GetNumOnlineSkaters`,
  `Skate.GetPlayerSpeed`); the clocks (`Time.GetVisualGameTick`, the timers' times, the challenge clock
  `cChallengeStatus::GetChallengeTime` the race natives stamp finishes and splits with); `Random.GetRandomNumber*`;
  `ChallengeAsset.IsChallengeAssetLoadComplete`; the replay frame numbers.
- **A player's own values.** Each skater event carries what those natives answer about its player then, on that
  player's console (its tick, its copies of the graph's timers and of the challenge clock, its skater's trick state).
  While the sequencer delivers it they answer from it, so what a graph compares about a player is that player's own:
  a race time is the racer's own clock from its own start, a Best Trick spot check compares the spot's entry tick with
  the sequence's start tick on the same console.
- **Every competitor paces the round** (where every player plays at once; the Skate 2 port's rule). The sequencer
  holds its own expiries of the graph's timers until every other competitor's copy of the timer has run out where
  that player's skater shows here (each console tells it, `kPieceTimer`), however slow that player's clock. A
  competitor's events up to its own expiry come before the expiry, its events after it after: a trick landed before a
  player's own clock ran out counts, one after it does not. The round's start and every other timer wait the same way
  (about 0.3 s on one PC at the same speed). Each console's HUD shows its own clock (the Skate 2 port's
  `display_lead`). A hold stops waiting only for a player who left (a frozen game is taken out by the server's
  inactivity rule) or one whose copy is overdue: past the timer's run and 300 more of that player's own ticks without
  its expiry (its copy never made, or gone), logged. A timer the graph restarts or removes while its expiry is held
  drops that expiry (the original's consoles ran the restart first).
- **Timers.** A graph timer's ID is the place a handler made it: the group, the script function and the line of the
  call (the chunks keep their line tables), and how many timers that place made in the group, hashed between 2^23 and
  2^24 (the scripts' float numbers hold them exactly). Every console that runs or replays the group gives a timer the
  same ID. A timer only one console makes (a branch on the local player: a racer's own gate and spectate timers) has
  a place of its own, so it moves no other timer's ID: each group lists the timers the sequencer made, a watcher's
  own expire on that console, and a watcher tells the sequencer of the timers it did not make (it holds no expiry for
  them). A tick's challenge queue flush runs the state changes its messages ask for (`cEventChangeState` is on the
  same queue): a group is complete in itself. Every console logs each graph timer it makes, with what numbered it (the
  group, the function's lines and the call's line, the count there, the state): two consoles' logs side by side show
  where a timer's number went apart.
- **The states.** A group also lists the states the sequencer's graph entered in its tick, in order (the engine's own
  state-name hashes, `stringhash32`). Two games in different states wait on each other's groups for good, each
  watching the other (a Spot Battle where neither player goes and no countdown runs), so a watcher's game follows that
  list: a state it did not enter replaying the group (a branch that went another way here) it enters at the end of
  the tick, in order, while the dispatch still runs, so their handlers take the group's answers and number their
  timers as there (`TakeRestOfPath`); and a timer only the watcher made (a branch on its own player, or a number that
  went apart) changes no state on it (`ScriptStateAllowed`, a lockstep game's states change on every console alike):
  it stays in the stream's state until a group takes it on. Its run out is told to the sequencer all the same (a
  sequencer's copy of such a timer then waits for nothing more). A group that carried a challenge's end (each
  console's own) is left alone. Logged: "it enters the rest", "not entered, the game there decides its states", and a
  state entered that the group's game did not.
- **What every console delivers itself**, as the original did: the challenge's end, the final results
  (`cMsgFinalResultsReady`) and the end of their display (`cMsgPostChallengeDisplayExit`). The server sends the final
  results only once every participant's graph has finished the run, so every graph takes them in the same state; a
  watcher that waited for the sequencer's copies would pause for the next challenge first (its graph never reached
  `complete`, and the server put it back in lobby skate only at its 90-second timeout). And its own loads
  (`cMsgLoadingComplete`, `cMsgChallengeAssetLoadComplete`): a race's graph starts by asking whether its assets are in
  (each console answers that itself, on the graph's first tick) and waits for them if not; a console still loading
  goes on once it has them and then catches up with the sequencer's groups.
- **The stream** is `ClientMessage::Script` / `ServerMessage::Scripted`, relayed reliably to the challenge's other
  participants until the next challenge is picked (the results and their display included).

The turn player's own attempt, or every player's own run, is judged on its own console's clock: no lag in its timers,
and the watchers' replay is the same game, a playout delay later.

Measured with two instances on one PC (2026-11-30), each console's script trace cut to its states, handlers and
prints: a Spot Battle of three rounds with the turns played (bails, sequences scored) 179 lines, the same on both;
a Jam 238 lines and a Best Trick of three rounds 1283 lines, the same but for the two lines that name the local player
(its index, and "Win!" / "Loss!"), both players' scores on both consoles and the results agreeing (first and second);
both back in lobby skate together. A Spot Race started and ran in step (its finish was not played: the test driver
does not steer through the gates).

With one console slowed (`SK8_TEST_TIMER_HZ=54`, the other at 60; 2026-11-30): a Spot Battle with the slow player's
turns and the fast one's alternating, the same graph trace on both (but for "Your turn!" / "watching"), the watcher's
copies of the timers going 526 to 542 ticks in 600 of its updates through the slow player's turns and 666 to 667 in
600 of the slow console's updates through the fast player's, back in lobby skate together. A Jam with the slow player
not the one running it: its 180-second round timer ran out on the running console 1178 ticks (19.6 s) before the slow
player's own copy did, and the round ended then, so the slow player had its whole 180 seconds; the traces the same but
for the local player's lines, one winner. (That run found a group's list of the timers made in it never emptied, so a
watcher told the sequencer, group after group, that it had never made timers it had: a round's end then waited for
no one.)

## Building and running

- CMake option `SK8_ONLINE` (default ON). Configure needs cargo with the 32-bit target (`rustup target add
  i686-pc-windows-msvc`, on Linux `i686-unknown-linux-gnu`); the build runs cargo for `sk1net-ffi` into `<build>/online-rust`.
- The server: `cmake --build <build> --target sk1-server`, or `cargo build --release -p sk1-server` in
  `port/online/rust`; run `sk1-server [ip:port | :port]` (default UDP port 30181).
- The game signs in to `SK8_ONLINE_SERVER`, else `"server": "host:port"` in `online-config.json` beside `input.ini`
  (`%APPDATA%\Skate`, on Linux `~/.config/Skate`; written with empty texts the first time), else the build's `SK8_ONLINE_DEFAULT_SERVER`, else
  `127.0.0.1:30181`. The build's default is a CMake cache option, set when configuring
  (`cmake -DSK8_ONLINE_DEFAULT_SERVER=host:port <build>`, then build; `-DSK8_ONLINE_DEFAULT_SERVER=` clears it).
  The player's name is `"nickname"` there (see "Online name"): without one the sign-in asks for it.
- `SK8_ONLINE=0` switches online play off for a run (the SDK's hub, as before).
- **The server version**: `port/online/server-version.txt` holds the one version a game and its server share. Raise it for
  a release that players must update to, and build the game and the server from the same files; the server's console and
  the game's log name it. A server refuses a game of another version, or of another `SK8_ONLINE_RELEASE_SECRET` at
  build time (`sk1net/build.rs`: both make the build's secret, which each side proves in the handshake), or of another
  wire format (`PROTOCOL_VERSION`, `sk1net/src/transport.rs`; 5 since the lobby browser). The sign-in's popup then says
  "Game client does not match server version, please download the latest Skate 1 PC port from GitHub Releases."
  (`Hub::VersionRefused`, through the popups' text ids in `game/name.cpp`).

## Moderation

PC, as the Skate 2 PC port's server has it (`sk1net/src/moderation.rs`, `panel.rs`, `hardware.rs`). The server's files sit
together beside its executable, or in the working directory when only that holds `sk1-server-config.json`. Git ignores
them. Their names are this server's own, so that it may share a folder with the Skate 2 port's.

- **The panel**: with a key in `sk1-moderation-key.txt` (16 to 256 letters, digits, `-`, `_`, `.` or `~`, on one line)
  the server serves `http://<server>:30181/moderationpanel` (TCP; `"moderation_panel_port": <port>` in
  `sk1-server-config.json` names another port). Without a key it is off, and the console says so. The page lists the
  signed-in players (name, game, time online, how many hardware IDs the game sent, shadowbans) and the bans in force; the
  ticked ones can be Chat Shadowbanned, Matchmaking Shadowbanned, IP Banned or HWID Banned, and bans lifted.
- A browser is asked for the key once: the key leaves a cookie that holds a hash drawn from it. The key stands in no
  address and on no page, and the page shows no IP address and no hardware ID. An address that sends 10 wrong keys within
  15 minutes is turned away for the rest of them. The page runs no script and is never cached or framed. It is plain
  HTTP: the key and the cookie cross the network unencrypted.
- **Chat shadowban** (`sk1-chat-shadowbans.json`): the player's chat lines come back to that player alone.
- **Matchmaking shadowban** (`sk1-matchmaking-shadowbans.json`): the player plays alone. Searches, the lobby browser and
  joins offer it no game, and offer no one a game it is in; from a game shared with others it is taken out at once, as by a
  lost connection.
- **IP ban** (`sk1-ip-bans.json`): the server reads no datagram from the address and answers none.
- **HWID ban** (`sk1-hwid-bans.json`): no game signs in from the machine, under any name or from any address, and the IDs it
  comes back with join the ban. The server meets it with silence, so the game reads a server that does not answer. The
  sign-ins of the last day are remembered, so a player who has left can still be banned.
- Nothing tells a player of a ban. The files are JSON and are read again when they change, so an edit by hand applies
  within a second.
- **Hardware IDs**: a sign-in carries the machine's (Windows' `MachineGuid`; the SMBIOS system UUID and serial numbers of the
  system and the baseboard), each only as a digest: HMAC-SHA-256 under this game's own key, so the server learns no serial
  number and the digests match no other program's. Placeholders that many machines share are passed over. A sign-in without
  any is met with silence. The game reads its own IDs, so a changed game can make them up: an IP ban holds that one.

## Hooks in the game's code

| File | Hook |
| --- | --- |
| `bb_runtime.plasmasdk_main.cpp` | the `HubSingle` twin (`hub/hubsingle_pc.cpp`) |
| `sim/SimController.cpp` | an online game's network is `Sk8Online::CreateGameNetwork` |
| `presentation/skater/skaterpresentation.cpp` | `DoSubmit`: the local skater's frame out, the remote skaters in |
| `main/flow/States/StateOnlineGame.cpp` | no ghost in an online game (each console simulates its own skater) |
| `port/platform/xnet.cpp` | the network cable is in while online play is on |
| `presentation/PresentationObjects.cpp` | the remote skaters' sound records (a watched player's the local one, its hips the sound regions'); the camera out, and a watched player's in |
| `camera/CameraManager.cpp` | the game camera stays on the own skater while a challenge watches another player, and counts as ready while it shows that player's camera |
| `physics/output/modules/hud.cpp` | the trick HUD record out; a watched player's records into the tricks back end |
| `presentation/visualdirector/vdwriter.cpp` | the visual director record out; a watched player's fun meter, speed, bail and out of bounds in |
| `main/flow/States/StateSmartPhone.cpp`, `fe/sk8aptstring.cpp` | Online Name; the Lobby Browser, and the way back to it after the save; no error for a name the sign-in asks again; the host's start alone; the PS3 Online page's items; a Spot Battle's start with Infinite Rounds, End Challenge while it plays and the page's tip then |
| `main/flow/States/StateOnlineSignIn.cpp` | the sign-in's name, asked before it connects |
| `fe/apt/aptintegration.cpp` | `CallMethod`: a movie object's method with a number, for the browser's row |
| `be/bestates/options/` (`pc_settings.cpp`, `bestate_optionsbase.cpp`, `bestate_options.cpp`) | the host's pause menu rows: CHALLENGE OPTIONS and its page, END CHALLENGE |
| `challenge/lua/luastatemanager.cpp` | a Spot Battle's `self.NumRounds` under Infinite Rounds |
| `be/bestates/virtualkeyboard/` | the online name's own key mask (either case) |
| `sim/Sim.cpp`, `challenge/lua/luapostoffice.cpp` | the challenge stream around the challenge queue's flush, and its routing (and when an activity's handlers of a message ran) |
| `challenge/stategraph/` (`activity.cpp`, `messagehandler.cpp`) | the graph's state and handlers for the stream; the states a handler asks for, and a watcher's own timer entering none |
| `be/missions/be_ownthespotmission.cpp` | the HUD's "Round N" (no last round) under Infinite Rounds |
| `challenge/challengetimermanager.cpp` | the graph's own timer IDs |
| `challenge/challengestatus.cpp` | the challenge clock (`GetChallengeTime`) from the stream |
| `script/module/` (Entity, Online, Skate, Trick, AI, HUD, Time, Random, timer, ChallengeAsset, ChallengeReplay) | the natives' answers for the stream; a Spot Battle turn's player |
| `fe/fe.h` | `FrontEndManager::GetPlatform`: the screens' platform, for the phone's PS3 Online page |
| `be/missions/be_skatemission.cpp` | the leader's air `AddSkateTrick` reads, from the stream |
| `score/score2/types/scorable.h` | `Scorable::InitFromTrickIndex`, for a sequence from the stream |
| `fe/hud/eventlogcmdtranslator.cpp`, `fe/hud/hudmanager.h` | the lobby chat's prompt as the event log's newest line; whether the online HUD shows |
| `port/platform/input.cpp` | the keyboard taker ahead of the game (the lobby chat's prompt) |

The game's libraries name `Fesl::HubSingle` `HubSingleGame` (`<build>/generated/sk8online_hub.h`, force-included
ahead of `pch.h`): the game gets the PC hub's objects, the SDK's own code keeps its own (it casts them to its
implementations, e.g. the telemetry's `ConnectionImpl` and the achievements' `IsConnectedtoEA`).

## Online name

The way in: main menu > ONLINE (the phone's Online page; Y signs in), as on Xbox. The page's items are Ranked Quick
Match, Unranked Quick Match, Custom Match, Community and News. With the PlayStation button art
(`fe/pc_prompts.cpp`) the phone shows the PS3 screens, whose Online page lists Play Now, Custom Match, Online Name and
Lobby Browser (no ranked quick match); `StateSmartPhone` reads its items as the Xbox page's (`OnlineHomeOption`: Play Now is
the unranked quick match), so each opens what it says. The other online pages are the same on both. Community is EA's shared media, which
the PC has no service for: it is **Online Name** here (`game/name.cpp`; the label through `SkateAptString`, whose
`ID_SIDEKICK_MENU_COMMUNITY` is that item's alone), and opens the game's own keyboard (the phone keyboard a new
skater's profile is named with; a PC keyboard types into it too) on the player's online name.

- The player chooses the name: nothing stands in for it (not the PC's user name). With none in `online-config.json`,
  the sign-in opens the keyboard first ("ENTER A NAME TO CONTINUE") and connects once a name is given; backing out signs
  in nobody, and the next sign-in asks again (`StateOnlineSignIn::WaitForName`).
- A name is 1 to 16 letters of either case, digits, spaces, `-`, `_` and `'`, with a letter or a digit and no space at
  an end (`ValidName`, `sk1net::protocol::valid_nickname`; the Skate 2 PC port's rules). The keyboard has its own mask
  for it (`-`, `_` and `'` from a PC keyboard), and a PC keyboard types into it in either case.
- A rename goes to the server (`ClientMessage::Rename`, outside a game only; its `badwords.txt`), which answers with the
  name in effect (`ServerMessage::Renamed`). A taken name goes to `online-config.json`; a refused one opens the keyboard
  again with the reason ("NICKNAME NOT PERMITTED", "LEAVE THE GAME TO RENAME").
- A server that drops a sign-in over the name (`KICKED_FOR_NICKNAME`) clears the saved name, and the sign-in asks for
  another ("NICKNAME NOT PERMITTED") in place of the connection's error.

## Lobby browser

PC, as the Skate 2 PC port has it (`game/browser.cpp`). The Online page's News (EA's, which the PC has no service for) is
**Lobby Browser**: the server's public games, each with its players and room for them, its place, its challenge and
whether that is still to start (Pre-Game) or being played (In Game; online free skate has neither).

- The page is the phone's own leaderboard table (`onlineleaderboards.swf`), fed through the sidekick's
  `LeaderboardManager`, with the browser's texts while it is open (`BrowserText`, through `SkateAptString`). It scrolls and
  turns its pages (11 rows) itself.
- A joins the game under the cursor (the phone asks to leave the current game first, as for its other matches), X asks for
  the list again, Y lists the game's players, B goes back. The list is asked for when the page opens, on X and after a
  join that failed: once a second at most, and again after 5 seconds without an answer. A new list keeps the cursor on
  its game, else on its row.
- The list (`ClientMessage::ListLobbies`, `ServerMessage::Lobbies`): the public games of the player's build that the
  player was not kicked from; full ones last, those with more players first, then the older.
- A join asks the server first (`ClientMessage::JoinLobby`): a full game ("Couldn't connect: the server is full!"), one
  that is gone, or no answer in 10 seconds is told on the page. A game whose challenge is being played takes the player
  when that is over: the page waits for it, asking every 2 seconds, until B or Cancel. Then the game joins as after a
  quick match (`StateMessage_JoinGame`).

## Lobby chat

PC, as the Skate 2 PC port has it (`game/chat.cpp`). In an online game, T opens a prompt; Enter sends its line, Esc
closes it. The line goes to the server (`ClientMessage::Chat`), which relays it to every member of the game, the
sender too (`ServerMessage::Chat`); every member's online event log (the online HUD's top-left list of players joining
and leaving, `Sk8::FE::OnlineEventLog`) shows it as `[name]: line`, broken at spaces into lines of at most 50
characters, and it leaves the log as the game's own messages do (the log's 1200 updates at 60 a second: 20 seconds;
five lines at most, the oldest dropped).

- The prompt is the event log's newest line while it is open (`Chat: <line>|`; the log's overlay reads the log through
  `EventLogCmdTranslator`, which asks `ChatLogCount` and `ChatLogEntry`). It takes printable ASCII and spaces up to 200
  characters, Backspace, Delete, the arrows, Home and End; Ctrl+A selects the whole line (a key typed then replaces it,
  Backspace or Delete clears it, Esc lets it go); Ctrl+V pastes. Enter sends the line trimmed (an empty one only
  closes the prompt).
- While the prompt is open the game gets no key: the platform's keyboard taker (`sk8pc/input.h`,
  `InputSetKeyboardTaker`) hands every key and typed character to it first. The press of T that opens it types
  nothing.
- T opens it only where it shows: in an online game whose chat the server enabled, with the online HUD shown (not in
  the pause menu, for one) and the game's own on-screen keyboard not up. Leaving the game closes it.
- The server relays a member's lines once it holds a replay frame of its (`ServerMessage::ChatEnabled`: its skater is
  in the game's world), at most 5 lines in any 10 seconds (more are dropped), none holding a word of its `badwords.txt`
  (held back); a line the prompt cannot make (`valid_chat`) drops the connection (`KICKED_FOR_CHAT`). The game checks
  the same before it sends.

## Challenge Options and End Challenge

PC, as the Skate 2 PC port has them (`game/options.cpp`): the host's Spot Battle without a last round, and the host's
end of any Spot Battle in play.

- **Infinite Rounds** is the room's option (the server's `Game::infinite_rounds`), set by its host in lobby skate while
  the room's challenge is a Spot Battle (`ClientMessage::ChallengeOption`); it stays the room's while the host picks
  other challenges and counts for a Spot Battle alone. The server tells every member when it changes (each event log:
  "The host has enabled infinite rounds." / "... disabled ..."), tells a joining player the room's value, and answers a
  request that changed nothing with the value in effect. One connection's messages come in order and the start comes
  after the option, so every console plays the battle under the same rounds. The battle's script reads its rounds where a
  round ends (`self.NumRounds`, in `challenge_setup`'s state entry and the turn's `timerexpired`): under Infinite Rounds
  it reads 10^9 (`cLuaStateManager::ActivityMetaTable__index`, `Sk8Online::ScriptAttribute`), as the console that runs
  the game read it (a stream answer, `kScriptNumRounds`). The HUD's round field (`OwnTheSpotMissionBackEnd::
  GetRaceHUDLapField`, "Round 2/3") reads "Round 4" then: it has no last round to show. A battle without a last round is
  not ended by the room's longest game (`MAX_GAME_TIME`); the server's limit for it is 6 hours.
- **End Challenge** ends a Spot Battle in play, with Infinite Rounds or without, once (`ClientMessage::EndChallenge`,
  `ServerMessage::ChallengeEnded` to every member, whose event log says "The host has ended the challenge."). The
  console that runs the game puts the end in its group (`kHostEnd`) at its next tick, and every other console runs it
  where it replays that group, in the same state: the turn's timers go (the countdown's in `challenge_setup`; the turn's,
  the out of bounds, bail and leave timers in `entered_trick_boundary`; each variable keeps -1, so an expiry already
  queued that tick changes nothing) and the battle changes to `post_skate`, where the script's own last turn ends it (its
  results). Before the first turn (the setup, the flyby, the first countdown, before `ChallengeManager.ChallengeStart`)
  the end waits for it. An end that comes before this console's graph runs waits for it; the next reset forgets it. The
  server waits 30 seconds (`END_WAIT`) for the participants' `GameComplete` and then goes on without the ones stuck.
- **Where the host finds them.** The pause menu (Start), after its own rows: CHALLENGE OPTIONS in lobby skate of a
  challenge's room (greyed for a challenge without options), a page drawn with the Settings screen state whose row
  "INFINITE ROUNDS: ON / OFF" Left, Right and A turn, Back returning to the pause menu; END CHALLENGE while a Spot
  Battle plays, which asks first (No, Yes). The phone (Select): its online page's host items are the Flash movie's own
  (Start the Event, Make Game Public, Change Location, Change Challenge; the movie lists no more), so Start the Event of a
  Spot Battle asks Yes, No, INFINITE ROUNDS (No selected, Up then A starts, as in the game's own popup; the option turns
  and the popup asks again); while a Spot Battle plays the page lists no items, and A on it asks to end the battle (the
  page's tip says so).
- The PC's pause menu rows are `PcSettings::kPage_PauseOnline` and `kPage_ChallengeOptions` (`pc_settings.cpp`), the
  popups are built with `sPopupInfo` (`FrontEndManager::OpenPopup`).

## Matchmaking on the PC

- **Quick Match** (`StateOnlinePlayNow::DoQuickMatch`, the Sidekick's Quick Match and Unranked Quick Match) looks
  for an existing public game of any challenge, as on Xbox; with none, the game's own "no match" error
  (`eONLINE_ERROR_QUICKMATCH_NO_RB_OR_GAME`). Custom Match makes a game of the challenge type and location picked
  (online free skate among them), private or public.
- **Public rooms are their host's** (PC, asked for by the player; the original rotated them): a room made public,
  or a private room opened to the public from the phone (`Request_OpenPrivateGameToPublic`), is found by searches,
  listed and joined like a public one, while every player's game runs it as a private one: the host picks the
  challenge and the location and starts it when it likes, no lock count down, no rotation of challenges. The server
  keeps the room's `IsPrivate` attribute true and an `open` flag of its own (searches and listings see it public).
- **The host may start alone** (PC; the original's Start the Event asked for more players, `game/lobby.cpp`). A
  S.K.A.T.E. game alone ends at the leader's first miss (the graph's winner is the last player left).
- **Ranked**: there are no leaderboards, so every search is for unranked games (the hub turns the ranked filter
  off); a ranked Quick Match or Custom Match plays an unranked game.

## Details that matter

- User ids stay below 2^31, and a user's XUID is its id. The game prints 64-bit ids with `%d` in many places
  (`DefGameManagerListener::OnPlayerJoin`, ...). The Xbox passed each argument in a 64-bit register, so that
  worked; on x86 the argument after such an id reads the id's high half, and a following `%s` reads a pointer from
  it. With the high half 0 it reads NULL, which the game's `Vsnprintf` prints as "(null)".
- Plasma's string preferences need two labels at least (`PlayNowStringPreferenceImpl`): the game browser has two
  ping sites, the server's ("pc") and a slower spare one no console picks (`LocationPreference` takes the fastest).
- The game frees a recipe's buffer right after starting its upload transaction: the blob service copies it while
  the transaction is filled.
- A challenge's variables keep their numbers through the challenge Lua heap's resets only since the serializer fix in
  docs/ub_audit.md ("Found in play"). Before it, a reset on one console turned every whole number in its graph's
  variables (timer ids among them) into its low byte, so that console stopped recognising its own turn and round
  timers while the others did: the turn and round splits the state list above only partly repaired. Each reset logs
  `[challenge] Lua heap reset`.

## Status

Working (two instances on one PC, local server):

- sign-in, Unranked Quick Match and the online name from the phone's own Online page: the first sign-in asks for a name,
  backing out signs in nobody, a name with no letter or digit and one the server's word list holds are asked for again;
- the lobby browser: the empty list, a game listed with its players, place, challenge and state, the players' popup, a
  join; a game being played waited for, canceled, and joined by itself once the host ended the challenge;
- moderation: each ban and its lift from the panel's page, against running games (one machine, so every ban held for all
  of its instances); a machine banned by its hardware IDs reads "EA Nation is not available at this time";
- a server of another version: the sign-in's popup says so;
- the join: recipe check and upload, the room's timers and attributes, the load sequences, the recipes downloaded
  through the server, `GameReset` into lobby skate with every player; the online HUD (player list, event log);
- the replay frames: each console shows the other's skater, posed, pushing and turning, with its name tag and its
  sound. Measured on one PC: no tick held at the newest sample; the shown root a median 3 mm from the sender's path;
- challenges, under the challenge stream: S.K.A.T.E. (tricks set and copied, letters, a player who leaves mid-game);
  Spot Battle (turns played, bails and scored sequences, the watcher filmed through the turn player's camera, the
  results and back to lobby skate together); Jam and Best Trick (both players' scores on both consoles, rounds
  starting and ending together, results agreeing); the same graph run state for state on both consoles; the races
  start and run in step (a finish not yet played);
- a minimized game keeps playing: its simulation, its frames and its turns go on (a Spot Battle with one window
  minimized for 20 s across a turn change);
- the lobby chat: lines typed on each console (through the window's own key path, `SK8_AUTOTYPE`) shown on both, the
  sender's too, wrapped at 50 characters; the prompt as the log's newest line (empty: its keys; `<&>` and brackets
  shown as typed), Home, End and Backspace editing, Esc sending nothing, five lines arriving while the prompt is open
  (the prompt under the newest four), a T before the game's chat is on going to the game.

Not done yet: skaters bumping into each other (the original's free skate collided them: no body here); observers
(Skate TV); leaderboards, Skate.Reel and media (their transactions fail at once).

## Testing

TEST ONLY: `SK8_ONLINE_TEST_PLAY=<challenge type>[:private][@<n>]` enters an online game once signed in, as the debug
front end's Play Now does (the type's first online challenge in BAM, or its n-th from 0, the list logged; 9 = online
free skate); `=quick` as its Quick Match. `SK8_ONLINE_TEST_SKIP_TRANSITION=<n>` makes a watcher leave out the timer
expiry of the n-th replayed group in which the game there changed state on a timer (it misses that change);
`SK8_ONLINE_TEST_OTHER_NUMBER=<n>` numbers the n-th timer a watcher makes replaying otherwise than the sequencer did:
the two cases the state list repairs.
`SK8_ONLINE_TEST_GRAPHS=<file>` (with it) writes every online challenge's state graph to the file (a file the game may
write: in the saves directory), a line a handler: the challenge type, the challenge, its key and location, the state,
the message and the handler's key (`h_<key>`, the chunk's name in `data/db/skater.bin`).
`SK8_TEST_PRESS_FILE=<path>` (port/platform/input.cpp) presses each button line appended to the file while the game
runs ("A", "DOWN", "START+400"): the real menus (title, skater select, main menu, the phone) walked step by step,
the frame captures read between the steps. A line `UNPLUG+<ms>` makes the first pad read as disconnected that long (a
pulled controller: the game's reconnect popup and its pause state). With `data/startup.ini`
`[Config] kbDebugFE=1 kDebugFEGotoOnline=1` the debug front end signs in at start; with `--offscreen` and
`RE_PC_SCREENSHOT=<dir>` two instances run side by side (`--saves`, `--config`, `--log` and `SK8_GAMERTAG` apart).
`SK8_TEST_TIMER_HZ=<hz>` (TEST ONLY, `pcmain.cpp`) paces an instance's main loop at that rate where the game asks for
60: a console slower or faster than its peers (the Skate 2 port's `SKATE2_DIAGNOSTIC_TIMER_HZ`).
`cargo test -p sk1net` runs the protocol, transport, codec, playout and server tests (two rooms from sign-in to the
next challenge, in memory).

The log: `[online] replay frames on` (or `off (n)`, the reason), `skater n (peer) shows` / `no longer shows`, and every
10 seconds each remote skater's frames, newest tick, last arrival, the ticks held at the newest sample and the runs
and samples that came; `frames out: ...` when this console's own runs change (see "Runs and the codec"); `the trick
HUD follows player n's skater`, `the screen's look follows ...` and `the sound follows ...` when a challenge's camera
switch moves them to another player (and `... this console's skater again`).
`SK8_ONLINE_TRACE_FRAMES=1` adds, every 30 ticks, the local skater's root at its tick and each remote skater's root
at the moment shown, to compare two consoles' logs, and each trick HUD event sent (`trace hud out`) and fed from a
watched player's records (`trace hud in`).

`SK8_TRACE_SCRIPTS=1` (any game, not only online) logs the challenge scripts' own prints (their `print` is
`Debug.Print`, which retail's missing print manager drops), each state an activity enters, each handler run
(`h_<key>`, the chunk's name in `data/db/skater.bin`) and, when an activity starts, its whole graph. Two consoles'
challenge logs, cut to those lines, are the same lines in the same order (but for the lines a graph prints about the
local player). The stream logs who runs the game (at each turn in a turn-based one), the camera's switches, each graph
timer made, and any group replayed with answers left over or mismatched (by the group's number), a message not in the
stream, a piece that did not read, a group waiting for a state the console is not in, a timer a watcher takes as its
own or one it did not make, and each step of the state list above (none in the tests but the TEST ONLY cases).
