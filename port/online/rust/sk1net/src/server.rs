//! The dedicated server (`sk1-server`): sign-in, matchmaking and every game, in the role of EA's
//! reset servers ("RB"), the dedicated host every Skate 1 online game ran on. A game's server owns
//! its room: the attributes and their lock time, the load sequences, the resets into lobby skate and
//! the challenge, the results; it relays the players' recipes, native broadcasts, replay frames and
//! (PC) chat lines, and simulates nothing.
//!
//! [`ServerCore`] is the logic over datagrams; [`run`] puts it on a socket.

use crate::crypto::{Build, Handshake, KEY_BYTES, PROOF_BYTES, Session};
use crate::frames::{AckState, FrameReceiver, encode_for};
use crate::hardware::{self, HardwareId};
use crate::moderation::{self, BanList, HardwareBanned, HardwareBans, PanelKey};
use crate::panel;
use crate::protocol::{
    Attributes, ClientMessage, GameInfo, GameResult, IDLE_INACTIVITY, INACTIVITY, LobbyInfo, MAX_GAMES, MAX_PLAYERS, MAX_RECIPE, PlayNow, PlayerInfo,
    PlayerStats, RECIPE_CHUNK, ServerMessage, attribute, challenge, challenge_option, join, leave, lobby_join, lobby_phase, play_now, refuse, request,
    reset, search, valid_chat, valid_nickname,
};
use crate::transport::{self, Endpoint, PROTOCOL_VERSION, kind, read_header};
use crate::words::WordList;
use std::collections::{BTreeMap, BTreeSet, HashMap, VecDeque};
use std::io::Write as _;
use std::net::{IpAddr, SocketAddr, UdpSocket};
use std::path::{Path, PathBuf};
use std::sync::Arc;
use std::time::{Duration, Instant, SystemTime, UNIX_EPOCH};

/// The port the server listens on unless told otherwise: one the Skate 2 port's server does not use, so that both run on
/// one machine.
pub const DEFAULT_PORT: u16 = 30_181;
/// Connections one server accepts.
pub const MAX_CONNECTIONS: usize = 512;
/// The most connections one IP address holds: players behind one router share it.
const MAX_CONNECTIONS_PER_IP: usize = 8;
/// How long an accepted connection may go without signing in: the game sends its hello the
/// moment it is accepted.
const SIGN_IN_TIMEOUT: Duration = Duration::from_secs(10);
/// How long a game a search made waits for the player it was made for.
const RESERVATION: Duration = Duration::from_secs(60);

/// `Message_GameTimersData`, seconds: how long a public room stays open once a second skater is in
/// it before it locks, how long it stays locked before the challenge starts, the longest a
/// challenge runs, the hurry warning before that end, and how long the results show.
const OPEN_TIME: u32 = 60;
const LOCKED_TIME: u32 = 10;
const MAX_GAME_TIME: u32 = 600;
const HURRY_TIME: u32 = 30;
const RESULTS_DISPLAY_TIME: u32 = 10;
/// How long past `MAX_GAME_TIME` the server waits for a participant's `GameComplete`.
const COMPLETE_GRACE: Duration = Duration::from_secs(30);
/// How long the other participants may take to complete once one has (the Skate 2 port's `RESULTS_TIMEOUT`). Every
/// console's game ends the challenge within moments of the others, so a participant whose game has not after this is
/// stuck, and the others go on to the results without it; its own game then ends the challenge at
/// `GameAllPlayersComplete` (`StateOnlineGame::ChallengeSkate` takes it as the challenge's end).
const COMPLETE_WAIT: Duration = Duration::from_secs(60);
/// PC: how long after the host ends a Spot Battle (`EndChallenge`) the server waits for the participants'
/// `GameComplete`. Each game ends the battle at its script stream's next tick, or at its first turn when the host ends
/// it before that, and completes at once; a game that has not by then is stuck, and the others go on without it.
const END_WAIT: Duration = Duration::from_secs(30);
/// PC: the longest a Spot Battle under Infinite Rounds runs (`MAX_GAME_TIME` would end a battle that has no last round;
/// its host ends it).
const ENDLESS_GAME_TIME: Duration = Duration::from_secs(6 * 60 * 60);
/// How long the server waits for the participants' `GameResults` after `GameAllPlayersComplete`.
const RESULTS_TIMEOUT: Duration = Duration::from_secs(30);
/// How long after `GameExitPostChallenge` the server waits for the host's next attributes
/// (`SelectNextChallenge`) before it keeps the game's own.
const NEXT_CHALLENGE_GRACE: Duration = Duration::from_secs(10);
/// How long the members of a game may take to load before the reset goes out without them.
const LOAD_TIMEOUT: Duration = Duration::from_secs(90);
/// `Message_GameChange`'s announcement before the change.
const CHANGE_DELAY: u64 = 3;

/// The replay-frame runs a connection may send: the game sends one every two or three ticks, more
/// after a stall; beyond that they are dropped unrelayed, as lost ones are.
const FRAME_RATE: Rate = Rate { per_second: 90.0, burst: 60.0 };
/// The reliable messages a connection may send. A connection sending more is not running the game
/// and is dropped (`leave::KICKED_FOR_FLOOD`).
const MESSAGE_RATE: Rate = Rate { per_second: 240.0, burst: 600.0 };
/// How often a connection may matchmake or ask for a listing.
const PLAY_NOW_RATE: Rate = Rate { per_second: 2.0, burst: 8.0 };
/// How often a connection may ask for the lobby browser's list; one asked for sooner goes unanswered, and the browser
/// asks again.
const LOBBY_LIST_RATE: Rate = Rate { per_second: 1.0, burst: 5.0 };
/// How often a player may change its name (PC): the game asks when the player has typed one; past this the name stays.
const RENAME_RATE: Rate = Rate { per_second: 1.0, burst: 5.0 };
/// The names of a sign-in the moderation panel's HWID Ban knows it by, the latest: a page may still show an earlier one.
const KEPT_NAMES: usize = 64;
/// The sign-ins the server remembers for the moderation panel's HWID Ban (PC): at most this many, none older than
/// [`RECENT_TIME`].
const RECENT_SIGN_INS: usize = 1024;
const RECENT_TIME: Duration = Duration::from_secs(24 * 60 * 60);
/// How often the server looks at the ban lists' files.
const BAN_CHECK: Duration = Duration::from_secs(1);
/// The chat flood limit (PC): the lines a member's chat may relay in any `CHAT_WINDOW`; more are dropped.
const CHAT_LINES: usize = 5;
const CHAT_WINDOW: Duration = Duration::from_secs(10);

/// Ids: the system's random source, so no player can work out another's id from its own; a
/// xorshift generator stands in without one.
#[derive(Clone, Debug)]
struct Random(u64);

impl Random {
    fn next(&mut self) -> u64 {
        if let Ok(value) = getrandom::u64() {
            return value;
        }
        self.0 ^= self.0 << 13;
        self.0 ^= self.0 >> 7;
        self.0 ^= self.0 << 17;
        self.0
    }
}

/// A sending rate: tokens a second, and the most kept.
#[derive(Clone, Copy, Debug)]
struct Rate {
    per_second: f32,
    burst: f32,
}

/// A token bucket of a [`Rate`].
#[derive(Debug)]
struct Bucket {
    tokens: f32,
    at: Instant,
}

impl Bucket {
    fn full(rate: Rate, now: Instant) -> Self {
        Self { tokens: rate.burst, at: now }
    }

    /// Takes a token, refilled at the rate since the last take; `false` when none is left.
    fn take(&mut self, rate: Rate, now: Instant) -> bool {
        let elapsed = now.saturating_duration_since(self.at).as_secs_f32();
        self.tokens = elapsed.mul_add(rate.per_second, self.tokens).min(rate.burst);
        self.at = now;
        if self.tokens < 1.0 {
            return false;
        }
        self.tokens -= 1.0;
        true
    }
}

/// The next id of a counter that wraps, passing over 0 and the ids still in use.
fn next_id(counter: &mut u32, in_use: impl Fn(u32) -> bool) -> u32 {
    let mut id = *counter;
    while id == 0 || in_use(id) {
        id = id.wrapping_add(1);
    }
    *counter = id.wrapping_add(1);
    id
}

/// The server's clock in seconds since 1970, which the rooms' times are on.
fn server_seconds() -> u64 {
    SystemTime::now().duration_since(UNIX_EPOCH).map_or(0, |time| time.as_secs())
}

#[derive(Debug)]
struct User {
    id: u64,
    name: String,
    game: Option<u32>,
    /// The recipe the player uploaded (`StoreRecipe`), which the server serves to the players of
    /// its games.
    recipe: Option<Arc<Vec<u8>>>,
    /// PC: the names it has had since it signed in, the current one last (at most [`KEPT_NAMES`]).
    names: Vec<String>,
    /// PC: the hardware IDs its game signed in with (`crate::hardware`).
    hardware: Vec<HardwareId>,
}

/// PC: a sign-in the server remembers, so that a player who has gone can still be HWID-banned from the moderation panel.
#[derive(Debug)]
struct SignIn {
    connection: u32,
    names: Vec<String>,
    address: IpAddr,
    hardware: Vec<HardwareId>,
    at: Instant,
}

#[derive(Debug)]
struct Connection {
    addr: SocketAddr,
    nonce: u64,
    /// The accept datagram, sent again for a repeated connect.
    accept: Vec<u8>,
    opened: Instant,
    endpoint: Endpoint,
    user: Option<User>,
    frames: Bucket,
    messages: Bucket,
    play_now: Bucket,
    lobby_list: Bucket,
    renames: Bucket,
}

#[derive(Debug)]
struct Member {
    connection: u32,
    user_id: u64,
    name: String,
    slot: u8,
    frames: FrameReceiver,
    /// What this member holds of each other member's frames, by their user id.
    holds: HashMap<u64, AckState>,
    /// When the member last sent a replay frame or said it had none to send.
    alive: Instant,
    /// Its world is loaded (`GameLoadDone`) since it joined or the attributes last changed.
    loaded: bool,
    /// The last load sequence it answered (`GameLoadRequest`).
    load_number: u32,
    /// A run of its frames failed to decode and was logged; later ones are only dropped.
    bad_frames_logged: bool,
    /// PC: the server holds a replay frame of its (its skater is in the game's world): its chat lines are relayed.
    in_world: bool,
    /// PC: when its chat lines in the flood limit's window were relayed.
    chat_sent: VecDeque<Instant>,
}

#[derive(Debug)]
enum Phase {
    /// Lobby skate; `settle` while the members load what changed (a join, new attributes), after
    /// which every member gets a `GameReset` of lobby skate. `start_at` is when the challenge of a
    /// public room starts (lock time plus the locked interval).
    Lobby { settle: Option<Instant>, start_at: Option<u64> },
    /// `ended`: the host ended the Spot Battle (PC, `EndChallenge`).
    Challenge { participants: Vec<u64>, complete: BTreeSet<u64>, deadline: Instant, ended: bool },
    Results { participants: Vec<u64>, results: BTreeMap<u64, GameResult>, deadline: Instant },
    /// The results show; `participants` are the challenge's (their games still run its graph).
    Display { until: Instant, participants: Vec<u64> },
    /// After `GameExitPostChallenge`: the host picks the next challenge (`GameResetAttributes`).
    NextChallenge { until: Instant, participants: Vec<u64> },
}

/// What a game does next ([`ServerCore::advance`]).
enum Step {
    Wait,
    ResetLobby,
    StartChallenge,
    /// The participants, and those whose `GameComplete` never came.
    AllComplete(Vec<u64>, Vec<u64>),
    FinalResults(Vec<u64>, BTreeMap<u64, GameResult>),
    ExitPostChallenge(Vec<u64>),
    NextChallenge,
}

