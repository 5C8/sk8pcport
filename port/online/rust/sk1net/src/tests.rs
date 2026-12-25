//! The server and clients together over the real transport, in memory: the rooms of Skate 1's
//! reset server from sign-in to the next challenge.

use crate::client::{ClientCore, ClientEvent, Disconnect};
use crate::crypto::Build;
use crate::frames::{HEADER_WORDS, NetFrame};
use crate::hardware::{self, HardwareId};
use crate::moderation::{BanList, HardwareBans};
use crate::panel::{Action, Request, View};
use crate::protocol::{
    Attributes, ClientMessage, GameResult, LobbyInfo, PlayNow, Preference, ServerMessage, attribute, challenge_option, join, leave, lobby_join,
    lobby_phase, play_now, request, reset, search,
};
use crate::server::ServerCore;
use std::net::{IpAddr, SocketAddr};
use std::time::{Duration, Instant};

const BUILD: Build = Build::new([7; 32]);

struct Net {
    server: ServerCore,
    clients: Vec<(SocketAddr, ClientCore)>,
    now: Instant,
    clock: u64,
}

impl Net {
    fn new() -> Self {
        let now = Instant::now();
        let mut server = ServerCore::new(1, BUILD, Box::new(|_| {}));
        let clock = 4_000_000_000;
        server.set_clock(clock);
        Self { server, clients: Vec::new(), now, clock }
    }

    fn add(&mut self, name: &str) -> usize {
        let index = self.clients.len();
        let host = u8::try_from(index + 1).unwrap();
        self.add_machine(name, [10, 0, 0, host], machine(&format!("TEST-MACHINE-{index}")), BUILD)
    }

    /// A client at `address` whose game is of `build` and signs in with these hardware IDs.
    fn add_machine(&mut self, name: &str, address: [u8; 4], hardware: Vec<HardwareId>, build: Build) -> usize {
        let index = self.clients.len();
        let port = 4000 + u16::try_from(index).unwrap();
        self.clients.push((SocketAddr::from((address, port)), ClientCore::new(100 + index as u64, name, "1.0#BAM", hardware, build, self.now)));
        index
    }

    /// The moderation panel's action: its outcome.
    fn act(&mut self, action: Action) -> String {
        let (reply, answer) = std::sync::mpsc::channel();
        self.server.moderate(Request::Act(action, reply), self.now);
        answer.recv().expect("an outcome")
    }

    fn view(&mut self) -> View {
        let (reply, answer) = std::sync::mpsc::channel();
        self.server.moderate(Request::View(reply), self.now);
        answer.recv().expect("a view")
    }

    /// Runs the datagrams both ways until nothing more moves, `millis` of time passing on.
    fn pump(&mut self, millis: u64) -> Vec<Vec<ClientEvent>> {
        let mut events: Vec<Vec<ClientEvent>> = vec![Vec::new(); self.clients.len()];
        for _ in 0..40 {
            self.now += Duration::from_millis(millis.max(1) / 40 + 1);
            for (addr, client) in &mut self.clients {
                client.update(self.now);
                for datagram in client.take_outgoing() {
                    self.server.receive(*addr, &datagram, self.now);
                }
            }
            self.server.update(self.now);
            for (to, datagram) in self.server.take_outgoing() {
                if let Some((_, client)) = self.clients.iter_mut().find(|(addr, _)| *addr == to) {
                    client.receive(&datagram, self.now);
                }
            }
            for (index, (_, client)) in self.clients.iter_mut().enumerate() {
                events[index].extend(client.take_events());
            }
        }
        events
    }

    fn send(&mut self, index: usize, message: &ClientMessage) {
        self.clients[index].1.send(message);
    }

    fn advance_clock(&mut self, seconds: u64) {
        self.clock += seconds;
        self.server.set_clock(self.clock);
    }
}

/// A machine's hardware IDs: a machine id and a baseboard serial number.
fn machine(serial: &str) -> Vec<HardwareId> {
    vec![HardwareId::of(hardware::kind::MACHINE_ID, &format!("{serial}-0123456789abcdef")), HardwareId::of(hardware::kind::BOARD_SERIAL, serial)]
}

fn messages(events: &[ClientEvent]) -> Vec<ServerMessage> {
    events.iter().filter_map(|event| if let ClientEvent::Message(message) = event { Some(message.clone()) } else { None }).collect()
}

fn signed_in(events: &[ClientEvent]) -> u64 {
    events.iter().find_map(|event| if let ClientEvent::SignedIn { user_id, .. } = event { Some(*user_id) } else { None }).expect("signed in")
}

fn search(kind: u8, key: &str) -> PlayNow {
    PlayNow {
        kind,
        filters: vec![(attribute::GAME_VERSION as u8, "1.0#BAM".into()), (attribute::CHALLENGE_TYPE as u8, "BestTrick".into()), (attribute::IS_PRIVATE as u8, "false".into())],
        preferences: vec![
            Preference { attribute: attribute::PING_SITE as u8, value: "pc".into(), weight: 50, fits: vec![("pc".into(), 1.0)] },
            Preference { attribute: attribute::CHALLENGE_KEY as u8, value: key.into(), weight: 100, fits: vec![(key.into(), 1.0), ("0".into(), -1.0)] },
        ],
        numbers: vec![(attribute::SKILL_TRICK as u8, 0)],
        max_players: 6,
    }
}

fn result_of(events: &[ClientEvent]) -> (u8, u32) {
    messages(events).iter().find_map(|message| if let ServerMessage::PlayNowResult { result, game } = message { Some((*result, *game)) } else { None }).expect("a search result")
}

fn reset_of(events: &[ClientEvent]) -> Option<([u64; 6], u8)> {
    messages(events).iter().find_map(|message| if let ServerMessage::Reset { players, kind } = message { Some((*players, *kind)) } else { None })
}

fn load_number(events: &[ClientEvent]) -> u32 {
    messages(events).iter().find_map(|message| if let ServerMessage::LoadRequest { number } = message { Some(*number) } else { None }).expect("a load request")
}

/// The Challenge Options messages a client got: option, value, announced.
fn options(events: &[ClientEvent]) -> Vec<(u8, u8, bool)> {
    messages(events)
        .into_iter()
        .filter_map(|message| if let ServerMessage::ChallengeOption { option, value, announce } = message { Some((option, value, announce)) } else { None })
        .collect()
}

/// A Spot Battle room made by `a` and joined (loaded) by `a` alone: its id.
fn spot_battle_room(net: &mut Net, a: usize) -> u32 {
    let mut play = search(search::CREATE_GAME, "777");
    for (index, value) in &mut play.filters {
        if usize::from(*index) == attribute::CHALLENGE_TYPE {
            *value = "OwnTheSpot".into();
        }
    }
    net.send(a, &ClientMessage::PlayNow(play));
    let (_, game) = result_of(&net.pump(100)[a]);
    net.send(a, &ClientMessage::JoinGame { game, participant: true });
    let number = load_number(&net.pump(100)[a]);
    net.send(a, &ClientMessage::LoadDone);
    net.send(a, &ClientMessage::LoadRequest { number });
    net.pump(100);
    game
}