#[derive(Debug)]
struct Game {
    id: u32,
    attributes: Attributes,
    /// When the room locks (server seconds), 0 while it does not.
    lock_time: u64,
    members: Vec<Member>,
    /// The player a search made the game for, until it joins or the reservation ends.
    reserved: Option<(u64, Instant)>,
    load_number: u32,
    phase: Phase,
    /// A change of challenge the host asked for: type, key and when it happens.
    change: Option<(u32, u64, u64)>,
    kicked: BTreeSet<IpAddr>,
    /// PC: anyone may find and join the room, which its players' games still run as a private one (the host picks
    /// the challenge and starts it; no lock, no rotation). A room made public, or opened to the public, is one.
    open: bool,
    /// PC: the host's Challenge Options: a Spot Battle without a last round (`challenge_option::INFINITE_ROUNDS`). It
    /// stays the room's while the host picks other challenges; it counts for a Spot Battle alone.
    infinite_rounds: bool,
}

impl Game {
    fn member(&self, user_id: u64) -> Option<&Member> {
        self.members.iter().find(|member| member.user_id == user_id)
    }

    fn member_mut(&mut self, user_id: u64) -> Option<&mut Member> {
        self.members.iter_mut().find(|member| member.user_id == user_id)
    }

    /// The game host peer (`Net::GetGameHostPeerID`): its first participant in join order.
    fn host(&self) -> Option<u64> {
        self.members.first().map(|member| member.user_id)
    }

    fn max_players(&self) -> usize {
        self.attributes[attribute::MAX_PLAYERS].parse::<usize>().ok().filter(|&max| (1..=MAX_PLAYERS).contains(&max)).unwrap_or(MAX_PLAYERS)
    }

    fn full(&self) -> bool {
        self.members.len() >= self.max_players()
    }

    fn private(&self) -> bool {
        attribute_bool(&self.attributes[attribute::IS_PRIVATE])
    }

    /// Searches, listings and joins see the room as public: a public room, or an open private one.
    fn listed(&self) -> bool {
        !self.private() || self.open
    }

    /// The room's attributes as searches and listings see them: an open room is public there.
    fn listed_attributes(&self) -> Attributes {
        let mut attributes = self.attributes.clone();
        if self.listed() {
            attributes[attribute::IS_PRIVATE] = "false".to_owned();
        }
        attributes
    }

    fn free_skate(&self) -> bool {
        self.attributes[attribute::CHALLENGE_TYPE] == challenge::ONLINE_FREE_SKATE
    }

    /// PC: the room's challenge is a Spot Battle.
    fn spot_battle(&self) -> bool {
        self.attributes[attribute::CHALLENGE_TYPE] == challenge::OWN_THE_SPOT
    }

    /// Whether the room takes a player now: in lobby skate, with room, no reservation for another.
    fn joinable(&self, user_id: u64) -> bool {
        matches!(self.phase, Phase::Lobby { .. }) && !self.full() && self.reserved.is_none_or(|(reserved, _)| reserved == user_id)
    }

    /// The lobby browser shows the game to a player at `address`: a public one with players in it, whose host has not
    /// removed that player.
    fn browsable(&self, address: IpAddr) -> bool {
        !self.members.is_empty() && self.listed() && !self.kicked.contains(&address)
    }

    /// The game as the lobby browser lists it: its players in slot order.
    fn lobby(&self) -> LobbyInfo {
        let mut players: Vec<&Member> = self.members.iter().collect();
        players.sort_by_key(|member| member.slot);
        LobbyInfo {
            game: self.id,
            challenge_type: self.attributes[attribute::CHALLENGE_TYPE].clone(),
            challenge_key: self.attributes[attribute::CHALLENGE_KEY].clone(),
            max_players: u8::try_from(self.max_players()).unwrap_or(u8::MAX),
            phase: match self.phase {
                _ if self.free_skate() => lobby_phase::NONE,
                Phase::Lobby { .. } => lobby_phase::PRE_GAME,
                _ => lobby_phase::IN_GAME,
            },
            players: players.into_iter().map(|member| member.name.clone()).collect(),
        }
    }

    fn free_slot(&self) -> Option<u8> {
        (0..MAX_PLAYERS).filter_map(|slot| u8::try_from(slot).ok()).find(|slot| self.members.iter().all(|member| member.slot != *slot))
    }

    fn players(&self) -> Vec<PlayerInfo> {
        self.members.iter().map(|member| PlayerInfo { user_id: member.user_id, name: member.name.clone(), participant: true, slot: member.slot }).collect()
    }

    /// `Message_GameReset`'s player table: the members in join order from index 0.
    fn reset_players(&self) -> [u64; MAX_PLAYERS] {
        let mut players = [0; MAX_PLAYERS];
        for (player, member) in players.iter_mut().zip(&self.members) {
            *player = member.user_id;
        }
        players
    }

    fn info(&self) -> GameInfo {
        GameInfo {
            game: self.id,
            attributes: self.listed_attributes(),
            participants: u8::try_from(self.members.len()).unwrap_or(u8::MAX),
            observers: 0,
            max_participants: u8::try_from(self.max_players()).unwrap_or(u8::MAX),
        }
    }

    fn inactivity(&self, user_id: u64) -> (Duration, u8) {
        match &self.phase {
            Phase::Challenge { participants, .. } if participants.contains(&user_id) => (INACTIVITY, leave::KICKED_FOR_INACTIVITY),
            _ => (IDLE_INACTIVITY, leave::KICKED_FOR_IDLE),
        }
    }
}

/// `GetAttributeValueBool`: false for "0" and "false" in any case, true for any other text.
fn attribute_bool(value: &str) -> bool {
    !(value == "0" || value.eq_ignore_ascii_case("false"))
}

/// How well a search's string and integer preferences take a game's attributes: `None` when one
/// of them does not take it at all (its fit below 0, or its label unknown).
fn preference_score(play: &PlayNow, attributes: &Attributes) -> Option<f32> {
    let mut score = 0.0_f32;
    for preference in &play.preferences {
        let value = &attributes[usize::from(preference.attribute)];
        let fit = preference.fits.iter().find(|(label, _)| label == value).map(|&(_, fit)| fit)?;
        if fit < 0.0 {
            return None;
        }
        #[expect(clippy::cast_precision_loss, reason = "weights are small")]
        let weight = preference.weight as f32;
        score += weight * fit;
    }
    Some(score)
}

/// A line for the server's console.
pub type Log = Box<dyn FnMut(&str) + Send>;

/// The server's logic over datagrams.
pub struct ServerCore {
    build: Build,
    connections: HashMap<u32, Connection>,
    by_addr: HashMap<SocketAddr, u32>,
    games: BTreeMap<u32, Game>,
    next_connection: u32,
    next_game: u32,
    random: Random,
    outgoing: Vec<(SocketAddr, Vec<u8>)>,
    log: Log,
    /// The words no nickname may hold (`badwords.txt`).
    words: WordList,
    /// PC: the chat-shadowbanned addresses (`sk1-chat-shadowbans.json`): a member's chat line from one comes back to it
    /// alone.
    chat_shadowbans: BanList,
    /// PC: the matchmaking-shadowbanned addresses (`sk1-matchmaking-shadowbans.json`): a player from one plays alone.
    matchmaking_shadowbans: BanList,
    /// PC: the banned addresses (`sk1-ip-bans.json`): the server reads no datagram from one.
    ip_bans: BanList,
    /// PC: the hardware-banned machines (`sk1-hwid-bans.json`): no game signs in from one, and one signed in is closed.
    hardware_bans: HardwareBans,
    /// PC: the sign-ins of the last day, the oldest first.
    recent: VecDeque<SignIn>,
    /// When the ban lists' files were last looked at.
    bans_checked: Option<Instant>,
    /// The server's clock in seconds, as the last update read it.
    clock: u64,
}

impl ServerCore {
    /// A server of `build`, which only clients of the same build connect to.
    #[must_use]
    pub fn new(seed: u64, build: Build, log: Log) -> Self {
        Self {
            build,
            connections: HashMap::new(),
            by_addr: HashMap::new(),
            games: BTreeMap::new(),
            next_connection: 1,
            next_game: 1,
            random: Random(seed | 1),
            outgoing: Vec::new(),
            log,
            words: WordList::default(),
            chat_shadowbans: BanList::default(),
            matchmaking_shadowbans: BanList::default(),
            ip_bans: BanList::default(),
            hardware_bans: HardwareBans::default(),
            recent: VecDeque::new(),
            bans_checked: None,
            clock: server_seconds(),
        }
    }

    /// The word list nicknames are checked against.
    pub fn set_words(&mut self, words: WordList) {
        self.words = words;
    }

    /// PC: the chat-shadowbanned, the matchmaking-shadowbanned and the banned addresses.
    pub fn set_bans(&mut self, chat_shadowbans: BanList, matchmaking_shadowbans: BanList, ip_bans: BanList) {
        self.chat_shadowbans = chat_shadowbans;
        self.matchmaking_shadowbans = matchmaking_shadowbans;
        self.ip_bans = ip_bans;
        self.bans_checked = None;
    }

    /// PC: the hardware-banned machines.
    pub fn set_hardware_bans(&mut self, hardware_bans: HardwareBans) {
        self.hardware_bans = hardware_bans;
        self.bans_checked = None;
    }

    /// Sets the server's clock (tests run it by hand).
    pub fn set_clock(&mut self, seconds: u64) {
        self.clock = seconds;
    }

    /// Connections signed in.
    #[must_use]
    pub fn players(&self) -> usize {
        self.connections.values().filter(|connection| connection.user.is_some()).count()
    }

    #[must_use]
    pub fn games(&self) -> usize {
        self.games.len()
    }

    /// The datagrams due to be sent, with their destinations.
    pub fn take_outgoing(&mut self) -> Vec<(SocketAddr, Vec<u8>)> {
        std::mem::take(&mut self.outgoing)
    }

    /// A datagram from `addr`. One from a banned address is not even read: the server never answers it.
    pub fn receive(&mut self, addr: SocketAddr, datagram: &[u8], now: Instant) {
        if self.ip_bans.contains(addr.ip()) {
            return;
        }
        let Some((header, mut reader)) = read_header(datagram) else { return };
        if header.version != PROTOCOL_VERSION {
            if header.kind == kind::CONNECT
                && let Ok(nonce) = reader.u64()
            {
                self.outgoing.push((addr, transport::reject_datagram(nonce, refuse::VERSION)));
            }
            return;
        }
        match header.kind {
            kind::CONNECT => {
                let (Ok(nonce), Ok(key)) = (reader.u64(), transport::read_key(&mut reader)) else { return };
                let Ok(proof) = reader.raw(PROOF_BYTES) else { return };
                self.connect(addr, nonce, &key, proof, now);
            }
            kind::DATA => {
                let Ok(id) = reader.u32() else { return };
                let Some(connection) = self.connections.get_mut(&id).filter(|connection| connection.addr == addr) else { return };
                match connection.endpoint.receive_datagram(datagram, now) {
                    Ok(true) => self.drain(id, now),
                    Ok(false) => {}
                    Err(_) => self.drop_connection(id, leave::LOST_CONNECTION, now),
                }
            }
            kind::DISCONNECT => {
                let Ok(id) = reader.u32() else { return };
                let quit = self
                    .connections
                    .get_mut(&id)
                    .filter(|connection| connection.addr == addr)
                    .is_some_and(|connection| connection.endpoint.open_disconnect(datagram).is_some());
                if quit {
                    self.drop_connection(id, leave::QUIT, now);
                }
            }
            _ => {}
        }
    }