/// `b` joins the room and every member loads the new sequence.
fn join_and_load(net: &mut Net, b: usize, members: &[usize], game: u32) -> Vec<Vec<ClientEvent>> {
    net.send(b, &ClientMessage::JoinGame { game, participant: true });
    let joined = net.pump(100);
    let number = load_number(&joined[b]);
    for &player in members {
        net.send(player, &ClientMessage::LoadDone);
        net.send(player, &ClientMessage::LoadRequest { number });
    }
    net.pump(100);
    joined
}

/// Heartbeats of `players` while `millis` pass (5 seconds at a time): the events of each pump.
fn keep_alive(net: &mut Net, players: &[usize], millis: u64) -> Vec<Vec<Vec<ClientEvent>>> {
    let mut pumps = Vec::new();
    let mut waited = 0;
    while waited < millis {
        for &player in players {
            net.send(player, &ClientMessage::GameRequest { request: request::HEARTBEAT, value: 0 });
        }
        pumps.push(net.pump(5_000));
        waited += 5_000;
    }
    pumps
}

#[test]
fn a_room_from_sign_in_to_the_next_challenge() {
    let mut net = Net::new();
    let a = net.add("Skater A");
    let b = net.add("Skater B");
    let events = net.pump(200);
    let (user_a, user_b) = (signed_in(&events[a]), signed_in(&events[b]));

    // A finds nothing, no free server, and makes the game.
    net.send(a, &ClientMessage::StoreRecipe(vec![42; 2500]));
    net.send(a, &ClientMessage::PlayNow(search(search::FIND_EXISTING_GAME, "777")));
    let events = net.pump(100);
    assert_eq!(result_of(&events[a]).0, play_now::NO_MATCH);
    net.send(a, &ClientMessage::PlayNow(search(search::FIND_SERVER, "777")));
    assert_eq!(result_of(&net.pump(100)[a]).0, play_now::NO_SERVER);
    net.send(a, &ClientMessage::PlayNow(search(search::CREATE_GAME, "777")));
    let (result, game) = result_of(&net.pump(100)[a]);
    assert_eq!(result, play_now::SUCCESS);

    // A joins: the game, the timers and attributes, a load sequence; loaded, the reset.
    net.send(a, &ClientMessage::JoinGame { game, participant: true });
    let events = net.pump(100);
    let joined = messages(&events[a]);
    assert!(matches!(&joined[0], ServerMessage::GameJoined { players, attributes, .. } if players.len() == 1 && attributes[attribute::CHALLENGE_KEY] == "777" && attributes[attribute::MAX_PLAYERS] == "6"));
    assert!(matches!(&joined[0], ServerMessage::GameJoined { attributes, .. } if attributes[attribute::IS_PRIVATE] == "true"), "a public room runs as its host's private one");
    assert!(joined.iter().any(|message| matches!(message, ServerMessage::Timers { .. })));
    let number = load_number(&events[a]);
    assert!(reset_of(&events[a]).is_none(), "no reset before the load");
    net.send(a, &ClientMessage::LoadDone);
    net.send(a, &ClientMessage::LoadRequest { number });
    assert_eq!(reset_of(&net.pump(100)[a]), Some(([user_a, 0, 0, 0, 0, 0], reset::LOBBY_SKATE)));

    // B finds A's game (another key is no match), joins it, and both load the new sequence.
    net.send(b, &ClientMessage::PlayNow(search(search::FIND_EXISTING_GAME, "555")));
    assert_eq!(result_of(&net.pump(100)[b]).0, play_now::NO_MATCH);
    net.send(b, &ClientMessage::PlayNow(search(search::FIND_EXISTING_GAME, "777")));
    assert_eq!(result_of(&net.pump(100)[b]), (play_now::SUCCESS, game));
    net.send(b, &ClientMessage::JoinGame { game, participant: true });
    let events = net.pump(100);
    assert!(messages(&events[a]).iter().any(|message| matches!(message, ServerMessage::PlayerJoin(player) if player.user_id == user_b)));
    let lock = messages(&events[b]).iter().find_map(|message| if let ServerMessage::Attributes { lock_time, .. } = message { Some(*lock_time) } else { None }).unwrap();
    assert_eq!(lock, 0, "a public room is its host's: it never locks");
    let number = load_number(&events[b]);
    assert_eq!(load_number(&events[a]), number);
    net.send(a, &ClientMessage::LoadRequest { number });
    net.send(b, &ClientMessage::LoadDone);
    let events = net.pump(100);
    assert!(reset_of(&events[a]).is_none(), "B has not loaded A's recipe yet");

    // B's download of A's recipe.
    net.send(b, &ClientMessage::RecipeRequest { user_id: user_a });
    let events = net.pump(200);
    let received = messages(&events[b]);
    assert!(received.contains(&ServerMessage::RecipeHead { user_id: user_a, size: 2500 }));
    let chunks: Vec<usize> = received.iter().filter_map(|message| if let ServerMessage::RecipeData { data, .. } = message { Some(data.len()) } else { None }).collect();
    assert_eq!(chunks, vec![1024, 1024, 452]);
    net.send(b, &ClientMessage::RecipeRequest { user_id: user_b });
    assert!(messages(&net.pump(100)[b]).contains(&ServerMessage::RecipeHead { user_id: user_b, size: 0 }), "no recipe: the default skater");
    net.send(b, &ClientMessage::LoadRequest { number });
    let events = net.pump(100);
    assert_eq!(reset_of(&events[a]), Some(([user_a, user_b, 0, 0, 0, 0], reset::LOBBY_SKATE)));
    assert_eq!(reset_of(&events[b]), Some(([user_a, user_b, 0, 0, 0, 0], reset::LOBBY_SKATE)));

    // Replay frames reach the other player.
    let frame = |tick: u32| NetFrame { tick, header: [0; HEADER_WORDS], pose: None, twist: [0.0; 4], camera: Vec::new(), audio_floats: Vec::new(), audio_words: Vec::new(), hud: Vec::new() };
    net.clients[a].1.send_frames(&[frame(1), frame(2)]);
    let events = net.pump(100);
    assert!(events[b].iter().any(|event| matches!(event, ClientEvent::Frame { user_id, frame, .. } if *user_id == user_a && frame.tick == 2)));

    // A turn-based challenge's script stream goes to the challenge's other players only: none in lobby skate.
    let scripted = |events: &[ClientEvent]| messages(events).into_iter().any(|message| matches!(message, ServerMessage::Scripted { .. }));
    net.send(a, &ClientMessage::Script(vec![1, 2, 3]));
    assert!(!scripted(&net.pump(100)[b]), "no script stream in lobby skate");

    // No rotation: the host starts the challenge, with both.
    net.advance_clock(80);
    assert!(reset_of(&net.pump(100)[a]).is_none(), "no timed start");
    net.send(b, &ClientMessage::GameRequest { request: request::START_GAME, value: 1 });
    assert!(reset_of(&net.pump(100)[a]).is_none(), "only the host starts it");
    net.send(a, &ClientMessage::GameRequest { request: request::START_GAME, value: 1 });
    let events = net.pump(100);
    assert_eq!(reset_of(&events[a]), Some(([user_a, user_b, 0, 0, 0, 0], reset::CHALLENGE)));
    net.send(a, &ClientMessage::Script(vec![1, 2, 3]));
    let events = net.pump(100);
    assert!(messages(&events[b]).contains(&ServerMessage::Scripted { from: user_a, data: vec![1, 2, 3] }));
    assert!(!scripted(&events[a]), "not back to its sender");

    // Completion, results, the display, the host's next challenge and the reset into lobby skate.
    net.send(a, &ClientMessage::Complete);
    assert!(!messages(&net.pump(100)[a]).contains(&ServerMessage::AllPlayersComplete), "B has not completed");
    net.send(b, &ClientMessage::Complete);
    assert!(messages(&net.pump(100)[b]).contains(&ServerMessage::AllPlayersComplete));
    net.send(b, &ClientMessage::Script(vec![4]));
    assert!(scripted(&net.pump(100)[a]), "the stream's last pieces while the results come in");
    net.send(a, &ClientMessage::Results(GameResult { event_time: 0.0, score: 900, finish_reason: 1, ranking: 0 }));
    net.send(b, &ClientMessage::Results(GameResult { event_time: 0.0, score: 300, finish_reason: 1, ranking: 1 }));
    let events = net.pump(100);
    let rows = messages(&events[b]).into_iter().find_map(|message| if let ServerMessage::FinalResults(rows) = message { Some(rows) } else { None }).unwrap();
    assert_eq!(rows.iter().map(|row| (row.user_id, row.score)).collect::<Vec<_>>(), vec![(user_a, 900), (user_b, 300)]);
    net.send(b, &ClientMessage::Script(vec![5]));
    assert!(scripted(&net.pump(100)[a]), "the graphs' last states while the results show");
    let events = net.pump(11_000);
    assert!(messages(&events[a]).contains(&ServerMessage::ExitPostChallenge));
    net.send(b, &ClientMessage::Script(vec![6]));
    assert!(scripted(&net.pump(100)[a]), "and at the display's end");
    let mut next: Attributes = Default::default();
    next[attribute::CHALLENGE_KEY] = "888".into();
    net.send(b, &ClientMessage::ResetAttributes(next.clone()));
    assert!(!messages(&net.pump(100)[a]).iter().any(|message| matches!(message, ServerMessage::Attributes { .. })), "only the host picks the next challenge");
    net.send(a, &ClientMessage::ResetAttributes(next));
    let events = net.pump(100);
    assert!(messages(&events[b]).iter().any(|message| matches!(message, ServerMessage::Attributes { attributes, lock_time: 0 } if attributes[attribute::CHALLENGE_KEY] == "888")));
    net.send(a, &ClientMessage::LoadDone);
    net.send(b, &ClientMessage::LoadDone);
    let events = net.pump(100);
    assert_eq!(reset_of(&events[b]), Some(([user_a, user_b, 0, 0, 0, 0], reset::LOBBY_SKATE)));
    net.send(b, &ClientMessage::Script(vec![7]));
    assert!(!scripted(&net.pump(100)[a]), "none back in lobby skate");

    // A leaves: B hears so, and is the host now (the first player).
    net.send(a, &ClientMessage::LeaveGame);
    let events = net.pump(100);
    assert!(messages(&events[b]).contains(&ServerMessage::PlayerLeave { user_id: user_a, reason: 0 }));
    net.send(b, &ClientMessage::GameRequest { request: request::HEARTBEAT, value: 0 });
    net.pump(100);
}

#[test]
fn a_participant_stuck_in_the_challenge_holds_the_others_a_minute_at_most() {
    let mut net = Net::new();
    let a = net.add("Skater A");
    let b = net.add("Skater B");
    let events = net.pump(200);
    signed_in(&events[a]);
    signed_in(&events[b]);
    net.send(a, &ClientMessage::PlayNow(search(search::CREATE_GAME, "777")));
    let (_, game) = result_of(&net.pump(100)[a]);
    net.send(a, &ClientMessage::JoinGame { game, participant: true });
    let number = load_number(&net.pump(100)[a]);
    net.send(a, &ClientMessage::LoadDone);
    net.send(a, &ClientMessage::LoadRequest { number });
    net.pump(100);
    net.send(b, &ClientMessage::JoinGame { game, participant: true });
    let number = load_number(&net.pump(100)[b]);
    for player in [a, b] {
        net.send(player, &ClientMessage::LoadDone);
        net.send(player, &ClientMessage::LoadRequest { number });
    }
    net.pump(100);
    net.send(a, &ClientMessage::GameRequest { request: request::START_GAME, value: 1 });
    assert!(reset_of(&net.pump(100)[a]).is_some_and(|(_, kind)| kind == reset::CHALLENGE));

    // A's game ends the challenge; B's never does (its game stuck), though B stays in the game.
    net.send(a, &ClientMessage::Complete);
    let complete = |events: &[ClientEvent]| messages(events).contains(&ServerMessage::AllPlayersComplete);
    let mut waited = 0;
    let mut events = net.pump(100);
    while !complete(&events[a]) && waited < 70_000 {
        for player in [a, b] {
            net.send(player, &ClientMessage::GameRequest { request: request::HEARTBEAT, value: 0 });
        }
        events = net.pump(5_000);
        waited += 5_000;
    }
    assert!((55_000..=65_000).contains(&waited), "the others went on after {waited} ms");
    assert!(complete(&events[b]), "B's game takes it as the challenge's end");
}

#[test]
fn a_private_room_takes_no_one_else_and_starts_on_the_host() {
    let mut net = Net::new();
    let a = net.add("Host");
    let b = net.add("Other");
    let events = net.pump(200);
    let user_a = signed_in(&events[a]);
    let mut private = search(search::CREATE_GAME, "777");
    private.filters.retain(|(index, _)| usize::from(*index) != attribute::IS_PRIVATE);
    private.filters.push((attribute::IS_PRIVATE as u8, "true".into()));
    net.send(a, &ClientMessage::PlayNow(private));
    let (_, game) = result_of(&net.pump(100)[a]);
    net.send(a, &ClientMessage::JoinGame { game, participant: true });
    let number = load_number(&net.pump(100)[a]);
    net.send(a, &ClientMessage::LoadDone);
    net.send(a, &ClientMessage::LoadRequest { number });
    net.pump(100);
    net.send(b, &ClientMessage::JoinGame { game, participant: true });
    assert!(messages(&net.pump(100)[b]).iter().any(|message| matches!(message, ServerMessage::GameJoinFailed { .. })));
    net.send(b, &ClientMessage::PlayNow(search(search::FIND_EXISTING_GAME, "777")));
    assert_eq!(result_of(&net.pump(100)[b]).0, play_now::NO_MATCH, "a private room is not found");
    net.advance_clock(1000);
    assert!(reset_of(&net.pump(100)[a]).is_none(), "a private room never locks");

    // Opened to everyone: found and joined, still the host's (private to its players' games, no lock).
    net.send(a, &ClientMessage::GameRequest { request: request::OPEN_PRIVATE_GAME_TO_PUBLIC, value: 1 });
    net.pump(100);
    net.send(b, &ClientMessage::ListGames { filter: None, allow_full: false });
    assert!(messages(&net.pump(100)[b]).iter().any(|message| matches!(message, ServerMessage::Games(games) if games.iter().any(|listed| listed.game == game && listed.attributes[attribute::IS_PRIVATE] == "false"))));
    net.send(b, &ClientMessage::PlayNow(search(search::FIND_EXISTING_GAME, "777")));
    assert_eq!(result_of(&net.pump(100)[b]), (play_now::SUCCESS, game));
    net.send(b, &ClientMessage::JoinGame { game, participant: true });
    let events = net.pump(100);
    let joined = messages(&events[b]);
    assert!(joined.iter().any(|message| matches!(message, ServerMessage::GameJoined { attributes, .. } if attributes[attribute::IS_PRIVATE] == "true")));
    assert!(joined.iter().all(|message| !matches!(message, ServerMessage::Attributes { lock_time, .. } if *lock_time != 0)), "no lock");
    let number = load_number(&events[b]);
    net.send(a, &ClientMessage::LoadRequest { number });
    net.send(b, &ClientMessage::LoadDone);
    net.send(b, &ClientMessage::LoadRequest { number });
    net.pump(100);
    net.advance_clock(1000);
    assert!(reset_of(&net.pump(100)[a]).is_none(), "an open room never locks either");
    net.send(a, &ClientMessage::GameRequest { request: request::START_GAME, value: 1 });
    let reset = reset_of(&net.pump(100)[a]);
    assert!(matches!(reset, Some((players, kind)) if kind == reset::CHALLENGE && players[0] == user_a), "the host starts it, first");
}