    fn connect(&mut self, addr: SocketAddr, nonce: u64, key: &[u8; KEY_BYTES], proof: &[u8], now: Instant) {
        // A client of another build cannot prove itself: it has to update.
        if !self.build.verify_connect(nonce, key, proof) {
            self.outgoing.push((addr, transport::reject_datagram(nonce, refuse::BUILD)));
            return;
        }
        if let Some(&id) = self.by_addr.get(&addr) {
            let connection = &self.connections[&id];
            if connection.nonce == nonce {
                self.outgoing.push((addr, connection.accept.clone()));
                return;
            }
            // The same address reconnecting: the old connection is gone.
            self.drop_connection(id, leave::LOST_CONNECTION, now);
        }
        if self.connections.len() >= MAX_CONNECTIONS
            || self.connections.values().filter(|connection| connection.addr.ip() == addr.ip()).count() >= MAX_CONNECTIONS_PER_IP
        {
            self.outgoing.push((addr, transport::reject_datagram(nonce, refuse::FULL)));
            return;
        }
        let Some(handshake) = Handshake::new() else {
            (self.log)("no system random source: a connection refused");
            self.outgoing.push((addr, transport::reject_datagram(nonce, refuse::FULL)));
            return;
        };
        let id = next_id(&mut self.next_connection, |id| self.connections.contains_key(&id));
        let Some(session) = Session::server(self.build, &handshake, key, nonce, id) else { return };
        let server_key = handshake.public();
        let accept = transport::accept_datagram(nonce, id, &server_key, &self.build.accept_proof(nonce, id, key, &server_key));
        self.connections.insert(
            id,
            Connection {
                addr,
                nonce,
                accept: accept.clone(),
                opened: now,
                endpoint: Endpoint::new(id, session, now),
                user: None,
                frames: Bucket::full(FRAME_RATE, now),
                messages: Bucket::full(MESSAGE_RATE, now),
                play_now: Bucket::full(PLAY_NOW_RATE, now),
                lobby_list: Bucket::full(LOBBY_LIST_RATE, now),
                renames: Bucket::full(RENAME_RATE, now),
            },
        );
        self.by_addr.insert(addr, id);
        self.outgoing.push((addr, accept));
        (self.log)(&format!("connection {id} from {addr}"));
    }

    fn drain(&mut self, id: u32, now: Instant) {
        loop {
            let Some(connection) = self.connections.get_mut(&id) else { return };
            let (bytes, reliable) = if let Some(bytes) = connection.endpoint.take_reliable() {
                (bytes, true)
            } else if let Some(bytes) = connection.endpoint.take_unreliable() {
                (bytes, false)
            } else {
                return;
            };
            match ClientMessage::decode(&bytes) {
                Ok(message) => self.handle(id, message, reliable, now),
                // The game sends nothing it cannot decode, reliable or not.
                Err(error) => {
                    (self.log)(&format!("connection {id} sent a message that does not decode ({error}): dropped"));
                    self.drop_connection(id, leave::LOST_CONNECTION, now);
                    return;
                }
            }
        }
    }

    fn send(&mut self, id: u32, message: &ServerMessage) {
        if let Some(connection) = self.connections.get_mut(&id) {
            connection.endpoint.send_reliable(&message.encode());
        }
    }

    fn send_unreliable(&mut self, id: u32, message: &ServerMessage) {
        if let Some(connection) = self.connections.get_mut(&id) {
            let bytes = message.encode();
            // A frame coded whole for a player without a baseline may not fit a datagram.
            if bytes.len() > transport::MAX_UNRELIABLE {
                connection.endpoint.send_reliable(&bytes);
            } else {
                connection.endpoint.send_unreliable(bytes);
            }
        }
    }

    /// Sends a message to every member of a game but `except`.
    fn broadcast(&mut self, game: u32, message: &ServerMessage, except: Option<u64>) {
        let Some(targets) = self.games.get(&game).map(|game| {
            game.members.iter().filter(|member| Some(member.user_id) != except).map(|member| member.connection).collect::<Vec<_>>()
        }) else {
            return;
        };
        let bytes = message.encode();
        for target in targets {
            if let Some(connection) = self.connections.get_mut(&target) {
                connection.endpoint.send_reliable(&bytes);
            }
        }
    }

    /// A participant's piece of the running challenge's script stream, for the challenge's other participants (a
    /// lobby member outside the challenge runs no script), until the next challenge is picked: the graphs run their
    /// last states (the results' and the display's ends) after the final results.
    fn relay_script(&mut self, game: u32, from: u64, data: Vec<u8>) {
        let Some(targets) = self.games.get(&game).and_then(|game| match &game.phase {
            Phase::Challenge { participants, .. }
            | Phase::Results { participants, .. }
            | Phase::Display { participants, .. }
            | Phase::NextChallenge { participants, .. }
                if participants.contains(&from) =>
            {
                Some(
                    game.members
                        .iter()
                        .filter(|member| member.user_id != from && participants.contains(&member.user_id))
                        .map(|member| member.connection)
                        .collect::<Vec<_>>(),
                )
            }
            _ => None,
        }) else {
            return;
        };
        let bytes = ServerMessage::Scripted { from, data }.encode();
        for target in targets {
            if let Some(connection) = self.connections.get_mut(&target) {
                connection.endpoint.send_reliable(&bytes);
            }
        }
    }

    fn user(&self, id: u32) -> Option<&User> {
        self.connections.get(&id)?.user.as_ref()
    }

    fn user_mut(&mut self, id: u32) -> Option<&mut User> {
        self.connections.get_mut(&id)?.user.as_mut()
    }

    /// Where a connection comes from, as kicks and bans hold it.
    fn address(&self, id: u32) -> Option<IpAddr> {
        self.connections.get(&id).map(|connection| moderation::address(connection.addr.ip()))
    }

    fn game_of(&self, id: u32) -> Option<u32> {
        self.user(id)?.game
    }

    fn handle(&mut self, id: u32, message: ClientMessage, reliable: bool, now: Instant) {
        if reliable && self.connections.get_mut(&id).is_some_and(|connection| !connection.messages.take(MESSAGE_RATE, now)) {
            (self.log)(&format!("connection {id} sent reliable messages faster than the game does: dropped"));
            self.drop_connection(id, leave::KICKED_FOR_FLOOD, now);
            return;
        }
        let Some(user_id) = self.user(id).map(|user| user.id) else {
            // The game's first message is its hello, on the reliable channel, and it sends nothing
            // else until it is welcomed.
            if reliable && let ClientMessage::Hello { nickname, hardware, .. } = &message {
                self.hello(id, nickname, hardware, now);
            } else {
                (self.log)(&format!("connection {id} sent something before signing in: dropped"));
                self.drop_connection(id, leave::KICKED_BEFORE_SIGN_IN, now);
            }
            return;
        };
        match message {
            ClientMessage::Hello { .. } | ClientMessage::CancelPlayNow => {}
            ClientMessage::PlayNow(request) if reliable => {
                if self.connections.get_mut(&id).is_some_and(|connection| connection.play_now.take(PLAY_NOW_RATE, now)) {
                    self.play_now(id, user_id, &request, now);
                } else {
                    self.send(id, &ServerMessage::PlayNowResult { result: play_now::NO_MATCH, game: 0 });
                }
            }
            ClientMessage::ListGames { filter, allow_full } if reliable => {
                if self.connections.get_mut(&id).is_some_and(|connection| connection.play_now.take(PLAY_NOW_RATE, now)) {
                    let games = self.list_games(id, user_id, filter.as_ref(), allow_full);
                    self.send(id, &ServerMessage::Games(games));
                }
            }
            ClientMessage::ListLobbies if reliable => {
                if self.connections.get_mut(&id).is_some_and(|connection| connection.lobby_list.take(LOBBY_LIST_RATE, now)) {
                    let lobbies = self.lobbies(id);
                    self.send(id, &ServerMessage::Lobbies(lobbies));
                }
            }
            ClientMessage::JoinLobby { game } if reliable => {
                if self.connections.get_mut(&id).is_some_and(|connection| connection.play_now.take(PLAY_NOW_RATE, now)) {
                    let result = self.join_lobby(id, game);
                    self.send(id, &ServerMessage::LobbyJoin { game, result });
                }
            }
            ClientMessage::JoinGame { game, participant } if reliable => self.join(id, user_id, game, participant, now),
            ClientMessage::LeaveGame => self.leave_game(id, leave::QUIT, now),
            ClientMessage::StoreRecipe(data) if reliable => {
                if data.len() <= MAX_RECIPE {
                    let blob = (self.random.next() >> 33) | 1;
                    if let Some(user) = self.user_mut(id) {
                        user.recipe = Some(Arc::new(data));
                    }
                    self.send(id, &ServerMessage::RecipeStored { blob });
                }
            }
            ClientMessage::Ping { time } if !reliable => {
                let server_time = self.clock;
                self.send_unreliable(id, &ServerMessage::Pong { time, server_time });
            }
            ClientMessage::Frames(run) => {
                self.mark_alive(id, user_id, now);
                if self.connections.get_mut(&id).is_some_and(|connection| connection.frames.take(FRAME_RATE, now)) {
                    self.relay_frames(id, user_id, &run, now);
                }
            }
            ClientMessage::Busy => self.mark_alive(id, user_id, now),
            ClientMessage::Rename { nickname } if reliable => self.rename(id, &nickname, now),
            ClientMessage::FrameAcks(acks) if !reliable => self.frame_acks(id, user_id, &acks),
            message if reliable => {
                let Some(game) = self.game_of(id) else { return };
                self.game_message(id, game, user_id, message, now);
            }
            _ => {}
        }
    }

    fn mark_alive(&mut self, id: u32, user_id: u64, now: Instant) {
        let Some(game_id) = self.game_of(id) else { return };
        if let Some(member) = self.games.get_mut(&game_id).and_then(|game| game.member_mut(user_id)) {
            member.alive = now;
        }
    }

    /// A new name for the player, outside a game: one the game would sign in with (it checks before it sends; any
    /// other drops the connection, as a hello's), not a word of the list, no faster than [`RENAME_RATE`]. Answered with
    /// the name in effect.
    fn rename(&mut self, id: u32, nickname: &str, now: Instant) {
        if !valid_nickname(nickname) {
            (self.log)(&format!("connection {id} asked for a name the game does not send ({} bytes): dropped", nickname.len()));
            self.drop_connection(id, leave::KICKED_FOR_NICKNAME, now);
            return;
        }
        let in_game = self.game_of(id).is_some();
        let allowed = !self.words.holds_word(nickname) && self.connections.get_mut(&id).is_some_and(|connection| connection.renames.take(RENAME_RATE, now));
        let Some(user) = self.user_mut(id) else { return };
        let accepted = !in_game && allowed;
        if accepted {
            nickname.clone_into(&mut user.name);
            user.names.push(nickname.to_owned());
            if user.names.len() > KEPT_NAMES {
                user.names.remove(0);
            }
        }
        let (name, names) = (user.name.clone(), user.names.clone());
        if accepted {
            if let Some(sign_in) = self.recent.iter_mut().rev().find(|sign_in| sign_in.connection == id) {
                sign_in.names = names;
            }
            (self.log)(&format!("connection {id} is now {name}"));
        }
        self.send(id, &ServerMessage::Renamed { nickname: name, accepted });
    }