#[test]
fn a_player_renames_outside_a_game_and_keeps_the_name_in_one() {
    let mut net = Net::new();
    let a = net.add("Skater One");
    let events = net.pump(200);
    signed_in(&events[a]);
    net.send(a, &ClientMessage::Rename { nickname: "New Name".into() });
    let events = net.pump(200);
    assert!(messages(&events[a]).contains(&ServerMessage::Renamed { nickname: "New Name".into(), accepted: true }));

    net.send(a, &ClientMessage::PlayNow(search(search::CREATE_GAME, "1")));
    let events = net.pump(200);
    let (_, game) = result_of(&events[a]);
    net.send(a, &ClientMessage::JoinGame { game, participant: true });
    let events = net.pump(200);
    let joined = messages(&events[a]).into_iter().find_map(|message| if let ServerMessage::GameJoined { players, .. } = message { Some(players) } else { None }).expect("joined");
    assert_eq!(joined[0].name, "New Name");
    net.send(a, &ClientMessage::Rename { nickname: "Other".into() });
    let events = net.pump(200);
    assert!(messages(&events[a]).contains(&ServerMessage::Renamed { nickname: "New Name".into(), accepted: false }));
}

#[test]
fn chat_reaches_every_member_once_the_skater_is_in_the_world() {
    let mut net = Net::new();
    let a = net.add("Skater A");
    let b = net.add("Skater B");
    let events = net.pump(200);
    let user_a = signed_in(&events[a]);
    signed_in(&events[b]);
    net.send(a, &ClientMessage::PlayNow(search(search::CREATE_GAME, "777")));
    let (_, game) = result_of(&net.pump(100)[a]);
    net.send(a, &ClientMessage::JoinGame { game, participant: true });
    let number = load_number(&net.pump(100)[a]);
    net.send(a, &ClientMessage::LoadDone);
    net.send(a, &ClientMessage::LoadRequest { number });
    net.pump(100);
    net.send(b, &ClientMessage::JoinGame { game, participant: true });
    let number = load_number(&net.pump(100)[b]);
    for player in [a, b] {
        net.send(player, &ClientMessage::LoadDone);
        net.send(player, &ClientMessage::LoadRequest { number });
    }
    net.pump(100);

    let chat = |events: &[ClientEvent]| {
        messages(events).into_iter().filter_map(|message| if let ServerMessage::Chat { user_id, text } = message { Some((user_id, text)) } else { None }).collect::<Vec<_>>()
    };
    net.send(a, &ClientMessage::Chat("too early".into()));
    let events = net.pump(100);
    assert!(chat(&events[a]).is_empty() && chat(&events[b]).is_empty(), "no line before the skater is in the world");

    // A's first frame: its chat is enabled (B's is not), and its lines reach every member, itself too.
    let frame = |tick: u32| NetFrame { tick, header: [0; HEADER_WORDS], pose: None, twist: [0.0; 4], camera: Vec::new(), audio_floats: Vec::new(), audio_words: Vec::new(), hud: Vec::new() };
    net.clients[a].1.send_frames(&[frame(1), frame(2)]);
    let events = net.pump(100);
    assert!(messages(&events[a]).contains(&ServerMessage::ChatEnabled));
    assert!(!messages(&events[b]).contains(&ServerMessage::ChatEnabled));
    net.send(a, &ClientMessage::Chat("gg, one more?".into()));
    let events = net.pump(100);
    assert_eq!(chat(&events[a]), vec![(user_a, "gg, one more?".to_owned())]);
    assert_eq!(chat(&events[b]), vec![(user_a, "gg, one more?".to_owned())]);
    net.clients[a].1.send_frames(&[frame(3), frame(4)]);
    assert!(!messages(&net.pump(100)[a]).contains(&ServerMessage::ChatEnabled), "once a game");

    // The flood limit: five lines in any ten seconds.
    for line in 0..7 {
        net.send(a, &ClientMessage::Chat(format!("line {line}")));
    }
    assert_eq!(chat(&net.pump(100)[b]).len(), 4, "the window's fifth line is the last");
    let events = net.pump(10_500);
    assert!(chat(&events[b]).is_empty());
    net.send(a, &ClientMessage::Chat("later".into()));
    assert_eq!(chat(&net.pump(100)[b]), vec![(user_a, "later".to_owned())], "a new window");

    // A line the prompt cannot make: the connection goes.
    net.send(a, &ClientMessage::Chat(" padded".into()));
    let events = net.pump(100);
    assert!(messages(&events[b]).contains(&ServerMessage::PlayerLeave { user_id: user_a, reason: leave::KICKED_FOR_CHAT }));
}

#[test]
fn infinite_rounds_is_the_host_s_spot_battle_option_and_the_host_ends_the_battle() {
    let mut net = Net::new();
    let a = net.add("Skater A");
    let b = net.add("Skater B");
    let events = net.pump(200);
    signed_in(&events[a]);
    signed_in(&events[b]);
    let game = spot_battle_room(&mut net, a);
    join_and_load(&mut net, b, &[a, b], game);
    let on = ClientMessage::ChallengeOption { option: challenge_option::INFINITE_ROUNDS, value: 1 };

    // The host's alone; every member hears the change; a request that changes nothing gets the value in effect back.
    net.send(b, &on);
    let events = net.pump(100);
    assert!(options(&events[a]).is_empty(), "not the host's");
    assert_eq!(options(&events[b]), vec![(challenge_option::INFINITE_ROUNDS, 0, false)], "the room's value back");
    net.send(a, &on);
    let events = net.pump(100);
    assert_eq!(options(&events[a]), vec![(challenge_option::INFINITE_ROUNDS, 1, true)]);
    assert_eq!(options(&events[b]), vec![(challenge_option::INFINITE_ROUNDS, 1, true)]);
    net.send(a, &on);
    let events = net.pump(100);
    assert_eq!(options(&events[a]), vec![(challenge_option::INFINITE_ROUNDS, 1, false)]);
    assert!(options(&events[b]).is_empty());

    // In play the option stays as the battle started.
    net.send(a, &ClientMessage::GameRequest { request: request::START_GAME, value: 1 });
    assert!(reset_of(&net.pump(100)[a]).is_some_and(|(_, kind)| kind == reset::CHALLENGE));
    net.send(a, &ClientMessage::ChallengeOption { option: challenge_option::INFINITE_ROUNDS, value: 0 });
    let events = net.pump(100);
    assert_eq!(options(&events[a]), vec![(challenge_option::INFINITE_ROUNDS, 1, false)]);
    assert!(options(&events[b]).is_empty());

    // No last round: the room's longest game (600 s and the 30 s grace) does not end the battle.
    let complete = |events: &[ClientEvent]| messages(events).contains(&ServerMessage::AllPlayersComplete);
    for pump in keep_alive(&mut net, &[a, b], 700_000) {
        assert!(!complete(&pump[a]), "an endless battle runs past the longest game");
    }

    // Only the host ends it, once; every member hears it.
    net.send(b, &ClientMessage::EndChallenge);
    let events = net.pump(100);
    assert!(!messages(&events[a]).contains(&ServerMessage::ChallengeEnded), "the host's alone");
    net.send(a, &ClientMessage::EndChallenge);
    let events = net.pump(100);
    assert!(messages(&events[a]).contains(&ServerMessage::ChallengeEnded));
    assert!(messages(&events[b]).contains(&ServerMessage::ChallengeEnded));
    net.send(a, &ClientMessage::EndChallenge);
    assert!(!messages(&net.pump(100)[b]).contains(&ServerMessage::ChallengeEnded), "once");

    // Neither game completes (both stuck): the results come END_WAIT later all the same.
    let mut waited = 0;
    for pump in keep_alive(&mut net, &[a, b], 60_000) {
        waited += 5_000;
        if complete(&pump[a]) {
            assert!(complete(&pump[b]));
            break;
        }
    }
    assert!((25_000..=35_000).contains(&waited), "the battle ended {waited} ms after the host ended it");
}