    fn hello(&mut self, id: u32, nickname: &str, hardware: &[HardwareId], now: Instant) {
        if !valid_nickname(nickname) || self.words.holds_word(nickname) {
            (self.log)(&format!("connection {id} signed in with a nickname the server does not take ({} bytes): dropped", nickname.len()));
            self.drop_connection(id, leave::KICKED_FOR_NICKNAME, now);
            return;
        }
        // Met with the same silence as a banned machine, so a game hears nothing of the check.
        if let Some(flaw) = hardware::flaw(hardware) {
            if let Some(addr) = self.forget(id, now) {
                (self.log)(&format!("connection {id} from {addr} signed in as {nickname} with {flaw}: refused"));
            }
            return;
        }
        if self.refuse_banned_machine(id, nickname, hardware, now) {
            return;
        }
        // The game's user ids are signed 64-bit (`PlasmaUser::GetUserId`) and -1 means none. They stay below
        // 2^31: the game prints them with `%d` in many places, which the Xbox's 64-bit argument registers took,
        // and on x86 the argument after such an id reads its high half (a following `%s` then reads 0, "(null)").
        let user_id = loop {
            let candidate = (self.random.next() >> 33) | 1;
            if self.connections.values().all(|c| c.user.as_ref().is_none_or(|user| user.id != candidate)) {
                break candidate;
            }
        };
        (self.log)(&format!("connection {id} signed in as {nickname} ({user_id}, {} hardware IDs)", hardware.len()));
        let names = vec![nickname.to_owned()];
        if let Some(address) = self.address(id) {
            self.remember(SignIn { connection: id, names: names.clone(), address, hardware: hardware.to_vec(), at: now });
        }
        if let Some(connection) = self.connections.get_mut(&id) {
            connection.user = Some(User { id: user_id, name: nickname.to_owned(), game: None, recipe: None, names, hardware: hardware.to_vec() });
        }
        let time = self.clock;
        self.send(id, &ServerMessage::Welcome { user_id, time });
    }

    /// PC: refuses a sign-in from a hardware-banned machine without a word: the connection is forgotten, so its game
    /// hears nothing after the handshake and fails to sign in as against a server that is down. The hardware IDs it
    /// brought join the ban. Whether it was refused.
    fn refuse_banned_machine(&mut self, id: u32, nickname: &str, hardware: &[HardwareId], now: Instant) -> bool {
        let Some((ban, matched)) = self.hardware_bans.matching(hardware).map(|(ban, matched)| (ban.to_owned(), matched)) else { return false };
        let Some(address) = self.address(id) else { return false };
        let learned = match self.hardware_bans.absorb(&ban, address, hardware) {
            Some((0, _)) | None => String::new(),
            Some((added, Ok(()))) => format!("; {added} more of its hardware IDs join the ban"),
            Some((added, Err(error))) => {
                format!("; {added} more of its hardware IDs join the ban until the server stops ({} could not be written: {error})", moderation::HARDWARE_BANS_FILE)
            }
        };
        let banned_as = self.hardware_bans.iter().find(|(held, _)| *held == ban).map(|(_, held)| held.name.clone()).unwrap_or_default();
        (self.log)(&format!(
            "connection {id} from {address} signed in as {nickname} on a machine hardware-banned as {banned_as} (ban {ban}, by its {}){learned}: refused",
            hardware::kind::name(matched.kind)
        ));
        self.forget(id, now);
        true
    }

    /// Keeps a sign-in for the moderation panel's HWID Ban, letting the oldest go.
    fn remember(&mut self, sign_in: SignIn) {
        while self.recent.len() >= RECENT_SIGN_INS || self.recent.front().is_some_and(|oldest| sign_in.at.saturating_duration_since(oldest.at) >= RECENT_TIME) {
            self.recent.pop_front();
        }
        self.recent.push_back(sign_in);
    }

    /// PC: whether a member of the game plays from a matchmaking-shadowbanned address: searches, listings and joins then
    /// offer the game to no one.
    fn shadowbanned_member(&self, game: &Game) -> bool {
        !self.matchmaking_shadowbans.is_empty()
            && game.members.iter().any(|member| self.address(member.connection).is_some_and(|address| self.matchmaking_shadowbans.contains(address)))
    }

    /// PC: whether a matchmaking shadowban keeps the game from a player at `address`: the player's own, or a member's.
    fn kept_apart(&self, game: &Game, address: IpAddr) -> bool {
        self.matchmaking_shadowbans.contains(address) || self.shadowbanned_member(game)
    }

    /// `StateOnlinePlayNow` with `PlayNowManager`'s options: a search for an existing game takes the
    /// public game in lobby skate with room whose attributes match every filter and that every
    /// preference takes, the best fitting first; a search for a free reset server finds none (the
    /// game then creates its game); a creation makes a game at the search's attributes, held for its
    /// maker until it joins.
    fn play_now(&mut self, id: u32, user_id: u64, play: &PlayNow, now: Instant) {
        let Some(address) = self.connections.get(&id).map(|connection| connection.addr.ip()) else { return };
        match play.kind {
            search::FIND_EXISTING_GAME => {
                let found = self
                    .games
                    .values()
                    .filter(|game| game.joinable(user_id) && !game.members.is_empty() && game.listed() && !game.kicked.contains(&address))
                    .filter(|game| !self.kept_apart(game, address))
                    .map(|game| (game, game.listed_attributes()))
                    .filter(|(_, attributes)| play.filters.iter().all(|(index, value)| attributes[usize::from(*index)] == *value))
                    .filter_map(|(game, attributes)| Some((preference_score(play, &attributes)?, game.members.len(), game.id)))
                    .max_by(|a, b| a.0.total_cmp(&b.0).then(a.1.cmp(&b.1)))
                    .map(|(_, _, game)| game);
                let result = match found {
                    Some(game) => ServerMessage::PlayNowResult { result: play_now::SUCCESS, game },
                    None => ServerMessage::PlayNowResult { result: play_now::NO_MATCH, game: 0 },
                };
                self.send(id, &result);
            }
            search::FIND_SERVER => self.send(id, &ServerMessage::PlayNowResult { result: play_now::NO_SERVER, game: 0 }),
            _ => {
                let mut attributes: Attributes = Default::default();
                attributes[attribute::GAME_MODE] = "0".to_owned();
                attributes[attribute::SKILL_RACE] = "0".to_owned();
                attributes[attribute::SKILL_TRICK] = "0".to_owned();
                attributes[attribute::IS_PRIVATE] = "false".to_owned();
                attributes[attribute::ACCEPT_OBSERVERS] = "true".to_owned();
                attributes[attribute::IS_RANKED] = "false".to_owned();
                attributes[attribute::TOP_RANKED] = "false".to_owned();
                for (index, value) in &play.filters {
                    attributes[usize::from(*index)].clone_from(value);
                }
                for preference in &play.preferences {
                    attributes[usize::from(preference.attribute)].clone_from(&preference.value);
                }
                for (index, value) in &play.numbers {
                    attributes[usize::from(*index)] = value.to_string();
                }
                // Up to six skaters a game, four in S.K.A.T.E. (`StateOnlinePlayNow::BuildFilters`).
                let max = if attributes[attribute::CHALLENGE_TYPE] == challenge::SKATE { 4 } else { MAX_PLAYERS };
                attributes[attribute::MAX_PLAYERS] = max.to_string();
                // PC: a public room is an open private one (its host runs it; anyone may join).
                let open = !attribute_bool(&attributes[attribute::IS_PRIVATE]);
                attributes[attribute::IS_PRIVATE] = "true".to_owned();
                if self.games.len() >= MAX_CONNECTIONS {
                    self.send(id, &ServerMessage::PlayNowResult { result: play_now::NO_SERVER, game: 0 });
                    return;
                }
                let game_id = next_id(&mut self.next_game, |game| self.games.contains_key(&game));
                (self.log)(&format!("game {game_id} made for {user_id}: {} at {}", attributes[attribute::CHALLENGE_TYPE], attributes[attribute::CHALLENGE_KEY]));
                self.games.insert(
                    game_id,
                    Game {
                        id: game_id,
                        attributes,
                        lock_time: 0,
                        members: Vec::new(),
                        reserved: Some((user_id, now)),
                        load_number: 0,
                        phase: Phase::Lobby { settle: None, start_at: None },
                        change: None,
                        kicked: BTreeSet::new(),
                        open,
                        infinite_rounds: false,
                    },
                );
                self.send(id, &ServerMessage::PlayNowResult { result: play_now::SUCCESS, game: game_id });
            }
        }
    }

    /// `IE_EnumGames`: the public games (or every game, with `allow_full`, the full ones too) whose
    /// attribute holds the filter's value.
    fn list_games(&self, id: u32, user_id: u64, filter: Option<&(u8, String)>, allow_full: bool) -> Vec<GameInfo> {
        let Some(address) = self.address(id) else { return Vec::new() };
        self.games
            .values()
            .filter(|game| !self.kept_apart(game, address))
            .filter(|game| !game.members.is_empty() && game.listed() && (allow_full || game.joinable(user_id)))
            .filter(|game| filter.is_none_or(|(index, value)| game.listed_attributes()[usize::from(*index)] == *value))
            .take(MAX_GAMES)
            .map(Game::info)
            .collect()
    }

    /// PC: the lobby browser's list: the public games the player may be in, the full ones last, those with more players
    /// first, the older of two alike first.
    fn lobbies(&self, id: u32) -> Vec<LobbyInfo> {
        let Some(address) = self.connections.get(&id).map(|connection| connection.addr.ip()) else { return Vec::new() };
        let mut games: Vec<&Game> = self.games.values().filter(|game| game.browsable(address) && !self.kept_apart(game, address)).collect();
        games.sort_by_key(|game| (game.full(), std::cmp::Reverse(game.members.len()), game.id));
        games.into_iter().take(MAX_GAMES).map(Game::lobby).collect()
    }

    /// PC: whether a game of the lobby browser's list takes the player now ([`lobby_join`]). It holds no place for it:
    /// the player's join (`JoinGame`) follows at once.
    fn join_lobby(&self, id: u32, game_id: u32) -> u8 {
        let Some(address) = self.connections.get(&id).map(|connection| connection.addr.ip()) else { return lobby_join::GONE };
        match self.games.get(&game_id) {
            Some(game) if !game.browsable(address) || self.kept_apart(game, address) => lobby_join::GONE,
            Some(game) if game.full() => lobby_join::FULL,
            Some(game) if !matches!(game.phase, Phase::Lobby { .. }) => lobby_join::PLAYING,
            Some(_) => lobby_join::READY,
            None => lobby_join::GONE,
        }
    }