#[test]
fn a_joining_player_finds_infinite_rounds_on() {
    let mut net = Net::new();
    let a = net.add("Skater A");
    let b = net.add("Skater B");
    let events = net.pump(200);
    signed_in(&events[a]);
    signed_in(&events[b]);
    let game = spot_battle_room(&mut net, a);
    net.send(a, &ClientMessage::ChallengeOption { option: challenge_option::INFINITE_ROUNDS, value: 1 });
    assert_eq!(options(&net.pump(100)[a]), vec![(challenge_option::INFINITE_ROUNDS, 1, true)]);
    let joined = join_and_load(&mut net, b, &[a, b], game);
    assert_eq!(options(&joined[b]), vec![(challenge_option::INFINITE_ROUNDS, 1, false)], "the room's option, not news");
    assert!(options(&joined[a]).is_empty());
}

#[test]
fn infinite_rounds_and_end_challenge_are_a_spot_battle_s() {
    let mut net = Net::new();
    let a = net.add("Skater A");
    let events = net.pump(200);
    signed_in(&events[a]);
    // A Best Trick room (the `search` helper's).
    net.send(a, &ClientMessage::PlayNow(search(search::CREATE_GAME, "777")));
    let (_, game) = result_of(&net.pump(100)[a]);
    net.send(a, &ClientMessage::JoinGame { game, participant: true });
    let number = load_number(&net.pump(100)[a]);
    net.send(a, &ClientMessage::LoadDone);
    net.send(a, &ClientMessage::LoadRequest { number });
    net.pump(100);
    net.send(a, &ClientMessage::ChallengeOption { option: challenge_option::INFINITE_ROUNDS, value: 1 });
    assert_eq!(options(&net.pump(100)[a]), vec![(challenge_option::INFINITE_ROUNDS, 0, false)], "no Spot Battle: it stays off");
    net.send(a, &ClientMessage::GameRequest { request: request::START_GAME, value: 1 });
    assert!(reset_of(&net.pump(100)[a]).is_some_and(|(_, kind)| kind == reset::CHALLENGE));
    net.send(a, &ClientMessage::EndChallenge);
    assert!(!messages(&net.pump(100)[a]).contains(&ServerMessage::ChallengeEnded), "End Challenge is a Spot Battle's");
}

/// A public room of `challenge_type` made by `player` and joined (loaded) by it alone: its id.
fn public_room(net: &mut Net, player: usize, challenge_type: &str, key: &str) -> u32 {
    let mut play = search(search::CREATE_GAME, key);
    for (index, value) in &mut play.filters {
        if usize::from(*index) == attribute::CHALLENGE_TYPE {
            *value = challenge_type.into();
        }
    }
    net.send(player, &ClientMessage::PlayNow(play));
    let (_, game) = result_of(&net.pump(100)[player]);
    join_and_load(net, player, &[player], game);
    game
}

/// The lobby browser's list as `player` gets it (`None`: unanswered).
fn lobbies(net: &mut Net, player: usize) -> Option<Vec<LobbyInfo>> {
    net.send(player, &ClientMessage::ListLobbies);
    messages(&net.pump(1_500)[player]).into_iter().find_map(|message| if let ServerMessage::Lobbies(lobbies) = message { Some(lobbies) } else { None })
}

/// The server's answer to `player`'s pick of a game of the list.
fn pick(net: &mut Net, player: usize, picked: u32) -> u8 {
    net.send(player, &ClientMessage::JoinLobby { game: picked });
    messages(&net.pump(1_500)[player])
        .into_iter()
        .find_map(|message| if let ServerMessage::LobbyJoin { game, result } = message { (game == picked).then_some(result) } else { None })
        .expect("an answer")
}

#[test]
fn the_lobby_browser_lists_the_public_games_with_their_players() {
    let mut net = Net::new();
    let players: Vec<usize> = (0..8).map(|index| net.add(&format!("Skater {index}"))).collect();
    let watcher = net.add("Watcher");
    net.pump(200);
    assert_eq!(lobbies(&mut net, watcher), Some(Vec::new()), "no games yet");

    // A free skate of one, a private room, a full game of S.K.A.T.E. and a Spot Battle of two.
    let free_skate = public_room(&mut net, players[0], "OnlineFreeSkate", "11");
    let mut private = search(search::CREATE_GAME, "22");
    private.filters.retain(|(index, _)| usize::from(*index) != attribute::IS_PRIVATE);
    private.filters.push((attribute::IS_PRIVATE as u8, "true".into()));
    net.send(players[1], &ClientMessage::PlayNow(private));
    let (_, private) = result_of(&net.pump(100)[players[1]]);
    join_and_load(&mut net, players[1], &[players[1]], private);
    let skate = public_room(&mut net, players[2], "SKATE", "-33");
    for count in 3..6 {
        join_and_load(&mut net, players[count], &players[2..=count], skate);
    }
    let battle = public_room(&mut net, players[6], "OwnTheSpot", "44");
    join_and_load(&mut net, players[7], &players[6..8], battle);

    let listed = lobbies(&mut net, watcher).expect("a list");
    assert_eq!(listed.iter().map(|lobby| lobby.game).collect::<Vec<_>>(), vec![battle, free_skate, skate], "more players first, the full one last, no private room");
    assert_eq!(
        listed[0],
        LobbyInfo {
            game: battle,
            challenge_type: "OwnTheSpot".into(),
            challenge_key: "44".into(),
            max_players: 6,
            phase: lobby_phase::PRE_GAME,
            players: vec!["Skater 6".into(), "Skater 7".into()],
        }
    );
    assert_eq!((listed[1].phase, listed[1].players.len()), (lobby_phase::NONE, 1), "a free skate is at nothing");
    assert_eq!((listed[2].max_players, listed[2].players.len(), listed[2].challenge_key.as_str()), (4, 4, "-33"));

    // The Spot Battle starts: it is in game.
    net.send(players[6], &ClientMessage::GameRequest { request: request::START_GAME, value: 1 });
    net.pump(100);
    let listed = lobbies(&mut net, watcher).expect("a list");
    assert_eq!((listed[0].game, listed[0].phase), (battle, lobby_phase::IN_GAME));
}

#[test]
fn the_lobby_browser_s_pick_is_ready_full_playing_or_gone() {
    let mut net = Net::new();
    let players: Vec<usize> = (0..6).map(|index| net.add(&format!("Skater {index}"))).collect();
    net.pump(200);
    let picker = players[5];
    assert_eq!(pick(&mut net, picker, 99), lobby_join::GONE, "no such game");

    let skate = public_room(&mut net, players[0], "SKATE", "1");
    assert_eq!(pick(&mut net, picker, skate), lobby_join::READY);
    net.send(players[0], &ClientMessage::GameRequest { request: request::START_GAME, value: 1 });
    net.pump(100);
    assert_eq!(pick(&mut net, picker, skate), lobby_join::PLAYING, "it takes players once the challenge is over");
    net.send(picker, &ClientMessage::JoinGame { game: skate, participant: true });
    assert!(messages(&net.pump(100)[picker]).contains(&ServerMessage::GameJoinFailed { reason: join::PLAYING }));
    net.send(players[0], &ClientMessage::LeaveGame);
    net.pump(100);
    assert_eq!(pick(&mut net, picker, skate), lobby_join::GONE, "its last player left");

    let skate = public_room(&mut net, players[1], "SKATE", "1");
    for count in 2..5 {
        join_and_load(&mut net, players[count], &players[1..=count], skate);
    }
    assert_eq!(pick(&mut net, picker, skate), lobby_join::FULL);
    net.send(picker, &ClientMessage::JoinGame { game: skate, participant: true });
    assert!(messages(&net.pump(100)[picker]).contains(&ServerMessage::GameJoinFailed { reason: join::FULL }));
}

#[test]
fn the_lobby_browser_leaves_out_a_game_whose_host_removed_the_player() {
    let mut net = Net::new();
    let host = net.add("Host");
    let guest = net.add("Guest");
    net.pump(200);
    let game = public_room(&mut net, host, "SKATE", "1");
    join_and_load(&mut net, guest, &[host, guest], game);
    net.send(host, &ClientMessage::GameRequest { request: request::KICK_PLAYER, value: 1 });
    net.pump(100);
    assert_eq!(lobbies(&mut net, guest), Some(Vec::new()));
    assert_eq!(pick(&mut net, guest, game), lobby_join::GONE);
    assert_eq!(lobbies(&mut net, host).expect("a list").len(), 1, "the others still see it");
}

#[test]
fn the_lobby_browser_s_list_is_asked_for_at_most_once_a_second() {
    let mut net = Net::new();
    let player = net.add("Skater");
    net.pump(200);
    for _ in 0..30 {
        net.send(player, &ClientMessage::ListLobbies);
    }
    let answers = messages(&net.pump(100)[player]).iter().filter(|message| matches!(message, ServerMessage::Lobbies(_))).count();
    assert_eq!(answers, 5, "the burst, then nothing");
    assert!(lobbies(&mut net, player).is_none_or(|lobbies| lobbies.is_empty()));
    net.pump(5_000);
    assert_eq!(lobbies(&mut net, player), Some(Vec::new()), "and again later");
}

#[test]
fn a_player_signs_in_with_the_longest_name_and_its_characters() {
    let mut net = Net::new();
    let named = net.add("O'Neil_the-2nd x");
    let unnamed = net.add("nope!");
    let events = net.pump(200);
    signed_in(&events[named]);
    assert!(
        events[unnamed].iter().any(|event| matches!(event, ClientEvent::Disconnected(crate::client::Disconnect::Closed(reason)) if *reason == leave::KICKED_FOR_NICKNAME)),
        "a name the prompt does not make is refused"
    );
}

/// How the client's connection ended.
fn ends(events: &[ClientEvent]) -> Vec<Disconnect> {
    events.iter().filter_map(|event| if let ClientEvent::Disconnected(why) = event { Some(why.clone()) } else { None }).collect()
}

fn chats(events: &[ClientEvent]) -> Vec<String> {
    messages(events).into_iter().filter_map(|message| if let ServerMessage::Chat { text, .. } = message { Some(text) } else { None }).collect()
}

/// `player` joins game `picked`: the reason it could not.
fn refusal(net: &mut Net, player: usize, picked: u32) -> Option<u8> {
    net.send(player, &ClientMessage::JoinGame { game: picked, participant: true });
    let events = net.pump(1_100);
    messages(&events[player]).iter().find_map(|message| if let ServerMessage::GameJoinFailed { reason } = message { Some(*reason) } else { None })
}

fn address(host: u8) -> IpAddr {
    IpAddr::from([10, 0, 0, host])
}

/// Lifts these bans of one address, or this hardware ban.
fn lift(chat: Option<IpAddr>, matchmaking: Option<IpAddr>, ip: Option<IpAddr>, hardware: Option<&str>) -> Action {
    Action::Lift {
        chat: chat.into_iter().collect(),
        matchmaking: matchmaking.into_iter().collect(),
        ip: ip.into_iter().collect(),
        hardware: hardware.into_iter().map(str::to_owned).collect(),
    }
}

#[test]
fn a_game_of_another_version_is_refused_and_told_why() {
    let mut net = Net::new();
    let other = net.add_machine("Old", [10, 0, 0, 1], machine("OLD-PF2ABC12"), Build::new([8; 32]));
    let same = net.add("New");
    let events = net.pump(500);
    assert_eq!(ends(&events[other]), [Disconnect::Refused(crate::protocol::refuse::BUILD)]);
    signed_in(&events[same]);
    assert_eq!(net.server.players(), 1);
}

/// The version is the file's, and the build's secret changes with it (`build.rs`).
#[test]
fn the_version_is_the_file_s() {
    let file = std::fs::read_to_string(concat!(env!("CARGO_MANIFEST_DIR"), "/../../server-version.txt")).unwrap();
    assert_eq!(crate::VERSION, file.trim());
    assert_eq!(crate::VERSION_Z.trim_end_matches('\0'), crate::VERSION);
}

#[test]
fn a_chat_shadowbanned_player_s_lines_come_back_to_it_alone() {
    let mut net = Net::new();
    let (host, guest) = (net.add("Host"), net.add("Guest"));
    net.pump(100);
    let game = public_room(&mut net, host, "BestTrick", "777");
    join_and_load(&mut net, guest, &[host, guest], game);
    // Their first frames: their skaters are in the world, and their chat is on.
    let frame = NetFrame { tick: 1, header: [0; HEADER_WORDS], pose: None, twist: [0.0; 4], camera: Vec::new(), audio_floats: Vec::new(), audio_words: Vec::new(), hud: Vec::new() };
    for player in [host, guest] {
        net.clients[player].1.send_frames(std::slice::from_ref(&frame));
    }
    net.pump(200);
    assert_eq!(net.act(Action::ChatShadowban(vec![(address(2), "Guest".into())])), "Guest is chat-shadowbanned.");
    net.send(guest, &ClientMessage::Chat("you all stink".into()));
    let events = net.pump(300);
    assert!(chats(&events[host]).is_empty(), "no one else sees it");
    assert_eq!(chats(&events[guest]), ["you all stink"], "it looks sent to its sender");
    net.send(host, &ClientMessage::Chat("hi".into()));
    assert_eq!(chats(&net.pump(300)[guest]), ["hi"], "it still reads the others");
    assert_eq!(net.act(lift(Some(address(2)), None, None, None)), "The chat shadowban on Guest is lifted.");
    net.send(guest, &ClientMessage::Chat("sorry".into()));
    assert_eq!(chats(&net.pump(300)[host]), ["sorry"]);
}