    /// `IE_JoinGame`: the player joins as a skater (watching is not offered: a watcher's join
    /// finds no game). The joiner gets the game, the room's timers and attributes; every member a
    /// new load sequence, and once all of them loaded it, a reset into lobby skate.
    fn join(&mut self, id: u32, user_id: u64, game_id: u32, participant: bool, now: Instant) {
        let Some((name, address, current)) = self.connections.get(&id).and_then(|c| Some((c.user.as_ref()?.name.clone(), c.addr.ip(), c.user.as_ref()?.game))) else { return };
        if current.is_some() {
            self.leave_game(id, leave::QUIT, now);
        }
        let failure = match self.games.get(&game_id) {
            None => Some(join::NO_GAME),
            Some(_) if !participant => Some(join::NO_GAME),
            Some(game) if game.kicked.contains(&address) => Some(join::NO_GAME),
            // PC: neither a matchmaking-shadowbanned player nor anyone while one is in it.
            Some(game) if !game.members.is_empty() && self.kept_apart(game, address) => Some(join::NO_GAME),
            Some(game) if !game.listed() && !game.members.is_empty() => Some(join::PRIVATE),
            Some(game) if !game.full() && !matches!(game.phase, Phase::Lobby { .. }) => Some(join::PLAYING),
            Some(game) if !game.joinable(user_id) => Some(join::FULL),
            Some(_) => None,
        };
        if let Some(reason) = failure {
            self.send(id, &ServerMessage::GameJoinFailed { reason });
            return;
        }
        let clock = self.clock;
        let Some(game) = self.games.get_mut(&game_id) else { return };
        let Some(slot) = game.free_slot() else {
            self.send(id, &ServerMessage::GameJoinFailed { reason: join::FULL });
            return;
        };
        game.reserved = None;
        game.members.push(Member {
            connection: id,
            user_id,
            name: name.clone(),
            slot,
            frames: FrameReceiver::default(),
            holds: HashMap::new(),
            alive: now,
            loaded: false,
            load_number: 0,
            bad_frames_logged: false,
            in_world: false,
            chat_sent: VecDeque::new(),
        });
        game.load_number = game.load_number.wrapping_add(1);
        let number = game.load_number;
        if let Phase::Lobby { settle, .. } = &mut game.phase {
            *settle = Some(now + LOAD_TIMEOUT);
        }
        Self::update_lock(game, clock);
        let joined = ServerMessage::GameJoined { game: game_id, attributes: game.attributes.clone(), players: game.players() };
        let attributes = ServerMessage::Attributes { attributes: game.attributes.clone(), lock_time: game.lock_time };
        let infinite_rounds = game.infinite_rounds;
        if let Some(user) = self.user_mut(id) {
            user.game = Some(game_id);
        }
        self.send(id, &joined);
        self.send(
            id,
            &ServerMessage::Timers { open: OPEN_TIME, lock: LOCKED_TIME, max_game: MAX_GAME_TIME, hurry: HURRY_TIME, results_display: RESULTS_DISPLAY_TIME },
        );
        self.send(id, &attributes);
        // PC: the room's Challenge Options as they stand (a game that joins knows none: every one starts off).
        if infinite_rounds {
            self.send(id, &ServerMessage::ChallengeOption { option: challenge_option::INFINITE_ROUNDS, value: 1, announce: false });
        }
        self.broadcast(game_id, &ServerMessage::PlayerJoin(PlayerInfo { user_id, name: name.clone(), participant: true, slot }), Some(user_id));
        self.broadcast(game_id, &attributes, Some(user_id));
        self.broadcast(game_id, &ServerMessage::LoadRequest { number }, None);
        (self.log)(&format!("{name} joined game {game_id} in slot {slot}"));
    }

    /// A public challenge room locks `OPEN_TIME` after it has a second skater, and its challenge
    /// starts `LOCKED_TIME` after that; with fewer than two the lock is off again. Online free
    /// skates and private rooms never lock.
    fn update_lock(game: &mut Game, clock: u64) {
        let timed = !game.free_skate() && !game.private();
        let players = game.members.len();
        let Phase::Lobby { start_at, .. } = &mut game.phase else { return };
        if timed && players >= 2 {
            if game.lock_time == 0 {
                game.lock_time = clock + u64::from(OPEN_TIME);
                *start_at = Some(game.lock_time + u64::from(LOCKED_TIME));
            }
        } else {
            game.lock_time = 0;
            *start_at = None;
        }
    }

    fn leave_game(&mut self, id: u32, reason: u8, now: Instant) {
        let Some(user_id) = self.user(id).map(|user| user.id) else { return };
        let Some(game_id) = self.game_of(id) else { return };
        if let Some(user) = self.user_mut(id) {
            user.game = None;
        }
        let clock = self.clock;
        let Some(game) = self.games.get_mut(&game_id) else { return };
        let name = game.member(user_id).map(|member| member.name.clone()).unwrap_or_default();
        game.members.retain(|member| member.user_id != user_id);
        for member in &mut game.members {
            member.holds.remove(&user_id);
        }
        if game.members.is_empty() {
            self.games.remove(&game_id);
            (self.log)(&format!("{name} left game {game_id}, which closed"));
            self.send(id, &ServerMessage::GameLeft { reason });
            return;
        }
        let lock_before = game.lock_time;
        Self::update_lock(game, clock);
        let lock_changed = (game.lock_time != lock_before).then(|| ServerMessage::Attributes { attributes: game.attributes.clone(), lock_time: game.lock_time });
        (self.log)(&format!("{name} left game {game_id} (reason {reason})"));
        self.send(id, &ServerMessage::GameLeft { reason });
        self.broadcast(game_id, &ServerMessage::PlayerLeave { user_id, reason }, None);
        if let Some(message) = lock_changed {
            self.broadcast(game_id, &message, None);
        }
        self.advance(game_id, now);
    }

    fn drop_connection(&mut self, id: u32, reason: u8, now: Instant) {
        self.leave_game(id, reason, now);
        if let Some(mut connection) = self.connections.remove(&id) {
            self.by_addr.remove(&connection.addr);
            if let Some(datagram) = connection.endpoint.disconnect_datagram(reason) {
                self.outgoing.push((connection.addr, datagram));
            }
            (self.log)(&format!("connection {id} closed (reason {reason})"));
        }
    }

    fn game_message(&mut self, id: u32, game_id: u32, user_id: u64, message: ClientMessage, now: Instant) {
        let clock = self.clock;
        let is_host = self.games.get(&game_id).and_then(Game::host) == Some(user_id);
        match message {
            ClientMessage::LoadDone => {
                if let Some(member) = self.games.get_mut(&game_id).and_then(|game| game.member_mut(user_id)) {
                    member.loaded = true;
                }
                self.advance(game_id, now);
            }
            ClientMessage::LoadRequest { number } => {
                if let Some(member) = self.games.get_mut(&game_id).and_then(|game| game.member_mut(user_id)) {
                    member.load_number = number;
                }
                self.advance(game_id, now);
            }
            ClientMessage::RecipeRequest { user_id: owner } => self.serve_recipe(id, game_id, owner),
            ClientMessage::GameRequest { request, value } => self.game_request(game_id, user_id, is_host, request, value, now),
            ClientMessage::RequestChange { challenge_type, challenge_key } if is_host => {
                let Some(game) = self.games.get_mut(&game_id) else { return };
                if !matches!(game.phase, Phase::Lobby { .. }) || game.change.is_some() {
                    return;
                }
                let time = clock + CHANGE_DELAY;
                game.change = Some((challenge_type, challenge_key, time));
                self.broadcast(game_id, &ServerMessage::Change { challenge_type, challenge_key, time, commit: false }, None);
            }
            ClientMessage::ResetAttributes(attributes) if is_host => {
                let Some(game) = self.games.get_mut(&game_id) else { return };
                if matches!(game.phase, Phase::NextChallenge { .. }) {
                    Self::take_attributes(game, attributes);
                    self.next_challenge(game_id, now);
                }
            }
            ClientMessage::Complete => {
                let Some(game) = self.games.get_mut(&game_id) else { return };
                if let Phase::Challenge { participants, complete, deadline, .. } = &mut game.phase
                    && participants.contains(&user_id)
                {
                    complete.insert(user_id);
                    *deadline = (*deadline).min(now + COMPLETE_WAIT);
                }
                self.advance(game_id, now);
            }
            ClientMessage::Results(result) => {
                let Some(game) = self.games.get_mut(&game_id) else { return };
                if let Phase::Results { participants, results, .. } = &mut game.phase
                    && participants.contains(&user_id)
                {
                    results.insert(user_id, result);
                }
                self.advance(game_id, now);
            }
            ClientMessage::Broadcast(data) => self.broadcast(game_id, &ServerMessage::Broadcasted { from: user_id, data }, Some(user_id)),
            ClientMessage::Script(data) => self.relay_script(game_id, user_id, data),
            ClientMessage::Chat(text) => self.chat(game_id, user_id, text, now),
            ClientMessage::ChallengeOption { option, value } => self.challenge_option(id, game_id, is_host, option, value),
            ClientMessage::EndChallenge if is_host => self.end_challenge(game_id, now),
            _ => {}
        }
    }

    /// PC: the host's Challenge Options. Infinite Rounds changes in lobby skate, with a Spot Battle the room's challenge:
    /// every member hears it before the load of any battle it could play (one connection's messages come in order, the
    /// start after it), so every console plays the battle under the same rounds. A request that changes nothing (or
    /// not the host's: a host handed on as it asked) is answered with the value in effect, so the asking game shows what
    /// the room has.
    fn challenge_option(&mut self, id: u32, game_id: u32, is_host: bool, option: u8, value: u8) {
        if option != challenge_option::INFINITE_ROUNDS {
            return;
        }
        let Some(game) = self.games.get_mut(&game_id) else { return };
        let on = value != 0;
        if is_host && matches!(game.phase, Phase::Lobby { .. }) && game.spot_battle() && game.infinite_rounds != on {
            game.infinite_rounds = on;
            (self.log)(&format!("game {game_id}: the host turned infinite rounds {}", if on { "on" } else { "off" }));
            self.broadcast(game_id, &ServerMessage::ChallengeOption { option, value: u8::from(on), announce: true }, None);
        } else {
            let current = u8::from(game.infinite_rounds);
            self.send(id, &ServerMessage::ChallengeOption { option, value: current, announce: false });
        }
    }

    /// PC: the host ends the Spot Battle in play, once (with Infinite Rounds or without). Every member hears it; each
    /// participant's game ends the battle at one point of its script stream and completes. A participant whose game has
    /// not completed `END_WAIT` later is not waited for.
    fn end_challenge(&mut self, game_id: u32, now: Instant) {
        let Some(game) = self.games.get_mut(&game_id) else { return };
        let spot_battle = game.spot_battle();
        let Phase::Challenge { deadline, ended, .. } = &mut game.phase else { return };
        if !spot_battle || *ended {
            return;
        }
        *ended = true;
        *deadline = (*deadline).min(now + END_WAIT);
        (self.log)(&format!("game {game_id}: the host ended the challenge"));
        self.broadcast(game_id, &ServerMessage::ChallengeEnded, None);
    }

    /// PC: a member's chat line, to every member of its game (the sender too). The game is the one the server put the
    /// member in, so no line reaches another game; a line the game's prompt cannot make drops the connection; one sent
    /// before `ChatEnabled`, past the flood limit or holding a word of the server's list is dropped, and a
    /// chat-shadowbanned member's comes back to it alone.
    fn chat(&mut self, game_id: u32, user_id: u64, text: String, now: Instant) {
        let Some(member) = self.games.get_mut(&game_id).and_then(|game| game.member_mut(user_id)) else { return };
        if !valid_chat(&text) {
            let (connection, name) = (member.connection, member.name.clone());
            (self.log)(&format!("{name} sent a chat line the game cannot make ({} bytes): connection {connection} dropped", text.len()));
            self.drop_connection(connection, leave::KICKED_FOR_CHAT, now);
            return;
        }
        if !member.in_world {
            return;
        }
        while member.chat_sent.front().is_some_and(|&sent| now.saturating_duration_since(sent) >= CHAT_WINDOW) {
            member.chat_sent.pop_front();
        }
        if member.chat_sent.len() >= CHAT_LINES {
            return;
        }
        member.chat_sent.push_back(now);
        let (name, connection) = (member.name.clone(), member.connection);
        if self.words.holds_word(&text) {
            (self.log)(&format!("chat in game {game_id} from {name} held back: it holds a listed word"));
            return;
        }
        // A chat-shadowbanned member sees its line go through, as any line does; no one else sees it.
        if self.address(connection).is_some_and(|address| self.chat_shadowbans.contains(address)) {
            (self.log)(&format!("chat in game {game_id} from {name}, chat-shadowbanned, to them alone: {text}"));
            self.send(connection, &ServerMessage::Chat { user_id, text });
            return;
        }
        (self.log)(&format!("chat in game {game_id} from {name}: {text}"));
        self.broadcast(game_id, &ServerMessage::Chat { user_id, text }, None);
    }

    /// The host's attributes for the game: every attribute but the ones the room keeps (version,
    /// privacy, the most players).
    fn take_attributes(game: &mut Game, attributes: Attributes) {
        let kept = [attribute::GAME_VERSION, attribute::IS_PRIVATE, attribute::MAX_PLAYERS];
        for (index, value) in attributes.into_iter().enumerate() {
            if !kept.contains(&index) && !value.is_empty() {
                game.attributes[index] = value;
            }
        }
    }

    /// `Message_GameRecipeHead` and the recipe's chunks (`Message_GameRecipeData`), or a head of
    /// size 0 (the default skater) for a player the server holds no recipe of.
    fn serve_recipe(&mut self, id: u32, game_id: u32, owner: u64) {
        let in_game = self.games.get(&game_id).is_some_and(|game| game.member(owner).is_some());
        let recipe = if in_game {
            self.connections.values().filter_map(|connection| connection.user.as_ref()).find(|user| user.id == owner).and_then(|user| user.recipe.clone())
        } else {
            None
        };
        let data = recipe.as_deref().map_or(&[][..], Vec::as_slice);
        self.send(id, &ServerMessage::RecipeHead { user_id: owner, size: u32::try_from(data.len()).unwrap_or(0) });
        for (chunk, part) in data.chunks(RECIPE_CHUNK).enumerate() {
            self.send(id, &ServerMessage::RecipeData { user_id: owner, chunk: u32::try_from(chunk).unwrap_or(u32::MAX), data: part.to_vec() });
        }
    }

    fn game_request(&mut self, game_id: u32, user_id: u64, is_host: bool, kind: u8, value: u8, now: Instant) {
        match kind {
            request::START_GAME if is_host => {
                let Some(game) = self.games.get_mut(&game_id) else { return };
                if matches!(game.phase, Phase::Lobby { settle: None, .. }) && !game.free_skate() {
                    self.start_challenge(game_id, now);
                }
            }
            request::OPEN_PRIVATE_GAME_TO_PUBLIC if is_host => {
                // PC: the room opens to everyone, and its players' games keep running it as a private one (the
                // original made it public: a lock, then the challenges in rotation).
                let Some(game) = self.games.get_mut(&game_id) else { return };
                if !game.open {
                    game.open = true;
                    (self.log)(&format!("game {game_id} is open to everyone"));
                }
            }
            request::KICK_PLAYER if is_host => {
                // The client names the player to kick by its index in the game's player list (join order).
                let Some(game) = self.games.get_mut(&game_id) else { return };
                let Some(target) = game.members.get(usize::from(value)).filter(|member| member.user_id != user_id).map(|member| member.connection) else { return };
                if let Some(connection) = self.connections.get(&target) {
                    game.kicked.insert(connection.addr.ip());
                }
                // `mValue` 4: the kicked console's "kicked by the game host" notice (`StateSmartPhone::OnMessage`).
                self.send(target, &ServerMessage::GameRequest { request: request::KICK_PLAYER, value: 4 });
                self.leave_game(target, leave::KICKED_BY_HOST, now);
            }
            request::HEARTBEAT | request::EDIT_REPLAY | request::PAUSE => {
                if let Some(member) = self.games.get_mut(&game_id).and_then(|game| game.member_mut(user_id)) {
                    member.alive = now;
                }
            }
            _ => {}
        }
    }

    /// `GameReset(Challenge)` to every member: the challenge starts with them all.
    fn start_challenge(&mut self, game_id: u32, now: Instant) {
        let Some(game) = self.games.get_mut(&game_id) else { return };
        game.lock_time = 0;
        let participants: Vec<u64> = game.members.iter().map(|member| member.user_id).collect();
        let players = game.reset_players();
        // PC: a Spot Battle under Infinite Rounds has no last round: the host ends it, not the room's longest game.
        let endless = game.infinite_rounds && game.spot_battle();
        let run = if endless { ENDLESS_GAME_TIME } else { Duration::from_secs(u64::from(MAX_GAME_TIME)) + COMPLETE_GRACE };
        game.phase = Phase::Challenge { participants, complete: BTreeSet::new(), deadline: now + run, ended: false };
        (self.log)(&format!(
            "game {game_id}: challenge {} starts{}",
            game.attributes[attribute::CHALLENGE_KEY],
            if endless { " (infinite rounds)" } else { "" }
        ));
        self.broadcast(game_id, &ServerMessage::Reset { players, kind: reset::CHALLENGE }, None);
    }

    /// New attributes for the next challenge (after the results, or a change): every member loads
    /// it, then the reset into lobby skate.
    fn next_challenge(&mut self, game_id: u32, now: Instant) {
        let Some(game) = self.games.get_mut(&game_id) else { return };
        for member in &mut game.members {
            member.loaded = false;
        }
        game.lock_time = 0;
        game.phase = Phase::Lobby { settle: Some(now + LOAD_TIMEOUT), start_at: None };
        let message = ServerMessage::Attributes { attributes: game.attributes.clone(), lock_time: 0 };
        self.broadcast(game_id, &message, None);
    }

    /// Moves a game on: its loads, a public room's start, a change of challenge, and the challenge's
    /// completion, results and display, each when every member it waits on is there or its time
    /// is up.
    fn advance(&mut self, game_id: u32, now: Instant) {
        let clock = self.clock;
        let Some(game) = self.games.get_mut(&game_id) else { return };
        if game.members.is_empty() {
            if game.reserved.is_none_or(|(_, at)| now.saturating_duration_since(at) >= RESERVATION) {
                self.games.remove(&game_id);
            }
            return;
        }
        if let Some((challenge_type, challenge_key, time)) = game.change
            && clock >= time
            && matches!(game.phase, Phase::Lobby { .. })
        {
            game.change = None;
            if let Some(name) = challenge_type_name(challenge_type) {
                game.attributes[attribute::CHALLENGE_TYPE] = name.to_owned();
            }
            game.attributes[attribute::CHALLENGE_KEY] = attribute_key(challenge_key);
            self.next_challenge(game_id, now);
            self.broadcast(game_id, &ServerMessage::Change { challenge_type, challenge_key, time: clock, commit: true }, None);
            return;
        }
        let present: Vec<u64> = game.members.iter().map(|member| member.user_id).collect();
        let number = game.load_number;
        let settled = game.members.iter().all(|member| member.loaded && member.load_number == number);
        let players = game.reset_players();
        let step = match &mut game.phase {
            Phase::Lobby { settle, start_at } => match *settle {
                Some(deadline) if settled || now >= deadline => {
                    *settle = None;
                    Step::ResetLobby
                }
                Some(_) => Step::Wait,
                None if start_at.is_some_and(|start| clock >= start) => Step::StartChallenge,
                None => Step::Wait,
            },
            Phase::Challenge { participants, complete, deadline, .. } => {
                participants.retain(|participant| present.contains(participant));
                if participants.iter().all(|participant| complete.contains(participant)) || now >= *deadline {
                    let missing = participants.iter().filter(|participant| !complete.contains(participant)).copied().collect();
                    Step::AllComplete(std::mem::take(participants), missing)
                } else {
                    Step::Wait
                }
            }
            Phase::Results { participants, results, deadline } => {
                participants.retain(|participant| present.contains(participant));
                if participants.iter().all(|participant| results.contains_key(participant)) || now >= *deadline {
                    Step::FinalResults(std::mem::take(participants), std::mem::take(results))
                } else {
                    Step::Wait
                }
            }
            Phase::Display { until, participants } if now >= *until => Step::ExitPostChallenge(std::mem::take(participants)),
            Phase::NextChallenge { until, .. } if now >= *until => Step::NextChallenge,
            Phase::Display { .. } | Phase::NextChallenge { .. } => Step::Wait,
        };
        match step {
            Step::Wait => {}
            Step::ResetLobby => self.broadcast(game_id, &ServerMessage::Reset { players, kind: reset::LOBBY_SKATE }, None),
            Step::StartChallenge => self.start_challenge(game_id, now),
            Step::AllComplete(participants, missing) => {
                if let Some(game) = self.games.get_mut(&game_id) {
                    if !missing.is_empty() {
                        let names: Vec<String> = missing.iter().filter_map(|user_id| game.member(*user_id).map(|member| member.name.clone())).collect();
                        (self.log)(&format!("game {game_id}: the challenge ends without {} completing it", names.join(", ")));
                    }
                    game.phase = Phase::Results { participants, results: BTreeMap::new(), deadline: now + RESULTS_TIMEOUT };
                }
                self.broadcast(game_id, &ServerMessage::AllPlayersComplete, None);
            }
            Step::FinalResults(participants, results) => {
                let rows = final_results(&participants, &results);
                if let Some(game) = self.games.get_mut(&game_id) {
                    game.phase = Phase::Display { until: now + Duration::from_secs(u64::from(RESULTS_DISPLAY_TIME)), participants };
                }
                self.broadcast(game_id, &ServerMessage::FinalResults(rows), None);
            }
            Step::ExitPostChallenge(participants) => {
                if let Some(game) = self.games.get_mut(&game_id) {
                    game.phase = Phase::NextChallenge { until: now + NEXT_CHALLENGE_GRACE, participants };
                }
                self.broadcast(game_id, &ServerMessage::ExitPostChallenge, None);
            }
            // The host left, or picked nothing: the game goes on at its own challenge.
            Step::NextChallenge => self.next_challenge(game_id, now),
        }
    }

    fn relay_frames(&mut self, id: u32, user_id: u64, run: &crate::frames::EncodedRun, now: Instant) {
        let Some(game_id) = self.game_of(id) else { return };
        let Some(game) = self.games.get_mut(&game_id) else { return };
        let Some(source) = game.members.iter().position(|member| member.user_id == user_id) else { return };
        let decoded = match game.members[source].frames.decode(run) {
            Ok(Some(decoded)) => decoded,
            Ok(None) => return,
            Err(error) => {
                let member = &mut game.members[source];
                if !std::mem::replace(&mut member.bad_frames_logged, true) {
                    (self.log)(&format!("{}: bad frames: {error}", member.name));
                }
                return;
            }
        };
        let acked_own = game.members[source].frames.ack();
        let slot = game.members[source].slot;
        // PC: the member's first frame of the game: its skater is in the game's world, and its chat goes out now.
        let entered = !std::mem::replace(&mut game.members[source].in_world, true);
        let mut sends = Vec::new();
        for member in &game.members {
            if member.user_id == user_id {
                continue;
            }
            let acks = member.holds.get(&user_id).copied().unwrap_or_default();
            if let Some(run) = encode_for(&decoded, game.members[source].frames.ring(), &acks) {
                sends.push((member.connection, ServerMessage::RemoteFrames { slot, run }));
            }
        }
        for (target, message) in sends {
            self.send_unreliable(target, &message);
        }
        if entered {
            self.send(id, &ServerMessage::ChatEnabled);
        }
        if let Some((latest, mask)) = acked_own
            && let Some(connection) = self.connections.get_mut(&id)
        {
            connection.endpoint.send_deferred(ServerMessage::FrameAck { latest, mask }.encode(), now);
        }
    }

    fn frame_acks(&mut self, id: u32, user_id: u64, acks: &[(u8, u32, u32)]) {
        let Some(game_id) = self.game_of(id) else { return };
        let Some(game) = self.games.get_mut(&game_id) else { return };
        let sources: Vec<(u64, u32, u32)> = acks
            .iter()
            .filter_map(|&(slot, latest, mask)| {
                let source = game.members.iter().find(|member| member.slot == slot)?;
                source.frames.ring().get(latest).map(|_| (source.user_id, latest, mask))
            })
            .collect();
        let Some(member) = game.member_mut(user_id) else { return };
        for (source, latest, mask) in sources {
            member.holds.entry(source).or_default().update(latest, mask);
        }
    }