/// A matchmaking-shadowbanned player finds, sees and joins no game, and no one finds, sees or joins one it is in; it
/// makes games of its own, and nothing tells it.
#[test]
fn a_matchmaking_shadowbanned_player_plays_alone() {
    let mut net = Net::new();
    let (host, troll, stranger) = (net.add("Host"), net.add("Troll"), net.add("Stranger"));
    net.pump(100);
    let shared = public_room(&mut net, host, "BestTrick", "777");
    assert_eq!(net.act(Action::MatchmakingShadowban(vec![(address(2), "Troll".into())])), "Troll is matchmaking-shadowbanned.");
    assert_eq!(lobbies(&mut net, troll), Some(Vec::new()), "the browser lists nothing");
    net.pump(1_100);
    assert_eq!(pick(&mut net, troll, shared), lobby_join::GONE);
    net.send(troll, &ClientMessage::PlayNow(search(search::FIND_EXISTING_GAME, "777")));
    assert_eq!(result_of(&net.pump(1_100)[troll]).0, play_now::NO_MATCH, "a search finds nothing");
    net.send(troll, &ClientMessage::ListGames { filter: None, allow_full: true });
    let events = net.pump(1_100);
    assert!(messages(&events[troll]).contains(&ServerMessage::Games(Vec::new())));
    assert_eq!(refusal(&mut net, troll, shared), Some(join::NO_GAME), "nor by the game's id");
    let own = public_room(&mut net, troll, "BestTrick", "777");
    net.pump(1_100);
    assert_eq!(lobbies(&mut net, stranger).unwrap().iter().map(|lobby| lobby.game).collect::<Vec<_>>(), [shared], "no one is shown its game");
    net.pump(1_100);
    assert_eq!(pick(&mut net, stranger, own), lobby_join::GONE);
    assert_eq!(refusal(&mut net, stranger, own), Some(join::NO_GAME));
    net.send(stranger, &ClientMessage::PlayNow(search(search::FIND_EXISTING_GAME, "777")));
    assert_eq!(result_of(&net.pump(1_100)[stranger]), (play_now::SUCCESS, shared));
    assert_eq!(net.act(lift(None, Some(address(2)), None, None)), "The matchmaking shadowban on Troll is lifted.");
    assert_eq!(lobbies(&mut net, stranger).unwrap().len(), 2, "listed again");
}

/// A matchmaking shadowban takes its player out of the game it shares at once: its connection closes as a lost one, as
/// any, and the others play on.
#[test]
fn a_matchmaking_shadowban_takes_its_player_out_of_a_shared_game_at_once() {
    let mut net = Net::new();
    let (troll, guest) = (net.add("Troll"), net.add("Guest"));
    net.pump(100);
    let game = public_room(&mut net, troll, "BestTrick", "777");
    join_and_load(&mut net, guest, &[troll, guest], game);
    assert_eq!(
        net.act(Action::MatchmakingShadowban(vec![(address(1), "Troll".into())])),
        "Troll is matchmaking-shadowbanned. 1 player was taken out of a game with others."
    );
    let events = net.pump(500);
    assert_eq!(ends(&events[troll]), [Disconnect::Closed(leave::LOST_CONNECTION)], "nothing names the ban");
    assert!(messages(&events[guest]).iter().any(|message| matches!(message, ServerMessage::PlayerLeave { reason: leave::LOST_CONNECTION, .. })));
    let view = net.view();
    assert_eq!(view.players.iter().map(|player| (player.name.as_str(), player.game)).collect::<Vec<_>>(), [("Guest", Some((game, true)))]);
    assert_eq!(view.matchmaking_shadowbans, [(address(1), "Troll".to_owned())]);
    assert_eq!(net.act(Action::MatchmakingShadowban(vec![(address(1), "Back".into())])), "Back was matchmaking-shadowbanned already.");
}

#[test]
fn an_ip_ban_closes_the_address_s_connections_without_a_word_and_a_lift_lets_it_back() {
    let mut net = Net::new();
    let (host, troll) = (net.add("Host"), net.add("Troll"));
    net.pump(100);
    let game = public_room(&mut net, host, "BestTrick", "777");
    join_and_load(&mut net, troll, &[host, troll], game);
    assert_eq!(net.act(Action::IpBan(vec![(address(2), "Troll".into())])), "Troll is IP-banned. 1 connection closed.", "the page shows no address");
    assert_eq!(net.act(Action::IpBan(vec![(address(2), "Troll".into())])), "Troll was IP-banned already.");
    let events = net.pump(1_000);
    assert!(messages(&events[host]).iter().any(|message| matches!(message, ServerMessage::PlayerLeave { reason: leave::LOST_CONNECTION, .. })));
    assert_eq!(ends(&events[troll]), [], "it is not told");
    assert_eq!(ends(&net.pump(11_000)[troll]), [Disconnect::TimedOut], "its connection ends as one whose link went silent");
    let again = net.add_machine("Again", [10, 0, 0, 2], machine("ANOTHER-W1N4A0"), BUILD);
    assert_eq!(ends(&net.pump(9_000)[again]), [Disconnect::Unreachable], "as against a server that is down");
    assert_eq!(net.act(lift(Some(address(2)), None, Some(address(2)), None)), "A ticked chat shadowban was not in force. The IP ban on Troll is lifted.");
    let back = net.add_machine("Back", [10, 0, 0, 2], machine("ANOTHER-W1N4A0"), BUILD);
    signed_in(&net.pump(500)[back]);
}

/// A game signs in only with hardware IDs a game could have read: with none, or with ones that cannot be, the server
/// meets it with the silence a banned machine gets.
#[test]
fn a_sign_in_without_valid_hardware_ids_is_refused_in_silence() {
    let mut net = Net::new();
    let good = machine("GOOD-PF2ABC12");
    let flawed = [
        ("none", Vec::new()),
        ("a kind past the last", vec![good[0], HardwareId { kind: hardware::kind::DISK + 1, ..good[1] }]),
        ("zeroes", vec![HardwareId { digest: [0; hardware::DIGEST_BYTES], ..good[0] }]),
        ("one twice", vec![good[0], good[0]]),
    ];
    for (what, hardware) in flawed {
        let client = net.add_machine("Flawed", [10, 0, 1, 1], hardware, BUILD);
        let events = net.pump(11_000);
        assert_eq!(ends(&events[client]), [Disconnect::TimedOut], "{what}");
    }
    assert_eq!(net.server.players(), 0);
    let client = net.add_machine("Good", [10, 0, 1, 1], good, BUILD);
    signed_in(&net.pump(500)[client]);
}