    /// Timers and connection upkeep, then every connection's datagrams.
    pub fn update(&mut self, now: Instant) {
        self.clock = self.clock.max(server_seconds());
        if self.bans_checked.is_none_or(|checked| now.saturating_duration_since(checked) >= BAN_CHECK) {
            self.refresh_bans(now);
        }
        let lost: Vec<u32> = self.connections.iter().filter(|(_, c)| c.endpoint.timed_out(now)).map(|(&id, _)| id).collect();
        for id in lost {
            self.drop_connection(id, leave::LOST_CONNECTION, now);
        }
        let unsigned: Vec<u32> =
            self.connections.iter().filter(|(_, c)| c.user.is_none() && now.saturating_duration_since(c.opened) >= SIGN_IN_TIMEOUT).map(|(&id, _)| id).collect();
        for id in unsigned {
            (self.log)(&format!("connection {id} never signed in: dropped"));
            self.drop_connection(id, leave::KICKED_BEFORE_SIGN_IN, now);
        }
        let games: Vec<u32> = self.games.keys().copied().collect();
        for game in games {
            self.advance(game, now);
        }
        let inactive: Vec<(u32, String, Duration, u8)> = self
            .games
            .values()
            .flat_map(|game| game.members.iter().map(move |member| (member, game.inactivity(member.user_id))))
            .filter(|(member, (limit, _))| now.saturating_duration_since(member.alive) >= *limit)
            .map(|(member, (limit, reason))| (member.connection, member.name.clone(), limit, reason))
            .collect();
        for (id, name, limit, reason) in inactive {
            (self.log)(&format!("{name} sent nothing for {} s: taken out of its game (reason {reason})", limit.as_secs()));
            self.leave_game(id, reason, now);
        }
        for connection in self.connections.values_mut() {
            for datagram in connection.endpoint.poll(now) {
                self.outgoing.push((connection.addr, datagram));
            }
        }
    }

    /// Reads the ban lists' files again where they changed; an address the IP bans now hold
    /// loses its connections, and a player the matchmaking shadowbans now hold leaves any game it shares.
    fn refresh_bans(&mut self, now: Instant) {
        self.bans_checked = Some(now);
        if let Some(line) = self.chat_shadowbans.refresh() {
            (self.log)(&line);
        }
        let matchmaking = self.matchmaking_shadowbans.refresh();
        if let Some(line) = &matchmaking {
            (self.log)(line);
        }
        if let Some(line) = self.ip_bans.refresh() {
            (self.log)(&line);
            self.close_banned(now);
        }
        if let Some(line) = self.hardware_bans.refresh() {
            (self.log)(&line);
            self.close_hardware_banned(now);
        }
        // After the IP bans' closes: a banned address is never answered, not even to be taken out.
        if matchmaking.is_some() {
            self.isolate_shadowbanned(now);
        }
    }

    /// Closes every connection from a banned address without a word to it: the server only stops
    /// answering, and its game's other members see it lose its connection. The connections closed.
    fn close_banned(&mut self, now: Instant) -> usize {
        let banned: Vec<u32> =
            self.connections.iter().filter(|(_, connection)| self.ip_bans.contains(connection.addr.ip())).map(|(&id, _)| id).collect();
        for &id in &banned {
            if let Some(addr) = self.forget(id, now) {
                (self.log)(&format!("connection {id} from {addr} closed: its address is banned"));
            }
        }
        banned.len()
    }

    /// Closes a connection without a word, for the bans: nothing more is sent to it and what it
    /// still sends finds no connection, so its game reads a server that went silent
    /// (`Disconnect::TimedOut`), as it reads one that never answered. A game it was in sees it leave
    /// as a lost connection. Where it came from.
    fn forget(&mut self, id: u32, now: Instant) -> Option<SocketAddr> {
        self.leave_game(id, leave::LOST_CONNECTION, now);
        let connection = self.connections.remove(&id)?;
        self.by_addr.remove(&connection.addr);
        Some(connection.addr)
    }

    /// Closes, without a word, every connection whose game signed in from a hardware-banned
    /// machine, as an IP ban does: its game reads a server gone silent, and its game's other members
    /// see it leave as a lost connection. The connections closed.
    fn close_hardware_banned(&mut self, now: Instant) -> usize {
        if self.hardware_bans.is_empty() {
            return 0;
        }
        let banned: Vec<(u32, String)> = self
            .connections
            .iter()
            .filter_map(|(&id, connection)| connection.user.as_ref().map(|user| (id, user)))
            .filter(|(_, user)| self.hardware_bans.matching(&user.hardware).is_some())
            .map(|(id, user)| (id, user.name.clone()))
            .collect();
        for (id, name) in &banned {
            (self.log)(&format!("{name} plays on a hardware-banned machine: connection {id} closed"));
            self.forget(*id, now);
        }
        banned.len()
    }

    /// Bans the machine of the player the panel showed under `name` at `address`: the hardware IDs
    /// its game signed in with, from its connection, and from its sign-ins the server remembers
    /// ([`RECENT_TIME`]) for a player who has gone. A player on two machines has both banned. The
    /// outcome for the page.
    fn hardware_ban(&mut self, address: IpAddr, name: &str) -> String {
        let live = self
            .connections
            .values()
            .filter(|connection| moderation::address(connection.addr.ip()) == address)
            .filter_map(|connection| connection.user.as_ref())
            .filter(|user| user.names.iter().any(|held| held == name))
            .map(|user| &user.hardware);
        let remembered = self.recent.iter().filter(|sign_in| sign_in.address == address && sign_in.names.iter().any(|held| held == name)).map(|sign_in| &sign_in.hardware);
        let mut machines: Vec<Vec<HardwareId>> = Vec::new();
        for hardware in live.chain(remembered) {
            if !machines.contains(hardware) {
                machines.push(hardware.clone());
            }
        }
        if machines.is_empty() {
            return format!("No sign-in of {name} from that address is known (the server keeps a day's, since it started): use IP Ban.");
        }
        let mut outcome = Vec::new();
        for machine in machines {
            outcome.push(match self.hardware_bans.insert(name, address, &machine) {
                HardwareBanned::New(ban, Ok(())) => {
                    (self.log)(&format!("moderation panel: {name} is HWID-banned ({address}, ban {ban}, {} hardware IDs)", machine.len()));
                    format!("{name} is HWID-banned.")
                }
                HardwareBanned::New(ban, Err(error)) => {
                    let file = moderation::HARDWARE_BANS_FILE;
                    (self.log)(&format!("moderation panel: {name} is HWID-banned ({address}, ban {ban}) until the server stops: {file} could not be written ({error})"));
                    format!("{name} is HWID-banned until the server stops: {file} could not be written ({error}).")
                }
                HardwareBanned::Already(_) => format!("{name} was HWID-banned already."),
            });
        }
        outcome.join(" ")
    }

    /// Takes every matchmaking-shadowbanned player out of a game it shares, so that none ever plays
    /// with anyone: its connection closes as a lost one, its game shows the usual notice, and the
    /// game's other members see it leave. Of a game of none but shadowbanned players the first member
    /// stays. The players taken out.
    fn isolate_shadowbanned(&mut self, now: Instant) -> usize {
        if self.matchmaking_shadowbans.is_empty() {
            return 0;
        }
        let mut taken: Vec<(u32, String, u32)> = Vec::new();
        for game in self.games.values().filter(|game| game.members.len() > 1) {
            let shadowbanned: Vec<&Member> = game
                .members
                .iter()
                .filter(|member| self.address(member.connection).is_some_and(|address| self.matchmaking_shadowbans.contains(address)))
                .collect();
            let kept = usize::from(shadowbanned.len() == game.members.len());
            taken.extend(shadowbanned.into_iter().skip(kept).map(|member| (member.connection, member.name.clone(), game.id)));
        }
        for (connection, name, game) in &taken {
            (self.log)(&format!("{name} is matchmaking-shadowbanned and shared game {game}: connection {connection} closed as lost"));
            self.drop_connection(*connection, leave::LOST_CONNECTION, now);
        }
        taken.len()
    }

    /// The moderation panel's request, answered on its channel.
    pub fn moderate(&mut self, request: panel::Request, now: Instant) {
        match request {
            panel::Request::View(reply) => {
                let _ = reply.send(self.moderation_view(now));
            }
            panel::Request::Act(action, reply) => {
                let outcome = self.moderation_action(action, now);
                let _ = reply.send(outcome);
            }
        }
    }

    /// The signed-in players, by name, and the bans in force.
    fn moderation_view(&self, now: Instant) -> panel::View {
        let mut players: Vec<panel::Player> = self
            .connections
            .values()
            .filter_map(|connection| {
                let user = connection.user.as_ref()?;
                Some(panel::Player {
                    name: user.name.clone(),
                    address: moderation::address(connection.addr.ip()),
                    game: user.game.map(|game| (game, self.games.get(&game).and_then(Game::host) == Some(user.id))),
                    online: now.saturating_duration_since(connection.opened),
                    hardware_ids: user.hardware.len(),
                    chat_shadowbanned: self.chat_shadowbans.contains(connection.addr.ip()),
                    matchmaking_shadowbanned: self.matchmaking_shadowbans.contains(connection.addr.ip()),
                })
            })
            .collect();
        players.sort_by(|a, b| a.name.to_ascii_lowercase().cmp(&b.name.to_ascii_lowercase()).then(a.address.cmp(&b.address)));
        let bans = |list: &BanList| -> Vec<(IpAddr, String)> { list.iter().map(|(address, name)| (address, name.to_owned())).collect() };
        panel::View {
            players,
            games: self.games.len(),
            chat_shadowbans: bans(&self.chat_shadowbans),
            matchmaking_shadowbans: bans(&self.matchmaking_shadowbans),
            ip_bans: bans(&self.ip_bans),
            hardware_bans: self
                .hardware_bans
                .iter()
                .map(|(id, ban)| panel::HardwareBanRow { id: id.to_owned(), name: ban.name.clone(), address: ban.address })
                .collect(),
        }
    }

    /// Does what the panel asks: what came of it, for the page. A list's file edited by hand since
    /// it was last read is read first, so the action does not write over the edit.
    fn moderation_action(&mut self, action: panel::Action, now: Instant) -> String {
        self.refresh_bans(now);
        let mut outcome = Vec::new();
        match action {
            panel::Action::ChatShadowban(players) => {
                for (address, name) in players {
                    let written = self.chat_shadowbans.insert(address, &name);
                    outcome.push(self.moderated(
                        written,
                        address,
                        format!("{name} is chat-shadowbanned"),
                        format!("{name} was chat-shadowbanned already."),
                        moderation::CHAT_SHADOWBANS_FILE,
                    ));
                }
            }
            panel::Action::MatchmakingShadowban(players) => {
                for (address, name) in players {
                    let written = self.matchmaking_shadowbans.insert(address, &name);
                    outcome.push(self.moderated(
                        written,
                        address,
                        format!("{name} is matchmaking-shadowbanned"),
                        format!("{name} was matchmaking-shadowbanned already."),
                        moderation::MATCHMAKING_SHADOWBANS_FILE,
                    ));
                }
                match self.isolate_shadowbanned(now) {
                    0 => {}
                    1 => outcome.push("1 player was taken out of a game with others.".into()),
                    taken => outcome.push(format!("{taken} players were taken out of games with others.")),
                }
            }
            panel::Action::IpBan(players) => {
                for (address, name) in players {
                    let written = self.ip_bans.insert(address, &name);
                    outcome.push(self.moderated(
                        written,
                        address,
                        format!("{name} is IP-banned"),
                        format!("{name} was IP-banned already."),
                        moderation::IP_BANS_FILE,
                    ));
                }
                match self.close_banned(now) {
                    0 => {}
                    1 => outcome.push("1 connection closed.".into()),
                    closed => outcome.push(format!("{closed} connections closed.")),
                }
            }
            panel::Action::HwidBan(players) => {
                for (address, name) in players {
                    outcome.push(self.hardware_ban(address, &name));
                }
                match self.close_hardware_banned(now) {
                    0 => {}
                    1 => outcome.push("1 connection closed.".into()),
                    closed => outcome.push(format!("{closed} connections closed.")),
                }
            }
            panel::Action::Lift { chat, matchmaking, ip, hardware } => {
                for address in chat {
                    outcome.push(match self.chat_shadowbans.remove(address) {
                        Some((name, written)) => self.moderated(
                            Some(written),
                            address,
                            format!("The chat shadowban on {name} is lifted"),
                            String::new(),
                            moderation::CHAT_SHADOWBANS_FILE,
                        ),
                        None => "A ticked chat shadowban was not in force.".to_owned(),
                    });
                }
                for address in matchmaking {
                    outcome.push(match self.matchmaking_shadowbans.remove(address) {
                        Some((name, written)) => self.moderated(
                            Some(written),
                            address,
                            format!("The matchmaking shadowban on {name} is lifted"),
                            String::new(),
                            moderation::MATCHMAKING_SHADOWBANS_FILE,
                        ),
                        None => "A ticked matchmaking shadowban was not in force.".to_owned(),
                    });
                }
                for address in ip {
                    outcome.push(match self.ip_bans.remove(address) {
                        Some((name, written)) => {
                            self.moderated(Some(written), address, format!("The IP ban on {name} is lifted"), String::new(), moderation::IP_BANS_FILE)
                        }
                        None => "A ticked IP ban was not in force.".to_owned(),
                    });
                }
                for ban in hardware {
                    outcome.push(match self.hardware_bans.remove(&ban) {
                        Some((name, Ok(()))) => {
                            (self.log)(&format!("moderation panel: the HWID ban on {name} is lifted (ban {ban})"));
                            format!("The HWID ban on {name} is lifted.")
                        }
                        Some((name, Err(error))) => {
                            let file = moderation::HARDWARE_BANS_FILE;
                            (self.log)(&format!("moderation panel: the HWID ban on {name} is lifted (ban {ban}) until the server stops: {file} could not be written ({error})"));
                            format!("The HWID ban on {name} is lifted until the server stops: {file} could not be written ({error}).")
                        }
                        None => "A ticked HWID ban was not in force.".to_owned(),
                    });
                }
            }
        }
        outcome.join(" ")
    }

    /// A ban's or lift's outcome for the page, which shows no address, logged with the address
    /// when it changed a list: `unchanged` when there was nothing to change; when its file could
    /// not be written, the change holds until the server stops.
    fn moderated(&mut self, written: Option<std::io::Result<()>>, address: IpAddr, change: String, unchanged: String, file: &str) -> String {
        match written {
            None => unchanged,
            Some(Ok(())) => {
                (self.log)(&format!("moderation panel: {change} ({address})"));
                format!("{change}.")
            }
            Some(Err(error)) => {
                (self.log)(&format!("moderation panel: {change} ({address}) until the server stops: {file} could not be written ({error})"));
                format!("{change} until the server stops: {file} could not be written ({error}).")
            }
        }
    }
}

/// `Sk8::Net::GetChallengeName` of a `ChallengeType` (the game's `GameRequestChange` names its type
/// by number, its attributes by name).
#[must_use]
pub fn challenge_type_name(challenge_type: u32) -> Option<&'static str> {
    const NAMES: [&str; 10] = ["SKATE", "BestTrick", "OwnTheSpot", "Lap", "Gate", "Jam", "SpotRace", "DeathRace", "LastManStanding", "OnlineFreeSkate"];
    NAMES.get(usize::try_from(challenge_type).ok()?).copied()
}

/// A challenge key as `AttribSysUtils::KeyToString` writes it: the key's bits as a signed decimal.
#[must_use]
pub fn attribute_key(key: u64) -> String {
    i64::from_ne_bytes(key.to_ne_bytes()).to_string()
}

/// The rows of `Message_GameFinalResults`: each participant's own report, the ones who sent none
/// as not finished, ranked by their reported ranking.
fn final_results(participants: &[u64], results: &BTreeMap<u64, GameResult>) -> Vec<PlayerStats> {
    let mut rows: Vec<PlayerStats> = participants
        .iter()
        .map(|&user_id| {
            let result = results.get(&user_id).copied().unwrap_or(GameResult { event_time: 0.0, score: 0, finish_reason: 0, ranking: i32::from(i16::MAX) });
            PlayerStats {
                user_id,
                ranking: i16::try_from(result.ranking).unwrap_or(i16::MAX),
                time: result.event_time,
                score: u32::try_from(result.score).unwrap_or(0),
                finish_reason: u32::try_from(result.finish_reason).unwrap_or(0),
                progression_points: 0,
            }
        })
        .collect();
    rows.sort_by_key(|row| row.ranking);
    rows.truncate(MAX_PLAYERS);
    rows
}

/// The datagrams one pass of the server reads before it sends what they made.
const MAX_BATCH: usize = 64;
/// How often the server prints its player and game counts.
const STATUS_INTERVAL: Duration = Duration::from_secs(60);

/// How the server listens.
#[derive(Clone, Debug)]
pub struct ServerConfig {
    pub bind: SocketAddr,
    /// The build the server is; clients of others are refused.
    pub build: Build,
}

/// Runs the server until the process ends.
///
/// # Errors
/// The socket could not be bound or set up.
pub fn run(config: &ServerConfig) -> std::io::Result<()> {
    let socket = UdpSocket::bind(config.bind)?;
    socket.set_nonblocking(true)?;
    let seed = SystemTime::now().duration_since(UNIX_EPOCH).map_or(0x5eed, |time| {
        #[expect(clippy::cast_possible_truncation, reason = "the low bits seed the generator")]
        let nanos = time.as_nanos() as u64;
        nanos
    });
    let mut core = ServerCore::new(seed, config.build, Box::new(print));
    print(&format!("sk1-server {} listening on {} (build {})", crate::VERSION, socket.local_addr()?, config.build.id()));
    let words = WordList::beside_server();
    print(&format!("word list: {} words", words.len()));
    core.set_words(words);
    let folder = moderation::folder();
    let mut chat_shadowbans = BanList::from_file(folder.join(moderation::CHAT_SHADOWBANS_FILE));
    let mut matchmaking_shadowbans = BanList::from_file(folder.join(moderation::MATCHMAKING_SHADOWBANS_FILE));
    let mut ip_bans = BanList::from_file(folder.join(moderation::IP_BANS_FILE));
    for list in [&mut chat_shadowbans, &mut matchmaking_shadowbans, &mut ip_bans] {
        let read = list.refresh();
        let path = list.path().map(|path| path.display().to_string()).unwrap_or_default();
        print(&read.unwrap_or_else(|| format!("{path}: no bans")));
    }
    core.set_bans(chat_shadowbans, matchmaking_shadowbans, ip_bans);
    let mut hardware_bans = HardwareBans::from_file(folder.join(moderation::HARDWARE_BANS_FILE));
    let read = hardware_bans.refresh();
    let path = hardware_bans.path().map(|path| path.display().to_string()).unwrap_or_default();
    print(&read.unwrap_or_else(|| format!("{path}: no hardware bans")));
    core.set_hardware_bans(hardware_bans);
    let panel = start_panel(config.bind, &folder);
    let mut buffer = [0_u8; 2048];
    let mut last_status = Instant::now();
    loop {
        let mut received = false;
        for _ in 0..MAX_BATCH {
            match socket.recv_from(&mut buffer) {
                Ok((length, addr)) => {
                    received = true;
                    core.receive(addr, &buffer[..length], Instant::now());
                }
                Err(error) if error.kind() == std::io::ErrorKind::WouldBlock => break,
                // Windows reports an earlier datagram's ICMP port-unreachable here, and refuses a
                // datagram longer than the buffer: lost, as any other.
                Err(_) => {}
            }
        }
        let now = Instant::now();
        core.update(now);
        if let Some(requests) = &panel {
            while let Ok(request) = requests.try_recv() {
                core.moderate(request, now);
            }
        }
        for (addr, datagram) in core.take_outgoing() {
            let _ = socket.send_to(&datagram, addr);
        }
        if now.saturating_duration_since(last_status) >= STATUS_INTERVAL {
            last_status = now;
            print(&format!("{} players online, {} games", core.players(), core.games()));
        }
        if !received {
            std::thread::sleep(Duration::from_millis(1));
        }
    }
}

/// A line on the server's console.
fn print(line: &str) {
    let _ = writeln!(std::io::stdout(), "{line}");
}

/// PC: opens the moderation panel at the server's address with the key in `sk1-moderation-key.txt`, on the port
/// `sk1-server-config.json` names or [`moderation::DEFAULT_PANEL_PORT`]: the requests it sends the server's loop. Without
/// a key it is off.
fn start_panel(bind: SocketAddr, folder: &Path) -> Option<std::sync::mpsc::Receiver<panel::Request>> {
    let key = match PanelKey::read(&folder.join(moderation::KEY_FILE)) {
        Ok(key) => key,
        Err(why) => {
            print(&format!("moderation panel: off, as {why}"));
            return None;
        }
    };
    let port = match moderation::panel_port(&folder.join(moderation::CONFIG_FILE)) {
        Ok(port) => port.unwrap_or(moderation::DEFAULT_PANEL_PORT),
        Err(why) => {
            print(&format!("moderation panel: off, as {why}"));
            return None;
        }
    };
    let (requests, receiver) = std::sync::mpsc::channel();
    match panel::start(SocketAddr::new(bind.ip(), port), key, requests, Arc::new(print)) {
        Ok(address) => {
            print(&format!("moderation panel on http://{address}{}, which asks for the key in {}", panel::PATH, moderation::KEY_FILE));
            Some(receiver)
        }
        Err(error) => {
            print(&format!("moderation panel: off, as it could not start on port {port} ({error})"));
            None
        }
    }
}

/// Where the server keeps a file of its own (`badwords.txt`, the moderation's): beside its executable or, when only
/// the working directory holds the file, there.
#[must_use]
pub fn server_file(name: &str) -> PathBuf {
    let beside = std::env::current_exe().ok().and_then(|executable| Some(executable.parent()?.join(name)));
    let working = std::env::current_dir().ok().map(|directory| directory.join(name));
    match (beside, working) {
        (Some(beside), Some(working)) if !beside.is_file() && working.is_file() => working,
        (Some(beside), _) => beside,
        (None, working) => working.unwrap_or_else(|| PathBuf::from(name)),
    }
}

/// Parses `ip:port`, `ip` or `:port` into the address to bind.
#[must_use]
pub fn parse_bind(text: Option<&str>) -> Option<SocketAddr> {
    let text = text.unwrap_or("").trim();
    if text.is_empty() {
        return Some(SocketAddr::from(([0, 0, 0, 0], DEFAULT_PORT)));
    }
    if let Ok(addr) = text.parse::<SocketAddr>() {
        return Some(addr);
    }
    if let Some(port) = text.strip_prefix(':') {
        return Some(SocketAddr::from(([0, 0, 0, 0], port.parse().ok()?)));
    }
    let ip: IpAddr = text.parse().ok()?;
    Some(SocketAddr::new(ip, DEFAULT_PORT))
}