/// The panel's HWID Ban closes the player's connection at once, without a word, as an IP ban does; no game signs in
/// from that machine again, under any name or from any address, and none is told why. A new system install is caught by
/// the IDs the machine keeps, and its new ID joins the ban. Another machine behind the same address signs in, and a lift
/// lets the banned one back.
#[test]
fn a_hwid_ban_keeps_a_machine_from_signing_in_until_it_is_lifted() {
    let mut net = Net::new();
    let host = net.add("Host");
    let troll = net.add_machine("Troll", [10, 0, 0, 2], machine("TROLL-PF2ABC12"), BUILD);
    net.pump(100);
    let game = public_room(&mut net, host, "BestTrick", "777");
    join_and_load(&mut net, troll, &[host, troll], game);
    assert_eq!(net.view().players.iter().map(|player| (player.name.as_str(), player.hardware_ids)).collect::<Vec<_>>(), [("Host", 2), ("Troll", 2)]);
    assert_eq!(
        net.act(Action::HwidBan(vec![(address(2), "Nobody".into())])),
        "No sign-in of Nobody from that address is known (the server keeps a day's, since it started): use IP Ban."
    );
    assert_eq!(net.act(Action::HwidBan(vec![(address(2), "Troll".into())])), "Troll is HWID-banned. 1 connection closed.");
    let events = net.pump(1_000);
    assert!(messages(&events[host]).iter().any(|message| matches!(message, ServerMessage::PlayerLeave { reason: leave::LOST_CONNECTION, .. })));
    assert_eq!(ends(&events[troll]), [], "it is not told");
    assert_eq!(ends(&net.pump(11_000)[troll]), [Disconnect::TimedOut]);
    let back = net.add_machine("Back", [10, 0, 0, 7], machine("TROLL-PF2ABC12"), BUILD);
    assert_eq!(ends(&net.pump(11_000)[back]), [Disconnect::TimedOut], "not under another name from another address");
    let reinstalled = vec![HardwareId::of(hardware::kind::MACHINE_ID, "fresh-install-0123456789abcdef"), machine("TROLL-PF2ABC12")[1]];
    let fresh = net.add_machine("Fresh", [10, 0, 0, 8], reinstalled.clone(), BUILD);
    assert_eq!(ends(&net.pump(11_000)[fresh]), [Disconnect::TimedOut], "nor after a new system install");
    let new_board = net.add_machine("NewBoard", [10, 0, 0, 9], vec![reinstalled[0], machine("NEWBOARD-MBX1H5T9")[1]], BUILD);
    assert_eq!(ends(&net.pump(11_000)[new_board]), [Disconnect::TimedOut], "the new install's machine id joined the ban");
    let other = net.add_machine("Other", [10, 0, 0, 2], machine("SOMEONE-W1N4A0"), BUILD);
    signed_in(&net.pump(500)[other]);
    let bans = net.view().hardware_bans;
    assert_eq!(bans.iter().map(|ban| (ban.name.as_str(), ban.address)).collect::<Vec<_>>(), [("Troll", Some(address(9)))], "the address it last came from");
    assert_eq!(net.act(Action::HwidBan(vec![(address(2), "Troll".into())])), "Troll was HWID-banned already.", "its sign-in is remembered");
    assert_eq!(net.act(lift(None, None, None, Some(&bans[0].id))), "The HWID ban on Troll is lifted.");
    assert_eq!(net.act(lift(None, None, None, Some(&bans[0].id))), "A ticked HWID ban was not in force.");
    let lifted = net.add_machine("Lifted", [10, 0, 0, 7], machine("TROLL-PF2ABC12"), BUILD);
    signed_in(&net.pump(500)[lifted]);
}

/// A player who takes another name while the panel's page still shows the earlier one is banned from that page all the
/// same, signed in or gone.
#[test]
fn a_hwid_ban_knows_a_player_by_its_earlier_names() {
    let mut net = Net::new();
    let (troll, gone) = (net.add("Troll"), net.add("Quitter"));
    net.pump(100);
    for (player, name) in [(troll, "Angel"), (gone, "Saint")] {
        net.send(player, &ClientMessage::Rename { nickname: name.into() });
    }
    net.pump(100);
    assert_eq!(net.view().players.iter().map(|player| player.name.as_str()).collect::<Vec<_>>(), ["Angel", "Saint"]);
    net.clients[gone].1.disconnect();
    net.pump(200);
    assert_eq!(net.act(Action::HwidBan(vec![(address(1), "Troll".into())])), "Troll is HWID-banned. 1 connection closed.");
    assert_eq!(net.act(Action::HwidBan(vec![(address(2), "Saint".into())])), "Saint is HWID-banned.");
    assert_eq!(net.act(Action::HwidBan(vec![(address(2), "Quitter".into())])), "Quitter was HWID-banned already.");
}

#[test]
fn a_player_renames_a_few_times_at_once_and_no_faster_than_once_a_second() {
    let mut net = Net::new();
    let player = net.add("Name");
    net.pump(100);
    for index in 0..8 {
        net.send(player, &ClientMessage::Rename { nickname: format!("Name {index}") });
    }
    let events = net.pump(100);
    let accepted = messages(&events[player]).iter().filter(|message| matches!(message, ServerMessage::Renamed { accepted: true, .. })).count();
    let refused = messages(&events[player]).iter().filter(|message| matches!(message, ServerMessage::Renamed { accepted: false, .. })).count();
    assert_eq!((accepted, refused), (5, 3), "every request is answered");
    net.pump(1_100);
    net.send(player, &ClientMessage::Rename { nickname: "Later".into() });
    assert!(messages(&net.pump(100)[player]).contains(&ServerMessage::Renamed { nickname: "Later".into(), accepted: true }));
}

/// The ban lists edited by hand apply within a second, without a restart.
#[test]
fn bans_written_by_hand_apply_within_a_second() {
    let path = |what: &str| std::env::temp_dir().join(format!("sk1net-by-hand-{what}-{}.json", std::process::id()));
    let (shadow, hwid) = (path("matchmaking"), path("hwid"));
    for path in [&shadow, &hwid] {
        let _ = std::fs::remove_file(path);
    }
    let mut net = Net::new();
    net.server.set_bans(BanList::default(), BanList::from_file(shadow.clone()), BanList::default());
    net.server.set_hardware_bans(HardwareBans::from_file(hwid.clone()));
    let (host, troll, cheat) = (net.add("Host"), net.add("Troll"), net.add("Cheat"));
    net.pump(100);
    let game = public_room(&mut net, host, "BestTrick", "777");
    join_and_load(&mut net, troll, &[host, troll], game);
    std::fs::write(&shadow, "{\"10.0.0.2\": \"Troll\"}").unwrap();
    std::fs::write(&hwid, format!("{{\"by-hand\": {{\"name\": \"Cheat\", \"hardware\": [\"{}\"]}}}}", hardware::hex(&machine("TEST-MACHINE-2")[1].digest))).unwrap();
    let events = net.pump(1_200);
    assert_eq!(ends(&events[troll]), [Disconnect::Closed(leave::LOST_CONNECTION)]);
    assert_eq!(net.server.players(), 1);
    assert_eq!(ends(&net.pump(11_000)[cheat]), [Disconnect::TimedOut]);
    for path in [&shadow, &hwid] {
        std::fs::remove_file(path).unwrap();
    }
}
